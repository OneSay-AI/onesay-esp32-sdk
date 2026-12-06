#include "onesay_esp32_control.h"
#include "../protocol/json.h"
#include <stdio.h>

static bool target_id(const onesay_control_target_t *target, const char *name, const char *prefix,
    char *id, size_t capacity) {
    if (target == NULL || name == NULL || prefix == NULL || target->name == NULL || target->id == NULL ||
        target->name_length != strlen(name) || memcmp(target->name, name, target->name_length) != 0 ||
        target->id_length == 0U || target->id_length >= capacity ||
        memchr(target->id, '\0', target->id_length) != NULL) return false;
    memcpy(id, target->id, target->id_length);
    return onesay_json_valid_resource_id(id, prefix);
}

bool onesay_control_prepare_resource_path_pair(const char *operation_id, const onesay_control_target_t *target,
    const onesay_control_target_t *secondary_target, char *output, size_t capacity) {
    const onesay_control_operation_t *operation = onesay_control_operation_find(operation_id);
    char path[ONESAY_CONTROL_PATH_BYTES] = {0}, id[ONESAY_MAX_RESOURCE_ID_BYTES] = {0};
    char secondary_id[ONESAY_MAX_RESOURCE_ID_BYTES] = {0};
    bool valid = false;
    int written = -1;
    if (output == NULL || capacity == 0U || operation == NULL) goto done;
    if (operation->secondary_path_parameter == NULL && secondary_target != NULL) goto done;
    if (operation->path_parameter == NULL) {
        if (target != NULL) goto done;
        written = snprintf(path, sizeof(path), "%s", operation->path);
    } else {
        if (!target_id(target, operation->path_parameter, operation->resource_prefix, id, sizeof(id))) goto done;
        const char *begin = strchr(operation->path, '{'), *end = strchr(operation->path, '}');
        if (begin == NULL || end == NULL || end <= begin) goto done;
        if (operation->secondary_path_parameter != NULL) {
            if (!target_id(secondary_target, operation->secondary_path_parameter, operation->secondary_resource_prefix,
                secondary_id, sizeof(secondary_id))) goto done;
            const char *next = strchr(end+1, '{'), *last = strchr(end+1, '}');
            if (next == NULL || last == NULL || last <= next) goto done;
            written = snprintf(path, sizeof(path), "%.*s%s%.*s%s%s", (int)(begin-operation->path), operation->path,
                id, (int)(next-end-1), end+1, secondary_id, last+1);
        } else {
            written = snprintf(path, sizeof(path), "%.*s%s%s", (int)(begin-operation->path), operation->path, id, end+1);
        }
    }
    valid = written >= 0 && (size_t)written < sizeof(path) && (size_t)written < capacity;
done:
    /* Stage before copying so counted target text may overlap output. */
    if (output != NULL) {
        if (valid) memmove(output, path, (size_t)written+1U);
        else onesay_json_secure_zero(output, capacity < ONESAY_CONTROL_PATH_BYTES ? capacity : ONESAY_CONTROL_PATH_BYTES);
    }
    onesay_json_secure_zero(path, sizeof(path)); onesay_json_secure_zero(id, sizeof(id));
    onesay_json_secure_zero(secondary_id, sizeof(secondary_id));
    return valid;
}

bool onesay_control_prepare_resource_path(const char *operation_id, const onesay_control_target_t *target,
    char *output, size_t capacity) {
    return onesay_control_prepare_resource_path_pair(operation_id, target, NULL, output, capacity);
}
