/* Generated from canonical specs b442540b23c2af9877d21bd0a993e9be041fc7970c6f92ea9703a0402a15fbd7. DO NOT EDIT. */
#ifndef ONESAY_CONTRACT_CRYPTO_H
#define ONESAY_CONTRACT_CRYPTO_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
/* Caller-owned SHA-256 adapter, shared by canonical contract consumers.
 * Consume spans synchronously. State must not alias parser input, workspace,
 * output or descriptor and callbacks must not reenter the same workspace. */
typedef struct {
    void *context;
    bool (*begin)(void *context);
    bool (*update)(void *context, const char *bytes, size_t length);
    bool (*finish)(void *context, uint8_t digest[32]);
    /* Exactly once after each begin attempt, including failure. */
    void (*clear)(void *context);
} onesay_contract_sha256_t;
#endif
