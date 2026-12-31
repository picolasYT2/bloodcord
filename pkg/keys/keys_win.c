// RSA through Windows' CNG. No handle outlives a call.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <string.h>
#include "keys.h"

#define OK(call) ((call) >= 0)

int32_t bloodcord_keys_create(uint8_t *secret, size_t secret_cap, uint64_t *secret_len, uint8_t *modulus, size_t modulus_cap) {
    *secret_len = 0;
    if (secret_cap > MAXDWORD || modulus_cap != KEYS_MODULUS) return KEYS_FAILED;
    int32_t result = KEYS_FAILED;
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_KEY_HANDLE key = NULL;
    ULONG len = 0;
    if (OK(BCryptOpenAlgorithmProvider(&alg, BCRYPT_RSA_ALGORITHM, NULL, 0)) &&
        OK(BCryptGenerateKeyPair(alg, &key, 2048, 0)) &&
        OK(BCryptFinalizeKeyPair(key, 0)) &&
        OK(BCryptExportKey(key, NULL, BCRYPT_RSAPRIVATE_BLOB, secret, (ULONG)secret_cap, &len, 0))) {
        // The header, the public exponent, the modulus, then the primes.
        BCRYPT_RSAKEY_BLOB head;
        static const uint8_t exponent[3] = {1, 0, 1};
        memcpy(&head, secret, sizeof head);
        if (head.cbModulus == KEYS_MODULUS && head.cbPublicExp == sizeof exponent &&
            memcmp(secret + sizeof head, exponent, sizeof exponent) == 0) {
            memcpy(modulus, secret + sizeof head + sizeof exponent, KEYS_MODULUS);
            *secret_len = len;
            result = KEYS_OK;
        }
    }
    if (key) BCryptDestroyKey(key);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return result;
}

int32_t bloodcord_keys_open(const uint8_t *secret, size_t secret_len, const uint8_t *sealed, size_t sealed_len,
                            uint8_t *out, size_t out_cap, uint64_t *out_len) {
    *out_len = 0;
    if (secret_len > MAXDWORD || sealed_len != KEYS_MODULUS || out_cap > MAXDWORD) return KEYS_FAILED;
    int32_t result = KEYS_FAILED;
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_KEY_HANDLE key = NULL;
    BCRYPT_OAEP_PADDING_INFO pad = {BCRYPT_SHA256_ALGORITHM, NULL, 0};
    ULONG len = 0;
    if (OK(BCryptOpenAlgorithmProvider(&alg, BCRYPT_RSA_ALGORITHM, NULL, 0)) &&
        OK(BCryptImportKeyPair(alg, NULL, BCRYPT_RSAPRIVATE_BLOB, &key, (PUCHAR)(uintptr_t)secret, (ULONG)secret_len, 0)) &&
        OK(BCryptDecrypt(key, (PUCHAR)(uintptr_t)sealed, (ULONG)sealed_len, &pad, NULL, 0, out, (ULONG)out_cap, &len, BCRYPT_PAD_OAEP))) {
        *out_len = len;
        result = KEYS_OK;
    }
    if (key) BCryptDestroyKey(key);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return result;
}
