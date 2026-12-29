// Grode Road on SDL2 with OpenGL ES 2: Linux handhelds (PortMaster) and the web (Emscripten).
// Included by groderoad.c in place of the cyberdeck's headers. The functions are in gr_sdl.inc.
#pragma once
#include <SDL2/SDL.h>
#include <time.h>

static void *xalloc(size_t n) { return calloc(1, n); }
static void *ialloc(size_t n) { return calloc(1, n); }
static bool kdown(uint16_t c);
static int32_t settings_get(const char *k, int32_t d);
static void settings_set(const char *k, int32_t v);
static uint32_t entropy(void) { return (uint32_t)time(NULL) ^ (uint32_t)SDL_GetPerformanceCounter(); }

// The canvas (text, menus, sky) is drawn on the main chip and laid over the 3D view.
// Two canvas values are not colors: clear shows the 3D view, dim shows it darkened.
#define KEY_CLEAR 0x0020
#define KEY_DIM 0x0040

// The 3D view, drawn by the graphics chip. Points are canvas pixels, w is 1 over the distance.
static void gl_poly(const float *sx, const float *sy, const float *sw, int n, uint16_t col, int bias);
static void gl_poly_tex(const float *sx, const float *sy, const float *sw, const float *tu, const float *tv, const float *ts, const float *ta, int n, uint16_t col, int bias);
static void gl_glow(float sx, float sy, float r, float w, int cr, int cg, int cb, float sq);
static void gl_flare(float sx, float sy, float len, float th, float w, int cr, int cg, int cb);
static void gl_poly_add(const float *sx, const float *sy, const float *sw, int n, const float *wt);
static void gl_photo(const float *sx, const float *sy, const float *sw, int idx, int r, int g, int b, float fog, int bias);
static int sign_slot(const char *s, uint16_t bg, uint16_t fg, uint16_t edge, float aspect);
static void gl_sign(const float *sx, const float *sy, const float *sw, int slot, int r, int g, int b, float fog, int bias);
static void gl_soft(float sx, float sy, float r, float w, int cr, int cg, int cb, float a);
static void gl_line(float x0, float y0, float w0, float x1, float y1, float w1, uint16_t col, int bias);
static void gl_square(float sx, float sy, float h, float w, uint16_t col, bool see_through);
static void gl_bg_take(void);
static void gl_flash(int a);
static void gl_glass(float x0, float y0, float x1, float y1, int style);
static void gl_title(float cx, float y, float w);
static void gl_paused(float cx, float y, float h);
#include "gr_title.h"
#include "gr_paused.h"
static void gl_hud_tri(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t col);
static void draw_ctrl_page(void);
static void ctrl_key(uint16_t c);
static int ct_row, ct_wait;
static bool tc_on;   // the touch buttons are showing
static float touch_steer;   // the touch stick: -1 full left to 1 full right, 0 when not touched
