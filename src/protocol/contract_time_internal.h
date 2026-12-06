#ifndef ONESAY_INTERNAL_CONTRACT_TIME_H
#define ONESAY_INTERNAL_CONTRACT_TIME_H
/* Generated from canonical specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
static inline bool aw_optional_string_equal(const char *left, const char *right) {
    return left == NULL || right == NULL ? left == right : strcmp(left, right) == 0;
}
static inline bool aw_time_parts(const char *text, int64_t *seconds, int32_t *nanos) {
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
static inline bool aw_time_relation(const char *start, const char *end, unsigned int relation, unsigned int limit) {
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

#endif
