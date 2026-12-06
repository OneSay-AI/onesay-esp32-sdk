/* Generated from canonical Delegation specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#include "delegation_digest_internal.h"
#include "delegation_execution.h"
#ifdef __cplusplus
#include <new>
#define DP_ALIGNOF(type) alignof(type)
#else
#define DP_ALIGNOF(type) _Alignof(type)
#endif

typedef struct { onesay_json_document_t document; jsmntok_t tokens[87U]; onesay_delegation_binding_t candidate; onesay_delegation_binding_t scratch; } dp_work_DelegationBinding;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[1409U]; onesay_delegation_create_delegation_request_t candidate; dc_scratch scratch; } dp_work_CreateDelegationRequest;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[11U]; onesay_delegation_create_standing_delegation_request_t candidate;  } dp_work_CreateStandingDelegationRequest;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[1U]; onesay_delegation_revoke_delegation_request_t candidate;  } dp_work_RevokeDelegationRequest;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[5U]; onesay_delegation_consent_execution_binding_t candidate;  } dp_work_ConsentExecutionBinding;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[1U]; onesay_delegation_timestamp_t candidate;  } dp_work_DelegationTimestamp;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[15U]; onesay_delegation_binding_snapshot_t candidate;  } dp_work_DelegationBindingSnapshot;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[271U]; onesay_delegation_resource_t candidate;  } dp_work_DelegationResource;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[273U]; onesay_delegation_response_t candidate;  } dp_work_DelegationResponse;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[27U]; onesay_delegation_standing_delegation_resource_t candidate;  } dp_work_StandingDelegationResource;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[29U]; onesay_delegation_widget_standing_delegation_resource_t candidate;  } dp_work_WidgetStandingDelegationResource;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[29U]; onesay_delegation_standing_delegation_response_t candidate;  } dp_work_StandingDelegationResponse;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[3U]; onesay_delegation_standing_delegation_device_selector_t candidate;  } dp_work_StandingDelegationDeviceSelector;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[30U]; onesay_delegation_standing_delegation_list_response_t candidate;  } dp_work_StandingDelegationListResponse;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[9U]; onesay_delegation_list_delegations_query_t candidate;  } dp_work_ListDelegationsQuery;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[27105U]; onesay_delegation_list_response_t candidate;  } dp_work_DelegationListResponse;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[3U]; onesay_delegation_selector_t candidate;  } dp_work_DelegationSelector;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[9U]; onesay_delegation_read_input_t candidate;  } dp_work_DelegationReadInput;
typedef struct { onesay_json_document_t document; jsmntok_t tokens[1409U]; onesay_delegation_create_delegation_request_t candidate; dc_scratch scratch; onesay_delegation_binding_snapshots_t snapshots; } dp_work_BindingSnapshots;
size_t onesay_delegation_workspace_size(unsigned kind) {
 switch (kind) { case ONESAY_DELEGATION_WORKSPACE_DELEGATION_BINDING: return sizeof(dp_work_DelegationBinding);
case ONESAY_DELEGATION_WORKSPACE_CREATE_DELEGATION_REQUEST: return sizeof(dp_work_CreateDelegationRequest);
case ONESAY_DELEGATION_WORKSPACE_CREATE_STANDING_DELEGATION_REQUEST: return sizeof(dp_work_CreateStandingDelegationRequest);
case ONESAY_DELEGATION_WORKSPACE_REVOKE_DELEGATION_REQUEST: return sizeof(dp_work_RevokeDelegationRequest);
case ONESAY_DELEGATION_WORKSPACE_CONSENT_EXECUTION_BINDING: return sizeof(dp_work_ConsentExecutionBinding);
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_TIMESTAMP: return sizeof(dp_work_DelegationTimestamp);
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_BINDING_SNAPSHOT: return sizeof(dp_work_DelegationBindingSnapshot);
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_RESOURCE: return sizeof(dp_work_DelegationResource);
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_RESPONSE: return sizeof(dp_work_DelegationResponse);
case ONESAY_DELEGATION_WORKSPACE_STANDING_DELEGATION_RESOURCE: return sizeof(dp_work_StandingDelegationResource);
case ONESAY_DELEGATION_WORKSPACE_WIDGET_STANDING_DELEGATION_RESOURCE: return sizeof(dp_work_WidgetStandingDelegationResource);
case ONESAY_DELEGATION_WORKSPACE_STANDING_DELEGATION_RESPONSE: return sizeof(dp_work_StandingDelegationResponse);
case ONESAY_DELEGATION_WORKSPACE_STANDING_DELEGATION_DEVICE_SELECTOR: return sizeof(dp_work_StandingDelegationDeviceSelector);
case ONESAY_DELEGATION_WORKSPACE_STANDING_DELEGATION_LIST_RESPONSE: return sizeof(dp_work_StandingDelegationListResponse);
case ONESAY_DELEGATION_WORKSPACE_LIST_DELEGATIONS_QUERY: return sizeof(dp_work_ListDelegationsQuery);
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_LIST_RESPONSE: return sizeof(dp_work_DelegationListResponse);
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_SELECTOR: return sizeof(dp_work_DelegationSelector);
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_READ_INPUT: return sizeof(dp_work_DelegationReadInput);
case ONESAY_DELEGATION_WORKSPACE_BINDING_SNAPSHOTS: return sizeof(dp_work_BindingSnapshots); default: return 0U; }
}
size_t onesay_delegation_workspace_alignment(void) {
 size_t result = 1U;
 if (result < DP_ALIGNOF(dp_work_DelegationBinding)) result = DP_ALIGNOF(dp_work_DelegationBinding);
if (result < DP_ALIGNOF(dp_work_CreateDelegationRequest)) result = DP_ALIGNOF(dp_work_CreateDelegationRequest);
if (result < DP_ALIGNOF(dp_work_CreateStandingDelegationRequest)) result = DP_ALIGNOF(dp_work_CreateStandingDelegationRequest);
if (result < DP_ALIGNOF(dp_work_RevokeDelegationRequest)) result = DP_ALIGNOF(dp_work_RevokeDelegationRequest);
if (result < DP_ALIGNOF(dp_work_ConsentExecutionBinding)) result = DP_ALIGNOF(dp_work_ConsentExecutionBinding);
if (result < DP_ALIGNOF(dp_work_DelegationTimestamp)) result = DP_ALIGNOF(dp_work_DelegationTimestamp);
if (result < DP_ALIGNOF(dp_work_DelegationBindingSnapshot)) result = DP_ALIGNOF(dp_work_DelegationBindingSnapshot);
if (result < DP_ALIGNOF(dp_work_DelegationResource)) result = DP_ALIGNOF(dp_work_DelegationResource);
if (result < DP_ALIGNOF(dp_work_DelegationResponse)) result = DP_ALIGNOF(dp_work_DelegationResponse);
if (result < DP_ALIGNOF(dp_work_StandingDelegationResource)) result = DP_ALIGNOF(dp_work_StandingDelegationResource);
if (result < DP_ALIGNOF(dp_work_WidgetStandingDelegationResource)) result = DP_ALIGNOF(dp_work_WidgetStandingDelegationResource);
if (result < DP_ALIGNOF(dp_work_StandingDelegationResponse)) result = DP_ALIGNOF(dp_work_StandingDelegationResponse);
if (result < DP_ALIGNOF(dp_work_StandingDelegationDeviceSelector)) result = DP_ALIGNOF(dp_work_StandingDelegationDeviceSelector);
if (result < DP_ALIGNOF(dp_work_StandingDelegationListResponse)) result = DP_ALIGNOF(dp_work_StandingDelegationListResponse);
if (result < DP_ALIGNOF(dp_work_ListDelegationsQuery)) result = DP_ALIGNOF(dp_work_ListDelegationsQuery);
if (result < DP_ALIGNOF(dp_work_DelegationListResponse)) result = DP_ALIGNOF(dp_work_DelegationListResponse);
if (result < DP_ALIGNOF(dp_work_DelegationSelector)) result = DP_ALIGNOF(dp_work_DelegationSelector);
if (result < DP_ALIGNOF(dp_work_DelegationReadInput)) result = DP_ALIGNOF(dp_work_DelegationReadInput);
if (result < DP_ALIGNOF(dp_work_BindingSnapshots)) result = DP_ALIGNOF(dp_work_BindingSnapshots);
 return result;
}

static bool dp_span(const void *pointer, size_t length) {
    return pointer != NULL && length <= UINTPTR_MAX - (uintptr_t)pointer;
}
static bool dp_overlap(const void *left, size_t left_size, const void *right, size_t right_size) {
    return left_size != 0U && right_size != 0U &&
        (uintptr_t)left < (uintptr_t)right + right_size && (uintptr_t)right < (uintptr_t)left + left_size;
}

static bool dp_parse(unsigned kind, const char *wire, size_t length, size_t limit,
    void *workspace, size_t workspace_capacity, const onesay_contract_sha256_t *crypto,
    void *output, size_t output_capacity, size_t output_size, size_t output_alignment) {
    onesay_contract_sha256_t adapter;
    bool valid = false;
    size_t required = onesay_delegation_workspace_size(kind);
    size_t alignment = onesay_delegation_workspace_alignment();
    size_t clear_size = output_capacity < output_size ? output_capacity : output_size;
    bool output_span = dp_span(output, clear_size);
    if (!output_span || output_capacity < output_size || (uintptr_t)output % output_alignment != 0U ||
        !dp_span(wire, length) || length == 0U || length > limit ||
        required == 0U || workspace_capacity < required || !dp_span(workspace, required) ||
        (uintptr_t)workspace % alignment != 0U ||
        dp_overlap(workspace, required, wire, length) ||
        dp_overlap(workspace, required, output, clear_size)) goto failed;
    /* The descriptor and opaque adapter state belong to the caller. Copy the
     * descriptor before parsing; its state must not alias any parser buffer. */
    if (crypto != NULL) {
        if (!dp_span(crypto, sizeof(*crypto)) ||
            dp_overlap(workspace, required, crypto, sizeof(*crypto)) ||
            dp_overlap(output, clear_size, crypto, sizeof(*crypto))) goto failed;
        memcpy(&adapter, crypto, sizeof(adapter));
        crypto = &adapter;
    }
    switch (kind) { case ONESAY_DELEGATION_WORKSPACE_DELEGATION_BINDING: {
#ifdef __cplusplus
 dp_work_DelegationBinding *work = ::new (workspace) dp_work_DelegationBinding();
#else
 dp_work_DelegationBinding *work = (dp_work_DelegationBinding *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_binding_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 87U) && dw_decode_DelegationBinding(&work->document, 0, value) && dc_binding(value, &work->scratch);
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_DelegationBinding();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_CREATE_DELEGATION_REQUEST: {
#ifdef __cplusplus
 dp_work_CreateDelegationRequest *work = ::new (workspace) dp_work_CreateDelegationRequest();
#else
 dp_work_CreateDelegationRequest *work = (dp_work_CreateDelegationRequest *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_create_delegation_request_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 1409U) && dw_decode_CreateDelegationRequest(&work->document, 0, value) && dc_create(value, &work->scratch);
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_CreateDelegationRequest();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_CREATE_STANDING_DELEGATION_REQUEST: {
#ifdef __cplusplus
 dp_work_CreateStandingDelegationRequest *work = ::new (workspace) dp_work_CreateStandingDelegationRequest();
#else
 dp_work_CreateStandingDelegationRequest *work = (dp_work_CreateStandingDelegationRequest *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_create_standing_delegation_request_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 11U) && dw_decode_CreateStandingDelegationRequest(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_CreateStandingDelegationRequest();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_REVOKE_DELEGATION_REQUEST: {
#ifdef __cplusplus
 dp_work_RevokeDelegationRequest *work = ::new (workspace) dp_work_RevokeDelegationRequest();
#else
 dp_work_RevokeDelegationRequest *work = (dp_work_RevokeDelegationRequest *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_revoke_delegation_request_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 1U) && dw_decode_RevokeDelegationRequest(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_RevokeDelegationRequest();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_CONSENT_EXECUTION_BINDING: {
#ifdef __cplusplus
 dp_work_ConsentExecutionBinding *work = ::new (workspace) dp_work_ConsentExecutionBinding();
#else
 dp_work_ConsentExecutionBinding *work = (dp_work_ConsentExecutionBinding *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_consent_execution_binding_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 5U) && dw_decode_ConsentExecutionBinding(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_ConsentExecutionBinding();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_TIMESTAMP: {
#ifdef __cplusplus
 dp_work_DelegationTimestamp *work = ::new (workspace) dp_work_DelegationTimestamp();
#else
 dp_work_DelegationTimestamp *work = (dp_work_DelegationTimestamp *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_timestamp_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 1U) && dw_decode_DelegationTimestamp(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_DelegationTimestamp();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_BINDING_SNAPSHOT: {
#ifdef __cplusplus
 dp_work_DelegationBindingSnapshot *work = ::new (workspace) dp_work_DelegationBindingSnapshot();
#else
 dp_work_DelegationBindingSnapshot *work = (dp_work_DelegationBindingSnapshot *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_binding_snapshot_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 15U) && dw_decode_DelegationBindingSnapshot(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_DelegationBindingSnapshot();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_RESOURCE: {
#ifdef __cplusplus
 dp_work_DelegationResource *work = ::new (workspace) dp_work_DelegationResource();
#else
 dp_work_DelegationResource *work = (dp_work_DelegationResource *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_resource_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 271U) && dw_decode_DelegationResource(&work->document, 0, value) && dc_resource(value);
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_DelegationResource();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_RESPONSE: {
#ifdef __cplusplus
 dp_work_DelegationResponse *work = ::new (workspace) dp_work_DelegationResponse();
#else
 dp_work_DelegationResponse *work = (dp_work_DelegationResponse *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_response_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 273U) && dw_decode_DelegationResponse(&work->document, 0, value) && dc_resource(&value->data);
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_DelegationResponse();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_STANDING_DELEGATION_RESOURCE: {
#ifdef __cplusplus
 dp_work_StandingDelegationResource *work = ::new (workspace) dp_work_StandingDelegationResource();
#else
 dp_work_StandingDelegationResource *work = (dp_work_StandingDelegationResource *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_standing_delegation_resource_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 27U) && dw_decode_StandingDelegationResource(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_StandingDelegationResource();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_WIDGET_STANDING_DELEGATION_RESOURCE: {
#ifdef __cplusplus
 dp_work_WidgetStandingDelegationResource *work = ::new (workspace) dp_work_WidgetStandingDelegationResource();
#else
 dp_work_WidgetStandingDelegationResource *work = (dp_work_WidgetStandingDelegationResource *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_widget_standing_delegation_resource_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 29U) && dw_decode_WidgetStandingDelegationResource(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_WidgetStandingDelegationResource();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_STANDING_DELEGATION_RESPONSE: {
#ifdef __cplusplus
 dp_work_StandingDelegationResponse *work = ::new (workspace) dp_work_StandingDelegationResponse();
#else
 dp_work_StandingDelegationResponse *work = (dp_work_StandingDelegationResponse *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_standing_delegation_response_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 29U) && dw_decode_StandingDelegationResponse(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_StandingDelegationResponse();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_STANDING_DELEGATION_DEVICE_SELECTOR: {
#ifdef __cplusplus
 dp_work_StandingDelegationDeviceSelector *work = ::new (workspace) dp_work_StandingDelegationDeviceSelector();
#else
 dp_work_StandingDelegationDeviceSelector *work = (dp_work_StandingDelegationDeviceSelector *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_standing_delegation_device_selector_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 3U) && dw_decode_StandingDelegationDeviceSelector(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_StandingDelegationDeviceSelector();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_STANDING_DELEGATION_LIST_RESPONSE: {
#ifdef __cplusplus
 dp_work_StandingDelegationListResponse *work = ::new (workspace) dp_work_StandingDelegationListResponse();
#else
 dp_work_StandingDelegationListResponse *work = (dp_work_StandingDelegationListResponse *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_standing_delegation_list_response_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 30U) && dw_decode_StandingDelegationListResponse(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_StandingDelegationListResponse();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_LIST_DELEGATIONS_QUERY: {
#ifdef __cplusplus
 dp_work_ListDelegationsQuery *work = ::new (workspace) dp_work_ListDelegationsQuery();
#else
 dp_work_ListDelegationsQuery *work = (dp_work_ListDelegationsQuery *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_list_delegations_query_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 9U) && dw_decode_ListDelegationsQuery(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_ListDelegationsQuery();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_LIST_RESPONSE: {
#ifdef __cplusplus
 dp_work_DelegationListResponse *work = ::new (workspace) dp_work_DelegationListResponse();
#else
 dp_work_DelegationListResponse *work = (dp_work_DelegationListResponse *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_list_response_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 27105U) && dw_decode_DelegationListResponse(&work->document, 0, value) && dc_list(value);
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_DelegationListResponse();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_SELECTOR: {
#ifdef __cplusplus
 dp_work_DelegationSelector *work = ::new (workspace) dp_work_DelegationSelector();
#else
 dp_work_DelegationSelector *work = (dp_work_DelegationSelector *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_selector_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 3U) && dw_decode_DelegationSelector(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_DelegationSelector();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_DELEGATION_READ_INPUT: {
#ifdef __cplusplus
 dp_work_DelegationReadInput *work = ::new (workspace) dp_work_DelegationReadInput();
#else
 dp_work_DelegationReadInput *work = (dp_work_DelegationReadInput *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_read_input_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 9U) && dw_decode_DelegationReadInput(&work->document, 0, value) && true;
 if (valid) memcpy(output, value, sizeof(*value));
#ifdef __cplusplus
 work->~dp_work_DelegationReadInput();
#endif
 break;
}
case ONESAY_DELEGATION_WORKSPACE_BINDING_SNAPSHOTS: {
#ifdef __cplusplus
 dp_work_BindingSnapshots *work = ::new (workspace) dp_work_BindingSnapshots();
#else
 dp_work_BindingSnapshots *work = (dp_work_BindingSnapshots *)workspace;
#endif
 memset(work, 0, sizeof(*work));
 onesay_delegation_create_delegation_request_t *value = &work->candidate;
 valid = aw_value_document(wire, length, limit, &work->document, work->tokens, 1409U) && dw_decode_CreateDelegationRequest(&work->document, 0, value) && dc_create(value, &work->scratch) && dc_snapshots(value, &work->scratch, crypto, &work->snapshots);
 if (valid) memcpy(output, &work->snapshots, sizeof(work->snapshots));
#ifdef __cplusplus
 work->~dp_work_BindingSnapshots();
#endif
 break;
} default: break; }
    onesay_json_secure_zero(workspace, required);
    onesay_json_secure_zero(&adapter, sizeof(adapter));
failed:
    if (!valid && output_span) onesay_json_secure_zero(output, clear_size);
    return valid;
}
bool onesay_delegation_parse_binding(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_binding_t *output, size_t output_capacity) {
 return dp_parse(0U, wire, length, 32768U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_binding_t));
}
bool onesay_delegation_parse_create_delegation_request(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_create_delegation_request_t *output, size_t output_capacity) {
 return dp_parse(1U, wire, length, 32768U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_create_delegation_request_t));
}
bool onesay_delegation_parse_create_standing_delegation_request(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_create_standing_delegation_request_t *output, size_t output_capacity) {
 return dp_parse(2U, wire, length, 32768U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_create_standing_delegation_request_t));
}
bool onesay_delegation_parse_revoke_delegation_request(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_revoke_delegation_request_t *output, size_t output_capacity) {
 return dp_parse(3U, wire, length, 32768U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_revoke_delegation_request_t));
}
bool onesay_delegation_parse_consent_execution_binding(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_consent_execution_binding_t *output, size_t output_capacity) {
 return dp_parse(4U, wire, length, 32768U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_consent_execution_binding_t));
}
bool onesay_delegation_parse_timestamp(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_timestamp_t *output, size_t output_capacity) {
 return dp_parse(5U, wire, length, 32768U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_timestamp_t));
}
bool onesay_delegation_parse_binding_snapshot(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_binding_snapshot_t *output, size_t output_capacity) {
 return dp_parse(6U, wire, length, 32768U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_binding_snapshot_t));
}
bool onesay_delegation_parse_resource(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_resource_t *output, size_t output_capacity) {
 return dp_parse(7U, wire, length, 131072U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_resource_t));
}
bool onesay_delegation_parse_response(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_response_t *output, size_t output_capacity) {
 return dp_parse(8U, wire, length, 131072U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_response_t));
}
bool onesay_delegation_parse_standing_delegation_resource(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_standing_delegation_resource_t *output, size_t output_capacity) {
 return dp_parse(9U, wire, length, 131072U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_standing_delegation_resource_t));
}
bool onesay_delegation_parse_widget_standing_delegation_resource(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_widget_standing_delegation_resource_t *output, size_t output_capacity) {
 return dp_parse(10U, wire, length, 131072U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_widget_standing_delegation_resource_t));
}
bool onesay_delegation_parse_standing_delegation_response(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_standing_delegation_response_t *output, size_t output_capacity) {
 return dp_parse(11U, wire, length, 131072U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_standing_delegation_response_t));
}
bool onesay_delegation_parse_standing_delegation_device_selector(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_standing_delegation_device_selector_t *output, size_t output_capacity) {
 return dp_parse(12U, wire, length, 32768U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_standing_delegation_device_selector_t));
}
bool onesay_delegation_parse_standing_delegation_list_response(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_standing_delegation_list_response_t *output, size_t output_capacity) {
 return dp_parse(13U, wire, length, 131072U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_standing_delegation_list_response_t));
}
bool onesay_delegation_parse_list_delegations_query(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_list_delegations_query_t *output, size_t output_capacity) {
 return dp_parse(14U, wire, length, 32768U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_list_delegations_query_t));
}
bool onesay_delegation_parse_list_response(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_list_response_t *output, size_t output_capacity) {
 return dp_parse(15U, wire, length, 131072U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_list_response_t));
}
bool onesay_delegation_parse_selector(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_selector_t *output, size_t output_capacity) {
 return dp_parse(16U, wire, length, 32768U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_selector_t));
}
bool onesay_delegation_parse_read_input(const char *wire, size_t length, void *workspace, size_t workspace_capacity, onesay_delegation_read_input_t *output, size_t output_capacity) {
 return dp_parse(17U, wire, length, 32768U, workspace, workspace_capacity, NULL, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_read_input_t));
}
bool onesay_delegation_prepare_execution_selection(
    const char *transport, size_t transport_length, const char *operation, size_t operation_length,
    const char *id, size_t id_length, onesay_delegation_selector_t *output, size_t output_capacity) {
    static const char prefix[] = "{\"delegation_id\":\"";
    char wire[sizeof(prefix) - 1U + sizeof(output->delegation_id) - 1U + 2U];
    /* Only the three-token selector parser workspace, never the list/binding
     * workspace. Fundamental alignment also supports the shared parser ABI. */
    union { max_align_t alignment; dp_work_DelegationSelector value; } workspace;
    onesay_delegation_selector_t candidate;
    const size_t clear_size = output_capacity < sizeof(*output) ? output_capacity : sizeof(*output);
    const bool output_span = dp_span(output, clear_size);
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (!output_span || output_capacity < sizeof(*output) ||
        (uintptr_t)output % DP_ALIGNOF(onesay_delegation_selector_t) != 0U) goto done;
    /* The only absent representation is NULL with zero length. No ambient state. */
    if (id == NULL && id_length == 0U) { valid = true; goto done; }
    if (!dp_span(id, id_length) || id_length == 0U || id_length >= sizeof(candidate.delegation_id) ||
        onesay_delegation_execution_action(transport, transport_length, operation, operation_length) == NULL) goto done;
    memcpy(wire, prefix, sizeof(prefix) - 1U);
    memcpy(wire + sizeof(prefix) - 1U, id, id_length);
    memcpy(wire + sizeof(prefix) - 1U + id_length, "\"}", 2U);
    valid = onesay_delegation_parse_selector(wire, sizeof(prefix) - 1U + id_length + 2U,
        &workspace, sizeof(workspace), &candidate, sizeof(candidate));
    /* JSON escaping must never turn a different wire key into the selected ID. */
    if (valid) valid = strlen(candidate.delegation_id) == id_length &&
        memcmp(candidate.delegation_id, wire + sizeof(prefix) - 1U, id_length) == 0;
done:
    if (output_span) {
        if (valid) memcpy(output, &candidate, sizeof(candidate));
        else onesay_json_secure_zero(output, clear_size);
    }
    onesay_json_secure_zero(&workspace, sizeof(workspace));
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    onesay_json_secure_zero(wire, sizeof(wire));
    return valid;
}

bool onesay_delegation_binding_snapshots_json(const char *wire, size_t length, void *workspace, size_t workspace_capacity, const onesay_contract_sha256_t *crypto, onesay_delegation_binding_snapshots_t *output, size_t output_capacity) {
 return dp_parse(18U, wire, length, 32768U, workspace, workspace_capacity, crypto, output, output_capacity, sizeof(*output), DP_ALIGNOF(onesay_delegation_binding_snapshots_t));
}
bool onesay_delegation_execution_binding(const char *operation_id, size_t operation_length, const char *actor_id, size_t actor_length, const char *idempotency_key, size_t key_length, const onesay_contract_sha256_t *crypto, onesay_delegation_consent_execution_binding_t *output, size_t output_capacity) {
 dc_execution_input input; onesay_contract_sha256_t adapter; onesay_delegation_consent_execution_binding_t candidate;
 const size_t clear_size = output_capacity < sizeof(*output) ? output_capacity : sizeof(*output);
 bool valid = false, output_span = dp_span(output, clear_size);
 memset(&input, 0, sizeof(input)); memset(&adapter, 0, sizeof(adapter)); memset(&candidate, 0, sizeof(candidate));
 if (!output_span || output_capacity < sizeof(*output) || (uintptr_t)output % DP_ALIGNOF(onesay_delegation_consent_execution_binding_t) != 0U ||
     !dp_span(operation_id, operation_length) || !dp_span(actor_id, actor_length) || !dp_span(idempotency_key, key_length) ||
     !dp_span(crypto, sizeof(*crypto)) || dp_overlap(output, clear_size, crypto, sizeof(*crypto))) goto done;
 if (!dc_execution_input_copy(operation_id, operation_length, actor_id, actor_length, idempotency_key, key_length, &input)) goto done;
 memcpy(&adapter, crypto, sizeof(adapter));
 if (onesay_contract_hash_canonical(dc_execution_prefix, sizeof(dc_execution_prefix) - 1U, dc_emit_execution_input, &input, &adapter, candidate.idempotency_key_digest, sizeof(candidate.idempotency_key_digest))) {
     memcpy(candidate.operation_id, input.operation_id, sizeof(candidate.operation_id));
     memcpy(output, &candidate, sizeof(candidate)); valid = true;
 }
done:
 onesay_json_secure_zero(&candidate, sizeof(candidate)); onesay_json_secure_zero(&input, sizeof(input)); onesay_json_secure_zero(&adapter, sizeof(adapter));
 if (!valid && output_span) onesay_json_secure_zero(output, clear_size);
 return valid;
}
