#ifndef ONESAY_INTERNAL_CONTROL_H
#define ONESAY_INTERNAL_CONTROL_H

#include "response.h"

/* One synchronous, bounded, canonical-origin request. Only the HTTP adapter
 * implements this private port; a test can link a substitute. */
onesay_err_t onesay_control_execute(onesay_esp32_control_context_t *context,
    const char *operation_id, const uint8_t *bearer, size_t bearer_length,
    const char *body, size_t body_length,
    const char *delegation_id, size_t delegation_id_length, const onesay_control_target_t *target,
    const onesay_control_target_t *secondary_target);

#endif
