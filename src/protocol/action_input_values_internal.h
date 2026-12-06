/* Generated from canonical Action specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_INTERNAL_ACTION_INPUT_VALUES_H
#define ONESAY_INTERNAL_ACTION_INPUT_VALUES_H
#include "onesay_action_input_contract.h"
#include "contract_json.h"
/* Existing canonical primitives and Action value normalization, extracted from
 * Consent. Only schema-validated owned values may enter these private helpers.
 * An unsuccessful normalization may change its candidate; never publish it. */
#include "canonical_json_internal.h"

/* Generated from the same Unicode White_Space predicate used by the shared
 * JavaScript reference; no locale-sensitive C classification is involved. */
static inline size_t cc_white_prefix(const char *value, size_t length) {
    if (length >= 1U && memcmp(value, "\x09", 1U) == 0) return 1U;
    if (length >= 1U && memcmp(value, "\x0a", 1U) == 0) return 1U;
    if (length >= 1U && memcmp(value, "\x0b", 1U) == 0) return 1U;
    if (length >= 1U && memcmp(value, "\x0c", 1U) == 0) return 1U;
    if (length >= 1U && memcmp(value, "\x0d", 1U) == 0) return 1U;
    if (length >= 1U && memcmp(value, "\x20", 1U) == 0) return 1U;
    if (length >= 2U && memcmp(value, "\xc2\x85", 2U) == 0) return 2U;
    if (length >= 2U && memcmp(value, "\xc2\xa0", 2U) == 0) return 2U;
    if (length >= 3U && memcmp(value, "\xe1\x9a\x80", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\x80", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\x81", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\x82", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\x83", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\x84", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\x85", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\x86", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\x87", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\x88", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\x89", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\x8a", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\xa8", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\xa9", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x80\xaf", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe2\x81\x9f", 3U) == 0) return 3U;
    if (length >= 3U && memcmp(value, "\xe3\x80\x80", 3U) == 0) return 3U;
    return 0U;
}

static inline bool cc_trim_bounds(const char *value, size_t capacity, size_t *start, size_t *end) {
    size_t length, cursor, width;
    if (!cc_length(value, capacity, &length)) return false;
    cursor = 0U;
    while (cursor < length && (width = cc_white_prefix(value + cursor, length - cursor)) != 0U) cursor += width;
    *start = cursor; *end = cursor;
    while (cursor < length) {
        width = cc_white_prefix(value + cursor, length - cursor);
        if (width == 0U) {
            if ((uint8_t)value[cursor] < 0x20U) width = 1U;
            else {
                char validated[5]; size_t used = 0U;
                if (!onesay_json_append_raw_utf8(value + cursor, length - cursor, &width, validated, sizeof(validated), &used)) return false;
            }
            *end = cursor + width;
        }
        cursor += width;
    }
    return true;
}

struct aw_association { const char *id; const char *values[1]; size_t count; };
static const struct aw_association aw_capabilities[] = {
    { "audio.input", { "audio.pcm_s16le.v1" }, 1U }
};
static const struct aw_association aw_actions[] = {
    { "room.create", { NULL }, 0U },
    { "room.close", { NULL }, 0U },
    { "task.cancel", { NULL }, 0U },
    { "signal.open", { "audio.input" }, 1U }
};
static const struct aw_association *aw_lookup(const struct aw_association *entries, size_t count, const char *id) { size_t i; for (i = 0U; i < count; i++) if (strcmp(entries[i].id, id) == 0) return &entries[i]; return NULL; }
static bool aw_contains(const struct aw_association *entry, const char *value) { size_t i; for (i = 0U; i < entry->count; i++) if (strcmp(entry->values[i], value) == 0) return true; return false; }
static bool aw_policy(const onesay_app_contract_capability_requirement_t *required_caps, size_t required_count, const onesay_app_contract_capability_requirement_t *optional_caps, size_t optional_count, const onesay_app_contract_application_action_requirement_t *required_actions, size_t required_action_count, const onesay_app_contract_application_action_requirement_t *optional_actions, size_t optional_action_count) {
    const onesay_app_contract_capability_requirement_t *caps[2] = { required_caps, optional_caps };
    const onesay_app_contract_application_action_requirement_t *actions[2] = { required_actions, optional_actions };
    size_t counts[2] = { required_count, optional_count }, action_counts[2] = { required_action_count, optional_action_count };
    size_t set, i, previous_set, previous, profile;
    if (required_action_count + optional_action_count > 16U) return false;
    for (set = 0U; set < 2U; set++) for (i = 0U; i < counts[set]; i++) {
        const onesay_app_contract_capability_requirement_t *item = &caps[set][i];
        const struct aw_association *entry = aw_lookup(aw_capabilities, sizeof(aw_capabilities)/sizeof(aw_capabilities[0]), item->id);
        if (entry == NULL) return false;
        for (profile = 0U; profile < item->signal_profiles.count; profile++) if (!aw_contains(entry, item->signal_profiles.items[profile])) return false;
        for (previous_set = 0U; previous_set <= set; previous_set++) for (previous = 0U; previous < (previous_set == set ? i : counts[previous_set]); previous++) if (strcmp(item->id, caps[previous_set][previous].id) == 0) return false;
    }
    for (set = 0U; set < 2U; set++) for (i = 0U; i < action_counts[set]; i++) {
        const onesay_app_contract_application_action_requirement_t *item = &actions[set][i];
        const struct aw_association *entry = aw_lookup(aw_actions, sizeof(aw_actions)/sizeof(aw_actions[0]), item->action_id);
        bool declared = false;
        if (entry == NULL) return false;
        for (previous_set = 0U; previous_set <= set; previous_set++) for (previous = 0U; previous < (previous_set == set ? i : action_counts[previous_set]); previous++) if (strcmp(item->action_id, actions[previous_set][previous].action_id) == 0) return false;
        if (entry->count == 0U) { if (item->capability_id.has_value) return false; continue; }
        if (!item->capability_id.has_value || !aw_contains(entry, item->capability_id.value)) return false;
        for (previous_set = 0U; previous_set <= set; previous_set++) for (previous = 0U; previous < counts[previous_set]; previous++) if (strcmp(item->capability_id.value, caps[previous_set][previous].id) == 0) declared = true;
        if (!declared) return false;
    }
    return true;
}

static inline bool ai_normalize_room_create(onesay_action_room_create_input_t *input) {
        size_t start, end, length, entry;
        if (!cc_trim_bounds(input->name, sizeof(input->name), &start, &end) || end == start || end - start > 200U) return false;
        memmove(input->name, input->name + start, end - start);
        memset(input->name + end - start, 0, sizeof(input->name) - (end - start));
        if (!input->ttl_seconds.has_value) { input->ttl_seconds.has_value = true; input->ttl_seconds.value = 900; }
        if (!input->metadata.has_value) { memset(&input->metadata.value, 0, sizeof(input->metadata.value)); input->metadata.has_value = true; }
        if (input->metadata.value.count > 32U) return false;
        for (entry = 0U; entry < input->metadata.value.count; entry++) {
            if (!cc_trim_bounds(input->metadata.value.entries[entry].key, sizeof(input->metadata.value.entries[entry].key), &start, &end) ||
                !cc_length(input->metadata.value.entries[entry].key, sizeof(input->metadata.value.entries[entry].key), &length) || start != 0U || end != length || length > 64U ||
                !cc_length(input->metadata.value.entries[entry].value, sizeof(input->metadata.value.entries[entry].value), &length) || length > 512U) return false;
        }
        return true;
}
static inline bool ai_normalize_signal_open(onesay_action_signal_open_input_t *input) {
    size_t length;
    return cc_length(input->client_signal_stream_id, sizeof(input->client_signal_stream_id), &length) && length <= 128U;
}
static inline bool ai_normalize_application_requirements_replace(onesay_app_contract_replace_application_requirements_input_t *input) {
    return aw_policy(input->required_capabilities.items, input->required_capabilities.count, input->optional_capabilities.items, input->optional_capabilities.count,
        input->required_actions.items, input->required_actions.count, input->optional_actions.items, input->optional_actions.count);
}

static inline bool ai_normalize_room_close(onesay_action_room_close_input_t *input) { return input != NULL; }
static inline bool ai_normalize_task_cancel(onesay_action_task_cancel_input_t *input) { return input != NULL; }
static inline bool ai_normalize_application_requirements_read(onesay_app_contract_get_application_requirements_input_t *input) { return input != NULL; }
static inline bool ai_normalize_application_compatibility_read(onesay_app_contract_evaluate_application_compatibility_input_t *input) { return input != NULL; }
static inline bool ai_normalize_app_session_create(onesay_app_contract_create_app_session_request_t *input) { return input != NULL; }
static inline bool ai_normalize_app_session_read(onesay_app_contract_app_session_selector_t *input) { return input != NULL; }
static inline bool ai_normalize_app_session_close(onesay_app_contract_app_session_selector_t *input) { return input != NULL; }
static inline bool ai_normalize_app_session_revoke(onesay_app_contract_app_session_selector_t *input) { return input != NULL; }
static inline bool ai_normalize_app_session_capabilities_read(onesay_app_contract_app_session_selector_t *input) { return input != NULL; }
static inline bool ai_normalize_delegation_standing_create(onesay_action_delegation_standing_create_input_t *input) { return input != NULL; }
static inline bool ai_normalize_delegation_standing_revoke(onesay_action_delegation_standing_revoke_input_t *input) { return input != NULL; }
static inline bool ai_normalize_device_agent_call_start(onesay_action_device_agent_call_start_input_t *input) { return input != NULL; }
static inline bool ai_normalize_device_agent_call_read(onesay_action_device_agent_call_read_input_t *input) { return input != NULL; }
static inline bool ai_normalize_rtc_connection_create(onesay_action_rtc_connection_create_input_t *input) { return input != NULL; }
static inline bool ai_normalize_rtc_connection_read(onesay_action_rtc_connection_read_input_t *input) { return input != NULL; }
static inline bool ai_normalize_rtc_connection_revoke(onesay_action_rtc_connection_revoke_input_t *input) { return input != NULL; }
static inline bool ai_normalize_rtc_media_key_read(onesay_action_rtc_media_key_read_input_t *input) { return input != NULL; }
static inline bool ai_normalize_rtc_connection_presence_read(onesay_action_rtc_connection_presence_read_input_t *input) { return input != NULL; }
static inline bool ai_normalize_rtc_publication_end(onesay_action_rtc_publication_end_input_t *input) { return input != NULL; }
static inline bool ai_normalize_agent_execution_create(onesay_action_agent_execution_create_input_t *input) { return input != NULL; }
static inline bool ai_normalize_agent_execution_read(onesay_action_agent_execution_read_input_t *input) { return input != NULL; }
static inline bool ai_normalize_agent_execution_stop(onesay_action_agent_execution_stop_input_t *input) { return input != NULL; }
static inline bool ai_normalize_agent_sandbox_session_read(onesay_action_agent_sandbox_session_read_input_t *input) { return input != NULL; }
static inline bool ai_normalize_agent_sandbox_start(onesay_action_agent_sandbox_start_input_t *input) { return input != NULL; }
static inline bool ai_normalize_agent_sandbox_stop(onesay_action_agent_sandbox_stop_input_t *input) { return input != NULL; }
static inline bool ai_normalize_agent_sandbox_action_approve(onesay_action_agent_sandbox_action_approve_input_t *input) { return input != NULL; }
static inline bool ai_normalize_inbox_enable(onesay_action_inbox_enable_input_t *input) { return input != NULL; }
static inline bool ai_normalize_inbox_disable(onesay_action_inbox_disable_input_t *input) { return input != NULL; }
static inline bool ai_normalize_inbox_read(onesay_action_inbox_read_input_t *input) { return input != NULL; }
static inline bool ai_normalize_inbox_credentials_rotate(onesay_action_inbox_credentials_rotate_input_t *input) { return input != NULL; }
static inline bool ai_normalize_artifact_list(onesay_action_artifact_list_input_t *input) { return input != NULL; }
static inline bool ai_normalize_artifact_read(onesay_action_artifact_read_input_t *input) { return input != NULL; }
static inline bool ai_normalize_artifact_summary_create(onesay_action_artifact_summary_create_input_t *input) { return input != NULL; }
static inline bool ai_normalize_call_content_retain(onesay_action_call_content_retain_input_t *input) { return input != NULL; }
static inline bool ai_normalize_call_content_withdraw(onesay_action_call_content_withdraw_input_t *input) { return input != NULL; }
static inline bool ai_normalize_agent_call_start(onesay_action_agent_call_start_input_t *input) { return input != NULL; }
static inline bool ai_normalize_voice_widget_publish(onesay_action_voice_widget_publish_input_t *input) { return input != NULL; }
static inline bool ai_normalize_commerce_catalog_read(onesay_action_commerce_catalog_read_input_t *input) { return input != NULL; }
static inline bool ai_normalize_commerce_order_read(onesay_action_commerce_order_read_input_t *input) { return input != NULL; }
static inline bool ai_normalize_commerce_order_quote(onesay_action_commerce_order_quote_input_t *input) { return input != NULL; }
static inline bool ai_normalize_commerce_order_create(onesay_action_commerce_order_create_input_t *input) { return input != NULL; }
static inline bool ai_normalize_commerce_order_lines_replace(onesay_action_commerce_order_lines_replace_input_t *input) { return input != NULL; }
static inline bool ai_normalize_commerce_order_submit(onesay_action_commerce_order_submit_input_t *input) { return input != NULL; }
static inline bool ai_normalize_commerce_order_payment_request(onesay_action_commerce_order_payment_request_input_t *input) { return input != NULL; }
static inline bool ai_normalize_commerce_order_cancel(onesay_action_commerce_order_cancel_input_t *input) { return input != NULL; }
#endif
