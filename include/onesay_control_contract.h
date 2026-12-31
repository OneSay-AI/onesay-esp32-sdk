/* Generated from OneSay canonical specs. Source SHA-256: b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_CONTROL_CONTRACT_H
#define ONESAY_CONTROL_CONTRACT_H
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#define ONESAY_CONTROL_ACCESS_TOKEN_MAX_LENGTH 8192U
#define ONESAY_CONTROL_DEVICE_SECRET_MIN_LENGTH 32U
#define ONESAY_CONTROL_DEVICE_SECRET_MAX_LENGTH 512U
#define ONESAY_CONTROL_PROVISIONING_CODE_MIN_LENGTH 16U
#define ONESAY_CONTROL_PROVISIONING_CODE_MAX_LENGTH 512U
static inline bool onesay_control_known_grant(const char *value) {
    static const char *const grants[] = {"organization.read", "organization.manage", "capability.read", "project.read", "project.manage", "application.read", "application.manage", "credential.create", "credential.read", "credential.revoke", "integration.connection.create", "integration.connection.read", "integration.connection.revoke", "device.create", "device.read", "device.update", "device.capabilities.publish", "device.revoke", "room.read", "room.create", "room.close", "participant.read", "source.create", "source.read", "source.use", "task.dictation.create", "task.rtc.transcription.create", "task.read", "task.cancel", "context_snapshot.create", "context_snapshot.read", "artifact.read", "artifact.use", "artifact.subscribe", "logs.read", "delegation.create", "delegation.read", "delegation.revoke", "application.requirements.read", "application.compatibility.read", "app.session.create", "app.session.read", "app.session.close", "app.session.revoke", "app.session.capabilities.read", "agent.execution.create", "agent.execution.read", "agent.execution.stop", "agent_sandbox.read", "agent_sandbox.start", "agent_sandbox.stop", "agent_sandbox.action.approve", "billing.purchase", "billing.read", "agent.avatar.read", "inbox.manage", "artifact.summary.create", "agent.call.start", "inbox.read", "voice_widget.manage", "voice_widget.read", "commerce.catalog.manage", "commerce.catalog.read", "commerce.order.create", "commerce.order.manage", "commerce.order.read", "pay.order.open", "pay.order.read", "device.configuration.read", "device.configuration.update", "livekit.room_join", "livekit.publish:microphone", "livekit.publish:camera", "livekit.publish:screen_share", "livekit.publish:screen_share_audio", "livekit.subscribe", "livekit.publish_data", "livekit.update_own_metadata", "livekit.agent_dispatch", "agent.definition.read", "agent.definition.manage", "agent.control.say", "webhook.manage", "agent.profile.read", "agent.profile.update", "desktop_device.connect", "device_tool.read", "device_tool.write"};
    if (value == NULL) return false;
    for (size_t index = 0U; index < sizeof(grants) / sizeof(grants[0]); index++) {
        if (strcmp(value, grants[index]) == 0) return true;
    }
    return false;
}
typedef struct {
    const char *operation_id;
    const char *method;
    const char *path;
    bool auth_required;
    bool idempotency_required;
    int success_status;
    const char *path_parameter;
    const char *resource_prefix;
    const char *secondary_path_parameter;
    const char *secondary_resource_prefix;
} onesay_control_operation_t;
static inline const onesay_control_operation_t *onesay_control_operation_find(const char *operation_id) {
    static const onesay_control_operation_t operations[] = {
        {"publishDeviceCapabilities", "PUT", "/devices/{device_id}/capabilities", true, true, 200, "device_id", "dev_", NULL, NULL},
        {"exchangeDeviceAccessToken", "POST", "/device-access-tokens", true, true, 200, NULL, NULL, NULL, NULL},
        {"exchangeDeviceProvisioningCode", "POST", "/device-provisioning/exchange", false, true, 200, NULL, NULL, NULL, NULL},
        {"getDeviceAgentCall", "GET", "/devices/{device_id}/agent-calls", true, false, 200, "device_id", "dev_", NULL, NULL},
        {"startDeviceAgentCall", "POST", "/devices/{device_id}/agent-calls", true, true, 201, "device_id", "dev_", NULL, NULL},
        {"createRoom", "POST", "/rooms", true, true, 201, NULL, NULL, NULL, NULL},
        {"closeRoom", "POST", "/rooms/{room_id}/close", true, true, 200, "room_id", "room_", NULL, NULL},
        {"createRealtimeConnection", "POST", "/realtime/connections", true, true, 201, NULL, NULL, NULL, NULL},
        {"resumeRealtimeConnection", "POST", "/realtime/connections/resume", true, true, 200, NULL, NULL, NULL, NULL},
        {"cancelTask", "POST", "/tasks/{task_id}/cancel", true, true, 200, "task_id", "task_", NULL, NULL},
        {"createAppSession", "POST", "/app-sessions", true, true, 201, NULL, NULL, NULL, NULL},
        {"closeAppSession", "POST", "/app-sessions/{app_session_id}/close", true, true, 200, "app_session_id", "appsess_", NULL, NULL},
        {"revokeAppSession", "POST", "/app-sessions/{app_session_id}/revoke", true, true, 200, "app_session_id", "appsess_", NULL, NULL},
        {"createDelegation", "POST", "/delegations", true, true, 201, NULL, NULL, NULL, NULL},
        {"revokeDelegation", "POST", "/delegations/{delegation_id}/revoke", true, true, 200, "delegation_id", "dlg_", NULL, NULL},
        {"createRTCConnection", "POST", "/rtc/connections", true, true, 201, NULL, NULL, NULL, NULL},
        {"getRTCConnection", "GET", "/rtc/connections/{connection_id}", true, false, 200, "connection_id", "conn_", NULL, NULL},
        {"revokeRTCConnection", "POST", "/rtc/connections/{connection_id}/revoke", true, true, 200, "connection_id", "conn_", NULL, NULL},
        {"endRTCPublication", "POST", "/rooms/{room_id}/rtc/publications/{publication_id}/end", true, true, 200, "room_id", "room_", "publication_id", "pub_"},
        {"createAgentExecution", "POST", "/rooms/{room_id}/agent-executions", true, true, 201, "room_id", "room_", NULL, NULL},
        {"getAgentExecution", "GET", "/rooms/{room_id}/agent-executions/{agent_execution_id}", true, false, 200, "room_id", "room_", "agent_execution_id", "aexec_"},
        {"stopAgentExecution", "POST", "/rooms/{room_id}/agent-executions/{agent_execution_id}/stop", true, true, 200, "room_id", "room_", "agent_execution_id", "aexec_"},
    };
    size_t index;
    if (operation_id == NULL) return NULL;
    for (index = 0U; index < sizeof(operations) / sizeof(operations[0]); index++) {
        if (strcmp(operation_id, operations[index].operation_id) == 0) return &operations[index];
    }
    return NULL;
}
typedef struct {
    const char *code;
    const char *category;
    int http_status;
    bool retryable;
} onesay_control_error_definition_t;
static inline const onesay_control_error_definition_t *onesay_control_error_find(const char *code) {
    static const onesay_control_error_definition_t errors[] = {
        {"authentication_required", "authentication", 401, false},
        {"token_invalid", "authentication", 401, false},
        {"token_expired", "authentication", 401, false},
        {"token_audience_invalid", "authentication", 401, false},
        {"credential_revoked", "authentication", 401, false},
        {"credential_expired", "authentication", 401, false},
        {"ticket_invalid", "authentication", 401, false},
        {"ticket_expired", "authentication", 401, false},
        {"ticket_consumed", "authentication", 409, false},
        {"grant_missing", "authorization", 403, false},
        {"resource_owner_mismatch", "authorization", 403, false},
        {"project_environment_mismatch", "authorization", 403, false},
        {"principal_suspended", "authorization", 403, false},
        {"device_revoked", "authorization", 403, false},
        {"resource_not_found", "resource", 404, false},
        {"resource_state_invalid", "resource", 409, false},
        {"room_closed", "resource", 409, false},
        {"participant_limit_reached", "resource", 409, false},
        {"source_not_found", "resource", 404, false},
        {"signal_not_found", "resource", 404, false},
        {"artifact_not_found", "resource", 404, false},
        {"artifact_unavailable", "resource", 409, false},
        {"task_input_invalid", "validation", 422, false},
        {"task_profile_input_unsupported", "validation", 422, false},
        {"task_not_found", "resource", 404, false},
        {"idempotency_conflict", "request", 409, false},
        {"protocol_version_unsupported", "protocol", 400, false},
        {"message_invalid", "protocol", 400, false},
        {"message_id_conflict", "protocol", 409, false},
        {"frame_invalid", "protocol", 400, false},
        {"frame_too_large", "protocol", 413, false},
        {"audio_format_unsupported", "protocol", 415, false},
        {"sequence_gap", "protocol", 409, true},
        {"protocol_sequence_conflict", "protocol", 409, false},
        {"resume_state_expired", "protocol", 410, false},
        {"heartbeat_timeout", "protocol", 408, true},
        {"task_cancelled", "task_provider", 409, false},
        {"task_timeout", "task_provider", 504, true},
        {"no_speech", "task_provider", 422, false},
        {"provider_unavailable", "task_provider", 503, true},
        {"provider_timeout", "task_provider", 504, true},
        {"provider_authentication_failed", "task_provider", 502, false},
        {"provider_rate_limited", "task_provider", 503, true},
        {"provider_invalid_response", "task_provider", 502, true},
        {"quota_exceeded", "quota_rate", 429, false},
        {"rate_limited", "quota_rate", 429, true},
        {"budget_exceeded", "quota_rate", 429, false},
        {"reservation_failed", "quota_rate", 409, true},
        {"usage_pipeline_unavailable", "quota_rate", 503, true},
        {"delegation_required", "agent", 403, false},
        {"delegation_expired", "agent", 410, false},
        {"delegation_revoked", "agent", 403, false},
        {"delegation_scope_exceeded", "agent", 403, false},
        {"consent_required", "agent", 409, false},
        {"consent_denied", "agent", 403, false},
        {"consent_request_mismatch", "agent", 409, false},
        {"client_buffer_overflow", "client_esp32", 0, false},
        {"client_audio_capture_failed", "client_esp32", 0, true},
        {"client_network_unavailable", "client_esp32", 0, true},
        {"client_no_memory", "client_esp32", 0, false},
        {"resource_busy", "client_esp32", 0, true},
        {"client_permission_denied", "client_esp32", 0, false},
        {"client_device_not_found", "client_esp32", 0, false},
        {"application_requirements_missing", "resource", 409, false},
        {"application_incompatible", "resource", 409, false},
        {"capability_revision_conflict", "resource", 409, false},
        {"capability_registry_mismatch", "protocol", 409, false},
        {"capability_evidence_invalid", "resource", 409, false},
        {"capability_authority_unavailable", "resource", 503, true},
        {"authority_revision_exhausted", "resource", 409, false},
        {"app_session_expired", "resource", 410, false},
        {"app_session_revoked", "authorization", 403, false},
        {"app_session_closed", "resource", 409, false},
        {"device_capability_report_missing", "resource", 409, false},
        {"device_capability_report_stale", "resource", 409, false},
        {"device_capability_unavailable", "resource", 409, false},
        {"service_unavailable", "resource", 503, true},
        {"capability_not_enabled", "resource", 403, false},
        {"billing_product_unavailable", "resource", 404, false},
        {"billing_provider_unavailable", "task_provider", 503, true},
        {"billing_refund_exceeds_remaining", "resource", 409, false},
        {"catalog_draft_stale", "resource", 409, false},
        {"order_revision_stale", "resource", 409, false},
        {"order_quote_stale", "resource", 409, false},
        {"device_configuration_version_stale", "resource", 409, false},
        {"device_configuration_invalid", "validation", 422, false},
        {"board_not_enabled", "authorization", 403, false},
        {"content_blocked", "task_provider", 422, false},
        {"agent_busy", "resource", 409, true},
        {"agent_execution_not_active", "resource", 409, false},
        {"agent_verbatim_speech_unsupported", "resource", 409, false},
        {"agent_output_disabled", "resource", 409, false},
        {"agent_control_timeout", "task_provider", 504, true},
        {"agent_control_unsupported", "resource", 409, false},
        {"device_already_claimed", "resource", 409, false},
        {"pairing_code_invalid", "validation", 400, false},
        {"pairing_session_expired", "resource", 410, false},
        {"agent_profile_version_stale", "resource", 409, false},
        {"agent_profile_invalid", "validation", 422, false},
        {"agent_profile_binding_requires_republish", "resource", 409, false},
        {"visitor_busy", "quota_rate", 429, false},
        {"capacity_busy", "quota_rate", 429, true},
        {"sandbox_not_configured", "resource", 503, false},
        {"no_active_turn", "resource", 409, false},
        {"capacity_exceeded", "resource", 409, false},
        {"unsupported_content", "request", 409, false},
        {"acl_list_full", "resource", 409, false},
        {"memory_backend_unavailable", "validation", 422, false},
        {"memory_config_invalid", "validation", 422, false},
        {"memory_config_unsupported", "validation", 422, false},
        {"device_tool_revision_stale", "resource", 409, false},
    };
    if (code == NULL) return NULL;
    for (size_t index = 0U; index < sizeof(errors) / sizeof(errors[0]); index++) {
        if (strcmp(code, errors[index].code) == 0) return &errors[index];
    }
    return NULL;
}
#endif
