/* Generated from canonical specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#include "onesay_application_session_contract.h"
#define ONESAY_JSON_TOKEN_LIMIT ONESAY_APPLICATION_SESSION_NATIVE_JSON_TOKENS
#define ONESAY_JSON_DEPTH_LIMIT ONESAY_APPLICATION_SESSION_NATIVE_JSON_DEPTH
#include "json.h"

#define AW_STRING_CAPACITY 65U

#include "contract_json.h"

static bool aw_optional_string_equal(const char *left, const char *right) {
    return left == NULL || right == NULL ? left == right : strcmp(left, right) == 0;
}
static bool aw_time_parts(const char *text, int64_t *seconds, int32_t *nanos) {
    int year, month, day, index;
    int months[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int64_t days;
    size_t cursor, fraction_digits = 0U;
    if (text == NULL || !aw_timestamp(text)) return false;
    year = onesay_json_timestamp_number(text, 0U, 4U);
    month = onesay_json_timestamp_number(text, 5U, 2U);
    day = onesay_json_timestamp_number(text, 8U, 2U);
    if (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) months[1] = 29;
    days = (int64_t)year * 365 + (year + 3) / 4 - (year + 99) / 100 + (year + 399) / 400 + day - 1;
    for (index = 0; index < month - 1; index++) days += months[index];
    *seconds = days * 86400 + onesay_json_timestamp_number(text, 11U, 2U) * 3600 + onesay_json_timestamp_number(text, 14U, 2U) * 60 + onesay_json_timestamp_number(text, 17U, 2U);
    *nanos = 0;
    if (text[19] == '.') {
        for (cursor = 20U; text[cursor] != 'Z'; cursor++) { *nanos = *nanos * 10 + text[cursor] - '0'; fraction_digits++; }
        while (fraction_digits++ < 9U) *nanos *= 10;
    }
    return true;
}
static bool aw_time_relation(const char *start, const char *end, unsigned int relation, unsigned int limit) {
    int64_t a, b, seconds;
    int32_t an, bn, nanos;
    bool positive;
    if (!aw_time_parts(start, &a, &an) || !aw_time_parts(end, &b, &bn)) return false;
    seconds = b - a; nanos = bn - an;
    positive = seconds > 0 || (seconds == 0 && nanos > 0);
    switch (relation) {
        case 0U: return seconds == 0 && nanos == 0;
        case 1U: return positive;
        case 2U: return positive || (seconds == 0 && nanos == 0);
        case 3U: return seconds == (int64_t)limit && nanos == 0;
        case 4U: return positive && (seconds < (int64_t)limit || (seconds == (int64_t)limit && nanos <= 0));
        default: return false;
    }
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
static inline bool aw_validate_0(const onesay_json_document_t *d, int i);
static inline bool aw_validate_1(const onesay_json_document_t *d, int i);
static inline bool aw_validate_2(const onesay_json_document_t *d, int i);
static inline bool aw_validate_3(const onesay_json_document_t *d, int i);
static inline bool aw_validate_4(const onesay_json_document_t *d, int i);
static inline bool aw_validate_5(const onesay_json_document_t *d, int i);
static inline bool aw_validate_6(const onesay_json_document_t *d, int i);
static inline bool aw_validate_7(const onesay_json_document_t *d, int i);
static inline bool aw_validate_8(const onesay_json_document_t *d, int i);
static inline bool aw_validate_9(const onesay_json_document_t *d, int i);
static inline bool aw_validate_10(const onesay_json_document_t *d, int i);
static inline bool aw_validate_11(const onesay_json_document_t *d, int i);
static inline bool aw_validate_12(const onesay_json_document_t *d, int i);
static inline bool aw_validate_13(const onesay_json_document_t *d, int i);
static inline bool aw_validate_14(const onesay_json_document_t *d, int i);
static inline bool aw_validate_15(const onesay_json_document_t *d, int i);
static inline bool aw_validate_16(const onesay_json_document_t *d, int i);
static inline bool aw_validate_17(const onesay_json_document_t *d, int i);
static inline bool aw_validate_18(const onesay_json_document_t *d, int i);
static inline bool aw_validate_19(const onesay_json_document_t *d, int i);
static inline bool aw_validate_20(const onesay_json_document_t *d, int i);
static inline bool aw_validate_21(const onesay_json_document_t *d, int i);
static inline bool aw_validate_22(const onesay_json_document_t *d, int i);
static inline bool aw_validate_23(const onesay_json_document_t *d, int i);
static inline bool aw_validate_24(const onesay_json_document_t *d, int i);
static inline bool aw_validate_25(const onesay_json_document_t *d, int i);
static inline bool aw_validate_26(const onesay_json_document_t *d, int i);
static inline bool aw_validate_27(const onesay_json_document_t *d, int i);
static inline bool aw_validate_28(const onesay_json_document_t *d, int i);
static inline bool aw_validate_29(const onesay_json_document_t *d, int i);
static inline bool aw_validate_30(const onesay_json_document_t *d, int i);
static inline bool aw_validate_31(const onesay_json_document_t *d, int i);
static inline bool aw_validate_32(const onesay_json_document_t *d, int i);
static inline bool aw_validate_33(const onesay_json_document_t *d, int i);
static inline bool aw_validate_34(const onesay_json_document_t *d, int i);
static inline bool aw_validate_35(const onesay_json_document_t *d, int i);
static inline bool aw_validate_36(const onesay_json_document_t *d, int i);
static inline bool aw_validate_37(const onesay_json_document_t *d, int i);
static inline bool aw_validate_38(const onesay_json_document_t *d, int i);
static inline bool aw_validate_39(const onesay_json_document_t *d, int i);
static inline bool aw_validate_40(const onesay_json_document_t *d, int i);
static inline bool aw_validate_41(const onesay_json_document_t *d, int i);
static inline bool aw_validate_42(const onesay_json_document_t *d, int i);
static inline bool aw_validate_43(const onesay_json_document_t *d, int i);
static inline bool aw_validate_44(const onesay_json_document_t *d, int i);
static inline bool aw_validate_45(const onesay_json_document_t *d, int i);
static inline bool aw_validate_46(const onesay_json_document_t *d, int i);
static inline bool aw_validate_47(const onesay_json_document_t *d, int i);
static inline bool aw_validate_48(const onesay_json_document_t *d, int i);
static inline bool aw_validate_49(const onesay_json_document_t *d, int i);
static inline bool aw_validate_50(const onesay_json_document_t *d, int i);
static inline bool aw_validate_51(const onesay_json_document_t *d, int i);
static inline bool aw_validate_52(const onesay_json_document_t *d, int i);
static inline bool aw_validate_53(const onesay_json_document_t *d, int i);
static inline bool aw_validate_54(const onesay_json_document_t *d, int i);
static inline bool aw_validate_55(const onesay_json_document_t *d, int i);
static inline bool aw_validate_56(const onesay_json_document_t *d, int i);
static inline bool aw_validate_57(const onesay_json_document_t *d, int i);
static inline bool aw_validate_58(const onesay_json_document_t *d, int i);
static inline bool aw_validate_59(const onesay_json_document_t *d, int i);
static inline bool aw_validate_60(const onesay_json_document_t *d, int i);
static inline bool aw_validate_61(const onesay_json_document_t *d, int i);
static inline bool aw_validate_62(const onesay_json_document_t *d, int i);
static inline bool aw_validate_63(const onesay_json_document_t *d, int i);
static inline bool aw_validate_64(const onesay_json_document_t *d, int i);
static inline bool aw_validate_65(const onesay_json_document_t *d, int i);
static inline bool aw_validate_66(const onesay_json_document_t *d, int i);
static inline bool aw_validate_67(const onesay_json_document_t *d, int i);
static inline bool aw_validate_68(const onesay_json_document_t *d, int i);
static inline bool aw_validate_69(const onesay_json_document_t *d, int i);
static inline bool aw_validate_70(const onesay_json_document_t *d, int i);
static inline bool aw_validate_71(const onesay_json_document_t *d, int i);
static inline bool aw_validate_72(const onesay_json_document_t *d, int i);
static inline bool aw_validate_73(const onesay_json_document_t *d, int i);
static inline bool aw_validate_74(const onesay_json_document_t *d, int i);
static inline bool aw_validate_75(const onesay_json_document_t *d, int i);
static inline bool aw_validate_76(const onesay_json_document_t *d, int i);
static inline bool aw_validate_77(const onesay_json_document_t *d, int i);
static inline bool aw_validate_78(const onesay_json_document_t *d, int i);
static inline bool aw_validate_79(const onesay_json_document_t *d, int i);
static inline bool aw_validate_80(const onesay_json_document_t *d, int i);
static inline bool aw_validate_81(const onesay_json_document_t *d, int i);
static inline bool aw_validate_82(const onesay_json_document_t *d, int i);
static inline bool aw_validate_83(const onesay_json_document_t *d, int i);
static inline bool aw_validate_84(const onesay_json_document_t *d, int i);
static inline bool aw_validate_85(const onesay_json_document_t *d, int i);
static inline bool aw_validate_86(const onesay_json_document_t *d, int i);
static inline bool aw_validate_87(const onesay_json_document_t *d, int i);
static inline bool aw_validate_88(const onesay_json_document_t *d, int i);
static inline bool aw_validate_89(const onesay_json_document_t *d, int i);
static inline bool aw_validate_90(const onesay_json_document_t *d, int i);
static inline bool aw_validate_91(const onesay_json_document_t *d, int i);
static inline bool aw_validate_92(const onesay_json_document_t *d, int i);
static inline bool aw_validate_93(const onesay_json_document_t *d, int i);
static inline bool aw_validate_94(const onesay_json_document_t *d, int i);
static inline bool aw_validate_95(const onesay_json_document_t *d, int i);
static inline bool aw_validate_96(const onesay_json_document_t *d, int i);
static inline bool aw_validate_97(const onesay_json_document_t *d, int i);
static inline bool aw_validate_98(const onesay_json_document_t *d, int i);
static inline bool aw_validate_99(const onesay_json_document_t *d, int i);
static inline bool aw_validate_100(const onesay_json_document_t *d, int i);
static inline bool aw_validate_101(const onesay_json_document_t *d, int i);
static inline bool aw_validate_102(const onesay_json_document_t *d, int i);
static inline bool aw_validate_103(const onesay_json_document_t *d, int i);
static inline bool aw_validate_104(const onesay_json_document_t *d, int i);
static inline bool aw_validate_105(const onesay_json_document_t *d, int i);
static inline bool aw_validate_106(const onesay_json_document_t *d, int i);
static inline bool aw_validate_107(const onesay_json_document_t *d, int i);
static inline bool aw_validate_108(const onesay_json_document_t *d, int i);
static inline bool aw_validate_109(const onesay_json_document_t *d, int i);
static inline bool aw_validate_110(const onesay_json_document_t *d, int i);
static inline bool aw_validate_111(const onesay_json_document_t *d, int i);
static inline bool aw_validate_112(const onesay_json_document_t *d, int i);
static inline bool aw_validate_113(const onesay_json_document_t *d, int i);
static inline bool aw_validate_114(const onesay_json_document_t *d, int i);
static inline bool aw_validate_115(const onesay_json_document_t *d, int i);
static inline bool aw_validate_116(const onesay_json_document_t *d, int i);
static inline bool aw_validate_117(const onesay_json_document_t *d, int i);
static inline bool aw_validate_118(const onesay_json_document_t *d, int i);
static inline bool aw_validate_119(const onesay_json_document_t *d, int i);
static inline bool aw_validate_120(const onesay_json_document_t *d, int i);
static inline bool aw_validate_121(const onesay_json_document_t *d, int i);
static inline bool aw_validate_122(const onesay_json_document_t *d, int i);
static inline bool aw_validate_123(const onesay_json_document_t *d, int i);
static inline bool aw_validate_124(const onesay_json_document_t *d, int i);
static inline bool aw_validate_125(const onesay_json_document_t *d, int i);
static inline bool aw_validate_126(const onesay_json_document_t *d, int i);
static inline bool aw_validate_127(const onesay_json_document_t *d, int i);
static inline bool aw_validate_128(const onesay_json_document_t *d, int i);
static inline bool aw_validate_129(const onesay_json_document_t *d, int i);
static inline bool aw_validate_130(const onesay_json_document_t *d, int i);
static inline bool aw_validate_131(const onesay_json_document_t *d, int i);
static inline bool aw_validate_132(const onesay_json_document_t *d, int i);
static inline bool aw_validate_133(const onesay_json_document_t *d, int i);
static inline bool aw_validate_134(const onesay_json_document_t *d, int i);
static inline bool aw_validate_135(const onesay_json_document_t *d, int i);
static inline bool aw_validate_136(const onesay_json_document_t *d, int i);
static inline bool aw_validate_137(const onesay_json_document_t *d, int i);
static inline bool aw_validate_138(const onesay_json_document_t *d, int i);
static inline bool aw_validate_139(const onesay_json_document_t *d, int i);
static inline bool aw_validate_140(const onesay_json_document_t *d, int i);
static inline bool aw_validate_141(const onesay_json_document_t *d, int i);
static inline bool aw_validate_142(const onesay_json_document_t *d, int i);
static inline bool aw_validate_143(const onesay_json_document_t *d, int i);
static inline bool aw_validate_144(const onesay_json_document_t *d, int i);
static inline bool aw_validate_145(const onesay_json_document_t *d, int i);
static inline bool aw_validate_146(const onesay_json_document_t *d, int i);
static inline bool aw_validate_147(const onesay_json_document_t *d, int i);
static inline bool aw_validate_148(const onesay_json_document_t *d, int i);
static inline bool aw_validate_149(const onesay_json_document_t *d, int i);
static inline bool aw_validate_150(const onesay_json_document_t *d, int i);
static inline bool aw_validate_151(const onesay_json_document_t *d, int i);
static inline bool aw_validate_152(const onesay_json_document_t *d, int i);
static inline bool aw_validate_153(const onesay_json_document_t *d, int i);
static inline bool aw_validate_154(const onesay_json_document_t *d, int i);
static inline bool aw_validate_155(const onesay_json_document_t *d, int i);
static inline bool aw_validate_156(const onesay_json_document_t *d, int i);
static inline bool aw_validate_157(const onesay_json_document_t *d, int i);
static inline bool aw_validate_158(const onesay_json_document_t *d, int i);
static inline bool aw_validate_159(const onesay_json_document_t *d, int i);
static inline bool aw_validate_160(const onesay_json_document_t *d, int i);
static inline bool aw_validate_161(const onesay_json_document_t *d, int i);
static inline bool aw_validate_162(const onesay_json_document_t *d, int i);
static inline bool aw_validate_163(const onesay_json_document_t *d, int i);
static inline bool aw_validate_164(const onesay_json_document_t *d, int i);
static inline bool aw_validate_165(const onesay_json_document_t *d, int i);
static inline bool aw_validate_166(const onesay_json_document_t *d, int i);
static inline bool aw_validate_167(const onesay_json_document_t *d, int i);
static inline bool aw_validate_168(const onesay_json_document_t *d, int i);
static inline bool aw_validate_169(const onesay_json_document_t *d, int i);
static inline bool aw_validate_170(const onesay_json_document_t *d, int i);
static inline bool aw_validate_171(const onesay_json_document_t *d, int i);
static inline bool aw_validate_172(const onesay_json_document_t *d, int i);
static inline bool aw_validate_173(const onesay_json_document_t *d, int i);
static inline bool aw_validate_174(const onesay_json_document_t *d, int i);
static inline bool aw_validate_175(const onesay_json_document_t *d, int i);
static inline bool aw_validate_176(const onesay_json_document_t *d, int i);
static inline bool aw_validate_177(const onesay_json_document_t *d, int i);
static inline bool aw_validate_178(const onesay_json_document_t *d, int i);
static inline bool aw_validate_179(const onesay_json_document_t *d, int i);
static inline bool aw_validate_0(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "protocol_version", "registry_digest", "capabilities" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "protocol_version") < 0) return false;
    if (aw_field(d, i, "registry_digest") < 0) return false;
    if (aw_field(d, i, "capabilities") < 0) return false;
    { int field = aw_field(d, i, "protocol_version"); if (field == -2 || (field >= 0 && !aw_validate_1(d, field))) return false; }
    { int field = aw_field(d, i, "registry_digest"); if (field == -2 || (field >= 0 && !aw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "capabilities"); if (field == -2 || (field >= 0 && !aw_validate_3(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_1(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "5"))) return false;
    return true;
}
static inline bool aw_validate_2(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 64U) return false;
    if (length > 64U) return false;
    if (!aw_digest(text)) return false;
    }
    return true;
}
static inline bool aw_validate_3(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!aw_validate_4(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool aw_validate_4(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (!aw_validate_9(d, i)) return false;
    if (!aw_validate_14(d, i)) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "id", "state", "signal_profiles" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "id") < 0) return false;
    if (aw_field(d, i, "state") < 0) return false;
    if (aw_field(d, i, "signal_profiles") < 0) return false;
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !aw_validate_5(d, field))) return false; }
    { int field = aw_field(d, i, "state"); if (field == -2 || (field >= 0 && !aw_validate_6(d, field))) return false; }
    { int field = aw_field(d, i, "signal_profiles"); if (field == -2 || (field >= 0 && !aw_validate_7(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_5(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "audio.input"))) return false;
    return true;
}
static inline bool aw_validate_6(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "present") || aw_string_is(d, i, "absent") || aw_string_is(d, i, "unknown") || aw_string_is(d, i, "degraded"))) return false;
    return true;
}
static inline bool aw_validate_7(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!aw_validate_8(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool aw_validate_8(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "audio.pcm_s16le.v1"))) return false;
    return true;
}
static inline bool aw_validate_9(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (aw_validate_10(d, i)) { if (!aw_validate_12(d, i)) return false; }
    return true;
}
static inline bool aw_validate_10(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type == JSMN_OBJECT) {
    { int field = aw_field(d, i, "state"); if (field == -2 || (field >= 0 && !aw_validate_11(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_11(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "present"))) return false;
    return true;
}
static inline bool aw_validate_12(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type == JSMN_OBJECT) {
    { int field = aw_field(d, i, "signal_profiles"); if (field == -2 || (field >= 0 && !aw_validate_13(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_13(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    }
    return true;
}
static inline bool aw_validate_14(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (aw_validate_15(d, i)) { if (!aw_validate_17(d, i)) return false; }
    return true;
}
static inline bool aw_validate_15(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type == JSMN_OBJECT) {
    { int field = aw_field(d, i, "state"); if (field == -2 || (field >= 0 && !aw_validate_16(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_16(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "absent") || aw_string_is(d, i, "unknown"))) return false;
    return true;
}
static inline bool aw_validate_17(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type == JSMN_OBJECT) {
    { int field = aw_field(d, i, "signal_profiles"); if (field == -2 || (field >= 0 && !aw_validate_18(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_18(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size > 0) return false;
    }
    return true;
}
static inline bool aw_validate_19(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 1U) return false;
    if (length > 19U) return false;
    { onesay_authority_revision_t revision; if (!onesay_authority_revision_parse(text, strlen(text), &revision)) return false; }
    }
    return true;
}
static inline bool aw_validate_20(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 20U) return false;
    if (length > 30U) return false;
    if (!aw_timestamp(text)) return false;
    if (!aw_timestamp(text)) return false;
    }
    return true;
}
static inline bool aw_validate_21(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "device_id", "project_id", "environment_id", "report", "revision", "accepted_at", "expires_at", "content_sha256", "evidence_kind" }; if (!aw_fields(d, i, names, 9U)) return false;
    if (aw_field(d, i, "device_id") < 0) return false;
    if (aw_field(d, i, "project_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    if (aw_field(d, i, "report") < 0) return false;
    if (aw_field(d, i, "revision") < 0) return false;
    if (aw_field(d, i, "accepted_at") < 0) return false;
    if (aw_field(d, i, "expires_at") < 0) return false;
    if (aw_field(d, i, "content_sha256") < 0) return false;
    if (aw_field(d, i, "evidence_kind") < 0) return false;
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !aw_validate_22(d, field))) return false; }
    { int field = aw_field(d, i, "project_id"); if (field == -2 || (field >= 0 && !aw_validate_23(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !aw_validate_24(d, field))) return false; }
    { int field = aw_field(d, i, "report"); if (field == -2 || (field >= 0 && !aw_validate_25(d, field))) return false; }
    { int field = aw_field(d, i, "revision"); if (field == -2 || (field >= 0 && !aw_validate_26(d, field))) return false; }
    { int field = aw_field(d, i, "accepted_at"); if (field == -2 || (field >= 0 && !aw_validate_20(d, field))) return false; }
    { int field = aw_field(d, i, "expires_at"); if (field == -2 || (field >= 0 && !aw_validate_20(d, field))) return false; }
    { int field = aw_field(d, i, "content_sha256"); if (field == -2 || (field >= 0 && !aw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "evidence_kind"); if (field == -2 || (field >= 0 && !aw_validate_27(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_22(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "dev_")) return false;
    }
    return true;
}
static inline bool aw_validate_23(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "prj_")) return false;
    }
    return true;
}
static inline bool aw_validate_24(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 31U) return false;
    if (length > 31U) return false;
    if (!onesay_json_valid_resource_id(text, "penv_")) return false;
    }
    return true;
}
static inline bool aw_validate_25(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_0(d, i)) return false;
    return true;
}
static inline bool aw_validate_26(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_19(d, i)) return false;
    return true;
}
static inline bool aw_validate_27(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "authenticated-device-self-report"))) return false;
    return true;
}
static inline bool aw_validate_28(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "id", "signal_profiles" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "id") < 0) return false;
    if (aw_field(d, i, "signal_profiles") < 0) return false;
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !aw_validate_5(d, field))) return false; }
    { int field = aw_field(d, i, "signal_profiles"); if (field == -2 || (field >= 0 && !aw_validate_29(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_29(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!aw_validate_8(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool aw_validate_30(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (!(aw_validate_34(d, i) || aw_validate_37(d, i) || aw_validate_39(d, i) || aw_validate_41(d, i))) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "capability_id" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "capability_id") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !aw_validate_31(d, field))) return false; }
    { int field = aw_field(d, i, "capability_id"); if (field == -2 || (field >= 0 && !aw_validate_32(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_31(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "room.create") || aw_string_is(d, i, "room.close") || aw_string_is(d, i, "task.cancel") || aw_string_is(d, i, "signal.open"))) return false;
    return true;
}
static inline bool aw_validate_32(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_validate_5(d, i) || aw_validate_33(d, i))) return false;
    return true;
}
static inline bool aw_validate_33(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_PRIMITIVE) return false;
    if (!aw_null(d, i)) return false;
    return true;
}
static inline bool aw_validate_34(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "capability_id") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !aw_validate_35(d, field))) return false; }
    { int field = aw_field(d, i, "capability_id"); if (field == -2 || (field >= 0 && !aw_validate_36(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_35(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "room.create"))) return false;
    return true;
}
static inline bool aw_validate_36(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_null(d, i))) return false;
    return true;
}
static inline bool aw_validate_37(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "capability_id") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !aw_validate_38(d, field))) return false; }
    { int field = aw_field(d, i, "capability_id"); if (field == -2 || (field >= 0 && !aw_validate_36(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_38(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "room.close"))) return false;
    return true;
}
static inline bool aw_validate_39(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "capability_id") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !aw_validate_40(d, field))) return false; }
    { int field = aw_field(d, i, "capability_id"); if (field == -2 || (field >= 0 && !aw_validate_36(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_40(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "task.cancel"))) return false;
    return true;
}
static inline bool aw_validate_41(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "capability_id") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !aw_validate_42(d, field))) return false; }
    { int field = aw_field(d, i, "capability_id"); if (field == -2 || (field >= 0 && !aw_validate_43(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_42(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "signal.open"))) return false;
    return true;
}
static inline bool aw_validate_43(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "audio.input"))) return false;
    return true;
}
static inline bool aw_validate_44(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "expected_revision", "registry_digest", "required_capabilities", "optional_capabilities", "required_actions", "optional_actions" }; if (!aw_fields(d, i, names, 6U)) return false;
    if (aw_field(d, i, "expected_revision") < 0) return false;
    if (aw_field(d, i, "registry_digest") < 0) return false;
    if (aw_field(d, i, "required_capabilities") < 0) return false;
    if (aw_field(d, i, "optional_capabilities") < 0) return false;
    if (aw_field(d, i, "required_actions") < 0) return false;
    if (aw_field(d, i, "optional_actions") < 0) return false;
    { int field = aw_field(d, i, "expected_revision"); if (field == -2 || (field >= 0 && !aw_validate_45(d, field))) return false; }
    { int field = aw_field(d, i, "registry_digest"); if (field == -2 || (field >= 0 && !aw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "required_capabilities"); if (field == -2 || (field >= 0 && !aw_validate_46(d, field))) return false; }
    { int field = aw_field(d, i, "optional_capabilities"); if (field == -2 || (field >= 0 && !aw_validate_46(d, field))) return false; }
    { int field = aw_field(d, i, "required_actions"); if (field == -2 || (field >= 0 && !aw_validate_48(d, field))) return false; }
    { int field = aw_field(d, i, "optional_actions"); if (field == -2 || (field >= 0 && !aw_validate_48(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_45(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_validate_26(d, i) || aw_validate_33(d, i))) return false;
    return true;
}
static inline bool aw_validate_46(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!aw_validate_47(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool aw_validate_47(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_28(d, i)) return false;
    return true;
}
static inline bool aw_validate_48(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size > 16) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!aw_validate_49(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool aw_validate_49(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_30(d, i)) return false;
    return true;
}
static inline bool aw_validate_50(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "application_id", "project_id", "revision", "registry_digest", "required_capabilities", "optional_capabilities", "required_actions", "optional_actions", "created_at" }; if (!aw_fields(d, i, names, 9U)) return false;
    if (aw_field(d, i, "application_id") < 0) return false;
    if (aw_field(d, i, "project_id") < 0) return false;
    if (aw_field(d, i, "revision") < 0) return false;
    if (aw_field(d, i, "registry_digest") < 0) return false;
    if (aw_field(d, i, "required_capabilities") < 0) return false;
    if (aw_field(d, i, "optional_capabilities") < 0) return false;
    if (aw_field(d, i, "required_actions") < 0) return false;
    if (aw_field(d, i, "optional_actions") < 0) return false;
    if (aw_field(d, i, "created_at") < 0) return false;
    { int field = aw_field(d, i, "application_id"); if (field == -2 || (field >= 0 && !aw_validate_51(d, field))) return false; }
    { int field = aw_field(d, i, "project_id"); if (field == -2 || (field >= 0 && !aw_validate_23(d, field))) return false; }
    { int field = aw_field(d, i, "revision"); if (field == -2 || (field >= 0 && !aw_validate_26(d, field))) return false; }
    { int field = aw_field(d, i, "registry_digest"); if (field == -2 || (field >= 0 && !aw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "required_capabilities"); if (field == -2 || (field >= 0 && !aw_validate_46(d, field))) return false; }
    { int field = aw_field(d, i, "optional_capabilities"); if (field == -2 || (field >= 0 && !aw_validate_46(d, field))) return false; }
    { int field = aw_field(d, i, "required_actions"); if (field == -2 || (field >= 0 && !aw_validate_48(d, field))) return false; }
    { int field = aw_field(d, i, "optional_actions"); if (field == -2 || (field >= 0 && !aw_validate_48(d, field))) return false; }
    { int field = aw_field(d, i, "created_at"); if (field == -2 || (field >= 0 && !aw_validate_20(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_51(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "app_")) return false;
    }
    return true;
}
static inline bool aw_validate_52(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (!(aw_validate_56(d, i) || aw_validate_59(d, i) || aw_validate_62(d, i) || aw_validate_64(d, i) || aw_validate_66(d, i) || aw_validate_68(d, i) || aw_validate_69(d, i) || aw_validate_71(d, i) || aw_validate_72(d, i) || aw_validate_73(d, i))) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "id", "requirement", "observation", "fresh", "technically_available", "reason" }; if (!aw_fields(d, i, names, 6U)) return false;
    if (aw_field(d, i, "id") < 0) return false;
    if (aw_field(d, i, "requirement") < 0) return false;
    if (aw_field(d, i, "observation") < 0) return false;
    if (aw_field(d, i, "fresh") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !aw_validate_5(d, field))) return false; }
    { int field = aw_field(d, i, "requirement"); if (field == -2 || (field >= 0 && !aw_validate_53(d, field))) return false; }
    { int field = aw_field(d, i, "observation"); if (field == -2 || (field >= 0 && !aw_validate_6(d, field))) return false; }
    { int field = aw_field(d, i, "fresh"); if (field == -2 || (field >= 0 && !aw_validate_54(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_54(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_55(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_53(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "required") || aw_string_is(d, i, "optional"))) return false;
    return true;
}
static inline bool aw_validate_54(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_PRIMITIVE) return false;
    { bool value; if (!onesay_json_parse_bool(d, i, &value)) return false; }
    return true;
}
static inline bool aw_validate_55(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "satisfied") || aw_string_is(d, i, "absent") || aw_string_is(d, i, "unknown") || aw_string_is(d, i, "degraded") || aw_string_is(d, i, "stale") || aw_string_is(d, i, "profile_unsupported"))) return false;
    return true;
}
static inline bool aw_validate_56(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "observation") < 0) return false;
    if (aw_field(d, i, "fresh") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "observation"); if (field == -2 || (field >= 0 && !aw_validate_11(d, field))) return false; }
    { int field = aw_field(d, i, "fresh"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_58(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_57(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    bool boolean_value;
    if (!((onesay_json_parse_bool(d, i, &boolean_value) && boolean_value == true))) return false;
    return true;
}
static inline bool aw_validate_58(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "satisfied"))) return false;
    return true;
}
static inline bool aw_validate_59(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "observation") < 0) return false;
    if (aw_field(d, i, "fresh") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "observation"); if (field == -2 || (field >= 0 && !aw_validate_11(d, field))) return false; }
    { int field = aw_field(d, i, "fresh"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_61(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_60(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    bool boolean_value;
    if (!((onesay_json_parse_bool(d, i, &boolean_value) && boolean_value == false))) return false;
    return true;
}
static inline bool aw_validate_61(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "profile_unsupported"))) return false;
    return true;
}
static inline bool aw_validate_62(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "observation") < 0) return false;
    if (aw_field(d, i, "fresh") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "observation"); if (field == -2 || (field >= 0 && !aw_validate_63(d, field))) return false; }
    { int field = aw_field(d, i, "fresh"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_63(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_63(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "absent"))) return false;
    return true;
}
static inline bool aw_validate_64(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "observation") < 0) return false;
    if (aw_field(d, i, "fresh") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "observation"); if (field == -2 || (field >= 0 && !aw_validate_65(d, field))) return false; }
    { int field = aw_field(d, i, "fresh"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_65(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_65(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "unknown"))) return false;
    return true;
}
static inline bool aw_validate_66(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "observation") < 0) return false;
    if (aw_field(d, i, "fresh") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "observation"); if (field == -2 || (field >= 0 && !aw_validate_67(d, field))) return false; }
    { int field = aw_field(d, i, "fresh"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_67(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_67(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "degraded"))) return false;
    return true;
}
static inline bool aw_validate_68(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "observation") < 0) return false;
    if (aw_field(d, i, "fresh") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "observation"); if (field == -2 || (field >= 0 && !aw_validate_65(d, field))) return false; }
    { int field = aw_field(d, i, "fresh"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_65(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_69(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "observation") < 0) return false;
    if (aw_field(d, i, "fresh") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "observation"); if (field == -2 || (field >= 0 && !aw_validate_11(d, field))) return false; }
    { int field = aw_field(d, i, "fresh"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_70(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_70(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "stale"))) return false;
    return true;
}
static inline bool aw_validate_71(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "observation") < 0) return false;
    if (aw_field(d, i, "fresh") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "observation"); if (field == -2 || (field >= 0 && !aw_validate_63(d, field))) return false; }
    { int field = aw_field(d, i, "fresh"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_70(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_72(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "observation") < 0) return false;
    if (aw_field(d, i, "fresh") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "observation"); if (field == -2 || (field >= 0 && !aw_validate_65(d, field))) return false; }
    { int field = aw_field(d, i, "fresh"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_70(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_73(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "observation") < 0) return false;
    if (aw_field(d, i, "fresh") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "observation"); if (field == -2 || (field >= 0 && !aw_validate_67(d, field))) return false; }
    { int field = aw_field(d, i, "fresh"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_70(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_74(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (!aw_validate_78(d, i)) return false;
    if (!aw_validate_85(d, i)) return false;
    if (!aw_validate_92(d, i)) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "application_id", "device_id", "project_id", "environment_id", "requirement_revision", "report_revision", "registry_digest", "evaluated_at", "evidence_expires_at", "compatible", "degraded", "capabilities" }; if (!aw_fields(d, i, names, 12U)) return false;
    if (aw_field(d, i, "application_id") < 0) return false;
    if (aw_field(d, i, "device_id") < 0) return false;
    if (aw_field(d, i, "project_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    if (aw_field(d, i, "requirement_revision") < 0) return false;
    if (aw_field(d, i, "report_revision") < 0) return false;
    if (aw_field(d, i, "registry_digest") < 0) return false;
    if (aw_field(d, i, "evaluated_at") < 0) return false;
    if (aw_field(d, i, "evidence_expires_at") < 0) return false;
    if (aw_field(d, i, "compatible") < 0) return false;
    if (aw_field(d, i, "degraded") < 0) return false;
    if (aw_field(d, i, "capabilities") < 0) return false;
    { int field = aw_field(d, i, "application_id"); if (field == -2 || (field >= 0 && !aw_validate_51(d, field))) return false; }
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !aw_validate_22(d, field))) return false; }
    { int field = aw_field(d, i, "project_id"); if (field == -2 || (field >= 0 && !aw_validate_23(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !aw_validate_24(d, field))) return false; }
    { int field = aw_field(d, i, "requirement_revision"); if (field == -2 || (field >= 0 && !aw_validate_26(d, field))) return false; }
    { int field = aw_field(d, i, "report_revision"); if (field == -2 || (field >= 0 && !aw_validate_45(d, field))) return false; }
    { int field = aw_field(d, i, "registry_digest"); if (field == -2 || (field >= 0 && !aw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "evaluated_at"); if (field == -2 || (field >= 0 && !aw_validate_20(d, field))) return false; }
    { int field = aw_field(d, i, "evidence_expires_at"); if (field == -2 || (field >= 0 && !aw_validate_75(d, field))) return false; }
    { int field = aw_field(d, i, "compatible"); if (field == -2 || (field >= 0 && !aw_validate_54(d, field))) return false; }
    { int field = aw_field(d, i, "degraded"); if (field == -2 || (field >= 0 && !aw_validate_54(d, field))) return false; }
    { int field = aw_field(d, i, "capabilities"); if (field == -2 || (field >= 0 && !aw_validate_76(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_75(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_validate_20(d, i) || aw_validate_33(d, i))) return false;
    return true;
}
static inline bool aw_validate_76(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!aw_validate_77(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool aw_validate_77(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_52(d, i)) return false;
    return true;
}
static inline bool aw_validate_78(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (aw_validate_79(d, i)) { if (!aw_validate_83(d, i)) return false; } else { if (!aw_validate_84(d, i)) return false; }
    return true;
}
static inline bool aw_validate_79(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "capabilities") < 0) return false;
    { int field = aw_field(d, i, "capabilities"); if (field == -2 || (field >= 0 && !aw_validate_80(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_80(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    { bool matched = false; int cursor; for (cursor = i + 1; cursor < d->count; cursor++) if (d->tokens[cursor].parent == i && aw_validate_81(d, cursor)) matched = true; if (!matched) return false; }
    }
    return true;
}
static inline bool aw_validate_81(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "requirement") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    { int field = aw_field(d, i, "requirement"); if (field == -2 || (field >= 0 && !aw_validate_82(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_82(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "required"))) return false;
    return true;
}
static inline bool aw_validate_83(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "compatible") < 0) return false;
    { int field = aw_field(d, i, "compatible"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_84(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "compatible") < 0) return false;
    { int field = aw_field(d, i, "compatible"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_85(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (aw_validate_86(d, i)) { if (!aw_validate_90(d, i)) return false; } else { if (!aw_validate_91(d, i)) return false; }
    return true;
}
static inline bool aw_validate_86(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "capabilities") < 0) return false;
    { int field = aw_field(d, i, "capabilities"); if (field == -2 || (field >= 0 && !aw_validate_87(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_87(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    { bool matched = false; int cursor; for (cursor = i + 1; cursor < d->count; cursor++) if (d->tokens[cursor].parent == i && aw_validate_88(d, cursor)) matched = true; if (!matched) return false; }
    }
    return true;
}
static inline bool aw_validate_88(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "requirement") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    { int field = aw_field(d, i, "requirement"); if (field == -2 || (field >= 0 && !aw_validate_89(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_89(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "optional"))) return false;
    return true;
}
static inline bool aw_validate_90(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "degraded") < 0) return false;
    { int field = aw_field(d, i, "degraded"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_91(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "degraded") < 0) return false;
    { int field = aw_field(d, i, "degraded"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_92(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (aw_validate_93(d, i)) { if (!aw_validate_94(d, i)) return false; } else { if (!aw_validate_96(d, i)) return false; }
    return true;
}
static inline bool aw_validate_93(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "report_revision") < 0) return false;
    { int field = aw_field(d, i, "report_revision"); if (field == -2 || (field >= 0 && !aw_validate_36(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_94(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "evidence_expires_at") < 0) return false;
    { int field = aw_field(d, i, "evidence_expires_at"); if (field == -2 || (field >= 0 && !aw_validate_33(d, field))) return false; }
    { int field = aw_field(d, i, "capabilities"); if (field == -2 || (field >= 0 && !aw_validate_95(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_95(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!aw_validate_68(d, cursor)) return false;
    }
    }
    return true;
}
static inline bool aw_validate_96(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    { int field = aw_field(d, i, "evidence_expires_at"); if (field == -2 || (field >= 0 && !aw_validate_20(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_97(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "grant_id", "revision" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "grant_id") < 0) return false;
    if (aw_field(d, i, "revision") < 0) return false;
    { int field = aw_field(d, i, "grant_id"); if (field == -2 || (field >= 0 && !aw_validate_98(d, field))) return false; }
    { int field = aw_field(d, i, "revision"); if (field == -2 || (field >= 0 && !aw_validate_26(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_98(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 32U) return false;
    if (length > 32U) return false;
    if (!onesay_json_valid_resource_id(text, "grant_")) return false;
    }
    return true;
}
static inline bool aw_validate_99(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "application_id", "device_id" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "application_id") < 0) return false;
    if (aw_field(d, i, "device_id") < 0) return false;
    { int field = aw_field(d, i, "application_id"); if (field == -2 || (field >= 0 && !aw_validate_51(d, field))) return false; }
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !aw_validate_22(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_100(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (!aw_validate_103(d, i)) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "application_id", "device_id", "environment_id", "expected_requirement_revision", "expected_report_revision", "registry_digest", "ttl_seconds" }; if (!aw_fields(d, i, names, 7U)) return false;
    if (aw_field(d, i, "application_id") < 0) return false;
    if (aw_field(d, i, "device_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    if (aw_field(d, i, "expected_requirement_revision") < 0) return false;
    if (aw_field(d, i, "expected_report_revision") < 0) return false;
    if (aw_field(d, i, "registry_digest") < 0) return false;
    if (aw_field(d, i, "ttl_seconds") < 0) return false;
    { int field = aw_field(d, i, "application_id"); if (field == -2 || (field >= 0 && !aw_validate_51(d, field))) return false; }
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !aw_validate_101(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !aw_validate_24(d, field))) return false; }
    { int field = aw_field(d, i, "expected_requirement_revision"); if (field == -2 || (field >= 0 && !aw_validate_45(d, field))) return false; }
    { int field = aw_field(d, i, "expected_report_revision"); if (field == -2 || (field >= 0 && !aw_validate_45(d, field))) return false; }
    { int field = aw_field(d, i, "registry_digest"); if (field == -2 || (field >= 0 && !aw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "ttl_seconds"); if (field == -2 || (field >= 0 && !aw_validate_102(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_101(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_validate_22(d, i) || aw_validate_33(d, i))) return false;
    return true;
}
static inline bool aw_validate_102(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_PRIMITIVE) return false;
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value > INT64_MAX) return false; }
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value < 1U || value > 1200U) return false; }
    return true;
}
static inline bool aw_validate_103(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (aw_validate_104(d, i)) { if (!aw_validate_105(d, i)) return false; } else { if (!aw_validate_106(d, i)) return false; }
    return true;
}
static inline bool aw_validate_104(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "device_id") < 0) return false;
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !aw_validate_33(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_105(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "device_id") < 0) return false;
    if (aw_field(d, i, "expected_requirement_revision") < 0) return false;
    if (aw_field(d, i, "expected_report_revision") < 0) return false;
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !aw_validate_33(d, field))) return false; }
    { int field = aw_field(d, i, "expected_requirement_revision"); if (field == -2 || (field >= 0 && !aw_validate_33(d, field))) return false; }
    { int field = aw_field(d, i, "expected_report_revision"); if (field == -2 || (field >= 0 && !aw_validate_33(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_106(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "device_id") < 0) return false;
    if (aw_field(d, i, "expected_requirement_revision") < 0) return false;
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !aw_validate_22(d, field))) return false; }
    { int field = aw_field(d, i, "expected_requirement_revision"); if (field == -2 || (field >= 0 && !aw_validate_26(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_107(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (!aw_validate_118(d, i)) return false;
    if (!aw_validate_123(d, i)) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "id", "actor_principal_id", "application_id", "device_id", "project_id", "environment_id", "requirement_revision", "report_revision_at_admission", "registry_digest", "authorizing_grants", "delegation_chain", "created_at", "expires_at", "state", "terminal_at", "client_registration_revision" }; if (!aw_fields(d, i, names, 16U)) return false;
    if (aw_field(d, i, "id") < 0) return false;
    if (aw_field(d, i, "actor_principal_id") < 0) return false;
    if (aw_field(d, i, "application_id") < 0) return false;
    if (aw_field(d, i, "device_id") < 0) return false;
    if (aw_field(d, i, "project_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    if (aw_field(d, i, "requirement_revision") < 0) return false;
    if (aw_field(d, i, "report_revision_at_admission") < 0) return false;
    if (aw_field(d, i, "registry_digest") < 0) return false;
    if (aw_field(d, i, "authorizing_grants") < 0) return false;
    if (aw_field(d, i, "delegation_chain") < 0) return false;
    if (aw_field(d, i, "created_at") < 0) return false;
    if (aw_field(d, i, "expires_at") < 0) return false;
    if (aw_field(d, i, "state") < 0) return false;
    if (aw_field(d, i, "terminal_at") < 0) return false;
    if (aw_field(d, i, "client_registration_revision") < 0) return false;
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !aw_validate_108(d, field))) return false; }
    { int field = aw_field(d, i, "actor_principal_id"); if (field == -2 || (field >= 0 && !aw_validate_109(d, field))) return false; }
    { int field = aw_field(d, i, "application_id"); if (field == -2 || (field >= 0 && !aw_validate_51(d, field))) return false; }
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !aw_validate_101(d, field))) return false; }
    { int field = aw_field(d, i, "project_id"); if (field == -2 || (field >= 0 && !aw_validate_23(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !aw_validate_24(d, field))) return false; }
    { int field = aw_field(d, i, "requirement_revision"); if (field == -2 || (field >= 0 && !aw_validate_45(d, field))) return false; }
    { int field = aw_field(d, i, "report_revision_at_admission"); if (field == -2 || (field >= 0 && !aw_validate_45(d, field))) return false; }
    { int field = aw_field(d, i, "registry_digest"); if (field == -2 || (field >= 0 && !aw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "authorizing_grants"); if (field == -2 || (field >= 0 && !aw_validate_113(d, field))) return false; }
    { int field = aw_field(d, i, "delegation_chain"); if (field == -2 || (field >= 0 && !aw_validate_115(d, field))) return false; }
    { int field = aw_field(d, i, "created_at"); if (field == -2 || (field >= 0 && !aw_validate_20(d, field))) return false; }
    { int field = aw_field(d, i, "expires_at"); if (field == -2 || (field >= 0 && !aw_validate_20(d, field))) return false; }
    { int field = aw_field(d, i, "state"); if (field == -2 || (field >= 0 && !aw_validate_117(d, field))) return false; }
    { int field = aw_field(d, i, "terminal_at"); if (field == -2 || (field >= 0 && !aw_validate_75(d, field))) return false; }
    { int field = aw_field(d, i, "client_registration_revision"); if (field == -2 || (field >= 0 && !aw_validate_45(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_108(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 34U) return false;
    if (length > 34U) return false;
    if (!onesay_json_valid_resource_id(text, "appsess_")) return false;
    }
    return true;
}
static inline bool aw_validate_109(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_validate_110(d, i) || aw_validate_22(d, i) || aw_validate_111(d, i) || aw_validate_112(d, i))) return false;
    return true;
}
static inline bool aw_validate_110(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "usr_")) return false;
    }
    return true;
}
static inline bool aw_validate_111(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "svc_")) return false;
    }
    return true;
}
static inline bool aw_validate_112(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "agt_")) return false;
    }
    return true;
}
static inline bool aw_validate_113(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 32) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!aw_validate_114(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool aw_validate_114(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_97(d, i)) return false;
    return true;
}
static inline bool aw_validate_115(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size > 8) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!aw_validate_116(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool aw_validate_116(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "dlg_")) return false;
    }
    return true;
}
static inline bool aw_validate_117(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "active") || aw_string_is(d, i, "closed") || aw_string_is(d, i, "revoked") || aw_string_is(d, i, "expired"))) return false;
    return true;
}
static inline bool aw_validate_118(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (aw_validate_119(d, i)) { if (!aw_validate_121(d, i)) return false; } else { if (!aw_validate_122(d, i)) return false; }
    return true;
}
static inline bool aw_validate_119(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type == JSMN_OBJECT) {
    { int field = aw_field(d, i, "state"); if (field == -2 || (field >= 0 && !aw_validate_120(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_120(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "active"))) return false;
    return true;
}
static inline bool aw_validate_121(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type == JSMN_OBJECT) {
    { int field = aw_field(d, i, "terminal_at"); if (field == -2 || (field >= 0 && !aw_validate_33(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_122(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type == JSMN_OBJECT) {
    { int field = aw_field(d, i, "terminal_at"); if (field == -2 || (field >= 0 && !aw_validate_20(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_123(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (aw_validate_104(d, i)) { if (!aw_validate_124(d, i)) return false; } else { if (!aw_validate_126(d, i)) return false; }
    return true;
}
static inline bool aw_validate_124(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "device_id") < 0) return false;
    if (aw_field(d, i, "requirement_revision") < 0) return false;
    if (aw_field(d, i, "report_revision_at_admission") < 0) return false;
    if (aw_field(d, i, "client_registration_revision") < 0) return false;
    if (aw_field(d, i, "actor_principal_id") < 0) return false;
    if (aw_field(d, i, "delegation_chain") < 0) return false;
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !aw_validate_33(d, field))) return false; }
    { int field = aw_field(d, i, "requirement_revision"); if (field == -2 || (field >= 0 && !aw_validate_33(d, field))) return false; }
    { int field = aw_field(d, i, "report_revision_at_admission"); if (field == -2 || (field >= 0 && !aw_validate_33(d, field))) return false; }
    { int field = aw_field(d, i, "client_registration_revision"); if (field == -2 || (field >= 0 && !aw_validate_26(d, field))) return false; }
    { int field = aw_field(d, i, "actor_principal_id"); if (field == -2 || (field >= 0 && !aw_validate_110(d, field))) return false; }
    { int field = aw_field(d, i, "delegation_chain"); if (field == -2 || (field >= 0 && !aw_validate_125(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_125(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size > 0) return false;
    }
    return true;
}
static inline bool aw_validate_126(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "device_id") < 0) return false;
    if (aw_field(d, i, "requirement_revision") < 0) return false;
    if (aw_field(d, i, "client_registration_revision") < 0) return false;
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !aw_validate_22(d, field))) return false; }
    { int field = aw_field(d, i, "requirement_revision"); if (field == -2 || (field >= 0 && !aw_validate_26(d, field))) return false; }
    { int field = aw_field(d, i, "client_registration_revision"); if (field == -2 || (field >= 0 && !aw_validate_33(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_127(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (!aw_validate_131(d, i)) return false;
    if (!aw_validate_133(d, i)) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "session", "assessment" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "session") < 0) return false;
    if (aw_field(d, i, "assessment") < 0) return false;
    { int field = aw_field(d, i, "session"); if (field == -2 || (field >= 0 && !aw_validate_128(d, field))) return false; }
    { int field = aw_field(d, i, "assessment"); if (field == -2 || (field >= 0 && !aw_validate_129(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_128(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_107(d, i)) return false;
    return true;
}
static inline bool aw_validate_129(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_validate_130(d, i) || aw_validate_33(d, i))) return false;
    return true;
}
static inline bool aw_validate_130(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_74(d, i)) return false;
    return true;
}
static inline bool aw_validate_131(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "session") < 0) return false;
    { int field = aw_field(d, i, "session"); if (field == -2 || (field >= 0 && !aw_validate_132(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_132(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "state") < 0) return false;
    { int field = aw_field(d, i, "state"); if (field == -2 || (field >= 0 && !aw_validate_120(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_133(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (aw_validate_134(d, i)) { if (!aw_validate_135(d, i)) return false; } else { if (!aw_validate_136(d, i)) return false; }
    return true;
}
static inline bool aw_validate_134(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "session") < 0) return false;
    { int field = aw_field(d, i, "session"); if (field == -2 || (field >= 0 && !aw_validate_104(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_135(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "assessment") < 0) return false;
    { int field = aw_field(d, i, "assessment"); if (field == -2 || (field >= 0 && !aw_validate_33(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_136(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "assessment") < 0) return false;
    { int field = aw_field(d, i, "assessment"); if (field == -2 || (field >= 0 && !aw_validate_137(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_137(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_130(d, i)) return false;
    if (!aw_validate_84(d, i)) return false;
    return true;
}
static inline bool aw_validate_138(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (!aw_fields(d, i, NULL, 0U)) return false;
    }
    return true;
}
static inline bool aw_validate_139(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (!(aw_validate_142(d, i) || aw_validate_144(d, i) || aw_validate_146(d, i) || aw_validate_148(d, i) || aw_validate_151(d, i) || aw_validate_154(d, i))) return false;
    if (!aw_validate_155(d, i)) return false;
    if (!aw_validate_156(d, i)) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "requirement", "capability_id", "technically_available", "grant_authorized", "consent_status", "available", "reason" }; if (!aw_fields(d, i, names, 8U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "requirement") < 0) return false;
    if (aw_field(d, i, "capability_id") < 0) return false;
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "grant_authorized") < 0) return false;
    if (aw_field(d, i, "consent_status") < 0) return false;
    if (aw_field(d, i, "available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !aw_validate_31(d, field))) return false; }
    { int field = aw_field(d, i, "requirement"); if (field == -2 || (field >= 0 && !aw_validate_53(d, field))) return false; }
    { int field = aw_field(d, i, "capability_id"); if (field == -2 || (field >= 0 && !aw_validate_32(d, field))) return false; }
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_54(d, field))) return false; }
    { int field = aw_field(d, i, "grant_authorized"); if (field == -2 || (field >= 0 && !aw_validate_54(d, field))) return false; }
    { int field = aw_field(d, i, "consent_status"); if (field == -2 || (field >= 0 && !aw_validate_140(d, field))) return false; }
    { int field = aw_field(d, i, "available"); if (field == -2 || (field >= 0 && !aw_validate_54(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_141(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_140(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "not_required") || aw_string_is(d, i, "required") || aw_string_is(d, i, "satisfied") || aw_string_is(d, i, "denied"))) return false;
    return true;
}
static inline bool aw_validate_141(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "available") || aw_string_is(d, i, "capability_unavailable") || aw_string_is(d, i, "grant_missing") || aw_string_is(d, i, "consent_required") || aw_string_is(d, i, "consent_denied"))) return false;
    return true;
}
static inline bool aw_validate_142(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_143(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_143(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "capability_unavailable"))) return false;
    return true;
}
static inline bool aw_validate_144(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "grant_authorized") < 0) return false;
    if (aw_field(d, i, "available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "grant_authorized"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_145(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_145(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "grant_missing"))) return false;
    return true;
}
static inline bool aw_validate_146(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "grant_authorized") < 0) return false;
    if (aw_field(d, i, "consent_status") < 0) return false;
    if (aw_field(d, i, "available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "grant_authorized"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "consent_status"); if (field == -2 || (field >= 0 && !aw_validate_82(d, field))) return false; }
    { int field = aw_field(d, i, "available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_147(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_147(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "consent_required"))) return false;
    return true;
}
static inline bool aw_validate_148(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "grant_authorized") < 0) return false;
    if (aw_field(d, i, "consent_status") < 0) return false;
    if (aw_field(d, i, "available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "grant_authorized"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "consent_status"); if (field == -2 || (field >= 0 && !aw_validate_149(d, field))) return false; }
    { int field = aw_field(d, i, "available"); if (field == -2 || (field >= 0 && !aw_validate_60(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_150(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_149(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "denied"))) return false;
    return true;
}
static inline bool aw_validate_150(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "consent_denied"))) return false;
    return true;
}
static inline bool aw_validate_151(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "grant_authorized") < 0) return false;
    if (aw_field(d, i, "consent_status") < 0) return false;
    if (aw_field(d, i, "available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "grant_authorized"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "consent_status"); if (field == -2 || (field >= 0 && !aw_validate_152(d, field))) return false; }
    { int field = aw_field(d, i, "available"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_153(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_152(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "not_required"))) return false;
    return true;
}
static inline bool aw_validate_153(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_string_is(d, i, "available"))) return false;
    return true;
}
static inline bool aw_validate_154(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "technically_available") < 0) return false;
    if (aw_field(d, i, "grant_authorized") < 0) return false;
    if (aw_field(d, i, "consent_status") < 0) return false;
    if (aw_field(d, i, "available") < 0) return false;
    if (aw_field(d, i, "reason") < 0) return false;
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "grant_authorized"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "consent_status"); if (field == -2 || (field >= 0 && !aw_validate_58(d, field))) return false; }
    { int field = aw_field(d, i, "available"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "reason"); if (field == -2 || (field >= 0 && !aw_validate_153(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_155(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_validate_34(d, i) || aw_validate_37(d, i) || aw_validate_39(d, i) || aw_validate_41(d, i))) return false;
    return true;
}
static inline bool aw_validate_156(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (aw_validate_157(d, i)) { if (!aw_validate_158(d, i)) return false; }
    return true;
}
static inline bool aw_validate_157(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "capability_id") < 0) return false;
    { int field = aw_field(d, i, "capability_id"); if (field == -2 || (field >= 0 && !aw_validate_36(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_158(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "technically_available") < 0) return false;
    { int field = aw_field(d, i, "technically_available"); if (field == -2 || (field >= 0 && !aw_validate_57(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_159(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (!aw_validate_162(d, i)) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "app_session_id", "assessment", "actions" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "app_session_id") < 0) return false;
    if (aw_field(d, i, "assessment") < 0) return false;
    if (aw_field(d, i, "actions") < 0) return false;
    { int field = aw_field(d, i, "app_session_id"); if (field == -2 || (field >= 0 && !aw_validate_108(d, field))) return false; }
    { int field = aw_field(d, i, "assessment"); if (field == -2 || (field >= 0 && !aw_validate_129(d, field))) return false; }
    { int field = aw_field(d, i, "actions"); if (field == -2 || (field >= 0 && !aw_validate_160(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_160(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size > 16) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!aw_validate_161(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool aw_validate_161(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_139(d, i)) return false;
    return true;
}
static inline bool aw_validate_162(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (aw_validate_135(d, i)) { if (!aw_validate_163(d, i)) return false; }
    return true;
}
static inline bool aw_validate_163(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "actions") < 0) return false;
    { int field = aw_field(d, i, "actions"); if (field == -2 || (field >= 0 && !aw_validate_125(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_164(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "data" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "data") < 0) return false;
    { int field = aw_field(d, i, "data"); if (field == -2 || (field >= 0 && !aw_validate_165(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_165(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_21(d, i)) return false;
    return true;
}
static inline bool aw_validate_166(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "data" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "data") < 0) return false;
    { int field = aw_field(d, i, "data"); if (field == -2 || (field >= 0 && !aw_validate_167(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_167(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_50(d, i)) return false;
    return true;
}
static inline bool aw_validate_168(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "data" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "data") < 0) return false;
    { int field = aw_field(d, i, "data"); if (field == -2 || (field >= 0 && !aw_validate_130(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_169(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "data" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "data") < 0) return false;
    { int field = aw_field(d, i, "data"); if (field == -2 || (field >= 0 && !aw_validate_128(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_170(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "data" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "data") < 0) return false;
    { int field = aw_field(d, i, "data"); if (field == -2 || (field >= 0 && !aw_validate_171(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_171(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_127(d, i)) return false;
    return true;
}
static inline bool aw_validate_172(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "data" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "data") < 0) return false;
    { int field = aw_field(d, i, "data"); if (field == -2 || (field >= 0 && !aw_validate_173(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_173(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!aw_validate_159(d, i)) return false;
    return true;
}
static inline bool aw_validate_174(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "application_id" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "application_id") < 0) return false;
    { int field = aw_field(d, i, "application_id"); if (field == -2 || (field >= 0 && !aw_validate_51(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_175(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "application_id", "expected_revision", "registry_digest", "required_capabilities", "optional_capabilities", "required_actions", "optional_actions" }; if (!aw_fields(d, i, names, 7U)) return false;
    if (aw_field(d, i, "application_id") < 0) return false;
    if (aw_field(d, i, "expected_revision") < 0) return false;
    if (aw_field(d, i, "registry_digest") < 0) return false;
    if (aw_field(d, i, "required_capabilities") < 0) return false;
    if (aw_field(d, i, "optional_capabilities") < 0) return false;
    if (aw_field(d, i, "required_actions") < 0) return false;
    if (aw_field(d, i, "optional_actions") < 0) return false;
    { int field = aw_field(d, i, "application_id"); if (field == -2 || (field >= 0 && !aw_validate_51(d, field))) return false; }
    { int field = aw_field(d, i, "expected_revision"); if (field == -2 || (field >= 0 && !aw_validate_45(d, field))) return false; }
    { int field = aw_field(d, i, "registry_digest"); if (field == -2 || (field >= 0 && !aw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "required_capabilities"); if (field == -2 || (field >= 0 && !aw_validate_46(d, field))) return false; }
    { int field = aw_field(d, i, "optional_capabilities"); if (field == -2 || (field >= 0 && !aw_validate_46(d, field))) return false; }
    { int field = aw_field(d, i, "required_actions"); if (field == -2 || (field >= 0 && !aw_validate_48(d, field))) return false; }
    { int field = aw_field(d, i, "optional_actions"); if (field == -2 || (field >= 0 && !aw_validate_48(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_176(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "application_id", "device_id", "environment_id", "expected_requirement_revision" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "application_id") < 0) return false;
    if (aw_field(d, i, "device_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    if (aw_field(d, i, "expected_requirement_revision") < 0) return false;
    { int field = aw_field(d, i, "application_id"); if (field == -2 || (field >= 0 && !aw_validate_51(d, field))) return false; }
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !aw_validate_22(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !aw_validate_24(d, field))) return false; }
    { int field = aw_field(d, i, "expected_requirement_revision"); if (field == -2 || (field >= 0 && !aw_validate_26(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_177(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "app_session_id" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "app_session_id") < 0) return false;
    { int field = aw_field(d, i, "app_session_id"); if (field == -2 || (field >= 0 && !aw_validate_108(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_178(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "app_session_id" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "app_session_id") < 0) return false;
    { int field = aw_field(d, i, "app_session_id"); if (field == -2 || (field >= 0 && !aw_validate_179(d, field))) return false; }
    }
    return true;
}
static inline bool aw_validate_179(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(aw_validate_108(d, i) || aw_validate_33(d, i))) return false;
    return true;
}
static inline bool aw_decode_DeviceCapabilityReport(const onesay_json_document_t *d, int i, onesay_app_contract_device_capability_report_t *out);
static inline bool aw_decode_AuthorityRevision(const onesay_json_document_t *d, int i, onesay_app_contract_authority_revision_t *out);
static inline bool aw_decode_DeviceCapabilityResource(const onesay_json_document_t *d, int i, onesay_app_contract_device_capability_resource_t *out);
static inline bool aw_decode_CapabilityRequirement(const onesay_json_document_t *d, int i, onesay_app_contract_capability_requirement_t *out);
static inline bool aw_decode_ApplicationActionRequirement(const onesay_json_document_t *d, int i, onesay_app_contract_application_action_requirement_t *out);
static inline bool aw_decode_ReplaceApplicationRequirementsRequest(const onesay_json_document_t *d, int i, onesay_app_contract_replace_application_requirements_request_t *out);
static inline bool aw_decode_ApplicationRequirementsResource(const onesay_json_document_t *d, int i, onesay_app_contract_application_requirements_resource_t *out);
static inline bool aw_decode_CapabilityAssessmentEntry(const onesay_json_document_t *d, int i, onesay_app_contract_capability_assessment_entry_t *out);
static inline bool aw_decode_ApplicationCompatibilityResource(const onesay_json_document_t *d, int i, onesay_app_contract_application_compatibility_resource_t *out);
static inline bool aw_decode_GrantRevisionBinding(const onesay_json_document_t *d, int i, onesay_app_contract_grant_revision_binding_t *out);
static inline bool aw_decode_ApplicationDeviceGrantTargets(const onesay_json_document_t *d, int i, onesay_app_contract_application_device_grant_targets_t *out);
static inline bool aw_decode_CreateAppSessionRequest(const onesay_json_document_t *d, int i, onesay_app_contract_create_app_session_request_t *out);
static inline bool aw_decode_AppSessionResource(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_resource_t *out);
static inline bool aw_decode_AppSessionAdmissionResource(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_admission_resource_t *out);
static inline bool aw_decode_CloseAppSessionRequest(const onesay_json_document_t *d, int i, onesay_app_contract_close_app_session_request_t *out);
static inline bool aw_decode_RevokeAppSessionRequest(const onesay_json_document_t *d, int i, onesay_app_contract_revoke_app_session_request_t *out);
static inline bool aw_decode_AppSessionActionAvailability(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_action_availability_t *out);
static inline bool aw_decode_AppSessionCapabilitiesResource(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_capabilities_resource_t *out);
static inline bool aw_decode_DeviceCapabilityEnvelope(const onesay_json_document_t *d, int i, onesay_app_contract_device_capability_envelope_t *out);
static inline bool aw_decode_ApplicationRequirementsEnvelope(const onesay_json_document_t *d, int i, onesay_app_contract_application_requirements_envelope_t *out);
static inline bool aw_decode_ApplicationCompatibilityEnvelope(const onesay_json_document_t *d, int i, onesay_app_contract_application_compatibility_envelope_t *out);
static inline bool aw_decode_AppSessionEnvelope(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_envelope_t *out);
static inline bool aw_decode_AppSessionAdmissionEnvelope(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_admission_envelope_t *out);
static inline bool aw_decode_AppSessionCapabilitiesEnvelope(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_capabilities_envelope_t *out);
static inline bool aw_decode_GetApplicationRequirementsInput(const onesay_json_document_t *d, int i, onesay_app_contract_get_application_requirements_input_t *out);
static inline bool aw_decode_ReplaceApplicationRequirementsInput(const onesay_json_document_t *d, int i, onesay_app_contract_replace_application_requirements_input_t *out);
static inline bool aw_decode_EvaluateApplicationCompatibilityInput(const onesay_json_document_t *d, int i, onesay_app_contract_evaluate_application_compatibility_input_t *out);
static inline bool aw_decode_AppSessionSelector(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_selector_t *out);
static inline bool aw_decode_AppSessionAuditReference(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_audit_reference_t *out);
static inline bool aw_decode_DeviceCapabilityReport(const onesay_json_document_t *d, int i, onesay_app_contract_device_capability_report_t *out) {
    (void)d; (void)i; (void)out;
    { int field_1 = aw_field(d, i, "protocol_version"); if (!aw_string(d, field_1, ((*out)).protocol_version, sizeof(((*out)).protocol_version))) return false; }
{ int field_2 = aw_field(d, i, "registry_digest"); if (!aw_string(d, field_2, ((*out)).registry_digest, sizeof(((*out)).registry_digest))) return false; }
{ int field_3 = aw_field(d, i, "capabilities"); { int cursor_4; for (cursor_4 = field_3 + 1; cursor_4 < d->count; cursor_4++) { if (d->tokens[cursor_4].parent != field_3) continue; if ((((*out)).capabilities).count >= 1U) return false; { int field_5 = aw_field(d, cursor_4, "id"); if (!aw_string(d, field_5, ((((*out)).capabilities).items[(((*out)).capabilities).count]).id, sizeof(((((*out)).capabilities).items[(((*out)).capabilities).count]).id))) return false; }
{ int field_6 = aw_field(d, cursor_4, "state"); if (!aw_string(d, field_6, ((((*out)).capabilities).items[(((*out)).capabilities).count]).state, sizeof(((((*out)).capabilities).items[(((*out)).capabilities).count]).state))) return false; }
{ int field_7 = aw_field(d, cursor_4, "signal_profiles"); { int cursor_8; for (cursor_8 = field_7 + 1; cursor_8 < d->count; cursor_8++) { if (d->tokens[cursor_8].parent != field_7) continue; if ((((((*out)).capabilities).items[(((*out)).capabilities).count]).signal_profiles).count >= 1U) return false; if (!aw_string(d, cursor_8, (((((*out)).capabilities).items[(((*out)).capabilities).count]).signal_profiles).items[(((((*out)).capabilities).items[(((*out)).capabilities).count]).signal_profiles).count], sizeof((((((*out)).capabilities).items[(((*out)).capabilities).count]).signal_profiles).items[(((((*out)).capabilities).items[(((*out)).capabilities).count]).signal_profiles).count]))) return false; (((((*out)).capabilities).items[(((*out)).capabilities).count]).signal_profiles).count++; } } } (((*out)).capabilities).count++; } } }

    { size_t a, b; for (a = 0U; a < out->capabilities.count; a++) for (b = 0U; b < a; b++) if (strcmp(out->capabilities.items[a].id, out->capabilities.items[b].id) == 0) return false; }

    return true;
}
static inline bool aw_decode_AuthorityRevision(const onesay_json_document_t *d, int i, onesay_app_contract_authority_revision_t *out) {
    (void)d; (void)i; (void)out;
    char text[20]; if (!aw_string(d, i, text, sizeof(text)) || !onesay_authority_revision_parse(text, strlen(text), out)) return false;



    return true;
}
static inline bool aw_decode_DeviceCapabilityResource(const onesay_json_document_t *d, int i, onesay_app_contract_device_capability_resource_t *out) {
    (void)d; (void)i; (void)out;
    { int field_9 = aw_field(d, i, "device_id"); if (!aw_string(d, field_9, ((*out)).device_id, sizeof(((*out)).device_id))) return false; }
{ int field_10 = aw_field(d, i, "project_id"); if (!aw_string(d, field_10, ((*out)).project_id, sizeof(((*out)).project_id))) return false; }
{ int field_11 = aw_field(d, i, "environment_id"); if (!aw_string(d, field_11, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_12 = aw_field(d, i, "report"); if (!aw_decode_DeviceCapabilityReport(d, field_12, &(((*out)).report))) return false; }
{ int field_13 = aw_field(d, i, "revision"); if (!aw_decode_AuthorityRevision(d, field_13, &(((*out)).revision))) return false; }
{ int field_14 = aw_field(d, i, "accepted_at"); if (!aw_string(d, field_14, ((*out)).accepted_at, sizeof(((*out)).accepted_at))) return false; }
{ int field_15 = aw_field(d, i, "expires_at"); if (!aw_string(d, field_15, ((*out)).expires_at, sizeof(((*out)).expires_at))) return false; }
{ int field_16 = aw_field(d, i, "content_sha256"); if (!aw_string(d, field_16, ((*out)).content_sha256, sizeof(((*out)).content_sha256))) return false; }
{ int field_17 = aw_field(d, i, "evidence_kind"); if (!aw_string(d, field_17, ((*out)).evidence_kind, sizeof(((*out)).evidence_kind))) return false; }


    if ((true) && !aw_time_relation(out->accepted_at, out->expires_at, 3U, 300U)) return false;
    return true;
}
static inline bool aw_decode_CapabilityRequirement(const onesay_json_document_t *d, int i, onesay_app_contract_capability_requirement_t *out) {
    (void)d; (void)i; (void)out;
    { int field_18 = aw_field(d, i, "id"); if (!aw_string(d, field_18, ((*out)).id, sizeof(((*out)).id))) return false; }
{ int field_19 = aw_field(d, i, "signal_profiles"); { int cursor_20; for (cursor_20 = field_19 + 1; cursor_20 < d->count; cursor_20++) { if (d->tokens[cursor_20].parent != field_19) continue; if ((((*out)).signal_profiles).count >= 1U) return false; if (!aw_string(d, cursor_20, (((*out)).signal_profiles).items[(((*out)).signal_profiles).count], sizeof((((*out)).signal_profiles).items[(((*out)).signal_profiles).count]))) return false; (((*out)).signal_profiles).count++; } } }



    return true;
}
static inline bool aw_decode_ApplicationActionRequirement(const onesay_json_document_t *d, int i, onesay_app_contract_application_action_requirement_t *out) {
    (void)d; (void)i; (void)out;
    { int field_21 = aw_field(d, i, "action_id"); if (!aw_string(d, field_21, ((*out)).action_id, sizeof(((*out)).action_id))) return false; }
{ int field_22 = aw_field(d, i, "capability_id"); if (!aw_null(d, field_22)) { (((*out)).capability_id).has_value = true; if (!aw_string(d, field_22, (((*out)).capability_id).value, sizeof((((*out)).capability_id).value))) return false; } }



    return true;
}
static inline bool aw_decode_ReplaceApplicationRequirementsRequest(const onesay_json_document_t *d, int i, onesay_app_contract_replace_application_requirements_request_t *out) {
    (void)d; (void)i; (void)out;
    { int field_23 = aw_field(d, i, "expected_revision"); if (!aw_null(d, field_23)) { (((*out)).expected_revision).has_value = true; if (!aw_decode_AuthorityRevision(d, field_23, &((((*out)).expected_revision).value))) return false; } }
{ int field_24 = aw_field(d, i, "registry_digest"); if (!aw_string(d, field_24, ((*out)).registry_digest, sizeof(((*out)).registry_digest))) return false; }
{ int field_25 = aw_field(d, i, "required_capabilities"); { int cursor_26; for (cursor_26 = field_25 + 1; cursor_26 < d->count; cursor_26++) { if (d->tokens[cursor_26].parent != field_25) continue; if ((((*out)).required_capabilities).count >= 1U) return false; if (!aw_decode_CapabilityRequirement(d, cursor_26, &((((*out)).required_capabilities).items[(((*out)).required_capabilities).count]))) return false; (((*out)).required_capabilities).count++; } } }
{ int field_27 = aw_field(d, i, "optional_capabilities"); { int cursor_28; for (cursor_28 = field_27 + 1; cursor_28 < d->count; cursor_28++) { if (d->tokens[cursor_28].parent != field_27) continue; if ((((*out)).optional_capabilities).count >= 1U) return false; if (!aw_decode_CapabilityRequirement(d, cursor_28, &((((*out)).optional_capabilities).items[(((*out)).optional_capabilities).count]))) return false; (((*out)).optional_capabilities).count++; } } }
{ int field_29 = aw_field(d, i, "required_actions"); { int cursor_30; for (cursor_30 = field_29 + 1; cursor_30 < d->count; cursor_30++) { if (d->tokens[cursor_30].parent != field_29) continue; if ((((*out)).required_actions).count >= 16U) return false; if (!aw_decode_ApplicationActionRequirement(d, cursor_30, &((((*out)).required_actions).items[(((*out)).required_actions).count]))) return false; (((*out)).required_actions).count++; } } }
{ int field_31 = aw_field(d, i, "optional_actions"); { int cursor_32; for (cursor_32 = field_31 + 1; cursor_32 < d->count; cursor_32++) { if (d->tokens[cursor_32].parent != field_31) continue; if ((((*out)).optional_actions).count >= 16U) return false; if (!aw_decode_ApplicationActionRequirement(d, cursor_32, &((((*out)).optional_actions).items[(((*out)).optional_actions).count]))) return false; (((*out)).optional_actions).count++; } } }
    if (!aw_policy(out->required_capabilities.items, out->required_capabilities.count, out->optional_capabilities.items, out->optional_capabilities.count, out->required_actions.items, out->required_actions.count, out->optional_actions.items, out->optional_actions.count)) return false;


    return true;
}
static inline bool aw_decode_ApplicationRequirementsResource(const onesay_json_document_t *d, int i, onesay_app_contract_application_requirements_resource_t *out) {
    (void)d; (void)i; (void)out;
    { int field_33 = aw_field(d, i, "application_id"); if (!aw_string(d, field_33, ((*out)).application_id, sizeof(((*out)).application_id))) return false; }
{ int field_34 = aw_field(d, i, "project_id"); if (!aw_string(d, field_34, ((*out)).project_id, sizeof(((*out)).project_id))) return false; }
{ int field_35 = aw_field(d, i, "revision"); if (!aw_decode_AuthorityRevision(d, field_35, &(((*out)).revision))) return false; }
{ int field_36 = aw_field(d, i, "registry_digest"); if (!aw_string(d, field_36, ((*out)).registry_digest, sizeof(((*out)).registry_digest))) return false; }
{ int field_37 = aw_field(d, i, "required_capabilities"); { int cursor_38; for (cursor_38 = field_37 + 1; cursor_38 < d->count; cursor_38++) { if (d->tokens[cursor_38].parent != field_37) continue; if ((((*out)).required_capabilities).count >= 1U) return false; if (!aw_decode_CapabilityRequirement(d, cursor_38, &((((*out)).required_capabilities).items[(((*out)).required_capabilities).count]))) return false; (((*out)).required_capabilities).count++; } } }
{ int field_39 = aw_field(d, i, "optional_capabilities"); { int cursor_40; for (cursor_40 = field_39 + 1; cursor_40 < d->count; cursor_40++) { if (d->tokens[cursor_40].parent != field_39) continue; if ((((*out)).optional_capabilities).count >= 1U) return false; if (!aw_decode_CapabilityRequirement(d, cursor_40, &((((*out)).optional_capabilities).items[(((*out)).optional_capabilities).count]))) return false; (((*out)).optional_capabilities).count++; } } }
{ int field_41 = aw_field(d, i, "required_actions"); { int cursor_42; for (cursor_42 = field_41 + 1; cursor_42 < d->count; cursor_42++) { if (d->tokens[cursor_42].parent != field_41) continue; if ((((*out)).required_actions).count >= 16U) return false; if (!aw_decode_ApplicationActionRequirement(d, cursor_42, &((((*out)).required_actions).items[(((*out)).required_actions).count]))) return false; (((*out)).required_actions).count++; } } }
{ int field_43 = aw_field(d, i, "optional_actions"); { int cursor_44; for (cursor_44 = field_43 + 1; cursor_44 < d->count; cursor_44++) { if (d->tokens[cursor_44].parent != field_43) continue; if ((((*out)).optional_actions).count >= 16U) return false; if (!aw_decode_ApplicationActionRequirement(d, cursor_44, &((((*out)).optional_actions).items[(((*out)).optional_actions).count]))) return false; (((*out)).optional_actions).count++; } } }
{ int field_45 = aw_field(d, i, "created_at"); if (!aw_string(d, field_45, ((*out)).created_at, sizeof(((*out)).created_at))) return false; }
    if (!aw_policy(out->required_capabilities.items, out->required_capabilities.count, out->optional_capabilities.items, out->optional_capabilities.count, out->required_actions.items, out->required_actions.count, out->optional_actions.items, out->optional_actions.count)) return false;


    return true;
}
static inline bool aw_decode_CapabilityAssessmentEntry(const onesay_json_document_t *d, int i, onesay_app_contract_capability_assessment_entry_t *out) {
    (void)d; (void)i; (void)out;
    { int field_46 = aw_field(d, i, "id"); if (!aw_string(d, field_46, ((*out)).id, sizeof(((*out)).id))) return false; }
{ int field_47 = aw_field(d, i, "requirement"); if (!aw_string(d, field_47, ((*out)).requirement, sizeof(((*out)).requirement))) return false; }
{ int field_48 = aw_field(d, i, "observation"); if (!aw_string(d, field_48, ((*out)).observation, sizeof(((*out)).observation))) return false; }
{ int field_49 = aw_field(d, i, "fresh"); if (!onesay_json_parse_bool(d, field_49, &(((*out)).fresh))) return false; }
{ int field_50 = aw_field(d, i, "technically_available"); if (!onesay_json_parse_bool(d, field_50, &(((*out)).technically_available))) return false; }
{ int field_51 = aw_field(d, i, "reason"); if (!aw_string(d, field_51, ((*out)).reason, sizeof(((*out)).reason))) return false; }



    return true;
}
static inline bool aw_decode_ApplicationCompatibilityResource(const onesay_json_document_t *d, int i, onesay_app_contract_application_compatibility_resource_t *out) {
    (void)d; (void)i; (void)out;
    { int field_52 = aw_field(d, i, "application_id"); if (!aw_string(d, field_52, ((*out)).application_id, sizeof(((*out)).application_id))) return false; }
{ int field_53 = aw_field(d, i, "device_id"); if (!aw_string(d, field_53, ((*out)).device_id, sizeof(((*out)).device_id))) return false; }
{ int field_54 = aw_field(d, i, "project_id"); if (!aw_string(d, field_54, ((*out)).project_id, sizeof(((*out)).project_id))) return false; }
{ int field_55 = aw_field(d, i, "environment_id"); if (!aw_string(d, field_55, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_56 = aw_field(d, i, "requirement_revision"); if (!aw_decode_AuthorityRevision(d, field_56, &(((*out)).requirement_revision))) return false; }
{ int field_57 = aw_field(d, i, "report_revision"); if (!aw_null(d, field_57)) { (((*out)).report_revision).has_value = true; if (!aw_decode_AuthorityRevision(d, field_57, &((((*out)).report_revision).value))) return false; } }
{ int field_58 = aw_field(d, i, "registry_digest"); if (!aw_string(d, field_58, ((*out)).registry_digest, sizeof(((*out)).registry_digest))) return false; }
{ int field_59 = aw_field(d, i, "evaluated_at"); if (!aw_string(d, field_59, ((*out)).evaluated_at, sizeof(((*out)).evaluated_at))) return false; }
{ int field_60 = aw_field(d, i, "evidence_expires_at"); if (!aw_null(d, field_60)) { (((*out)).evidence_expires_at).has_value = true; if (!aw_string(d, field_60, (((*out)).evidence_expires_at).value, sizeof((((*out)).evidence_expires_at).value))) return false; } }
{ int field_61 = aw_field(d, i, "compatible"); if (!onesay_json_parse_bool(d, field_61, &(((*out)).compatible))) return false; }
{ int field_62 = aw_field(d, i, "degraded"); if (!onesay_json_parse_bool(d, field_62, &(((*out)).degraded))) return false; }
{ int field_63 = aw_field(d, i, "capabilities"); { int cursor_64; for (cursor_64 = field_63 + 1; cursor_64 < d->count; cursor_64++) { if (d->tokens[cursor_64].parent != field_63) continue; if ((((*out)).capabilities).count >= 1U) return false; if (!aw_decode_CapabilityAssessmentEntry(d, cursor_64, &((((*out)).capabilities).items[(((*out)).capabilities).count]))) return false; (((*out)).capabilities).count++; } } }

    { size_t a, b; for (a = 0U; a < out->capabilities.count; a++) for (b = 0U; b < a; b++) if (strcmp(out->capabilities.items[a].id, out->capabilities.items[b].id) == 0) return false; }
    if (out->report_revision.has_value) { size_t entry; bool fresh = aw_time_relation(out->evaluated_at, (out->evidence_expires_at.has_value ? out->evidence_expires_at.value : NULL), 1U, 0U); for (entry = 0U; entry < out->capabilities.count; entry++) { if (out->capabilities.items[entry].fresh != fresh || (!fresh && strcmp(out->capabilities.items[entry].reason, "stale") != 0)) return false; } }
    return true;
}
static inline bool aw_decode_GrantRevisionBinding(const onesay_json_document_t *d, int i, onesay_app_contract_grant_revision_binding_t *out) {
    (void)d; (void)i; (void)out;
    { int field_65 = aw_field(d, i, "grant_id"); if (!aw_string(d, field_65, ((*out)).grant_id, sizeof(((*out)).grant_id))) return false; }
{ int field_66 = aw_field(d, i, "revision"); if (!aw_decode_AuthorityRevision(d, field_66, &(((*out)).revision))) return false; }



    return true;
}
static inline bool aw_decode_ApplicationDeviceGrantTargets(const onesay_json_document_t *d, int i, onesay_app_contract_application_device_grant_targets_t *out) {
    (void)d; (void)i; (void)out;
    { int field_67 = aw_field(d, i, "application_id"); if (!aw_string(d, field_67, ((*out)).application_id, sizeof(((*out)).application_id))) return false; }
{ int field_68 = aw_field(d, i, "device_id"); if (!aw_string(d, field_68, ((*out)).device_id, sizeof(((*out)).device_id))) return false; }



    return true;
}
static inline bool aw_decode_CreateAppSessionRequest(const onesay_json_document_t *d, int i, onesay_app_contract_create_app_session_request_t *out) {
    (void)d; (void)i; (void)out;
    { int field_69 = aw_field(d, i, "application_id"); if (!aw_string(d, field_69, ((*out)).application_id, sizeof(((*out)).application_id))) return false; }
{ int field_70 = aw_field(d, i, "device_id"); if (!aw_null(d, field_70)) { (((*out)).device_id).has_value = true; if (!aw_string(d, field_70, (((*out)).device_id).value, sizeof((((*out)).device_id).value))) return false; } }
{ int field_71 = aw_field(d, i, "environment_id"); if (!aw_string(d, field_71, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_72 = aw_field(d, i, "expected_requirement_revision"); if (!aw_null(d, field_72)) { (((*out)).expected_requirement_revision).has_value = true; if (!aw_decode_AuthorityRevision(d, field_72, &((((*out)).expected_requirement_revision).value))) return false; } }
{ int field_73 = aw_field(d, i, "expected_report_revision"); if (!aw_null(d, field_73)) { (((*out)).expected_report_revision).has_value = true; if (!aw_decode_AuthorityRevision(d, field_73, &((((*out)).expected_report_revision).value))) return false; } }
{ int field_74 = aw_field(d, i, "registry_digest"); if (!aw_string(d, field_74, ((*out)).registry_digest, sizeof(((*out)).registry_digest))) return false; }
{ int field_75 = aw_field(d, i, "ttl_seconds"); { uint64_t number; if (!onesay_json_parse_uint64(d, field_75, &number) || number > INT64_MAX) return false; ((*out)).ttl_seconds = (int64_t)number; } }



    return true;
}
static inline bool aw_decode_AppSessionResource(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_resource_t *out) {
    (void)d; (void)i; (void)out;
    { int field_76 = aw_field(d, i, "id"); if (!aw_string(d, field_76, ((*out)).id, sizeof(((*out)).id))) return false; }
{ int field_77 = aw_field(d, i, "actor_principal_id"); if (!aw_string(d, field_77, ((*out)).actor_principal_id, sizeof(((*out)).actor_principal_id))) return false; }
{ int field_78 = aw_field(d, i, "application_id"); if (!aw_string(d, field_78, ((*out)).application_id, sizeof(((*out)).application_id))) return false; }
{ int field_79 = aw_field(d, i, "device_id"); if (!aw_null(d, field_79)) { (((*out)).device_id).has_value = true; if (!aw_string(d, field_79, (((*out)).device_id).value, sizeof((((*out)).device_id).value))) return false; } }
{ int field_80 = aw_field(d, i, "project_id"); if (!aw_string(d, field_80, ((*out)).project_id, sizeof(((*out)).project_id))) return false; }
{ int field_81 = aw_field(d, i, "environment_id"); if (!aw_string(d, field_81, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_82 = aw_field(d, i, "requirement_revision"); if (!aw_null(d, field_82)) { (((*out)).requirement_revision).has_value = true; if (!aw_decode_AuthorityRevision(d, field_82, &((((*out)).requirement_revision).value))) return false; } }
{ int field_83 = aw_field(d, i, "report_revision_at_admission"); if (!aw_null(d, field_83)) { (((*out)).report_revision_at_admission).has_value = true; if (!aw_decode_AuthorityRevision(d, field_83, &((((*out)).report_revision_at_admission).value))) return false; } }
{ int field_84 = aw_field(d, i, "registry_digest"); if (!aw_string(d, field_84, ((*out)).registry_digest, sizeof(((*out)).registry_digest))) return false; }
{ int field_85 = aw_field(d, i, "authorizing_grants"); { int cursor_86; for (cursor_86 = field_85 + 1; cursor_86 < d->count; cursor_86++) { if (d->tokens[cursor_86].parent != field_85) continue; if ((((*out)).authorizing_grants).count >= 32U) return false; if (!aw_decode_GrantRevisionBinding(d, cursor_86, &((((*out)).authorizing_grants).items[(((*out)).authorizing_grants).count]))) return false; (((*out)).authorizing_grants).count++; } } }
{ int field_87 = aw_field(d, i, "delegation_chain"); { int cursor_88; for (cursor_88 = field_87 + 1; cursor_88 < d->count; cursor_88++) { if (d->tokens[cursor_88].parent != field_87) continue; if ((((*out)).delegation_chain).count >= 8U) return false; if (!aw_string(d, cursor_88, (((*out)).delegation_chain).items[(((*out)).delegation_chain).count], sizeof((((*out)).delegation_chain).items[(((*out)).delegation_chain).count]))) return false; (((*out)).delegation_chain).count++; } } }
{ int field_89 = aw_field(d, i, "created_at"); if (!aw_string(d, field_89, ((*out)).created_at, sizeof(((*out)).created_at))) return false; }
{ int field_90 = aw_field(d, i, "expires_at"); if (!aw_string(d, field_90, ((*out)).expires_at, sizeof(((*out)).expires_at))) return false; }
{ int field_91 = aw_field(d, i, "state"); if (!aw_string(d, field_91, ((*out)).state, sizeof(((*out)).state))) return false; }
{ int field_92 = aw_field(d, i, "terminal_at"); if (!aw_null(d, field_92)) { (((*out)).terminal_at).has_value = true; if (!aw_string(d, field_92, (((*out)).terminal_at).value, sizeof((((*out)).terminal_at).value))) return false; } }
{ int field_93 = aw_field(d, i, "client_registration_revision"); if (!aw_null(d, field_93)) { (((*out)).client_registration_revision).has_value = true; if (!aw_decode_AuthorityRevision(d, field_93, &((((*out)).client_registration_revision).value))) return false; } }

    { size_t a, b; for (a = 0U; a < out->authorizing_grants.count; a++) for (b = 0U; b < a; b++) if (strcmp(out->authorizing_grants.items[a].grant_id, out->authorizing_grants.items[b].grant_id) == 0) return false; }
    if ((!out->device_id.has_value) && !aw_time_relation(out->created_at, out->expires_at, 4U, 1200U)) return false;
if ((out->device_id.has_value) && !aw_time_relation(out->created_at, out->expires_at, 1U, 0U)) return false;
if ((aw_optional_string_equal(out->state, "expired")) && !aw_time_relation(out->expires_at, (out->terminal_at.has_value ? out->terminal_at.value : NULL), 0U, 0U)) return false;
if ((aw_optional_string_equal(out->state, "closed")) && !aw_time_relation(out->created_at, (out->terminal_at.has_value ? out->terminal_at.value : NULL), 2U, 0U)) return false;
if ((aw_optional_string_equal(out->state, "closed")) && !aw_time_relation((out->terminal_at.has_value ? out->terminal_at.value : NULL), out->expires_at, 1U, 0U)) return false;
if ((aw_optional_string_equal(out->state, "revoked")) && !aw_time_relation(out->created_at, (out->terminal_at.has_value ? out->terminal_at.value : NULL), 2U, 0U)) return false;
if ((aw_optional_string_equal(out->state, "revoked")) && !aw_time_relation((out->terminal_at.has_value ? out->terminal_at.value : NULL), out->expires_at, 2U, 0U)) return false;
    return true;
}
static inline bool aw_decode_AppSessionAdmissionResource(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_admission_resource_t *out) {
    (void)d; (void)i; (void)out;
    { int field_94 = aw_field(d, i, "session"); if (!aw_decode_AppSessionResource(d, field_94, &(((*out)).session))) return false; }
{ int field_95 = aw_field(d, i, "assessment"); if (!aw_null(d, field_95)) { (((*out)).assessment).has_value = true; if (!aw_decode_ApplicationCompatibilityResource(d, field_95, &((((*out)).assessment).value))) return false; } }


    if (!out->assessment.has_value) return true;
if (!aw_optional_string_equal(out->session.application_id, (out->assessment.has_value ? out->assessment.value.application_id : NULL))) return false;
if (!aw_optional_string_equal((out->session.device_id.has_value ? out->session.device_id.value : NULL), (out->assessment.has_value ? out->assessment.value.device_id : NULL))) return false;
if (!aw_optional_string_equal(out->session.project_id, (out->assessment.has_value ? out->assessment.value.project_id : NULL))) return false;
if (!aw_optional_string_equal(out->session.environment_id, (out->assessment.has_value ? out->assessment.value.environment_id : NULL))) return false;
if (!aw_optional_string_equal((out->session.requirement_revision.has_value ? out->session.requirement_revision.value.decimal : NULL), (out->assessment.has_value ? out->assessment.value.requirement_revision.decimal : NULL))) return false;
if (!aw_optional_string_equal(out->session.registry_digest, (out->assessment.has_value ? out->assessment.value.registry_digest : NULL))) return false;
if (!aw_optional_string_equal((out->session.report_revision_at_admission.has_value ? out->session.report_revision_at_admission.value.decimal : NULL), (out->assessment.has_value && out->assessment.value.report_revision.has_value ? out->assessment.value.report_revision.value.decimal : NULL))) return false;
if ((true) && !aw_time_relation(out->session.created_at, (out->assessment.has_value ? out->assessment.value.evaluated_at : NULL), 0U, 0U)) return false;
    return true;
}
static inline bool aw_decode_CloseAppSessionRequest(const onesay_json_document_t *d, int i, onesay_app_contract_close_app_session_request_t *out) {
    (void)d; (void)i; (void)out;




    return true;
}
static inline bool aw_decode_RevokeAppSessionRequest(const onesay_json_document_t *d, int i, onesay_app_contract_revoke_app_session_request_t *out) {
    (void)d; (void)i; (void)out;




    return true;
}
static inline bool aw_decode_AppSessionActionAvailability(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_action_availability_t *out) {
    (void)d; (void)i; (void)out;
    { int field_96 = aw_field(d, i, "action_id"); if (!aw_string(d, field_96, ((*out)).action_id, sizeof(((*out)).action_id))) return false; }
{ int field_97 = aw_field(d, i, "requirement"); if (!aw_string(d, field_97, ((*out)).requirement, sizeof(((*out)).requirement))) return false; }
{ int field_98 = aw_field(d, i, "capability_id"); if (!aw_null(d, field_98)) { (((*out)).capability_id).has_value = true; if (!aw_string(d, field_98, (((*out)).capability_id).value, sizeof((((*out)).capability_id).value))) return false; } }
{ int field_99 = aw_field(d, i, "technically_available"); if (!onesay_json_parse_bool(d, field_99, &(((*out)).technically_available))) return false; }
{ int field_100 = aw_field(d, i, "grant_authorized"); if (!onesay_json_parse_bool(d, field_100, &(((*out)).grant_authorized))) return false; }
{ int field_101 = aw_field(d, i, "consent_status"); if (!aw_string(d, field_101, ((*out)).consent_status, sizeof(((*out)).consent_status))) return false; }
{ int field_102 = aw_field(d, i, "available"); if (!onesay_json_parse_bool(d, field_102, &(((*out)).available))) return false; }
{ int field_103 = aw_field(d, i, "reason"); if (!aw_string(d, field_103, ((*out)).reason, sizeof(((*out)).reason))) return false; }



    return true;
}
static inline bool aw_decode_AppSessionCapabilitiesResource(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_capabilities_resource_t *out) {
    (void)d; (void)i; (void)out;
    { int field_104 = aw_field(d, i, "app_session_id"); if (!aw_string(d, field_104, ((*out)).app_session_id, sizeof(((*out)).app_session_id))) return false; }
{ int field_105 = aw_field(d, i, "assessment"); if (!aw_null(d, field_105)) { (((*out)).assessment).has_value = true; if (!aw_decode_ApplicationCompatibilityResource(d, field_105, &((((*out)).assessment).value))) return false; } }
{ int field_106 = aw_field(d, i, "actions"); { int cursor_107; for (cursor_107 = field_106 + 1; cursor_107 < d->count; cursor_107++) { if (d->tokens[cursor_107].parent != field_106) continue; if ((((*out)).actions).count >= 16U) return false; if (!aw_decode_AppSessionActionAvailability(d, cursor_107, &((((*out)).actions).items[(((*out)).actions).count]))) return false; (((*out)).actions).count++; } } }

    { size_t a, b; for (a = 0U; a < out->actions.count; a++) for (b = 0U; b < a; b++) if (strcmp(out->actions.items[a].action_id, out->actions.items[b].action_id) == 0) return false; }
    if (!out->assessment.has_value) return true;
{ size_t a, c; for (a = 0U; a < out->actions.count; a++) { const onesay_app_contract_app_session_action_availability_t *action = &out->actions.items[a]; const onesay_app_contract_capability_assessment_entry_t *matched = NULL; if (!action->capability_id.has_value) continue; for (c = 0U; c < out->assessment.value.capabilities.count; c++) if (strcmp(out->assessment.value.capabilities.items[c].id, action->capability_id.value) == 0) matched = &out->assessment.value.capabilities.items[c]; if (matched == NULL || (strcmp(action->requirement, "required") == 0 && strcmp(matched->requirement, "required") != 0) || action->technically_available != matched->technically_available) return false; } }
    return true;
}
static inline bool aw_decode_DeviceCapabilityEnvelope(const onesay_json_document_t *d, int i, onesay_app_contract_device_capability_envelope_t *out) {
    (void)d; (void)i; (void)out;
    { int field_108 = aw_field(d, i, "data"); if (!aw_decode_DeviceCapabilityResource(d, field_108, &(((*out)).data))) return false; }



    return true;
}
static inline bool aw_decode_ApplicationRequirementsEnvelope(const onesay_json_document_t *d, int i, onesay_app_contract_application_requirements_envelope_t *out) {
    (void)d; (void)i; (void)out;
    { int field_109 = aw_field(d, i, "data"); if (!aw_decode_ApplicationRequirementsResource(d, field_109, &(((*out)).data))) return false; }



    return true;
}
static inline bool aw_decode_ApplicationCompatibilityEnvelope(const onesay_json_document_t *d, int i, onesay_app_contract_application_compatibility_envelope_t *out) {
    (void)d; (void)i; (void)out;
    { int field_110 = aw_field(d, i, "data"); if (!aw_decode_ApplicationCompatibilityResource(d, field_110, &(((*out)).data))) return false; }



    return true;
}
static inline bool aw_decode_AppSessionEnvelope(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_envelope_t *out) {
    (void)d; (void)i; (void)out;
    { int field_111 = aw_field(d, i, "data"); if (!aw_decode_AppSessionResource(d, field_111, &(((*out)).data))) return false; }



    return true;
}
static inline bool aw_decode_AppSessionAdmissionEnvelope(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_admission_envelope_t *out) {
    (void)d; (void)i; (void)out;
    { int field_112 = aw_field(d, i, "data"); if (!aw_decode_AppSessionAdmissionResource(d, field_112, &(((*out)).data))) return false; }



    return true;
}
static inline bool aw_decode_AppSessionCapabilitiesEnvelope(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_capabilities_envelope_t *out) {
    (void)d; (void)i; (void)out;
    { int field_113 = aw_field(d, i, "data"); if (!aw_decode_AppSessionCapabilitiesResource(d, field_113, &(((*out)).data))) return false; }



    return true;
}
static inline bool aw_decode_GetApplicationRequirementsInput(const onesay_json_document_t *d, int i, onesay_app_contract_get_application_requirements_input_t *out) {
    (void)d; (void)i; (void)out;
    { int field_114 = aw_field(d, i, "application_id"); if (!aw_string(d, field_114, ((*out)).application_id, sizeof(((*out)).application_id))) return false; }



    return true;
}
static inline bool aw_decode_ReplaceApplicationRequirementsInput(const onesay_json_document_t *d, int i, onesay_app_contract_replace_application_requirements_input_t *out) {
    (void)d; (void)i; (void)out;
    { int field_115 = aw_field(d, i, "application_id"); if (!aw_string(d, field_115, ((*out)).application_id, sizeof(((*out)).application_id))) return false; }
{ int field_116 = aw_field(d, i, "expected_revision"); if (!aw_null(d, field_116)) { (((*out)).expected_revision).has_value = true; if (!aw_decode_AuthorityRevision(d, field_116, &((((*out)).expected_revision).value))) return false; } }
{ int field_117 = aw_field(d, i, "registry_digest"); if (!aw_string(d, field_117, ((*out)).registry_digest, sizeof(((*out)).registry_digest))) return false; }
{ int field_118 = aw_field(d, i, "required_capabilities"); { int cursor_119; for (cursor_119 = field_118 + 1; cursor_119 < d->count; cursor_119++) { if (d->tokens[cursor_119].parent != field_118) continue; if ((((*out)).required_capabilities).count >= 1U) return false; if (!aw_decode_CapabilityRequirement(d, cursor_119, &((((*out)).required_capabilities).items[(((*out)).required_capabilities).count]))) return false; (((*out)).required_capabilities).count++; } } }
{ int field_120 = aw_field(d, i, "optional_capabilities"); { int cursor_121; for (cursor_121 = field_120 + 1; cursor_121 < d->count; cursor_121++) { if (d->tokens[cursor_121].parent != field_120) continue; if ((((*out)).optional_capabilities).count >= 1U) return false; if (!aw_decode_CapabilityRequirement(d, cursor_121, &((((*out)).optional_capabilities).items[(((*out)).optional_capabilities).count]))) return false; (((*out)).optional_capabilities).count++; } } }
{ int field_122 = aw_field(d, i, "required_actions"); { int cursor_123; for (cursor_123 = field_122 + 1; cursor_123 < d->count; cursor_123++) { if (d->tokens[cursor_123].parent != field_122) continue; if ((((*out)).required_actions).count >= 16U) return false; if (!aw_decode_ApplicationActionRequirement(d, cursor_123, &((((*out)).required_actions).items[(((*out)).required_actions).count]))) return false; (((*out)).required_actions).count++; } } }
{ int field_124 = aw_field(d, i, "optional_actions"); { int cursor_125; for (cursor_125 = field_124 + 1; cursor_125 < d->count; cursor_125++) { if (d->tokens[cursor_125].parent != field_124) continue; if ((((*out)).optional_actions).count >= 16U) return false; if (!aw_decode_ApplicationActionRequirement(d, cursor_125, &((((*out)).optional_actions).items[(((*out)).optional_actions).count]))) return false; (((*out)).optional_actions).count++; } } }
    if (!aw_policy(out->required_capabilities.items, out->required_capabilities.count, out->optional_capabilities.items, out->optional_capabilities.count, out->required_actions.items, out->required_actions.count, out->optional_actions.items, out->optional_actions.count)) return false;


    return true;
}
static inline bool aw_decode_EvaluateApplicationCompatibilityInput(const onesay_json_document_t *d, int i, onesay_app_contract_evaluate_application_compatibility_input_t *out) {
    (void)d; (void)i; (void)out;
    { int field_126 = aw_field(d, i, "application_id"); if (!aw_string(d, field_126, ((*out)).application_id, sizeof(((*out)).application_id))) return false; }
{ int field_127 = aw_field(d, i, "device_id"); if (!aw_string(d, field_127, ((*out)).device_id, sizeof(((*out)).device_id))) return false; }
{ int field_128 = aw_field(d, i, "environment_id"); if (!aw_string(d, field_128, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_129 = aw_field(d, i, "expected_requirement_revision"); if (!aw_decode_AuthorityRevision(d, field_129, &(((*out)).expected_requirement_revision))) return false; }



    return true;
}
static inline bool aw_decode_AppSessionSelector(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_selector_t *out) {
    (void)d; (void)i; (void)out;
    { int field_130 = aw_field(d, i, "app_session_id"); if (!aw_string(d, field_130, ((*out)).app_session_id, sizeof(((*out)).app_session_id))) return false; }



    return true;
}
static inline bool aw_decode_AppSessionAuditReference(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_audit_reference_t *out) {
    (void)d; (void)i; (void)out;
    { int field_131 = aw_field(d, i, "app_session_id"); if (!aw_null(d, field_131)) { (((*out)).app_session_id).has_value = true; if (!aw_string(d, field_131, (((*out)).app_session_id).value, sizeof((((*out)).app_session_id).value))) return false; } }



    return true;
}
bool onesay_app_contract_parse_device_capability_report_json(const char *wire, size_t length, onesay_app_contract_device_capability_report_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_device_capability_report_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 16384U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_0(&document, 0) && aw_decode_DeviceCapabilityReport(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_device_capability_resource_json(const char *wire, size_t length, onesay_app_contract_device_capability_resource_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_device_capability_resource_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_21(&document, 0) && aw_decode_DeviceCapabilityResource(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_capability_requirement_json(const char *wire, size_t length, onesay_app_contract_capability_requirement_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_capability_requirement_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_28(&document, 0) && aw_decode_CapabilityRequirement(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_application_action_requirement_json(const char *wire, size_t length, onesay_app_contract_application_action_requirement_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_application_action_requirement_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_30(&document, 0) && aw_decode_ApplicationActionRequirement(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_replace_application_requirements_request_json(const char *wire, size_t length, onesay_app_contract_replace_application_requirements_request_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_replace_application_requirements_request_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 16384U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_44(&document, 0) && aw_decode_ReplaceApplicationRequirementsRequest(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_application_requirements_resource_json(const char *wire, size_t length, onesay_app_contract_application_requirements_resource_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_application_requirements_resource_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_50(&document, 0) && aw_decode_ApplicationRequirementsResource(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_capability_assessment_entry_json(const char *wire, size_t length, onesay_app_contract_capability_assessment_entry_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_capability_assessment_entry_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_52(&document, 0) && aw_decode_CapabilityAssessmentEntry(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_application_compatibility_resource_json(const char *wire, size_t length, onesay_app_contract_application_compatibility_resource_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_application_compatibility_resource_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_74(&document, 0) && aw_decode_ApplicationCompatibilityResource(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_grant_revision_binding_json(const char *wire, size_t length, onesay_app_contract_grant_revision_binding_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_grant_revision_binding_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_97(&document, 0) && aw_decode_GrantRevisionBinding(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_application_device_grant_targets_json(const char *wire, size_t length, onesay_app_contract_application_device_grant_targets_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_application_device_grant_targets_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_99(&document, 0) && aw_decode_ApplicationDeviceGrantTargets(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_create_app_session_request_json(const char *wire, size_t length, onesay_app_contract_create_app_session_request_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_create_app_session_request_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 16384U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_100(&document, 0) && aw_decode_CreateAppSessionRequest(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_app_session_resource_json(const char *wire, size_t length, onesay_app_contract_app_session_resource_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_app_session_resource_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_107(&document, 0) && aw_decode_AppSessionResource(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_app_session_admission_resource_json(const char *wire, size_t length, onesay_app_contract_app_session_admission_resource_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_app_session_admission_resource_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_127(&document, 0) && aw_decode_AppSessionAdmissionResource(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_close_app_session_request_json(const char *wire, size_t length, onesay_app_contract_close_app_session_request_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_close_app_session_request_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 16384U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_138(&document, 0) && aw_decode_CloseAppSessionRequest(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_revoke_app_session_request_json(const char *wire, size_t length, onesay_app_contract_revoke_app_session_request_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_revoke_app_session_request_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 16384U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_138(&document, 0) && aw_decode_RevokeAppSessionRequest(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_app_session_action_availability_json(const char *wire, size_t length, onesay_app_contract_app_session_action_availability_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_app_session_action_availability_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_139(&document, 0) && aw_decode_AppSessionActionAvailability(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_app_session_capabilities_resource_json(const char *wire, size_t length, onesay_app_contract_app_session_capabilities_resource_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_app_session_capabilities_resource_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_159(&document, 0) && aw_decode_AppSessionCapabilitiesResource(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_device_capability_envelope_json(const char *wire, size_t length, onesay_app_contract_device_capability_envelope_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_device_capability_envelope_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_164(&document, 0) && aw_decode_DeviceCapabilityEnvelope(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_application_requirements_envelope_json(const char *wire, size_t length, onesay_app_contract_application_requirements_envelope_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_application_requirements_envelope_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_166(&document, 0) && aw_decode_ApplicationRequirementsEnvelope(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_application_compatibility_envelope_json(const char *wire, size_t length, onesay_app_contract_application_compatibility_envelope_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_application_compatibility_envelope_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_168(&document, 0) && aw_decode_ApplicationCompatibilityEnvelope(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_app_session_envelope_json(const char *wire, size_t length, onesay_app_contract_app_session_envelope_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_app_session_envelope_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_169(&document, 0) && aw_decode_AppSessionEnvelope(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_app_session_admission_envelope_json(const char *wire, size_t length, onesay_app_contract_app_session_admission_envelope_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_app_session_admission_envelope_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_170(&document, 0) && aw_decode_AppSessionAdmissionEnvelope(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_app_session_capabilities_envelope_json(const char *wire, size_t length, onesay_app_contract_app_session_capabilities_envelope_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_app_session_capabilities_envelope_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_172(&document, 0) && aw_decode_AppSessionCapabilitiesEnvelope(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_get_application_requirements_input_json(const char *wire, size_t length, onesay_app_contract_get_application_requirements_input_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_get_application_requirements_input_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 16384U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_174(&document, 0) && aw_decode_GetApplicationRequirementsInput(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_replace_application_requirements_input_json(const char *wire, size_t length, onesay_app_contract_replace_application_requirements_input_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_replace_application_requirements_input_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 16384U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_175(&document, 0) && aw_decode_ReplaceApplicationRequirementsInput(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_evaluate_application_compatibility_input_json(const char *wire, size_t length, onesay_app_contract_evaluate_application_compatibility_input_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_evaluate_application_compatibility_input_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 16384U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_176(&document, 0) && aw_decode_EvaluateApplicationCompatibilityInput(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_app_session_selector_json(const char *wire, size_t length, onesay_app_contract_app_session_selector_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_app_session_selector_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 16384U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_177(&document, 0) && aw_decode_AppSessionSelector(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_parse_app_session_audit_reference_json(const char *wire, size_t length, onesay_app_contract_app_session_audit_reference_t *out, size_t capacity) {
    onesay_json_document_t document;
    jsmntok_t tokens[ONESAY_JSON_TOKEN_LIMIT];
    onesay_app_contract_app_session_audit_reference_t candidate;
    bool valid = false;
    memset(&candidate, 0, sizeof(candidate));
    if (out != NULL && capacity >= sizeof(*out) && aw_document(wire, length, 32768U, &document, tokens, ONESAY_JSON_TOKEN_LIMIT) && aw_validate_178(&document, 0) && aw_decode_AppSessionAuditReference(&document, 0, &candidate)) valid = true;
    if (out != NULL) { if (valid) memcpy(out, &candidate, sizeof(candidate)); else memset(out, 0, capacity < sizeof(*out) ? capacity : sizeof(*out)); }
    onesay_json_secure_zero(&candidate, sizeof(candidate));
    return valid;
}
bool onesay_app_contract_validate_session_snapshot_transition_json(const char *previous_wire, size_t previous_length, const char *next_wire, size_t next_length, const char *observed_at, size_t observed_length) {
    onesay_app_contract_app_session_resource_t previous, next;
    char observed[31];
    bool permitted = false;
    if (observed_at == NULL || observed_length < 20U || observed_length > 30U || memchr(observed_at, '\0', observed_length) != NULL) return false;
    memcpy(observed, observed_at, observed_length); observed[observed_length] = '\0';
    if (!aw_timestamp(observed) || !onesay_app_contract_parse_app_session_resource_json(next_wire, next_length, &next, sizeof(next))) return false;
    if (!aw_time_relation(next.created_at, observed, 2U, 0U)) return false;
    if (strcmp(next.state, "active") == 0) { if (!aw_time_relation(observed, next.expires_at, 1U, 0U)) return false; }
    else if (!next.terminal_at.has_value || !aw_time_relation(next.terminal_at.value, observed, 2U, 0U)) return false;
    if (previous_wire == NULL) return previous_length == 0U;
    if (!onesay_app_contract_parse_app_session_resource_json(previous_wire, previous_length, &previous, sizeof(previous))) return false;
    if (strcmp(previous.state, next.state) == 0) permitted = true;
    if (strcmp(previous.state, "active") == 0 && strcmp(next.state, "closed") == 0) permitted = true;
    if (strcmp(previous.state, "active") == 0 && strcmp(next.state, "revoked") == 0) permitted = true;
    if (strcmp(previous.state, "active") == 0 && strcmp(next.state, "expired") == 0) permitted = true;
    if (!permitted) return false;
    if (memcmp(&previous.id, &next.id, sizeof(previous.id)) != 0) return false;
    if (memcmp(&previous.actor_principal_id, &next.actor_principal_id, sizeof(previous.actor_principal_id)) != 0) return false;
    if (memcmp(&previous.application_id, &next.application_id, sizeof(previous.application_id)) != 0) return false;
    if (memcmp(&previous.device_id, &next.device_id, sizeof(previous.device_id)) != 0) return false;
    if (memcmp(&previous.project_id, &next.project_id, sizeof(previous.project_id)) != 0) return false;
    if (memcmp(&previous.environment_id, &next.environment_id, sizeof(previous.environment_id)) != 0) return false;
    if (memcmp(&previous.requirement_revision, &next.requirement_revision, sizeof(previous.requirement_revision)) != 0) return false;
    if (memcmp(&previous.report_revision_at_admission, &next.report_revision_at_admission, sizeof(previous.report_revision_at_admission)) != 0) return false;
    if (memcmp(&previous.registry_digest, &next.registry_digest, sizeof(previous.registry_digest)) != 0) return false;
    if (previous.authorizing_grants.count != next.authorizing_grants.count) { return false; } { size_t a, b; for (a = 0U; a < previous.authorizing_grants.count; a++) { bool matched = false; for (b = 0U; b < next.authorizing_grants.count; b++) if (strcmp(previous.authorizing_grants.items[a].grant_id, next.authorizing_grants.items[b].grant_id) == 0 && strcmp(previous.authorizing_grants.items[a].revision.decimal, next.authorizing_grants.items[b].revision.decimal) == 0) matched = true; if (!matched) return false; } }
    if (memcmp(&previous.delegation_chain, &next.delegation_chain, sizeof(previous.delegation_chain)) != 0) return false;
    if (!aw_time_relation(previous.created_at, next.created_at, 0U, 0U)) return false;
    if (!aw_time_relation(previous.expires_at, next.expires_at, previous.device_id.has_value ? 2U : 0U, 0U)) return false;
    if (memcmp(&previous.client_registration_revision, &next.client_registration_revision, sizeof(previous.client_registration_revision)) != 0) return false;
    if (strcmp(previous.state, "closed") == 0 || strcmp(previous.state, "revoked") == 0 || strcmp(previous.state, "expired") == 0) {
        if (!previous.terminal_at.has_value || !next.terminal_at.has_value || !aw_time_relation(previous.terminal_at.value, next.terminal_at.value, 0U, 0U)) return false;
    }
    return true;
}
