// The system's store for secrets, for vault.blood. Names and secrets are bytes with a length.
#ifndef BLOODCORD_VAULT_H
#define BLOODCORD_VAULT_H
#include <stddef.h>
#include <stdint.h>

enum { VAULT_OK = 0, VAULT_NOTHING = 1, VAULT_UNSUPPORTED = 2, VAULT_FAILED = 3 };

int32_t bloodcord_vault_save(const uint8_t *name, size_t name_len, const uint8_t *secret, size_t secret_len);
// Fills `out` and sets `*out_len`; VAULT_FAILED if the secret doesn't fit.
int32_t bloodcord_vault_load(const uint8_t *name, size_t name_len, uint8_t *out, size_t out_cap, uint64_t *out_len);
int32_t bloodcord_vault_forget(const uint8_t *name, size_t name_len);
#endif
