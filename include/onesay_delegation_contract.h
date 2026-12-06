/* Generated from canonical Delegation specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_DELEGATION_CONTRACT_H
#define ONESAY_DELEGATION_CONTRACT_H
#include "onesay_contract_crypto.h"
#include "onesay_action_room_create_input.h"
#include "onesay_action_room_close_input.h"
#include "onesay_action_signal_open_input.h"
#include "onesay_action_task_cancel_input.h"
#include "onesay_application_session_contract.h"
#include "onesay_application_session_contract.h"
#include "onesay_application_session_contract.h"
#include "onesay_action_rtc_connection_create_input.h"
#include "onesay_action_rtc_connection_revoke_input.h"
#include "onesay_action_rtc_publication_end_input.h"
#include "onesay_action_agent_sandbox_start_input.h"
#include "onesay_action_agent_sandbox_stop_input.h"
#include "onesay_action_agent_sandbox_action_approve_input.h"
#define ONESAY_DELEGATION_SPEC_SHA256 "b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7"
#define ONESAY_DELEGATION_JSON_TOKEN_CAPACITY 27105U
#define ONESAY_DELEGATION_JSON_DEPTH_LIMIT 32U
/* Owned raw values. Construction and an active snapshot confer no authority. */













typedef struct { char action_id[29]; struct { char type[20]; char id[35]; } resource; union { onesay_action_room_create_input_t room_create; onesay_action_room_close_input_t room_close; onesay_action_signal_open_input_t signal_open; onesay_action_task_cancel_input_t task_cancel; onesay_app_contract_create_app_session_request_t app_session_create; onesay_app_contract_app_session_selector_t app_session_close; onesay_app_contract_app_session_selector_t app_session_revoke; onesay_action_rtc_connection_create_input_t rtc_connection_create; onesay_action_rtc_connection_revoke_input_t rtc_connection_revoke; onesay_action_rtc_publication_end_input_t rtc_publication_end; onesay_action_agent_sandbox_start_input_t agent_sandbox_start; onesay_action_agent_sandbox_stop_input_t agent_sandbox_stop; onesay_action_agent_sandbox_action_approve_input_t agent_sandbox_action_approve; } action_input; } onesay_delegation_binding_t;
typedef struct { char organization_id[31]; char project_id[31]; char environment_id[32]; char delegate_principal_id[31]; struct { bool has_value; char value[31]; } client_application_id; char purpose[30]; struct { size_t count; onesay_delegation_binding_t items[16]; } bindings; int64_t ttl_seconds; } onesay_delegation_create_delegation_request_t;
typedef struct { char organization_id[31]; char project_id[31]; char environment_id[32]; char delegate_principal_id[31]; char purpose[65]; } onesay_delegation_create_standing_delegation_request_t;
typedef struct { unsigned char empty_object; } onesay_delegation_revoke_delegation_request_t;
typedef struct { char operation_id[31]; char idempotency_key_digest[65]; } onesay_delegation_consent_execution_binding_t;
typedef char onesay_delegation_timestamp_t[31];
typedef struct { char action_id[29]; struct { char type[20]; char id[35]; } resource; char action_input_digest[65]; struct { size_t count; char items[2][29]; } required_grants; } onesay_delegation_binding_snapshot_t;
typedef struct { char id[31]; char organization_id[31]; char project_id[31]; char environment_id[32]; char delegator_principal_id[31]; char delegate_principal_id[31]; struct { bool has_value; char value[31]; } client_application_id; char purpose[30]; struct { size_t count; onesay_delegation_binding_snapshot_t items[16]; } bindings; char consent_receipt_id[35]; char state[8]; onesay_delegation_timestamp_t created_at; onesay_delegation_timestamp_t expires_at; struct { bool has_value; onesay_delegation_timestamp_t value; } revoked_at; onesay_delegation_timestamp_t observed_at; } onesay_delegation_resource_t;
typedef struct { onesay_delegation_resource_t data; } onesay_delegation_response_t;
typedef struct { char id[31]; char organization_id[31]; char project_id[31]; char environment_id[32]; char delegator_principal_id[31]; char delegate_principal_id[31]; char purpose[65]; char kind[20]; char consent_receipt_id[35]; char state[8]; char created_at[31]; struct { bool has_value; char value[31]; } revoked_at; char observed_at[31]; } onesay_delegation_standing_delegation_resource_t;
typedef struct { char id[31]; char organization_id[31]; char project_id[31]; char environment_id[32]; char delegator_principal_id[31]; char delegate_principal_id[31]; char voice_widget_id[32]; char purpose[65]; char kind[20]; char consent_receipt_id[35]; char state[8]; char created_at[31]; struct { bool has_value; char value[31]; } revoked_at; char observed_at[31]; } onesay_delegation_widget_standing_delegation_resource_t;
typedef struct { onesay_delegation_standing_delegation_resource_t data; } onesay_delegation_standing_delegation_response_t;
typedef struct { char device_id[31]; } onesay_delegation_standing_delegation_device_selector_t;
typedef struct { struct { size_t count; onesay_delegation_standing_delegation_resource_t items[1]; } data; } onesay_delegation_standing_delegation_list_response_t;
typedef struct { char project_id[31]; char environment_id[32]; struct { bool has_value; char value[4097]; } cursor; struct { bool has_value; int64_t value; } limit; } onesay_delegation_list_delegations_query_t;
typedef struct { struct { size_t count; onesay_delegation_resource_t items[100]; } data; struct { bool has_value; char value[4097]; } next_cursor; } onesay_delegation_list_response_t;
typedef struct { char delegation_id[31]; } onesay_delegation_selector_t;
typedef struct { struct { bool has_value; char value[31]; } delegation_id; struct { bool has_value; char value[31]; } project_id; struct { bool has_value; char value[32]; } environment_id; struct { bool has_value; char value[4097]; } cursor; struct { bool has_value; int64_t value; } limit; } onesay_delegation_read_input_t;
typedef struct { size_t count; onesay_delegation_binding_snapshot_t items[16]; } onesay_delegation_binding_snapshots_t;
typedef enum { ONESAY_DELEGATION_WORKSPACE_DELEGATION_BINDING = 0, ONESAY_DELEGATION_WORKSPACE_CREATE_DELEGATION_REQUEST = 1, ONESAY_DELEGATION_WORKSPACE_CREATE_STANDING_DELEGATION_REQUEST = 2, ONESAY_DELEGATION_WORKSPACE_REVOKE_DELEGATION_REQUEST = 3, ONESAY_DELEGATION_WORKSPACE_CONSENT_EXECUTION_BINDING = 4, ONESAY_DELEGATION_WORKSPACE_DELEGATION_TIMESTAMP = 5, ONESAY_DELEGATION_WORKSPACE_DELEGATION_BINDING_SNAPSHOT = 6, ONESAY_DELEGATION_WORKSPACE_DELEGATION_RESOURCE = 7, ONESAY_DELEGATION_WORKSPACE_DELEGATION_RESPONSE = 8, ONESAY_DELEGATION_WORKSPACE_STANDING_DELEGATION_RESOURCE = 9, ONESAY_DELEGATION_WORKSPACE_WIDGET_STANDING_DELEGATION_RESOURCE = 10, ONESAY_DELEGATION_WORKSPACE_STANDING_DELEGATION_RESPONSE = 11, ONESAY_DELEGATION_WORKSPACE_STANDING_DELEGATION_DEVICE_SELECTOR = 12, ONESAY_DELEGATION_WORKSPACE_STANDING_DELEGATION_LIST_RESPONSE = 13, ONESAY_DELEGATION_WORKSPACE_LIST_DELEGATIONS_QUERY = 14, ONESAY_DELEGATION_WORKSPACE_DELEGATION_LIST_RESPONSE = 15, ONESAY_DELEGATION_WORKSPACE_DELEGATION_SELECTOR = 16, ONESAY_DELEGATION_WORKSPACE_DELEGATION_READ_INPUT = 17, ONESAY_DELEGATION_WORKSPACE_BINDING_SNAPSHOTS = 18 } onesay_delegation_workspace_kind_t;
#ifdef __cplusplus
extern "C" {
#endif
/* Supply allocator-provided raw workspace, at least size(kind) bytes with alignment().
 * Select the exact parser or BindingSnapshots kind; unknown kinds return zero.
 * No internal allocation or retained pointer. Workspace must be disjoint from
 * input and output. Input/output overlap is supported. Successful parsing copies
 * only fully validated values, preserving raw inputs. Failure clears min(output
 * capacity, output type size). Acquired workspace is wiped on every result;
 * rejected workspace is not acquired. Bytes beyond used extents stay untouched.
 * Includes exact target/scope, normalized duplicate and lifecycle checks; current
 * permissions, Consent, revocation and digest preparation remain separate. */
size_t onesay_delegation_workspace_size(unsigned kind);
size_t onesay_delegation_workspace_alignment(void);
bool onesay_delegation_parse_binding(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_binding_t *output, size_t output_capacity);
bool onesay_delegation_parse_create_delegation_request(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_create_delegation_request_t *output, size_t output_capacity);
bool onesay_delegation_parse_create_standing_delegation_request(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_create_standing_delegation_request_t *output, size_t output_capacity);
bool onesay_delegation_parse_revoke_delegation_request(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_revoke_delegation_request_t *output, size_t output_capacity);
bool onesay_delegation_parse_consent_execution_binding(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_consent_execution_binding_t *output, size_t output_capacity);
bool onesay_delegation_parse_timestamp(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_timestamp_t *output, size_t output_capacity);
bool onesay_delegation_parse_binding_snapshot(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_binding_snapshot_t *output, size_t output_capacity);
bool onesay_delegation_parse_resource(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_resource_t *output, size_t output_capacity);
bool onesay_delegation_parse_response(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_response_t *output, size_t output_capacity);
bool onesay_delegation_parse_standing_delegation_resource(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_standing_delegation_resource_t *output, size_t output_capacity);
bool onesay_delegation_parse_widget_standing_delegation_resource(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_widget_standing_delegation_resource_t *output, size_t output_capacity);
bool onesay_delegation_parse_standing_delegation_response(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_standing_delegation_response_t *output, size_t output_capacity);
bool onesay_delegation_parse_standing_delegation_device_selector(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_standing_delegation_device_selector_t *output, size_t output_capacity);
bool onesay_delegation_parse_standing_delegation_list_response(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_standing_delegation_list_response_t *output, size_t output_capacity);
bool onesay_delegation_parse_list_delegations_query(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_list_delegations_query_t *output, size_t output_capacity);
bool onesay_delegation_parse_list_response(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_list_response_t *output, size_t output_capacity);
bool onesay_delegation_parse_selector(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_selector_t *output, size_t output_capacity);
bool onesay_delegation_parse_read_input(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_read_input_t *output, size_t output_capacity);
/* Per-operation untrusted selection, using the same strict selector parser.
 * NULL/0 means absent; a present empty, malformed or unsupported selector fails.
 * Counted input/output alias is supported. Failure clears writable output up to
 * its type size; absence produces an empty selector. No retained pointer,
 * normalization, allocation, identity substitution or authorization occurs.
 * Uses only a bounded three-token selector workspace on the stack. */
bool onesay_delegation_prepare_execution_selection(
    const char *transport, size_t transport_length, const char *operation, size_t operation_length,
    const char *id, size_t id_length, onesay_delegation_selector_t *output, size_t output_capacity);
/* Preparation only. Hash helpers require the complete shared SHA-256 adapter.
 * Binding snapshots retain only exact IDs, canonical digests and derived Grants.
 * The raw-JSON helper follows the parser workspace/output clearing rules.
 * Counted execution inputs are copied before hashing, permit input/output alias,
 * and reject invalid UTF-8 or wrong operation/Human/key bounds. Its adapter
 * descriptor must be disjoint from output. Failure clears writable output;
 * successful local hashing never supplies a Grant, Consent or current authority. */
bool onesay_delegation_binding_snapshots_json(const char *wire, size_t length, void *workspace, size_t workspace_capacity, const onesay_contract_sha256_t *crypto, onesay_delegation_binding_snapshots_t *output, size_t output_capacity);
bool onesay_delegation_execution_binding(const char *operation_id, size_t operation_length, const char *actor_id, size_t actor_length, const char *idempotency_key, size_t key_length, const onesay_contract_sha256_t *crypto, onesay_delegation_consent_execution_binding_t *output, size_t output_capacity);
#ifdef __cplusplus
}
#endif
#endif
