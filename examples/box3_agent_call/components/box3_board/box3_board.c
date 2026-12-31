/* The board layer of the BOX-3 reference example, for the agent_call sequence, on ESP32-S3-BOX-3.
 * It is the strong onesay_agent_call_configure, replacing that example's weak default.
 * It holds no value: Wi-Fi, IDs and the Device credential are read from the "onesay_board" NVS namespace, written from local CSVs.
 * It provides what the example leaves to your firmware: network, trusted UTC, the bearer, the run-time Delegations and the Agent's output
 * ID over the console, and the BOX-3 microphone (ES7210) with echo cancellation and speaker (ES8311).
 * Serial lines carry states, numbers, one action's exact input and resource IDs, never a secret.
 * Echo cancellation: esp_capture's own AEC source (esp-sr AFE), created as LiveKit's examples/minimal creates it, on TDM slot 0
 * (microphone) against slot 1 (the codec's electrical reference). Its quality is board-owned and is measured, not certified. */
#include <inttypes.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/param.h>
#include <sys/time.h>
#include <time.h>

#include "agent_call.h"
#if BOX3_AI_LABEL
#include "box3_ai_label.h"
#endif
#include "codec_board.h"
#include "codec_init.h"
#include "driver/gpio.h"
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "esp_capture_audio_aec_src.h"
#include "esp_codec_dev.h"
#include "esp_vad.h"
#include "esp_crt_bundle.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "sdkconfig.h"

#define BOARD_NAMESPACE "onesay_board"
#define BOARD_WIFI_TIMEOUT_MS 30000U
#define BOARD_SNTP_TIMEOUT_MS 30000U
#define BOARD_MIN_TRUSTED_UNIX 1767225600LL /* 2026-01-01T00:00:00Z */
#define BOARD_WIFI_UP BIT0
#define BOARD_NEXT_CALL_GPIO GPIO_NUM_0 /* the BOX-3's BOOT button, low when pressed */
#define BOARD_MUTE_GPIO GPIO_NUM_1 /* esp-bsp's BSP_MUTE_STATUS for the BOX-3: low when the microphone is muted */
#define BOARD_KEY_SLOTS 8U
#define BOARD_AUTHORIZATION_PREFIX "ONESAY_AWAIT_AUTHORIZATION "
#define BOARD_REQUEST_BYTES 2048U
/* No time limit of the board's own: the call ends on the Agent's end, the server's close, a lost connection or the button. */
#define BOARD_AGENT_IDLE_END_MS 0U /* 0: off, agent_call's default for agent_idle_end_ms; a pause in the conversation does not end the call */
#define BOARD_RATE 16000U
#define BOARD_IN_SLOTS 4U
#define BOARD_CAPTURE_CHANNELS 2U /* what the AEC source reads: the slots of its channel mask, packed: microphone, reference */
#define BOARD_OUT_CHANNELS 2U
#define BOARD_RENDER_FRAMES 640U /* one conversion chunk at the codec's rate */
/* Judged by ear on one board. esp_codec_dev's curve, 0..100 is -50..0 dB on the ES8311's DAC register: 93 is -3.5 dB. */
#define BOARD_SPEAKER_VOLUME board_speaker_volume()
/* The first reply could be lost: the Agent answered speech into a track nobody could hear yet. The microphone
 * sends silence until the first render opens, then a short local chime says speak. The bound only guards a render that never opens:
 * peer open to render ran 38 to 44 s, once 62 s, on this board, so 45 s would chime before the board could hear. */
#define BOARD_MIC_HOLD_MAX_MS 75000U
#define BOARD_CHIME_FRAMES 2880U /* 180 ms at 16 kHz */
#define BOARD_CHIME_HZ 880.0
#define BOARD_CHIME_PEAK 6000.0
/* Barge-in timing: esp-sr's VAD on the cancelled microphone marks the user talking over the Agent. The server's VAD stops the Agent;
 * this mark only times it. Mode 3 and 250 ms of speech, so a fan's noise or the canceller's residue marks less often.
 * Off unless barge_vad is "1" in NVS: it only times the server's interruption. When on, it runs only while the Agent is audible and
 * on every second 30 ms frame, so its own counts are halved to keep 250 ms and 400 ms of real time. */
#define BOARD_VAD_FRAME_MS 30
#define BOARD_VAD_FRAME_SAMPLES (BOARD_RATE * BOARD_VAD_FRAME_MS / 1000U)
#define BOARD_VAD_MIN_SPEECH_MS 125 /* 250 ms at one frame in two */
#define BOARD_VAD_MIN_NOISE_MS 200 /* 400 ms at one frame in two */
/* The example's audible level (ONESAY_AGENT_CALL_AUDIBLE_RMS) and quiet gap: the VAD runs within this long of an audible write. */
#define BOARD_AUDIBLE_RMS 100U
#define BOARD_AUDIBLE_HOLD_MS 300U
/* The reference reaches the ES7210 after the DAC, so it rises with the volume; it clipped at 6 dB when the Agent's own level reached full scale. */
#define BOARD_REFERENCE_INPUT_DB 3.0F
/* The microphone hears the speaker: at 30 dB it clipped on the loudest replies. One step down. */
#define BOARD_MICROPHONE_INPUT_DB 27.0F
#define BOARD_MICROPHONE_INPUT_MASK ESP_CODEC_DEV_MAKE_CHANNEL_MASK(0) /* MIC1, slot 0 */
/* Slot 1 is MIC2 or MIC3, not read from the board's schematic; this firmware reads no other slot than 0 (MIC1) and 1, so both are lowered. */
#define BOARD_REFERENCE_INPUT_MASK (ESP_CODEC_DEV_MAKE_CHANNEL_MASK(1) | ESP_CODEC_DEV_MAKE_CHANNEL_MASK(2))

static nvs_handle_t board_store; static int board_speaker_volume(void) { char text[4] = {0}; size_t length = sizeof(text); const int value = nvs_get_str(board_store, "spk_volume", text, &length) == ESP_OK ? atoi(text) : -1; return value >= 0 && value <= 100 ? value : 70; }
static EventGroupHandle_t board_wifi_events;
static char board_conn_dlg[ONESAY_MAX_RESOURCE_ID_BYTES];
static char board_request_line[BOARD_REQUEST_BYTES];
static const onesay_esp32_control_config_t *board_control_config;

typedef struct {
    char operation[64];
    char key[48];
} board_key_slot_t;
static board_key_slot_t board_keys[BOARD_KEY_SLOTS];

/* The mic check runs only for the value "1". board_read answers for any present value, so "0" (a key
 * set back rather than erased) or anything else means no mic check and the call runs as usual. */
static bool board_mic_check_on(const char *value) {
    return value != NULL && value[0] == '1' && value[1] == '\0';
}

static bool board_read(const char *key, char *output, size_t capacity) {
    size_t length = capacity;
    return nvs_get_str(board_store, key, output, &length) == ESP_OK && length > 1U;
}

static void board_random_hex(char *output, size_t digits) {
    static const char hex[] = "0123456789abcdef";
    for (size_t i = 0; i < digits; i++) output[i] = hex[esp_random() & 0x0FU];
    output[digits] = '\0';
}

/* One stable key per Consent-bound operation for this boot, fixed from NVS where the owner decided the Consent before the run. */
static onesay_err_t board_next_key(void *context, const char *operation_id, char *output, size_t capacity, size_t *length) {
    (void)context;
    if (operation_id == NULL || output == NULL || length == NULL || strlen(operation_id) >= sizeof(board_keys[0].operation)) {
        return ONESAY_ERR_INVALID_ARG;
    }
    /* Every startDeviceAgentCall gets a new key. After a 202 the same key would only replay the 202;
     * a new one makes the service continue this Device's one unfinished call (never a second Room). */
    if (strcmp(operation_id, "startDeviceAgentCall") == 0) {
        char fresh[sizeof(board_keys[0].key)] = "boardkey";
        board_random_hex(fresh + 8U, 32U);
        const size_t fresh_length = strlen(fresh);
        if (fresh_length >= capacity) return ONESAY_ERR_INVALID_ARG;
        memcpy(output, fresh, fresh_length + 1U);
        *length = fresh_length;
        return ONESAY_OK;
    }
    board_key_slot_t *slot = NULL;
    for (size_t i = 0; i < BOARD_KEY_SLOTS && slot == NULL; i++) {
        if (strcmp(board_keys[i].operation, operation_id) == 0) slot = &board_keys[i];
    }
    for (size_t i = 0; i < BOARD_KEY_SLOTS && slot == NULL; i++) {
        if (board_keys[i].operation[0] == '\0') {
            slot = &board_keys[i];
            strcpy(slot->operation, operation_id);
            memcpy(slot->key, "boardkey", 8U);
            board_random_hex(slot->key + 8U, 32U);
            if (strcmp(operation_id, "createRTCConnection") == 0 && board_read("key_rtc_conn", slot->key, sizeof(slot->key)) &&
                strlen(slot->key) < 8U) {
                memset(slot, 0, sizeof(*slot));
                return ONESAY_ERR_INVALID_ARG; /* a bad NVS value, not a credential */
            }
        }
    }
    if (slot == NULL) return ONESAY_ERR_INVALID_ARG;
    const size_t key_length = strlen(slot->key);
    if (key_length >= capacity) return ONESAY_ERR_INVALID_ARG;
    memcpy(output, slot->key, key_length + 1U);
    *length = key_length;
    return ONESAY_OK;
}

/* Network and UTC. */
/* The connection loop is LiveKit's (client-sdk-esp32 components/example_utils/src/livekit_example_net.c):
 * connect on STA_START and on every STA_DISCONNECTED, done on IP_EVENT_STA_GOT_IP, threshold WPA2 and ESP-IDF's default SAE method.
 * The one seam added is the diagnosis: the network's own answers are recorded, and after the wait one scan and one failure line say
 * what to check. */
#define BOARD_WIFI_AUTH_MIN WIFI_AUTH_WPA2_PSK
/* What the failure line reports. Written by the event task, read after the wait. */
static volatile bool board_wifi_retry = true;
static volatile bool board_wifi_associated = false;
static volatile uint8_t board_wifi_reason = 0U; /* the last WIFI_EVENT_STA_DISCONNECTED reason; 0: none */
static volatile uint32_t board_wifi_disconnects = 0U;
/* The first reason and the first distinct reasons, in the order they came. */
#define BOARD_WIFI_REASONS 4U
static volatile uint8_t board_wifi_first_reason = 0U;
static volatile uint8_t board_wifi_reasons[BOARD_WIFI_REASONS] = {0};
static volatile uint32_t board_wifi_reason_count = 0U;
/* 2 AUTH_EXPIRE, 4 DISASSOC_DUE_TO_INACTIVITY and 203 ASSOC_FAIL: the AP did not answer. */
static bool board_wifi_no_reply(uint8_t reason) {
    return reason == WIFI_REASON_AUTH_EXPIRE || reason == WIFI_REASON_DISASSOC_DUE_TO_INACTIVITY || reason == WIFI_REASON_ASSOC_FAIL;
}

static onesay_err_t board_network_bring_up(void);
/* The password's length for the failure line (never its content). */
static uint32_t board_wifi_pass_len = 0U;

static const char *board_reset_name(esp_reset_reason_t reason) {
    switch (reason) {
        case ESP_RST_POWERON: return "POWERON";
        case ESP_RST_EXT: return "EXT";
        case ESP_RST_SW: return "SW";
        case ESP_RST_PANIC: return "PANIC";
        case ESP_RST_INT_WDT: return "INT_WDT";
        case ESP_RST_TASK_WDT: return "TASK_WDT";
        case ESP_RST_WDT: return "WDT";
        case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
        case ESP_RST_BROWNOUT: return "BROWNOUT";
        case ESP_RST_USB: return "USB";
        case ESP_RST_JTAG: return "JTAG";
        default: return "OTHER";
    }
}
/* A disconnect counts only while the board still retries. board_wifi_fail stops the retries and then
 * disconnects itself; that disconnect's own event (36 STA_LEAVING while a retry scans, 8 ASSOC_LEAVE while one authenticates, on
 * ESP-IDF 6.0.2) is the board's stop, not the network's answer. */
static void board_wifi_note_disconnect(uint8_t reason) {
    if (!board_wifi_retry) return;
    if (board_wifi_disconnects == 0U) board_wifi_first_reason = reason;
    board_wifi_reason = reason;
    board_wifi_disconnects++;
    for (uint32_t i = 0U; i < board_wifi_reason_count; i++) {
        if (board_wifi_reasons[i] == reason) return;
    }
    if (board_wifi_reason_count < BOARD_WIFI_REASONS) board_wifi_reasons[board_wifi_reason_count++] = reason;
}

static void board_wifi_event(void *argument, esp_event_base_t base, int32_t id, void *data) {
    (void)argument;
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_CONNECTED) board_wifi_associated = true;
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED && data != NULL) {
        board_wifi_note_disconnect(((const wifi_event_sta_disconnected_t *)data)->reason);
    }
    if (base == WIFI_EVENT && (id == WIFI_EVENT_STA_START || id == WIFI_EVENT_STA_DISCONNECTED)) {
        if (board_wifi_retry) (void)esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(board_wifi_events, BOARD_WIFI_UP);
    }
}

static const char *board_auth_name(wifi_auth_mode_t mode) {
    switch (mode) {
        case WIFI_AUTH_OPEN: return "OPEN";
        case WIFI_AUTH_WEP: return "WEP";
        case WIFI_AUTH_WPA_PSK: return "WPA_PSK";
        case WIFI_AUTH_WPA2_PSK: return "WPA2_PSK";
        case WIFI_AUTH_WPA_WPA2_PSK: return "WPA_WPA2_PSK";
        case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2_ENTERPRISE";
        case WIFI_AUTH_WPA3_PSK: return "WPA3_PSK";
        case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2_WPA3_PSK";
        default: return "OTHER";
    }
}

/* One word for what to check, from the scan and ESP-IDF's disconnect reason (esp_wifi_types_generic.h). */
static const char *board_wifi_hint(bool scanned, bool found, uint8_t reason, bool associated) {
    if (scanned && !found) return "ssid_not_found_on_2_4_ghz";
    switch (reason) {
        case WIFI_REASON_AUTH_FAIL:
        case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_HANDSHAKE_TIMEOUT: return "check_password";
        case WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY:
        case WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD: return "security_mode";
        case WIFI_REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD: return "weak_signal";
        default: return associated ? "no_ip_address" : "see_reason";
    }
}

/* The hint from the last reason, or, when that one names nothing to check, from the earlier distinct
 * reasons in the order they came; when the AP is seen and every answer says it never replied, no_auth_reply. */
static const char *board_wifi_overall_hint(bool scanned, bool found, bool associated) {
    const char *hint = board_wifi_hint(scanned, found, board_wifi_reason, associated);
    for (uint32_t i = 0U; i < board_wifi_reason_count && strcmp(hint, "see_reason") == 0; i++) {
        hint = board_wifi_hint(scanned, found, board_wifi_reasons[i], associated);
    }
    if (strcmp(hint, "see_reason") == 0 && scanned && found && !associated && board_wifi_reason_count > 0U) {
        bool all_no_reply = true;
        for (uint32_t i = 0U; i < board_wifi_reason_count; i++) all_no_reply = all_no_reply && board_wifi_no_reply(board_wifi_reasons[i]);
        if (all_no_reply) hint = "no_auth_reply";
    }
    return hint;
}

/* After the wait ran out, the retries stop and one scan for the configured network shows whether the
 * board sees it, on which channel (2.4 GHz only), with which security and how strong. Neither the network's name nor its password is
 * printed. */
static void board_wifi_fail(const char *ssid) {
    board_wifi_retry = false;
    (void)esp_wifi_disconnect();
    wifi_scan_config_t scan = {.ssid = (uint8_t *)ssid, .show_hidden = true};
    wifi_ap_record_t record = {0};
    uint16_t seen = 0U;
    bool found = false;
    /* A connect still in progress refuses the scan once (ESP_ERR_WIFI_STATE); one more try after it settles. */
    esp_err_t started = esp_wifi_scan_start(&scan, true);
    if (started != ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        started = esp_wifi_scan_start(&scan, true);
    }
    const bool scanned = started == ESP_OK && esp_wifi_scan_get_ap_num(&seen) == ESP_OK;
    if (scanned && seen > 0U) {
        uint16_t one = 1U; /* the strongest; the call frees the rest of the list */
        found = esp_wifi_scan_get_ap_records(&one, &record) == ESP_OK && one == 1U;
    }
    const uint8_t reason = board_wifi_reason;
    const bool associated = board_wifi_associated;
    char reasons[BOARD_WIFI_REASONS * 4U + 1U] = ""; /* up to four values of at most three digits, comma-separated */
    for (uint32_t i = 0U; i < board_wifi_reason_count; i++) {
        const size_t used = strlen(reasons);
        (void)snprintf(reasons + used, sizeof(reasons) - used, "%s%u", i == 0U ? "" : ",", (unsigned)board_wifi_reasons[i]);
    }
    int8_t max_tx = 0; /* the TX power limit that took effect */
    if (esp_wifi_get_max_tx_power(&max_tx) != ESP_OK) max_tx = 0;
    printf("ONESAY_BOARD_WIFI_FAIL {\"scan\":\"%s\",\"ssid_found\":%s,\"access_points\":%u,\"channel\":%d,\"authmode\":\"%s\","
        "\"rssi\":%d,\"threshold\":\"%s\",\"associated\":%s,\"disconnects\":%" PRIu32 ",\"reason\":%u,\"first_reason\":%u,"
        "\"reasons\":[%s],\"pass_len\":%" PRIu32 ",\"max_tx_qdbm\":%d,\"reset\":\"%s\",\"hint\":\"%s\"}\n",
        scanned ? "ok" : "failed", found ? "true" : "false", (unsigned)seen, found ? (int)record.primary : 0,
        found ? board_auth_name(record.authmode) : "NONE", found ? (int)record.rssi : 0, board_auth_name(BOARD_WIFI_AUTH_MIN),
        associated ? "true" : "false", (uint32_t)board_wifi_disconnects, (unsigned)reason, (unsigned)board_wifi_first_reason,
        reasons, board_wifi_pass_len, (int)max_tx, board_reset_name(esp_reset_reason()),
        board_wifi_overall_hint(scanned, found, associated));
    fflush(stdout);
}

static onesay_err_t board_network_up(void) {
    /* Once per boot. A second call in the same boot reuses the network; a failed first bring-up
     * stays failed until a reset (ESP-IDF's Wi-Fi driver cannot be initialized twice). */
    static bool tried = false;
    static onesay_err_t result = ONESAY_ERR_WIFI_UNAVAILABLE;
    if (tried) return result;
    tried = true;
    result = board_network_bring_up();
    return result;
}

static onesay_err_t board_network_bring_up(void) {
    wifi_config_t wifi = {0};
    char ssid[sizeof(wifi.sta.ssid) + 1U] = {0}; /* Kept for the failure scan, which needs it NUL-terminated */
    if (!board_read("wifi_ssid", ssid, sizeof(ssid))) return ONESAY_ERR_WIFI_UNAVAILABLE;
    memcpy(wifi.sta.ssid, ssid, strlen(ssid));
    char password[65] = {0};
    if (board_read("wifi_pass", password, sizeof(password))) {
        memcpy(wifi.sta.password, password, strlen(password));
        wifi.sta.threshold.authmode = BOARD_WIFI_AUTH_MIN;
    }
    board_wifi_pass_len = (uint32_t)strlen(password);
    memset(password, 0, sizeof(password));
    board_wifi_events = xEventGroupCreate();
    const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    if (board_wifi_events == NULL || esp_netif_init() != ESP_OK || esp_event_loop_create_default() != ESP_OK ||
        esp_netif_create_default_wifi_sta() == NULL || esp_wifi_init(&init) != ESP_OK ||
        esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, board_wifi_event, NULL) != ESP_OK ||
        esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, board_wifi_event, NULL) != ESP_OK ||
        esp_wifi_set_mode(WIFI_MODE_STA) != ESP_OK || esp_wifi_set_ps(WIFI_PS_NONE) != ESP_OK ||
        esp_wifi_set_config(WIFI_IF_STA, &wifi) != ESP_OK || esp_wifi_start() != ESP_OK) {
        memset(&wifi, 0, sizeof(wifi));
        return ONESAY_ERR_WIFI_UNAVAILABLE;
    }
    memset(&wifi, 0, sizeof(wifi));
    if ((xEventGroupWaitBits(board_wifi_events, BOARD_WIFI_UP, pdFALSE, pdTRUE, pdMS_TO_TICKS(BOARD_WIFI_TIMEOUT_MS)) & BOARD_WIFI_UP) == 0U) {
        board_wifi_fail(ssid);
        memset(ssid, 0, sizeof(ssid));
        return ONESAY_ERR_WIFI_UNAVAILABLE;
    }
    memset(ssid, 0, sizeof(ssid));
    /* Modem power saving off, as LiveKit's examples: with it on, the access point holds downlink packets between beacons. 0 is none. */
    wifi_ps_type_t power_save = WIFI_PS_MIN_MODEM;
    const esp_err_t power_save_read = esp_wifi_get_ps(&power_save);
    printf("ONESAY_BOARD_WIFI {\"ps\":%d}\n", power_save_read == ESP_OK ? (int)power_save : -1); /* -1: not read */
    /* Your NTP server from NVS key ntp_server. Trusted time passes, even when it arrives just after the wait. */
    static char ntp_server[64] = "pool.ntp.org";
    (void)board_read("ntp_server", ntp_server, sizeof(ntp_server));
    esp_sntp_config_t sntp = ESP_NETIF_SNTP_DEFAULT_CONFIG(ntp_server);
    if (esp_netif_sntp_init(&sntp) != ESP_OK) return ONESAY_ERR_WIFI_UNAVAILABLE;
    (void)esp_netif_sntp_sync_wait(pdMS_TO_TICKS(BOARD_SNTP_TIMEOUT_MS));
    for (uint32_t waited = 0U; waited < 30U && time(NULL) < BOARD_MIN_TRUSTED_UNIX; waited++) vTaskDelay(pdMS_TO_TICKS(1000));
    if (time(NULL) < BOARD_MIN_TRUSTED_UNIX) return ONESAY_ERR_WIFI_UNAVAILABLE;
    return ONESAY_OK;
}

/* The bearer: one exchangeDeviceAccessToken with the Device secret from NVS, erased at once; its remaining life is printed once, in
 * content-free seconds, before the RTC phase's first Control call. The envelope reader is the one rtc_smoke uses. */
typedef struct {
    const char *at;
    const char *end;
} board_reader_t;

typedef struct {
    uint8_t *output;
    size_t capacity;
    size_t length;
    long long expires_unix;
} board_token_t;

static void board_skip(board_reader_t *reader) {
    while (reader->at < reader->end && (*reader->at == ' ' || *reader->at == '\t' || *reader->at == '\n' || *reader->at == '\r')) reader->at++;
}

static bool board_consume(board_reader_t *reader, char expected) {
    board_skip(reader);
    if (reader->at >= reader->end || *reader->at != expected) return false;
    reader->at++;
    return true;
}

static bool board_string(board_reader_t *reader, const char **value, size_t *length) {
    if (!board_consume(reader, '"')) return false;
    const char *const start = reader->at;
    while (reader->at < reader->end && *reader->at != '"') {
        const unsigned char c = (unsigned char)*reader->at;
        if (c < 0x20U || c == '\\' || c >= 0x80U) return false;
        reader->at++;
    }
    if (reader->at >= reader->end) return false;
    *value = start;
    *length = (size_t)(reader->at - start);
    reader->at++;
    return true;
}

static bool board_same(const char *value, size_t length, const char *expected) {
    return length == strlen(expected) && memcmp(value, expected, length) == 0;
}

static int board_digits(const char *value, size_t count) {
    int result = 0;
    for (size_t i = 0; i < count; i++) {
        if (value[i] < '0' || value[i] > '9') return -1;
        result = result * 10 + (value[i] - '0');
    }
    return result;
}

/* RFC 3339 with a Z offset to seconds since the epoch; anything else is unknown (-1), printed as such, never guessed. */
static long long board_expires_unix(const char *value, size_t length) {
    if (length < 20U || value[length - 1U] != 'Z' || value[4] != '-' || value[7] != '-' || value[10] != 'T') return -1;
    const int year = board_digits(value, 4U), month = board_digits(value + 5, 2U), day = board_digits(value + 8, 2U);
    const int hour = board_digits(value + 11, 2U), minute = board_digits(value + 14, 2U), second = board_digits(value + 17, 2U);
    if (year < 2026 || month < 1 || month > 12 || day < 1 || day > 31 || hour < 0 || minute < 0 || second < 0) return -1;
    /* Days from civil (Howard Hinnant's algorithm). */
    const int y = month <= 2 ? year - 1 : year;
    const int era = y / 400;
    const int yoe = y - era * 400;
    const int doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    const long long days = (long long)era * 146097 + doe - 719468;
    return days * 86400 + hour * 3600 + minute * 60 + second;
}

static onesay_err_t board_receive_token(void *context, const char *response, size_t length) {
    board_token_t *const token = context;
    board_reader_t reader = {response, response == NULL ? NULL : response + length};
    const char *key = NULL, *value = NULL, *access = NULL;
    size_t key_length = 0U, value_length = 0U, access_length = 0U;
    unsigned seen = 0U;
    if (response == NULL || !board_consume(&reader, '{') || !board_string(&reader, &key, &key_length) ||
        !board_same(key, key_length, "data") || !board_consume(&reader, ':') || !board_consume(&reader, '{')) return ONESAY_ERR_INVALID_ARG;
    for (unsigned field = 0U; field < 3U; field++) {
        if ((field > 0U && !board_consume(&reader, ',')) || !board_string(&reader, &key, &key_length) ||
            !board_consume(&reader, ':') || !board_string(&reader, &value, &value_length)) return ONESAY_ERR_INVALID_ARG;
        unsigned bit = 0U;
        if (board_same(key, key_length, "access_token")) {
            bit = 1U;
            access = value;
            access_length = value_length;
        } else if (board_same(key, key_length, "token_type") && board_same(value, value_length, "Bearer")) {
            bit = 2U;
        } else if (board_same(key, key_length, "expires_at")) {
            bit = 4U;
            token->expires_unix = board_expires_unix(value, value_length);
        }
        if (bit == 0U || (seen & bit) != 0U) return ONESAY_ERR_INVALID_ARG;
        seen |= bit;
    }
    if (!board_consume(&reader, '}') || !board_consume(&reader, '}')) return ONESAY_ERR_INVALID_ARG;
    board_skip(&reader);
    if (reader.at != reader.end || seen != 7U || access_length == 0U || access_length > token->capacity) return ONESAY_ERR_INVALID_ARG;
    memcpy(token->output, access, access_length);
    token->length = access_length;
    return ONESAY_OK;
}

/* The Device secret from NVS, for the one capability-report publish the example
 * makes right before a standing start (a report is fresh for 300 s). The example erases and frees it at once. */
/* The last successful report publish (monotonic us), kept across calls; the example reuses it for 240 s. */
static uint64_t board_report_published_us;
static onesay_err_t board_load_device_secret(void *context, uint8_t *output, size_t capacity, size_t *length) {
    (void)context;
    if (output == NULL || length == NULL) return ONESAY_ERR_INVALID_ARG;
    size_t secret_length = capacity;
    if (nvs_get_blob(board_store, "dev_secret", output, &secret_length) != ESP_OK || secret_length == 0U) {
        memset(output, 0, capacity);
        return ONESAY_ERR_AUTH;
    }
    *length = secret_length;
    return ONESAY_OK;
}

static onesay_err_t board_load_bearer(void *context, uint8_t *output, size_t capacity, size_t *length) {
    (void)context;
    /* As statics these two held 45,892 bytes of internal RAM for the whole call, and the call's TLS ran out (esp-aes). They are needed only for this
     * one exchange: the context in external RAM, the secret in internal, both erased and freed before the call goes on. */
    uint8_t *secret = heap_caps_malloc(ONESAY_CONTROL_ACCESS_TOKEN_BYTES, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    onesay_esp32_control_context_t *exchange = heap_caps_calloc(1U, sizeof(*exchange), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    size_t secret_length = ONESAY_CONTROL_ACCESS_TOKEN_BYTES;
    if (secret == NULL || exchange == NULL) {
        heap_caps_free(secret);
        heap_caps_free(exchange);
        return ONESAY_ERR_NO_MEMORY;
    }
    if (output == NULL || length == NULL || board_control_config == NULL ||
        nvs_get_blob(board_store, "dev_secret", secret, &secret_length) != ESP_OK || secret_length == 0U) {
        memset(secret, 0, ONESAY_CONTROL_ACCESS_TOKEN_BYTES);
        heap_caps_free(secret);
        heap_caps_free(exchange);
        return ONESAY_ERR_AUTH;
    }
    board_token_t token = {.output = output, .capacity = capacity, .length = 0U, .expires_unix = -1};
    onesay_err_t result = onesay_esp32_control_init(exchange, board_control_config);
    if (result == ONESAY_OK) {
        const onesay_esp32_control_request_t request = {.operation_id = "exchangeDeviceAccessToken",
            .bearer = secret, .bearer_length = secret_length, .body = "{}", .body_length = 2U};
        result = onesay_esp32_control_request(exchange, &request, board_receive_token, &token);
        const onesay_err_t closed = onesay_esp32_control_deinit(exchange);
        if (result == ONESAY_OK) result = closed;
    }
    memset(secret, 0, ONESAY_CONTROL_ACCESS_TOKEN_BYTES);
    memset(exchange, 0, sizeof(*exchange));
    heap_caps_free(secret);
    heap_caps_free(exchange);
    if (result != ONESAY_OK) {
        memset(output, 0, capacity);
        return result;
    }
    *length = token.length;
    const long long remaining = token.expires_unix < 0 ? -1 : token.expires_unix - (long long)time(NULL);
    printf("ONESAY_BOARD_BEARER_TTL seconds=%lld\n", remaining);
    fflush(stdout);
    return ONESAY_OK;
}

/* The console: the run-time Delegations and the Agent's output ID. */
static bool board_console_ready(void) {
    static bool installed = false;
    if (!installed) {
        usb_serial_jtag_driver_config_t driver = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
        driver.tx_buffer_size = 4096U; /* A request line stays readable while the level lines print. */
        if (usb_serial_jtag_driver_install(&driver) != ESP_OK) return false;
        usb_serial_jtag_vfs_use_driver();
        installed = true;
    }
    return true;
}

static bool board_read_line(uint32_t wait_ms, char *line, size_t capacity, size_t *used) {
    const TickType_t deadline = xTaskGetTickCount() + pdMS_TO_TICKS(wait_ms);
    *used = 0U;
    while (xTaskGetTickCount() < deadline) {
        uint8_t byte = 0;
        if (usb_serial_jtag_read_bytes(&byte, 1, pdMS_TO_TICKS(100)) != 1) continue;
        if (byte == '\r') continue;
        if (byte == '\n') return true;
        if (*used + 1U >= capacity) { *used = 0U; continue; }
        line[(*used)++] = (char)byte;
    }
    return false;
}

static bool board_crockford_id(const char *value, size_t length, const char *prefix) {
    const size_t prefix_length = strlen(prefix);
    if (length != prefix_length + 26U || memcmp(value, prefix, prefix_length) != 0) return false;
    const char *id = value + prefix_length;
    if (id[0] < '0' || id[0] > '7') return false;
    for (size_t i = 1U; i < 26U; i++) {
        const char c = id[i];
        if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'H') || c == 'J' || c == 'K' || c == 'M' || c == 'N' ||
              (c >= 'P' && c <= 'T') || (c >= 'V' && c <= 'Z'))) return false;
    }
    return true;
}

/* The next line that fully matches "<word> <prefix><26>"; any other line is ignored, so an echo is never taken as the ID. */
static onesay_err_t board_read_id(const char *word, const char *prefix, uint32_t wait_ms, char *output, size_t capacity, size_t *length) {
    char line[96] = {0};
    size_t used = 0U;
    const size_t word_length = strlen(word);
    const TickType_t deadline = xTaskGetTickCount() + pdMS_TO_TICKS(wait_ms);
    bool valid = false;
    while (!valid && xTaskGetTickCount() < deadline) {
        const uint32_t left = (uint32_t)pdTICKS_TO_MS(deadline - xTaskGetTickCount());
        if (!board_read_line(left, line, sizeof(line), &used)) break;
        /* The owner-side tool asks again when a request line reached it damaged. */
        if (used == 7U && memcmp(line, "reprint", 7U) == 0 && board_request_line[0] != '\0') {
            printf("%s\n", board_request_line);
            fflush(stdout);
            continue;
        }
        valid = used > word_length + 1U && memcmp(line, word, word_length) == 0 && line[word_length] == ' ' &&
            used - word_length - 1U < capacity && board_crockford_id(line + word_length + 1U, used - word_length - 1U, prefix);
    }
    if (valid) {
        *length = used - word_length - 1U;
        memcpy(output, line + word_length + 1U, *length);
    }
    memset(line, 0, sizeof(line));
    printf("ONESAY_BOARD_ID {\"for\":\"%s\",\"supplied\":%s}\n", word, valid ? "true" : "false");
    fflush(stdout);
    return valid ? ONESAY_OK : ONESAY_ERR_AUTH;
}

/* A cold Room answers 202 and the same key only replays it, so each retry is a new key with that key's own Consent. */
static onesay_err_t board_renew_connection(void *context, const onesay_action_rtc_connection_create_input_t *input, uint32_t wait_ms,
    char *delegation_id, size_t capacity, size_t *length) {
    (void)context;
    if (!board_console_ready()) return ONESAY_ERR_AUTH;
    board_key_slot_t *slot = NULL;
    for (size_t i = 0; i < BOARD_KEY_SLOTS && slot == NULL; i++) {
        if (strcmp(board_keys[i].operation, "createRTCConnection") == 0) slot = &board_keys[i];
    }
    if (slot == NULL) return ONESAY_ERR_INVALID_ARG;
    memcpy(slot->key, "boardkey", 8U);
    board_random_hex(slot->key + 8U, 32U);
    /* The example passes its configured wait as it is, and 0 here means its 35 s. */
    const uint32_t wait = wait_ms != 0U ? wait_ms : 35000U;
    const int used = snprintf(board_request_line, sizeof(board_request_line),
        "%s{\"action\":\"rtc.connection.create\",\"operation\":\"createRTCConnection\",\"idempotency_key\":\"%s\",\"wait_ms\":%" PRIu32 ",\"input\":"
        "{\"room_id\":\"%s\",\"app_session_id\":\"%s\"}}",
        BOARD_AUTHORIZATION_PREFIX, slot->key, wait, input->room_id, input->app_session_id);
    if (used <= 0 || (size_t)used >= sizeof(board_request_line)) return ONESAY_ERR_INVALID_ARG;
    printf("%s\n", board_request_line);
    fflush(stdout);
    const onesay_err_t answered = board_read_id("delegation", "dlg_", wait, delegation_id, capacity, length);
    memset(board_request_line, 0, sizeof(board_request_line));
    return answered;
}

/* The BOX-3 media port. codec_board's BOX-3 configuration opens one shared I2S clock at 16 kHz: four TDM input slots, two output
 * channels (as LiveKit's minimal example). esp_capture's AEC source cancels the echo and the
 * SDK's capture read pulls its frames. */
static esp_codec_dev_handle_t board_record;
static esp_codec_dev_handle_t board_playback;
/* The capture is esp_capture's own AEC source, created as LiveKit's examples/minimal creates
 * it (client-sdk-esp32 media.c:35-40 at fbf09edf27): the codec's 4 TDM slots, microphone and reference in slots 0 and 1, esp-sr's AFE
 * echo canceller on esp_capture's own threads, which LiveKit's system.c schedules. The SDK's capture read pulls its frames. */
static esp_capture_audio_src_if_t *board_aec_src;
static vad_handle_t board_vad;
static void board_vad_feed(const int16_t *clean, size_t count);
static bool board_capture_started; /* only the SDK's media threads call start, read and stop, never at once */
static atomic_bool board_capture_cancelled;
static atomic_uint_fast32_t board_capture_errors;
static atomic_uint_fast32_t board_capture_drops; /* always 0: this board layer has no ring; kept for the uplink line's shape */
static atomic_uint board_capture_underruns;
static atomic_uint_fast32_t board_capture_reads; /* reads that returned the microphone, for the once-a-second uplink line */
static atomic_uint_fast32_t board_audible_ms; /* board milliseconds of the last render write at BOARD_AUDIBLE_RMS or above; 0 none */
static uint32_t board_render_rate;
static uint8_t board_render_channels;
static int16_t board_render_out[BOARD_RENDER_FRAMES * BOARD_OUT_CHANNELS];

static onesay_err_t board_media_init(void) {
    set_codec_board_type("ESP32_S3_BOX_3");
    codec_init_cfg_t cfg = {.in_mode = CODEC_I2S_MODE_TDM, .in_use_tdm = true, .reuse_dev = false};
    const int init = init_codec(&cfg);
    board_record = get_record_handle();
    board_playback = get_playback_handle();
    esp_codec_dev_sample_info_t in_fs = {.bits_per_sample = 16, .channel = BOARD_IN_SLOTS,
        .channel_mask = ESP_CODEC_DEV_MAKE_CHANNEL_MASK(0) | ESP_CODEC_DEV_MAKE_CHANNEL_MASK(1) |
            ESP_CODEC_DEV_MAKE_CHANNEL_MASK(2) | ESP_CODEC_DEV_MAKE_CHANNEL_MASK(3), .sample_rate = BOARD_RATE};
    esp_codec_dev_sample_info_t out_fs = {.bits_per_sample = 16, .channel = BOARD_OUT_CHANNELS, .sample_rate = BOARD_RATE};
    (void)in_fs; /* the AEC source opens the record device itself at start, with its own 4-slot format (as upstream) */
    const int record_open = board_record != NULL ? ESP_CODEC_DEV_OK : -1;
    const int playback_open = board_playback != NULL ? esp_codec_dev_open(board_playback, &out_fs) : -1;
    if (playback_open == ESP_CODEC_DEV_OK) (void)esp_codec_dev_set_out_vol(board_playback, BOARD_SPEAKER_VOLUME);
    const int reference_input = 0; /* applied after the AEC source opens the record device, in board_capture_start */
    esp_capture_audio_aec_src_cfg_t aec_cfg = {
        .record_handle = board_record,
        .channel = 4,
        .channel_mask = 1 | 2
    };
    board_aec_src = board_record != NULL ? esp_capture_new_audio_aec_src(&aec_cfg) : NULL;
    const bool aec_open = board_aec_src != NULL && board_aec_src->open(board_aec_src) == ESP_CAPTURE_ERR_OK;
    /* Optional, off by default (barge_vad "1" in NVS turns it on): without it the call runs and only the barge-in timing is missing. */
    char barge_vad[4] = {0};
    board_vad = board_read("barge_vad", barge_vad, sizeof(barge_vad)) && strcmp(barge_vad, "1") == 0 ?
        vad_create_with_param(VAD_MODE_3, (int)BOARD_RATE, BOARD_VAD_FRAME_MS, BOARD_VAD_MIN_SPEECH_MS, BOARD_VAD_MIN_NOISE_MS) : NULL;
#if BOX3_AI_LABEL
    /* The AI mark is drawn here, once, before the network: a call never begins without it. label_lang in NVS: zh (the default), en or ja. */
    char label_lang[4] = {0};
    (void)board_read("label_lang", label_lang, sizeof(label_lang));
    const bool label = box3_ai_label_start(get_i2c_bus_handle(0), label_lang);
#else
    const bool label = true;
#endif
    const bool ready = init == 0 && record_open == ESP_CODEC_DEV_OK && playback_open == ESP_CODEC_DEV_OK && aec_open && label;
    printf("ONESAY_BOARD_MEDIA {\"init_codec\":%d,\"record_open\":%d,\"playback_open\":%d,\"speaker_volume\":%d,\"reference_input\":%d,\"aec\":%s,\"aec_source\":\"esp_capture\",\"vad\":%s,\"ready\":%s}\n",
        init, record_open, playback_open, BOARD_SPEAKER_VOLUME, reference_input, aec_open ? "true" : "false",
        board_vad != NULL ? "true" : "false", ready ? "true" : "false");
    fflush(stdout);
    return ready ? ONESAY_OK : ONESAY_ERR_AUDIO_CAPTURE;
}

static bool board_button_ready(void);
static bool board_button_down(void);


/* Content-free levels, the capture's only view of the room with nobody present: once a second, the RMS (dBFS) of slot 0 (the microphone),
 * slot 1 (the reference, so what the speaker was driven with) and the cancelled microphone. Numbers only; no audio leaves the board.
 * The raw slots come from a link-time wrapper of esp_codec_dev_read (the AEC source's own codec reads; upstream source stays as it is),
 * the cancelled level from the SDK's reads. LiveKit's examples/minimal measures no level: here the line runs only in a diagnostics
 * build or during the mic check, so a default call does no per-sample work for it. The sums are integers. */
#if CONFIG_BOX3_BOARD_DIAGNOSTICS
#define BOARD_LEVEL_DEFAULT true
#else
#define BOARD_LEVEL_DEFAULT false
#endif
static bool board_level_on = BOARD_LEVEL_DEFAULT;
#define BOARD_LEVEL_WINDOW_SAMPLES BOARD_RATE
static double board_level_db(double sum, uint32_t count) {
    if (count == 0U || sum <= 0.0) return -120.0;
    return 20.0 * log10(sqrt(sum / count) / 32768.0);
}
static double board_clean_db = -120.0; /* the last full second of cancelled microphone, written by the SDK's read only */
int __real_esp_codec_dev_read(esp_codec_dev_handle_t handle, void *data, int len);
int __wrap_esp_codec_dev_read(esp_codec_dev_handle_t handle, void *data, int len);
int __wrap_esp_codec_dev_read(esp_codec_dev_handle_t handle, void *data, int len) {
    const int result = __real_esp_codec_dev_read(handle, data, len);
    if (!board_level_on || result != ESP_CODEC_DEV_OK || handle != board_record || len <= 0) return result;
    static uint64_t mic_sum, ref_sum;
    static int32_t mic_peak, ref_peak; /* 32767 or 32768 is a clipped input */
    static uint32_t level_samples;
    const int16_t *tdm = data;
    const size_t frames = (size_t)len / (BOARD_CAPTURE_CHANNELS * sizeof(int16_t));
    for (size_t i = 0U; i < frames; i++) {
        const int16_t mic = tdm[i * BOARD_CAPTURE_CHANNELS], ref = tdm[i * BOARD_CAPTURE_CHANNELS + 1U]; /* microphone, then reference */
        mic_sum += (uint64_t)((int32_t)mic * mic);
        ref_sum += (uint64_t)((int32_t)ref * ref);
        mic_peak = MAX(mic_peak, abs((int32_t)mic));
        ref_peak = MAX(ref_peak, abs((int32_t)ref));
    }
    level_samples += (uint32_t)frames;
    if (level_samples >= BOARD_LEVEL_WINDOW_SAMPLES) {
        printf("ONESAY_BOARD_LEVEL {\"mic_db\":%.1f,\"ref_db\":%.1f,\"clean_db\":%.1f,\"mic_peak\":%ld,\"ref_peak\":%ld}\n", board_level_db((double)mic_sum, level_samples),
            board_level_db((double)ref_sum, level_samples), board_clean_db, (long)mic_peak, (long)ref_peak);
        fflush(stdout);
        mic_sum = ref_sum = 0U;
        mic_peak = ref_peak = 0;
        level_samples = 0U;
    }
    return result;
}

static atomic_bool board_mic_open, board_mic_opening;
static TickType_t board_mic_held_since;

/* The SDK's capture read only. Each onset of speech, once the microphone is open, marks a barge-in; the example ignores marks while the
 * Agent is silent, and keeps the first one while it speaks. The line is content-free: the board's milliseconds since boot, so a
 * host that knows when it played a voice can line the two up. */
static int16_t board_vad_frame[BOARD_VAD_FRAME_SAMPLES];
static size_t board_vad_fill;
static bool board_vad_speech, board_vad_skip;
static void board_vad_feed(const int16_t *clean, size_t count) {
    if (board_vad == NULL || !atomic_load(&board_mic_open)) return;
    const uint32_t audible = (uint32_t)atomic_load(&board_audible_ms);
    if (audible == 0U || (uint32_t)pdTICKS_TO_MS(xTaskGetTickCount()) - audible > BOARD_AUDIBLE_HOLD_MS) {
        board_vad_fill = 0U; /* the Agent is silent: no VAD work, and no stale frame joins the next reply's */
        board_vad_speech = false;
        return;
    }
    for (size_t done = 0U; done < count;) {
        const size_t take = MIN(count - done, BOARD_VAD_FRAME_SAMPLES - board_vad_fill);
        memcpy(&board_vad_frame[board_vad_fill], &clean[done], take * sizeof(int16_t));
        board_vad_fill += take;
        done += take;
        if (board_vad_fill < BOARD_VAD_FRAME_SAMPLES) break;
        board_vad_fill = 0U;
        board_vad_skip = !board_vad_skip;
        if (board_vad_skip) continue; /* every second frame */
        const bool speech = vad_process_with_trigger(board_vad, board_vad_frame) == VAD_SPEECH;
        if (speech && !board_vad_speech) {
            onesay_agent_call_mark_app_barge_in();
            printf("ONESAY_BOARD_VAD {\"speech\":true,\"board_ms\":%lu}\n", (unsigned long)pdTICKS_TO_MS(xTaskGetTickCount()));
            fflush(stdout);
        }
        board_vad_speech = speech;
    }
}

/* Once in a call: the chime, then the microphone. It runs on the render's first open, or on the capture's read at the bound. */
static void board_mic_ready(const char *reason) {
    if (atomic_exchange(&board_mic_opening, true)) return;
    static int16_t chime[BOARD_RENDER_FRAMES * BOARD_OUT_CHANNELS];
    for (uint32_t done = 0U; done < BOARD_CHIME_FRAMES;) {
        const uint32_t count = MIN(BOARD_CHIME_FRAMES - done, BOARD_RENDER_FRAMES);
        for (uint32_t i = 0U; i < count; i++) {
            const uint32_t at = done + i, left = BOARD_CHIME_FRAMES - at, edge = MIN(MIN(at, left), 80U); /* 5 ms fades, so no click */
            const int16_t value = (int16_t)(sin(2.0 * 3.14159265358979 * BOARD_CHIME_HZ * at / BOARD_RATE) * BOARD_CHIME_PEAK * edge / 80.0);
            chime[i * BOARD_OUT_CHANNELS] = value;
            chime[i * BOARD_OUT_CHANNELS + 1U] = value;
        }
        (void)esp_codec_dev_write(board_playback, chime, (int)(count * BOARD_OUT_CHANNELS * sizeof(int16_t)));
        done += count;
    }
    atomic_store(&board_mic_open, true);
    printf("ONESAY_BOARD_MIC_OPEN {\"reason\":\"%s\",\"held_ms\":%lu}\n", reason,
        (unsigned long)pdTICKS_TO_MS(xTaskGetTickCount() - board_mic_held_since));
    fflush(stdout);
}

static onesay_err_t board_capture_start(void *context) {
    (void)context;
    if (board_capture_started) return ONESAY_ERR_RESOURCE_BUSY;
    atomic_store(&board_capture_cancelled, false);
    atomic_store(&board_mic_open, false);
    atomic_store(&board_mic_opening, false);
    board_vad_fill = 0U; /* the capture task is not running yet */
    board_vad_speech = false;
    board_vad_skip = false;
    atomic_store(&board_audible_ms, 0U);
    if (board_vad != NULL) vad_reset_trigger(board_vad);
    board_mic_held_since = xTaskGetTickCount();
    /* As esp_capture drives a source: negotiate 16 kHz mono 16-bit, then start; the source opens the record device itself. */
    esp_capture_audio_info_t want = {.format_id = ESP_CAPTURE_FMT_ID_PCM, .sample_rate = BOARD_RATE, .channel = 1, .bits_per_sample = 16};
    esp_capture_audio_info_t got = {0};
    if (board_aec_src == NULL || board_aec_src->negotiate_caps(board_aec_src, &want, &got) != ESP_CAPTURE_ERR_OK ||
        got.sample_rate != BOARD_RATE || got.channel != 1U || got.bits_per_sample != 16U ||
        board_aec_src->start(board_aec_src) != ESP_CAPTURE_ERR_OK) {
        return ONESAY_ERR_AUDIO_CAPTURE;
    }
    /* The board's input gains (see BOARD_MICROPHONE_INPUT_DB): set once the source has opened the device. */
    if ((esp_codec_dev_set_in_channel_gain(board_record, BOARD_REFERENCE_INPUT_MASK, BOARD_REFERENCE_INPUT_DB) |
         esp_codec_dev_set_in_channel_gain(board_record, BOARD_MICROPHONE_INPUT_MASK, BOARD_MICROPHONE_INPUT_DB)) != ESP_CODEC_DEV_OK) {
        (void)board_aec_src->stop(board_aec_src);
        return ONESAY_ERR_AUDIO_CAPTURE;
    }
    board_capture_started = true;
    return ONESAY_OK;
}

/* Exactly sample_count samples, or a failure with none consumed: no partial success. The AEC source's read_frame fills the whole frame
 * (it waits on esp-sr's fetch, as under upstream's esp_capture). A failed read answers silence, counted: one error would end
 * esp_capture's source loop for the rest of the call (gmf_audio_src.c:117-124), with the call still up. Only cancel fails. */
static onesay_err_t board_capture_read(void *context, int16_t *samples, uint32_t sample_count, uint32_t timeout_ms) {
    (void)context;
    (void)timeout_ms; /* the source's own pace: about one AFE chunk at a time */
    const size_t bytes = sample_count * sizeof(int16_t);
    if (atomic_load(&board_capture_cancelled) || !board_capture_started) return ONESAY_ERR_AUDIO_CAPTURE;
    esp_capture_stream_frame_t frame = {.stream_type = ESP_CAPTURE_STREAM_TYPE_AUDIO, .data = (uint8_t *)samples, .size = (int)bytes};
    if (board_aec_src->read_frame(board_aec_src, &frame) != ESP_CAPTURE_ERR_OK || frame.size != (int)bytes) {
        memset(samples, 0, bytes);
        atomic_fetch_add(&board_capture_underruns, 1U);
        return ONESAY_OK;
    }
    atomic_fetch_add(&board_capture_reads, 1U);
    board_vad_feed(samples, sample_count);
    if (board_level_on) {
        static uint64_t clean_sum;
        static uint32_t clean_samples;
        for (uint32_t i = 0U; i < sample_count; i++) clean_sum += (uint64_t)((int32_t)samples[i] * samples[i]);
        clean_samples += sample_count;
        if (clean_samples >= BOARD_LEVEL_WINDOW_SAMPLES) {
            board_clean_db = board_level_db((double)clean_sum, clean_samples);
            clean_sum = 0U;
            clean_samples = 0U;
        }
    }
    if (!atomic_load(&board_mic_open)) {
        if (pdTICKS_TO_MS(xTaskGetTickCount() - board_mic_held_since) >= BOARD_MIC_HOLD_MAX_MS) board_mic_ready("bound");
        memset(samples, 0, bytes);
    }
    return ONESAY_OK;
}

static void board_capture_cancel(void *context) {
    (void)context;
    atomic_store(&board_capture_cancelled, true);
}

static void board_capture_stop(void *context) {
    (void)context;
    if (!board_capture_started) return;
    (void)board_aec_src->stop(board_aec_src); /* closes the record device, as upstream */
    board_capture_started = false;
    printf("ONESAY_BOARD_CAPTURE {\"read_errors\":%" PRIu32 ",\"drops\":%" PRIu32 ",\"underruns\":%u}\n",
        (uint32_t)atomic_load(&board_capture_errors), (uint32_t)atomic_load(&board_capture_drops), atomic_load(&board_capture_underruns));
    fflush(stdout);
}

/* The upstream's exact format is accepted only where one integer division reaches the codec's 16 kHz; anything else fails, as the
 * port's contract asks, rather than being resampled badly. */
static atomic_int board_render_peak;
static atomic_uint board_decoded_frames;
static onesay_err_t board_render_open(void *context, uint32_t sample_rate, uint8_t channels) {
    (void)context;
    if ((sample_rate != 16000U && sample_rate != 48000U) || channels == 0U || channels > 2U) return ONESAY_ERR_AUDIO_FORMAT;
    board_render_rate = sample_rate;
    board_render_channels = channels;
    printf("ONESAY_BOARD_RENDER {\"sample_rate\":%" PRIu32 ",\"channels\":%u}\n", sample_rate, (unsigned)channels);
    fflush(stdout);
    board_mic_ready("render");
    return ONESAY_OK;
}

static onesay_err_t board_render_write(void *context, const int16_t *samples, uint32_t frame_count, uint32_t pts_ms, uint32_t timeout_ms) {
    (void)context;
    (void)pts_ms;
    (void)timeout_ms;
    atomic_fetch_add(&board_decoded_frames, frame_count);
    const uint32_t ratio = board_render_rate / BOARD_RATE;
    if (samples == NULL || ratio == 0U || board_render_channels == 0U) return ONESAY_ERR_AUDIO_FORMAT;
    size_t produced = 0U, mono_count = 0U;
    uint64_t energy = 0U;
    for (uint32_t frame = 0U; frame + ratio <= frame_count; frame += ratio) {
        int32_t sum = 0;
        for (uint32_t i = 0U; i < ratio * board_render_channels; i++) sum += samples[frame * board_render_channels + i];
        const int16_t mono = (int16_t)(sum / (int32_t)(ratio * board_render_channels));
        const int magnitude = mono < 0 ? -(int)mono : (int)mono;
        if (magnitude > atomic_load(&board_render_peak)) atomic_store(&board_render_peak, magnitude);
        energy += (uint64_t)((int32_t)mono * mono);
        mono_count++;
        board_render_out[produced * BOARD_OUT_CHANNELS] = mono;
        board_render_out[produced * BOARD_OUT_CHANNELS + 1U] = mono;
        if (++produced == BOARD_RENDER_FRAMES) {
            if (esp_codec_dev_write(board_playback, board_render_out, (int)sizeof(board_render_out)) != ESP_CODEC_DEV_OK) return ONESAY_ERR_AUDIO_CAPTURE;
            produced = 0U;
        }
    }
    if (produced > 0U && esp_codec_dev_write(board_playback, board_render_out, (int)(produced * BOARD_OUT_CHANNELS * sizeof(int16_t))) != ESP_CODEC_DEV_OK) {
        return ONESAY_ERR_AUDIO_CAPTURE;
    }
    if (mono_count > 0U && energy >= (uint64_t)BOARD_AUDIBLE_RMS * BOARD_AUDIBLE_RMS * mono_count) {
        const uint32_t now = (uint32_t)pdTICKS_TO_MS(xTaskGetTickCount());
        atomic_store(&board_audible_ms, now != 0U ? now : 1U);
    }
    return ONESAY_OK;
}

static void board_render_cancel(void *context) { (void)context; }
static void board_render_close(void *context) { (void)context; board_render_rate = 0U; board_render_channels = 0U; }

#if CONFIG_BOX3_BOARD_DIAGNOSTICS
/* Media counts, printed by the monitor below: frames LiveKit hands to esp_peer to send, and Opus frames it hands to the renderer. Numbers only.
 * Link-time wrappers, as nothing upstream reports them; upstream source stays as it is. */
static atomic_uint board_tx_frames, board_rx_frames;
static atomic_uint_fast32_t board_rx_block_ms, board_rx_block_max_ms; /* ticks LiveKit's subscriber spent queueing packets for the decoder */
static atomic_uint_fast32_t board_rx_gap_max_ms; /* the longest wait for the next downlink packet, from one hand-over's end to the next's start */
static TickType_t board_rx_last_end; /* only LiveKit's subscriber task calls the wrapper */
int __real_esp_peer_send_audio(void *peer, void *info);
int __wrap_esp_peer_send_audio(void *peer, void *info);
int __wrap_esp_peer_send_audio(void *peer, void *info) { atomic_fetch_add(&board_tx_frames, 1U); return __real_esp_peer_send_audio(peer, info); }
int __real_av_render_add_audio_data(void *render, void *data);
int __wrap_av_render_add_audio_data(void *render, void *data);
int __wrap_av_render_add_audio_data(void *render, void *data) {
    atomic_fetch_add(&board_rx_frames, 1U);
    const TickType_t began = xTaskGetTickCount();
    if (board_rx_last_end != 0U) {
        const uint32_t gap = (uint32_t)pdTICKS_TO_MS(began - board_rx_last_end);
        if (gap > (uint32_t)atomic_load(&board_rx_gap_max_ms)) atomic_store(&board_rx_gap_max_ms, gap);
    }
    const int result = __real_av_render_add_audio_data(render, data);
    board_rx_last_end = xTaskGetTickCount();
    const uint32_t waited = (uint32_t)pdTICKS_TO_MS(board_rx_last_end - began);
    atomic_fetch_add(&board_rx_block_ms, waited);
    if (waited > (uint32_t)atomic_load(&board_rx_block_max_ms)) atomic_store(&board_rx_block_max_ms, waited);
    return result;
}
int __real_esp_peer_open(void *cfg, const void *ops, void **peer);
int __wrap_esp_peer_open(void *cfg, const void *ops, void **peer);
int __wrap_esp_peer_open(void *cfg, const void *ops, void **peer) {
    const int result = __real_esp_peer_open(cfg, ops, peer);
    printf("ONESAY_BOARD_PEER_OPEN {\"rc\":%d,\"internal_minimum\":%u}\n", result, (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
    fflush(stdout);
    return result;
}

/* Stack monitor: a task's name and its new minimum free stack, never an ID or a session value. */
#define BOARD_STACK_TASKS 40
static TaskStatus_t board_stack_status[BOARD_STACK_TASKS];
static TaskHandle_t board_stack_handle[BOARD_STACK_TASKS];
static uint32_t board_stack_minimum[BOARD_STACK_TASKS];
static size_t board_stack_known;
static unsigned board_tx_printed, board_rx_printed, board_media_ticks, board_uplink_ticks;
#if CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS
/* Each core's idle share over the last second: its idle task's run time against the elapsed run time. */
static configRUN_TIME_COUNTER_TYPE board_run_total, board_run_total_printed, board_idle_printed[2];
#define BOARD_RUN_TOTAL (&board_run_total)
#else
#define BOARD_RUN_TOTAL NULL
#endif

static void board_stack_monitor(void *unused) {
    (void)unused;
    for (;;) {
        const UBaseType_t count = uxTaskGetSystemState(board_stack_status, BOARD_STACK_TASKS, BOARD_RUN_TOTAL);
        for (UBaseType_t i = 0; i < count; i++) {
            const TaskStatus_t *task = &board_stack_status[i];
            const uint32_t free_bytes = (uint32_t)task->usStackHighWaterMark;
            size_t slot = 0U;
            while (slot < board_stack_known && board_stack_handle[slot] != task->xHandle) slot++;
            if (slot == board_stack_known) {
                if (board_stack_known == BOARD_STACK_TASKS) continue;
                board_stack_handle[slot] = task->xHandle;
                board_stack_minimum[slot] = UINT32_MAX;
                board_stack_known++;
            }
            if (board_stack_minimum[slot] == UINT32_MAX || free_bytes + 128U <= board_stack_minimum[slot]) {
                board_stack_minimum[slot] = free_bytes;
                printf("ONESAY_BOARD_STACK {\"task\":\"%.16s\",\"high_water_bytes\":%" PRIu32 "}\n", task->pcTaskName, free_bytes);
                fflush(stdout);
            }
        }
        const unsigned tx = atomic_load(&board_tx_frames), rx = atomic_load(&board_rx_frames);
        if ((tx != board_tx_printed || rx != board_rx_printed) && ++board_media_ticks >= 4U) {
            board_media_ticks = 0U; board_tx_printed = tx; board_rx_printed = rx;
            printf("ONESAY_BOARD_FRAMES {\"tx\":%u,\"rx\":%u,\"decoded\":%u,\"render_peak\":%d,\"underruns\":%u,\"tasks\":%u,\"internal_minimum\":%u}\n", tx, rx, atomic_load(&board_decoded_frames), atomic_exchange(&board_render_peak, 0), atomic_load(&board_capture_underruns), (unsigned)count, (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
            fflush(stdout);
        }
        /* The uplink once a second, cumulative: this task runs just above idle, so a late or missing line is itself starvation. */
        if (++board_uplink_ticks >= 2U) {
            board_uplink_ticks = 0U;
            const uint32_t now = (uint32_t)pdTICKS_TO_MS(xTaskGetTickCount()), audible = (uint32_t)atomic_load(&board_audible_ms);
            int idle_pct[2] = {-1, -1}; /* -1: not measured */
#if CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS
            const configRUN_TIME_COUNTER_TYPE elapsed = board_run_total - board_run_total_printed;
            for (UBaseType_t i = 0; i < count; i++) {
                const int core = strcmp(board_stack_status[i].pcTaskName, "IDLE0") == 0 ? 0 : strcmp(board_stack_status[i].pcTaskName, "IDLE1") == 0 ? 1 : -1;
                if (core < 0) continue;
                const configRUN_TIME_COUNTER_TYPE idle = board_stack_status[i].ulRunTimeCounter;
                if (board_run_total_printed != 0U && elapsed > 0U) idle_pct[core] = (int)((uint64_t)(idle - board_idle_printed[core]) * 100U / elapsed);
                board_idle_printed[core] = idle;
            }
            board_run_total_printed = board_run_total;
#endif
            printf("ONESAY_BOARD_UPLINK {\"t_ms\":%" PRIu32 ",\"capture_reads\":%" PRIu32 ",\"drops\":%" PRIu32 ",\"underruns\":%u,\"audible\":%d,"
                "\"rx\":%u,\"decoded\":%u,\"rx_block_ms\":%" PRIu32 ",\"rx_block_max_ms\":%" PRIu32 ",\"rx_gap_max_ms\":%" PRIu32 ",\"idle0_pct\":%d,\"idle1_pct\":%d}\n", now,
                (uint32_t)atomic_load(&board_capture_reads), (uint32_t)atomic_load(&board_capture_drops), atomic_load(&board_capture_underruns),
                audible != 0U && now - audible <= BOARD_AUDIBLE_HOLD_MS ? 1 : 0, atomic_load(&board_rx_frames), atomic_load(&board_decoded_frames),
                (uint32_t)atomic_load(&board_rx_block_ms), (uint32_t)atomic_exchange(&board_rx_block_max_ms, 0U),
                (uint32_t)atomic_exchange(&board_rx_gap_max_ms, 0U), idle_pct[0], idle_pct[1]);
            fflush(stdout);
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

#endif

/* Reads one NVS value; a missing one adds its key name (never a value) to the config line's list. */
static void board_note_missing(const char *key, char *missing, size_t missing_capacity) {
    const size_t used = strlen(missing);
    const int written = snprintf(missing + used, missing_capacity - used, "%s\"%s\"", used == 0U ? "" : ",", key);
    if (written < 0 || (size_t)written >= missing_capacity - used) missing[used] = '\0';
}

static bool board_need(const char *key, char *output, size_t capacity, char *missing, size_t missing_capacity) {
    if (board_read(key, output, capacity)) return true;
    board_note_missing(key, missing, missing_capacity);
    return false;
}

/* The BOX-3's BOOT button (GPIO 0, low when pressed), read only in the standing mode. */
static bool board_standing_mode; /* set by configure: agent_prof in NVS */
static onesay_err_t board_last_network = ONESAY_ERR_WIFI_UNAVAILABLE; /* set by configure */
static bool board_button_ready(void) {
    static bool configured = false;
    if (!configured) {
        const gpio_config_t io = {.pin_bit_mask = 1ULL << BOARD_NEXT_CALL_GPIO, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
        configured = gpio_config(&io) == ESP_OK;
    }
    return configured;
}

/* Pressed only after two low reads 50 ms apart (a bounce is one). */
static bool board_button_down(void) {
    if (gpio_get_level(BOARD_NEXT_CALL_GPIO) != 0) return false;
    vTaskDelay(pdMS_TO_TICKS(50));
    return gpio_get_level(BOARD_NEXT_CALL_GPIO) == 0;
}

/* agent_call's end_requested, polled every 100 ms during a standing call: BOOT hangs up (end "button"). */
static bool board_end_requested(void *context) {
    (void)context;
    return board_button_ready() && board_button_down();
}

/* Your firmware hook app_main calls after each summary. In the standing mode BOOT starts the next call. In the Human-started mode, or when
 * the network did not come up (it is brought up once per boot), it returns false and the board stops after one call: reset it. */
bool onesay_agent_call_wait_next_call(void) {
#if BOX3_AI_LABEL
    box3_ai_label_hide(); /* the call and its release are over */
#endif
    if (!board_standing_mode || board_last_network != ONESAY_OK || !board_button_ready()) return false;
    while (board_button_down()) vTaskDelay(pdMS_TO_TICKS(50)); /* the press that hung up must end first */
    printf("ONESAY_BOARD_NEXT_CALL press BOOT to start the next call\n");
    fflush(stdout);
    while (!board_button_down()) vTaskDelay(pdMS_TO_TICKS(50));
    while (board_button_down()) vTaskDelay(pdMS_TO_TICKS(50));
    return true;
}

/* The BOX-3's mute button cuts the microphone's data in hardware and stays on over a reset; the codec still answers, so nothing else shows it.
 * Read only: the board drives this pin. */
static void board_print_mute(void) {
    const gpio_config_t io = {.pin_bit_mask = 1ULL << BOARD_MUTE_GPIO, .mode = GPIO_MODE_INPUT};
    if (gpio_config(&io) != ESP_OK) return;
    const bool muted = gpio_get_level(BOARD_MUTE_GPIO) == 0;
    printf("ONESAY_BOARD_MUTE {\"muted\":%s}\n", muted ? "true" : "false");
    if (muted) printf("ONESAY_BOARD_HINT the mute button on top of the board is on: press it once and run the mic check again\n");
}

onesay_err_t onesay_agent_call_configure(onesay_agent_call_config_t *config) {
    if (config == NULL) return ONESAY_ERR_INVALID_ARG;
#if CONFIG_BOX3_BOARD_DIAGNOSTICS
    esp_log_level_set("onesay_control", ESP_LOG_INFO);
    /* Whether the one upstream subscribe request goes out, and when. It prints the track sid. */
    esp_log_level_set("livekit_engine", ESP_LOG_INFO);
    static bool monitor_started = false; /* Once per boot, not once per call */
    if (!monitor_started) monitor_started = xTaskCreate(board_stack_monitor, "board_stack", 3072, NULL, tskIDLE_PRIORITY + 1, NULL) == pdPASS;
#endif
    /* Never erase or reformat NVS: it holds your values. A partition that does not open fails closed. */
    static bool nvs_ready = false;
    if (!nvs_ready) nvs_ready = nvs_flash_init() == ESP_OK && nvs_open(BOARD_NAMESPACE, NVS_READWRITE, &board_store) == ESP_OK;
    if (!nvs_ready) {
        printf("ONESAY_BOARD_CONFIG {\"nvs\":false}\n");
        return ONESAY_ERR_INVALID_ARG;
    }
    /* The codec and the AEC source are set up once per boot; a later call reuses them. */
    static bool media_tried = false;
    static onesay_err_t media_result = ONESAY_ERR_AUDIO_CAPTURE;
    if (!media_tried) {
        media_tried = true;
#if BOX3_AI_LABEL_NOT_SET
        printf("ONESAY_BOARD_HINT CONFIG_ONESAY_AI_VOICE_LABEL is not set: the screen shows no AI mark (README.md)\n");
#endif
        media_result = board_media_init();
    }
    const onesay_err_t media = media_result;
    /* The mic check: with mic_check "1" in NVS the board only prints its levels for 30 s, and stops before any network or
     * Control call, so it costs nothing and needs no credential. */
    char mic_check[4] = {0};
    if (media == ONESAY_OK && board_read("mic_check", mic_check, sizeof(mic_check)) && board_mic_check_on(mic_check)) {
        printf("ONESAY_BOARD_MIC_CHECK {\"seconds\":30}\n");
        board_print_mute();
        fflush(stdout);
        board_level_on = true; /* the mic check prints its levels in any build; no call runs */
        const onesay_err_t started = board_capture_start(NULL);
        if (started != ONESAY_OK) return started;
        /* 30 s of reads at the SDK's 20 ms frame: the level line comes from the codec reads they cause. */
        for (uint32_t frames = 0U; frames < 1500U; frames++) {
            int16_t drain[320];
            (void)board_capture_read(NULL, drain, 320U, 40U);
        }
        board_capture_stop(NULL);
        printf("ONESAY_BOARD_MIC_CHECK {\"done\":true}\n");
        fflush(stdout);
        return ONESAY_ERR_INVALID_ARG; /* the mic_check key asks for no call: ends at configure, before any network or Control call */
    }
    const onesay_err_t network = media == ONESAY_OK ? board_network_up() : ONESAY_ERR_WIFI_UNAVAILABLE;
    board_last_network = network;
    onesay_esp32_control_config_t *control = &config->rtc_control;
    char environment[2] = {0}; control->environment = board_read("environment", environment, sizeof(environment)) && environment[0] == '0' ? ONESAY_ENVIRONMENT_CUSTOM : ONESAY_ENVIRONMENT_PRODUCTION; if (control->environment == ONESAY_ENVIRONMENT_PRODUCTION) printf("ONESAY_BOARD_ENVIRONMENT production: write 0 to the environment key to use your own URLs\n");
    /* With agent_prof in NVS the board starts the call itself under your standing Delegation (the
     * Agent profile to dispatch); it then needs no Room, AppSession or Delegation of its own and you start nothing. */
    const bool started = board_read("agent_prof", config->device_agent_profile, sizeof(config->device_agent_profile));
    board_standing_mode = started;
    /* Every key is read, so the config line names each missing one (names only, never values). */
    char missing[192] = "";
    char probe[33] = {0};
    bool values = true;
    values &= board_need("wifi_ssid", probe, sizeof(probe), missing, sizeof(missing));
    memset(probe, 0, sizeof(probe));
    size_t secret_size = 0U;
    /* dev_secret is a credential: named here, but not a missing value; the bearer step then answers ONESAY_ERR_AUTH (6). */
    if (nvs_get_blob(board_store, "dev_secret", NULL, &secret_size) != ESP_OK || secret_size == 0U) {
        board_note_missing("dev_secret", missing, sizeof(missing));
    }
    values &= board_need("dev_id", control->device_id, sizeof(control->device_id), missing, sizeof(missing));
    values &= board_need("prj_id", control->project_id, sizeof(control->project_id), missing, sizeof(missing));
    values &= board_need("penv_id", control->environment_id, sizeof(control->environment_id), missing, sizeof(missing));
    values &= board_need("app_id", control->application_id, sizeof(control->application_id), missing, sizeof(missing));
    values &= board_need("src_id", config->source_id, sizeof(config->source_id), missing, sizeof(missing));
    if (!started) {
        values &= board_need("room_id", config->rtc_connection.room_id, sizeof(config->rtc_connection.room_id), missing, sizeof(missing));
        values &= board_need("rtc_app_sess", config->rtc_connection.app_session_id, sizeof(config->rtc_connection.app_session_id),
            missing, sizeof(missing));
        values &= board_need("rtc_conn_dlg", board_conn_dlg, sizeof(board_conn_dlg), missing, sizeof(missing));
    }
    printf("ONESAY_BOARD_CONFIG {\"nvs\":true,\"mode\":\"%s\",\"media\":%d,\"network\":%d,\"utc_trusted\":%s,\"device_values\":%s,"
        "\"device_initiated\":%s,\"missing_keys\":[%s]}\n", started ? "standing" : "human", (int)media, (int)network,
        time(NULL) >= BOARD_MIN_TRUSTED_UNIX ? "true" : "false", values ? "true" : "false", started ? "true" : "false", missing);
    fflush(stdout);
    if (media != ONESAY_OK) return media;
    if (network != ONESAY_OK) return network;
    if (!values) return ONESAY_ERR_INVALID_ARG; /* a missing NVS key, named in the config line */
    control->certificate_bundle_attach = esp_crt_bundle_attach;
    control->request_timeout_ms = 30000U; /* A Control request once took about 8 s on this board, and a 10 s timeout could lose it after the server committed. */
    control->next_idempotency_key = board_next_key;
    board_control_config = control;
    config->load_rtc_bearer = board_load_bearer;
    if (!started) {
        config->rtc_connection_delegation_id = board_conn_dlg;
        config->renew_rtc_connection = board_renew_connection;
    } else {
        config->end_requested = board_end_requested; /* BOOT hangs up a standing call */
        config->load_device_secret = board_load_device_secret; /* A fresh report per start */
        config->report_published_us = &board_report_published_us; /* Reused for 240 s across calls */
    }
    config->authorization_wait_ms = 0U; /* the example's 35 s */
    config->capture = (onesay_rtc_capture_callbacks_t){.start = board_capture_start, .read = board_capture_read,
        .cancel = board_capture_cancel, .stop = board_capture_stop, .echo_cancelled = true};
    config->render = (onesay_rtc_render_callbacks_t){.open = board_render_open, .write = board_render_write,
        .cancel = board_render_cancel, .close = board_render_close};
    config->agent_idle_end_ms = BOARD_AGENT_IDLE_END_MS;
    config->room_device_and_agent_only = true; /* nobody else joins the Room; the Agent starts from your owner-side tool, or from the service when agent_prof is set */
    config->barge_in_optional = true; /* no button */
#if BOX3_AI_LABEL
    /* The call begins to connect right after this function, so the mark is on before it. It stays on over a reconnect and until the next-call step. */
    if (!box3_ai_label_show()) {
        printf("ONESAY_BOARD_HINT the screen's light did not go on: this build shows the AI mark in every call, so no call begins\n");
        return ONESAY_ERR_AUDIO_CAPTURE;
    }
#endif
    return ONESAY_OK;
}
