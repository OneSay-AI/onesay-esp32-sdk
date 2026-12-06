/* Generated from canonical Delegation specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_INTERNAL_DELEGATION_DIGEST_H
#define ONESAY_INTERNAL_DELEGATION_DIGEST_H
#include "delegation_relations_internal.h"
#include "contract_crypto_internal.h"

static const char dc_binding_prefix[] = "onesay.delegation.binding.v1\n";
static const char dc_execution_prefix[] = "onesay.consent.execution.v1\n";
typedef struct { const onesay_delegation_create_delegation_request_t *request; const onesay_delegation_binding_t *binding; } dc_binding_input;
static inline bool dc_emit_action(cc_writer *writer, const onesay_delegation_binding_t *value) {
    if (!cc_put(writer, "{\"action_id\":", 13U)) { return false; } if (!cc_string(writer, value->action_id, sizeof(value->action_id))) { return false; } if (!cc_put(writer, ",\"input\":", 9U)) { return false; }
if (strcmp(value->action_id, "room.create") == 0) { if (!dc_emit_ActionRoomCreateInput(writer, &value->action_input.room_create)) return false; }
else if (strcmp(value->action_id, "room.close") == 0) { if (!dc_emit_ActionRoomCloseInput(writer, &value->action_input.room_close)) return false; }
else if (strcmp(value->action_id, "signal.open") == 0) { if (!dc_emit_ActionSignalOpenInput(writer, &value->action_input.signal_open)) return false; }
else if (strcmp(value->action_id, "task.cancel") == 0) { if (!dc_emit_ActionTaskCancelInput(writer, &value->action_input.task_cancel)) return false; }
else if (strcmp(value->action_id, "app.session.create") == 0) { if (!dc_emit_ActionAppSessionCreateInput(writer, &value->action_input.app_session_create)) return false; }
else if (strcmp(value->action_id, "app.session.close") == 0) { if (!dc_emit_ActionAppSessionCloseInput(writer, &value->action_input.app_session_close)) return false; }
else if (strcmp(value->action_id, "app.session.revoke") == 0) { if (!dc_emit_ActionAppSessionRevokeInput(writer, &value->action_input.app_session_revoke)) return false; }
else if (strcmp(value->action_id, "rtc.connection.create") == 0) { if (!dc_emit_ActionRtcConnectionCreateInput(writer, &value->action_input.rtc_connection_create)) return false; }
else if (strcmp(value->action_id, "rtc.connection.revoke") == 0) { if (!dc_emit_ActionRtcConnectionRevokeInput(writer, &value->action_input.rtc_connection_revoke)) return false; }
else if (strcmp(value->action_id, "rtc.publication.end") == 0) { if (!dc_emit_ActionRtcPublicationEndInput(writer, &value->action_input.rtc_publication_end)) return false; }
else if (strcmp(value->action_id, "agent_sandbox.start") == 0) { if (!dc_emit_ActionAgent_sandboxStartInput(writer, &value->action_input.agent_sandbox_start)) return false; }
else if (strcmp(value->action_id, "agent_sandbox.stop") == 0) { if (!dc_emit_ActionAgent_sandboxStopInput(writer, &value->action_input.agent_sandbox_stop)) return false; }
else if (strcmp(value->action_id, "agent_sandbox.action.approve") == 0) { if (!dc_emit_ActionAgent_sandboxActionApproveInput(writer, &value->action_input.agent_sandbox_action_approve)) return false; }
else return false;
if (!cc_put(writer, "}", 1U)) { return false; }
    return true;
}
static inline bool dc_emit_binding_input(cc_writer *writer, const void *raw) {
    const dc_binding_input *value = (const dc_binding_input *)raw;
    const onesay_delegation_create_delegation_request_t *request = value->request;
    const onesay_delegation_binding_t *binding = value->binding;
    return cc_put(writer, "{\"action\":", sizeof("{\"action\":") - 1U) && dc_emit_action(writer, binding) &&
        cc_put(writer, ",\"environment_id\":", sizeof(",\"environment_id\":") - 1U) && cc_string(writer, request->environment_id, sizeof(request->environment_id)) &&
        cc_put(writer, ",\"organization_id\":", sizeof(",\"organization_id\":") - 1U) && cc_string(writer, request->organization_id, sizeof(request->organization_id)) &&
        cc_put(writer, ",\"project_id\":", sizeof(",\"project_id\":") - 1U) && cc_string(writer, request->project_id, sizeof(request->project_id)) &&
        cc_put(writer, ",\"resource\":{\"id\":", sizeof(",\"resource\":{\"id\":") - 1U) && cc_string(writer, binding->resource.id, sizeof(binding->resource.id)) &&
        cc_put(writer, ",\"type\":", sizeof(",\"type\":") - 1U) && cc_string(writer, binding->resource.type, sizeof(binding->resource.type)) && cc_put(writer, "}}", 2U);
}
static inline bool dc_snapshots(const onesay_delegation_create_delegation_request_t *request, dc_scratch *scratch,
    const onesay_contract_sha256_t *crypto, onesay_delegation_binding_snapshots_t *output) {
    size_t index;
    output->count = request->bindings.count;
    for (index = 0U; index < request->bindings.count; index++) {
        onesay_delegation_binding_t *binding = &scratch->current;
        onesay_delegation_binding_snapshot_t *snapshot = &output->items[index];
        dc_binding_input input = {request, binding};
        *binding = request->bindings.items[index];
        if (!dc_normalize(binding, request->project_id, request->environment_id)) return false;
        memcpy(snapshot->action_id, binding->action_id, sizeof(snapshot->action_id));
        memcpy(&snapshot->resource, &binding->resource, sizeof(snapshot->resource));
        if (strcmp(binding->action_id, "room.create") == 0) {
 snapshot->required_grants.count = 1U;
 memcpy(snapshot->required_grants.items[0], "room.create", sizeof("room.create"));
} else if (strcmp(binding->action_id, "room.close") == 0) {
 snapshot->required_grants.count = 1U;
 memcpy(snapshot->required_grants.items[0], "room.close", sizeof("room.close"));
} else if (strcmp(binding->action_id, "signal.open") == 0) {
 snapshot->required_grants.count = 2U;
 memcpy(snapshot->required_grants.items[0], "livekit.publish:microphone", sizeof("livekit.publish:microphone"));
memcpy(snapshot->required_grants.items[1], "source.use", sizeof("source.use"));
} else if (strcmp(binding->action_id, "task.cancel") == 0) {
 snapshot->required_grants.count = 1U;
 memcpy(snapshot->required_grants.items[0], "task.cancel", sizeof("task.cancel"));
} else if (strcmp(binding->action_id, "app.session.create") == 0) {
 snapshot->required_grants.count = 1U;
 memcpy(snapshot->required_grants.items[0], "app.session.create", sizeof("app.session.create"));
} else if (strcmp(binding->action_id, "app.session.close") == 0) {
 snapshot->required_grants.count = 1U;
 memcpy(snapshot->required_grants.items[0], "app.session.close", sizeof("app.session.close"));
} else if (strcmp(binding->action_id, "app.session.revoke") == 0) {
 snapshot->required_grants.count = 1U;
 memcpy(snapshot->required_grants.items[0], "app.session.revoke", sizeof("app.session.revoke"));
} else if (strcmp(binding->action_id, "rtc.connection.create") == 0) {
 snapshot->required_grants.count = 1U;
 memcpy(snapshot->required_grants.items[0], "livekit.room_join", sizeof("livekit.room_join"));
} else if (strcmp(binding->action_id, "rtc.connection.revoke") == 0) {
 snapshot->required_grants.count = 1U;
 memcpy(snapshot->required_grants.items[0], "livekit.room_join", sizeof("livekit.room_join"));
} else if (strcmp(binding->action_id, "rtc.publication.end") == 0) {
 snapshot->required_grants.count = 1U;
 memcpy(snapshot->required_grants.items[0], "livekit.room_join", sizeof("livekit.room_join"));
} else if (strcmp(binding->action_id, "agent_sandbox.start") == 0) {
 snapshot->required_grants.count = 1U;
 memcpy(snapshot->required_grants.items[0], "agent_sandbox.start", sizeof("agent_sandbox.start"));
} else if (strcmp(binding->action_id, "agent_sandbox.stop") == 0) {
 snapshot->required_grants.count = 1U;
 memcpy(snapshot->required_grants.items[0], "agent_sandbox.stop", sizeof("agent_sandbox.stop"));
} else if (strcmp(binding->action_id, "agent_sandbox.action.approve") == 0) {
 snapshot->required_grants.count = 1U;
 memcpy(snapshot->required_grants.items[0], "agent_sandbox.action.approve", sizeof("agent_sandbox.action.approve"));
} else return false;
        if (!onesay_contract_hash_canonical(dc_binding_prefix, sizeof(dc_binding_prefix) - 1U, dc_emit_binding_input, &input, crypto,
            snapshot->action_input_digest, sizeof(snapshot->action_input_digest))) return false;
    }
    return true;
}

#include "onesay_http_idempotency.h"
static inline bool dc_message_identity_valid(const char *value, size_t length) {
 size_t i;
 if (!value || length < 5U || length > 128U || memcmp(value, "msg_", 4U) != 0) return false;
 for (i=4U; i<length; i++) if (!value[i] || !strchr("0123456789abcdefghijklmnopqrstuvwxyz", (unsigned char)value[i])) return false;
 return true;
}
typedef struct { char operation_id[30 + 1U]; char actor_id[31]; char key[255 + 1U]; size_t key_length; } dc_execution_input;
static inline bool dc_execution_input_copy(const char *operation_id, size_t operation_length, const char *actor_id, size_t actor_length,
    const char *key, size_t key_length, dc_execution_input *input) {
    if (operation_length >= sizeof(input->operation_id) || actor_length != sizeof(input->actor_id) - 1U || key_length >= sizeof(input->key)) return false;
    memcpy(input->operation_id, operation_id, operation_length);
    memcpy(input->actor_id, actor_id, actor_length);
    /* Operation and actor are counted ingress bytes; embedded NUL must never
     * turn a longer invalid selector into an admitted prefix. */
    if (strlen(input->operation_id) != operation_length || strlen(input->actor_id) != actor_length) return false;
    if (strcmp(input->operation_id, "createDelegation") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "usr_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "revokeDelegation") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "usr_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "createStandingDelegation") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "usr_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "revokeStandingDelegation") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "usr_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "publishVoiceWidget") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "usr_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "rest:createRoom") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "rest:closeRoom") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "rest:cancelTask") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "rest:createAppSession") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "rest:closeAppSession") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "rest:revokeAppSession") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "rest:createRTCConnection") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "rest:revokeRTCConnection") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "rest:endRTCPublication") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "rest:createAgentSandboxSession") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "rest:stopAgentSandboxSession") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "rest:approveAgentSandboxAction") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!onesay_http_idempotency_key_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "realtime:signal.open") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!dc_message_identity_valid(key, key_length)) return false;
} else if (strcmp(input->operation_id, "realtime:task.cancel") == 0) {
 if (!(onesay_json_valid_resource_id(input->actor_id, "dev_") || onesay_json_valid_resource_id(input->actor_id, "svc_"))) return false;
 if (!dc_message_identity_valid(key, key_length)) return false;
} else return false;
    memcpy(input->key, key, key_length); input->key_length = key_length;
    return true;
}
static inline bool dc_emit_execution_input(cc_writer *writer, const void *raw) {
    const dc_execution_input *value = (const dc_execution_input *)raw;
    return cc_put(writer, "{\"actor_principal_id\":", sizeof("{\"actor_principal_id\":") - 1U) && cc_string(writer, value->actor_id, sizeof(value->actor_id)) &&
        cc_put(writer, ",\"idempotency_key\":", sizeof(",\"idempotency_key\":") - 1U) && cc_string_span(writer, value->key, value->key_length) &&
        cc_put(writer, ",\"operation_id\":", sizeof(",\"operation_id\":") - 1U) && cc_string(writer, value->operation_id, sizeof(value->operation_id)) && cc_put(writer, "}", 1U);
}
#endif
