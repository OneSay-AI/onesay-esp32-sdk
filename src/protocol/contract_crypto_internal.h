/* Generated from canonical specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_INTERNAL_CONTRACT_CRYPTO_H
#define ONESAY_INTERNAL_CONTRACT_CRYPTO_H
#include "onesay_contract_crypto.h"
#include "canonical_json_internal.h"

/* Existing Consent hash lifecycle with a resource-provided canonical emitter.
 * Input is schema-validated and owned before entry. This never grants authority.
 * Exactly one clear follows each begin attempt, even on any subsequent failure. */
typedef bool (*onesay_contract_canonical_emitter)(cc_writer *writer, const void *value);
static inline bool onesay_contract_hash_canonical(const char *prefix, size_t prefix_length,
    onesay_contract_canonical_emitter emit, const void *value,
    const onesay_contract_sha256_t *crypto, char *output, size_t capacity) {
    static const char hex[] = "0123456789abcdef";
    uint8_t digest[32] = {0}; char candidate[65] = {0}; bool valid = false;
    if (prefix != NULL && emit != NULL && value != NULL && output != NULL && capacity >= sizeof(candidate) && crypto != NULL &&
        crypto->begin != NULL && crypto->update != NULL && crypto->finish != NULL && crypto->clear != NULL) {
        cc_writer writer = { crypto->context, crypto->update };
        if (crypto->begin(crypto->context) && cc_put(&writer, prefix, prefix_length) &&
            emit(&writer, value) && crypto->finish(crypto->context, digest)) {
            size_t index;
            for (index = 0U; index < sizeof(digest); index++) { candidate[2U * index] = hex[digest[index] >> 4U]; candidate[2U * index + 1U] = hex[digest[index] & 15U]; }
            valid = true;
        }
        crypto->clear(crypto->context);
    }
    if (output != NULL) {
        if (valid) memcpy(output, candidate, sizeof(candidate));
        else onesay_json_secure_zero(output, capacity < sizeof(candidate) ? capacity : sizeof(candidate));
    }
    onesay_json_secure_zero(candidate, sizeof(candidate));
    onesay_json_secure_zero(digest, sizeof(digest));
    return valid;
}
#endif
