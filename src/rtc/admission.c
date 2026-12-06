#include "admission.h"
#include "../control/response.h"
#define ONESAY_JSON_TOKEN_LIMIT 256U
#define ONESAY_JSON_DEPTH_LIMIT 12U
#include "../protocol/json.h"

static size_t bounded_length(const char *value, size_t capacity) {
    size_t size = 0U;
    if (value == NULL) return capacity;
    while (size < capacity && value[size] != '\0') size++;
    return size;
}

/* Reuse the existing calendar validation/number primitives. Only normalize the
 * UTC spelling emitted by the server; do not invent an RTC clock or scheduler. */
static bool expiry_parts(const char *value, uint64_t *seconds, uint32_t *nanos) {
    const size_t length = bounded_length(value, 36U);
    if (length < 20U || length > 30U || value[10] != 'T' || value[length - 1U] != 'Z' ||
        !onesay_json_valid_timestamp(value, length) || value[17] > '5') return false;
    const int year = onesay_json_timestamp_number(value, 0U, 4U);
    const int month = onesay_json_timestamp_number(value, 5U, 2U);
    const int day = onesay_json_timestamp_number(value, 8U, 2U);
    if (year < 1970) return false;
    int months[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) months[1] = 29;
    const int64_t through_previous = (int64_t)(year - 1) * 365 + (year - 1) / 4 - (year - 1) / 100 + (year - 1) / 400;
    const int64_t before_epoch = (int64_t)1969 * 365 + 1969 / 4 - 1969 / 100 + 1969 / 400;
    int64_t days = through_previous - before_epoch + day - 1;
    for (int index = 0; index < month - 1; index++) days += months[index];
    *seconds = (uint64_t)days * 86400U + (uint64_t)onesay_json_timestamp_number(value, 11U, 2U) * 3600U +
        (uint64_t)onesay_json_timestamp_number(value, 14U, 2U) * 60U + (uint64_t)onesay_json_timestamp_number(value, 17U, 2U);
    *nanos = 0U;
    if (value[19] == '.') {
        size_t digits = length - 21U;
        for (size_t index = 20U; index < length - 1U; index++) *nanos = *nanos * 10U + (uint32_t)(value[index] - '0');
        while (digits++ < 9U) *nanos *= 10U;
    }
    return true;
}

bool onesay_rtc_expiry_milliseconds(const char *timestamp, uint64_t *output) {
    uint64_t seconds = 0U;
    uint32_t nanos = 0U;
    if (output == NULL) return false;
    *output = 0U;
    if (!expiry_parts(timestamp, &seconds, &nanos)) return false;
    *output = seconds * 1000U + nanos / 1000000U;
    return true;
}

bool onesay_rtc_expiry_not_after(const char *a, const char *b) {
    uint64_t a_seconds = 0, b_seconds = 0;
    uint32_t a_nanos = 0, b_nanos = 0;
    return expiry_parts(a, &a_seconds, &a_nanos) && expiry_parts(b, &b_seconds, &b_nanos) &&
        (a_seconds < b_seconds || (a_seconds == b_seconds && a_nanos <= b_nanos));
}

bool onesay_rtc_expiry_interval_within(const char *start, const char *end, uint32_t maximum) {
    uint64_t start_seconds = 0, end_seconds = 0;
    uint32_t start_nanos = 0, end_nanos = 0;
    if (!expiry_parts(start, &start_seconds, &start_nanos) || !expiry_parts(end, &end_seconds, &end_nanos) ||
        end_seconds < start_seconds || (end_seconds == start_seconds && end_nanos < start_nanos)) return false;
    const uint64_t delta = end_seconds - start_seconds;
    return delta < maximum || (delta == maximum && end_nanos <= start_nanos);
}

bool onesay_rtc_expiry_valid(const char *timestamp) {
    uint64_t seconds = 0;
    uint32_t nanos = 0;
    return timestamp != NULL && expiry_parts(timestamp, &seconds, &nanos);
}

void onesay_rtc_clear_admission(onesay_rtc_admission_t *value) {
    if (value != NULL) onesay_json_secure_zero(value, sizeof(*value));
}

static bool exact_object(const onesay_json_document_t *doc, int object, const char *const *fields, size_t count) {
    if (!onesay_json_object_has_only_fields(doc, object, fields, count)) return false;
    for (size_t index = 0U; index < count; index++) if (onesay_json_field_index(doc, object, fields[index]) < 0) return false;
    return true;
}

static bool string_field(const onesay_json_document_t *doc, int object, const char *field, char *output, size_t capacity) {
    size_t length = 0U;
    return onesay_json_copy_small_string_field(doc, object, field, output, capacity, &length);
}

static bool null_field(const onesay_json_document_t *doc, int object, const char *field) {
    const int index = onesay_json_field_index(doc, object, field);
    if (index < 0) return false;
    const jsmntok_t *token = &doc->tokens[index];
    return token->type == JSMN_PRIMITIVE && token->end - token->start == 4 && memcmp(doc->message + token->start, "null", 4U) == 0;
}

static bool compact_token(const char *value) {
    size_t segment = 0U;
    unsigned dots = 0U;
    for (size_t index = 0U; value[index] != '\0'; index++) {
        const char c = value[index];
        if (c == '.') { if (segment == 0U || ++dots > 2U) return false; segment = 0U; }
        else {
            if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) return false;
            segment++;
        }
    }
    return dots == 2U && segment > 0U;
}

static bool secure_server_url(const char *value) {
    const size_t length = strlen(value);
    if (length < 10U || length > 2048U || memcmp(value, "wss://", 6U) != 0) return false;
    /* Production bootstrap never permits cleartext, userinfo, query/fragment or
     * backslash URL ambiguity. The official SDK owns actual URL/network parsing. */
    size_t authority_end = 6U;
    while (authority_end < length && value[authority_end] != '/') authority_end++;
    if (authority_end == 6U || value[6] == ':' || value[6] == '.') return false;
    for (size_t index = 6U; index < length; index++) {
        const unsigned char c = (unsigned char)value[index];
        if (c < 0x21U || c > 0x7eU || c == '@' || c == '?' || c == '#' || c == '\\') return false;
    }
    return true;
}

onesay_err_t onesay_rtc_decode_admission(const char *message, size_t length,
    const char *expected_room, const char *expected_app_session, onesay_rtc_admission_t *output) {
    static const char *const envelope[] = {"data"};
    static const char *const fields[] = {"connection_id","room_id","participant_id","app_session_id","service_kind","connection_generation","state","expires_at","revoked_at","connection_material","capabilities"};
    static const char *const material_fields[] = {"type","server_url","access_token","expires_at"};
    static const char *const capabilities[] = {"audio","data_packets","data_tracks","e2ee"};
    onesay_json_document_t doc = {0};
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT] = {0};
    uint64_t generation = 0U, resource_seconds = 0U, material_seconds = 0U;
    uint32_t resource_nanos = 0U, material_nanos = 0U;
    int data = -1, material = -1, caps = -1;
    bool valid = false;
    if (output == NULL) return ONESAY_ERR_INVALID_ARG;
    onesay_rtc_clear_admission(output);
    if (bounded_length(expected_room, 32U) >= 32U || bounded_length(expected_app_session, 35U) >= 35U ||
        !onesay_json_valid_resource_id(expected_room, "room_") || !onesay_json_valid_resource_id(expected_app_session, "appsess_")) goto done;
    if (!onesay_json_parse_document(message, length, ONESAY_CONTROL_RESPONSE_BYTES, &doc, tokens, ONESAY_JSON_TOKEN_LIMIT) ||
        !exact_object(&doc, 0, envelope, 1U)) goto done;
    data = onesay_json_field_index(&doc, 0, "data");
    if (!exact_object(&doc, data, fields, sizeof(fields)/sizeof(fields[0]))) goto done;
    material = onesay_json_field_index(&doc, data, "connection_material");
    caps = onesay_json_field_index(&doc, data, "capabilities");
    if (!exact_object(&doc, material, material_fields, 4U) || !exact_object(&doc, caps, capabilities, 4U)) goto done;
    valid = string_field(&doc, data, "connection_id", output->connection_id, sizeof(output->connection_id)) && onesay_json_valid_resource_id(output->connection_id, "conn_") &&
        string_field(&doc, data, "room_id", output->room_id, sizeof(output->room_id)) && strcmp(output->room_id, expected_room) == 0 &&
        string_field(&doc, data, "participant_id", output->participant_id, sizeof(output->participant_id)) && onesay_json_valid_resource_id(output->participant_id, "part_") &&
        string_field(&doc, data, "app_session_id", output->app_session_id, sizeof(output->app_session_id)) && strcmp(output->app_session_id, expected_app_session) == 0 &&
        string_field(&doc, data, "service_kind", output->service_kind, sizeof(output->service_kind)) && strcmp(output->service_kind, "rtc") == 0 &&
        onesay_json_parse_uint64(&doc, onesay_json_field_index(&doc, data, "connection_generation"), &generation) && generation > 0U && generation <= UINT64_C(9007199254740991) &&
        string_field(&doc, data, "state", output->state, sizeof(output->state)) && (strcmp(output->state, "prepared") == 0 || strcmp(output->state, "active") == 0) &&
        null_field(&doc, data, "revoked_at") &&
        string_field(&doc, data, "expires_at", output->expires_at, sizeof(output->expires_at)) && expiry_parts(output->expires_at, &resource_seconds, &resource_nanos) &&
        string_field(&doc, material, "type", output->connection_material.type, sizeof(output->connection_material.type)) && strcmp(output->connection_material.type, "livekit.v1") == 0 &&
        string_field(&doc, material, "server_url", output->connection_material.server_url, sizeof(output->connection_material.server_url)) && secure_server_url(output->connection_material.server_url) &&
        string_field(&doc, material, "access_token", output->connection_material.access_token, sizeof(output->connection_material.access_token)) && compact_token(output->connection_material.access_token) &&
        string_field(&doc, material, "expires_at", output->connection_material.expires_at, sizeof(output->connection_material.expires_at)) && expiry_parts(output->connection_material.expires_at, &material_seconds, &material_nanos) &&
        (material_seconds < resource_seconds || (material_seconds == resource_seconds && material_nanos <= resource_nanos)) &&
        onesay_json_parse_bool(&doc, onesay_json_field_index(&doc, caps, "audio"), &output->capabilities.audio) &&
        onesay_json_parse_bool(&doc, onesay_json_field_index(&doc, caps, "data_packets"), &output->capabilities.data_packets) &&
        onesay_json_parse_bool(&doc, onesay_json_field_index(&doc, caps, "data_tracks"), &output->capabilities.data_tracks) &&
        onesay_json_parse_bool(&doc, onesay_json_field_index(&doc, caps, "e2ee"), &output->capabilities.e2ee);
    if (valid) output->connection_generation = (int64_t)generation;
done:
    onesay_json_secure_zero(&doc, sizeof(doc));
    onesay_json_secure_zero(tokens, sizeof(tokens));
    if (!valid) onesay_rtc_clear_admission(output);
    return valid ? ONESAY_OK : ONESAY_ERR_INVALID_ARG;
}
