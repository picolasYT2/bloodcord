// No system cryptography is wired here yet.
#include "keys.h"

int32_t bloodcord_keys_create(uint8_t *secret, size_t secret_cap, uint64_t *secret_len, uint8_t *modulus, size_t modulus_cap) {
    (void)secret; (void)secret_cap; (void)modulus; (void)modulus_cap;
    *secret_len = 0;
    return KEYS_UNSUPPORTED;
}

int32_t bloodcord_keys_open(const uint8_t *secret, size_t secret_len, const uint8_t *sealed, size_t sealed_len,
                            uint8_t *out, size_t out_cap, uint64_t *out_len) {
    (void)secret; (void)secret_len; (void)sealed; (void)sealed_len; (void)out; (void)out_cap;
    *out_len = 0;
    return KEYS_UNSUPPORTED;
}
