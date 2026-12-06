/* Generated from canonical specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_APPLICATION_SESSION_CONTRACT_H
#define ONESAY_APPLICATION_SESSION_CONTRACT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "onesay_authority_revision.h"
#define ONESAY_APPLICATION_SESSION_SPEC_SHA256 "b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7"
#define ONESAY_APPLICATION_SESSION_REPORT_MAX_AGE_SECONDS 300U
#define ONESAY_APPLICATION_SESSION_APP_SESSION_MAX_TTL_SECONDS 1200U
#define ONESAY_APPLICATION_SESSION_MAX_POLICY_ACTIONS 16U
#define ONESAY_APPLICATION_SESSION_MAX_AUTHORIZING_GRANTS 32U
#define ONESAY_APPLICATION_SESSION_MAX_DELEGATION_DEPTH 8U
#define ONESAY_APPLICATION_SESSION_MAX_REQUEST_BYTES 16384U
#define ONESAY_APPLICATION_SESSION_MAX_RESPONSE_BYTES 32768U
#define ONESAY_APPLICATION_SESSION_NATIVE_JSON_TOKENS 512U
#define ONESAY_APPLICATION_SESSION_NATIVE_JSON_DEPTH 16U
/* Owning value declarations; no pointers into a decoder or external storage.
 * Strict parsers are declared below; stateful authority remains a separate gate. */
typedef struct { char protocol_version[2]; char registry_digest[65]; struct { size_t count; struct { char id[12]; char state[9]; struct { size_t count; char items[1][19]; } signal_profiles; } items[1]; } capabilities; } onesay_app_contract_device_capability_report_t;
typedef onesay_authority_revision_t onesay_app_contract_authority_revision_t;
typedef char onesay_app_contract_registry_digest_t[65];
typedef char onesay_app_contract_authority_timestamp_t[31];
typedef struct { char device_id[31]; char project_id[31]; char environment_id[32]; onesay_app_contract_device_capability_report_t report; onesay_app_contract_authority_revision_t revision; char accepted_at[31]; char expires_at[31]; char content_sha256[65]; char evidence_kind[33]; } onesay_app_contract_device_capability_resource_t;
typedef struct { char id[12]; struct { size_t count; char items[1][19]; } signal_profiles; } onesay_app_contract_capability_requirement_t;
typedef struct { char action_id[12]; struct { bool has_value; char value[12]; } capability_id; } onesay_app_contract_application_action_requirement_t;
typedef struct { struct { bool has_value; onesay_app_contract_authority_revision_t value; } expected_revision; char registry_digest[65]; struct { size_t count; onesay_app_contract_capability_requirement_t items[1]; } required_capabilities; struct { size_t count; onesay_app_contract_capability_requirement_t items[1]; } optional_capabilities; struct { size_t count; onesay_app_contract_application_action_requirement_t items[16]; } required_actions; struct { size_t count; onesay_app_contract_application_action_requirement_t items[16]; } optional_actions; } onesay_app_contract_replace_application_requirements_request_t;
typedef struct { char application_id[31]; char project_id[31]; onesay_app_contract_authority_revision_t revision; char registry_digest[65]; struct { size_t count; onesay_app_contract_capability_requirement_t items[1]; } required_capabilities; struct { size_t count; onesay_app_contract_capability_requirement_t items[1]; } optional_capabilities; struct { size_t count; onesay_app_contract_application_action_requirement_t items[16]; } required_actions; struct { size_t count; onesay_app_contract_application_action_requirement_t items[16]; } optional_actions; char created_at[31]; } onesay_app_contract_application_requirements_resource_t;
typedef struct { char id[12]; char requirement[9]; char observation[9]; bool fresh; bool technically_available; char reason[20]; } onesay_app_contract_capability_assessment_entry_t;
typedef struct { char application_id[31]; char device_id[31]; char project_id[31]; char environment_id[32]; onesay_app_contract_authority_revision_t requirement_revision; struct { bool has_value; onesay_app_contract_authority_revision_t value; } report_revision; char registry_digest[65]; char evaluated_at[31]; struct { bool has_value; char value[31]; } evidence_expires_at; bool compatible; bool degraded; struct { size_t count; onesay_app_contract_capability_assessment_entry_t items[1]; } capabilities; } onesay_app_contract_application_compatibility_resource_t;
typedef struct { char grant_id[33]; onesay_app_contract_authority_revision_t revision; } onesay_app_contract_grant_revision_binding_t;
typedef struct { char application_id[31]; char device_id[31]; } onesay_app_contract_application_device_grant_targets_t;
typedef struct { char application_id[31]; struct { bool has_value; char value[31]; } device_id; char environment_id[32]; struct { bool has_value; onesay_app_contract_authority_revision_t value; } expected_requirement_revision; struct { bool has_value; onesay_app_contract_authority_revision_t value; } expected_report_revision; char registry_digest[65]; int64_t ttl_seconds; } onesay_app_contract_create_app_session_request_t;
typedef struct { char id[35]; char actor_principal_id[31]; char application_id[31]; struct { bool has_value; char value[31]; } device_id; char project_id[31]; char environment_id[32]; struct { bool has_value; onesay_app_contract_authority_revision_t value; } requirement_revision; struct { bool has_value; onesay_app_contract_authority_revision_t value; } report_revision_at_admission; char registry_digest[65]; struct { size_t count; onesay_app_contract_grant_revision_binding_t items[32]; } authorizing_grants; struct { size_t count; char items[8][31]; } delegation_chain; char created_at[31]; char expires_at[31]; char state[8]; struct { bool has_value; char value[31]; } terminal_at; struct { bool has_value; onesay_app_contract_authority_revision_t value; } client_registration_revision; } onesay_app_contract_app_session_resource_t;
typedef struct { onesay_app_contract_app_session_resource_t session; struct { bool has_value; onesay_app_contract_application_compatibility_resource_t value; } assessment; } onesay_app_contract_app_session_admission_resource_t;
typedef struct { unsigned char empty_object; } onesay_app_contract_close_app_session_request_t;
typedef struct { unsigned char empty_object; } onesay_app_contract_revoke_app_session_request_t;
typedef struct { char action_id[12]; char requirement[9]; struct { bool has_value; char value[12]; } capability_id; bool technically_available; bool grant_authorized; char consent_status[13]; bool available; char reason[23]; } onesay_app_contract_app_session_action_availability_t;
typedef struct { char app_session_id[35]; struct { bool has_value; onesay_app_contract_application_compatibility_resource_t value; } assessment; struct { size_t count; onesay_app_contract_app_session_action_availability_t items[16]; } actions; } onesay_app_contract_app_session_capabilities_resource_t;
typedef struct { onesay_app_contract_device_capability_resource_t data; } onesay_app_contract_device_capability_envelope_t;
typedef struct { onesay_app_contract_application_requirements_resource_t data; } onesay_app_contract_application_requirements_envelope_t;
typedef struct { onesay_app_contract_application_compatibility_resource_t data; } onesay_app_contract_application_compatibility_envelope_t;
typedef struct { onesay_app_contract_app_session_resource_t data; } onesay_app_contract_app_session_envelope_t;
typedef struct { onesay_app_contract_app_session_admission_resource_t data; } onesay_app_contract_app_session_admission_envelope_t;
typedef struct { onesay_app_contract_app_session_capabilities_resource_t data; } onesay_app_contract_app_session_capabilities_envelope_t;
typedef struct { char application_id[31]; } onesay_app_contract_get_application_requirements_input_t;
typedef struct { char application_id[31]; struct { bool has_value; onesay_app_contract_authority_revision_t value; } expected_revision; char registry_digest[65]; struct { size_t count; onesay_app_contract_capability_requirement_t items[1]; } required_capabilities; struct { size_t count; onesay_app_contract_capability_requirement_t items[1]; } optional_capabilities; struct { size_t count; onesay_app_contract_application_action_requirement_t items[16]; } required_actions; struct { size_t count; onesay_app_contract_application_action_requirement_t items[16]; } optional_actions; } onesay_app_contract_replace_application_requirements_input_t;
typedef struct { char application_id[31]; char device_id[31]; char environment_id[32]; onesay_app_contract_authority_revision_t expected_requirement_revision; } onesay_app_contract_evaluate_application_compatibility_input_t;
typedef struct { char app_session_id[35]; } onesay_app_contract_app_session_selector_t;
typedef struct { struct { bool has_value; char value[35]; } app_session_id; } onesay_app_contract_app_session_audit_reference_t;
/* The caller owns out and supplies its writable byte capacity. Failure clears
 * min(capacity, sizeof(*out)); success writes only a complete owned value.
 * Input may alias output. These functions do not confer current authority. */
#ifdef __cplusplus
extern "C" {
#endif
bool onesay_app_contract_parse_device_capability_report_json(const char *wire, size_t length, onesay_app_contract_device_capability_report_t *out, size_t capacity);
bool onesay_app_contract_parse_device_capability_resource_json(const char *wire, size_t length, onesay_app_contract_device_capability_resource_t *out, size_t capacity);
bool onesay_app_contract_parse_capability_requirement_json(const char *wire, size_t length, onesay_app_contract_capability_requirement_t *out, size_t capacity);
bool onesay_app_contract_parse_application_action_requirement_json(const char *wire, size_t length, onesay_app_contract_application_action_requirement_t *out, size_t capacity);
bool onesay_app_contract_parse_replace_application_requirements_request_json(const char *wire, size_t length, onesay_app_contract_replace_application_requirements_request_t *out, size_t capacity);
bool onesay_app_contract_parse_application_requirements_resource_json(const char *wire, size_t length, onesay_app_contract_application_requirements_resource_t *out, size_t capacity);
bool onesay_app_contract_parse_capability_assessment_entry_json(const char *wire, size_t length, onesay_app_contract_capability_assessment_entry_t *out, size_t capacity);
bool onesay_app_contract_parse_application_compatibility_resource_json(const char *wire, size_t length, onesay_app_contract_application_compatibility_resource_t *out, size_t capacity);
bool onesay_app_contract_parse_grant_revision_binding_json(const char *wire, size_t length, onesay_app_contract_grant_revision_binding_t *out, size_t capacity);
bool onesay_app_contract_parse_application_device_grant_targets_json(const char *wire, size_t length, onesay_app_contract_application_device_grant_targets_t *out, size_t capacity);
bool onesay_app_contract_parse_create_app_session_request_json(const char *wire, size_t length, onesay_app_contract_create_app_session_request_t *out, size_t capacity);
bool onesay_app_contract_parse_app_session_resource_json(const char *wire, size_t length, onesay_app_contract_app_session_resource_t *out, size_t capacity);
bool onesay_app_contract_parse_app_session_admission_resource_json(const char *wire, size_t length, onesay_app_contract_app_session_admission_resource_t *out, size_t capacity);
bool onesay_app_contract_parse_close_app_session_request_json(const char *wire, size_t length, onesay_app_contract_close_app_session_request_t *out, size_t capacity);
bool onesay_app_contract_parse_revoke_app_session_request_json(const char *wire, size_t length, onesay_app_contract_revoke_app_session_request_t *out, size_t capacity);
bool onesay_app_contract_parse_app_session_action_availability_json(const char *wire, size_t length, onesay_app_contract_app_session_action_availability_t *out, size_t capacity);
bool onesay_app_contract_parse_app_session_capabilities_resource_json(const char *wire, size_t length, onesay_app_contract_app_session_capabilities_resource_t *out, size_t capacity);
bool onesay_app_contract_parse_device_capability_envelope_json(const char *wire, size_t length, onesay_app_contract_device_capability_envelope_t *out, size_t capacity);
bool onesay_app_contract_parse_application_requirements_envelope_json(const char *wire, size_t length, onesay_app_contract_application_requirements_envelope_t *out, size_t capacity);
bool onesay_app_contract_parse_application_compatibility_envelope_json(const char *wire, size_t length, onesay_app_contract_application_compatibility_envelope_t *out, size_t capacity);
bool onesay_app_contract_parse_app_session_envelope_json(const char *wire, size_t length, onesay_app_contract_app_session_envelope_t *out, size_t capacity);
bool onesay_app_contract_parse_app_session_admission_envelope_json(const char *wire, size_t length, onesay_app_contract_app_session_admission_envelope_t *out, size_t capacity);
bool onesay_app_contract_parse_app_session_capabilities_envelope_json(const char *wire, size_t length, onesay_app_contract_app_session_capabilities_envelope_t *out, size_t capacity);
bool onesay_app_contract_parse_get_application_requirements_input_json(const char *wire, size_t length, onesay_app_contract_get_application_requirements_input_t *out, size_t capacity);
bool onesay_app_contract_parse_replace_application_requirements_input_json(const char *wire, size_t length, onesay_app_contract_replace_application_requirements_input_t *out, size_t capacity);
bool onesay_app_contract_parse_evaluate_application_compatibility_input_json(const char *wire, size_t length, onesay_app_contract_evaluate_application_compatibility_input_t *out, size_t capacity);
bool onesay_app_contract_parse_app_session_selector_json(const char *wire, size_t length, onesay_app_contract_app_session_selector_t *out, size_t capacity);
bool onesay_app_contract_parse_app_session_audit_reference_json(const char *wire, size_t length, onesay_app_contract_app_session_audit_reference_t *out, size_t capacity);
/* Snapshot continuity only; no current authorization or domain mutation.
 * Previous NULL with zero length means first observation (including terminal).
 * All byte spans are bounded; the function never writes either input. */
bool onesay_app_contract_validate_session_snapshot_transition_json(const char *previous_wire, size_t previous_length, const char *next_wire, size_t next_length, const char *observed_at, size_t observed_length);
#ifdef __cplusplus
}
#endif

#endif
