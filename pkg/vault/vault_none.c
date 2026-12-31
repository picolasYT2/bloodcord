// No store for secrets on this system yet.
#include "vault.h"

int32_t bloodcord_vault_save(const uint8_t *name, size_t name_len, const uint8_t *secret, size_t secret_len) {
    (void)name; (void)name_len; (void)secret; (void)secret_len;
    return VAULT_UNSUPPORTED;
}

int32_t bloodcord_vault_load(const uint8_t *name, size_t name_len, uint8_t *out, size_t out_cap, uint64_t *out_len) {
    (void)name; (void)name_len; (void)out; (void)out_cap;
    *out_len = 0;
    return VAULT_UNSUPPORTED;
}

int32_t bloodcord_vault_forget(const uint8_t *name, size_t name_len) {
    (void)name; (void)name_len;
    return VAULT_UNSUPPORTED;
}
