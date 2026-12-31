// Discord's login page in a window, for weblogin.blood.
#ifndef BLOODCORD_WEB_H
#define BLOODCORD_WEB_H
#include <stddef.h>
#include <stdint.h>

enum { WEB_OK = 0, WEB_CLOSED = 1, WEB_UNSUPPORTED = 2, WEB_NO_RUNTIME = 3, WEB_FAILED = 4 };

// Opens `site` + `page` in a window and waits until the page itself makes a signed-in request
// under `site` + "/api/", whose Authorization goes to `out`, or until the window is closed.
// The window shows no other site.
int32_t bloodcord_web_login(const uint8_t *site, size_t site_len, const uint8_t *page, size_t page_len,
                            uint8_t *out, size_t out_cap, uint64_t *out_len);
// Closes the window if one is open. From any thread. After `for_good`, none opens again.
void bloodcord_web_close(uint32_t for_good);
#endif
