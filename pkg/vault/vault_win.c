// The Windows Credential Manager: generic credentials, encrypted by Windows for this user.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincred.h>
#include <string.h>
#include "vault.h"

enum { NAME_CAP = 256 };

// `name` as a NUL-ended wide string; false if it is empty, too long or not UTF-8.
static BOOL wide_name(const uint8_t *name, size_t len, wchar_t out[NAME_CAP]) {
    if (len == 0 || len >= NAME_CAP) return FALSE;
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)name, (int)len, out, NAME_CAP - 1);
    if (n <= 0) return FALSE;
    out[n] = L'\0';
    return TRUE;
}

static int32_t last_fault(void) { return GetLastError() == ERROR_NOT_FOUND ? VAULT_NOTHING : VAULT_FAILED; }

int32_t bloodcord_vault_save(const uint8_t *name, size_t name_len, const uint8_t *secret, size_t secret_len) {
    wchar_t target[NAME_CAP];
    if (!wide_name(name, name_len, target) || secret_len == 0 || secret_len > CRED_MAX_CREDENTIAL_BLOB_SIZE) return VAULT_FAILED;
    CREDENTIALW cred = {0};
    cred.Type = CRED_TYPE_GENERIC;
    cred.TargetName = target;
    cred.CredentialBlobSize = (DWORD)secret_len;
    cred.CredentialBlob = (LPBYTE)(uintptr_t)secret;
    // This PC only: it doesn't roam with the Windows account.
    cred.Persist = CRED_PERSIST_LOCAL_MACHINE;
    return CredWriteW(&cred, 0) ? VAULT_OK : VAULT_FAILED;
}

int32_t bloodcord_vault_load(const uint8_t *name, size_t name_len, uint8_t *out, size_t out_cap, uint64_t *out_len) {
    *out_len = 0;
    wchar_t target[NAME_CAP];
    if (!wide_name(name, name_len, target)) return VAULT_FAILED;
    PCREDENTIALW cred = NULL;
    if (!CredReadW(target, CRED_TYPE_GENERIC, 0, &cred)) return last_fault();
    int32_t result = VAULT_FAILED;
    if (cred->CredentialBlobSize > 0 && cred->CredentialBlobSize <= out_cap) {
        memcpy(out, cred->CredentialBlob, cred->CredentialBlobSize);
        *out_len = cred->CredentialBlobSize;
        result = VAULT_OK;
    }
    if (cred->CredentialBlob) SecureZeroMemory(cred->CredentialBlob, cred->CredentialBlobSize);
    CredFree(cred);
    return result;
}

int32_t bloodcord_vault_forget(const uint8_t *name, size_t name_len) {
    wchar_t target[NAME_CAP];
    if (!wide_name(name, name_len, target)) return VAULT_FAILED;
    return CredDeleteW(target, CRED_TYPE_GENERIC, 0) ? VAULT_OK : last_fault();
}
