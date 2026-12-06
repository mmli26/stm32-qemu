#include "fmt.h"

int fmt_u32(char *buf, uint32_t v)
{
    char tmp[10];
    int n = 0, i = 0;
    do { tmp[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n) buf[i++] = tmp[--n];
    buf[i] = '\0';
    return i;
}

int fmt_hex32(char *buf, uint32_t v)
{
    static const char digits[] = "0123456789abcdef";
    buf[0] = '0';
    buf[1] = 'x';
    for (int i = 0; i < 8; i++)
        buf[2 + i] = digits[(v >> (28 - 4 * i)) & 0xFu];
    buf[10] = '\0';
    return 10;
}

int parse_u32(const char *s, uint32_t *out)
{
    uint32_t v = 0, base = 10;
    if (!s || !*s) return -1;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        base = 16;
        s += 2;
        if (!*s) return -1;
    }
    for (; *s; s++) {
        uint32_t d;
        if (*s >= '0' && *s <= '9')                    d = (uint32_t)(*s - '0');
        else if (base == 16 && *s >= 'a' && *s <= 'f') d = (uint32_t)(*s - 'a' + 10);
        else if (base == 16 && *s >= 'A' && *s <= 'F') d = (uint32_t)(*s - 'A' + 10);
        else return -1;
        if (v > (0xFFFFFFFFu - d) / base) return -1;   /* overflow */
        v = v * base + d;
    }
    *out = v;
    return 0;
}
