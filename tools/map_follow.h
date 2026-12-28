/* SPDX-License-Identifier: MIT */
/* What `map_install --follow` reads out of bluetoothd's log. Pure parsing, so
 * tests/hosttest.c can feed it lines. A scan result looks like this, shortened:
 *
 *   Found device "<private>" Public AA:BB:CC:DD:EE:FF ... MFR Data: 4C 00 10 07 6D 1F D1 FE 32 ...
 *
 * bluetoothd has already resolved the advertiser, so the address is the
 * device's identity, and the raw data still carries the NearbyInfo auth tag. */
#pragma once

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* "AA:BB:CC:DD:EE:FF", most significant byte first. */
static inline int mfParseAddr(const char *s, uint8_t out[6])
{
    unsigned v[6];
    if (sscanf(s, "%2x:%2x:%2x:%2x:%2x:%2x", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) != 6)
        return 0;
    for (int i = 0; i < 6; i++) out[i] = (uint8_t)v[i];
    return 1;
}

/* The auth tag (six hex digits) of the NearbyInfo TLV in "MFR Data: 4C 00 ...":
 * type 0x10, length, two flag bytes, then the three bytes of the tag. */
static inline int mfNearbyTag(const char *line, char tag[7])
{
    static const char key[] = "MFR Data: 4C 00 ";
    const char *m = strstr(line, key);
    unsigned b[64];
    int n = 0;

    if (m == NULL) return 0;
    m += sizeof(key) - 1;
    while (n < 64) {
        unsigned v;
        int used = 0;
        if (sscanf(m, "%2x%n", &v, &used) != 1 || used != 2) break;
        b[n++] = v;
        m += 2;
        if (*m != ' ') break;
        m++;
    }
    for (int i = 0; i + 1 < n; i += 2 + (int)b[i + 1]) {        /* type, length, value */
        if (b[i] != 0x10 || b[i + 1] < 5) continue;
        if (i + 7 > n) return 0;                                /* cut short */
        snprintf(tag, 7, "%02x%02x%02x", b[i + 4], b[i + 5], b[i + 6]);
        return 1;
    }
    return 0;
}

/* One log line: 1 with the identity and its current tag. The word can also be
 * part of the device's name, so look on until an address follows it. */
static inline int mfFoundDevice(const char *line, uint8_t identity[6], char tag[7])
{
    for (const char *p = strstr(line, " Public "); p != NULL; p = strstr(p + 1, " Public "))
        if (mfParseAddr(p + 8, identity)) return mfNearbyTag(line, tag);
    return 0;
}
