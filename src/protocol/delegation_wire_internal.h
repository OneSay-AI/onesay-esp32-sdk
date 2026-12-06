/* Generated from canonical Delegation specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_INTERNAL_DELEGATION_WIRE_H
#define ONESAY_INTERNAL_DELEGATION_WIRE_H
#include "onesay_delegation_contract.h"
#ifdef __cplusplus
#include <new>
#endif
#ifndef ONESAY_JSON_TOKEN_LIMIT
#define ONESAY_JSON_TOKEN_LIMIT ONESAY_DELEGATION_JSON_TOKEN_CAPACITY
#endif
#ifndef ONESAY_JSON_DEPTH_LIMIT
#define ONESAY_JSON_DEPTH_LIMIT ONESAY_DELEGATION_JSON_DEPTH_LIMIT
#endif
#ifndef AW_STRING_CAPACITY
#define AW_STRING_CAPACITY 4097U
#elif AW_STRING_CAPACITY < 4097U
#error Shared wire string storage is too small for Delegation values
#endif
#include "contract_json.h"
static inline bool dw_validate_0(const onesay_json_document_t *d, int i);
static inline bool dw_validate_1(const onesay_json_document_t *d, int i);
static inline bool dw_validate_2(const onesay_json_document_t *d, int i);
static inline bool dw_validate_3(const onesay_json_document_t *d, int i);
static inline bool dw_validate_4(const onesay_json_document_t *d, int i);
static inline bool dw_validate_5(const onesay_json_document_t *d, int i);
static inline bool dw_validate_6(const onesay_json_document_t *d, int i);
static inline bool dw_validate_7(const onesay_json_document_t *d, int i);
static inline bool dw_validate_8(const onesay_json_document_t *d, int i);
static inline bool dw_validate_9(const onesay_json_document_t *d, int i);
static inline bool dw_validate_10(const onesay_json_document_t *d, int i);
static inline bool dw_validate_11(const onesay_json_document_t *d, int i);
static inline bool dw_validate_12(const onesay_json_document_t *d, int i);
static inline bool dw_validate_13(const onesay_json_document_t *d, int i);
static inline bool dw_validate_14(const onesay_json_document_t *d, int i);
static inline bool dw_validate_15(const onesay_json_document_t *d, int i);
static inline bool dw_validate_16(const onesay_json_document_t *d, int i);
static inline bool dw_validate_17(const onesay_json_document_t *d, int i);
static inline bool dw_validate_18(const onesay_json_document_t *d, int i);
static inline bool dw_validate_19(const onesay_json_document_t *d, int i);
static inline bool dw_validate_20(const onesay_json_document_t *d, int i);
static inline bool dw_validate_21(const onesay_json_document_t *d, int i);
static inline bool dw_validate_22(const onesay_json_document_t *d, int i);
static inline bool dw_validate_23(const onesay_json_document_t *d, int i);
static inline bool dw_validate_24(const onesay_json_document_t *d, int i);
static inline bool dw_validate_25(const onesay_json_document_t *d, int i);
static inline bool dw_validate_26(const onesay_json_document_t *d, int i);
static inline bool dw_validate_27(const onesay_json_document_t *d, int i);
static inline bool dw_validate_28(const onesay_json_document_t *d, int i);
static inline bool dw_validate_29(const onesay_json_document_t *d, int i);
static inline bool dw_validate_30(const onesay_json_document_t *d, int i);
static inline bool dw_validate_31(const onesay_json_document_t *d, int i);
static inline bool dw_validate_32(const onesay_json_document_t *d, int i);
static inline bool dw_validate_33(const onesay_json_document_t *d, int i);
static inline bool dw_validate_34(const onesay_json_document_t *d, int i);
static inline bool dw_validate_35(const onesay_json_document_t *d, int i);
static inline bool dw_validate_36(const onesay_json_document_t *d, int i);
static inline bool dw_validate_37(const onesay_json_document_t *d, int i);
static inline bool dw_validate_38(const onesay_json_document_t *d, int i);
static inline bool dw_validate_39(const onesay_json_document_t *d, int i);
static inline bool dw_validate_40(const onesay_json_document_t *d, int i);
static inline bool dw_validate_41(const onesay_json_document_t *d, int i);
static inline bool dw_validate_42(const onesay_json_document_t *d, int i);
static inline bool dw_validate_43(const onesay_json_document_t *d, int i);
static inline bool dw_validate_44(const onesay_json_document_t *d, int i);
static inline bool dw_validate_45(const onesay_json_document_t *d, int i);
static inline bool dw_validate_46(const onesay_json_document_t *d, int i);
static inline bool dw_validate_47(const onesay_json_document_t *d, int i);
static inline bool dw_validate_48(const onesay_json_document_t *d, int i);
static inline bool dw_validate_49(const onesay_json_document_t *d, int i);
static inline bool dw_validate_50(const onesay_json_document_t *d, int i);
static inline bool dw_validate_51(const onesay_json_document_t *d, int i);
static inline bool dw_validate_52(const onesay_json_document_t *d, int i);
static inline bool dw_validate_53(const onesay_json_document_t *d, int i);
static inline bool dw_validate_54(const onesay_json_document_t *d, int i);
static inline bool dw_validate_55(const onesay_json_document_t *d, int i);
static inline bool dw_validate_56(const onesay_json_document_t *d, int i);
static inline bool dw_validate_57(const onesay_json_document_t *d, int i);
static inline bool dw_validate_58(const onesay_json_document_t *d, int i);
static inline bool dw_validate_59(const onesay_json_document_t *d, int i);
static inline bool dw_validate_60(const onesay_json_document_t *d, int i);
static inline bool dw_validate_61(const onesay_json_document_t *d, int i);
static inline bool dw_validate_62(const onesay_json_document_t *d, int i);
static inline bool dw_validate_63(const onesay_json_document_t *d, int i);
static inline bool dw_validate_64(const onesay_json_document_t *d, int i);
static inline bool dw_validate_65(const onesay_json_document_t *d, int i);
static inline bool dw_validate_66(const onesay_json_document_t *d, int i);
static inline bool dw_validate_67(const onesay_json_document_t *d, int i);
static inline bool dw_validate_68(const onesay_json_document_t *d, int i);
static inline bool dw_validate_69(const onesay_json_document_t *d, int i);
static inline bool dw_validate_70(const onesay_json_document_t *d, int i);
static inline bool dw_validate_71(const onesay_json_document_t *d, int i);
static inline bool dw_validate_72(const onesay_json_document_t *d, int i);
static inline bool dw_validate_73(const onesay_json_document_t *d, int i);
static inline bool dw_validate_74(const onesay_json_document_t *d, int i);
static inline bool dw_validate_75(const onesay_json_document_t *d, int i);
static inline bool dw_validate_76(const onesay_json_document_t *d, int i);
static inline bool dw_validate_77(const onesay_json_document_t *d, int i);
static inline bool dw_validate_78(const onesay_json_document_t *d, int i);
static inline bool dw_validate_79(const onesay_json_document_t *d, int i);
static inline bool dw_validate_80(const onesay_json_document_t *d, int i);
static inline bool dw_validate_81(const onesay_json_document_t *d, int i);
static inline bool dw_validate_82(const onesay_json_document_t *d, int i);
static inline bool dw_validate_83(const onesay_json_document_t *d, int i);
static inline bool dw_validate_84(const onesay_json_document_t *d, int i);
static inline bool dw_validate_85(const onesay_json_document_t *d, int i);
static inline bool dw_validate_86(const onesay_json_document_t *d, int i);
static inline bool dw_validate_87(const onesay_json_document_t *d, int i);
static inline bool dw_validate_88(const onesay_json_document_t *d, int i);
static inline bool dw_validate_89(const onesay_json_document_t *d, int i);
static inline bool dw_validate_90(const onesay_json_document_t *d, int i);
static inline bool dw_validate_91(const onesay_json_document_t *d, int i);
static inline bool dw_validate_92(const onesay_json_document_t *d, int i);
static inline bool dw_validate_93(const onesay_json_document_t *d, int i);
static inline bool dw_validate_94(const onesay_json_document_t *d, int i);
static inline bool dw_validate_95(const onesay_json_document_t *d, int i);
static inline bool dw_validate_96(const onesay_json_document_t *d, int i);
static inline bool dw_validate_97(const onesay_json_document_t *d, int i);
static inline bool dw_validate_98(const onesay_json_document_t *d, int i);
static inline bool dw_validate_99(const onesay_json_document_t *d, int i);
static inline bool dw_validate_100(const onesay_json_document_t *d, int i);
static inline bool dw_validate_101(const onesay_json_document_t *d, int i);
static inline bool dw_validate_102(const onesay_json_document_t *d, int i);
static inline bool dw_validate_103(const onesay_json_document_t *d, int i);
static inline bool dw_validate_104(const onesay_json_document_t *d, int i);
static inline bool dw_validate_105(const onesay_json_document_t *d, int i);
static inline bool dw_validate_106(const onesay_json_document_t *d, int i);
static inline bool dw_validate_107(const onesay_json_document_t *d, int i);
static inline bool dw_validate_108(const onesay_json_document_t *d, int i);
static inline bool dw_validate_109(const onesay_json_document_t *d, int i);
static inline bool dw_validate_110(const onesay_json_document_t *d, int i);
static inline bool dw_validate_111(const onesay_json_document_t *d, int i);
static inline bool dw_validate_112(const onesay_json_document_t *d, int i);
static inline bool dw_validate_113(const onesay_json_document_t *d, int i);
static inline bool dw_validate_114(const onesay_json_document_t *d, int i);
static inline bool dw_validate_115(const onesay_json_document_t *d, int i);
static inline bool dw_validate_116(const onesay_json_document_t *d, int i);
static inline bool dw_validate_117(const onesay_json_document_t *d, int i);
static inline bool dw_validate_118(const onesay_json_document_t *d, int i);
static inline bool dw_validate_119(const onesay_json_document_t *d, int i);
static inline bool dw_validate_120(const onesay_json_document_t *d, int i);
static inline bool dw_validate_121(const onesay_json_document_t *d, int i);
static inline bool dw_validate_122(const onesay_json_document_t *d, int i);
static inline bool dw_validate_123(const onesay_json_document_t *d, int i);
static inline bool dw_validate_124(const onesay_json_document_t *d, int i);
static inline bool dw_validate_125(const onesay_json_document_t *d, int i);
static inline bool dw_validate_126(const onesay_json_document_t *d, int i);
static inline bool dw_validate_127(const onesay_json_document_t *d, int i);
static inline bool dw_validate_128(const onesay_json_document_t *d, int i);
static inline bool dw_validate_129(const onesay_json_document_t *d, int i);
static inline bool dw_validate_130(const onesay_json_document_t *d, int i);
static inline bool dw_validate_131(const onesay_json_document_t *d, int i);
static inline bool dw_validate_132(const onesay_json_document_t *d, int i);
static inline bool dw_validate_133(const onesay_json_document_t *d, int i);
static inline bool dw_validate_134(const onesay_json_document_t *d, int i);
static inline bool dw_validate_135(const onesay_json_document_t *d, int i);
static inline bool dw_validate_136(const onesay_json_document_t *d, int i);
static inline bool dw_validate_137(const onesay_json_document_t *d, int i);
static inline bool dw_validate_138(const onesay_json_document_t *d, int i);
static inline bool dw_validate_139(const onesay_json_document_t *d, int i);
static inline bool dw_validate_140(const onesay_json_document_t *d, int i);
static inline bool dw_validate_141(const onesay_json_document_t *d, int i);
static inline bool dw_validate_142(const onesay_json_document_t *d, int i);
static inline bool dw_validate_143(const onesay_json_document_t *d, int i);
static inline bool dw_validate_144(const onesay_json_document_t *d, int i);
static inline bool dw_validate_145(const onesay_json_document_t *d, int i);
static inline bool dw_validate_146(const onesay_json_document_t *d, int i);
static inline bool dw_validate_147(const onesay_json_document_t *d, int i);
static inline bool dw_validate_148(const onesay_json_document_t *d, int i);
static inline bool dw_validate_149(const onesay_json_document_t *d, int i);
static inline bool dw_validate_150(const onesay_json_document_t *d, int i);
static inline bool dw_validate_151(const onesay_json_document_t *d, int i);
static inline bool dw_validate_152(const onesay_json_document_t *d, int i);
static inline bool dw_validate_153(const onesay_json_document_t *d, int i);
static inline bool dw_validate_154(const onesay_json_document_t *d, int i);
static inline bool dw_validate_155(const onesay_json_document_t *d, int i);
static inline bool dw_validate_156(const onesay_json_document_t *d, int i);
static inline bool dw_validate_157(const onesay_json_document_t *d, int i);
static inline bool dw_validate_158(const onesay_json_document_t *d, int i);
static inline bool dw_validate_159(const onesay_json_document_t *d, int i);
static inline bool dw_validate_160(const onesay_json_document_t *d, int i);
static inline bool dw_validate_161(const onesay_json_document_t *d, int i);
static inline bool dw_validate_162(const onesay_json_document_t *d, int i);
static inline bool dw_validate_163(const onesay_json_document_t *d, int i);
static inline bool dw_validate_164(const onesay_json_document_t *d, int i);
static inline bool dw_validate_165(const onesay_json_document_t *d, int i);
static inline bool dw_validate_166(const onesay_json_document_t *d, int i);
static inline bool dw_validate_167(const onesay_json_document_t *d, int i);
static inline bool dw_validate_168(const onesay_json_document_t *d, int i);
static inline bool dw_validate_169(const onesay_json_document_t *d, int i);
static inline bool dw_validate_170(const onesay_json_document_t *d, int i);
static inline bool dw_validate_171(const onesay_json_document_t *d, int i);
static inline bool dw_validate_172(const onesay_json_document_t *d, int i);
static inline bool dw_validate_173(const onesay_json_document_t *d, int i);
static inline bool dw_validate_174(const onesay_json_document_t *d, int i);
static inline bool dw_validate_175(const onesay_json_document_t *d, int i);
static inline bool dw_validate_176(const onesay_json_document_t *d, int i);
static inline bool dw_validate_177(const onesay_json_document_t *d, int i);
static inline bool dw_validate_178(const onesay_json_document_t *d, int i);
static inline bool dw_validate_179(const onesay_json_document_t *d, int i);
static inline bool dw_validate_180(const onesay_json_document_t *d, int i);
static inline bool dw_validate_181(const onesay_json_document_t *d, int i);
static inline bool dw_validate_182(const onesay_json_document_t *d, int i);
static inline bool dw_validate_183(const onesay_json_document_t *d, int i);
static inline bool dw_validate_184(const onesay_json_document_t *d, int i);
static inline bool dw_validate_185(const onesay_json_document_t *d, int i);
static inline bool dw_validate_186(const onesay_json_document_t *d, int i);
static inline bool dw_validate_187(const onesay_json_document_t *d, int i);
static inline bool dw_validate_188(const onesay_json_document_t *d, int i);
static inline bool dw_validate_189(const onesay_json_document_t *d, int i);
static inline bool dw_validate_190(const onesay_json_document_t *d, int i);
static inline bool dw_validate_191(const onesay_json_document_t *d, int i);
static inline bool dw_validate_192(const onesay_json_document_t *d, int i);
static inline bool dw_validate_193(const onesay_json_document_t *d, int i);
static inline bool dw_validate_194(const onesay_json_document_t *d, int i);
static inline bool dw_validate_195(const onesay_json_document_t *d, int i);
static inline bool dw_validate_196(const onesay_json_document_t *d, int i);
static inline bool dw_validate_197(const onesay_json_document_t *d, int i);
static inline bool dw_validate_198(const onesay_json_document_t *d, int i);
static inline bool dw_validate_199(const onesay_json_document_t *d, int i);
static inline bool dw_validate_200(const onesay_json_document_t *d, int i);
static inline bool dw_validate_201(const onesay_json_document_t *d, int i);
static inline bool dw_validate_202(const onesay_json_document_t *d, int i);
static inline bool dw_validate_0(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "project_id", "environment_id", "name", "max_participants", "ttl_seconds", "metadata" }; if (!aw_fields(d, i, names, 6U)) return false;
    if (aw_field(d, i, "project_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    if (aw_field(d, i, "name") < 0) return false;
    if (aw_field(d, i, "max_participants") < 0) return false;
    { int field = aw_field(d, i, "project_id"); if (field == -2 || (field >= 0 && !dw_validate_1(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !dw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "name"); if (field == -2 || (field >= 0 && !dw_validate_3(d, field))) return false; }
    { int field = aw_field(d, i, "max_participants"); if (field == -2 || (field >= 0 && !dw_validate_4(d, field))) return false; }
    { int field = aw_field(d, i, "ttl_seconds"); if (field == -2 || (field >= 0 && !dw_validate_5(d, field))) return false; }
    { int field = aw_field(d, i, "metadata"); if (field == -2 || (field >= 0 && !dw_validate_6(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_1(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "prj_")) return false;
    }
    return true;
}
static inline bool dw_validate_2(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 31U) return false;
    if (length > 31U) return false;
    if (!onesay_json_valid_resource_id(text, "penv_")) return false;
    }
    return true;
}
static inline bool dw_validate_3(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 1U) return false;
    if (length > 200U) return false;
    }
    return true;
}
static inline bool dw_validate_4(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_PRIMITIVE) return false;
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value > INT64_MAX) return false; }
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value < 1U || value > 100U) return false; }
    return true;
}
static inline bool dw_validate_5(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_PRIMITIVE) return false;
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value > INT64_MAX) return false; }
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value < 60U || value > 86400U) return false; }
    return true;
}
static inline bool dw_validate_6(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    { size_t count = 0U; int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { char name[AW_STRING_CAPACITY]; if (d->tokens[cursor].parent != i) continue; count++; if (!aw_string(d, cursor, name, sizeof(name)) || aw_field(d, i, name) < 0) return false;
    if (!dw_validate_7(d, cursor)) return false;
    if ((true) && !dw_validate_8(d, cursor + 1)) return false;
    }
    if (count > 32U) return false;
    (void)count; }
    }
    return true;
}
static inline bool dw_validate_7(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 1U) return false;
    if (length > 64U) return false;
    }
    return true;
}
static inline bool dw_validate_8(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length > 512U) return false;
    }
    return true;
}
static inline bool dw_validate_9(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "room_id" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "room_id") < 0) return false;
    { int field = aw_field(d, i, "room_id"); if (field == -2 || (field >= 0 && !dw_validate_10(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_10(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 31U) return false;
    if (length > 31U) return false;
    if (!onesay_json_valid_resource_id(text, "room_")) return false;
    }
    return true;
}
static inline bool dw_validate_11(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "kind", "source_id", "format", "client_signal_stream_id", "room_id", "participant_id" }; if (!aw_fields(d, i, names, 6U)) return false;
    if (aw_field(d, i, "kind") < 0) return false;
    if (aw_field(d, i, "source_id") < 0) return false;
    if (aw_field(d, i, "format") < 0) return false;
    if (aw_field(d, i, "client_signal_stream_id") < 0) return false;
    if (aw_field(d, i, "room_id") < 0) return false;
    if (aw_field(d, i, "participant_id") < 0) return false;
    { int field = aw_field(d, i, "kind"); if (field == -2 || (field >= 0 && !dw_validate_12(d, field))) return false; }
    { int field = aw_field(d, i, "source_id"); if (field == -2 || (field >= 0 && !dw_validate_13(d, field))) return false; }
    { int field = aw_field(d, i, "format"); if (field == -2 || (field >= 0 && !dw_validate_14(d, field))) return false; }
    { int field = aw_field(d, i, "client_signal_stream_id"); if (field == -2 || (field >= 0 && !dw_validate_18(d, field))) return false; }
    { int field = aw_field(d, i, "room_id"); if (field == -2 || (field >= 0 && !dw_validate_10(d, field))) return false; }
    { int field = aw_field(d, i, "participant_id"); if (field == -2 || (field >= 0 && !dw_validate_19(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_12(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "audio"))) return false;
    return true;
}
static inline bool dw_validate_13(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "src_")) return false;
    }
    return true;
}
static inline bool dw_validate_14(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "codec", "sample_rate", "channels" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "codec") < 0) return false;
    if (aw_field(d, i, "sample_rate") < 0) return false;
    if (aw_field(d, i, "channels") < 0) return false;
    { int field = aw_field(d, i, "codec"); if (field == -2 || (field >= 0 && !dw_validate_15(d, field))) return false; }
    { int field = aw_field(d, i, "sample_rate"); if (field == -2 || (field >= 0 && !dw_validate_16(d, field))) return false; }
    { int field = aw_field(d, i, "channels"); if (field == -2 || (field >= 0 && !dw_validate_17(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_15(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "pcm_s16le"))) return false;
    return true;
}
static inline bool dw_validate_16(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_PRIMITIVE) return false;
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value > INT64_MAX) return false; }
    uint64_t integer_value;
    if (!((onesay_json_parse_uint64(d, i, &integer_value) && integer_value == 16000U))) return false;
    return true;
}
static inline bool dw_validate_17(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_PRIMITIVE) return false;
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value > INT64_MAX) return false; }
    uint64_t integer_value;
    if (!((onesay_json_parse_uint64(d, i, &integer_value) && integer_value == 1U))) return false;
    return true;
}
static inline bool dw_validate_18(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 1U) return false;
    if (length > 128U) return false;
    }
    return true;
}
static inline bool dw_validate_19(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 31U) return false;
    if (length > 31U) return false;
    if (!onesay_json_valid_resource_id(text, "part_")) return false;
    }
    return true;
}
static inline bool dw_validate_20(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "task_id" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "task_id") < 0) return false;
    { int field = aw_field(d, i, "task_id"); if (field == -2 || (field >= 0 && !dw_validate_21(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_21(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 31U) return false;
    if (length > 31U) return false;
    if (!onesay_json_valid_resource_id(text, "task_")) return false;
    }
    return true;
}
static inline bool dw_validate_22(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_23(d, i)) return false;
    return true;
}
static inline bool dw_validate_23(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (!dw_validate_32(d, i)) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "application_id", "device_id", "environment_id", "expected_requirement_revision", "expected_report_revision", "registry_digest", "ttl_seconds" }; if (!aw_fields(d, i, names, 7U)) return false;
    if (aw_field(d, i, "application_id") < 0) return false;
    if (aw_field(d, i, "device_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    if (aw_field(d, i, "expected_requirement_revision") < 0) return false;
    if (aw_field(d, i, "expected_report_revision") < 0) return false;
    if (aw_field(d, i, "registry_digest") < 0) return false;
    if (aw_field(d, i, "ttl_seconds") < 0) return false;
    { int field = aw_field(d, i, "application_id"); if (field == -2 || (field >= 0 && !dw_validate_24(d, field))) return false; }
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !dw_validate_25(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !dw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "expected_requirement_revision"); if (field == -2 || (field >= 0 && !dw_validate_28(d, field))) return false; }
    { int field = aw_field(d, i, "expected_report_revision"); if (field == -2 || (field >= 0 && !dw_validate_28(d, field))) return false; }
    { int field = aw_field(d, i, "registry_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "ttl_seconds"); if (field == -2 || (field >= 0 && !dw_validate_31(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_24(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "app_")) return false;
    }
    return true;
}
static inline bool dw_validate_25(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(dw_validate_26(d, i) || dw_validate_27(d, i))) return false;
    return true;
}
static inline bool dw_validate_26(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "dev_")) return false;
    }
    return true;
}
static inline bool dw_validate_27(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_PRIMITIVE) return false;
    if (!aw_null(d, i)) return false;
    return true;
}
static inline bool dw_validate_28(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(dw_validate_29(d, i) || dw_validate_27(d, i))) return false;
    return true;
}
static inline bool dw_validate_29(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_36(d, i)) return false;
    return true;
}
static inline bool dw_validate_30(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 64U) return false;
    if (length > 64U) return false;
    if (!aw_digest(text)) return false;
    }
    return true;
}
static inline bool dw_validate_31(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_PRIMITIVE) return false;
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value > INT64_MAX) return false; }
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value < 1U || value > 1200U) return false; }
    return true;
}
static inline bool dw_validate_32(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (dw_validate_33(d, i)) { if (!dw_validate_34(d, i)) return false; } else { if (!dw_validate_35(d, i)) return false; }
    return true;
}
static inline bool dw_validate_33(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "device_id") < 0) return false;
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !dw_validate_27(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_34(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "device_id") < 0) return false;
    if (aw_field(d, i, "expected_requirement_revision") < 0) return false;
    if (aw_field(d, i, "expected_report_revision") < 0) return false;
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !dw_validate_27(d, field))) return false; }
    { int field = aw_field(d, i, "expected_requirement_revision"); if (field == -2 || (field >= 0 && !dw_validate_27(d, field))) return false; }
    { int field = aw_field(d, i, "expected_report_revision"); if (field == -2 || (field >= 0 && !dw_validate_27(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_35(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "device_id") < 0) return false;
    if (aw_field(d, i, "expected_requirement_revision") < 0) return false;
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !dw_validate_26(d, field))) return false; }
    { int field = aw_field(d, i, "expected_requirement_revision"); if (field == -2 || (field >= 0 && !dw_validate_29(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_36(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 1U) return false;
    if (length > 19U) return false;
    { onesay_authority_revision_t revision; if (!onesay_authority_revision_parse(text, strlen(text), &revision)) return false; }
    }
    return true;
}
static inline bool dw_validate_37(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_38(d, i)) return false;
    return true;
}
static inline bool dw_validate_38(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "app_session_id" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "app_session_id") < 0) return false;
    { int field = aw_field(d, i, "app_session_id"); if (field == -2 || (field >= 0 && !dw_validate_39(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_39(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 34U) return false;
    if (length > 34U) return false;
    if (!onesay_json_valid_resource_id(text, "appsess_")) return false;
    }
    return true;
}
static inline bool dw_validate_40(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (dw_validate_44(d, i)) { if (!dw_validate_45(d, i)) return false; }
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "room_id", "app_session_id", "media_encryption", "microphone_source_id", "agent" }; if (!aw_fields(d, i, names, 5U)) return false;
    if (aw_field(d, i, "room_id") < 0) return false;
    if (aw_field(d, i, "app_session_id") < 0) return false;
    { int field = aw_field(d, i, "room_id"); if (field == -2 || (field >= 0 && !dw_validate_10(d, field))) return false; }
    { int field = aw_field(d, i, "app_session_id"); if (field == -2 || (field >= 0 && !dw_validate_39(d, field))) return false; }
    { int field = aw_field(d, i, "media_encryption"); if (field == -2 || (field >= 0 && !dw_validate_41(d, field))) return false; }
    { int field = aw_field(d, i, "microphone_source_id"); if (field == -2 || (field >= 0 && !dw_validate_13(d, field))) return false; }
    { int field = aw_field(d, i, "agent"); if (field == -2 || (field >= 0 && !dw_validate_42(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_41(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "e2ee"))) return false;
    return true;
}
static inline bool dw_validate_42(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "mode" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "mode") < 0) return false;
    { int field = aw_field(d, i, "mode"); if (field == -2 || (field >= 0 && !dw_validate_43(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_43(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "realtime"))) return false;
    return true;
}
static inline bool dw_validate_44(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "agent") < 0) return false;
    }
    return true;
}
static inline bool dw_validate_45(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "microphone_source_id") < 0) return false;
    }
    return true;
}
static inline bool dw_validate_46(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "connection_id" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "connection_id") < 0) return false;
    { int field = aw_field(d, i, "connection_id"); if (field == -2 || (field >= 0 && !dw_validate_47(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_47(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 31U) return false;
    if (length > 31U) return false;
    if (!onesay_json_valid_resource_id(text, "conn_")) return false;
    }
    return true;
}
static inline bool dw_validate_48(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "room_id", "publication_id" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "room_id") < 0) return false;
    if (aw_field(d, i, "publication_id") < 0) return false;
    { int field = aw_field(d, i, "room_id"); if (field == -2 || (field >= 0 && !dw_validate_10(d, field))) return false; }
    { int field = aw_field(d, i, "publication_id"); if (field == -2 || (field >= 0 && !dw_validate_49(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_49(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "pub_")) return false;
    }
    return true;
}
static inline bool dw_validate_50(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "room_id", "agent_execution_id", "kind" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "room_id") < 0) return false;
    if (aw_field(d, i, "agent_execution_id") < 0) return false;
    if (aw_field(d, i, "kind") < 0) return false;
    { int field = aw_field(d, i, "room_id"); if (field == -2 || (field >= 0 && !dw_validate_10(d, field))) return false; }
    { int field = aw_field(d, i, "agent_execution_id"); if (field == -2 || (field >= 0 && !dw_validate_51(d, field))) return false; }
    { int field = aw_field(d, i, "kind"); if (field == -2 || (field >= 0 && !dw_validate_52(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_51(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 32U) return false;
    if (length > 32U) return false;
    if (!onesay_json_valid_resource_id(text, "aexec_")) return false;
    }
    return true;
}
static inline bool dw_validate_52(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "browser") || aw_string_is(d, i, "computer"))) return false;
    return true;
}
static inline bool dw_validate_53(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "room_id", "agent_sandbox_session_id" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "room_id") < 0) return false;
    if (aw_field(d, i, "agent_sandbox_session_id") < 0) return false;
    { int field = aw_field(d, i, "room_id"); if (field == -2 || (field >= 0 && !dw_validate_10(d, field))) return false; }
    { int field = aw_field(d, i, "agent_sandbox_session_id"); if (field == -2 || (field >= 0 && !dw_validate_54(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_54(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 31U) return false;
    if (length > 31U) return false;
    if (!onesay_json_valid_resource_id(text, "asbx_")) return false;
    }
    return true;
}
static inline bool dw_validate_55(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "room_id", "agent_sandbox_session_id", "proposal", "proposal_digest", "target_version" }; if (!aw_fields(d, i, names, 5U)) return false;
    if (aw_field(d, i, "room_id") < 0) return false;
    if (aw_field(d, i, "agent_sandbox_session_id") < 0) return false;
    if (aw_field(d, i, "proposal") < 0) return false;
    if (aw_field(d, i, "proposal_digest") < 0) return false;
    if (aw_field(d, i, "target_version") < 0) return false;
    { int field = aw_field(d, i, "room_id"); if (field == -2 || (field >= 0 && !dw_validate_10(d, field))) return false; }
    { int field = aw_field(d, i, "agent_sandbox_session_id"); if (field == -2 || (field >= 0 && !dw_validate_54(d, field))) return false; }
    { int field = aw_field(d, i, "proposal"); if (field == -2 || (field >= 0 && !dw_validate_56(d, field))) return false; }
    { int field = aw_field(d, i, "proposal_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "target_version"); if (field == -2 || (field >= 0 && !dw_validate_60(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_56(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "method", "origin", "path" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "method") < 0) return false;
    if (aw_field(d, i, "origin") < 0) return false;
    if (aw_field(d, i, "path") < 0) return false;
    { int field = aw_field(d, i, "method"); if (field == -2 || (field >= 0 && !dw_validate_57(d, field))) return false; }
    { int field = aw_field(d, i, "origin"); if (field == -2 || (field >= 0 && !dw_validate_58(d, field))) return false; }
    { int field = aw_field(d, i, "path"); if (field == -2 || (field >= 0 && !dw_validate_59(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_57(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "GET") || aw_string_is(d, i, "HEAD") || aw_string_is(d, i, "POST") || aw_string_is(d, i, "PUT") || aw_string_is(d, i, "PATCH") || aw_string_is(d, i, "DELETE"))) return false;
    return true;
}
static inline bool dw_validate_58(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 9U) return false;
    if (length > 261U) return false;
    { size_t position, bytes = strlen(text), host_end, colon = 0U; if (bytes < 9U || strncmp(text, "https://", 8U) != 0) return false; for (position = 8U; position < bytes; position++) { if (text[position] == ':') { colon = position; break; } } host_end = colon ? colon : bytes; if (host_end - 8U < 1U || host_end - 8U > 253U) return false; for (position = 8U; position < host_end; position++) { char c = text[position]; bool alnum = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); if (!alnum && ((c != '.' && c != '-') || position == 8U || position + 1U == host_end)) return false; } if (colon) { size_t digits = bytes - colon - 1U; if (digits < 1U || digits > 5U) return false; for (position = colon + 1U; position < bytes; position++) if (text[position] < '0' || text[position] > '9') return false; } }
    }
    return true;
}
static inline bool dw_validate_59(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 1U) return false;
    if (length > 2048U) return false;
    { size_t position, bytes = strlen(text); if (bytes < 1U || text[0] != '/') return false; for (position = 1U; position < bytes; position++) if ((unsigned char)text[position] < 0x21U || (unsigned char)text[position] > 0x7eU) return false; }
    }
    return true;
}
static inline bool dw_validate_60(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(dw_validate_61(d, i) || dw_validate_27(d, i))) return false;
    return true;
}
static inline bool dw_validate_61(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 1U) return false;
    if (length > 512U) return false;
    { size_t position, bytes = strlen(text); if (bytes < 1U) return false; for (position = 0U; position < bytes; position++) if ((unsigned char)text[position] < 0x20U || (unsigned char)text[position] > 0x7eU) return false; }
    }
    return true;
}
static inline bool dw_validate_62(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(dw_validate_63(d, i) || dw_validate_68(d, i) || dw_validate_73(d, i) || dw_validate_78(d, i) || dw_validate_83(d, i) || dw_validate_89(d, i) || dw_validate_94(d, i) || dw_validate_97(d, i) || dw_validate_100(d, i) || dw_validate_105(d, i) || dw_validate_110(d, i) || dw_validate_113(d, i) || dw_validate_116(d, i))) return false;
    return true;
}
static inline bool dw_validate_63(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_64(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_65(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_67(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_64(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "room.create"))) return false;
    return true;
}
static inline bool dw_validate_65(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "type", "id" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "type") < 0) return false;
    if (aw_field(d, i, "id") < 0) return false;
    { int field = aw_field(d, i, "type"); if (field == -2 || (field >= 0 && !dw_validate_66(d, field))) return false; }
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !dw_validate_2(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_66(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "project_environment"))) return false;
    return true;
}
static inline bool dw_validate_67(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_0(d, i)) return false;
    return true;
}
static inline bool dw_validate_68(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_69(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_70(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_72(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_69(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "room.close"))) return false;
    return true;
}
static inline bool dw_validate_70(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "type", "id" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "type") < 0) return false;
    if (aw_field(d, i, "id") < 0) return false;
    { int field = aw_field(d, i, "type"); if (field == -2 || (field >= 0 && !dw_validate_71(d, field))) return false; }
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !dw_validate_10(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_71(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "room"))) return false;
    return true;
}
static inline bool dw_validate_72(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_9(d, i)) return false;
    return true;
}
static inline bool dw_validate_73(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_74(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_75(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_77(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_74(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "signal.open"))) return false;
    return true;
}
static inline bool dw_validate_75(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "type", "id" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "type") < 0) return false;
    if (aw_field(d, i, "id") < 0) return false;
    { int field = aw_field(d, i, "type"); if (field == -2 || (field >= 0 && !dw_validate_76(d, field))) return false; }
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !dw_validate_13(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_76(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "source"))) return false;
    return true;
}
static inline bool dw_validate_77(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_11(d, i)) return false;
    return true;
}
static inline bool dw_validate_78(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_79(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_80(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_82(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_79(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "task.cancel"))) return false;
    return true;
}
static inline bool dw_validate_80(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "type", "id" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "type") < 0) return false;
    if (aw_field(d, i, "id") < 0) return false;
    { int field = aw_field(d, i, "type"); if (field == -2 || (field >= 0 && !dw_validate_81(d, field))) return false; }
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !dw_validate_21(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_81(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "task"))) return false;
    return true;
}
static inline bool dw_validate_82(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_20(d, i)) return false;
    return true;
}
static inline bool dw_validate_83(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (!dw_validate_86(d, i)) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_84(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_65(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_85(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_84(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "app.session.create"))) return false;
    return true;
}
static inline bool dw_validate_85(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_22(d, i)) return false;
    return true;
}
static inline bool dw_validate_86(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_87(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_87(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (aw_field(d, i, "device_id") < 0) return false;
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !dw_validate_88(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_88(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    return true;
}
static inline bool dw_validate_89(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_90(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_91(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_93(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_90(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "app.session.close"))) return false;
    return true;
}
static inline bool dw_validate_91(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "type", "id" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "type") < 0) return false;
    if (aw_field(d, i, "id") < 0) return false;
    { int field = aw_field(d, i, "type"); if (field == -2 || (field >= 0 && !dw_validate_92(d, field))) return false; }
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !dw_validate_39(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_92(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "app_session"))) return false;
    return true;
}
static inline bool dw_validate_93(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_37(d, i)) return false;
    return true;
}
static inline bool dw_validate_94(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_95(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_91(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_96(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_95(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "app.session.revoke"))) return false;
    return true;
}
static inline bool dw_validate_96(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_37(d, i)) return false;
    return true;
}
static inline bool dw_validate_97(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_98(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_70(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_99(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_98(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "rtc.connection.create"))) return false;
    return true;
}
static inline bool dw_validate_99(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_40(d, i)) return false;
    return true;
}
static inline bool dw_validate_100(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_101(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_102(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_104(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_101(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "rtc.connection.revoke"))) return false;
    return true;
}
static inline bool dw_validate_102(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "type", "id" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "type") < 0) return false;
    if (aw_field(d, i, "id") < 0) return false;
    { int field = aw_field(d, i, "type"); if (field == -2 || (field >= 0 && !dw_validate_103(d, field))) return false; }
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !dw_validate_47(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_103(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "connection"))) return false;
    return true;
}
static inline bool dw_validate_104(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_46(d, i)) return false;
    return true;
}
static inline bool dw_validate_105(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_106(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_107(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_109(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_106(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "rtc.publication.end"))) return false;
    return true;
}
static inline bool dw_validate_107(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "type", "id" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "type") < 0) return false;
    if (aw_field(d, i, "id") < 0) return false;
    { int field = aw_field(d, i, "type"); if (field == -2 || (field >= 0 && !dw_validate_108(d, field))) return false; }
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !dw_validate_49(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_108(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "publication"))) return false;
    return true;
}
static inline bool dw_validate_109(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_48(d, i)) return false;
    return true;
}
static inline bool dw_validate_110(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_111(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_70(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_112(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_111(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "agent_sandbox.start"))) return false;
    return true;
}
static inline bool dw_validate_112(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_50(d, i)) return false;
    return true;
}
static inline bool dw_validate_113(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_114(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_70(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_115(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_114(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "agent_sandbox.stop"))) return false;
    return true;
}
static inline bool dw_validate_115(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_53(d, i)) return false;
    return true;
}
static inline bool dw_validate_116(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input" }; if (!aw_fields(d, i, names, 3U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_117(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_70(d, field))) return false; }
    { int field = aw_field(d, i, "action_input"); if (field == -2 || (field >= 0 && !dw_validate_118(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_117(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "agent_sandbox.action.approve"))) return false;
    return true;
}
static inline bool dw_validate_118(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_55(d, i)) return false;
    return true;
}
static inline bool dw_validate_119(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "organization_id", "project_id", "environment_id", "delegate_principal_id", "client_application_id", "purpose", "bindings", "ttl_seconds" }; if (!aw_fields(d, i, names, 8U)) return false;
    if (aw_field(d, i, "organization_id") < 0) return false;
    if (aw_field(d, i, "project_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    if (aw_field(d, i, "delegate_principal_id") < 0) return false;
    if (aw_field(d, i, "purpose") < 0) return false;
    if (aw_field(d, i, "bindings") < 0) return false;
    if (aw_field(d, i, "ttl_seconds") < 0) return false;
    { int field = aw_field(d, i, "organization_id"); if (field == -2 || (field >= 0 && !dw_validate_120(d, field))) return false; }
    { int field = aw_field(d, i, "project_id"); if (field == -2 || (field >= 0 && !dw_validate_1(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !dw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "delegate_principal_id"); if (field == -2 || (field >= 0 && !dw_validate_121(d, field))) return false; }
    { int field = aw_field(d, i, "client_application_id"); if (field == -2 || (field >= 0 && !dw_validate_24(d, field))) return false; }
    { int field = aw_field(d, i, "purpose"); if (field == -2 || (field >= 0 && !dw_validate_123(d, field))) return false; }
    { int field = aw_field(d, i, "bindings"); if (field == -2 || (field >= 0 && !dw_validate_124(d, field))) return false; }
    { int field = aw_field(d, i, "ttl_seconds"); if (field == -2 || (field >= 0 && !dw_validate_126(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_120(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "org_")) return false;
    }
    return true;
}
static inline bool dw_validate_121(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(dw_validate_26(d, i) || dw_validate_122(d, i))) return false;
    return true;
}
static inline bool dw_validate_122(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "svc_")) return false;
    }
    return true;
}
static inline bool dw_validate_123(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "m1.canonical_action_execution"))) return false;
    return true;
}
static inline bool dw_validate_124(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 16) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_125(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_125(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_62(d, i)) return false;
    return true;
}
static inline bool dw_validate_126(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_PRIMITIVE) return false;
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value > INT64_MAX) return false; }
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value < 1U || value > 900U) return false; }
    return true;
}
static inline bool dw_validate_127(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "organization_id", "project_id", "environment_id", "delegate_principal_id", "purpose" }; if (!aw_fields(d, i, names, 5U)) return false;
    if (aw_field(d, i, "organization_id") < 0) return false;
    if (aw_field(d, i, "project_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    if (aw_field(d, i, "delegate_principal_id") < 0) return false;
    if (aw_field(d, i, "purpose") < 0) return false;
    { int field = aw_field(d, i, "organization_id"); if (field == -2 || (field >= 0 && !dw_validate_120(d, field))) return false; }
    { int field = aw_field(d, i, "project_id"); if (field == -2 || (field >= 0 && !dw_validate_1(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !dw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "delegate_principal_id"); if (field == -2 || (field >= 0 && !dw_validate_26(d, field))) return false; }
    { int field = aw_field(d, i, "purpose"); if (field == -2 || (field >= 0 && !dw_validate_128(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_128(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "m1.canonical_action_execution"))) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length > 64U) return false;
    }
    return true;
}
static inline bool dw_validate_129(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    if (!aw_fields(d, i, NULL, 0U)) return false;
    }
    return true;
}
static inline bool dw_validate_130(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "operation_id", "idempotency_key_digest" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "operation_id") < 0) return false;
    if (aw_field(d, i, "idempotency_key_digest") < 0) return false;
    { int field = aw_field(d, i, "operation_id"); if (field == -2 || (field >= 0 && !dw_validate_131(d, field))) return false; }
    { int field = aw_field(d, i, "idempotency_key_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_131(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "createDelegation") || aw_string_is(d, i, "revokeDelegation") || aw_string_is(d, i, "createStandingDelegation") || aw_string_is(d, i, "revokeStandingDelegation") || aw_string_is(d, i, "publishVoiceWidget") || aw_string_is(d, i, "rest:createRoom") || aw_string_is(d, i, "rest:closeRoom") || aw_string_is(d, i, "rest:cancelTask") || aw_string_is(d, i, "rest:createAppSession") || aw_string_is(d, i, "rest:closeAppSession") || aw_string_is(d, i, "rest:revokeAppSession") || aw_string_is(d, i, "rest:createRTCConnection") || aw_string_is(d, i, "rest:revokeRTCConnection") || aw_string_is(d, i, "rest:endRTCPublication") || aw_string_is(d, i, "rest:createAgentSandboxSession") || aw_string_is(d, i, "rest:stopAgentSandboxSession") || aw_string_is(d, i, "rest:approveAgentSandboxAction") || aw_string_is(d, i, "realtime:signal.open") || aw_string_is(d, i, "realtime:task.cancel"))) return false;
    return true;
}
static inline bool dw_validate_132(const onesay_json_document_t *d, int i) {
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
static inline bool dw_validate_133(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(dw_validate_134(d, i) || dw_validate_137(d, i) || dw_validate_140(d, i) || dw_validate_143(d, i) || dw_validate_146(d, i) || dw_validate_149(d, i) || dw_validate_152(d, i) || dw_validate_155(d, i) || dw_validate_158(d, i) || dw_validate_159(d, i) || dw_validate_160(d, i) || dw_validate_163(d, i) || dw_validate_166(d, i))) return false;
    return true;
}
static inline bool dw_validate_134(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_64(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_65(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_135(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_135(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_136(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_136(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "room.create"))) return false;
    return true;
}
static inline bool dw_validate_137(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_69(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_70(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_138(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_138(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_139(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_139(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "room.close"))) return false;
    return true;
}
static inline bool dw_validate_140(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_74(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_75(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_141(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_141(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 2) return false;
    if (d->tokens[i].size > 2) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_142(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_142(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "livekit.publish:microphone") || aw_string_is(d, i, "source.use"))) return false;
    return true;
}
static inline bool dw_validate_143(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_79(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_80(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_144(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_144(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_145(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_145(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "task.cancel"))) return false;
    return true;
}
static inline bool dw_validate_146(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_84(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_65(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_147(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_147(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_148(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_148(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "app.session.create"))) return false;
    return true;
}
static inline bool dw_validate_149(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_90(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_91(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_150(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_150(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_151(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_151(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "app.session.close"))) return false;
    return true;
}
static inline bool dw_validate_152(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_95(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_91(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_153(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_153(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_154(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_154(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "app.session.revoke"))) return false;
    return true;
}
static inline bool dw_validate_155(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_98(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_70(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_156(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_156(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_157(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_157(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "livekit.room_join"))) return false;
    return true;
}
static inline bool dw_validate_158(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_101(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_102(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_156(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_159(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_106(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_107(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_156(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_160(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_111(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_70(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_161(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_161(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_162(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_162(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "agent_sandbox.start"))) return false;
    return true;
}
static inline bool dw_validate_163(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_114(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_70(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_164(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_164(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_165(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_165(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "agent_sandbox.stop"))) return false;
    return true;
}
static inline bool dw_validate_166(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "action_id", "resource", "action_input_digest", "required_grants" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "action_id") < 0) return false;
    if (aw_field(d, i, "resource") < 0) return false;
    if (aw_field(d, i, "action_input_digest") < 0) return false;
    if (aw_field(d, i, "required_grants") < 0) return false;
    { int field = aw_field(d, i, "action_id"); if (field == -2 || (field >= 0 && !dw_validate_117(d, field))) return false; }
    { int field = aw_field(d, i, "resource"); if (field == -2 || (field >= 0 && !dw_validate_70(d, field))) return false; }
    { int field = aw_field(d, i, "action_input_digest"); if (field == -2 || (field >= 0 && !dw_validate_30(d, field))) return false; }
    { int field = aw_field(d, i, "required_grants"); if (field == -2 || (field >= 0 && !dw_validate_167(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_167(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_168(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_168(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "agent_sandbox.action.approve"))) return false;
    return true;
}
static inline bool dw_validate_169(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "id", "organization_id", "project_id", "environment_id", "delegator_principal_id", "delegate_principal_id", "client_application_id", "purpose", "bindings", "consent_receipt_id", "state", "created_at", "expires_at", "revoked_at", "observed_at" }; if (!aw_fields(d, i, names, 15U)) return false;
    if (aw_field(d, i, "id") < 0) return false;
    if (aw_field(d, i, "organization_id") < 0) return false;
    if (aw_field(d, i, "project_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    if (aw_field(d, i, "delegator_principal_id") < 0) return false;
    if (aw_field(d, i, "delegate_principal_id") < 0) return false;
    if (aw_field(d, i, "client_application_id") < 0) return false;
    if (aw_field(d, i, "purpose") < 0) return false;
    if (aw_field(d, i, "bindings") < 0) return false;
    if (aw_field(d, i, "consent_receipt_id") < 0) return false;
    if (aw_field(d, i, "state") < 0) return false;
    if (aw_field(d, i, "created_at") < 0) return false;
    if (aw_field(d, i, "expires_at") < 0) return false;
    if (aw_field(d, i, "revoked_at") < 0) return false;
    if (aw_field(d, i, "observed_at") < 0) return false;
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !dw_validate_170(d, field))) return false; }
    { int field = aw_field(d, i, "organization_id"); if (field == -2 || (field >= 0 && !dw_validate_120(d, field))) return false; }
    { int field = aw_field(d, i, "project_id"); if (field == -2 || (field >= 0 && !dw_validate_1(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !dw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "delegator_principal_id"); if (field == -2 || (field >= 0 && !dw_validate_171(d, field))) return false; }
    { int field = aw_field(d, i, "delegate_principal_id"); if (field == -2 || (field >= 0 && !dw_validate_121(d, field))) return false; }
    { int field = aw_field(d, i, "client_application_id"); if (field == -2 || (field >= 0 && !dw_validate_172(d, field))) return false; }
    { int field = aw_field(d, i, "purpose"); if (field == -2 || (field >= 0 && !dw_validate_123(d, field))) return false; }
    { int field = aw_field(d, i, "bindings"); if (field == -2 || (field >= 0 && !dw_validate_173(d, field))) return false; }
    { int field = aw_field(d, i, "consent_receipt_id"); if (field == -2 || (field >= 0 && !dw_validate_175(d, field))) return false; }
    { int field = aw_field(d, i, "state"); if (field == -2 || (field >= 0 && !dw_validate_176(d, field))) return false; }
    { int field = aw_field(d, i, "created_at"); if (field == -2 || (field >= 0 && !dw_validate_177(d, field))) return false; }
    { int field = aw_field(d, i, "expires_at"); if (field == -2 || (field >= 0 && !dw_validate_177(d, field))) return false; }
    { int field = aw_field(d, i, "revoked_at"); if (field == -2 || (field >= 0 && !dw_validate_178(d, field))) return false; }
    { int field = aw_field(d, i, "observed_at"); if (field == -2 || (field >= 0 && !dw_validate_177(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_170(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "dlg_")) return false;
    }
    return true;
}
static inline bool dw_validate_171(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 30U) return false;
    if (length > 30U) return false;
    if (!onesay_json_valid_resource_id(text, "usr_")) return false;
    }
    return true;
}
static inline bool dw_validate_172(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(dw_validate_24(d, i) || dw_validate_27(d, i))) return false;
    return true;
}
static inline bool dw_validate_173(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size < 1) return false;
    if (d->tokens[i].size > 16) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_174(d, cursor)) return false;
    int previous; for (previous = i + 1; previous < cursor; previous++) if (d->tokens[previous].parent == i && aw_equal(d, previous, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_174(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_133(d, i)) return false;
    return true;
}
static inline bool dw_validate_175(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 34U) return false;
    if (length > 34U) return false;
    if (!onesay_json_valid_resource_id(text, "consent_")) return false;
    }
    return true;
}
static inline bool dw_validate_176(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "active") || aw_string_is(d, i, "expired") || aw_string_is(d, i, "revoked"))) return false;
    return true;
}
static inline bool dw_validate_177(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_132(d, i)) return false;
    return true;
}
static inline bool dw_validate_178(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(dw_validate_177(d, i) || dw_validate_27(d, i))) return false;
    return true;
}
static inline bool dw_validate_179(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "data" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "data") < 0) return false;
    { int field = aw_field(d, i, "data"); if (field == -2 || (field >= 0 && !dw_validate_180(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_180(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_169(d, i)) return false;
    return true;
}
static inline bool dw_validate_181(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "id", "organization_id", "project_id", "environment_id", "delegator_principal_id", "delegate_principal_id", "purpose", "kind", "consent_receipt_id", "state", "created_at", "revoked_at", "observed_at" }; if (!aw_fields(d, i, names, 13U)) return false;
    if (aw_field(d, i, "id") < 0) return false;
    if (aw_field(d, i, "organization_id") < 0) return false;
    if (aw_field(d, i, "project_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    if (aw_field(d, i, "delegator_principal_id") < 0) return false;
    if (aw_field(d, i, "delegate_principal_id") < 0) return false;
    if (aw_field(d, i, "purpose") < 0) return false;
    if (aw_field(d, i, "kind") < 0) return false;
    if (aw_field(d, i, "consent_receipt_id") < 0) return false;
    if (aw_field(d, i, "state") < 0) return false;
    if (aw_field(d, i, "created_at") < 0) return false;
    if (aw_field(d, i, "revoked_at") < 0) return false;
    if (aw_field(d, i, "observed_at") < 0) return false;
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !dw_validate_170(d, field))) return false; }
    { int field = aw_field(d, i, "organization_id"); if (field == -2 || (field >= 0 && !dw_validate_120(d, field))) return false; }
    { int field = aw_field(d, i, "project_id"); if (field == -2 || (field >= 0 && !dw_validate_1(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !dw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "delegator_principal_id"); if (field == -2 || (field >= 0 && !dw_validate_171(d, field))) return false; }
    { int field = aw_field(d, i, "delegate_principal_id"); if (field == -2 || (field >= 0 && !dw_validate_26(d, field))) return false; }
    { int field = aw_field(d, i, "purpose"); if (field == -2 || (field >= 0 && !dw_validate_128(d, field))) return false; }
    { int field = aw_field(d, i, "kind"); if (field == -2 || (field >= 0 && !dw_validate_182(d, field))) return false; }
    { int field = aw_field(d, i, "consent_receipt_id"); if (field == -2 || (field >= 0 && !dw_validate_175(d, field))) return false; }
    { int field = aw_field(d, i, "state"); if (field == -2 || (field >= 0 && !dw_validate_183(d, field))) return false; }
    { int field = aw_field(d, i, "created_at"); if (field == -2 || (field >= 0 && !dw_validate_132(d, field))) return false; }
    { int field = aw_field(d, i, "revoked_at"); if (field == -2 || (field >= 0 && !dw_validate_184(d, field))) return false; }
    { int field = aw_field(d, i, "observed_at"); if (field == -2 || (field >= 0 && !dw_validate_132(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_182(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "own_device_standing"))) return false;
    return true;
}
static inline bool dw_validate_183(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "active") || aw_string_is(d, i, "revoked"))) return false;
    return true;
}
static inline bool dw_validate_184(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(dw_validate_132(d, i) || dw_validate_27(d, i))) return false;
    return true;
}
static inline bool dw_validate_185(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "id", "organization_id", "project_id", "environment_id", "delegator_principal_id", "delegate_principal_id", "voice_widget_id", "purpose", "kind", "consent_receipt_id", "state", "created_at", "revoked_at", "observed_at" }; if (!aw_fields(d, i, names, 14U)) return false;
    if (aw_field(d, i, "id") < 0) return false;
    if (aw_field(d, i, "organization_id") < 0) return false;
    if (aw_field(d, i, "project_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    if (aw_field(d, i, "delegator_principal_id") < 0) return false;
    if (aw_field(d, i, "delegate_principal_id") < 0) return false;
    if (aw_field(d, i, "voice_widget_id") < 0) return false;
    if (aw_field(d, i, "purpose") < 0) return false;
    if (aw_field(d, i, "kind") < 0) return false;
    if (aw_field(d, i, "consent_receipt_id") < 0) return false;
    if (aw_field(d, i, "state") < 0) return false;
    if (aw_field(d, i, "created_at") < 0) return false;
    if (aw_field(d, i, "revoked_at") < 0) return false;
    if (aw_field(d, i, "observed_at") < 0) return false;
    { int field = aw_field(d, i, "id"); if (field == -2 || (field >= 0 && !dw_validate_170(d, field))) return false; }
    { int field = aw_field(d, i, "organization_id"); if (field == -2 || (field >= 0 && !dw_validate_120(d, field))) return false; }
    { int field = aw_field(d, i, "project_id"); if (field == -2 || (field >= 0 && !dw_validate_1(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !dw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "delegator_principal_id"); if (field == -2 || (field >= 0 && !dw_validate_171(d, field))) return false; }
    { int field = aw_field(d, i, "delegate_principal_id"); if (field == -2 || (field >= 0 && !dw_validate_122(d, field))) return false; }
    { int field = aw_field(d, i, "voice_widget_id"); if (field == -2 || (field >= 0 && !dw_validate_186(d, field))) return false; }
    { int field = aw_field(d, i, "purpose"); if (field == -2 || (field >= 0 && !dw_validate_128(d, field))) return false; }
    { int field = aw_field(d, i, "kind"); if (field == -2 || (field >= 0 && !dw_validate_187(d, field))) return false; }
    { int field = aw_field(d, i, "consent_receipt_id"); if (field == -2 || (field >= 0 && !dw_validate_175(d, field))) return false; }
    { int field = aw_field(d, i, "state"); if (field == -2 || (field >= 0 && !dw_validate_183(d, field))) return false; }
    { int field = aw_field(d, i, "created_at"); if (field == -2 || (field >= 0 && !dw_validate_132(d, field))) return false; }
    { int field = aw_field(d, i, "revoked_at"); if (field == -2 || (field >= 0 && !dw_validate_184(d, field))) return false; }
    { int field = aw_field(d, i, "observed_at"); if (field == -2 || (field >= 0 && !dw_validate_132(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_186(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length < 31U) return false;
    if (length > 31U) return false;
    if (!onesay_json_valid_resource_id(text, "vwgt_")) return false;
    }
    return true;
}
static inline bool dw_validate_187(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (!(aw_string_is(d, i, "own_widget_standing"))) return false;
    return true;
}
static inline bool dw_validate_188(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "data" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "data") < 0) return false;
    { int field = aw_field(d, i, "data"); if (field == -2 || (field >= 0 && !dw_validate_189(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_189(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_181(d, i)) return false;
    return true;
}
static inline bool dw_validate_190(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "device_id" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "device_id") < 0) return false;
    { int field = aw_field(d, i, "device_id"); if (field == -2 || (field >= 0 && !dw_validate_26(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_191(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "data" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "data") < 0) return false;
    { int field = aw_field(d, i, "data"); if (field == -2 || (field >= 0 && !dw_validate_192(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_192(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size > 1) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_189(d, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_193(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "project_id", "environment_id", "cursor", "limit" }; if (!aw_fields(d, i, names, 4U)) return false;
    if (aw_field(d, i, "project_id") < 0) return false;
    if (aw_field(d, i, "environment_id") < 0) return false;
    { int field = aw_field(d, i, "project_id"); if (field == -2 || (field >= 0 && !dw_validate_1(d, field))) return false; }
    { int field = aw_field(d, i, "environment_id"); if (field == -2 || (field >= 0 && !dw_validate_2(d, field))) return false; }
    { int field = aw_field(d, i, "cursor"); if (field == -2 || (field >= 0 && !dw_validate_194(d, field))) return false; }
    { int field = aw_field(d, i, "limit"); if (field == -2 || (field >= 0 && !dw_validate_195(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_194(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_STRING) return false;
    if (d->tokens[i].type == JSMN_STRING) { char text[AW_STRING_CAPACITY]; size_t length; if (!aw_string(d, i, text, sizeof(text))) return false; length = onesay_json_utf8_codepoint_count(text, strlen(text)); (void)length;
    if (length > 1024U) return false;
    }
    return true;
}
static inline bool dw_validate_195(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_PRIMITIVE) return false;
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value > INT64_MAX) return false; }
    { uint64_t value; if (!onesay_json_parse_uint64(d, i, &value) || value < 1U || value > 100U) return false; }
    return true;
}
static inline bool dw_validate_196(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "data", "next_cursor" }; if (!aw_fields(d, i, names, 2U)) return false;
    if (aw_field(d, i, "data") < 0) return false;
    if (aw_field(d, i, "next_cursor") < 0) return false;
    { int field = aw_field(d, i, "data"); if (field == -2 || (field >= 0 && !dw_validate_197(d, field))) return false; }
    { int field = aw_field(d, i, "next_cursor"); if (field == -2 || (field >= 0 && !dw_validate_198(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_197(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_ARRAY) return false;
    if (d->tokens[i].type == JSMN_ARRAY) {
    if (d->tokens[i].size > 100) return false;
    int cursor; for (cursor = i + 1; cursor < d->count; cursor++) { if (d->tokens[cursor].parent != i) continue;
    if (!dw_validate_180(d, cursor)) return false;
    }
    }
    return true;
}
static inline bool dw_validate_198(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(dw_validate_194(d, i) || dw_validate_27(d, i))) return false;
    return true;
}
static inline bool dw_validate_199(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (d->tokens[i].type != JSMN_OBJECT) return false;
    if (d->tokens[i].type == JSMN_OBJECT) {
    static const char *const names[] = { "delegation_id" }; if (!aw_fields(d, i, names, 1U)) return false;
    if (aw_field(d, i, "delegation_id") < 0) return false;
    { int field = aw_field(d, i, "delegation_id"); if (field == -2 || (field >= 0 && !dw_validate_170(d, field))) return false; }
    }
    return true;
}
static inline bool dw_validate_200(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!(dw_validate_201(d, i) || dw_validate_202(d, i))) return false;
    return true;
}
static inline bool dw_validate_201(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_199(d, i)) return false;
    return true;
}
static inline bool dw_validate_202(const onesay_json_document_t *d, int i) {
    (void)d; (void)i;
    if (!dw_validate_193(d, i)) return false;
    return true;
}
static inline bool dw_decode_ActionRoomCreateInput(const onesay_json_document_t *d, int i, onesay_action_room_create_input_t *out);
static inline bool dw_decode_ActionRoomCloseInput(const onesay_json_document_t *d, int i, onesay_action_room_close_input_t *out);
static inline bool dw_decode_ActionSignalOpenInput(const onesay_json_document_t *d, int i, onesay_action_signal_open_input_t *out);
static inline bool dw_decode_ActionTaskCancelInput(const onesay_json_document_t *d, int i, onesay_action_task_cancel_input_t *out);
static inline bool dw_decode_ActionAppSessionCreateInput(const onesay_json_document_t *d, int i, onesay_app_contract_create_app_session_request_t *out);
static inline bool dw_decode_CreateAppSessionRequest(const onesay_json_document_t *d, int i, onesay_app_contract_create_app_session_request_t *out);
static inline bool dw_decode_AuthorityRevision(const onesay_json_document_t *d, int i, onesay_app_contract_authority_revision_t *out);
static inline bool dw_decode_ActionAppSessionCloseInput(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_selector_t *out);
static inline bool dw_decode_AppSessionSelector(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_selector_t *out);
static inline bool dw_decode_ActionAppSessionRevokeInput(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_selector_t *out);
static inline bool dw_decode_ActionRtcConnectionCreateInput(const onesay_json_document_t *d, int i, onesay_action_rtc_connection_create_input_t *out);
static inline bool dw_decode_ActionRtcConnectionRevokeInput(const onesay_json_document_t *d, int i, onesay_action_rtc_connection_revoke_input_t *out);
static inline bool dw_decode_ActionRtcPublicationEndInput(const onesay_json_document_t *d, int i, onesay_action_rtc_publication_end_input_t *out);
static inline bool dw_decode_ActionAgent_sandboxStartInput(const onesay_json_document_t *d, int i, onesay_action_agent_sandbox_start_input_t *out);
static inline bool dw_decode_ActionAgent_sandboxStopInput(const onesay_json_document_t *d, int i, onesay_action_agent_sandbox_stop_input_t *out);
static inline bool dw_decode_ActionAgent_sandboxActionApproveInput(const onesay_json_document_t *d, int i, onesay_action_agent_sandbox_action_approve_input_t *out);
static inline bool dw_decode_DelegationBinding(const onesay_json_document_t *d, int i, onesay_delegation_binding_t *out);
static inline bool dw_decode_CreateDelegationRequest(const onesay_json_document_t *d, int i, onesay_delegation_create_delegation_request_t *out);
static inline bool dw_decode_CreateStandingDelegationRequest(const onesay_json_document_t *d, int i, onesay_delegation_create_standing_delegation_request_t *out);
static inline bool dw_decode_RevokeDelegationRequest(const onesay_json_document_t *d, int i, onesay_delegation_revoke_delegation_request_t *out);
static inline bool dw_decode_ConsentExecutionBinding(const onesay_json_document_t *d, int i, onesay_delegation_consent_execution_binding_t *out);
static inline bool dw_decode_DelegationTimestamp(const onesay_json_document_t *d, int i, onesay_delegation_timestamp_t *out);
static inline bool dw_decode_DelegationBindingSnapshot(const onesay_json_document_t *d, int i, onesay_delegation_binding_snapshot_t *out);
static inline bool dw_decode_DelegationResource(const onesay_json_document_t *d, int i, onesay_delegation_resource_t *out);
static inline bool dw_decode_DelegationResponse(const onesay_json_document_t *d, int i, onesay_delegation_response_t *out);
static inline bool dw_decode_StandingDelegationResource(const onesay_json_document_t *d, int i, onesay_delegation_standing_delegation_resource_t *out);
static inline bool dw_decode_WidgetStandingDelegationResource(const onesay_json_document_t *d, int i, onesay_delegation_widget_standing_delegation_resource_t *out);
static inline bool dw_decode_StandingDelegationResponse(const onesay_json_document_t *d, int i, onesay_delegation_standing_delegation_response_t *out);
static inline bool dw_decode_StandingDelegationDeviceSelector(const onesay_json_document_t *d, int i, onesay_delegation_standing_delegation_device_selector_t *out);
static inline bool dw_decode_StandingDelegationListResponse(const onesay_json_document_t *d, int i, onesay_delegation_standing_delegation_list_response_t *out);
static inline bool dw_decode_ListDelegationsQuery(const onesay_json_document_t *d, int i, onesay_delegation_list_delegations_query_t *out);
static inline bool dw_decode_DelegationListResponse(const onesay_json_document_t *d, int i, onesay_delegation_list_response_t *out);
static inline bool dw_decode_DelegationSelector(const onesay_json_document_t *d, int i, onesay_delegation_selector_t *out);
static inline bool dw_decode_DelegationReadInput(const onesay_json_document_t *d, int i, onesay_delegation_read_input_t *out);
static inline bool dw_decode_ActionRoomCreateInput(const onesay_json_document_t *d, int i, onesay_action_room_create_input_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_0(d, i)) return false;
 { int field_1 = aw_field(d, i, "project_id"); if (field_1 < 0) return false; if (!aw_string(d, field_1, ((*out)).project_id, sizeof(((*out)).project_id))) return false; }
{ int field_2 = aw_field(d, i, "environment_id"); if (field_2 < 0) return false; if (!aw_string(d, field_2, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_3 = aw_field(d, i, "name"); if (field_3 < 0) return false; if (!aw_string(d, field_3, ((*out)).name, sizeof(((*out)).name))) return false; }
{ int field_4 = aw_field(d, i, "max_participants"); if (field_4 < 0) return false; { uint64_t number; if (!onesay_json_parse_uint64(d, field_4, &number) || number > INT64_MAX) return false; ((*out)).max_participants = (int64_t)number; } }
{ int field_5 = aw_field(d, i, "ttl_seconds"); if (field_5 == -2) return false; if (field_5 >= 0) { ((*out)).ttl_seconds.has_value = true; { uint64_t number; if (!onesay_json_parse_uint64(d, field_5, &number) || number > INT64_MAX) return false; ((*out)).ttl_seconds.value = (int64_t)number; } } }
{ int field_6 = aw_field(d, i, "metadata"); if (field_6 == -2) return false; if (field_6 >= 0) { ((*out)).metadata.has_value = true; { int cursor_7; for (cursor_7 = field_6 + 1; cursor_7 < d->count; cursor_7++) { if (d->tokens[cursor_7].parent != field_6) continue; if ((((*out)).metadata.value).count >= 32U || !aw_string(d, cursor_7, (((*out)).metadata.value).entries[(((*out)).metadata.value).count].key, sizeof((((*out)).metadata.value).entries[(((*out)).metadata.value).count].key))) return false; if (!aw_string(d, cursor_7 + 1, (((*out)).metadata.value).entries[(((*out)).metadata.value).count].value, sizeof((((*out)).metadata.value).entries[(((*out)).metadata.value).count].value))) return false; (((*out)).metadata.value).count++; } } } }
 return true;
}
static inline bool dw_decode_ActionRoomCloseInput(const onesay_json_document_t *d, int i, onesay_action_room_close_input_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_9(d, i)) return false;
 { int field_8 = aw_field(d, i, "room_id"); if (field_8 < 0) return false; if (!aw_string(d, field_8, ((*out)).room_id, sizeof(((*out)).room_id))) return false; }
 return true;
}
static inline bool dw_decode_ActionSignalOpenInput(const onesay_json_document_t *d, int i, onesay_action_signal_open_input_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_11(d, i)) return false;
 { int field_9 = aw_field(d, i, "kind"); if (field_9 < 0) return false; if (!aw_string(d, field_9, ((*out)).kind, sizeof(((*out)).kind))) return false; }
{ int field_10 = aw_field(d, i, "source_id"); if (field_10 < 0) return false; if (!aw_string(d, field_10, ((*out)).source_id, sizeof(((*out)).source_id))) return false; }
{ int field_11 = aw_field(d, i, "format"); if (field_11 < 0) return false; { int field_12 = aw_field(d, field_11, "codec"); if (field_12 < 0) return false; if (!aw_string(d, field_12, (((*out)).format).codec, sizeof((((*out)).format).codec))) return false; }
{ int field_13 = aw_field(d, field_11, "sample_rate"); if (field_13 < 0) return false; { uint64_t number; if (!onesay_json_parse_uint64(d, field_13, &number) || number > INT64_MAX) return false; (((*out)).format).sample_rate = (int64_t)number; } }
{ int field_14 = aw_field(d, field_11, "channels"); if (field_14 < 0) return false; { uint64_t number; if (!onesay_json_parse_uint64(d, field_14, &number) || number > INT64_MAX) return false; (((*out)).format).channels = (int64_t)number; } } }
{ int field_15 = aw_field(d, i, "client_signal_stream_id"); if (field_15 < 0) return false; if (!aw_string(d, field_15, ((*out)).client_signal_stream_id, sizeof(((*out)).client_signal_stream_id))) return false; }
{ int field_16 = aw_field(d, i, "room_id"); if (field_16 < 0) return false; if (!aw_string(d, field_16, ((*out)).room_id, sizeof(((*out)).room_id))) return false; }
{ int field_17 = aw_field(d, i, "participant_id"); if (field_17 < 0) return false; if (!aw_string(d, field_17, ((*out)).participant_id, sizeof(((*out)).participant_id))) return false; }
 return true;
}
static inline bool dw_decode_ActionTaskCancelInput(const onesay_json_document_t *d, int i, onesay_action_task_cancel_input_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_20(d, i)) return false;
 { int field_18 = aw_field(d, i, "task_id"); if (field_18 < 0) return false; if (!aw_string(d, field_18, ((*out)).task_id, sizeof(((*out)).task_id))) return false; }
 return true;
}
static inline bool dw_decode_ActionAppSessionCreateInput(const onesay_json_document_t *d, int i, onesay_app_contract_create_app_session_request_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_22(d, i)) return false;
 if (!dw_decode_CreateAppSessionRequest(d, i, &((*out)))) return false;
 return true;
}
static inline bool dw_decode_CreateAppSessionRequest(const onesay_json_document_t *d, int i, onesay_app_contract_create_app_session_request_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_23(d, i)) return false;
 { int field_19 = aw_field(d, i, "application_id"); if (field_19 < 0) return false; if (!aw_string(d, field_19, ((*out)).application_id, sizeof(((*out)).application_id))) return false; }
{ int field_20 = aw_field(d, i, "device_id"); if (field_20 < 0) return false; if (!aw_null(d, field_20)) { (((*out)).device_id).has_value = true; if (!aw_string(d, field_20, (((*out)).device_id).value, sizeof((((*out)).device_id).value))) return false; } }
{ int field_21 = aw_field(d, i, "environment_id"); if (field_21 < 0) return false; if (!aw_string(d, field_21, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_22 = aw_field(d, i, "expected_requirement_revision"); if (field_22 < 0) return false; if (!aw_null(d, field_22)) { (((*out)).expected_requirement_revision).has_value = true; if (!dw_decode_AuthorityRevision(d, field_22, &((((*out)).expected_requirement_revision).value))) return false; } }
{ int field_23 = aw_field(d, i, "expected_report_revision"); if (field_23 < 0) return false; if (!aw_null(d, field_23)) { (((*out)).expected_report_revision).has_value = true; if (!dw_decode_AuthorityRevision(d, field_23, &((((*out)).expected_report_revision).value))) return false; } }
{ int field_24 = aw_field(d, i, "registry_digest"); if (field_24 < 0) return false; if (!aw_string(d, field_24, ((*out)).registry_digest, sizeof(((*out)).registry_digest))) return false; }
{ int field_25 = aw_field(d, i, "ttl_seconds"); if (field_25 < 0) return false; { uint64_t number; if (!onesay_json_parse_uint64(d, field_25, &number) || number > INT64_MAX) return false; ((*out)).ttl_seconds = (int64_t)number; } }
 return true;
}
static inline bool dw_decode_AuthorityRevision(const onesay_json_document_t *d, int i, onesay_app_contract_authority_revision_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_36(d, i)) return false;
 char text[20]; if (!aw_string(d, i, text, sizeof(text)) || !onesay_authority_revision_parse(text, strlen(text), out)) return false;
 return true;
}
static inline bool dw_decode_ActionAppSessionCloseInput(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_selector_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_37(d, i)) return false;
 if (!dw_decode_AppSessionSelector(d, i, &((*out)))) return false;
 return true;
}
static inline bool dw_decode_AppSessionSelector(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_selector_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_38(d, i)) return false;
 { int field_26 = aw_field(d, i, "app_session_id"); if (field_26 < 0) return false; if (!aw_string(d, field_26, ((*out)).app_session_id, sizeof(((*out)).app_session_id))) return false; }
 return true;
}
static inline bool dw_decode_ActionAppSessionRevokeInput(const onesay_json_document_t *d, int i, onesay_app_contract_app_session_selector_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_37(d, i)) return false;
 if (!dw_decode_AppSessionSelector(d, i, &((*out)))) return false;
 return true;
}
static inline bool dw_decode_ActionRtcConnectionCreateInput(const onesay_json_document_t *d, int i, onesay_action_rtc_connection_create_input_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_40(d, i)) return false;
 { int field_27 = aw_field(d, i, "room_id"); if (field_27 < 0) return false; if (!aw_string(d, field_27, ((*out)).room_id, sizeof(((*out)).room_id))) return false; }
{ int field_28 = aw_field(d, i, "app_session_id"); if (field_28 < 0) return false; if (!aw_string(d, field_28, ((*out)).app_session_id, sizeof(((*out)).app_session_id))) return false; }
{ int field_29 = aw_field(d, i, "media_encryption"); if (field_29 == -2) return false; if (field_29 >= 0) { ((*out)).media_encryption.has_value = true; if (!aw_string(d, field_29, ((*out)).media_encryption.value, sizeof(((*out)).media_encryption.value))) return false; } }
{ int field_30 = aw_field(d, i, "microphone_source_id"); if (field_30 == -2) return false; if (field_30 >= 0) { ((*out)).microphone_source_id.has_value = true; if (!aw_string(d, field_30, ((*out)).microphone_source_id.value, sizeof(((*out)).microphone_source_id.value))) return false; } }
{ int field_31 = aw_field(d, i, "agent"); if (field_31 == -2) return false; if (field_31 >= 0) { ((*out)).agent.has_value = true; { int field_32 = aw_field(d, field_31, "mode"); if (field_32 < 0) return false; if (!aw_string(d, field_32, (((*out)).agent.value).mode, sizeof((((*out)).agent.value).mode))) return false; } } }
 return true;
}
static inline bool dw_decode_ActionRtcConnectionRevokeInput(const onesay_json_document_t *d, int i, onesay_action_rtc_connection_revoke_input_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_46(d, i)) return false;
 { int field_33 = aw_field(d, i, "connection_id"); if (field_33 < 0) return false; if (!aw_string(d, field_33, ((*out)).connection_id, sizeof(((*out)).connection_id))) return false; }
 return true;
}
static inline bool dw_decode_ActionRtcPublicationEndInput(const onesay_json_document_t *d, int i, onesay_action_rtc_publication_end_input_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_48(d, i)) return false;
 { int field_34 = aw_field(d, i, "room_id"); if (field_34 < 0) return false; if (!aw_string(d, field_34, ((*out)).room_id, sizeof(((*out)).room_id))) return false; }
{ int field_35 = aw_field(d, i, "publication_id"); if (field_35 < 0) return false; if (!aw_string(d, field_35, ((*out)).publication_id, sizeof(((*out)).publication_id))) return false; }
 return true;
}
static inline bool dw_decode_ActionAgent_sandboxStartInput(const onesay_json_document_t *d, int i, onesay_action_agent_sandbox_start_input_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_50(d, i)) return false;
 { int field_36 = aw_field(d, i, "room_id"); if (field_36 < 0) return false; if (!aw_string(d, field_36, ((*out)).room_id, sizeof(((*out)).room_id))) return false; }
{ int field_37 = aw_field(d, i, "agent_execution_id"); if (field_37 < 0) return false; if (!aw_string(d, field_37, ((*out)).agent_execution_id, sizeof(((*out)).agent_execution_id))) return false; }
{ int field_38 = aw_field(d, i, "kind"); if (field_38 < 0) return false; if (!aw_string(d, field_38, ((*out)).kind, sizeof(((*out)).kind))) return false; }
 return true;
}
static inline bool dw_decode_ActionAgent_sandboxStopInput(const onesay_json_document_t *d, int i, onesay_action_agent_sandbox_stop_input_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_53(d, i)) return false;
 { int field_39 = aw_field(d, i, "room_id"); if (field_39 < 0) return false; if (!aw_string(d, field_39, ((*out)).room_id, sizeof(((*out)).room_id))) return false; }
{ int field_40 = aw_field(d, i, "agent_sandbox_session_id"); if (field_40 < 0) return false; if (!aw_string(d, field_40, ((*out)).agent_sandbox_session_id, sizeof(((*out)).agent_sandbox_session_id))) return false; }
 return true;
}
static inline bool dw_decode_ActionAgent_sandboxActionApproveInput(const onesay_json_document_t *d, int i, onesay_action_agent_sandbox_action_approve_input_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_55(d, i)) return false;
 { int field_41 = aw_field(d, i, "room_id"); if (field_41 < 0) return false; if (!aw_string(d, field_41, ((*out)).room_id, sizeof(((*out)).room_id))) return false; }
{ int field_42 = aw_field(d, i, "agent_sandbox_session_id"); if (field_42 < 0) return false; if (!aw_string(d, field_42, ((*out)).agent_sandbox_session_id, sizeof(((*out)).agent_sandbox_session_id))) return false; }
{ int field_43 = aw_field(d, i, "proposal"); if (field_43 < 0) return false; { int field_44 = aw_field(d, field_43, "method"); if (field_44 < 0) return false; if (!aw_string(d, field_44, (((*out)).proposal).method, sizeof((((*out)).proposal).method))) return false; }
{ int field_45 = aw_field(d, field_43, "origin"); if (field_45 < 0) return false; if (!aw_string(d, field_45, (((*out)).proposal).origin, sizeof((((*out)).proposal).origin))) return false; }
{ int field_46 = aw_field(d, field_43, "path"); if (field_46 < 0) return false; if (!aw_string(d, field_46, (((*out)).proposal).path, sizeof((((*out)).proposal).path))) return false; } }
{ int field_47 = aw_field(d, i, "proposal_digest"); if (field_47 < 0) return false; if (!aw_string(d, field_47, ((*out)).proposal_digest, sizeof(((*out)).proposal_digest))) return false; }
{ int field_48 = aw_field(d, i, "target_version"); if (field_48 < 0) return false; if (!aw_null(d, field_48)) { (((*out)).target_version).has_value = true; if (!aw_string(d, field_48, (((*out)).target_version).value, sizeof((((*out)).target_version).value))) return false; } }
 return true;
}
static inline bool dw_decode_DelegationBinding(const onesay_json_document_t *d, int i, onesay_delegation_binding_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_62(d, i)) return false;
 if (!aw_string(d, aw_field(d, i, "action_id"), out->action_id, sizeof(out->action_id))) return false;
{ int field_49 = aw_field(d, aw_field(d, i, "resource"), "type"); if (field_49 < 0) return false; if (!aw_string(d, field_49, (out->resource).type, sizeof((out->resource).type))) return false; }
{ int field_50 = aw_field(d, aw_field(d, i, "resource"), "id"); if (field_50 < 0) return false; if (!aw_string(d, field_50, (out->resource).id, sizeof((out->resource).id))) return false; }
if (strcmp(out->action_id, "room.create") == 0) {
#ifdef __cplusplus
::new (&out->action_input.room_create) onesay_action_room_create_input_t();
#endif
if (!dw_decode_ActionRoomCreateInput(d, aw_field(d, i, "action_input"), &out->action_input.room_create)) return false; }
else if (strcmp(out->action_id, "room.close") == 0) {
#ifdef __cplusplus
::new (&out->action_input.room_close) onesay_action_room_close_input_t();
#endif
if (!dw_decode_ActionRoomCloseInput(d, aw_field(d, i, "action_input"), &out->action_input.room_close)) return false; }
else if (strcmp(out->action_id, "signal.open") == 0) {
#ifdef __cplusplus
::new (&out->action_input.signal_open) onesay_action_signal_open_input_t();
#endif
if (!dw_decode_ActionSignalOpenInput(d, aw_field(d, i, "action_input"), &out->action_input.signal_open)) return false; }
else if (strcmp(out->action_id, "task.cancel") == 0) {
#ifdef __cplusplus
::new (&out->action_input.task_cancel) onesay_action_task_cancel_input_t();
#endif
if (!dw_decode_ActionTaskCancelInput(d, aw_field(d, i, "action_input"), &out->action_input.task_cancel)) return false; }
else if (strcmp(out->action_id, "app.session.create") == 0) {
#ifdef __cplusplus
::new (&out->action_input.app_session_create) onesay_app_contract_create_app_session_request_t();
#endif
if (!dw_decode_ActionAppSessionCreateInput(d, aw_field(d, i, "action_input"), &out->action_input.app_session_create)) return false; }
else if (strcmp(out->action_id, "app.session.close") == 0) {
#ifdef __cplusplus
::new (&out->action_input.app_session_close) onesay_app_contract_app_session_selector_t();
#endif
if (!dw_decode_ActionAppSessionCloseInput(d, aw_field(d, i, "action_input"), &out->action_input.app_session_close)) return false; }
else if (strcmp(out->action_id, "app.session.revoke") == 0) {
#ifdef __cplusplus
::new (&out->action_input.app_session_revoke) onesay_app_contract_app_session_selector_t();
#endif
if (!dw_decode_ActionAppSessionRevokeInput(d, aw_field(d, i, "action_input"), &out->action_input.app_session_revoke)) return false; }
else if (strcmp(out->action_id, "rtc.connection.create") == 0) {
#ifdef __cplusplus
::new (&out->action_input.rtc_connection_create) onesay_action_rtc_connection_create_input_t();
#endif
if (!dw_decode_ActionRtcConnectionCreateInput(d, aw_field(d, i, "action_input"), &out->action_input.rtc_connection_create)) return false; }
else if (strcmp(out->action_id, "rtc.connection.revoke") == 0) {
#ifdef __cplusplus
::new (&out->action_input.rtc_connection_revoke) onesay_action_rtc_connection_revoke_input_t();
#endif
if (!dw_decode_ActionRtcConnectionRevokeInput(d, aw_field(d, i, "action_input"), &out->action_input.rtc_connection_revoke)) return false; }
else if (strcmp(out->action_id, "rtc.publication.end") == 0) {
#ifdef __cplusplus
::new (&out->action_input.rtc_publication_end) onesay_action_rtc_publication_end_input_t();
#endif
if (!dw_decode_ActionRtcPublicationEndInput(d, aw_field(d, i, "action_input"), &out->action_input.rtc_publication_end)) return false; }
else if (strcmp(out->action_id, "agent_sandbox.start") == 0) {
#ifdef __cplusplus
::new (&out->action_input.agent_sandbox_start) onesay_action_agent_sandbox_start_input_t();
#endif
if (!dw_decode_ActionAgent_sandboxStartInput(d, aw_field(d, i, "action_input"), &out->action_input.agent_sandbox_start)) return false; }
else if (strcmp(out->action_id, "agent_sandbox.stop") == 0) {
#ifdef __cplusplus
::new (&out->action_input.agent_sandbox_stop) onesay_action_agent_sandbox_stop_input_t();
#endif
if (!dw_decode_ActionAgent_sandboxStopInput(d, aw_field(d, i, "action_input"), &out->action_input.agent_sandbox_stop)) return false; }
else if (strcmp(out->action_id, "agent_sandbox.action.approve") == 0) {
#ifdef __cplusplus
::new (&out->action_input.agent_sandbox_action_approve) onesay_action_agent_sandbox_action_approve_input_t();
#endif
if (!dw_decode_ActionAgent_sandboxActionApproveInput(d, aw_field(d, i, "action_input"), &out->action_input.agent_sandbox_action_approve)) return false; }
else return false;
 return true;
}
static inline bool dw_decode_CreateDelegationRequest(const onesay_json_document_t *d, int i, onesay_delegation_create_delegation_request_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_119(d, i)) return false;
 { int field_51 = aw_field(d, i, "organization_id"); if (field_51 < 0) return false; if (!aw_string(d, field_51, ((*out)).organization_id, sizeof(((*out)).organization_id))) return false; }
{ int field_52 = aw_field(d, i, "project_id"); if (field_52 < 0) return false; if (!aw_string(d, field_52, ((*out)).project_id, sizeof(((*out)).project_id))) return false; }
{ int field_53 = aw_field(d, i, "environment_id"); if (field_53 < 0) return false; if (!aw_string(d, field_53, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_54 = aw_field(d, i, "delegate_principal_id"); if (field_54 < 0) return false; if (!aw_string(d, field_54, ((*out)).delegate_principal_id, sizeof(((*out)).delegate_principal_id))) return false; }
{ int field_55 = aw_field(d, i, "client_application_id"); if (field_55 == -2) return false; if (field_55 >= 0) { ((*out)).client_application_id.has_value = true; if (!aw_string(d, field_55, ((*out)).client_application_id.value, sizeof(((*out)).client_application_id.value))) return false; } }
{ int field_56 = aw_field(d, i, "purpose"); if (field_56 < 0) return false; if (!aw_string(d, field_56, ((*out)).purpose, sizeof(((*out)).purpose))) return false; }
{ int field_57 = aw_field(d, i, "bindings"); if (field_57 < 0) return false; { int cursor_58; for (cursor_58 = field_57 + 1; cursor_58 < d->count; cursor_58++) { if (d->tokens[cursor_58].parent != field_57) continue; if ((((*out)).bindings).count >= 16U) return false; if (!dw_decode_DelegationBinding(d, cursor_58, &((((*out)).bindings).items[(((*out)).bindings).count]))) return false; (((*out)).bindings).count++; } } }
{ int field_59 = aw_field(d, i, "ttl_seconds"); if (field_59 < 0) return false; { uint64_t number; if (!onesay_json_parse_uint64(d, field_59, &number) || number > INT64_MAX) return false; ((*out)).ttl_seconds = (int64_t)number; } }
 return true;
}
static inline bool dw_decode_CreateStandingDelegationRequest(const onesay_json_document_t *d, int i, onesay_delegation_create_standing_delegation_request_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_127(d, i)) return false;
 { int field_60 = aw_field(d, i, "organization_id"); if (field_60 < 0) return false; if (!aw_string(d, field_60, ((*out)).organization_id, sizeof(((*out)).organization_id))) return false; }
{ int field_61 = aw_field(d, i, "project_id"); if (field_61 < 0) return false; if (!aw_string(d, field_61, ((*out)).project_id, sizeof(((*out)).project_id))) return false; }
{ int field_62 = aw_field(d, i, "environment_id"); if (field_62 < 0) return false; if (!aw_string(d, field_62, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_63 = aw_field(d, i, "delegate_principal_id"); if (field_63 < 0) return false; if (!aw_string(d, field_63, ((*out)).delegate_principal_id, sizeof(((*out)).delegate_principal_id))) return false; }
{ int field_64 = aw_field(d, i, "purpose"); if (field_64 < 0) return false; if (!aw_string(d, field_64, ((*out)).purpose, sizeof(((*out)).purpose))) return false; }
 return true;
}
static inline bool dw_decode_RevokeDelegationRequest(const onesay_json_document_t *d, int i, onesay_delegation_revoke_delegation_request_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_129(d, i)) return false;

 return true;
}
static inline bool dw_decode_ConsentExecutionBinding(const onesay_json_document_t *d, int i, onesay_delegation_consent_execution_binding_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_130(d, i)) return false;
 { int field_65 = aw_field(d, i, "operation_id"); if (field_65 < 0) return false; if (!aw_string(d, field_65, ((*out)).operation_id, sizeof(((*out)).operation_id))) return false; }
{ int field_66 = aw_field(d, i, "idempotency_key_digest"); if (field_66 < 0) return false; if (!aw_string(d, field_66, ((*out)).idempotency_key_digest, sizeof(((*out)).idempotency_key_digest))) return false; }
 return true;
}
static inline bool dw_decode_DelegationTimestamp(const onesay_json_document_t *d, int i, onesay_delegation_timestamp_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_132(d, i)) return false;
 if (!aw_string(d, i, (*out), sizeof((*out)))) return false;
 return true;
}
static inline bool dw_decode_DelegationBindingSnapshot(const onesay_json_document_t *d, int i, onesay_delegation_binding_snapshot_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_133(d, i)) return false;
 { int field_67 = aw_field(d, i, "action_id"); if (field_67 < 0) return false; if (!aw_string(d, field_67, ((*out)).action_id, sizeof(((*out)).action_id))) return false; }
{ int field_68 = aw_field(d, i, "resource"); if (field_68 < 0) return false; { int field_69 = aw_field(d, field_68, "type"); if (field_69 < 0) return false; if (!aw_string(d, field_69, (((*out)).resource).type, sizeof((((*out)).resource).type))) return false; }
{ int field_70 = aw_field(d, field_68, "id"); if (field_70 < 0) return false; if (!aw_string(d, field_70, (((*out)).resource).id, sizeof((((*out)).resource).id))) return false; } }
{ int field_71 = aw_field(d, i, "action_input_digest"); if (field_71 < 0) return false; if (!aw_string(d, field_71, ((*out)).action_input_digest, sizeof(((*out)).action_input_digest))) return false; }
{ int field_72 = aw_field(d, i, "required_grants"); if (field_72 < 0) return false; { int cursor_73; for (cursor_73 = field_72 + 1; cursor_73 < d->count; cursor_73++) { if (d->tokens[cursor_73].parent != field_72) continue; if ((((*out)).required_grants).count >= 2U) return false; if (!aw_string(d, cursor_73, (((*out)).required_grants).items[(((*out)).required_grants).count], sizeof((((*out)).required_grants).items[(((*out)).required_grants).count]))) return false; (((*out)).required_grants).count++; } } }
 return true;
}
static inline bool dw_decode_DelegationResource(const onesay_json_document_t *d, int i, onesay_delegation_resource_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_169(d, i)) return false;
 { int field_74 = aw_field(d, i, "id"); if (field_74 < 0) return false; if (!aw_string(d, field_74, ((*out)).id, sizeof(((*out)).id))) return false; }
{ int field_75 = aw_field(d, i, "organization_id"); if (field_75 < 0) return false; if (!aw_string(d, field_75, ((*out)).organization_id, sizeof(((*out)).organization_id))) return false; }
{ int field_76 = aw_field(d, i, "project_id"); if (field_76 < 0) return false; if (!aw_string(d, field_76, ((*out)).project_id, sizeof(((*out)).project_id))) return false; }
{ int field_77 = aw_field(d, i, "environment_id"); if (field_77 < 0) return false; if (!aw_string(d, field_77, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_78 = aw_field(d, i, "delegator_principal_id"); if (field_78 < 0) return false; if (!aw_string(d, field_78, ((*out)).delegator_principal_id, sizeof(((*out)).delegator_principal_id))) return false; }
{ int field_79 = aw_field(d, i, "delegate_principal_id"); if (field_79 < 0) return false; if (!aw_string(d, field_79, ((*out)).delegate_principal_id, sizeof(((*out)).delegate_principal_id))) return false; }
{ int field_80 = aw_field(d, i, "client_application_id"); if (field_80 < 0) return false; if (!aw_null(d, field_80)) { (((*out)).client_application_id).has_value = true; if (!aw_string(d, field_80, (((*out)).client_application_id).value, sizeof((((*out)).client_application_id).value))) return false; } }
{ int field_81 = aw_field(d, i, "purpose"); if (field_81 < 0) return false; if (!aw_string(d, field_81, ((*out)).purpose, sizeof(((*out)).purpose))) return false; }
{ int field_82 = aw_field(d, i, "bindings"); if (field_82 < 0) return false; { int cursor_83; for (cursor_83 = field_82 + 1; cursor_83 < d->count; cursor_83++) { if (d->tokens[cursor_83].parent != field_82) continue; if ((((*out)).bindings).count >= 16U) return false; if (!dw_decode_DelegationBindingSnapshot(d, cursor_83, &((((*out)).bindings).items[(((*out)).bindings).count]))) return false; (((*out)).bindings).count++; } } }
{ int field_84 = aw_field(d, i, "consent_receipt_id"); if (field_84 < 0) return false; if (!aw_string(d, field_84, ((*out)).consent_receipt_id, sizeof(((*out)).consent_receipt_id))) return false; }
{ int field_85 = aw_field(d, i, "state"); if (field_85 < 0) return false; if (!aw_string(d, field_85, ((*out)).state, sizeof(((*out)).state))) return false; }
{ int field_86 = aw_field(d, i, "created_at"); if (field_86 < 0) return false; if (!dw_decode_DelegationTimestamp(d, field_86, &(((*out)).created_at))) return false; }
{ int field_87 = aw_field(d, i, "expires_at"); if (field_87 < 0) return false; if (!dw_decode_DelegationTimestamp(d, field_87, &(((*out)).expires_at))) return false; }
{ int field_88 = aw_field(d, i, "revoked_at"); if (field_88 < 0) return false; if (!aw_null(d, field_88)) { (((*out)).revoked_at).has_value = true; if (!dw_decode_DelegationTimestamp(d, field_88, &((((*out)).revoked_at).value))) return false; } }
{ int field_89 = aw_field(d, i, "observed_at"); if (field_89 < 0) return false; if (!dw_decode_DelegationTimestamp(d, field_89, &(((*out)).observed_at))) return false; }
 return true;
}
static inline bool dw_decode_DelegationResponse(const onesay_json_document_t *d, int i, onesay_delegation_response_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_179(d, i)) return false;
 { int field_90 = aw_field(d, i, "data"); if (field_90 < 0) return false; if (!dw_decode_DelegationResource(d, field_90, &(((*out)).data))) return false; }
 return true;
}
static inline bool dw_decode_StandingDelegationResource(const onesay_json_document_t *d, int i, onesay_delegation_standing_delegation_resource_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_181(d, i)) return false;
 { int field_91 = aw_field(d, i, "id"); if (field_91 < 0) return false; if (!aw_string(d, field_91, ((*out)).id, sizeof(((*out)).id))) return false; }
{ int field_92 = aw_field(d, i, "organization_id"); if (field_92 < 0) return false; if (!aw_string(d, field_92, ((*out)).organization_id, sizeof(((*out)).organization_id))) return false; }
{ int field_93 = aw_field(d, i, "project_id"); if (field_93 < 0) return false; if (!aw_string(d, field_93, ((*out)).project_id, sizeof(((*out)).project_id))) return false; }
{ int field_94 = aw_field(d, i, "environment_id"); if (field_94 < 0) return false; if (!aw_string(d, field_94, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_95 = aw_field(d, i, "delegator_principal_id"); if (field_95 < 0) return false; if (!aw_string(d, field_95, ((*out)).delegator_principal_id, sizeof(((*out)).delegator_principal_id))) return false; }
{ int field_96 = aw_field(d, i, "delegate_principal_id"); if (field_96 < 0) return false; if (!aw_string(d, field_96, ((*out)).delegate_principal_id, sizeof(((*out)).delegate_principal_id))) return false; }
{ int field_97 = aw_field(d, i, "purpose"); if (field_97 < 0) return false; if (!aw_string(d, field_97, ((*out)).purpose, sizeof(((*out)).purpose))) return false; }
{ int field_98 = aw_field(d, i, "kind"); if (field_98 < 0) return false; if (!aw_string(d, field_98, ((*out)).kind, sizeof(((*out)).kind))) return false; }
{ int field_99 = aw_field(d, i, "consent_receipt_id"); if (field_99 < 0) return false; if (!aw_string(d, field_99, ((*out)).consent_receipt_id, sizeof(((*out)).consent_receipt_id))) return false; }
{ int field_100 = aw_field(d, i, "state"); if (field_100 < 0) return false; if (!aw_string(d, field_100, ((*out)).state, sizeof(((*out)).state))) return false; }
{ int field_101 = aw_field(d, i, "created_at"); if (field_101 < 0) return false; if (!aw_string(d, field_101, ((*out)).created_at, sizeof(((*out)).created_at))) return false; }
{ int field_102 = aw_field(d, i, "revoked_at"); if (field_102 < 0) return false; if (!aw_null(d, field_102)) { (((*out)).revoked_at).has_value = true; if (!aw_string(d, field_102, (((*out)).revoked_at).value, sizeof((((*out)).revoked_at).value))) return false; } }
{ int field_103 = aw_field(d, i, "observed_at"); if (field_103 < 0) return false; if (!aw_string(d, field_103, ((*out)).observed_at, sizeof(((*out)).observed_at))) return false; }
 return true;
}
static inline bool dw_decode_WidgetStandingDelegationResource(const onesay_json_document_t *d, int i, onesay_delegation_widget_standing_delegation_resource_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_185(d, i)) return false;
 { int field_104 = aw_field(d, i, "id"); if (field_104 < 0) return false; if (!aw_string(d, field_104, ((*out)).id, sizeof(((*out)).id))) return false; }
{ int field_105 = aw_field(d, i, "organization_id"); if (field_105 < 0) return false; if (!aw_string(d, field_105, ((*out)).organization_id, sizeof(((*out)).organization_id))) return false; }
{ int field_106 = aw_field(d, i, "project_id"); if (field_106 < 0) return false; if (!aw_string(d, field_106, ((*out)).project_id, sizeof(((*out)).project_id))) return false; }
{ int field_107 = aw_field(d, i, "environment_id"); if (field_107 < 0) return false; if (!aw_string(d, field_107, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_108 = aw_field(d, i, "delegator_principal_id"); if (field_108 < 0) return false; if (!aw_string(d, field_108, ((*out)).delegator_principal_id, sizeof(((*out)).delegator_principal_id))) return false; }
{ int field_109 = aw_field(d, i, "delegate_principal_id"); if (field_109 < 0) return false; if (!aw_string(d, field_109, ((*out)).delegate_principal_id, sizeof(((*out)).delegate_principal_id))) return false; }
{ int field_110 = aw_field(d, i, "voice_widget_id"); if (field_110 < 0) return false; if (!aw_string(d, field_110, ((*out)).voice_widget_id, sizeof(((*out)).voice_widget_id))) return false; }
{ int field_111 = aw_field(d, i, "purpose"); if (field_111 < 0) return false; if (!aw_string(d, field_111, ((*out)).purpose, sizeof(((*out)).purpose))) return false; }
{ int field_112 = aw_field(d, i, "kind"); if (field_112 < 0) return false; if (!aw_string(d, field_112, ((*out)).kind, sizeof(((*out)).kind))) return false; }
{ int field_113 = aw_field(d, i, "consent_receipt_id"); if (field_113 < 0) return false; if (!aw_string(d, field_113, ((*out)).consent_receipt_id, sizeof(((*out)).consent_receipt_id))) return false; }
{ int field_114 = aw_field(d, i, "state"); if (field_114 < 0) return false; if (!aw_string(d, field_114, ((*out)).state, sizeof(((*out)).state))) return false; }
{ int field_115 = aw_field(d, i, "created_at"); if (field_115 < 0) return false; if (!aw_string(d, field_115, ((*out)).created_at, sizeof(((*out)).created_at))) return false; }
{ int field_116 = aw_field(d, i, "revoked_at"); if (field_116 < 0) return false; if (!aw_null(d, field_116)) { (((*out)).revoked_at).has_value = true; if (!aw_string(d, field_116, (((*out)).revoked_at).value, sizeof((((*out)).revoked_at).value))) return false; } }
{ int field_117 = aw_field(d, i, "observed_at"); if (field_117 < 0) return false; if (!aw_string(d, field_117, ((*out)).observed_at, sizeof(((*out)).observed_at))) return false; }
 return true;
}
static inline bool dw_decode_StandingDelegationResponse(const onesay_json_document_t *d, int i, onesay_delegation_standing_delegation_response_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_188(d, i)) return false;
 { int field_118 = aw_field(d, i, "data"); if (field_118 < 0) return false; if (!dw_decode_StandingDelegationResource(d, field_118, &(((*out)).data))) return false; }
 return true;
}
static inline bool dw_decode_StandingDelegationDeviceSelector(const onesay_json_document_t *d, int i, onesay_delegation_standing_delegation_device_selector_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_190(d, i)) return false;
 { int field_119 = aw_field(d, i, "device_id"); if (field_119 < 0) return false; if (!aw_string(d, field_119, ((*out)).device_id, sizeof(((*out)).device_id))) return false; }
 return true;
}
static inline bool dw_decode_StandingDelegationListResponse(const onesay_json_document_t *d, int i, onesay_delegation_standing_delegation_list_response_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_191(d, i)) return false;
 { int field_120 = aw_field(d, i, "data"); if (field_120 < 0) return false; { int cursor_121; for (cursor_121 = field_120 + 1; cursor_121 < d->count; cursor_121++) { if (d->tokens[cursor_121].parent != field_120) continue; if ((((*out)).data).count >= 1U) return false; if (!dw_decode_StandingDelegationResource(d, cursor_121, &((((*out)).data).items[(((*out)).data).count]))) return false; (((*out)).data).count++; } } }
 return true;
}
static inline bool dw_decode_ListDelegationsQuery(const onesay_json_document_t *d, int i, onesay_delegation_list_delegations_query_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_193(d, i)) return false;
 { int field_122 = aw_field(d, i, "project_id"); if (field_122 < 0) return false; if (!aw_string(d, field_122, ((*out)).project_id, sizeof(((*out)).project_id))) return false; }
{ int field_123 = aw_field(d, i, "environment_id"); if (field_123 < 0) return false; if (!aw_string(d, field_123, ((*out)).environment_id, sizeof(((*out)).environment_id))) return false; }
{ int field_124 = aw_field(d, i, "cursor"); if (field_124 == -2) return false; if (field_124 >= 0) { ((*out)).cursor.has_value = true; if (!aw_string(d, field_124, ((*out)).cursor.value, sizeof(((*out)).cursor.value))) return false; } }
{ int field_125 = aw_field(d, i, "limit"); if (field_125 == -2) return false; if (field_125 >= 0) { ((*out)).limit.has_value = true; { uint64_t number; if (!onesay_json_parse_uint64(d, field_125, &number) || number > INT64_MAX) return false; ((*out)).limit.value = (int64_t)number; } } }
 return true;
}
static inline bool dw_decode_DelegationListResponse(const onesay_json_document_t *d, int i, onesay_delegation_list_response_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_196(d, i)) return false;
 { int field_126 = aw_field(d, i, "data"); if (field_126 < 0) return false; { int cursor_127; for (cursor_127 = field_126 + 1; cursor_127 < d->count; cursor_127++) { if (d->tokens[cursor_127].parent != field_126) continue; if ((((*out)).data).count >= 100U) return false; if (!dw_decode_DelegationResource(d, cursor_127, &((((*out)).data).items[(((*out)).data).count]))) return false; (((*out)).data).count++; } } }
{ int field_128 = aw_field(d, i, "next_cursor"); if (field_128 < 0) return false; if (!aw_null(d, field_128)) { (((*out)).next_cursor).has_value = true; if (!aw_string(d, field_128, (((*out)).next_cursor).value, sizeof((((*out)).next_cursor).value))) return false; } }
 return true;
}
static inline bool dw_decode_DelegationSelector(const onesay_json_document_t *d, int i, onesay_delegation_selector_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_199(d, i)) return false;
 { int field_129 = aw_field(d, i, "delegation_id"); if (field_129 < 0) return false; if (!aw_string(d, field_129, ((*out)).delegation_id, sizeof(((*out)).delegation_id))) return false; }
 return true;
}
static inline bool dw_decode_DelegationReadInput(const onesay_json_document_t *d, int i, onesay_delegation_read_input_t *out) {
 (void)d; (void)i; (void)out;
 if (i < 0 || i >= d->count || !dw_validate_200(d, i)) return false;
 { int field_130 = aw_field(d, i, "delegation_id"); if (field_130 == -2) return false; if (field_130 >= 0) { ((*out)).delegation_id.has_value = true; if (!aw_string(d, field_130, ((*out)).delegation_id.value, sizeof(((*out)).delegation_id.value))) return false; } }
{ int field_131 = aw_field(d, i, "project_id"); if (field_131 == -2) return false; if (field_131 >= 0) { ((*out)).project_id.has_value = true; if (!aw_string(d, field_131, ((*out)).project_id.value, sizeof(((*out)).project_id.value))) return false; } }
{ int field_132 = aw_field(d, i, "environment_id"); if (field_132 == -2) return false; if (field_132 >= 0) { ((*out)).environment_id.has_value = true; if (!aw_string(d, field_132, ((*out)).environment_id.value, sizeof(((*out)).environment_id.value))) return false; } }
{ int field_133 = aw_field(d, i, "cursor"); if (field_133 == -2) return false; if (field_133 >= 0) { ((*out)).cursor.has_value = true; if (!aw_string(d, field_133, ((*out)).cursor.value, sizeof(((*out)).cursor.value))) return false; } }
{ int field_134 = aw_field(d, i, "limit"); if (field_134 == -2) return false; if (field_134 >= 0) { ((*out)).limit.has_value = true; { uint64_t number; if (!onesay_json_parse_uint64(d, field_134, &number) || number > INT64_MAX) return false; ((*out)).limit.value = (int64_t)number; } } }
 return true;
}
#endif
