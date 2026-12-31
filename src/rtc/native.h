#ifndef ONESAY_INTERNAL_RTC_NATIVE_H
#define ONESAY_INTERNAL_RTC_NATIVE_H

#include "onesay_esp32_rtc.h"
#include "admission.h"
#include "publication.h"
#include "pcm_source.h"
#include "pcm_render.h"
#include "livekit.h"
#include <stdatomic.h>

/* The time that has passed on your firmware's local clock, for the receive bounds. That clock may be the wall clock, which SNTP corrects in the
 * middle of a call: a step back is no time, never an error. `at` is the clock's own answer; 0 means that it has none. */
typedef struct {
    uint64_t at, elapsed;
} onesay_rtc_local_time_t;
static inline bool onesay_rtc_local_time_read(onesay_rtc_local_time_t *t,const onesay_rtc_packet_clock_t *clock) {
    const uint64_t at=clock->now_unix_ms(clock->context);
    if(!at)return false;
    if(at>t->at)t->elapsed+=at-t->at;
    t->at=at;return true;
}

typedef struct onesay_rtc_packet_owner onesay_rtc_packet_owner_t;
typedef struct onesay_rtc_stream_owner onesay_rtc_stream_owner_t;
typedef struct onesay_rtc_rpc_owner onesay_rtc_rpc_owner_t;

/* Internal only: the OneSay Source/media owner supplies actual official
 * capture/render objects. No opaque cast or native object enters the public API.
 * This is an audio-only binding, not a transport/media-engine interface. */
typedef struct {
    esp_capture_handle_t capturer;
    av_render_handle_t renderer;
    uint32_t sample_rate;
    uint8_t channel_count;
} onesay_rtc_native_audio_t;

struct onesay_esp32_rtc {
    onesay_rtc_admission_t admission;
    onesay_rtc_publication_t publication;
    onesay_rtc_pcm_source_t *capture;
    onesay_rtc_pcm_render_t *renderer;
    livekit_room_handle_t room;
    onesay_rtc_packet_owner_t *packets;
    onesay_rtc_stream_owner_t *streams;
    onesay_rtc_rpc_owner_t *rpc;
    atomic_int state;
    atomic_bool closed;
    atomic_bool native_live; /* The engine is not yet down */
    /* Livekit_failure_reason_t as the engine recorded it when it reported FAILED. */
    atomic_int failure_reason;
    bool connect_attempted;
    bool publication_attempted;
    /* The admission and publication came from one startDeviceAgentCall. */
    bool started_call;
};

/* Called once by the private audio/Source owner. This function does NOT produce
 * authorization: LiveKit publishes the stock default microphone (source MICROPHONE,
 * CONFIG_LK_PUB_AUDIO_TRACK_NAME) under the join token's grants. now_unix_ms is the
 * owner's wall clock; the server remains authoritative even for a malicious/incorrect
 * client clock. No source/media options can be switched after native construction. */
onesay_err_t onesay_rtc_native_connect(onesay_esp32_rtc_t *session,
    const onesay_rtc_native_audio_t *audio, uint64_t now_unix_ms);

#endif
