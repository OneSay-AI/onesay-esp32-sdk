/* Generated from canonical Delegation specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_INTERNAL_DELEGATION_RELATIONS_H
#define ONESAY_INTERNAL_DELEGATION_RELATIONS_H
#include "delegation_wire_internal.h"
#include "action_input_values_internal.h"

#include "contract_time_internal.h"
static inline bool dc_emit_ActionRoomCreateInput(cc_writer *w, const onesay_action_room_create_input_t *value);
static inline bool dc_emit_ActionRoomCloseInput(cc_writer *w, const onesay_action_room_close_input_t *value);
static inline bool dc_emit_ActionSignalOpenInput(cc_writer *w, const onesay_action_signal_open_input_t *value);
static inline bool dc_emit_ActionTaskCancelInput(cc_writer *w, const onesay_action_task_cancel_input_t *value);
static inline bool dc_emit_ActionAppSessionCreateInput(cc_writer *w, const onesay_app_contract_create_app_session_request_t *value);
static inline bool dc_emit_CreateAppSessionRequest(cc_writer *w, const onesay_app_contract_create_app_session_request_t *value);
static inline bool dc_emit_AuthorityRevision(cc_writer *w, const onesay_app_contract_authority_revision_t *value);
static inline bool dc_emit_ActionAppSessionCloseInput(cc_writer *w, const onesay_app_contract_app_session_selector_t *value);
static inline bool dc_emit_AppSessionSelector(cc_writer *w, const onesay_app_contract_app_session_selector_t *value);
static inline bool dc_emit_ActionAppSessionRevokeInput(cc_writer *w, const onesay_app_contract_app_session_selector_t *value);
static inline bool dc_emit_ActionRtcConnectionCreateInput(cc_writer *w, const onesay_action_rtc_connection_create_input_t *value);
static inline bool dc_emit_ActionRtcConnectionRevokeInput(cc_writer *w, const onesay_action_rtc_connection_revoke_input_t *value);
static inline bool dc_emit_ActionRtcPublicationEndInput(cc_writer *w, const onesay_action_rtc_publication_end_input_t *value);
static inline bool dc_emit_ActionAgent_sandboxStartInput(cc_writer *w, const onesay_action_agent_sandbox_start_input_t *value);
static inline bool dc_emit_ActionAgent_sandboxStopInput(cc_writer *w, const onesay_action_agent_sandbox_stop_input_t *value);
static inline bool dc_emit_ActionAgent_sandboxActionApproveInput(cc_writer *w, const onesay_action_agent_sandbox_action_approve_input_t *value);
static inline bool dc_emit_DelegationBinding(cc_writer *w, const onesay_delegation_binding_t *value);
static inline bool dc_emit_CreateDelegationRequest(cc_writer *w, const onesay_delegation_create_delegation_request_t *value);
static inline bool dc_emit_CreateStandingDelegationRequest(cc_writer *w, const onesay_delegation_create_standing_delegation_request_t *value);
static inline bool dc_emit_RevokeDelegationRequest(cc_writer *w, const onesay_delegation_revoke_delegation_request_t *value);
static inline bool dc_emit_ConsentExecutionBinding(cc_writer *w, const onesay_delegation_consent_execution_binding_t *value);
static inline bool dc_emit_DelegationTimestamp(cc_writer *w, const onesay_delegation_timestamp_t *value);
static inline bool dc_emit_DelegationBindingSnapshot(cc_writer *w, const onesay_delegation_binding_snapshot_t *value);
static inline bool dc_emit_DelegationResource(cc_writer *w, const onesay_delegation_resource_t *value);
static inline bool dc_emit_DelegationResponse(cc_writer *w, const onesay_delegation_response_t *value);
static inline bool dc_emit_StandingDelegationResource(cc_writer *w, const onesay_delegation_standing_delegation_resource_t *value);
static inline bool dc_emit_WidgetStandingDelegationResource(cc_writer *w, const onesay_delegation_widget_standing_delegation_resource_t *value);
static inline bool dc_emit_StandingDelegationResponse(cc_writer *w, const onesay_delegation_standing_delegation_response_t *value);
static inline bool dc_emit_StandingDelegationDeviceSelector(cc_writer *w, const onesay_delegation_standing_delegation_device_selector_t *value);
static inline bool dc_emit_StandingDelegationListResponse(cc_writer *w, const onesay_delegation_standing_delegation_list_response_t *value);
static inline bool dc_emit_ListDelegationsQuery(cc_writer *w, const onesay_delegation_list_delegations_query_t *value);
static inline bool dc_emit_DelegationListResponse(cc_writer *w, const onesay_delegation_list_response_t *value);
static inline bool dc_emit_DelegationSelector(cc_writer *w, const onesay_delegation_selector_t *value);
static inline bool dc_emit_DelegationReadInput(cc_writer *w, const onesay_delegation_read_input_t *value);
static inline bool dc_emit_ActionRoomCreateInput(cc_writer *w, const onesay_action_room_create_input_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"environment_id\":", 17U)) { return false; } if (!cc_string(w, (*value).environment_id, sizeof((*value).environment_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"max_participants\":", 19U)) { return false; } if (!cc_integer(w, (*value).max_participants)) return false;
if ((*value).metadata.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"metadata\":", 11U)) { return false; } {
 size_t order[32], index, previous, length;
 if ((*value).metadata.value.count > 32U) return false;
 for (index = 0U; index < (*value).metadata.value.count; index++) {
   if (!cc_length((*value).metadata.value.entries[index].key, sizeof((*value).metadata.value.entries[index].key), &length)) return false;
   order[index] = index;
 }
 for (index = 1U; index < (*value).metadata.value.count; index++) { size_t chosen = order[index]; previous = index;
   while (previous > 0U && strcmp((*value).metadata.value.entries[order[previous - 1U]].key, (*value).metadata.value.entries[chosen].key) > 0) { order[previous] = order[previous - 1U]; previous--; }
   order[previous] = chosen;
 }
 if (!cc_put(w, "{", 1U)) { return false; }
 for (index = 0U; index < (*value).metadata.value.count; index++) {
   if (index) { if (strcmp((*value).metadata.value.entries[order[index - 1U]].key, (*value).metadata.value.entries[order[index]].key) == 0) return false; if (!cc_put(w, ",", 1U)) { return false; } }
   if (!cc_string(w, (*value).metadata.value.entries[order[index]].key, sizeof((*value).metadata.value.entries[order[index]].key))) { return false; } if (!cc_put(w, ":", 1U)) { return false; } if (!cc_string(w, (*value).metadata.value.entries[order[index]].value, sizeof((*value).metadata.value.entries[order[index]].value))) { return false; }
 }
 if (!cc_put(w, "}", 1U)) { return false; }
} }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"name\":", 7U)) { return false; } if (!cc_string(w, (*value).name, sizeof((*value).name))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"project_id\":", 13U)) { return false; } if (!cc_string(w, (*value).project_id, sizeof((*value).project_id))) { return false; }
if ((*value).ttl_seconds.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"ttl_seconds\":", 14U)) { return false; } if (!cc_integer(w, (*value).ttl_seconds.value)) return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_ActionRoomCloseInput(cc_writer *w, const onesay_action_room_close_input_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"room_id\":", 10U)) { return false; } if (!cc_string(w, (*value).room_id, sizeof((*value).room_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_ActionSignalOpenInput(cc_writer *w, const onesay_action_signal_open_input_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"client_signal_stream_id\":", 26U)) { return false; } if (!cc_string(w, (*value).client_signal_stream_id, sizeof((*value).client_signal_stream_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"format\":", 9U)) { return false; } { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"channels\":", 11U)) { return false; } if (!cc_integer(w, (*value).format.channels)) return false;
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"codec\":", 8U)) { return false; } if (!cc_string(w, (*value).format.codec, sizeof((*value).format.codec))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"sample_rate\":", 14U)) { return false; } if (!cc_integer(w, (*value).format.sample_rate)) return false;
if (!cc_put(w, "}", 1U)) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"kind\":", 7U)) { return false; } if (!cc_string(w, (*value).kind, sizeof((*value).kind))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"participant_id\":", 17U)) { return false; } if (!cc_string(w, (*value).participant_id, sizeof((*value).participant_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"room_id\":", 10U)) { return false; } if (!cc_string(w, (*value).room_id, sizeof((*value).room_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"source_id\":", 12U)) { return false; } if (!cc_string(w, (*value).source_id, sizeof((*value).source_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_ActionTaskCancelInput(cc_writer *w, const onesay_action_task_cancel_input_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"task_id\":", 10U)) { return false; } if (!cc_string(w, (*value).task_id, sizeof((*value).task_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_ActionAppSessionCreateInput(cc_writer *w, const onesay_app_contract_create_app_session_request_t *value) { (void)w; (void)value; if (!dc_emit_CreateAppSessionRequest(w, &((*value)))) return false; return true; }
static inline bool dc_emit_CreateAppSessionRequest(cc_writer *w, const onesay_app_contract_create_app_session_request_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"application_id\":", 17U)) { return false; } if (!cc_string(w, (*value).application_id, sizeof((*value).application_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"device_id\":", 12U)) { return false; } if ((*value).device_id.has_value) { if (!cc_string(w, (*value).device_id.value, sizeof((*value).device_id.value))) { return false; } } else { if (!cc_put(w, "null", 4U)) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"environment_id\":", 17U)) { return false; } if (!cc_string(w, (*value).environment_id, sizeof((*value).environment_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"expected_report_revision\":", 27U)) { return false; } if ((*value).expected_report_revision.has_value) { if (!dc_emit_AuthorityRevision(w, &((*value).expected_report_revision.value))) return false; } else { if (!cc_put(w, "null", 4U)) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"expected_requirement_revision\":", 32U)) { return false; } if ((*value).expected_requirement_revision.has_value) { if (!dc_emit_AuthorityRevision(w, &((*value).expected_requirement_revision.value))) return false; } else { if (!cc_put(w, "null", 4U)) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"registry_digest\":", 18U)) { return false; } if (!cc_string(w, (*value).registry_digest, sizeof((*value).registry_digest))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"ttl_seconds\":", 14U)) { return false; } if (!cc_integer(w, (*value).ttl_seconds)) return false;
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_AuthorityRevision(cc_writer *w, const onesay_app_contract_authority_revision_t *value) { (void)w; (void)value; if (!cc_string(w, value->decimal, sizeof(value->decimal))) { return false; } return true; }
static inline bool dc_emit_ActionAppSessionCloseInput(cc_writer *w, const onesay_app_contract_app_session_selector_t *value) { (void)w; (void)value; if (!dc_emit_AppSessionSelector(w, &((*value)))) return false; return true; }
static inline bool dc_emit_AppSessionSelector(cc_writer *w, const onesay_app_contract_app_session_selector_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"app_session_id\":", 17U)) { return false; } if (!cc_string(w, (*value).app_session_id, sizeof((*value).app_session_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_ActionAppSessionRevokeInput(cc_writer *w, const onesay_app_contract_app_session_selector_t *value) { (void)w; (void)value; if (!dc_emit_AppSessionSelector(w, &((*value)))) return false; return true; }
static inline bool dc_emit_ActionRtcConnectionCreateInput(cc_writer *w, const onesay_action_rtc_connection_create_input_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if ((*value).agent.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"agent\":", 8U)) { return false; } { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"mode\":", 7U)) { return false; } if (!cc_string(w, (*value).agent.value.mode, sizeof((*value).agent.value.mode))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"app_session_id\":", 17U)) { return false; } if (!cc_string(w, (*value).app_session_id, sizeof((*value).app_session_id))) { return false; }
if ((*value).media_encryption.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"media_encryption\":", 19U)) { return false; } if (!cc_string(w, (*value).media_encryption.value, sizeof((*value).media_encryption.value))) { return false; } }
if ((*value).microphone_source_id.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"microphone_source_id\":", 23U)) { return false; } if (!cc_string(w, (*value).microphone_source_id.value, sizeof((*value).microphone_source_id.value))) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"room_id\":", 10U)) { return false; } if (!cc_string(w, (*value).room_id, sizeof((*value).room_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_ActionRtcConnectionRevokeInput(cc_writer *w, const onesay_action_rtc_connection_revoke_input_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"connection_id\":", 16U)) { return false; } if (!cc_string(w, (*value).connection_id, sizeof((*value).connection_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_ActionRtcPublicationEndInput(cc_writer *w, const onesay_action_rtc_publication_end_input_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"publication_id\":", 17U)) { return false; } if (!cc_string(w, (*value).publication_id, sizeof((*value).publication_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"room_id\":", 10U)) { return false; } if (!cc_string(w, (*value).room_id, sizeof((*value).room_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_ActionAgent_sandboxStartInput(cc_writer *w, const onesay_action_agent_sandbox_start_input_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"agent_execution_id\":", 21U)) { return false; } if (!cc_string(w, (*value).agent_execution_id, sizeof((*value).agent_execution_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"kind\":", 7U)) { return false; } if (!cc_string(w, (*value).kind, sizeof((*value).kind))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"room_id\":", 10U)) { return false; } if (!cc_string(w, (*value).room_id, sizeof((*value).room_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_ActionAgent_sandboxStopInput(cc_writer *w, const onesay_action_agent_sandbox_stop_input_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"agent_sandbox_session_id\":", 27U)) { return false; } if (!cc_string(w, (*value).agent_sandbox_session_id, sizeof((*value).agent_sandbox_session_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"room_id\":", 10U)) { return false; } if (!cc_string(w, (*value).room_id, sizeof((*value).room_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_ActionAgent_sandboxActionApproveInput(cc_writer *w, const onesay_action_agent_sandbox_action_approve_input_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"agent_sandbox_session_id\":", 27U)) { return false; } if (!cc_string(w, (*value).agent_sandbox_session_id, sizeof((*value).agent_sandbox_session_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"proposal\":", 11U)) { return false; } { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"method\":", 9U)) { return false; } if (!cc_string(w, (*value).proposal.method, sizeof((*value).proposal.method))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"origin\":", 9U)) { return false; } if (!cc_string(w, (*value).proposal.origin, sizeof((*value).proposal.origin))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"path\":", 7U)) { return false; } if (!cc_string(w, (*value).proposal.path, sizeof((*value).proposal.path))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"proposal_digest\":", 18U)) { return false; } if (!cc_string(w, (*value).proposal_digest, sizeof((*value).proposal_digest))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"room_id\":", 10U)) { return false; } if (!cc_string(w, (*value).room_id, sizeof((*value).room_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"target_version\":", 17U)) { return false; } if ((*value).target_version.has_value) { if (!cc_string(w, (*value).target_version.value, sizeof((*value).target_version.value))) { return false; } } else { if (!cc_put(w, "null", 4U)) { return false; } }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_DelegationBinding(cc_writer *w, const onesay_delegation_binding_t *value) { (void)w; (void)value; if (!cc_put(w, "{\"action_id\":", 13U)) { return false; } if (!cc_string(w, value->action_id, sizeof(value->action_id))) { return false; } if (!cc_put(w, ",\"action_input\":", 16U)) { return false; }
if (strcmp(value->action_id, "room.create") == 0) { if (!dc_emit_ActionRoomCreateInput(w, &value->action_input.room_create)) return false; }
else if (strcmp(value->action_id, "room.close") == 0) { if (!dc_emit_ActionRoomCloseInput(w, &value->action_input.room_close)) return false; }
else if (strcmp(value->action_id, "signal.open") == 0) { if (!dc_emit_ActionSignalOpenInput(w, &value->action_input.signal_open)) return false; }
else if (strcmp(value->action_id, "task.cancel") == 0) { if (!dc_emit_ActionTaskCancelInput(w, &value->action_input.task_cancel)) return false; }
else if (strcmp(value->action_id, "app.session.create") == 0) { if (!dc_emit_ActionAppSessionCreateInput(w, &value->action_input.app_session_create)) return false; }
else if (strcmp(value->action_id, "app.session.close") == 0) { if (!dc_emit_ActionAppSessionCloseInput(w, &value->action_input.app_session_close)) return false; }
else if (strcmp(value->action_id, "app.session.revoke") == 0) { if (!dc_emit_ActionAppSessionRevokeInput(w, &value->action_input.app_session_revoke)) return false; }
else if (strcmp(value->action_id, "rtc.connection.create") == 0) { if (!dc_emit_ActionRtcConnectionCreateInput(w, &value->action_input.rtc_connection_create)) return false; }
else if (strcmp(value->action_id, "rtc.connection.revoke") == 0) { if (!dc_emit_ActionRtcConnectionRevokeInput(w, &value->action_input.rtc_connection_revoke)) return false; }
else if (strcmp(value->action_id, "rtc.publication.end") == 0) { if (!dc_emit_ActionRtcPublicationEndInput(w, &value->action_input.rtc_publication_end)) return false; }
else if (strcmp(value->action_id, "agent_sandbox.start") == 0) { if (!dc_emit_ActionAgent_sandboxStartInput(w, &value->action_input.agent_sandbox_start)) return false; }
else if (strcmp(value->action_id, "agent_sandbox.stop") == 0) { if (!dc_emit_ActionAgent_sandboxStopInput(w, &value->action_input.agent_sandbox_stop)) return false; }
else if (strcmp(value->action_id, "agent_sandbox.action.approve") == 0) { if (!dc_emit_ActionAgent_sandboxActionApproveInput(w, &value->action_input.agent_sandbox_action_approve)) return false; }
else return false;
if (!cc_put(w, ",\"resource\":", 12U)) { return false; } { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"id\":", 5U)) { return false; } if (!cc_string(w, value->resource.id, sizeof(value->resource.id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"type\":", 7U)) { return false; } if (!cc_string(w, value->resource.type, sizeof(value->resource.type))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } if (!cc_put(w, "}", 1U)) { return false; } return true; }
static inline bool dc_emit_CreateDelegationRequest(cc_writer *w, const onesay_delegation_create_delegation_request_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"bindings\":", 11U)) { return false; } { size_t item_1; if ((*value).bindings.count > 16U) return false; if (!cc_put(w, "[", 1U)) { return false; } for (item_1 = 0U; item_1 < (*value).bindings.count; item_1++) { if (item_1) { if (!cc_put(w, ",", 1U)) { return false; } } if (!dc_emit_DelegationBinding(w, &((*value).bindings.items[item_1]))) return false; } if (!cc_put(w, "]", 1U)) { return false; } }
if ((*value).client_application_id.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"client_application_id\":", 24U)) { return false; } if (!cc_string(w, (*value).client_application_id.value, sizeof((*value).client_application_id.value))) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"delegate_principal_id\":", 24U)) { return false; } if (!cc_string(w, (*value).delegate_principal_id, sizeof((*value).delegate_principal_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"environment_id\":", 17U)) { return false; } if (!cc_string(w, (*value).environment_id, sizeof((*value).environment_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"organization_id\":", 18U)) { return false; } if (!cc_string(w, (*value).organization_id, sizeof((*value).organization_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"project_id\":", 13U)) { return false; } if (!cc_string(w, (*value).project_id, sizeof((*value).project_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"purpose\":", 10U)) { return false; } if (!cc_string(w, (*value).purpose, sizeof((*value).purpose))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"ttl_seconds\":", 14U)) { return false; } if (!cc_integer(w, (*value).ttl_seconds)) return false;
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_CreateStandingDelegationRequest(cc_writer *w, const onesay_delegation_create_standing_delegation_request_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"delegate_principal_id\":", 24U)) { return false; } if (!cc_string(w, (*value).delegate_principal_id, sizeof((*value).delegate_principal_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"environment_id\":", 17U)) { return false; } if (!cc_string(w, (*value).environment_id, sizeof((*value).environment_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"organization_id\":", 18U)) { return false; } if (!cc_string(w, (*value).organization_id, sizeof((*value).organization_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"project_id\":", 13U)) { return false; } if (!cc_string(w, (*value).project_id, sizeof((*value).project_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"purpose\":", 10U)) { return false; } if (!cc_string(w, (*value).purpose, sizeof((*value).purpose))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_RevokeDelegationRequest(cc_writer *w, const onesay_delegation_revoke_delegation_request_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }

if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_ConsentExecutionBinding(cc_writer *w, const onesay_delegation_consent_execution_binding_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"idempotency_key_digest\":", 25U)) { return false; } if (!cc_string(w, (*value).idempotency_key_digest, sizeof((*value).idempotency_key_digest))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"operation_id\":", 15U)) { return false; } if (!cc_string(w, (*value).operation_id, sizeof((*value).operation_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_DelegationTimestamp(cc_writer *w, const onesay_delegation_timestamp_t *value) { (void)w; (void)value; if (!cc_string(w, (*value), sizeof((*value)))) { return false; } return true; }
static inline bool dc_emit_DelegationBindingSnapshot(cc_writer *w, const onesay_delegation_binding_snapshot_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"action_id\":", 12U)) { return false; } if (!cc_string(w, (*value).action_id, sizeof((*value).action_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"action_input_digest\":", 22U)) { return false; } if (!cc_string(w, (*value).action_input_digest, sizeof((*value).action_input_digest))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"required_grants\":", 18U)) { return false; } { size_t item_2; if ((*value).required_grants.count > 2U) return false; if (!cc_put(w, "[", 1U)) { return false; } for (item_2 = 0U; item_2 < (*value).required_grants.count; item_2++) { if (item_2) { if (!cc_put(w, ",", 1U)) { return false; } } if (!cc_string(w, (*value).required_grants.items[item_2], sizeof((*value).required_grants.items[item_2]))) { return false; } } if (!cc_put(w, "]", 1U)) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"resource\":", 11U)) { return false; } { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"id\":", 5U)) { return false; } if (!cc_string(w, (*value).resource.id, sizeof((*value).resource.id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"type\":", 7U)) { return false; } if (!cc_string(w, (*value).resource.type, sizeof((*value).resource.type))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_DelegationResource(cc_writer *w, const onesay_delegation_resource_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"bindings\":", 11U)) { return false; } { size_t item_3; if ((*value).bindings.count > 16U) return false; if (!cc_put(w, "[", 1U)) { return false; } for (item_3 = 0U; item_3 < (*value).bindings.count; item_3++) { if (item_3) { if (!cc_put(w, ",", 1U)) { return false; } } if (!dc_emit_DelegationBindingSnapshot(w, &((*value).bindings.items[item_3]))) return false; } if (!cc_put(w, "]", 1U)) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"client_application_id\":", 24U)) { return false; } if ((*value).client_application_id.has_value) { if (!cc_string(w, (*value).client_application_id.value, sizeof((*value).client_application_id.value))) { return false; } } else { if (!cc_put(w, "null", 4U)) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"consent_receipt_id\":", 21U)) { return false; } if (!cc_string(w, (*value).consent_receipt_id, sizeof((*value).consent_receipt_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"created_at\":", 13U)) { return false; } if (!dc_emit_DelegationTimestamp(w, &((*value).created_at))) return false;
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"delegate_principal_id\":", 24U)) { return false; } if (!cc_string(w, (*value).delegate_principal_id, sizeof((*value).delegate_principal_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"delegator_principal_id\":", 25U)) { return false; } if (!cc_string(w, (*value).delegator_principal_id, sizeof((*value).delegator_principal_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"environment_id\":", 17U)) { return false; } if (!cc_string(w, (*value).environment_id, sizeof((*value).environment_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"expires_at\":", 13U)) { return false; } if (!dc_emit_DelegationTimestamp(w, &((*value).expires_at))) return false;
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"id\":", 5U)) { return false; } if (!cc_string(w, (*value).id, sizeof((*value).id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"observed_at\":", 14U)) { return false; } if (!dc_emit_DelegationTimestamp(w, &((*value).observed_at))) return false;
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"organization_id\":", 18U)) { return false; } if (!cc_string(w, (*value).organization_id, sizeof((*value).organization_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"project_id\":", 13U)) { return false; } if (!cc_string(w, (*value).project_id, sizeof((*value).project_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"purpose\":", 10U)) { return false; } if (!cc_string(w, (*value).purpose, sizeof((*value).purpose))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"revoked_at\":", 13U)) { return false; } if ((*value).revoked_at.has_value) { if (!dc_emit_DelegationTimestamp(w, &((*value).revoked_at.value))) return false; } else { if (!cc_put(w, "null", 4U)) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"state\":", 8U)) { return false; } if (!cc_string(w, (*value).state, sizeof((*value).state))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_DelegationResponse(cc_writer *w, const onesay_delegation_response_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"data\":", 7U)) { return false; } if (!dc_emit_DelegationResource(w, &((*value).data))) return false;
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_StandingDelegationResource(cc_writer *w, const onesay_delegation_standing_delegation_resource_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"consent_receipt_id\":", 21U)) { return false; } if (!cc_string(w, (*value).consent_receipt_id, sizeof((*value).consent_receipt_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"created_at\":", 13U)) { return false; } if (!cc_string(w, (*value).created_at, sizeof((*value).created_at))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"delegate_principal_id\":", 24U)) { return false; } if (!cc_string(w, (*value).delegate_principal_id, sizeof((*value).delegate_principal_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"delegator_principal_id\":", 25U)) { return false; } if (!cc_string(w, (*value).delegator_principal_id, sizeof((*value).delegator_principal_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"environment_id\":", 17U)) { return false; } if (!cc_string(w, (*value).environment_id, sizeof((*value).environment_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"id\":", 5U)) { return false; } if (!cc_string(w, (*value).id, sizeof((*value).id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"kind\":", 7U)) { return false; } if (!cc_string(w, (*value).kind, sizeof((*value).kind))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"observed_at\":", 14U)) { return false; } if (!cc_string(w, (*value).observed_at, sizeof((*value).observed_at))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"organization_id\":", 18U)) { return false; } if (!cc_string(w, (*value).organization_id, sizeof((*value).organization_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"project_id\":", 13U)) { return false; } if (!cc_string(w, (*value).project_id, sizeof((*value).project_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"purpose\":", 10U)) { return false; } if (!cc_string(w, (*value).purpose, sizeof((*value).purpose))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"revoked_at\":", 13U)) { return false; } if ((*value).revoked_at.has_value) { if (!cc_string(w, (*value).revoked_at.value, sizeof((*value).revoked_at.value))) { return false; } } else { if (!cc_put(w, "null", 4U)) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"state\":", 8U)) { return false; } if (!cc_string(w, (*value).state, sizeof((*value).state))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_WidgetStandingDelegationResource(cc_writer *w, const onesay_delegation_widget_standing_delegation_resource_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"consent_receipt_id\":", 21U)) { return false; } if (!cc_string(w, (*value).consent_receipt_id, sizeof((*value).consent_receipt_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"created_at\":", 13U)) { return false; } if (!cc_string(w, (*value).created_at, sizeof((*value).created_at))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"delegate_principal_id\":", 24U)) { return false; } if (!cc_string(w, (*value).delegate_principal_id, sizeof((*value).delegate_principal_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"delegator_principal_id\":", 25U)) { return false; } if (!cc_string(w, (*value).delegator_principal_id, sizeof((*value).delegator_principal_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"environment_id\":", 17U)) { return false; } if (!cc_string(w, (*value).environment_id, sizeof((*value).environment_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"id\":", 5U)) { return false; } if (!cc_string(w, (*value).id, sizeof((*value).id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"kind\":", 7U)) { return false; } if (!cc_string(w, (*value).kind, sizeof((*value).kind))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"observed_at\":", 14U)) { return false; } if (!cc_string(w, (*value).observed_at, sizeof((*value).observed_at))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"organization_id\":", 18U)) { return false; } if (!cc_string(w, (*value).organization_id, sizeof((*value).organization_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"project_id\":", 13U)) { return false; } if (!cc_string(w, (*value).project_id, sizeof((*value).project_id))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"purpose\":", 10U)) { return false; } if (!cc_string(w, (*value).purpose, sizeof((*value).purpose))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"revoked_at\":", 13U)) { return false; } if ((*value).revoked_at.has_value) { if (!cc_string(w, (*value).revoked_at.value, sizeof((*value).revoked_at.value))) { return false; } } else { if (!cc_put(w, "null", 4U)) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"state\":", 8U)) { return false; } if (!cc_string(w, (*value).state, sizeof((*value).state))) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"voice_widget_id\":", 18U)) { return false; } if (!cc_string(w, (*value).voice_widget_id, sizeof((*value).voice_widget_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_StandingDelegationResponse(cc_writer *w, const onesay_delegation_standing_delegation_response_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"data\":", 7U)) { return false; } if (!dc_emit_StandingDelegationResource(w, &((*value).data))) return false;
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_StandingDelegationDeviceSelector(cc_writer *w, const onesay_delegation_standing_delegation_device_selector_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"device_id\":", 12U)) { return false; } if (!cc_string(w, (*value).device_id, sizeof((*value).device_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_StandingDelegationListResponse(cc_writer *w, const onesay_delegation_standing_delegation_list_response_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"data\":", 7U)) { return false; } { size_t item_4; if ((*value).data.count > 1U) return false; if (!cc_put(w, "[", 1U)) { return false; } for (item_4 = 0U; item_4 < (*value).data.count; item_4++) { if (item_4) { if (!cc_put(w, ",", 1U)) { return false; } } if (!dc_emit_StandingDelegationResource(w, &((*value).data.items[item_4]))) return false; } if (!cc_put(w, "]", 1U)) { return false; } }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_ListDelegationsQuery(cc_writer *w, const onesay_delegation_list_delegations_query_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if ((*value).cursor.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"cursor\":", 9U)) { return false; } if (!cc_string(w, (*value).cursor.value, sizeof((*value).cursor.value))) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"environment_id\":", 17U)) { return false; } if (!cc_string(w, (*value).environment_id, sizeof((*value).environment_id))) { return false; }
if ((*value).limit.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"limit\":", 8U)) { return false; } if (!cc_integer(w, (*value).limit.value)) return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"project_id\":", 13U)) { return false; } if (!cc_string(w, (*value).project_id, sizeof((*value).project_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_DelegationListResponse(cc_writer *w, const onesay_delegation_list_response_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"data\":", 7U)) { return false; } { size_t item_5; if ((*value).data.count > 100U) return false; if (!cc_put(w, "[", 1U)) { return false; } for (item_5 = 0U; item_5 < (*value).data.count; item_5++) { if (item_5) { if (!cc_put(w, ",", 1U)) { return false; } } if (!dc_emit_DelegationResource(w, &((*value).data.items[item_5]))) return false; } if (!cc_put(w, "]", 1U)) { return false; } }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"next_cursor\":", 14U)) { return false; } if ((*value).next_cursor.has_value) { if (!cc_string(w, (*value).next_cursor.value, sizeof((*value).next_cursor.value))) { return false; } } else { if (!cc_put(w, "null", 4U)) { return false; } }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_DelegationSelector(cc_writer *w, const onesay_delegation_selector_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"delegation_id\":", 16U)) { return false; } if (!cc_string(w, (*value).delegation_id, sizeof((*value).delegation_id))) { return false; }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }
static inline bool dc_emit_DelegationReadInput(cc_writer *w, const onesay_delegation_read_input_t *value) { (void)w; (void)value; { bool first = true; (void)first; if (!cc_put(w, "{", 1U)) { return false; }
if ((*value).cursor.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"cursor\":", 9U)) { return false; } if (!cc_string(w, (*value).cursor.value, sizeof((*value).cursor.value))) { return false; } }
if ((*value).delegation_id.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"delegation_id\":", 16U)) { return false; } if (!cc_string(w, (*value).delegation_id.value, sizeof((*value).delegation_id.value))) { return false; } }
if ((*value).environment_id.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"environment_id\":", 17U)) { return false; } if (!cc_string(w, (*value).environment_id.value, sizeof((*value).environment_id.value))) { return false; } }
if ((*value).limit.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"limit\":", 8U)) { return false; } if (!cc_integer(w, (*value).limit.value)) return false; }
if ((*value).project_id.has_value) { if (!first) { if (!cc_put(w, ",", 1U)) { return false; } } first = false; if (!cc_put(w, "\"project_id\":", 13U)) { return false; } if (!cc_string(w, (*value).project_id.value, sizeof((*value).project_id.value))) { return false; } }
if (!cc_put(w, "}", 1U)) { return false; } } return true; }

/* Canonical escaping expands an admitted request by at most 6x; 1024 extra
 * bytes cover the existing Room defaults in all 16 bindings. Comparison uses
 * one buffer in caller-owned workspace, never a large stack or hidden heap. */
typedef struct {
    onesay_delegation_binding_t current;
    onesay_delegation_binding_t previous;
    char canonical[197632];
} dc_scratch;
typedef struct { char *bytes; size_t capacity, length; } dc_buffer;
static inline bool dc_write(void *context, const char *bytes, size_t length) {
    dc_buffer *buffer = (dc_buffer *)context;
    if (length > buffer->capacity - buffer->length) return false;
    memcpy(buffer->bytes + buffer->length, bytes, length); buffer->length += length;
    return true;
}
static inline bool dc_compare(void *context, const char *bytes, size_t length) {
    dc_buffer *buffer = (dc_buffer *)context;
    if (length > buffer->capacity - buffer->length || memcmp(buffer->bytes + buffer->length, bytes, length) != 0) return false;
    buffer->length += length; return true;
}
static inline bool dc_normalize(onesay_delegation_binding_t *value, const char *project_id, const char *environment_id) {
    (void)project_id; (void)environment_id;
    if (strcmp(value->action_id, "room.create") == 0) return (strcmp(value->resource.type, "project_environment") == 0) && (strcmp(value->resource.id, value->action_input.room_create.environment_id) == 0) && (ai_normalize_room_create(&value->action_input.room_create)) && ((project_id == NULL || strcmp(project_id, value->action_input.room_create.project_id) == 0)) && ((environment_id == NULL || strcmp(environment_id, value->action_input.room_create.environment_id) == 0));
    if (strcmp(value->action_id, "room.close") == 0) return (strcmp(value->resource.type, "room") == 0) && (strcmp(value->resource.id, value->action_input.room_close.room_id) == 0) && (ai_normalize_room_close(&value->action_input.room_close));
    if (strcmp(value->action_id, "signal.open") == 0) return (strcmp(value->resource.type, "source") == 0) && (strcmp(value->resource.id, value->action_input.signal_open.source_id) == 0) && (ai_normalize_signal_open(&value->action_input.signal_open));
    if (strcmp(value->action_id, "task.cancel") == 0) return (strcmp(value->resource.type, "task") == 0) && (strcmp(value->resource.id, value->action_input.task_cancel.task_id) == 0) && (ai_normalize_task_cancel(&value->action_input.task_cancel));
    if (strcmp(value->action_id, "app.session.create") == 0) return (strcmp(value->resource.type, "project_environment") == 0) && (strcmp(value->resource.id, value->action_input.app_session_create.environment_id) == 0) && (ai_normalize_app_session_create(&value->action_input.app_session_create)) && ((environment_id == NULL || strcmp(environment_id, value->action_input.app_session_create.environment_id) == 0));
    if (strcmp(value->action_id, "app.session.close") == 0) return (strcmp(value->resource.type, "app_session") == 0) && (strcmp(value->resource.id, value->action_input.app_session_close.app_session_id) == 0) && (ai_normalize_app_session_close(&value->action_input.app_session_close));
    if (strcmp(value->action_id, "app.session.revoke") == 0) return (strcmp(value->resource.type, "app_session") == 0) && (strcmp(value->resource.id, value->action_input.app_session_revoke.app_session_id) == 0) && (ai_normalize_app_session_revoke(&value->action_input.app_session_revoke));
    if (strcmp(value->action_id, "rtc.connection.create") == 0) return (strcmp(value->resource.type, "room") == 0) && (strcmp(value->resource.id, value->action_input.rtc_connection_create.room_id) == 0) && (ai_normalize_rtc_connection_create(&value->action_input.rtc_connection_create));
    if (strcmp(value->action_id, "rtc.connection.revoke") == 0) return (strcmp(value->resource.type, "connection") == 0) && (strcmp(value->resource.id, value->action_input.rtc_connection_revoke.connection_id) == 0) && (ai_normalize_rtc_connection_revoke(&value->action_input.rtc_connection_revoke));
    if (strcmp(value->action_id, "rtc.publication.end") == 0) return (strcmp(value->resource.type, "publication") == 0) && (strcmp(value->resource.id, value->action_input.rtc_publication_end.publication_id) == 0) && (ai_normalize_rtc_publication_end(&value->action_input.rtc_publication_end));
    if (strcmp(value->action_id, "agent_sandbox.start") == 0) return (strcmp(value->resource.type, "room") == 0) && (strcmp(value->resource.id, value->action_input.agent_sandbox_start.room_id) == 0) && (ai_normalize_agent_sandbox_start(&value->action_input.agent_sandbox_start));
    if (strcmp(value->action_id, "agent_sandbox.stop") == 0) return (strcmp(value->resource.type, "room") == 0) && (strcmp(value->resource.id, value->action_input.agent_sandbox_stop.room_id) == 0) && (ai_normalize_agent_sandbox_stop(&value->action_input.agent_sandbox_stop));
    if (strcmp(value->action_id, "agent_sandbox.action.approve") == 0) return (strcmp(value->resource.type, "room") == 0) && (strcmp(value->resource.id, value->action_input.agent_sandbox_action_approve.room_id) == 0) && (ai_normalize_agent_sandbox_action_approve(&value->action_input.agent_sandbox_action_approve));
    return false;
}
static inline bool dc_binding(const onesay_delegation_binding_t *value, onesay_delegation_binding_t *scratch) {
    *scratch = *value;
    return dc_normalize(scratch, NULL, NULL);
}
static inline bool dc_create(const onesay_delegation_create_delegation_request_t *value, dc_scratch *scratch) {
    size_t index, previous;
    for (index = 0U; index < value->bindings.count; index++) {
        dc_buffer buffer = {scratch->canonical, sizeof(scratch->canonical), 0U};
        cc_writer writer = {&buffer, dc_write};
        scratch->current = value->bindings.items[index];
        if (!dc_normalize(&scratch->current, value->project_id, value->environment_id) || !dc_emit_DelegationBinding(&writer, &scratch->current)) return false;
        for (previous = 0U; previous < index; previous++) {
            dc_buffer comparison = {scratch->canonical, buffer.length, 0U};
            cc_writer compare = {&comparison, dc_compare};
            scratch->previous = value->bindings.items[previous];
            if (!dc_normalize(&scratch->previous, value->project_id, value->environment_id)) return false;
            if (dc_emit_DelegationBinding(&compare, &scratch->previous) && comparison.length == buffer.length) return false;
        }
    }
    return true;
}
static inline bool dc_grants(const onesay_delegation_binding_snapshot_t *value) {
    if (strcmp(value->action_id, "room.create") == 0) return value->required_grants.count == 1U && strcmp(value->required_grants.items[0], "room.create") == 0;
    if (strcmp(value->action_id, "room.close") == 0) return value->required_grants.count == 1U && strcmp(value->required_grants.items[0], "room.close") == 0;
    if (strcmp(value->action_id, "signal.open") == 0) return value->required_grants.count == 2U && strcmp(value->required_grants.items[0], "livekit.publish:microphone") == 0 && strcmp(value->required_grants.items[1], "source.use") == 0;
    if (strcmp(value->action_id, "task.cancel") == 0) return value->required_grants.count == 1U && strcmp(value->required_grants.items[0], "task.cancel") == 0;
    if (strcmp(value->action_id, "app.session.create") == 0) return value->required_grants.count == 1U && strcmp(value->required_grants.items[0], "app.session.create") == 0;
    if (strcmp(value->action_id, "app.session.close") == 0) return value->required_grants.count == 1U && strcmp(value->required_grants.items[0], "app.session.close") == 0;
    if (strcmp(value->action_id, "app.session.revoke") == 0) return value->required_grants.count == 1U && strcmp(value->required_grants.items[0], "app.session.revoke") == 0;
    if (strcmp(value->action_id, "rtc.connection.create") == 0) return value->required_grants.count == 1U && strcmp(value->required_grants.items[0], "livekit.room_join") == 0;
    if (strcmp(value->action_id, "rtc.connection.revoke") == 0) return value->required_grants.count == 1U && strcmp(value->required_grants.items[0], "livekit.room_join") == 0;
    if (strcmp(value->action_id, "rtc.publication.end") == 0) return value->required_grants.count == 1U && strcmp(value->required_grants.items[0], "livekit.room_join") == 0;
    if (strcmp(value->action_id, "agent_sandbox.start") == 0) return value->required_grants.count == 1U && strcmp(value->required_grants.items[0], "agent_sandbox.start") == 0;
    if (strcmp(value->action_id, "agent_sandbox.stop") == 0) return value->required_grants.count == 1U && strcmp(value->required_grants.items[0], "agent_sandbox.stop") == 0;
    if (strcmp(value->action_id, "agent_sandbox.action.approve") == 0) return value->required_grants.count == 1U && strcmp(value->required_grants.items[0], "agent_sandbox.action.approve") == 0;
    return false;
}
/* Caller owns both the fresh candidate and explicit scratch. Validate before
 * normalizing in place; no hidden request-sized stack or heap allocation. */
static inline bool dc_normalize_create(onesay_delegation_create_delegation_request_t *value, dc_scratch *scratch) {
    if (scratch == NULL || !dc_create(value, scratch)) return false;
    for (size_t index = 0U; index < value->bindings.count; index++)
        if (!dc_normalize(&value->bindings.items[index], value->project_id, value->environment_id)) return false;
    return true;
}
static inline bool dc_resource(const onesay_delegation_resource_t *value) {
    size_t index;
    if (strncmp(value->created_at, "0000-", 5U) == 0 || strncmp(value->expires_at, "0000-", 5U) == 0 || strncmp(value->observed_at, "0000-", 5U) == 0 ||
        !aw_time_relation(value->created_at, value->expires_at, 4U, 900U) || !aw_time_relation(value->created_at, value->observed_at, 2U, 0U)) return false;
    if (value->revoked_at.has_value) {
        if (strcmp(value->state, "revoked") != 0 || !aw_time_relation(value->created_at, value->revoked_at.value, 2U, 0U) || !aw_time_relation(value->revoked_at.value, value->observed_at, 2U, 0U)) return false;
    } else {
        const char *state = aw_time_relation(value->expires_at, value->observed_at, 2U, 0U) ? "expired" : "active";
        if (strcmp(value->state, state) != 0) return false;
    }
    for (index = 0U; index < value->bindings.count; index++) {
        const onesay_delegation_binding_snapshot_t *binding = &value->bindings.items[index];
        if (!dc_grants(binding) || (strcmp(binding->resource.type, "project_environment") == 0 && strcmp(binding->resource.id, value->environment_id) != 0)) return false;
    }
    return true;
}
static inline bool dc_list(const onesay_delegation_list_response_t *value) {
    size_t index, previous;
    for (index = 0U; index < value->data.count; index++) {
        const onesay_delegation_resource_t *item = &value->data.items[index], *first = &value->data.items[0];
        if (!dc_resource(item) || strcmp(item->organization_id, first->organization_id) != 0 || strcmp(item->project_id, first->project_id) != 0 ||
            strcmp(item->environment_id, first->environment_id) != 0 || strcmp(item->delegator_principal_id, first->delegator_principal_id) != 0) return false;
        for (previous = 0U; previous < index; previous++) if (strcmp(item->id, value->data.items[previous].id) == 0) return false;
    }
    return true;
}
#endif
