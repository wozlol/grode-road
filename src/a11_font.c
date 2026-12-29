#include "a11_font.h"
#include <stddef.h>
#include <string.h>

static int lookup(const a11_font_t *f, uint16_t cp) {
    int lo = 0, hi = f->count - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (f->cps[mid] == cp) return mid;
        if (f->cps[mid] < cp) lo = mid + 1; else hi = mid - 1;
    }
    return -1;
}

// The letters are kept packed (no empty rows above and below, dots end to end), this puts one back into whole rows.
static __thread uint8_t rows[32 * 2];
const uint8_t *a11_font_glyph(const a11_font_t *f, uint16_t cp) {
    if (cp == 0x7F) cp = 0x2302;   // the game's one byte for the house sign beside the home town
    int i = lookup(f, cp);
    if (i < 0) i = lookup(f, '?');
    if (i < 0) return NULL;
    const uint8_t *g = f->data + (size_t)f->offs[i] * 2;
    int top = g[0], n = g[1], w = f->w, rb = f->row_bytes;
    const uint8_t *d = g + 2;
    memset(rows, 0, (size_t)f->h * rb);
    unsigned bit = 0;
    for (int r = top; r < top + n && r < f->h; r++) {
        unsigned v = 0;
        for (int x = 0; x < w; x++, bit++) v = (v << 1) | ((d[bit >> 3] >> (7 - (bit & 7))) & 1);
        v <<= 8 * rb - w;
        if (rb == 2) { rows[r * 2] = (uint8_t)(v >> 8); rows[r * 2 + 1] = (uint8_t)v; } else rows[r] = (uint8_t)v;
    }
    return rows;
}

const a11_font_t *a11_font_get(int size_index, bool bold) {
    if (size_index < 0 || size_index >= A11_FONT_SIZES) size_index = 0;
    return &A11_FONTS[size_index * 2 + (bold ? 1 : 0)];
}
