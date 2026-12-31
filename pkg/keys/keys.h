// RSA-2048 with OAEP (SHA-256), for keys.blood.
#ifndef BLOODCORD_KEYS_H
#define BLOODCORD_KEYS_H
#include <stddef.h>
#include <stdint.h>

enum { KEYS_OK = 0, KEYS_UNSUPPORTED = 1, KEYS_FAILED = 2 };
enum { KEYS_MODULUS = 256 };

// Makes a key. `secret` gets it in the system's own form (`*secret_len` bytes of it), `modulus`
// its public number, big-endian. The public exponent is 65537.
int32_t bloodcord_keys_create(uint8_t *secret, size_t secret_cap, uint64_t *secret_len, uint8_t *modulus, size_t modulus_cap);
// Decrypts `sealed` into `out`.
int32_t bloodcord_keys_open(const uint8_t *secret, size_t secret_len, const uint8_t *sealed, size_t sealed_len,
                            uint8_t *out, size_t out_cap, uint64_t *out_len);
#endif
