// No web view is wired here yet.
#include "web.h"

int32_t bloodcord_web_login(const uint8_t *site, size_t site_len, const uint8_t *page, size_t page_len,
                            uint8_t *out, size_t out_cap, uint64_t *out_len) {
    (void)site; (void)site_len; (void)page; (void)page_len; (void)out; (void)out_cap;
    *out_len = 0;
    return WEB_UNSUPPORTED;
}

void bloodcord_web_close(uint32_t for_good) { (void)for_good; }
