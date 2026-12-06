#include "publication.h"
#include "onesay_esp32_control.h"
#define ONESAY_JSON_TOKEN_LIMIT 256U
#define ONESAY_JSON_DEPTH_LIMIT 12U
#include "../protocol/json.h"
#include <stdlib.h>

static bool exact_object(const onesay_json_document_t *d, int object,
    const char *const *fields, size_t count) {
    if (!onesay_json_object_has_only_fields(d, object, fields, count)) return false;
    for (size_t i = 0; i < count; ++i)
        if (onesay_json_field_index(d, object, fields[i]) < 0) return false;
    return true;
}
static bool text_field(const onesay_json_document_t *d, int object,
    const char *name, char *output, size_t capacity) {
    size_t length = 0;
    return onesay_json_copy_small_string_field(d, object, name, output, capacity, &length);
}
static bool null_field(const onesay_json_document_t *d, int object, const char *name) {
    int index = onesay_json_field_index(d, object, name);
    if (index < 0) return false;
    const jsmntok_t *t = &d->tokens[index];
    return t->type == JSMN_PRIMITIVE && t->end - t->start == 4 &&
        memcmp(d->message + t->start, "null", 4) == 0;
}
static bool owned_id(const char *value, size_t capacity, const char *prefix) {
    if (!value) return false;
    size_t length = 0;
    while (length < capacity && value[length] != '\0') ++length;
    return length < capacity && onesay_json_valid_resource_id(value, prefix);
}
typedef struct {
    char room_id[32], app_session_id[35], connection_id[32], participant_id[32];
    char source_id[31], expires_at[36];
    int64_t connection_generation;
} publication_scope_t;
static bool copy_scope(const onesay_rtc_admission_t *c, const char *source, bool allow_any_source, publication_scope_t *out) {
    uint64_t expiry = 0;
    if (!(c && owned_id(c->room_id, sizeof(c->room_id), "room_") &&
        owned_id(c->app_session_id, sizeof(c->app_session_id), "appsess_") &&
        owned_id(c->connection_id, sizeof(c->connection_id), "conn_") &&
        owned_id(c->participant_id, sizeof(c->participant_id), "part_") &&
        ((allow_any_source && source == NULL) || owned_id(source, 31, "src_")) && c->connection_generation > 0 &&
        c->connection_generation <= INT64_C(9007199254740991) &&
        onesay_rtc_expiry_milliseconds(c->expires_at, &expiry))) return false;
    /* Capture only the already-decoded original scope, never its connection JWT.
     * Caller storage and target strings cannot be retargeted by Control callbacks. */
    memcpy(out->room_id, c->room_id, sizeof(out->room_id));
    memcpy(out->app_session_id, c->app_session_id, sizeof(out->app_session_id));
    memcpy(out->connection_id, c->connection_id, sizeof(out->connection_id));
    memcpy(out->participant_id, c->participant_id, sizeof(out->participant_id));
    if (source != NULL) memcpy(out->source_id, source, sizeof(out->source_id));
    else memset(out->source_id, 0, sizeof(out->source_id));
    memcpy(out->expires_at, c->expires_at, sizeof(out->expires_at));
    out->connection_generation = c->connection_generation;
    return true;
}
static bool binding_handle(const char *value) {
    if (strlen(value) != 64U) return false;
    for (size_t i = 0; i < 64U; ++i)
        if (!((value[i] >= '0' && value[i] <= '9') || (value[i] >= 'a' && value[i] <= 'f'))) return false;
    return true;
}
void onesay_rtc_clear_publication(onesay_rtc_publication_t *p) {
    if (p) onesay_json_secure_zero(p, sizeof(*p));
}
static onesay_err_t decode_scoped_publication(const char *body, size_t length,
    const publication_scope_t *connection, uint64_t now,
    onesay_rtc_publication_t *out) {
    static const char *const envelope[] = {"data"};
    static const char *const fields[] = {"publication_id", "signal_id", "room_id",
        "participant_id", "source_id", "connection_id", "connection_generation",
        "publication_generation", "profile", "media_direction", "desired_state", "state",
        "authority_expires_at", "requested_end_at", "started_at", "ended_at", "binding_material"};
    static const char *const material_fields[] = {"type", "bind_handle", "expires_at"};
    if (!out) return ONESAY_ERR_INVALID_ARG;
    onesay_rtc_clear_publication(out);
    onesay_json_document_t d = {0};
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT] = {0};
    uint64_t connection_generation = 0, publication_generation = 0;
    bool ok = false;
    if (now == 0 ||
        !onesay_json_parse_document(body, length, ONESAY_CONTROL_RESPONSE_BYTES, &d, tokens, ONESAY_JSON_TOKEN_LIMIT) ||
        !exact_object(&d, 0, envelope, 1)) goto done;
    int data = onesay_json_field_index(&d, 0, "data");
    if (!exact_object(&d, data, fields, sizeof(fields) / sizeof(fields[0]))) goto done;
    int material = onesay_json_field_index(&d, data, "binding_material");
    if (!exact_object(&d, material, material_fields, 3)) goto done;
#define FIELD(name) text_field(&d, data, #name, out->name, sizeof(out->name))
    ok = FIELD(publication_id) && onesay_json_valid_resource_id(out->publication_id, "pub_") &&
        FIELD(signal_id) && onesay_json_valid_resource_id(out->signal_id, "sig_") &&
        FIELD(room_id) && strcmp(out->room_id, connection->room_id) == 0 &&
        FIELD(participant_id) && strcmp(out->participant_id, connection->participant_id) == 0 &&
        FIELD(source_id) && (connection->source_id[0] != '\0'
            ? strcmp(out->source_id, connection->source_id) == 0
            : onesay_json_valid_resource_id(out->source_id, "src_")) &&
        FIELD(connection_id) && strcmp(out->connection_id, connection->connection_id) == 0 &&
        onesay_json_parse_uint64(&d, onesay_json_field_index(&d, data, "connection_generation"), &connection_generation) &&
        connection_generation == (uint64_t)connection->connection_generation &&
        onesay_json_parse_uint64(&d, onesay_json_field_index(&d, data, "publication_generation"), &publication_generation) &&
        publication_generation > 0 && publication_generation <= UINT64_C(9007199254740991) &&
        FIELD(profile) && strcmp(out->profile, "audio.rtc.v1") == 0 &&
        FIELD(media_direction) && strcmp(out->media_direction, "input") == 0 &&
        FIELD(desired_state) && strcmp(out->desired_state, "active") == 0 &&
        FIELD(state) && strcmp(out->state, "prepared") == 0 &&
        null_field(&d, data, "requested_end_at") && null_field(&d, data, "started_at") && null_field(&d, data, "ended_at") &&
        FIELD(authority_expires_at) &&
        text_field(&d, material, "type", out->binding_material.type, sizeof(out->binding_material.type)) &&
        strcmp(out->binding_material.type, "rtc.publication.v1") == 0 &&
        text_field(&d, material, "bind_handle", out->binding_material.bind_handle, sizeof(out->binding_material.bind_handle)) &&
        binding_handle(out->binding_material.bind_handle) &&
        text_field(&d, material, "expires_at", out->binding_material.expires_at, sizeof(out->binding_material.expires_at)) &&
        onesay_rtc_expiry_not_after(out->binding_material.expires_at, out->authority_expires_at) &&
        onesay_rtc_expiry_not_after(out->authority_expires_at, connection->expires_at) &&
        onesay_rtc_expiry_valid(out->binding_material.expires_at); /* the server judges its time */
#undef FIELD
    if (ok) {
        out->connection_generation = (int64_t)connection_generation;
        out->publication_generation = (int64_t)publication_generation;
    }
done:
    onesay_json_secure_zero(tokens, sizeof(tokens));
    onesay_json_secure_zero(&d, sizeof(d));
    if (!ok) onesay_rtc_clear_publication(out);
    return ok ? ONESAY_OK : ONESAY_ERR_INVALID_ARG;
}

onesay_err_t onesay_rtc_decode_audio_publication(const char *body, size_t length,
    const onesay_rtc_admission_t *connection, const char *source, uint64_t now,
    onesay_rtc_publication_t *out) {
    if (!out) return ONESAY_ERR_INVALID_ARG;
    onesay_rtc_clear_publication(out);
    publication_scope_t scope = {0};
    onesay_err_t result = ONESAY_ERR_INVALID_ARG;
    if (copy_scope(connection, source, false, &scope))
        result = decode_scoped_publication(body, length, &scope, now, out);
    onesay_json_secure_zero(&scope, sizeof(scope));
    return result;
}

/* StartDeviceAgentCall's 201 is {data: {room_id, app_session_id, connection, publication}}
 * (the service contract): connection is the existing RTCConnectionAdmissionResource and publication the existing
 * RTCPublicationAdmissionResource. Each nested object is handed, byte for byte inside a {"data": ...} envelope, to the
 * decoders that already check the connection admission and audio publication shapes, so no second parser exists. */
static bool exact_fields(const onesay_json_document_t *d, int object, const char *const *fields, size_t count) {
    if (object < 0 || d->tokens[object].type != JSMN_OBJECT ||
        !onesay_json_object_has_only_fields(d, object, fields, count)) return false;
    for (size_t index = 0U; index < count; index++)
        if (onesay_json_field_index(d, object, fields[index]) < 0) return false;
    return true;
}

static char *enveloped(const onesay_json_document_t *d, int object, size_t *length) {
    static const char head[] = "{\"data\":";
    if (object < 0 || d->tokens[object].type != JSMN_OBJECT) return NULL;
    const size_t inner = (size_t)(d->tokens[object].end - d->tokens[object].start);
    char *output = malloc(sizeof(head) + inner + 1U);
    if (output == NULL) return NULL;
    memcpy(output, head, sizeof(head) - 1U);
    memcpy(output + sizeof(head) - 1U, d->message + d->tokens[object].start, inner);
    output[sizeof(head) - 1U + inner] = '}';
    output[sizeof(head) + inner] = '\0';
    *length = sizeof(head) + inner;
    return output;
}

onesay_err_t onesay_rtc_decode_started_call(const char *body, size_t length, const char *source_id, uint64_t now,
    onesay_rtc_admission_t *connection_out, onesay_rtc_publication_t *publication_out) {
    static const char *const envelope[] = {"data"};
    static const char *const fields[] = {"room_id", "app_session_id", "connection", "publication"};
    if (!connection_out || !publication_out) return ONESAY_ERR_INVALID_ARG;
    onesay_rtc_clear_admission(connection_out);
    onesay_rtc_clear_publication(publication_out);
    onesay_json_document_t d = {0};
    /* On the heap: the two nested decoders put their own token arrays on the caller's stack. */
    jsmntok_t *tokens = calloc(ONESAY_JSON_TOKEN_LIMIT, sizeof(*tokens));
    char room[32] = {0}, app_session[35] = {0};
    char *connection = NULL, *publication = NULL;
    size_t connection_length = 0U, publication_length = 0U, copied = 0U;
    onesay_err_t result = ONESAY_ERR_INVALID_ARG;
    if (tokens == NULL) return ONESAY_ERR_NO_MEMORY;
    if (!onesay_json_parse_document(body, length, ONESAY_CONTROL_RESPONSE_BYTES, &d, tokens, ONESAY_JSON_TOKEN_LIMIT) ||
        !exact_fields(&d, 0, envelope, 1U)) goto done;
    const int data = onesay_json_field_index(&d, 0, "data");
    if (!exact_fields(&d, data, fields, sizeof(fields) / sizeof(fields[0])) ||
        !onesay_json_copy_small_string_field(&d, data, "room_id", room, sizeof(room), &copied) ||
        !onesay_json_valid_resource_id(room, "room_") ||
        !onesay_json_copy_small_string_field(&d, data, "app_session_id", app_session, sizeof(app_session), &copied) ||
        !onesay_json_valid_resource_id(app_session, "appsess_")) goto done;
    connection = enveloped(&d, onesay_json_field_index(&d, data, "connection"), &connection_length);
    publication = enveloped(&d, onesay_json_field_index(&d, data, "publication"), &publication_length);
    if (connection == NULL || publication == NULL) goto done;
    /* The connection must be this answer's Room and AppSession; the publication must be on that connection and the
     * started Source, with well-formed material whose time the server judges. */
    result = onesay_rtc_decode_admission(connection, connection_length, room, app_session, connection_out);
    if (result == ONESAY_OK) {
        publication_scope_t scope = {0};
        if (copy_scope(connection_out, source_id, source_id == NULL, &scope))
            result = decode_scoped_publication(publication, publication_length, &scope, now, publication_out);
        else
            result = ONESAY_ERR_INVALID_ARG;
        onesay_json_secure_zero(&scope, sizeof(scope));
    }
done:
    if (connection != NULL) { onesay_json_secure_zero(connection, connection_length); free(connection); }
    if (publication != NULL) { onesay_json_secure_zero(publication, publication_length); free(publication); }
    onesay_json_secure_zero(tokens, ONESAY_JSON_TOKEN_LIMIT * sizeof(*tokens));
    free(tokens);
    onesay_json_secure_zero(&d, sizeof(d));
    if (result != ONESAY_OK) {
        onesay_rtc_clear_admission(connection_out);
        onesay_rtc_clear_publication(publication_out);
    }
    return result;
}
