/* SPDX-License-Identifier: Apache-2.0 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "sdkconfig.h"
#include "onesay_native_dns.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <errno.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#if CONFIG_IDF_TARGET_LINUX
#include <arpa/inet.h>
#include <netdb.h>
#include <pthread.h>
#include <signal.h>
#else
#include "lwip/dns.h"
#include "lwip/tcpip.h"
#endif

enum dns_state { DNS_FREE, DNS_RESERVED, DNS_WAITING, DNS_READY,
    DNS_ABANDONED, DNS_REAPABLE, DNS_REAPING };
typedef struct {
    atomic_int state;
    char hostname[256];
    char numeric[ONESAY_NATIVE_DNS_ADDRESS_BYTES];
    esp_tls_addr_family_t family;
    esp_err_t result;
#if CONFIG_IDF_TARGET_LINUX
    pthread_t thread;
#endif
} dns_job_t;
static dns_job_t jobs[ONESAY_NATIVE_DNS_SLOTS];

static void release_job(dns_job_t *job) {
    memset(job->hostname, 0, sizeof(job->hostname));
    memset(job->numeric, 0, sizeof(job->numeric));
    job->result = ESP_FAIL;
    atomic_store_explicit(&job->state, DNS_FREE, memory_order_release);
}

static bool join_finished(dns_job_t *job) {
#if CONFIG_IDF_TARGET_LINUX
    /* A completed result is published immediately before thread exit. Never
     * recycle its slot until the native thread itself has been reclaimed. */
    return pthread_tryjoin_np(job->thread, NULL) == 0;
#else
    (void)job;
    return true;
#endif
}

size_t onesay_native_dns_pending(void) {
    size_t occupied = 0;
    for (size_t index = 0; index < ONESAY_NATIVE_DNS_SLOTS; index++) {
        dns_job_t *job = &jobs[index];
        int expected = DNS_REAPABLE;
        if (atomic_compare_exchange_strong_explicit(&job->state, &expected, DNS_REAPING,
                memory_order_acq_rel, memory_order_acquire)) {
            if (join_finished(job)) release_job(job);
            else atomic_store_explicit(&job->state, DNS_REAPABLE, memory_order_release);
        }
        if (atomic_load_explicit(&job->state, memory_order_acquire) != DNS_FREE) occupied++;
    }
    return occupied;
}

static void complete_job(dns_job_t *job, esp_err_t result) {
    job->result = result;
    int expected = DNS_WAITING;
    if (!atomic_compare_exchange_strong_explicit(&job->state, &expected, DNS_READY,
            memory_order_release, memory_order_relaxed)) {
        /* The sole caller already returned. Only a later nonblocking reap can
         * reuse the slot. No completion ever touches caller-owned storage. */
        atomic_store_explicit(&job->state, DNS_REAPABLE, memory_order_release);
    }
    /* Nothing may dereference job after publishing completion on the lwIP port. */
}

#if CONFIG_IDF_TARGET_LINUX
static void *resolve_host(void *opaque) {
    dns_job_t *job = opaque;
    struct addrinfo hints = {0}, *addresses = NULL;
    hints.ai_family = job->family == ESP_TLS_AF_INET ? AF_INET :
        job->family == ESP_TLS_AF_INET6 ? AF_INET6 : AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    esp_err_t result = ESP_ERR_ESP_TLS_CANNOT_RESOLVE_HOSTNAME;
    if (getaddrinfo(job->hostname, NULL, &hints, &addresses) == 0 && addresses != NULL) {
        const void *address = NULL;
        uint32_t scope = 0;
        if (addresses->ai_family == AF_INET && addresses->ai_addrlen >= sizeof(struct sockaddr_in))
            address = &((struct sockaddr_in *)addresses->ai_addr)->sin_addr;
        else if (addresses->ai_family == AF_INET6 && addresses->ai_addrlen >= sizeof(struct sockaddr_in6)) {
            address = &((struct sockaddr_in6 *)addresses->ai_addr)->sin6_addr;
            scope = ((struct sockaddr_in6 *)addresses->ai_addr)->sin6_scope_id;
        }
        if (address != NULL && inet_ntop(addresses->ai_family, address, job->numeric, sizeof(job->numeric)) != NULL) {
            result = ESP_OK;
            if (scope != 0) {
                size_t length = strlen(job->numeric);
                int written = snprintf(job->numeric + length, sizeof(job->numeric) - length, "%%%u", (unsigned)scope);
                if (written <= 0 || (size_t)written >= sizeof(job->numeric) - length) result = ESP_FAIL;
            }
        }
    }
    if (addresses != NULL) freeaddrinfo(addresses);
    complete_job(job, result);
    return NULL;
}

static bool start_job(dns_job_t *job) {
    pthread_attr_t attributes;
    if (pthread_attr_init(&attributes) != 0) return false;
    int result = pthread_attr_setstacksize(&attributes, 128U * 1024U);
    sigset_t signals;
    if (result == 0) result = pthread_sigmask(SIG_SETMASK, NULL, &signals);
    if (result == 0) {
        /* The pinned FreeRTOS Linux port routes its process timer (SIGALRM)
         * only to the currently running task and reserves SIGUSR1 for scheduler
         * shutdown. A resolver is not a FreeRTOS task. Set its initial mask in
         * the attributes so no tick can arrive before its entry point; leave
         * the caller's signal mask and all unrelated signals unchanged. */
        sigaddset(&signals, SIGALRM);
        sigaddset(&signals, SIGUSR1);
        result = pthread_attr_setsigmask_np(&attributes, &signals);
    }
    if (result == 0) result = pthread_create(&job->thread, &attributes, resolve_host, job);
    pthread_attr_destroy(&attributes);
    return result == 0;
}
#else
static void resolved_host(const char *hostname, const ip_addr_t *address, void *opaque) {
    (void)hostname;
    dns_job_t *job = opaque;
    esp_err_t result = address != NULL && ipaddr_ntoa_r(address, job->numeric, sizeof(job->numeric)) != NULL ?
        ESP_OK : ESP_ERR_ESP_TLS_CANNOT_RESOLVE_HOSTNAME;
    complete_job(job, result);
}

static void resolve_host(void *opaque) {
    dns_job_t *job = opaque;
    if (atomic_load_explicit(&job->state, memory_order_acquire) == DNS_ABANDONED) {
        complete_job(job, ESP_ERR_ESP_TLS_CONNECTION_TIMEOUT);
        return;
    }
    ip_addr_t address;
    u8_t family = job->family == ESP_TLS_AF_INET ? LWIP_DNS_ADDRTYPE_IPV4 :
        job->family == ESP_TLS_AF_INET6 ? LWIP_DNS_ADDRTYPE_IPV6 : LWIP_DNS_ADDRTYPE_DEFAULT;
    err_t result = dns_gethostbyname_addrtype(job->hostname, &address, resolved_host, job, family);
    if (result == ERR_OK) resolved_host(NULL, &address, job);
    else if (result != ERR_INPROGRESS) resolved_host(NULL, NULL, job);
}

static bool start_job(dns_job_t *job) {
    /* The lwIP DNS API belongs to its TCP/IP thread. Queue admission is itself
     * nonblocking; the native DNS callback retains only this static slot. */
    return tcpip_try_callback(resolve_host, job) == ERR_OK;
}
#endif

static void abandon_job(dns_job_t *job) {
    int expected = DNS_WAITING;
    if (!atomic_compare_exchange_strong_explicit(&job->state, &expected, DNS_ABANDONED,
            memory_order_acq_rel, memory_order_acquire)) {
        /* Completion won the race, but its deadline still expired. */
        atomic_store_explicit(&job->state, DNS_REAPABLE, memory_order_release);
    }
}

esp_err_t onesay_native_dns_lookup(const char *hostname, size_t length,
    esp_tls_addr_family_t family, int timeout_ms, char numeric[ONESAY_NATIVE_DNS_ADDRESS_BYTES]) {
    if (numeric == NULL) return ESP_ERR_INVALID_ARG;
    memset(numeric, 0, ONESAY_NATIVE_DNS_ADDRESS_BYTES);
    if (hostname == NULL || length == 0 || length >= sizeof(jobs[0].hostname) ||
        memchr(hostname, '\0', length) != NULL || timeout_ms <= 0 ||
        (family != ESP_TLS_AF_UNSPEC && family != ESP_TLS_AF_INET && family != ESP_TLS_AF_INET6)) return ESP_ERR_INVALID_ARG;
    const int64_t deadline = esp_timer_get_time() + (int64_t)timeout_ms * 1000;
    (void)onesay_native_dns_pending();
    dns_job_t *job = NULL;
    for (size_t index = 0; index < ONESAY_NATIVE_DNS_SLOTS; index++) {
        int expected = DNS_FREE;
        if (atomic_compare_exchange_strong_explicit(&jobs[index].state, &expected, DNS_RESERVED,
                memory_order_acq_rel, memory_order_acquire)) { job = &jobs[index]; break; }
    }
    if (job == NULL) { errno = EAGAIN; return ESP_ERR_NO_MEM; }
    memcpy(job->hostname, hostname, length); job->hostname[length] = '\0';
    job->family = family;
    atomic_store_explicit(&job->state, DNS_WAITING, memory_order_release);
    if (!start_job(job)) { release_job(job); errno = EAGAIN; return ESP_ERR_NO_MEM; }
    while (esp_timer_get_time() < deadline) {
        if (atomic_load_explicit(&job->state, memory_order_acquire) == DNS_READY && join_finished(job)) {
            esp_err_t result = job->result;
            if (esp_timer_get_time() >= deadline) { result = ESP_ERR_ESP_TLS_CONNECTION_TIMEOUT; errno = ETIMEDOUT; }
            if (result == ESP_OK) memcpy(numeric, job->numeric, ONESAY_NATIVE_DNS_ADDRESS_BYTES);
            release_job(job);
            return result;
        }
        vTaskDelay(1);
    }
    abandon_job(job);
    (void)onesay_native_dns_pending();
    errno = ETIMEDOUT;
    return ESP_ERR_ESP_TLS_CONNECTION_TIMEOUT;
}
