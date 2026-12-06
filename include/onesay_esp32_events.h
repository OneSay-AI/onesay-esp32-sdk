#ifndef ONESAY_ESP32_EVENTS_H
#define ONESAY_ESP32_EVENTS_H

#include <stddef.h>

#include "onesay_client.h"

#define ONESAY_ESP32_EVENT_TOKEN_LIMIT 96U
#define ONESAY_ESP32_EVENT_DEPTH_LIMIT 8U
#define ONESAY_ESP32_EVENT_MESSAGE_BYTES 2048U

onesay_err_t onesay_esp32_decode_event(
    const char *message,
    size_t message_length,
    onesay_event_t *event
);

onesay_err_t onesay_esp32_client_receive_text(
    void *client,
    const char *message,
    size_t message_length
);

#endif
