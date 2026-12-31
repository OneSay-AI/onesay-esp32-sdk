#ifndef ONESAY_ESP32_AGENTS_H
#define ONESAY_ESP32_AGENTS_H

#include "onesay_esp32_control.h"
#include "onesay_action_agent_execution_create_input.h"
#include "onesay_action_agent_execution_read_input.h"
#include "onesay_action_agent_execution_stop_input.h"
#include "onesay_rtc_connection_contract.h"

/* Explicit AgentExecution Control operations, independent of an RTC connection.
 * Current canonical admission is original Human/AppSession authority; this API
 * neither exchanges Device credentials nor enables Device/delegated execution.
 * Server Grant, Consent, selected inputs, budget and execution policy remain
 * authoritative. Room join/audio connect never dispatch an Agent implicitly.
 * No native job/session, Provider credential or scheduler is exposed or owned.
 *
 * One synchronous request per call; no retries, implicit Consent or redispatch.
 * Control supplies its existing stable idempotency key for create/stop, and
 * retains canonical last_error metadata. GET consumes no mutation key. Response
 * loss may leave the server outcome unknown: reconcile through canonical read,
 * never blindly create again. Borrowed bearer must remain valid and immutable
 * until return; no credential is persisted. Inputs are copied before callbacks.
 * Input/output/context storage must be separate and calls externally serialized.
 * Reentry on the same Control context is rejected. Output is cleared on failure.
 *
 * Output is the complete OneSay resource. Its playback field is retired and always null.
 * It is a server observation, not native execution success or remote hearing.
 * Preserve unknown/null/expiry; do not interpret local types as authorization. */
onesay_err_t onesay_esp32_agent_execution_create(onesay_esp32_control_context_t *control,
    const uint8_t *bearer, size_t bearer_length,
    const onesay_action_agent_execution_create_input_t *input,
    onesay_rtc_agent_execution_resource_t *output);

onesay_err_t onesay_esp32_agent_execution_get(onesay_esp32_control_context_t *control,
    const uint8_t *bearer, size_t bearer_length,
    const onesay_action_agent_execution_read_input_t *input,
    onesay_rtc_agent_execution_resource_t *output);

/* Stop requires current server stop authority, not a live RTC connection,
 * original input publication, create grant or available create budget.
 * Desired stopped is accepted intent; observed unknown remains unknown and
 * effective_stopped_at remains null until the server reports effective stop. */
onesay_err_t onesay_esp32_agent_execution_stop(onesay_esp32_control_context_t *control,
    const uint8_t *bearer, size_t bearer_length,
    const onesay_action_agent_execution_stop_input_t *input,
    onesay_rtc_agent_execution_resource_t *output);

#endif
