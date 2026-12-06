/* Tiny number formatting (no printf: newlib-nano printf alone costs ~1.5 KB of flash). */
#pragma once
#include <stdint.h>

/* Each writes a NUL-terminated string into buf and returns its length. */
int fmt_u32(char *buf, uint32_t v);          /* buf >= 11 bytes, decimal          */
int fmt_hex32(char *buf, uint32_t v);        /* buf >= 11 bytes, "0x" + 8 digits  */
/* Parses a decimal or 0x-prefixed hex number; returns 0 on success, -1 on error. */
int parse_u32(const char *s, uint32_t *out);
