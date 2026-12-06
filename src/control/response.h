#ifndef ONESAY_INTERNAL_CONTROL_RESPONSE_H
#define ONESAY_INTERNAL_CONTROL_RESPONSE_H

#include "onesay_esp32_control.h"

/* Private response primitives for the native Control HTTP adapter. */
#define ONESAY_CONTROL_JSON_TOKENS 256U
#define ONESAY_CONTROL_JSON_DEPTH 12U
typedef struct {
    char connection_id[ONESAY_MAX_RESOURCE_ID_BYTES];
    char ticket[ONESAY_MAX_TICKET_BYTES];
    char expires_at[40];
} onesay_control_connection_t;

/* Caller owns separate input/output buffers. Invalid replies clear all output. */
onesay_err_t onesay_control_decode_token(const char *message, size_t length, onesay_control_token_t *output);
onesay_err_t onesay_control_decode_provisioning(const char *message, size_t length,
    const onesay_esp32_control_config_t *scope, onesay_esp32_device_credential_t *output);
onesay_err_t onesay_control_decode_connection(const char *message, size_t length,
    onesay_environment_t environment, onesay_control_connection_t *output);
onesay_err_t onesay_control_decode_capabilities(const char *message, size_t length,
    const onesay_esp32_control_config_t *scope, bool audio_input);
onesay_err_t onesay_control_decode_error(const char *message, size_t length,
    int http_status, const char *request_id, onesay_esp32_control_error_t *output);

#endif
