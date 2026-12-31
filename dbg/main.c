#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "web.h"
int main(int c, char **v) {
    (void)c;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    uint8_t out[512]; uint64_t n = 0;
    int r = bloodcord_web_login((uint8_t *)v[1], strlen(v[1]), (uint8_t *)v[2], strlen(v[2]), out, 512, &n);
    printf("result %d len %llu\n", r, (unsigned long long)n);
    return 0;
}
