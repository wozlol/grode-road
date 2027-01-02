// Grode Road on SDL2 with OpenGL ES 2 (WebGL in a browser). Included by gr_main.inc when SDLGL is set.
// The game draws its canvas (sky, text, menus) on the main chip at about 320 by 240. The 3D faces are collected in
// batches and drawn by the graphics chip at the full screen size, with a depth buffer, then the canvas is laid on top.

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#include <GLES2/gl2.h>
#else
#define SDL_USE_BUILTIN_OPENGL_DEFINITIONS 1
#include <dirent.h>
#include <sys/stat.h>
#include <strings.h>
#include <ctype.h>
#include <SDL2/SDL_opengles2.h>
// Every GL function is looked up at start, so the game needs no GL library at build time and runs on any GL ES 2 driver.
#define GLFUNCS \
    X(GLuint, glCreateShader, (GLenum)) X(void, glShaderSource, (GLuint, GLsizei, const GLchar *const *, const GLint *)) \
    X(void, glCompileShader, (GLuint)) X(void, glGetShaderiv, (GLuint, GLenum, GLint *)) X(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) \
    X(GLuint, glCreateProgram, (void)) X(void, glAttachShader, (GLuint, GLuint)) X(void, glBindAttribLocation, (GLuint, GLuint, const GLchar *)) \
    X(void, glLinkProgram, (GLuint)) X(void, glGetProgramiv, (GLuint, GLenum, GLint *)) X(void, glUseProgram, (GLuint)) \
    X(GLint, glGetUniformLocation, (GLuint, const GLchar *)) X(void, glUniform2f, (GLint, GLfloat, GLfloat)) X(void, glUniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat)) X(void, glUniform1i, (GLint, GLint)) \
    X(void, glGenBuffers, (GLsizei, GLuint *)) X(void, glBindBuffer, (GLenum, GLuint)) X(void, glBufferData, (GLenum, GLsizeiptr, const void *, GLenum)) \
    X(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *)) X(void, glEnableVertexAttribArray, (GLuint)) X(void, glDisableVertexAttribArray, (GLuint)) \
    X(void, glDrawArrays, (GLenum, GLint, GLsizei)) X(void, glGenTextures, (GLsizei, GLuint *)) X(void, glBindTexture, (GLenum, GLuint)) \
    X(void, glTexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *)) X(void, glTexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *)) X(void, glTexParameteri, (GLenum, GLenum, GLint)) \
    X(void, glActiveTexture, (GLenum)) X(void, glViewport, (GLint, GLint, GLsizei, GLsizei)) X(void, glClearColor, (GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void, glClear, (GLbitfield)) X(void, glEnable, (GLenum)) X(void, glDisable, (GLenum)) X(void, glDepthFunc, (GLenum)) X(void, glDepthMask, (GLboolean)) \
    X(void, glBlendFunc, (GLenum, GLenum)) X(void, glStencilFunc, (GLenum, GLint, GLuint)) X(void, glStencilOp, (GLenum, GLenum, GLenum)) \
    X(void, glLineWidth, (GLfloat)) X(void, glPixelStorei, (GLenum, GLint)) X(const GLubyte *, glGetString, (GLenum)) \
    X(void, glReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *)) X(void, glGetIntegerv, (GLenum, GLint *)) X(void, glGetFloatv, (GLenum, GLfloat *)) \
    X(void, glCopyTexSubImage2D, (GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei)) X(void, glUniform1f, (GLint, GLfloat)) X(void, glUniform3f, (GLint, GLfloat, GLfloat, GLfloat))
#define X(ret, name, args) static ret(GL_APIENTRY *p_##name) args;
GLFUNCS
#undef X
#define glCreateShader p_glCreateShader
#define glShaderSource p_glShaderSource
#define glCompileShader p_glCompileShader
#define glGetShaderiv p_glGetShaderiv
#define glGetShaderInfoLog p_glGetShaderInfoLog
#define glCreateProgram p_glCreateProgram
#define glAttachShader p_glAttachShader
#define glBindAttribLocation p_glBindAttribLocation
#define glLinkProgram p_glLinkProgram
#define glGetProgramiv p_glGetProgramiv
#define glUseProgram p_glUseProgram
#define glGetUniformLocation p_glGetUniformLocation
#define glUniform2f p_glUniform2f
#define glUniform4f p_glUniform4f
#define glUniform1i p_glUniform1i
#define glGenBuffers p_glGenBuffers
#define glBindBuffer p_glBindBuffer
#define glBufferData p_glBufferData
#define glVertexAttribPointer p_glVertexAttribPointer
#define glEnableVertexAttribArray p_glEnableVertexAttribArray
#define glDisableVertexAttribArray p_glDisableVertexAttribArray
#define glDrawArrays p_glDrawArrays
#define glGenTextures p_glGenTextures
#define glBindTexture p_glBindTexture
#define glTexImage2D p_glTexImage2D
#define glTexSubImage2D p_glTexSubImage2D
#define glTexParameteri p_glTexParameteri
#define glActiveTexture p_glActiveTexture
#define glViewport p_glViewport
#define glClearColor p_glClearColor
#define glClear p_glClear
#define glEnable p_glEnable
#define glDisable p_glDisable
#define glDepthFunc p_glDepthFunc
#define glDepthMask p_glDepthMask
#define glBlendFunc p_glBlendFunc
#define glStencilFunc p_glStencilFunc
#define glStencilOp p_glStencilOp
#define glLineWidth p_glLineWidth
#define glPixelStorei p_glPixelStorei
#define glGetString p_glGetString
#define glReadPixels p_glReadPixels
#define glGetIntegerv p_glGetIntegerv
#define glGetFloatv p_glGetFloatv
#define glCopyTexSubImage2D p_glCopyTexSubImage2D
#define glUniform1f p_glUniform1f
#define glUniform3f p_glUniform3f
static bool gl_load(void) {
    bool ok = true;
#define X(ret, name, args) p_##name = (ret(GL_APIENTRY *) args)SDL_GL_GetProcAddress(#name); if (!p_##name) { SDL_Log("missing %s", #name); ok = false; }
    GLFUNCS
#undef X
    return ok;
}
#endif

// ---------- batches of 3D faces
typedef struct { float x, y, z; uint8_t r, g, b, a; } GV;
typedef struct { GV *v; int n, cap; } Batch;
enum { BT_SOLID, BT_LINE, BT_SEE, BT_ADD, BT_HUD, BT_GLASS, BT_GLOW, BT_SOFT, BT_TOUCH, BT_N };   // BT_TOUCH: the touch buttons, see-through over everything   // BT_SOFT: soft round puffs of smoke, dust and spray, blended over what is behind   // BT_GLOW: soft glows and flares, added to what is behind   // BT_GLASS: the HUD glass panels, under the canvas text   // BT_HUD: sharp shapes over everything, at the full screen resolution
static Batch bat[BT_N];
static int scr_w = 640, scr_h = 480;   // the screen in pixels
#define RW_MIN 240
#define RW_MAX 720   // the canvas is 240 tall and 240 to 720 wide, square to three times as wide
static GLuint prog_c, prog_t, vbo, tex_bg, tex_ov;
static GLint u_sc_c, u_tex;
static bool bg_have;
static int flash_a;
static uint16_t *bg_buf;

static inline GV *bat_room(Batch *b, int k) {
    if (b->n + k > b->cap) { b->cap = (b->n + k) * 2; b->v = realloc(b->v, sizeof(GV) * (size_t)b->cap); }
    GV *p = b->v + b->n;
    b->n += k;
    return p;
}
// Depth: the graphics chip keeps a number per pixel, smaller is nearer. w (1 over the distance) times the near distance is 1
// at the near plane and falls toward 0 far away. bias moves a face nearer in steps of 1/2048 of its distance, like the cyberdeck's.
static inline float zdepth(float w, int bias) {
    float d = w * (1.0f + bias * (1.0f / 2048.0f)) * NEAR_Z;
    if (d > 1) d = 1;
    return 1.0f - 2.0f * d;
}
static inline void gv_set(GV *v, float x, float y, float z, uint16_t c, uint8_t a) {
    v->x = x; v->y = y; v->z = z;
    v->r = (uint8_t)(((c >> 11) & 31) * 255 / 31); v->g = (uint8_t)(((c >> 5) & 63) * 255 / 63); v->b = (uint8_t)((c & 31) * 255 / 31); v->a = a;
}
static void gl_poly(const float *sx, const float *sy, const float *sw, int n, uint16_t col, int bias) {
    GV *v = bat_room(&bat[BT_SOLID], (n - 2) * 3);
    for (int t = 0; t < n - 2; t++) {
        int idx[3] = {0, t + 1, t + 2};
        for (int k = 0; k < 3; k++) gv_set(v++, sx[idx[k]], sy[idx[k]], zdepth(sw[idx[k]], bias), col, 255);
    }
}
// Textured faces: the depth w goes to the graphics chip too so patterns stay true in perspective. The pattern position
// is cut back by whole 64 m steps, every pattern repeats on 64 m, so far from the start there is no loss of detail.
typedef struct { float x, y, z, w, u, v, k, s; uint8_t r, g, b, a, ar, ag, ab, sp; } TXV;
static TXV *txv;
static int txn, txcap;
static void gl_poly_tex(const float *sx, const float *sy, const float *sw, const float *tu, const float *tv, const float *ts, const float *ta, int n, uint16_t col, int bias) {
    int need = (n - 2) * 3;
    if (txn + need > txcap) { txcap = (txn + need) * 2; txv = realloc(txv, sizeof(TXV) * (size_t)txcap); }
    float u0 = floorf(tu[0] / 64) * 64, v0 = floorf(tv[0] / 64) * 64;
    uint8_t r = (uint8_t)(((col >> 11) & 31) * 255 / 31), g = (uint8_t)(((col >> 5) & 63) * 255 / 63), b = (uint8_t)((col & 31) * 255 / 31);
    uint16_t a = tx_acc;
    uint8_t ar = (uint8_t)(((a >> 11) & 31) * 255 / 31), ag = (uint8_t)(((a >> 5) & 63) * 255 / 63), ab = (uint8_t)((a & 31) * 255 / 31);
    for (int t = 0; t < n - 2; t++) {
        int idx[3] = {0, t + 1, t + 2};
        for (int k = 0; k < 3; k++) {
            int i = idx[k];
            TXV *q = &txv[txn++];
            q->x = sx[i]; q->y = sy[i]; q->z = zdepth(sw[i], bias); q->w = 1.0f / sw[i];
            q->u = tu[i] - u0; q->v = tv[i] - v0; q->k = tx_kind + tx_anim * 0.1f; q->s = tx_scale;
            q->r = r; q->g = g; q->b = b; q->a = (uint8_t)(fminf(1, fmaxf(0, ta[i])) * 255);
            q->ar = ar; q->ag = ag; q->ab = ab; q->sp = (uint8_t)(fminf(1, fmaxf(0, ts[i])) * 255);
        }
    }
}
static const char *VS_PH, *FS_PH;
#define SG_W 512
#define SG_H 128
#define SG_N 16
static GLuint tex_sign;   // the sheet of words on signs
static GLuint prog_ph, tex_ph;
static GLint u_sc_ph, u_tex_ph, u_fog_ph;
static void gvc(GV *v, float x, float y, int r, int g, int b, int a);
// A soft disc of light: full color in the middle fading to nothing at the rim. sq is how far out the middle stays full, 0 to 1.
static void gl_glow(float sx, float sy, float r, float w, int cr, int cg, int cb, float sq) {
    if (r < 0.5f || sx + r < 0 || sx - r > RW || sy + r < 0 || sy - r > RH) return;
    { float k = fmaxf(0.2f, bloom_k()); cr = (int)(cr * k); cg = (int)(cg * k); cb = (int)(cb * k); }   // with bloom off a faint light is left, so lamps still show
    cr = cr > 255 ? 255 : cr; cg = cg > 255 ? 255 : cg; cb = cb > 255 ? 255 : cb;
    const int N = 12;
    GV *v = bat_room(&bat[BT_GLOW], N * 9);
    float z = zdepth(w, 8), ri = r * sq;
    for (int i = 0; i < N; i++) {
        float a0 = i * 6.2832f / N, a1 = (i + 1) * 6.2832f / N, c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        float ax = sx + c0 * ri, ay = sy + s0 * ri, bx = sx + c1 * ri, by = sy + s1 * ri, ox = sx + c0 * r, oy = sy + s0 * r, px = sx + c1 * r, py = sy + s1 * r;
        gvc(v++, sx, sy, cr, cg, cb, 255); gvc(v++, ax, ay, cr, cg, cb, 255); gvc(v++, bx, by, cr, cg, cb, 255);
        gvc(v++, ax, ay, cr, cg, cb, 255); gvc(v++, ox, oy, 0, 0, 0, 255); gvc(v++, px, py, 0, 0, 0, 255);
        gvc(v++, ax, ay, cr, cg, cb, 255); gvc(v++, px, py, 0, 0, 0, 255); gvc(v++, bx, by, cr, cg, cb, 255);
        v[-9].z = v[-8].z = v[-7].z = v[-6].z = v[-5].z = v[-4].z = v[-3].z = v[-2].z = v[-1].z = z;
    }
}
// A flare: a thin streak of light across a bright point, brightest in the middle, gone at the ends.
static void gl_flare(float sx, float sy, float len, float th, float w, int cr, int cg, int cb) {
    if (sy + th < 0 || sy - th > RH || gx[GX_BLOOM] == 0) return;
    { float k = bloom_k(); cr = (int)(cr * k); cg = (int)(cg * k); cb = (int)(cb * k); }
    GV *v = bat_room(&bat[BT_GLOW], 12);
    float z = zdepth(w, 8);
    for (int s = -1; s <= 1; s += 2) {
        float ex = sx + s * len;
        gvc(v++, sx, sy - th, cr, cg, cb, 255); gvc(v++, ex, sy, 0, 0, 0, 255); gvc(v++, sx, sy, cr, cg, cb, 255);
        gvc(v++, sx, sy, cr, cg, cb, 255); gvc(v++, ex, sy, 0, 0, 0, 255); gvc(v++, sx, sy + th, cr, cg, cb, 255);
        for (int k = 1; k <= 6; k++) v[-k].z = z;
    }
}
static void gl_poly_add(const float *sx, const float *sy, const float *sw, int n, const float *wt) {   // wt: how much light at each corner, or all of it
    int r = add_r * 8, g = add_g * 4, b = add_b * 8;
    uint16_t c = rgb565(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
    GV *v = bat_room(&bat[BT_ADD], (n - 2) * 3);
    for (int t = 0; t < n - 2; t++) {
        int idx[3] = {0, t + 1, t + 2};
        for (int k = 0; k < 3; k++) {
            int i = idx[k];
            if (wt) { float w = fmaxf(0, wt[i]); int rr = (int)(r * w), gg = (int)(g * w), bb = (int)(b * w); gvc(v, sx[i], sy[i], rr > 255 ? 255 : rr, gg > 255 ? 255 : gg, bb > 255 ? 255 : bb, 255); v->z = zdepth(sw[i], 0); v++; }
            else gv_set(v++, sx[i], sy[i], zdepth(sw[i], 0), c, 255);
        }
    }
}
// A soft round puff: a color fading to nothing at the rim, blended over what is behind. a is how solid its middle is, 0 to 1.
static void gl_soft(float sx, float sy, float r, float w, int cr, int cg, int cb, float a) {
    if (r < 0.5f || a < 0.01f || sx + r < 0 || sx - r > RW || sy + r < 0 || sy - r > RH) return;
    cr = cr > 255 ? 255 : cr < 0 ? 0 : cr; cg = cg > 255 ? 255 : cg < 0 ? 0 : cg; cb = cb > 255 ? 255 : cb < 0 ? 0 : cb;
    const int N = 10;
    GV *v = bat_room(&bat[BT_SOFT], N * 9);
    float z = zdepth(w, 0), ri = r * 0.4f;
    int A = (int)(fminf(1, a) * 255), Am = (int)(fminf(1, a) * 150);
    for (int i = 0; i < N; i++) {
        float a0 = i * 6.2832f / N, a1 = (i + 1) * 6.2832f / N, c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        float ax = sx + c0 * ri, ay = sy + s0 * ri, bx = sx + c1 * ri, by = sy + s1 * ri, ox = sx + c0 * r, oy = sy + s0 * r, px = sx + c1 * r, py = sy + s1 * r;
        gvc(v++, sx, sy, cr, cg, cb, A); gvc(v++, ax, ay, cr, cg, cb, Am); gvc(v++, bx, by, cr, cg, cb, Am);
        gvc(v++, ax, ay, cr, cg, cb, Am); gvc(v++, ox, oy, cr, cg, cb, 0); gvc(v++, px, py, cr, cg, cb, 0);
        gvc(v++, ax, ay, cr, cg, cb, Am); gvc(v++, px, py, cr, cg, cb, 0); gvc(v++, bx, by, cr, cg, cb, Am);
        for (int k = 1; k <= 9; k++) v[-k].z = z;
    }
}
static void gl_hud_tri(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t col) {
    GV *v = bat_room(&bat[BT_HUD], 3);
    gv_set(v, x0, y0, 0, col, 255); gv_set(v + 1, x1, y1, 0, col, 255); gv_set(v + 2, x2, y2, 0, col, 255);
}
// A HUD panel of glass like an old Windows Vista window: chamfered corners, a dark rim, a top to bottom gradient,
// a bright shine over the upper half, a thin light line along the top and a soft glow at the foot. Style 0 black, 1 gray, 2 beige.
static void gvc(GV *v, float x, float y, int r, int g, int b, int a) { v->x = x; v->y = y; v->z = 0; v->r = (uint8_t)r; v->g = (uint8_t)g; v->b = (uint8_t)b; v->a = (uint8_t)a; }
static void glass_oct(float x0, float y0, float x1, float y1, float c, const int *top, const int *bot) {
    float px[8] = {x0 + c, x1 - c, x1, x1, x1 - c, x0 + c, x0, x0}, py[8] = {y0, y0, y0 + c, y1 - c, y1, y1, y1 - c, y0 + c};
    float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f;
    GV *v = bat_room(&bat[BT_GLASS], 24);
    for (int i = 0; i < 8; i++) {
        int j = (i + 1) & 7;
        float ys[3] = {cy, py[i], py[j]}, xs[3] = {cx, px[i], px[j]};
        for (int k = 0; k < 3; k++) {
            float t = (ys[k] - y0) / (y1 - y0 + 1e-3f);
            gvc(v++, xs[k], ys[k], (int)(top[0] + (bot[0] - top[0]) * t), (int)(top[1] + (bot[1] - top[1]) * t), (int)(top[2] + (bot[2] - top[2]) * t), (int)(top[3] + (bot[3] - top[3]) * t));
        }
    }
}
static void glass_quad(float x0, float y0, float x1, float y1, const int *top, const int *bot) {
    GV *v = bat_room(&bat[BT_GLASS], 6);
    gvc(v, x0, y0, top[0], top[1], top[2], top[3]); gvc(v + 1, x1, y0, top[0], top[1], top[2], top[3]); gvc(v + 2, x1, y1, bot[0], bot[1], bot[2], bot[3]);
    gvc(v + 3, x0, y0, top[0], top[1], top[2], top[3]); gvc(v + 4, x1, y1, bot[0], bot[1], bot[2], bot[3]); gvc(v + 5, x0, y1, bot[0], bot[1], bot[2], bot[3]);
}
static void gl_glass(float x0, float y0, float x1, float y1, int style) {
    static const int TOP[3][4] = {{58, 62, 74, 190}, {158, 162, 172, 180}, {230, 216, 188, 190}}, BOT[3][4] = {{4, 4, 8, 205}, {66, 68, 78, 200}, {146, 128, 100, 210}};
    static const int RIM[4] = {0, 0, 0, 200}, SH0[4] = {255, 255, 255, 105}, SH1[4] = {255, 255, 255, 18}, LN[4] = {255, 255, 255, 150}, GL0[4] = {255, 255, 255, 0};
    int GL1[4] = {style == 2 ? 255 : 150, style == 2 ? 240 : 200, style == 2 ? 200 : 255, 60};
    float h = y1 - y0;
    glass_oct(x0, y0, x1, y1, 2.2f, RIM, RIM);
    glass_oct(x0 + 0.6f, y0 + 0.6f, x1 - 0.6f, y1 - 0.6f, 1.8f, TOP[style], BOT[style]);
    glass_quad(x0 + 1.4f, y0 + 1.0f, x1 - 1.4f, y0 + h * 0.48f, SH0, SH1);   // the shine on the upper half
    glass_quad(x0 + 2.2f, y0 + 0.7f, x1 - 2.2f, y0 + 1.2f, LN, LN);           // the light line along the top
    glass_quad(x0 + 2.0f, y1 - h * 0.35f, x1 - 2.0f, y1 - 0.8f, GL0, GL1);    // the glow at the foot
}
static void gl_line(float x0, float y0, float w0, float x1, float y1, float w1, uint16_t col, int bias) {
    GV *v = bat_room(&bat[BT_LINE], 2);
    gv_set(v, x0, y0, zdepth(w0, bias), col, 255);
    gv_set(v + 1, x1, y1, zdepth(w1, bias), col, 255);
}
static void gl_square(float sx, float sy, float h, float w, uint16_t col, bool see_through) {
    Batch *b = &bat[see_through ? BT_SEE : BT_SOLID];
    GV *v = bat_room(b, 6);
    float z = zdepth(w, 0);
    uint8_t a = see_through ? 128 : 255;
    float x0 = sx - h, x1 = sx + h, y0 = sy - h, y1 = sy + h;
    gv_set(v++, x0, y0, z, col, a); gv_set(v++, x1, y0, z, col, a); gv_set(v++, x1, y1, z, col, a);
    gv_set(v++, x0, y0, z, col, a); gv_set(v++, x1, y1, z, col, a); gv_set(v++, x0, y1, z, col, a);
}
static void gl_dim_quad(float w, uint8_t a) {   // a dark see-through sheet over the whole view at depth w: what is behind it dims, what is nearer stays bright
    GV *v = bat_room(&bat[BT_SEE], 6);
    float z = zdepth(w, bias_add);
    float x0 = 0, y0 = 0, x1 = RW, y1 = RH;
    uint16_t c = rgb565(6, 8, 14);   // nearly black, a touch of blue
    gv_set(v++, x0, y0, z, c, a); gv_set(v++, x1, y0, z, c, a); gv_set(v++, x1, y1, z, c, a);
    gv_set(v++, x0, y0, z, c, a); gv_set(v++, x1, y1, z, c, a); gv_set(v++, x0, y1, z, c, a);
}
static void canvas_clear(void) { for (int i = 0; i < RW * RH; i++) fb[i] = KEY_CLEAR; }
static void gl_bg_take(void) { memcpy(bg_buf, fb, (size_t)RW * RH * 2); bg_have = true; canvas_clear(); }
static void gl_flash(int a) { flash_a = a; }

// ---------- shaders
static const char *VS_C =
    "attribute vec3 a_p; attribute vec4 a_c; uniform vec2 u_sc; varying vec4 v_c;\n"
    "void main() { gl_Position = vec4(a_p.x * u_sc.x - 1.0, 1.0 - a_p.y * u_sc.y, a_p.z, 1.0); v_c = a_c; }\n";
static const char *FS_C =
    "#ifdef GL_ES\nprecision mediump float;\n#endif\nvarying vec4 v_c;\nvoid main() { gl_FragColor = v_c; }\n";
static const char *VS_T =
    "attribute vec3 a_p; varying vec2 v_t;\n"
    "void main() { gl_Position = vec4(a_p.xy, 0.0, 1.0); v_t = vec2(a_p.x * 0.5 + 0.5, 0.5 - a_p.y * 0.5); }\n";
static const char *FS_T =   // the two key values: clear shows what is under, dim darkens it
    "#ifdef GL_ES\nprecision mediump float;\n#endif\nvarying vec2 v_t; uniform sampler2D u_tex;\n"
    "void main() { vec4 c = texture2D(u_tex, v_t);\n"
    "  if (c.r < 0.004 && c.b < 0.004) { if (abs(c.g - 0.0159) < 0.006) discard; if (abs(c.g - 0.0317) < 0.006) { gl_FragColor = vec4(0.0, 0.0, 0.0, 0.6); return; } }\n"
    "  gl_FragColor = vec4(c.rgb, 1.0); }\n";
// Neon Text bloom: the canvas again, blurred over 12 points around each pixel, bright colors only, added on top.
static const char *FS_G =
    "#ifdef GL_ES\nprecision mediump float;\n#endif\nvarying vec2 v_t; uniform sampler2D u_tex; uniform vec2 u_px;\n"
    "vec3 tap(vec2 o, float w) { vec4 c = texture2D(u_tex, v_t + o * u_px); if (c.r < 0.004 && c.b < 0.004 && c.g < 0.04) return vec3(0.0); float l = max(c.r, max(c.g, c.b)), m = min(c.r, min(c.g, c.b));\n"
    "  vec3 h = l - m < 0.15 ? vec3(0.45, 0.85, 1.0) * l : c.rgb; return h * l * l * w; }\n"   // white glows neon cyan
    "void main() { vec3 s = tap(vec2(1.5, 0.0), 0.5) + tap(vec2(-1.5, 0.0), 0.5) + tap(vec2(0.0, 1.5), 0.5) + tap(vec2(0.0, -1.5), 0.5)\n"
    "  + tap(vec2(1.8, 1.8), 0.8) + tap(vec2(-1.8, 1.8), 0.8) + tap(vec2(1.8, -1.8), 0.8) + tap(vec2(-1.8, -1.8), 0.8)\n"
    "  + tap(vec2(3.2, 0.0), 0.6) + tap(vec2(-3.2, 0.0), 0.6) + tap(vec2(0.0, 3.2), 0.6) + tap(vec2(0.0, -3.2), 0.6)\n"
    "  + tap(vec2(4.0, 3.0), 0.35) + tap(vec2(-4.0, 3.0), 0.35) + tap(vec2(4.0, -3.0), 0.35) + tap(vec2(-4.0, -3.0), 0.35);\n"
    "  s = mix(vec3(dot(s, vec3(0.333))), s, 1.7); gl_FragColor = vec4(max(s, 0.0) * 0.24, 1.0); }\n";
// The patterns. 1 to 19 are cloth for Fabric, 20 to 35 are surfaces for Realistic. Each fades out before it is fine enough to shimmer.
static const char *VS_X =
    "attribute vec4 a_p; attribute vec4 a_c; attribute vec4 a_a; attribute vec4 a_t; uniform vec2 u_sc; uniform vec4 u_k;\n"
    "varying vec4 v_c; varying vec4 v_a; varying vec4 v_t; varying float v_px;\n"
    "void main() { float w = a_p.w; gl_Position = vec4((a_p.x * u_sc.x - 1.0) * w, (1.0 - a_p.y * u_sc.y) * w, a_p.z * w, w);\n"
    "  v_c = a_c; v_a = a_a; v_t = a_t; v_px = w * u_k.x; }\n";
static const char *FS_X =
    "#ifdef GL_ES\n#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n#endif\n"
    "varying vec4 v_c; varying vec4 v_a; varying vec4 v_t; varying float v_px; uniform vec4 u_k;\n"
    "float P0; float px;\n"
    "float h(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }\n"
    "float vn(vec2 p, float f) { vec2 q = p * f; vec2 i = floor(q); vec2 u = fract(q); u = u * u * (3.0 - 2.0 * u); float P = P0 * f;\n"
    "  vec2 a = mod(i, P); vec2 b = mod(i + 1.0, P);\n"
    "  return mix(mix(h(a), h(vec2(b.x, a.y)), u.x), mix(h(vec2(a.x, b.y)), h(b), u.x), u.y); }\n"
    "float hc(vec2 p, float f) { return h(mod(floor(p * f), P0 * f)); }\n"
    "vec3 hue(float t) { return clamp(abs(mod(t * 6.0 + vec3(0.0, 4.0, 2.0), 6.0) - 3.0) - 1.0, 0.0, 1.0); }\n"
    "vec2 vor(vec2 p, float f) { vec2 q = p * f; vec2 i = floor(q); vec2 u = fract(q); float P = P0 * f; float d1 = 9.0; float d2 = 9.0;\n"
    "  for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 o = vec2(float(x), float(y)); vec2 c = mod(i + o, P); vec2 r = o + vec2(h(c), h(c + 7.7)) * 0.8 + 0.1 - u; float d = length(r);\n"
    "    if (d < d1) { d2 = d1; d1 = d; } else if (d < d2) d2 = d; } return vec2(d1, d2); }\n"
    "float fd(float f) { return clamp(2.0 - f * px * 7.0, 0.0, 1.0); }\n"
    "float sq(float x, float d, float f) { float e = min(f * px * 2.0, 0.5); float t = abs(fract(x) - 0.5) * 2.0; return smoothstep(d - e, d + e, t); }\n"
    "void main() {\n"
    "  vec2 p = v_t.xy * v_t.w; px = v_px * v_t.w; P0 = 64.0 * v_t.w;\n"
    "  float k = floor(v_t.z + 0.5); float an = floor((v_t.z - k) * 10.0 + 0.5);\n"
    "  if (an > 0.5) { float ph = h(floor(v_c.rg * 31.0 + v_a.gb * 17.0)) * 6.2832; float t = u_k.y; vec2 c = floor(p) + 0.5; vec2 dp = p - c;\n"   // a rare few breathe, ripple or pulse
    "    if (an < 1.5) p = c + dp * (1.0 + 0.16 * sin(t * 1.1 + ph));\n"
    "    else if (an < 2.5) p += normalize(dp + 0.0001) * 0.07 * sin(length(dp) * 14.0 - t * 2.2 + ph); }\n"
    "  float pat = 0.0; float acc = 0.0; float shn = 1.0; float spk = 0.0; float hm = 0.0; vec3 hcol = vec3(0.0);\n"
    "  if (k < 10.5) {\n"
    "   if (k < 1.5) { float a = sq(p.x * 2.0, 0.45, 2.0); float b = sq(p.y * 2.0, 0.45, 2.0); float l = max(1.0 - sq(p.x * 4.0, 0.1, 4.0), 1.0 - sq(p.y * 4.0, 0.1, 4.0));\n"
    "     pat = (a + b) * 0.22 - 0.22; acc = a * b * 0.75 + l * 0.5 * fd(4.0); }\n"
    "   else if (k < 2.5) { float t = sq((p.x + p.y) * 6.0, 0.5, 6.0); pat = ((t - 0.5) * 0.35 + (vn(p, 8.0) - 0.5) * 0.2) * fd(6.0); acc = (1.0 - t) * 0.25 * fd(6.0); }\n"
    "   else if (k < 3.5) { vec2 g = p * 3.0; g.x += 0.5 * mod(floor(g.y), 2.0); vec2 q = fract(g) - 0.5; float e = min(px * 6.0, 0.3);\n"
    "     float m = 1.0 - smoothstep(0.2 - e, 0.2 + e, length(q)); acc = m * fd(3.0); pat = -0.06 * m; }\n"
    "   else if (k < 4.5) { float y = p.y * 2.0 + abs(fract(p.x * 2.0) - 0.5); float s = sq(y, 0.5, 2.0); acc = s * 0.85; pat = (s - 0.5) * 0.1; }\n"
    "   else if (k < 5.5) { float r = abs(sin(6.2832 * p.x * 4.0)); pat = (sqrt(r) - 0.65) * 0.5 * fd(4.0); shn = 1.5; }\n"
    "   else if (k < 6.5) { vec2 g = p * 2.0; float c = mod(floor(g.x) + floor(g.y), 2.0); vec2 f = fract(g);\n"
    "     float m = abs(c - step(1.0, f.x + f.y) * step(abs(f.x - f.y), 0.35)); acc = m * 0.9 * fd(3.0); }\n"
    "   else if (k < 7.5) { float a = fract(p.x + p.y); float b = fract(p.x - p.y); float pf = sin(a * 3.1416) * sin(b * 3.1416); pat = (pf - 0.6) * 0.5;\n"
    "     float st = (1.0 - smoothstep(0.0, 0.04 + px * 2.0, min(min(a, 1.0 - a), min(b, 1.0 - b)))) * step(0.5, fract(p.x * 8.0)) * fd(8.0); acc = st; shn = 0.5 + pf; }\n"
    "   else if (k < 8.5) { float y = p.y * 3.0 + abs(fract(p.x * 1.5) - 0.5) * 2.0 + (vn(p, 4.0) - 0.5) * 0.5; float bd = mod(floor(y), 3.0);\n"
    "     acc = step(0.5, bd) * step(bd, 1.5); pat = step(1.5, bd) * -0.3 + 0.08; }\n"
    "   else if (k < 9.5) { pat = sin(6.2832 * p.x * 0.5 + gl_FragCoord.y * 0.03) * 0.1; shn = 2.6; }\n"
    "   else { vec2 q = fract(p * 8.0) - 0.5; float r = hc(p, 8.0); float d = 1.0 - smoothstep(0.36, 0.46, length(q)); float f8 = fd(8.0);\n"
    "     pat = d * (r - 0.5) * 0.5 * f8; acc = d * 0.35 * f8; spk = d * step(0.94, fract(r * 13.0 + u_k.y * 0.8)) * 1.2 * f8; shn = 2.0; }\n"
    "  } else if (k < 19.5) {\n"
    "   if (k < 11.5) { pat = (vn(p, 6.0) - 0.5) * 0.35 * fd(6.0) - 0.05; shn = 0.4; }\n"
    "   else if (k < 12.5) { vec2 g = p * 2.0; float c = mod(floor(g.x) + floor(g.y), 2.0); vec2 f = fract(g); float x = mix(f.x, f.y, c);\n"
    "     pat = (sq(x * 4.0, 0.5, 8.0) - 0.5) * 0.35 * fd(8.0) + (c - 0.5) * 0.08; }\n"
    "   else if (k < 13.5) { vec2 g = p * 5.0; vec2 ci = mod(floor(g), P0 * 5.0); float r = h(ci); vec2 o = vec2(h(ci + 3.1), h(ci + 7.7));\n"
    "     vec2 q = fract(g) - 0.5 - (o - 0.5) * 0.45; float d = length(q); float ch = (1.0 - smoothstep(0.13 + r * 0.1, 0.16 + r * 0.1 + px * 5.0, d)) * fd(5.0);\n"
    "     acc = ch * step(0.5, r); pat = ch * step(r, 0.5) * -0.45 + ch * step(r, 0.2) * 0.9; }\n"
    "   else if (k < 14.5) { float s = sq(p.x * 2.0, 0.5, 2.0); acc = s * 0.9; pat = -(1.0 - sq(p.x * 2.0 + 0.5, 0.06, 2.0)) * 0.3 * fd(4.0); }\n"
    "   else if (k < 15.5) { pat = (vn(p, 3.0) * 0.6 + vn(p, 12.0) * 0.4 * fd(12.0) - 0.5) * 0.6; }\n"
    "   else if (k < 16.5) { float a = p.x + p.y * 0.5; float b = p.x - p.y * 0.5; acc = mod(floor(a) + floor(b), 2.0) * 0.85 * fd(2.0);\n"
    "     pat = max(1.0 - sq(a * 2.0, 0.06, 2.0), 1.0 - sq(b * 2.0, 0.06, 2.0)) * 0.35 * fd(4.0); }\n"
    "   else if (k < 17.5) { pat = (sq((p.x + p.y) * 16.0, 0.5, 16.0) - 0.5) * 0.25 * fd(16.0) + (vn(p, 6.0) - 0.5) * 0.2; shn = 3.0;\n"
    "     spk = step(0.97, h(mod(floor(p * 24.0), P0 * 24.0) + floor(u_k.y * 3.0))) * fd(24.0) * 0.8; }\n"
    "   else if (k < 18.5) { pat = (vn(p, 2.0) - 0.5) * 0.08; shn = 3.5; }\n"
    "   else { float a = sin(6.2832 * (p.x * 2.0 + 0.25 * sin(6.2832 * p.y * 2.0))); float b = sin(6.2832 * (p.y * 2.0 + 0.25 * sin(6.2832 * p.x * 2.0)));\n"
    "     float m = smoothstep(0.3, 0.6, a * b); acc = m * 0.8 * fd(2.0); pat = a * b * 0.08; shn = 1.0 + m; }\n"
    "  } else if (k < 27.5) {\n"
    "   if (k < 20.5) { float n = vn(p, 2.0) * 0.5 + vn(p, 8.0) * 0.3 * fd(8.0) + (hc(p, 32.0) - 0.5) * 0.6 * fd(32.0); pat = (n - 0.4) * 0.4; }\n"
    "   else if (k < 21.5) { float n = vn(p, 0.5) * 0.5 + vn(p, 2.0) * 0.3 + vn(p, 8.0) * 0.2 * fd(8.0); pat = (n - 0.5) * 0.55; acc = smoothstep(0.55, 0.85, vn(p, 0.25)) * 0.55; }\n"
    "   else if (k < 22.5) { float n = vn(p, 1.0) * 0.5 + (hc(p, 32.0) - 0.5) * 0.5 * fd(32.0); pat = (n - 0.25) * 0.25 + sin(6.2832 * (p.x + vn(p, 0.5) * 0.8)) * 0.06; }\n"
    "   else if (k < 23.5) { vec2 g = vec2(p.x * 2.0, p.y * 6.0); g.x += 0.5 * mod(floor(g.y), 2.0); vec2 f = fract(g);\n"
    "     float mo = 1.0 - smoothstep(0.0, 0.07 + px * 6.0, min(min(f.x, 1.0 - f.x) * 0.33, min(f.y, 1.0 - f.y))); acc = mo * fd(6.0);\n"
    "     pat = ((h(mod(floor(g), P0 * 6.0)) - 0.5) * 0.3 + (vn(p, 8.0) - 0.5) * 0.2) * fd(6.0); }\n"
    "   else if (k < 24.5) { vec2 f = fract(p * 0.5); float sm = 1.0 - smoothstep(0.0, 0.015 + px, min(min(f.x, 1.0 - f.x), min(f.y, 1.0 - f.y)));\n"
    "     pat = (vn(p, 1.0) - 0.5) * 0.2 + (vn(p, 8.0) - 0.5) * 0.15 * fd(8.0) - sm * 0.35; }\n"
    "   else if (k < 25.5) { pat = (vn(p * vec2(1.0, 0.12), 8.0) - 0.5) * 0.6 * fd(8.0); }\n"
    "   else if (k < 26.5) { pat = 0.0; shn = 2.2; }\n"
    "   else { float n = vn(p, 3.0); pat = (smoothstep(0.3, 0.7, n) - 0.5) * 0.5 + (vn(p, 10.0) - 0.5) * 0.3 * fd(10.0); acc = smoothstep(0.6, 0.9, vn(p, 1.0)) * 0.5; }\n"
    "  } else if (k > 48.5) {\n"
    "   if (k < 49.5) { vec2 v = vor(p, 2.0); float ring = smoothstep(0.18, 0.24, v.x) * (1.0 - smoothstep(0.3, 0.38, v.x)) * step(0.35, vn(p, 9.0));\n"
    "     float in2 = 1.0 - smoothstep(0.1, 0.2, v.x); acc = ring * 0.95 * fd(3.0); pat = in2 * 0.12 * fd(3.0); }\n"
    "   else if (k < 50.5) { vec2 v = vor(p, 1.5); float e = smoothstep(0.04, 0.1, v.y - v.x); acc = e * 0.9 * fd(2.0); pat = (1.0 - e) * 0.15; }\n"
    "   else if (k < 51.5) { float n = vn(p, 0.6) * 0.65 + vn(p, 1.7) * 0.35; float b = smoothstep(0.56, 0.6, n); acc = b * 0.95; pat = (n - 0.5) * 0.06; }\n"
    "   else if (k < 52.5) { float w = vn(p, 0.8) * 2.2 + vn(p, 3.0) * 0.3; float s = 1.0 - sq(p.x * 1.6 + w, 0.62, 1.6); acc = s * 0.9 * fd(2.0); pat = (0.5 - s) * 0.05; }\n"
    "   else if (k < 53.5) { vec2 g = p * 2.0; vec2 c = floor(g); vec2 f = fract(g) - vec2(0.5, 0.0); float a = atan(f.x, f.y); float r = length(f);\n"
    "     float ray = 1.0 - sq(a * 4.0, 0.15, 6.0); float edge = smoothstep(0.85, 0.95, r); acc = (ray * 0.6 + edge * 0.5) * step(r, 1.0) * fd(4.0); pat = (0.5 - r) * 0.25 * fd(2.0); shn = 1.2 + r; }\n"
    "   else if (k < 54.5) { vec2 g = p * 1.5; vec2 c = floor(g); vec2 f = fract(g) - 0.5; float an = h(mod(c, P0 * 1.5)) * 6.2832; f = mat2(cos(an), -sin(an), sin(an), cos(an)) * f;\n"
    "     float lf = max(length(f - vec2(0.18, 0.0)), length(f + vec2(0.18, 0.0))); float m = 1.0 - smoothstep(0.36 - px * 4.0, 0.36 + px * 4.0, lf);\n"
    "     float rib = (1.0 - smoothstep(0.0, 0.02 + px * 2.0, abs(f.x))) * m; acc = m * 0.9 * fd(2.0) - rib * 0.4; pat = m * 0.1 - rib * 0.15; }\n"
    "   else if (k < 55.5) { vec2 g = vec2(p.x + p.y, p.x - p.y) * 1.8; vec2 f = abs(fract(g) - 0.5); float d = max(f.x, f.y);\n"
    "     float o = smoothstep(0.38, 0.46, d); acc = o * 0.85 * fd(3.0); pat = (0.42 - d) * 0.4 * fd(3.0); shn = 1.4 - d; }\n"
    "   else if (k < 56.5) { float n = vn(p, 1.3) + vn(p, 2.7) * 0.5; float t = sq(n * 3.5, 0.5, 3.0); acc = t * 0.85 * fd(2.0); pat = (t - 0.5) * 0.08; }\n"
    "   else { vec2 g = vec2(p.x * 2.0, p.y); vec2 f = vec2(fract(g.x) - 0.5, g.y); float shaft = 1.0 - smoothstep(0.02, 0.05 + px * 2.0, abs(f.x));\n"
    "     float barb = 1.0 - sq(f.y * 6.0 - abs(f.x) * 4.0, 0.3, 6.0); acc = (barb * 0.5 + shaft * 0.6) * fd(3.0); pat = (0.5 - abs(f.x)) * 0.15; shn = 1.2; }\n"
    "  } else if (k > 35.5) {\n"
    "   if (k < 36.5) { float dir = mod(floor(p.x * 2.0), 2.0) * 2.0 - 1.0; float t = sq((p.y + dir * p.x) * 5.0, 0.5, 5.0); pat = (t - 0.5) * 0.3 * fd(5.0); acc = (1.0 - t) * 0.3 * fd(5.0); }\n"
    "   else if (k < 37.5) { vec2 r = vec2(1.732, 1.0); vec2 g = p * 2.0; vec2 a = mod(g, r) - r * 0.5; vec2 b = mod(g - r * 0.5, r) - r * 0.5; vec2 q = dot(a, a) < dot(b, b) ? a : b;\n"
    "     float d = max(abs(q.x) * 0.866 + abs(q.y) * 0.5, abs(q.y)); float e = 1.0 - smoothstep(0.42 - px * 3.0, 0.47, d); acc = (1.0 - e) * 0.8 * fd(3.0); pat = (e - 0.5) * 0.1 - d * 0.2; }\n"
    "   else if (k < 38.5) { vec2 g = p * 3.0; g.x += 0.5 * mod(floor(g.y), 2.0); vec2 q = fract(g) - vec2(0.5, 0.0); float d = length(q);\n"
    "     float rim = smoothstep(0.42, 0.5, d) * (1.0 - smoothstep(0.5, 0.56, d)); acc = rim * 0.8 * fd(3.0); pat = (0.5 - d) * 0.4 * fd(3.0); shn = 1.4; }\n"
    "   else if (k < 39.5) { float a = sq(p.x, 0.62, 1.0) * 0.6 + sq(p.x * 4.0, 0.8, 4.0) * 0.4; float b = sq(p.y, 0.62, 1.0) * 0.6 + sq(p.y * 4.0, 0.8, 4.0) * 0.4;\n"
    "     float l = max(1.0 - sq(p.x * 2.0 + 0.5, 0.05, 2.0), 1.0 - sq(p.y * 2.0 + 0.5, 0.05, 2.0)); pat = (a + b) * 0.2 - 0.2; acc = a * b * 0.6 + l * 0.7 * fd(4.0); }\n"
    "   else if (k < 40.5) { float a = p.x + p.y * 1.5; float b = p.x - p.y * 1.5; float c3 = mod(floor(a) + 2.0 * floor(b), 3.0); acc = step(1.5, c3) * 0.9 * fd(2.0); pat = (step(0.5, c3) - 0.5) * 0.25 * fd(2.0); }\n"
    "   else if (k < 41.5) { float y = p.y * 3.0 + 0.3 * sin(6.2832 * p.x * 1.5); float s = sq(y, 0.5, 3.0); acc = s * 0.85; pat = (s - 0.5) * 0.08; shn = 1.3; }\n"
    "   else if (k < 42.5) { vec2 g = p * 2.5; vec2 ci = mod(floor(g), P0 * 2.5); vec2 o = vec2(h(ci + 1.3), h(ci + 5.1)) - 0.5; vec2 q = fract(g) - 0.5 - o * 0.35;\n"
    "     float rr = 0.24 + (vn(p, 6.0) - 0.5) * 0.12; float d = length(q); float ring = smoothstep(rr - 0.08, rr - 0.02, d) * (1.0 - smoothstep(rr + 0.02, rr + 0.08, d));\n"
    "     float core = 1.0 - smoothstep(rr - 0.1, rr - 0.05, d); acc = ring * 0.95 * fd(3.0); pat = core * 0.25 * fd(3.0); }\n"
    "   else if (k < 43.5) { float d = length(fract(p) - 0.5); float r = sq(d * 6.0, 0.5, 6.0); acc = r * 0.8 * fd(6.0); pat = (0.5 - d) * 0.2; }\n"
    "   else if (k < 44.5) { float l1 = 1.0 - sq((p.x + p.y) * 4.0, 0.12, 4.0); float l2 = 1.0 - sq((p.x - p.y) * 4.0, 0.12, 4.0);\n"
    "     float pf = sin(fract(p.x * 2.828 + p.y * 2.828) * 3.1416) * sin(fract(p.x * 2.828 - p.y * 2.828) * 3.1416); pat = (pf - 0.5) * 0.3 * fd(4.0); acc = max(l1, l2) * 0.6 * fd(4.0); shn = 0.6 + pf; }\n"
    "   else if (k < 45.5) { vec2 g = p * 2.0; g.x += 0.5 * mod(floor(g.y), 2.0); vec2 q = fract(g) - 0.5; float a = atan(q.y, q.x) + 1.5708; float r = length(q);\n"
    "     float rs = 0.13 + 0.15 * pow(abs(cos(2.5 * a)), 3.0); float m = 1.0 - smoothstep(rs - px * 4.0, rs + px * 4.0, r); acc = m * fd(2.0); pat = m * 0.12; shn = 1.0 + m; }\n"
    "   else if (k < 46.5) { vec2 g = p * 2.0; g.x += 0.5 * mod(floor(g.y), 2.0); vec2 q = (fract(g) - 0.5) * 3.6; q.y = -q.y + 0.25; q.x = abs(q.x);\n"
    "     float f = pow(dot(q, q) - 1.0, 3.0) - q.x * q.x * q.y * q.y * q.y; float m = 1.0 - smoothstep(-0.02, 0.02, f); acc = m * fd(2.0); pat = m * 0.1; }\n"
    "   else if (k < 47.5) { hm = 0.55 * fd(1.0); hcol = hue(fract(p.x * 0.5 + p.y * 0.25)); pat = (sq(p.x * 4.0, 0.9, 4.0) - 0.5) * 0.15 * fd(4.0); }\n"
    "   else { vec2 q = fract(p * 0.25) - 0.5; float r = length(q); float a = atan(q.y, q.x); float t = r * 5.0 + a * 0.3183 + 0.4 * sin(a * 3.0 + r * 9.0);\n"
    "     hm = 0.6 * fd(1.0); hcol = hue(fract(t)); pat = sin(t * 18.85) * 0.08; }\n"
    "  } else {\n"
    "   if (k < 28.5) { vec2 g = p * 4.0; g.x += 0.5 * mod(floor(g.y), 2.0); vec2 f = fract(g);\n"
    "     pat = (-(1.0 - smoothstep(0.0, 0.18, f.y)) * 0.45 - (1.0 - smoothstep(0.0, 0.05 + px * 8.0, min(f.x, 1.0 - f.x))) * 0.3 + (h(mod(floor(g), P0 * 4.0)) - 0.5) * 0.25) * fd(4.0); }\n"
    "   else if (k < 29.5) { float s = fract((gl_FragCoord.x * 0.6 + gl_FragCoord.y) * 0.004 + (p.x + p.y) * 0.05);\n"
    "     float st = smoothstep(0.0, 0.03, s) * (1.0 - smoothstep(0.06, 0.12, s)) + smoothstep(0.2, 0.22, s) * (1.0 - smoothstep(0.24, 0.27, s)) * 0.6; pat = st * 0.6 - 0.05; shn = 2.5; }\n"
    "   else if (k < 30.5) { pat = (vn(p * vec2(1.0, 0.03), 32.0) - 0.5) * 0.18 * fd(32.0); shn = 2.2; }\n"
    "   else if (k < 31.5) { float w = sin(6.2832 * (p.x * 0.5 + u_k.y * 0.15) + vn(p, 0.5) * 5.0) * sin(6.2832 * (p.y * 0.5 - u_k.y * 0.1) + vn(p, 0.5) * 4.0); pat = w * 0.12; shn = 3.0; }\n"
    "   else if (k < 32.5) { float n = vn(p, 1.0) * 0.55 + vn(p, 4.0) * 0.3 + vn(p, 16.0) * 0.15 * fd(16.0); pat = (n - 0.5) * 0.7; }\n"
    "   else if (k < 33.5) { pat = (vn(p, 1.0) - 0.5) * 0.12; spk = step(0.985, hc(p, 16.0)) * fd(16.0) * 0.9; }\n"
    "   else if (k < 34.5) { float g = p.y * 4.0; float sm = 1.0 - smoothstep(0.0, 0.06 + px * 8.0, min(fract(g), 1.0 - fract(g)));\n"
    "     pat = ((vn(p * vec2(0.06, 1.0), 32.0) - 0.5) * 0.3 * fd(16.0) + (h(vec2(mod(floor(g), P0 * 4.0), 0.0)) - 0.5) * 0.25 - sm * 0.4) * fd(4.0); }\n"
    "   else { pat = (vn(p, 16.0) - 0.5) * 0.2 * fd(16.0); }\n"
    "  }\n"
    "  if (an > 2.5) acc *= 0.55 + 0.45 * sin(u_k.y * 0.8 + h(floor(v_c.rg * 31.0)) * 6.2832);\n"
    "  float s = v_c.a; vec3 c = mix(v_c.rgb, v_a.rgb, clamp(acc, 0.0, 1.0) * s);\n"
    "  c = mix(c, hcol * (0.35 + 0.75 * max(v_c.r, max(v_c.g, v_c.b))), hm * s);\n"
    "  c *= 1.0 + pat * s; c += vec3(v_a.a * shn) + spk * s;\n"
    "  gl_FragColor = vec4(c, 1.0); }\n";
static GLuint prog_x;
static GLint u_sc_x, u_k_x;
static GLuint prog_g;
static GLint u_tex_g, u_px_g;
static GLuint gl_shader(GLenum type, const char *src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[512]; glGetShaderInfoLog(s, sizeof log, NULL, log); SDL_Log("shader: %s", log); }
    return s;
}
static GLuint gl_program(const char *vs, const char *fs) {
    GLuint p = glCreateProgram();
    glAttachShader(p, gl_shader(GL_VERTEX_SHADER, vs));
    glAttachShader(p, gl_shader(GL_FRAGMENT_SHADER, fs));
    glBindAttribLocation(p, 0, "a_p");
    glBindAttribLocation(p, 1, "a_c");
    glBindAttribLocation(p, 2, "a_a");
    glBindAttribLocation(p, 3, "a_t");
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) SDL_Log("program link failed");
    return p;
}
// The title in thin Montserrat, sharp at the full screen size with a soft glow. Asked for by the title screen each frame.
static const char *VS_A =
    "attribute vec2 a_p; attribute vec2 a_c; uniform vec2 u_sc; varying vec2 v_t;\n"
    "void main() { gl_Position = vec4(a_p.x * u_sc.x - 1.0, 1.0 - a_p.y * u_sc.y, 0.0, 1.0); v_t = a_c; }\n";
static const char *FS_A =
    "#ifdef GL_ES\nprecision mediump float;\n#endif\nvarying vec2 v_t; uniform sampler2D u_tex; uniform vec4 u_col;\n"
    "void main() { gl_FragColor = vec4(u_col.rgb, u_col.a * texture2D(u_tex, v_t).a); }\n";
static GLuint prog_a, tex_title, tex_paused;
// Realism: the finished 3D view is copied and laid back over itself with soft glow from bright things (bloom), a filmic color curve,
// a little softness, and darker corners. Level 1 Soft, 2 Rich, 3 Max. Off skips all of it.
static const char *FS_D =   // a quarter size copy of the bright parts, gathered from a 4 by 4 patch, for a smooth glow
    "#ifdef GL_ES\nprecision mediump float;\n#endif\nvarying vec2 v_t; uniform sampler2D u_tex; uniform vec4 u_p;\n"
    "vec3 br(vec2 o) { vec3 c = texture2D(u_tex, vec2(v_t.x, 1.0 - v_t.y) + o * u_p.xy).rgb; float l = max(c.r, max(c.g, c.b)); return c * smoothstep(0.62, 1.0, l); }\n"
    "void main() { vec3 b = br(vec2(-1.0, -1.0)) + br(vec2(1.0, -1.0)) + br(vec2(-1.0, 1.0)) + br(vec2(1.0, 1.0));\n"
    "  gl_FragColor = vec4(b * 0.25, 1.0); }\n";
static const char *FS_B =   // a soft blur of the small copy, nine taps weighted toward the middle
    "#ifdef GL_ES\nprecision mediump float;\n#endif\nvarying vec2 v_t; uniform sampler2D u_tex; uniform vec4 u_p;\n"
    "vec3 tp(vec2 o) { return texture2D(u_tex, vec2(v_t.x, 1.0 - v_t.y) * u_p.zw + o * u_p.xy).rgb; }\n"
    "void main() { vec3 c = tp(vec2(0.0)) * 0.25 + (tp(vec2(1.5, 0.0)) + tp(vec2(-1.5, 0.0)) + tp(vec2(0.0, 1.5)) + tp(vec2(0.0, -1.5))) * 0.125\n"
    "  + (tp(vec2(1.5, 1.5)) + tp(vec2(-1.5, 1.5)) + tp(vec2(1.5, -1.5)) + tp(vec2(-1.5, -1.5))) * 0.0625;\n"
    "  gl_FragColor = vec4(c, 1.0); }\n";
// The finished view with its smooth glow, a filmic curve and darker corners. u_q.x is the level, u_q.y the wet lens in heavy rain:
// doubled soft copies of bright lines and lights, like rain on the lens.
static const char *FS_P =
    "#ifdef GL_ES\nprecision mediump float;\n#endif\nvarying vec2 v_t; uniform sampler2D u_tex; uniform sampler2D u_glow; uniform vec4 u_p; uniform vec4 u_q;\n"
    "vec3 tp(vec2 o) { return texture2D(u_tex, vec2(v_t.x, 1.0 - v_t.y) + o).rgb; }\n"
    "vec3 br(vec3 c) { float l = max(c.r, max(c.g, c.b)); return c * smoothstep(0.5, 1.0, l); }\n"
    "void main() { vec2 px = u_p.xy; float lv = u_q.x, wet = u_q.y;\n"
    "  vec3 c = tp(vec2(0.0));\n"
    "  vec3 b = texture2D(u_glow, vec2(v_t.x, 1.0 - v_t.y) * u_p.zw).rgb;\n"
    "  c += b * (0.5 + 0.3 * lv) * u_q.z;\n"
    "  if (wet > 0.01) { vec3 g = vec3(0.0); vec3 s = vec3(0.0); float r1 = 5.0;\n"
    "    for (int i = 0; i < 8; i++) { float a = float(i) * 0.7854 + 0.39; vec3 t = tp(vec2(cos(a), sin(a)) * px * r1); g += br(t); s += t; }\n"
    "    for (int i = 0; i < 8; i++) { float a = float(i) * 0.7854; g += br(tp(vec2(cos(a), sin(a)) * px * r1 * 3.0)) * 0.6; }\n"
    "    c = mix(c, max(c, s * 0.125), 0.25 * wet); c += g * 0.1 * wet * u_q.z; }\n"
    "  vec3 x = c * 1.2; vec3 f = (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14);\n"
    "  c = mix(c, f, 0.3 + 0.12 * lv);\n"
    "  float g2 = dot(c, vec3(0.299, 0.587, 0.114)); c = mix(vec3(g2), c, 1.06 + 0.03 * lv);\n"
    "  c += (vec3(0.02, 0.01, -0.01) * g2 - vec3(0.0, 0.004, -0.012) * (1.0 - g2)) * lv;\n"
    "  vec2 d = v_t - 0.5; c *= 1.0 - (0.14 + 0.05 * lv) * dot(d, d) * 2.2;\n"
    "  gl_FragColor = vec4(clamp(c, 0.0, 1.0), 1.0); }\n";
static GLuint prog_d, prog_b, tex_glow;
static GLint u_tex_d, u_p_d, u_tex_b, u_p_b, u_glow_p, u_q_p;
static GLuint prog_p, tex_scene;
static GLint u_tex_p, u_p_p;
static int scene_w, scene_h;
static GLint u_sc_a, u_tex_a, u_col_a;
static float title_x, title_y, title_w;
static bool title_want;
static int title_which;   // 0 GRODE ROAD, 1 PAUSED
static void gl_title(float cx, float y, float w) { title_x = cx; title_y = y; title_w = w; title_want = true; title_which = 0; }
static void gl_paused(float cx, float y, float h) { title_x = cx; title_y = y; title_w = h * PAUSED_W / PAUSED_H; title_want = true; title_which = 1; }
static void title_quad(float ox, float oy, float r, float g, float b, float a) {
    float h = title_which ? title_w * PAUSED_H / PAUSED_W : title_w * TITLE_H / TITLE_W, x0 = title_x - title_w * 0.5f + ox, y0 = title_y + oy, x1 = x0 + title_w, y1 = y0 + h;
    const float Q[] = {x0, y0, 0, 0, x1, y0, 1, 0, x1, y1, 1, 1, x0, y0, 0, 0, x1, y1, 1, 1, x0, y1, 0, 1};
    glUniform4f(u_col_a, r, g, b, a);
    glBufferData(GL_ARRAY_BUFFER, sizeof Q, Q, GL_STREAM_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, (void *)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 16, (void *)8);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}
static void draw_title_gl(void) {
    if (!title_want) return;
    title_want = false;
    glUseProgram(prog_a);
    glUniform2f(u_sc_a, 2.0f / RW, 2.0f / RH);
    glUniform1i(u_tex_a, 0);
    glBindTexture(GL_TEXTURE_2D, title_which ? tex_paused : tex_title);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);   // the glow: soft gold copies around it, added on
    static const float O[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {0.7f, 0.7f}, {-0.7f, 0.7f}, {0.7f, -0.7f}, {-0.7f, -0.7f}};
    for (int i = 0; i < 8; i++) title_quad(O[i][0] * 1.4f, O[i][1] * 1.4f, 1.0f, 0.62f, 0.2f, 0.32f);
    for (int i = 0; i < 4; i++) title_quad(O[i][0] * 0.6f, O[i][1] * 0.6f, 1.0f, 0.75f, 0.3f, 0.5f);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    title_quad(0, 0, 1.0f, 0.96f, 0.86f, 1.0f);   // the letters, near white
    glDisableVertexAttribArray(1);
    glBindTexture(GL_TEXTURE_2D, tex_ov);
}
static GLuint gl_tex(void) {
    GLuint t;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return t;
}
static float line_w = 1;
static void gl_setup(void) {
    glGenBuffers(1, &vbo);
    tex_bg = gl_tex();
    prog_t = gl_program(VS_T, FS_T);   // the canvas first, so Loading shows while the rest is made
    u_tex = glGetUniformLocation(prog_t, "u_tex");
    load_step(2);
    prog_c = gl_program(VS_C, FS_C);
    u_sc_c = glGetUniformLocation(prog_c, "u_sc");
    prog_g = gl_program(VS_T, FS_G);
    prog_x = gl_program(VS_X, FS_X);
    u_sc_x = glGetUniformLocation(prog_x, "u_sc"); u_k_x = glGetUniformLocation(prog_x, "u_k");
    u_tex_g = glGetUniformLocation(prog_g, "u_tex"); u_px_g = glGetUniformLocation(prog_g, "u_px");
    tex_ov = gl_tex();
    load_step(10);
    prog_a = gl_program(VS_A, FS_A);
    u_sc_a = glGetUniformLocation(prog_a, "u_sc"); u_tex_a = glGetUniformLocation(prog_a, "u_tex"); u_col_a = glGetUniformLocation(prog_a, "u_col");
    prog_p = gl_program(VS_T, FS_P);
    u_tex_p = glGetUniformLocation(prog_p, "u_tex"); u_p_p = glGetUniformLocation(prog_p, "u_p");
    tex_scene = gl_tex();
    prog_ph = gl_program(VS_PH, FS_PH); u_sc_ph = glGetUniformLocation(prog_ph, "u_sc"); u_tex_ph = glGetUniformLocation(prog_ph, "u_tex"); u_fog_ph = glGetUniformLocation(prog_ph, "u_fog");
    tex_ph = gl_tex();   // the billboard photos, one sheet
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, PH_W * PH_COLS, PH_H * (PH_N / PH_COLS), 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, PHOTO_ATLAS);
    tex_sign = gl_tex();   // the sheet of signs, filled as signs show up
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, SG_W, SG_H * SG_N, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, NULL);
    load_step(18);
    prog_d = gl_program(VS_T, FS_D); u_tex_d = glGetUniformLocation(prog_d, "u_tex"); u_p_d = glGetUniformLocation(prog_d, "u_p");
    prog_b = gl_program(VS_T, FS_B); u_tex_b = glGetUniformLocation(prog_b, "u_tex"); u_p_b = glGetUniformLocation(prog_b, "u_p");
    u_glow_p = glGetUniformLocation(prog_p, "u_glow"); u_q_p = glGetUniformLocation(prog_p, "u_q");
    tex_glow = gl_tex();
    tex_title = gl_tex();
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, TITLE_W, TITLE_H, 0, GL_ALPHA, GL_UNSIGNED_BYTE, TITLE_PX);
    tex_paused = gl_tex();
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, PAUSED_W, PAUSED_H, 0, GL_ALPHA, GL_UNSIGNED_BYTE, PAUSED_PX);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
    GLfloat lr[2] = {1, 1};
    glGetFloatv(GL_ALIASED_LINE_WIDTH_RANGE, lr);
    line_w = fminf(fmaxf(1, (float)scr_h / RH), lr[1]);
    GLint db = 0, sb = 0, ms = 0;
    glGetIntegerv(GL_DEPTH_BITS, &db); glGetIntegerv(GL_STENCIL_BITS, &sb); glGetIntegerv(GL_SAMPLES, &ms);
    SDL_Log("GL %s, %s, line width up to %.0f, depth %d bits, stencil %d, samples %d", (const char *)glGetString(GL_VERSION), (const char *)glGetString(GL_RENDERER), lr[1], db, sb, ms);
}
static void draw_batch(Batch *b, GLenum mode) {
    if (!b->n) return;
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(GV) * (size_t)b->n), b->v, GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GV), (void *)0);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(GV), (void *)12);
    glDrawArrays(mode, 0, b->n);
}
static void draw_canvas(GLuint t, const uint16_t *px, bool smooth) {
    glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, RW, RH, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, px);
    static const float Q[] = {-1, -1, 0, 0, 0, 0, 0, 0, 1, -1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, -1, -1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, -1, 1, 0, 0, 0, 0, 0, 0};
    glUseProgram(prog_t);
    glUniform1i(u_tex, 0);
    Batch q = {(GV *)Q, 6, 6};
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof Q, Q, GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 32, (void *)0);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    (void)q;
}
#ifndef __EMSCRIPTEN__
static SDL_Window *win;
// Loading: the name, the word and a bar that fills, drawn at once and again as each part of the start is done.
static void load_step(int pct) {
    static Uint64 t0, last; static int shown = -1;
    Uint64 now = SDL_GetPerformanceCounter(), fq = SDL_GetPerformanceFrequency();
    if (!t0) t0 = now;
    if (shown >= 0 && pct < 100 && (now - last) * 1000 / fq < 30) return;   // no more often than the eye needs
    last = now; shown = pct;
    SDL_Log("loading %d%%, %d ms", pct, (int)((now - t0) * 1000 / fq));
    if (!F0) { F0 = a11_font_get(0, true); F1 = a11_font_get(1, true); F3 = a11_font_get(3, true); }
    memset(fb, 0, (size_t)RW * RH * 2);
    int bw = 160, x0 = RW / 2 - bw / 2, y0 = 138;
    text_c(F3, "GRODE ROAD", RW / 2, 82, rgb565(255, 190, 60));
    text_c(F0, "Loading", RW / 2, 120, rgb565(200, 230, 255));
    fill_rect(x0 - 2, y0 - 2, x0 + bw + 2, y0 + 10, rgb565(90, 110, 130));
    fill_rect(x0 - 1, y0 - 1, x0 + bw + 1, y0 + 9, rgb565(10, 14, 24));
    aero_bar(x0, y0, x0 + bw * pct / 100, y0 + 8);
    glViewport(0, 0, scr_w, scr_h);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    draw_canvas(tex_bg, fb, false);
    const char *ls = getenv("GR_LOADSHOT");   // test: save the Loading picture at this percent and stop
    if (ls && pct >= atoi(ls) && getenv("GR_SHOT")) {
        uint8_t *px = malloc((size_t)scr_w * scr_h * 4); FILE *f = fopen(getenv("GR_SHOT"), "wb");
        glReadPixels(0, 0, scr_w, scr_h, GL_RGBA, GL_UNSIGNED_BYTE, px);
        if (f) { fprintf(f, "P6 %d %d 255\n", scr_w, scr_h); for (int y = scr_h - 1; y >= 0; y--) for (int x = 0; x < scr_w; x++) fwrite(px + (y * scr_w + x) * 4, 1, 3, f); fclose(f); }
        exit(0);
    }
    SDL_GL_SwapWindow(win);
    SDL_PumpEvents();
}
#endif
// Photo faces: x y depth and w like the textured faces, then the place in the photo sheet, a tint and how much haze.
typedef struct { float x, y, z, w, u, v; uint8_t r, g, b, a; } PHV;
static PHV *phv;
static int phn, phcap;
static void gl_photo(const float *sx, const float *sy, const float *sw, int idx, int r, int g, int b, float fog, int bias) {
    if (phn + 6 > phcap) { phcap = (phn + 6) * 2; phv = realloc(phv, sizeof(PHV) * (size_t)phcap); }
    float u0 = (float)(idx % PH_COLS) / PH_COLS, v0 = (float)(idx / PH_COLS) / (PH_N / PH_COLS), du = 1.0f / PH_COLS, dv = 1.0f / (PH_N / PH_COLS);
    float eu = 0.5f / (PH_W * PH_COLS), ev = 0.5f / (PH_H * (PH_N / PH_COLS));   // half a pixel in, so the next photo never bleeds in
    float U[4] = {u0 + eu, u0 + du - eu, u0 + du - eu, u0 + eu}, V[4] = {v0 + ev, v0 + ev, v0 + dv - ev, v0 + dv - ev};
    static const int ID[6] = {0, 1, 2, 0, 2, 3};
    for (int k = 0; k < 6; k++) {
        int i = ID[k];
        PHV *q = &phv[phn++];
        q->x = sx[i]; q->y = sy[i]; q->z = zdepth(sw[i], bias); q->w = 1.0f / sw[i]; q->u = U[i]; q->v = V[i];
        q->r = (uint8_t)r; q->g = (uint8_t)g; q->b = (uint8_t)b; q->a = (uint8_t)(fminf(1, fmaxf(0, fog)) * 255);
    }
}
// Sign faces: words drawn in the game's own letters on a small sheet of signs, made when a sign first shows and kept while it is in use.
static uint16_t sg_px[SG_N][SG_W * SG_H];
static uint32_t sg_key[SG_N], sg_used[SG_N], sg_frame = 1;
static bool sg_dirty[SG_N];
static PHV *sgv;
static int sgn, sgcap;
// A sign's words, as big as they fit on a board of this shape (aspect: width over height). Up to three lines, split between words
// so the longest line is as short as can be. The letters are stretched to fill, a little taller than the font at most, like sign lettering.
static int sign_slot(const char *s, uint16_t bg, uint16_t fg, uint16_t edge, float aspect) {
    uint32_t key = 2166136261u;
    for (const char *p = s; *p; p++) key = (key ^ (uint8_t)*p) * 16777619u;
    key = hash3(key ^ (uint32_t)(aspect * 64), bg, (uint32_t)fg | ((uint32_t)edge << 16)) | 1u;
    int old = 0;
    for (int i = 0; i < SG_N; i++) { if (sg_key[i] == key) { sg_used[i] = sg_frame; return i; } if (sg_used[i] < sg_used[old]) old = i; }
    uint16_t *px = sg_px[old];
    for (int i = 0; i < SG_W * SG_H; i++) px[i] = bg;
    if (edge != bg) for (int y = 4; y < SG_H - 4; y++) for (int x = 4; x < SG_W - 4; x++) if (y < 7 || y >= SG_H - 7 || x < 7 || x >= SG_W - 7) px[y * SG_W + x] = edge;   // a thin border inside the edge
    if (aspect < 0.3f) aspect = 0.3f;
    float yk = SG_H * aspect / SG_W;   // texture rows for one unit of height, where one unit of width is one texture column
    float mg = edge != bg ? 14 : 4, VW = SG_W - mg * 2, VH = SG_H / yk - mg * 2 / yk;   // the room for letters, in width units
    const a11_font_t *f = F3;
    int n = (int)strlen(s), sp[32], ns = 0;
    for (int i = 0; i < n && ns < 32; i++) if (s[i] == ' ') sp[ns++] = i;
    int best_cut[2] = {-1, -1}, best_lines = 1; float best_h = 0, best_w = 0;
    for (int lines = 1; lines <= 3 && lines <= ns + 1; lines++) {
        int ca, cb;   // try every split into this many lines
        for (ca = lines > 1 ? 0 : -1; ca < (lines > 1 ? ns : 0); ca++) for (cb = lines > 2 ? ca + 1 : -1; cb < (lines > 2 ? ns : 0); cb++) {
            int st[3], en[3];
            st[0] = 0;
            if (lines == 1) en[0] = n;
            else if (lines == 2) { en[0] = sp[ca]; st[1] = sp[ca] + 1; en[1] = n; }
            else { en[0] = sp[ca]; st[1] = sp[ca] + 1; en[1] = sp[cb]; st[2] = sp[cb] + 1; en[2] = n; }
            int ml = 0;
            for (int l = 0; l < lines; l++) if (en[l] - st[l] > ml) ml = en[l] - st[l];
            if (ml <= 0) continue;
            float cw = VW / ml, gap = VH * 0.08f, ch = (VH - gap * (lines - 1)) / lines;
            float tall = cw * f->h / f->w * 1.35f;   // letters no taller than this for their width
            if (ch > tall) ch = tall;
            if (cw > ch * f->w / f->h * 1.1f) cw = ch * f->w / f->h * 1.1f;   // nor much wider than the font
            if (ch > best_h + 0.01f) { best_h = ch; best_w = cw; best_lines = lines; best_cut[0] = ca; best_cut[1] = cb; }
        }
    }
    int st[3] = {0, 0, 0}, en[3] = {n, n, n};
    if (best_lines >= 2) { en[0] = sp[best_cut[0]]; st[1] = sp[best_cut[0]] + 1; en[1] = n; }
    if (best_lines == 3) { en[1] = sp[best_cut[1]]; st[2] = sp[best_cut[1]] + 1; en[2] = n; }
    float gap = VH * 0.08f, tot = best_h * best_lines + gap * (best_lines - 1), y0 = (SG_H / yk - tot) * 0.5f;
    for (int l = 0; l < best_lines; l++) {
        int len = en[l] - st[l];
        float x0 = (SG_W - len * best_w) * 0.5f, ly = y0 + l * (best_h + gap);
        int ty0 = (int)(ly * yk), ty1 = (int)((ly + best_h) * yk);
        for (int i = 0; i < len; i++) {
            const uint8_t *g = a11_font_glyph(f, (uint8_t)s[st[l] + i]);
            if (!g) continue;
            int tx0 = (int)(x0 + i * best_w), tx1 = (int)(x0 + (i + 1) * best_w);
            for (int yy = ty0; yy < ty1; yy++) {
                if ((unsigned)yy >= SG_H) continue;
                int r = (yy - ty0) * f->h / (ty1 - ty0 > 0 ? ty1 - ty0 : 1);
                uint16_t bits = f->row_bytes == 1 ? (uint16_t)(g[r] << 8) : (uint16_t)((g[r * 2] << 8) | g[r * 2 + 1]);
                for (int xx = tx0; xx < tx1; xx++) {
                    int c = (xx - tx0) * f->w / (tx1 - tx0 > 0 ? tx1 - tx0 : 1);
                    if ((bits & (0x8000 >> c)) && (unsigned)xx < SG_W) px[yy * SG_W + xx] = fg;
                }
            }
        }
    }
    sg_key[old] = key; sg_used[old] = sg_frame; sg_dirty[old] = true;
    return old;
}
static void gl_sign(const float *sx, const float *sy, const float *sw, int slot, int r, int g, int b, float fog, int bias) {
    if (sgn + 6 > sgcap) { sgcap = (sgn + 6) * 2; sgv = realloc(sgv, sizeof(PHV) * (size_t)sgcap); }
    float v0 = (float)slot / SG_N, dv = 1.0f / SG_N, eu = 0.5f / SG_W, ev = 0.5f / (SG_H * SG_N);
    float U[4] = {eu, 1 - eu, 1 - eu, eu}, V[4] = {v0 + ev, v0 + ev, v0 + dv - ev, v0 + dv - ev};
    static const int ID[6] = {0, 1, 2, 0, 2, 3};
    for (int k = 0; k < 6; k++) {
        int i = ID[k];
        PHV *q = &sgv[sgn++];
        q->x = sx[i]; q->y = sy[i]; q->z = zdepth(sw[i], bias); q->w = 1.0f / sw[i]; q->u = U[i]; q->v = V[i];
        q->r = (uint8_t)r; q->g = (uint8_t)g; q->b = (uint8_t)b; q->a = (uint8_t)(fminf(1, fmaxf(0, fog)) * 255);
    }
}
static const char *VS_PH =
    "attribute vec4 a_p; attribute vec4 a_c; attribute vec4 a_t; uniform vec2 u_sc; varying vec4 v_c; varying vec2 v_t;\n"
    "void main() { float w = a_p.w; gl_Position = vec4((a_p.x * u_sc.x - 1.0) * w, (1.0 - a_p.y * u_sc.y) * w, a_p.z * w, w); v_c = a_c; v_t = a_t.xy; }\n";
static const char *FS_PH =
    "#ifdef GL_ES\nprecision mediump float;\n#endif\nvarying vec4 v_c; varying vec2 v_t; uniform sampler2D u_tex; uniform vec3 u_fog;\n"
    "void main() { vec3 c = texture2D(u_tex, v_t).rgb * v_c.rgb; gl_FragColor = vec4(mix(c, u_fog, v_c.a), 1.0); }\n";
static GLuint prog_ph, tex_ph;
static GLint u_sc_ph, u_tex_ph, u_fog_ph;
static void gl_present(void) {
    glViewport(0, 0, scr_w, scr_h);
    glClearColor(CR(fog_c) / 255.0f, CG(fog_c) / 255.0f, CB(fog_c) / 255.0f, 1);
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glActiveTexture(GL_TEXTURE0);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_BLEND);
    static int dbg = -1;
    if (dbg < 0) dbg = getenv("GR_DBG") ? atoi(getenv("GR_DBG")) : 0;   // test: 1 no sky, 2 no canvas, 4 no 3D, 8 no stencil
    if (bg_have && !(dbg & 1)) draw_canvas(tex_bg, bg_buf, true);
    glUseProgram(prog_c);
    glUniform2f(u_sc_c, 2.0f / RW, 2.0f / RH);
    // solid faces: nearest wins, and each pixel they cover is marked for the pools of light
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    if (dbg & 8) glDisable(GL_STENCIL_TEST);
    if (!(dbg & 4)) draw_batch(&bat[BT_SOLID], GL_TRIANGLES);
    if (txn && !(dbg & 4)) {   // the textured faces, same depth and marks as the plain ones
        glUseProgram(prog_x);
        glUniform2f(u_sc_x, 2.0f / RW, 2.0f / RH);
        glUniform4f(u_k_x, (float)RW / (foc * (float)scr_w), fmodf(game_t, 600.0f), 0, 0);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(TXV) * (size_t)txn), txv, GL_STREAM_DRAW);
        for (int i = 0; i < 4; i++) glEnableVertexAttribArray(i);
        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(TXV), (void *)0);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(TXV), (void *)16);
        glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(TXV), (void *)32);
        glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(TXV), (void *)36);
        glDrawArrays(GL_TRIANGLES, 0, txn);
        glDisableVertexAttribArray(2); glDisableVertexAttribArray(3);
        glUseProgram(prog_c);
    }
    if (phn && !(dbg & 4)) {   // the photos on billboards and walls
        glUseProgram(prog_ph);
        glUniform2f(u_sc_ph, 2.0f / RW, 2.0f / RH);
        glUniform3f(u_fog_ph, CR(fog_c) / 255.0f, CG(fog_c) / 255.0f, CB(fog_c) / 255.0f);
        glUniform1i(u_tex_ph, 0);
        glBindTexture(GL_TEXTURE_2D, tex_ph);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(PHV) * (size_t)phn), phv, GL_STREAM_DRAW);
        glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(3);
        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(PHV), (void *)0);
        glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(PHV), (void *)16);
        glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(PHV), (void *)24);
        glDrawArrays(GL_TRIANGLES, 0, phn);
        glDisableVertexAttribArray(3);
        glUseProgram(prog_c);
    }
    if (sgn && !(dbg & 4)) {   // the words on store signs and road signs
        glUseProgram(prog_ph);
        glUniform2f(u_sc_ph, 2.0f / RW, 2.0f / RH);
        glUniform3f(u_fog_ph, CR(fog_c) / 255.0f, CG(fog_c) / 255.0f, CB(fog_c) / 255.0f);
        glUniform1i(u_tex_ph, 0);
        glBindTexture(GL_TEXTURE_2D, tex_sign);
        for (int i = 0; i < SG_N; i++) if (sg_dirty[i]) { glTexSubImage2D(GL_TEXTURE_2D, 0, 0, i * SG_H, SG_W, SG_H, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, sg_px[i]); sg_dirty[i] = false; }
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(PHV) * (size_t)sgn), sgv, GL_STREAM_DRAW);
        glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(3);
        glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(PHV), (void *)0);
        glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(PHV), (void *)16);
        glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(PHV), (void *)24);
        glDrawArrays(GL_TRIANGLES, 0, sgn);
        glDisableVertexAttribArray(3);
        glUseProgram(prog_c);
    }
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_LEQUAL);
    glLineWidth(line_w);
    draw_batch(&bat[BT_LINE], GL_LINES);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthFunc(GL_LESS);
    draw_batch(&bat[BT_SEE], GL_TRIANGLES);
    glDepthFunc(GL_LEQUAL);
    draw_batch(&bat[BT_SOFT], GL_TRIANGLES);   // puffs, blended, behind anything nearer
    glBlendFunc(GL_ONE, GL_ONE);   // pools of light add to what is there, never to the open sky
    glDepthFunc(GL_LEQUAL);
    glStencilFunc(GL_EQUAL, 1, 0xFF);
    draw_batch(&bat[BT_ADD], GL_TRIANGLES);
    glDisable(GL_STENCIL_TEST);
    glDepthFunc(GL_LEQUAL);
    draw_batch(&bat[BT_GLOW], GL_TRIANGLES);   // glows, still behind anything nearer
    glDisable(GL_DEPTH_TEST);
    if (flash_a > 0) {   // a blast lights the whole view
        int r = flash_a * 8, g = flash_a * 4, b = flash_a * 8 / 3;
        Batch *q = &bat[BT_ADD];
        q->n = 0;
        GV *v = bat_room(q, 6);
        uint16_t c = rgb565(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
        float W = (float)RW, H = (float)RH;
        gv_set(v++, 0, 0, 0, c, 255); gv_set(v++, W, 0, 0, c, 255); gv_set(v++, W, H, 0, c, 255);
        gv_set(v++, 0, 0, 0, c, 255); gv_set(v++, W, H, 0, c, 255); gv_set(v++, 0, H, 0, c, 255);
        draw_batch(q, GL_TRIANGLES);
    }
    if (gx[GX_REAL] && !(dbg & 4)) {   // Realism: the view copied, its bright parts blurred small, then laid back with glow, color and soft corners
        static const float Q[] = {-1, -1, 0, 0, 0, 0, 0, 0, 1, -1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, -1, -1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, -1, 1, 0, 0, 0, 0, 0, 0};
        int sw = (scr_w + 3) / 4, sh = (scr_h + 3) / 4;
        glBindTexture(GL_TEXTURE_2D, tex_scene);
        if (scene_w != scr_w || scene_h != scr_h) {
            scene_w = scr_w; scene_h = scr_h;
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, scr_w, scr_h, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
            glBindTexture(GL_TEXTURE_2D, tex_glow);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, scr_w, scr_h, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);   // room for the small copy in its corner
            glBindTexture(GL_TEXTURE_2D, tex_scene);
        }
        glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, scr_w, scr_h);
        glDisable(GL_BLEND);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof Q, Q, GL_STREAM_DRAW);
        glDisableVertexAttribArray(1);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 32, (void *)0);
        glViewport(0, 0, sw, sh);   // the small copy is drawn in a corner of the screen, then taken into its own picture
        glUseProgram(prog_d);
        glUniform1i(u_tex_d, 0); glUniform4f(u_p_d, 1.0f / scr_w, 1.0f / scr_h, 0, 0);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindTexture(GL_TEXTURE_2D, tex_glow);
        glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, sw, sh);
        float fx = (float)sw / scr_w, fy = (float)sh / scr_h;
        glUseProgram(prog_b);
        glUniform1i(u_tex_b, 0);
        glUniform4f(u_p_b, 1.0f / scr_w, 1.0f / scr_h, fx, fy);
        for (int k = 0; k < gx[GX_REAL] + 1; k++) {   // more blur rounds at the higher levels, each one wider and softer
            glDrawArrays(GL_TRIANGLES, 0, 6);
            glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, sw, sh);
        }
        glViewport(0, 0, scr_w, scr_h);
        glUseProgram(prog_p);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, tex_glow);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex_scene);
        float rainy = clampf((wx.rain - 0.5f) * 1.2f, 0, 1), gust = 0.5f + 0.5f * sinf(game_t * 0.21f) * sinf(game_t * 0.077f + 1);
        float wet = rainy * clampf((gust - 0.35f) / 0.4f, 0, 1);   // waves of heavy rain wet the lens, then it clears
        glUniform1i(u_tex_p, 0); glUniform1i(u_glow_p, 1);
        glUniform4f(u_p_p, 1.0f / scr_w * scr_h / 480.0f, 1.0f / scr_h * scr_h / 480.0f, fx, fy);
        glUniform4f(u_q_p, (float)gx[GX_REAL], wet, bloom_k(), 0);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glEnable(GL_BLEND);
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (bat[BT_GLASS].n) {   // the glass panels go under the canvas, so the text sits on them
        glUseProgram(prog_c);
        glUniform2f(u_sc_c, 2.0f / RW, 2.0f / RH);
        draw_batch(&bat[BT_GLASS], GL_TRIANGLES);
        glDisableVertexAttribArray(1);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    if (!(dbg & 2)) draw_canvas(tex_ov, fb, false);
    draw_title_gl();
    if (bat[BT_HUD].n) {   // the guide arrow, sharp at the full resolution
        glUseProgram(prog_c);
        glUniform2f(u_sc_c, 2.0f / RW, 2.0f / RH);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        if (dark_top) for (int i = 0; i < bat[BT_HUD].n; i++) { GV *v = &bat[BT_HUD].v[i]; v->r = (uint8_t)(v->r * 2 / 5); v->g = (uint8_t)(v->g * 2 / 5); v->b = (uint8_t)(v->b * 2 / 5); }   // dimmed like the view under a page
        draw_batch(&bat[BT_HUD], GL_TRIANGLES);
        glDisableVertexAttribArray(1);
        glBindTexture(GL_TEXTURE_2D, tex_ov);
        static const float Q[] = {-1, -1, 0, 0, 0, 0, 0, 0, 1, -1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, -1, -1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, -1, 1, 0, 0, 0, 0, 0, 0};
        glBufferData(GL_ARRAY_BUFFER, sizeof Q, Q, GL_STREAM_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 32, (void *)0);
    }
    if (!(dbg & 2) && gx[GX_NEON]) {   // the bloom around text and the HUD, from the canvas just sent
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBlendFunc(GL_ONE, GL_ONE);
        glUseProgram(prog_g);
        glUniform1i(u_tex_g, 0); glUniform2f(u_px_g, 1.0f / RW, 1.0f / RH);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    if (bat[BT_TOUCH].n) {   // the touch buttons over everything, see-through
        glUseProgram(prog_c);
        glUniform2f(u_sc_c, 2.0f / RW, 2.0f / RH);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        draw_batch(&bat[BT_TOUCH], GL_TRIANGLES);
        glDisableVertexAttribArray(1);
    }
    glDisable(GL_BLEND);
}
static void gl_begin_frame(void) {
    for (int i = 0; i < BT_N; i++) bat[i].n = 0;
    dark_top = false;
    txn = 0; phn = 0; sgn = 0; sg_frame++;
    bg_have = false;
    flash_a = 0;
    canvas_clear();
}
static void emit_rect(int x, int y, int w, int h, uint16_t *buf) { (void)x; (void)y; (void)w; (void)h; (void)buf; }

// ---------- saved settings: one line each, key=value, in groderoad.cfg (the browser keeps it in its own storage)
#define NSET 224
static char set_k[NSET][16];
static int32_t set_v[NSET];
static int set_n;
static bool set_dirty;
static char cfg_path[1024] = "groderoad.cfg";
#ifdef __EMSCRIPTEN__
EM_JS(char *, ls_get, (void), {
    var s = localStorage.getItem("groderoad") || "";
    var n = lengthBytesUTF8(s) + 1, p = _malloc(n);
    stringToUTF8(s, p, n);
    return p;
});
EM_JS(void, ls_set, (const char *s), { localStorage.setItem("groderoad", UTF8ToString(s)); });
#endif
#ifdef __EMSCRIPTEN__
EM_JS(char *, ls_get_k, (const char *k), {
    var s = localStorage.getItem("groderoad_" + UTF8ToString(k));
    if (s === null) return 0;
    var n = lengthBytesUTF8(s) + 1, p = _malloc(n);
    stringToUTF8(s, p, n);
    return p;
});
EM_JS(void, ls_set_k, (const char *k, const char *s), { localStorage.setItem("groderoad_" + UTF8ToString(k), UTF8ToString(s)); });
EM_JS(int, ls_try_set_k, (const char *k, const char *s), { try { localStorage.setItem("groderoad_" + UTF8ToString(k), UTF8ToString(s)); return 1; } catch (e) { return 0; } });
#endif
static void blob_path(const char *name, char *out, size_t n) {   // beside the settings file
    const char *home = getenv("GR_HOME");
    if (home && home[0]) snprintf(out, n, "%s/groderoad_%s.txt", home, name);
    else snprintf(out, n, "groderoad_%s.txt", name);
}
static void blob_save(const char *name, const char *txt) {
#ifdef __EMSCRIPTEN__
    ls_try_set_k(name, txt);   // a full browser storage keeps what it had
#else
    char p[1100], tmp[1110];
    blob_path(name, p, sizeof p);
    snprintf(tmp, sizeof tmp, "%s.tmp", p);
    FILE *f = fopen(tmp, "wb");
    if (!f) return;
    fwrite(txt, 1, strlen(txt), f);
    fclose(f);
    rename(tmp, p);
#endif
}
static char *blob_load(const char *name) {   // malloc'd text, or NULL
#ifdef __EMSCRIPTEN__
    return ls_get_k(name);
#else
    char p[1100];
    blob_path(name, p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *s = malloc((size_t)n + 1);
    if (!s) { fclose(f); return NULL; }
    n = (long)fread(s, 1, (size_t)n, f);
    s[n] = 0;
    fclose(f);
    return s;
#endif
}
#ifdef __EMSCRIPTEN__
EM_JS(void, web_download, (const char *name, const char *txt), {   // the browser saves the text as a file
    var b = new Blob([UTF8ToString(txt)], {type: "text/plain"}), a = document.createElement("a");
    a.href = URL.createObjectURL(b); a.download = UTF8ToString(name);
    document.body.appendChild(a); a.click(); a.remove();
    setTimeout(function () { URL.revokeObjectURL(a.href); }, 5000);
});
EM_JS(void, web_ready, (void), { if (window.grReady) window.grReady(); });   // the first picture is up: the page takes its Loading away
EM_JS(void, web_pick_file, (void), {   // the browser asks for a file, its text waits for the game to take it
    var i = document.createElement("input");
    i.type = "file"; i.accept = ".txt,text/plain";
    // read here in the page only, as plain text: never sent anywhere, never shown as web page code, never run
    i.onchange = function () {
        var f = i.files[0]; if (!f) return;
        if (f.size > 524288) { window.grUpload = "\u0001B"; return; }
        var r = new FileReader();
        r.onload = function () { var nm = String(f.name || "Uploaded Game").replace(/[.]txt$/i, "").replace(/[^A-Za-z0-9 \x27-]/g, "_").slice(0, 27); window.grUpload = nm + "\n" + String(r.result); };
        r.onerror = function () { window.grUpload = "\u0001R"; };
        r.readAsText(f);
    };
    i.click();
});
EM_JS(char *, web_take_file, (void), {
    if (typeof window.grUpload !== "string") return 0;
    var s = window.grUpload; window.grUpload = null;
    var n = lengthBytesUTF8(s) + 1, p = _malloc(n);
    stringToUTF8(s, p, n);
    return p;
});
#endif
static void settings_parse(char *text) {
    for (char *line = strtok(text, "\r\n"); line; line = strtok(NULL, "\r\n")) {
        char *e = strchr(line, '=');
        if (!e || set_n >= NSET) continue;
        *e = 0;
        snprintf(set_k[set_n], 16, "%s", line);
        set_v[set_n++] = (int32_t)strtol(e + 1, NULL, 10);
    }
}
static void settings_load_all(void) {
#ifdef __EMSCRIPTEN__
    char *s = ls_get();
    settings_parse(s);
    free(s);
#else
    const char *home = getenv("GR_HOME");
    if (home && home[0]) snprintf(cfg_path, sizeof cfg_path, "%s/groderoad.cfg", home);
    FILE *f = fopen(cfg_path, "rb");
    if (!f) return;
    static char buf[16384];
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    settings_parse(buf);
#endif
}
static void settings_flush(void) {
    if (!set_dirty) return;
    set_dirty = false;
    static char buf[16384];
    size_t o = 0;
    for (int i = 0; i < set_n && o < sizeof buf - 40; i++) o += (size_t)snprintf(buf + o, sizeof buf - o, "%s=%ld\n", set_k[i], (long)set_v[i]);
#ifdef __EMSCRIPTEN__
    ls_set(buf);
#else
    char tmp[1100];
    snprintf(tmp, sizeof tmp, "%s.tmp", cfg_path);
    FILE *f = fopen(tmp, "wb");
    if (!f) return;
    fwrite(buf, 1, o, f);
    fclose(f);
    rename(tmp, cfg_path);
#endif
}
static int32_t settings_get(const char *k, int32_t d) {
    for (int i = 0; i < set_n; i++) if (!strcmp(set_k[i], k)) return set_v[i];
    return d;
}
// ---------- saved games: every setting, the world, coins, finds, the collection and the ledger, in one text file each
// A handheld or computer keeps them in the worlds folder beside the settings file. The browser keeps them in its own
// storage and can download one as a backup file and upload it again. A file from outside is only ever read as plain text:
// odd bytes become spaces, only known kinds of setting names get in, numbers are capped, and nothing in it is ever run.
#define WF_HEAD "Grode Road World File 1"
#define WF_MAX (512 * 1024)   // far bigger than any real save
static bool wf_clean(char *t) {   // false: too big to be a save
    size_t n = strlen(t);
    if (n > WF_MAX) return false;
    for (size_t i = 0; i < n; i++) { unsigned char c = (unsigned char)t[i]; if (c == '\r') t[i] = '\n'; else if (c != '\n' && (c < 32 || c > 126)) t[i] = ' '; }
    return true;
}
static bool wf_key_ok(const char *k) {   // gr_ then small letters and digits, or bl, nothing else
    if (!strcmp(k, "bl")) return true;
    size_t n = strlen(k);
    if (n < 4 || n > 15 || strncmp(k, "gr_", 3)) return false;
    for (size_t i = 3; i < n; i++) if (!((k[i] >= 'a' && k[i] <= 'z') || (k[i] >= '0' && k[i] <= '9'))) return false;
    return true;
}
static void wf_name_clean(const char *name, char *out) {   // only plain letters, digits, spaces, dashes and apostrophes, at most 27
    int k = 0;
    for (const char *c = name; *c && k < 27; c++) out[k++] = ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9') || *c == ' ' || *c == '-' || *c == '\'') ? *c : '_';
    while (k > 0 && out[k - 1] == ' ') k--;
    out[k] = 0;
    if (!k) snprintf(out, 28, "Saved Game");
}
static char *world_file_text(void) {
    settings_flush();
    size_t cap = 16384 + NCOLL * 96 + RM_MAX * 80 + NTAKEN * 9 + 1024, o = 0;
    char *b = malloc(cap);
    if (!b) return NULL;
    o += (size_t)snprintf(b + o, cap - o, "%s\n[settings]\n", WF_HEAD);
    for (int i = 0; i < set_n && o < cap - 64; i++) o += (size_t)snprintf(b + o, cap - o, "%s=%ld\n", set_k[i], (long)set_v[i]);
    o += (size_t)snprintf(b + o, cap - o, "[ledger]\n");
    char *lg = blob_load("ledger");
    if (lg) { wf_clean(lg); for (char *c = lg; *c && o < cap - 600; c++) b[o++] = *c; b[o] = 0; free(lg); if (o && b[o - 1] != '\n') b[o++] = '\n', b[o] = 0; }
    o += (size_t)snprintf(b + o, cap - o, "[rumors]\n");
    char *rmb = blob_load("rumors");
    if (rmb) { wf_clean(rmb); for (char *c = rmb; *c && o < cap - 600; c++) b[o++] = *c; b[o] = 0; free(rmb); if (o && b[o - 1] != '\n') b[o++] = '\n', b[o] = 0; }
    o += (size_t)snprintf(b + o, cap - o, "[taken]\n");
    taken_load();
    if (tk_n) { o += (size_t)snprintf(b + o, cap - o, "%x\n", (unsigned)wseed); for (int i = 0; i < tk_n && o < cap - 100; i++) o += (size_t)snprintf(b + o, cap - o, "%x\n", (unsigned)tk_id[i]); }
    o += (size_t)snprintf(b + o, cap - o, "[items]\n");
    for (int i = 0; i < ncoll && o < cap - 100; i++) o += item_line(b + o, cap - o, &coll[i]);
    return b;
}
static void progress_load(void);
static void tune_load(void);
static void ctrl_load(void);
static bool world_file_apply(char *t) {   // replaces everything with what the file holds, after checking it
    if (!wf_clean(t) || strncmp(t, WF_HEAD, strlen(WF_HEAD)) != 0) return false;
    char *items = strstr(t, "\n[items]\n"), *sets = strstr(t, "\n[settings]\n"), *lg = strstr(t, "\n[ledger]\n");
    if (!sets) return false;
    char *rmk = strstr(t, "\n[rumors]\n");
    char *tkn = strstr(t, "\n[taken]\n");
    if (items) { *items = 0; items += 9; }
    if (tkn) { *tkn = 0; tkn += 9; }
    if (rmk) { *rmk = 0; rmk += 10; }
    if (lg) { *lg = 0; lg += 10; }
    set_n = 0;
    bool any = false;
    for (char *line = strtok(sets + 12, "\n"); line; line = strtok(NULL, "\n")) {
        char *e = strchr(line, '=');
        if (!e || set_n >= NSET) continue;
        *e = 0;
        if (!wf_key_ok(line)) continue;
        long long v = strtoll(e + 1, NULL, 10);
        if (v > INT32_MAX) v = INT32_MAX;
        if (v < INT32_MIN) v = INT32_MIN;
        snprintf(set_k[set_n], 16, "%s", line);
        set_v[set_n++] = (int32_t)v;
        any |= !strcmp(line, "gr_wany");
    }
    if (!any) settings_set("gr_wany", 1);   // saved before Start Area defaulted to City: it keeps its old start
    set_dirty = true;
    settings_flush();
    blob_save("ledger", lg ? lg : "");
    lg_loaded = false; lg_n = lg_total = lg_best = lg_worst = 0; lg_best_nm[0] = lg_worst_nm[0] = 0;
    blob_save("items", items ? items : "");
    blob_save("rumors", rmk ? rmk : "");
    blob_save("taken", tkn ? tkn : "");
    tk_loaded = false;
    rm_loaded = false;   // read again, for the world just loaded
    coll_load();
    progress_load();
    tune_load(); ctrl_load();
    build_player();
    world_remake = true; world_rebuild(); world_remake = false; world_dirty = false;
    return true;
}
// The saves: named files in the worlds folder, or named entries in the browser's storage, with the same list either way.
#define NWL 96
static char wl_name[NWL][28];
static int wl_n, wl_sel;
static char wl_cur[28];   // the save being played, kept in its own little file
static void wl_cur_load(void) { char *c = blob_load("wname"); wl_cur[0] = 0; if (c) { wf_clean(c); char *nl = strchr(c, '\n'); if (nl) *nl = 0; if (c[0]) wf_name_clean(c, wl_cur); free(c); } }
static void wl_cur_set(const char *n) { snprintf(wl_cur, sizeof wl_cur, "%s", n); blob_save("wname", n); }
static int wl_cmp(const void *a, const void *b) { return strcasecmp((const char *)a, (const char *)b); }
#ifndef __EMSCRIPTEN__
static void worlds_dir(char *out, size_t n) {
    const char *home = getenv("GR_HOME");
    if (home && home[0]) snprintf(out, n, "%s/worlds", home); else snprintf(out, n, "worlds");
}
static void world_path(const char *name, char *out, size_t n) {
    char d[1024], clean[28];
    worlds_dir(d, sizeof d);
    wf_name_clean(name, clean);
    snprintf(out, n, "%s/%s.txt", d, clean);
}
#endif
static void world_list_scan(void) {
    wl_n = 0;
#ifdef __EMSCRIPTEN__
    char *l = blob_load("wlist");
    if (l) { wf_clean(l); for (char *p = strtok(l, "\n"); p && wl_n < NWL; p = strtok(NULL, "\n")) if (p[0]) { wf_name_clean(p, wl_name[wl_n]); char *t = NULL; char key[40]; snprintf(key, sizeof key, "w_%s", wl_name[wl_n]); if ((t = blob_load(key))) { free(t); wl_n++; } } free(l); }
#else
    char d[1024];
    worlds_dir(d, sizeof d);
    DIR *dir = opendir(d);
    if (dir) {
        struct dirent *e;
        while ((e = readdir(dir)) && wl_n < NWL) {
            size_t l = strlen(e->d_name);
            if (e->d_name[0] == '.' || l < 5 || l > 31 || strcasecmp(e->d_name + l - 4, ".txt")) continue;
            snprintf(wl_name[wl_n], 28, "%.*s", (int)(l - 4), e->d_name);
            wl_n++;
        }
        closedir(dir);
    }
#endif
    qsort(wl_name, (size_t)wl_n, sizeof wl_name[0], wl_cmp);
}
static bool wf_exists(const char *name) { world_list_scan(); for (int i = 0; i < wl_n; i++) if (!strcasecmp(wl_name[i], name)) return true; return false; }
static bool wf_write(const char *name, const char *txt) {   // a save by name, true when it was kept
    char clean[28];
    wf_name_clean(name, clean);
#ifdef __EMSCRIPTEN__
    char key[40];
    snprintf(key, sizeof key, "w_%s", clean);
    if (!ls_try_set_k(key, txt)) return false;   // the browser's storage is full
    world_list_scan();
    bool have = false;
    for (int i = 0; i < wl_n; i++) have |= !strcasecmp(wl_name[i], clean);
    if (!have && wl_n < NWL) snprintf(wl_name[wl_n++], 28, "%s", clean);
    char l[NWL * 30] = "";
    for (int i = 0; i < wl_n; i++) { strcat(l, wl_name[i]); strcat(l, "\n"); }
    return ls_try_set_k("wlist", l);
#else
    char d[1024], p[1100], tmp[1110];
    worlds_dir(d, sizeof d);
    mkdir(d, 0755);
    world_path(clean, p, sizeof p);
    snprintf(tmp, sizeof tmp, "%s.tmp", p);
    FILE *f = fopen(tmp, "wb");
    if (!f) return false;
    size_t n = strlen(txt);
    bool ok = fwrite(txt, 1, n, f) == n;
    ok &= fclose(f) == 0;
    if (ok) ok = rename(tmp, p) == 0;
    return ok;
#endif
}
static char *wf_read(const char *name) {
    char clean[28];
    wf_name_clean(name, clean);
#ifdef __EMSCRIPTEN__
    char key[40];
    snprintf(key, sizeof key, "w_%s", clean);
    return blob_load(key);
#else
    char p[1100];
    world_path(clean, p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 0 || n > WF_MAX) { fclose(f); return NULL; }
    char *t = malloc((size_t)n + 1);
    if (t) { size_t got = fread(t, 1, (size_t)n, f); t[got] = 0; }
    fclose(f);
    return t;
#endif
}
static void world_name_free(char *out, size_t n) {   // World 1, World 2, the first name not used yet
    world_list_scan();
    for (int k = 1; k < 1000; k++) {
        snprintf(out, n, "World %d", k);
        bool used = false;
        for (int i = 0; i < wl_n; i++) used |= !strcasecmp(wl_name[i], out);
        if (!used) return;
    }
}
static void world_name_next(char *out, size_t n) {   // the game being played, or the first World number not used yet
    wl_cur_load();
    if (wl_cur[0]) { snprintf(out, n, "%s", wl_cur); return; }
    world_name_free(out, n);
}
static bool wf_keep_current(char *kept, size_t n) {   // the game being played goes into its own save before another one is loaded
    world_name_next(kept, n);
    char *b = world_file_text();
    if (!b) return false;
    bool ok = wf_write(kept, b);
    free(b);
    return ok;
}
static void world_file_save_as(const char *name) {
    char clean[28];
    wf_name_clean(name, clean);
    bool was = wf_exists(clean);
    char *b = world_file_text();
    if (!b) return;
    bool ok = wf_write(clean, b);
    free(b);
    if (ok) { wl_cur_set(clean); snprintf(wf_msg, sizeof wf_msg, was ? "Saved Over %s" : "Saved %s", clean); }
    else snprintf(wf_msg, sizeof wf_msg, "Could Not Save %s", clean);
}
static void world_file_load(void) {
    world_list_scan();
#ifndef __EMSCRIPTEN__
    char *old = blob_load("world");   // the one file the first version kept, shown at the end of the list
    if (old) { free(old); if (wl_n < NWL) snprintf(wl_name[wl_n++], 28, "%s", "\x01"); }
#endif
    if (!wl_n) { snprintf(wf_msg, sizeof wf_msg, "No Saved Games Yet"); return; }
    wl_cur_load();
    wl_sel = 0;
    for (int i = 0; i < wl_n; i++) if (!strcasecmp(wl_name[i], wl_cur)) wl_sel = i;
    state = ST_WLIST;
}
static void wlist_key(uint16_t c) {
    if (c == K_UP) wl_sel = (wl_sel + wl_n - 1) % wl_n;
    else if (c == K_DOWN) wl_sel = (wl_sel + 1) % wl_n;
    else if (c == K_ENTER) {
        bool first = wl_name[wl_sel][0] == 1;
        state = ST_WORLD;
        if (!first && !strcasecmp(wl_name[wl_sel], wl_cur)) { snprintf(wf_msg, sizeof wf_msg, "Already Playing %s", wl_cur); return; }
        char *t = first ? blob_load("world") : wf_read(wl_name[wl_sel]);
        if (!t) { snprintf(wf_msg, sizeof wf_msg, "Could Not Open That Game"); return; }
        char kept[28];
        if (!wf_keep_current(kept, sizeof kept)) { snprintf(wf_msg, sizeof wf_msg, "Could Not Keep This Game, Nothing Loaded"); free(t); return; }
        if (world_file_apply(t)) {
            wl_cur_set(first ? "" : wl_name[wl_sel]);
            snprintf(wf_msg, sizeof wf_msg, "Kept %s, Loaded %s", kept, first ? "Old World File" : wl_name[wl_sel]);
        } else snprintf(wf_msg, sizeof wf_msg, "That File Is Not a Saved Game");
        free(t);
    } else if (c == K_ESC || c == K_M || c == K_LEFT) state = ST_WORLD;
}
static void row_world(int i, int x0, int x1, int y, bool on) {
    text(F0, wl_name[i][0] == 1 ? "Old World File" : wl_name[i], x0, y + 1, on ? GOLD : WHITE);
    if (!strcasecmp(wl_name[i], wl_cur)) text(F0, "Playing", x1 - text_w(F0, "Playing"), y + 1, rgb565(150, 230, 150));
}
static void draw_wlist(void) {
    darken(0, 0, RW, RH);
    text_c(F1, "Load Game", RW / 2, 4, GOLD);
    char b[48];
    snprintf(b, sizeof b, wl_n == 1 ? "1 saved game." : "%d saved games.", wl_n);
    text_c(F0, b, RW / 2, 20, DIM);
    list_rows(wl_n, wl_sel, 20, RW - 20, 34, (RH - 34 - 38) / 12, row_world);
    text_c(F0, "The game you are playing is kept first.", RW / 2, RH - 24, DIM);
    if (KEY_HINTS) text(F0, "Enter Loads   Esc Back", 10, RH - 12, DIM);
}
static void world_backup_download(void) {   // the browser saves the game being played as a file, to keep somewhere safe
#ifdef __EMSCRIPTEN__
    char nm[28], fn[40];
    world_name_next(nm, sizeof nm);
    snprintf(fn, sizeof fn, "%s.txt", nm);
    char *b = world_file_text();
    if (!b) return;
    web_download(fn, b);
    free(b);
    snprintf(wf_msg, sizeof wf_msg, "Look in Downloads for %s", fn);
#endif
}
static void world_backup_upload(void) {
#ifdef __EMSCRIPTEN__
    web_pick_file();
    snprintf(wf_msg, sizeof wf_msg, "Pick a Saved Game File");
#endif
}
// Car files: one small text file for each car, down through the browser or into the cars folder beside the settings.
static void cf_write(int n, const char *txt) {
#ifdef __EMSCRIPTEN__
    char fn[40]; snprintf(fn, sizeof fn, "Grode Road Car %d.txt", n);
    web_download(fn, txt);
    snprintf(sc_msg, sizeof sc_msg, "Look in Downloads for %s", fn);
#else
    char d[1024], p[1100]; const char *home = getenv("GR_HOME");
    (void)n;
    if (home && home[0]) snprintf(d, sizeof d, "%s/cars", home); else snprintf(d, sizeof d, "cars");
    mkdir(d, 0755);
    for (int k = 1; k < 1000; k++) {   // never over a file that is there
        snprintf(p, sizeof p, "%s/Car %d.txt", d, k);
        FILE *f = fopen(p, "rb");
        if (f) { fclose(f); continue; }
        f = fopen(p, "wb");
        bool ok = f && fputs(txt, f) >= 0;
        if (f) ok &= fclose(f) == 0;
        if (ok) snprintf(sc_msg, sizeof sc_msg, "Saved as Car %d.txt", k); else snprintf(sc_msg, sizeof sc_msg, "Could Not Save the File");
        return;
    }
#endif
}
static void cf_read(void) {
#ifdef __EMSCRIPTEN__
    web_pick_file();
    snprintf(sc_msg, sizeof sc_msg, "Pick a Car File");
#else
    char d[1024], p[1400]; const char *home = getenv("GR_HOME"); int add = 0, bad = 0;
    if (home && home[0]) snprintf(d, sizeof d, "%s/cars", home); else snprintf(d, sizeof d, "cars");
    DIR *dir = opendir(d);
    if (dir) {
        struct dirent *e;
        for (int k = 0; k < 500 && (e = readdir(dir)); k++) {
            size_t l = strlen(e->d_name);
            if (e->d_name[0] == '.' || l < 5 || strcasecmp(e->d_name + l - 4, ".txt")) continue;
            snprintf(p, sizeof p, "%s/%s", d, e->d_name);
            FILE *f = fopen(p, "rb");
            if (!f) continue;
            char t[1026]; size_t n = fread(t, 1, sizeof t - 1, f); t[n] = 0; fclose(f);
            SCar c;
            if (strlen(t) != n || !sc_file(t, &c)) { bad++; continue; }
            bool have = false;
            for (int i = 0; i < sc_n; i++) have |= !memcmp(&sc_car[i], &c, sizeof c);
            if (!have) { if (!sc_add(&c)) break; add++; }
        }
        closedir(dir);
    }
    if (add) snprintf(sc_msg, sizeof sc_msg, add == 1 ? "Added 1 Car" : "Added %d Cars", add);
    else snprintf(sc_msg, sizeof sc_msg, bad ? "No Car Files Could Be Read" : "No New Car Files");
#endif
}
static void world_file_poll(void) {   // a file picked in the browser arrives a moment later
#ifdef __EMSCRIPTEN__
    char *t = web_take_file();
    if (!t) return;
    if (t[0] == 1) { snprintf(wf_msg, sizeof wf_msg, t[1] == 'B' ? "That File Is Too Big to Be a Save" : "Could Not Read That File"); snprintf(sc_msg, sizeof sc_msg, "That File Is Not a Car"); free(t); return; }
    char nm[28], kept[28];
    char *nl = strchr(t, '\n');   // the first line is the file's own name, put there by the page
    if (!nl) { free(t); return; }
    *nl = 0;
    char *body = nl + 1;
    if (state == ST_CARS) { sc_take(body); free(t); return; }   // picked on the Saved Cars page: only a car file will do
    if (state != ST_WORLD) { free(t); return; }   // the page it was picked for is gone
    if (!wf_clean(body) || strncmp(body, WF_HEAD, strlen(WF_HEAD)) != 0) { snprintf(wf_msg, sizeof wf_msg, "That File Is Not a Saved Game"); free(t); return; }
    if (!wf_keep_current(kept, sizeof kept)) { snprintf(wf_msg, sizeof wf_msg, "Could Not Keep This Game, Nothing Loaded"); free(t); return; }
    char *copy = strdup(body);
    world_name_free(nm, sizeof nm);   // the next World number, never the file's own name, so no typed name ever shows
    if (copy && world_file_apply(copy)) {
        wf_write(nm, body);   // the uploaded game joins the list
        wl_cur_set(nm);
        snprintf(wf_msg, sizeof wf_msg, "Kept %s, Loaded %s", kept, nm);
    } else snprintf(wf_msg, sizeof wf_msg, "That File Is Not a Saved Game");
    free(copy);
    free(t);
#endif
}
static void settings_set(const char *k, int32_t v) {
    for (int i = 0; i < set_n; i++) if (!strcmp(set_k[i], k)) { if (set_v[i] != v) { set_v[i] = v; set_dirty = true; } return; }
    if (set_n < NSET) { snprintf(set_k[set_n], 16, "%s", k); set_v[set_n++] = v; set_dirty = true; }
}

// ---------- buttons and keys
// Keys are USB key numbers, the same numbers SDL uses for its scancodes. A handheld's buttons are turned into the same keys.
// Driving: A gas, B brake, X rocket, Y fly, L1 handbrake, L2 cruise, R2 nearer, R1 farther, Select map, Start menu, Menu HUD.
// The shoulders are set for one hand: everything a left thumb and fingers need while the right hand drives.
// Pages: A choose, B back, D-pad moves. Menu with Start quits from anywhere.
static bool pad_k[512];
static SDL_GameController *pad;
static int16_t stick_x;
static bool kdown(uint16_t c);
// The driving actions and the button each one is on. Changed on the Controls page, kept as gr_b0 to gr_b9.
// Button numbers are SDL's, 100 and 101 are the L2 and R2 triggers. SDL's B is the right button, marked A on Nintendo style handhelds.
enum { CA_GAS, CA_BRAKE, CA_ROCKET, CA_HAND, CA_CRUISE, CA_MAP, CA_MENU, CA_NEAR, CA_FAR, CA_HUD, CA_FLY, CA_N };
static const char *const CA_NAME[CA_N] = {"Gas", "Brake", "Rocket", "Handbrake", "Cruise", "Map", "Menu", "Camera Nearer", "Camera Farther", "HUD On or Off", "Fly and Climb"};
static const char *const CA_KEYS[CA_N] = {"Up or W", "Down or S", "Space", "Either Shift", "Caps Lock", "Tab", "Esc", "-", "=", "H", "F, Y or Enter"};
#define BT_L2 100
#define BT_R2 101
#define BT_L1R1 102   // L1 and R1 pressed together
static const int CA_DEF[CA_N] = {SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
                                 BT_L2, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_START, BT_R2, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_GUIDE, SDL_CONTROLLER_BUTTON_X};
static int ca_btn[CA_N];
// Keys: each action can also have a learned key, kept as gr_k0 on. 0 means only its usual keys. Learned keys count while driving.
static const uint16_t CA_KDEF[CA_N] = {K_UP, K_DOWN, K_SPACE, K_LSHIFT, K_CAPS, K_TAB, K_ESC, K_MINUS, K_EQUAL, K_H, K_F};
static int ca_key[CA_N];
static bool ka_match(int a, uint16_t c) { return c == CA_KDEF[a] || (a == CA_FLY && c == K_Y) || (a == CA_GAS && c == K_W) || (a == CA_BRAKE && c == K_S) || (a == CA_ROCKET && (c == K_LCTRL || c == K_SLASH)); }
static int key_owner(int sc) { for (int a = 0; a < CA_N; a++) if (ca_key[a] && ca_key[a] == sc) return a; return -1; }
static bool kdown(uint16_t c) {
    if (c >= 512) return false;
    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    if (pad_k[c]) return true;
    if (state != ST_PLAY) return ks[c];
    if (c == K_LSHIFT && !ca_key[CA_HAND] && ks[SDL_SCANCODE_RSHIFT]) return true;   // either Shift is the handbrake
    for (int a = 0; a < CA_N; a++) if (ca_key[a] && ka_match(a, c) && ks[ca_key[a]]) return true;
    int o = key_owner(c);
    return ks[c] && (o < 0 || ka_match(o, c));   // a key learned for another action no longer does its usual job
}
static const char *key_name(int a) {
    static char b[CA_N][24];
    if (!ca_key[a]) return CA_KEYS[a];
    snprintf(b[a], sizeof b[a], "%s", SDL_GetScancodeName((SDL_Scancode)ca_key[a]));
    return b[a][0] ? b[a] : "Key";
}
static const char *btn_name(int b);
static void help_controls(int y0) {   // every driving action with its button and key, as set on the Controls page
    text(F0, "Action", 10, y0, DIM); text(F0, "Button", RW / 2 - 20, y0, DIM); text(F0, "Key", RW - 90, y0, DIM);
    for (int a = 0; a < CA_N; a++) {
        int y = y0 + 14 + a * 13;
        text(F0, CA_NAME[a], 10, y, WHITE);
        text(F0, btn_name(ca_btn[a]), RW / 2 - 20, y, GOLD);
        text(F0, key_name(a), RW - 90, y, GOLD);
    }
    text(F0, "Change any of them in Settings, Controls.", 10, y0 + 14 + CA_N * 13 + 4, DIM);
}
static const char *btn_name(int b) {
    switch (b) {
    case SDL_CONTROLLER_BUTTON_B: return "A";
    case SDL_CONTROLLER_BUTTON_A: return "B";
    case SDL_CONTROLLER_BUTTON_Y: return "X";
    case SDL_CONTROLLER_BUTTON_X: return "Y";
    case SDL_CONTROLLER_BUTTON_BACK: return "Select";
    case SDL_CONTROLLER_BUTTON_START: return "Start";
    case SDL_CONTROLLER_BUTTON_GUIDE: return "Menu";
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return "L1";
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return "R1";
    case SDL_CONTROLLER_BUTTON_LEFTSTICK: return "L3";
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return "R3";
    case SDL_CONTROLLER_BUTTON_DPAD_UP: return "D-Pad Up";
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return "D-Pad Down";
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return "D-Pad Left";
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return "D-Pad Right";
    case BT_L2: return "L2";
    case BT_R2: return "R2";
    case BT_L1R1: return "L1 + R1";
    default: return "None";
    }
}
static void ctrl_save(void);
static void ctrl_load(void) {
    int bv = settings_get("gr_bv", 1);
    if (bv >= 4) {
        for (int i = 0; i < CA_N; i++) {   // a button or key number out of range is left off
            char k[8]; snprintf(k, sizeof k, "gr_b%d", i); ca_btn[i] = settings_get(k, CA_DEF[i]); if (ca_btn[i] < -1 || ca_btn[i] > 127) ca_btn[i] = -1;
            snprintf(k, sizeof k, "gr_k%d", i); ca_key[i] = settings_get(k, 0); if (ca_key[i] < 0 || ca_key[i] >= 512) ca_key[i] = 0;
        }
        return;
    }
    // Saved in an older order, with Change View fourth and Fly last: moved to the new order, and buttons still on old defaults to the new ones
    enum { O_VIEW = 3, O_FLY = 11, O_N = 12 };
    static const int OD1[O_N] = {SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
                                 SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_START, BT_L2, BT_R2, SDL_CONTROLLER_BUTTON_RIGHTSTICK, BT_L1R1};   // the first layout
    static const int OD2[O_N] = {SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
                                 BT_L2, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_START, BT_R2, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_GUIDE, BT_L1R1};   // the one hand layout
    int ob[O_N], ok[O_N];
    for (int i = 0; i < O_N; i++) {
        char k[8];
        snprintf(k, sizeof k, "gr_b%d", i); ob[i] = settings_get(k, OD2[i]);
        if (bv < 2 && ob[i] == OD1[i]) ob[i] = OD2[i];
        snprintf(k, sizeof k, "gr_k%d", i); ok[i] = settings_get(k, 0);
    }
    if (bv < 3) {   // Fly moved from L1 and R1 together to Y when nothing else had Y
        bool y_free = true;
        for (int i = 0; i < O_N; i++) if (i != O_VIEW && i != O_FLY && ob[i] == SDL_CONTROLLER_BUTTON_X) y_free = false;
        if (ob[O_FLY] == BT_L1R1 && y_free) ob[O_FLY] = SDL_CONTROLLER_BUTTON_X;
    }
    for (int i = 0, j = 0; i < O_N; i++) if (i != O_VIEW) { ca_btn[j] = ob[i] < -1 || ob[i] > 127 ? -1 : ob[i]; ca_key[j] = ok[i] < 0 || ok[i] >= 512 ? 0 : ok[i]; j++; }   // Change View is gone, Nearer and Farther cover every view
    for (int a = 0; a < CA_N; a++) for (int c = a + 1; c < CA_N; c++) if (ca_btn[c] >= 0 && ca_btn[c] == ca_btn[a]) ca_btn[c] = -1;   // never two actions on one button
    settings_set("gr_bv", 4); settings_set("gr_b11", 0); settings_set("gr_k11", 0);
    ctrl_save();
}
static void ctrl_save(void) { for (int i = 0; i < CA_N; i++) { char k[8]; snprintf(k, sizeof k, "gr_b%d", i); settings_set(k, ca_btn[i]); snprintf(k, sizeof k, "gr_k%d", i); settings_set(k, ca_key[i]); } }
static bool pbtn(int b) {
    if (!pad || b < 0) return false;
    if (b == BT_L2) return SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000;
    if (b == BT_R2) return SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000;
    if (b == BT_L1R1) return SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) && SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
    return SDL_GameControllerGetButton(pad, (SDL_GameControllerButton)b);
}
static void pad_poll(void) {
    memset(pad_k, 0, sizeof pad_k);
    if (!pad) return;
    stick_x = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
    pad_k[K_UP] = pbtn(SDL_CONTROLLER_BUTTON_DPAD_UP);
    pad_k[K_DOWN] = pbtn(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
    pad_k[K_LEFT] = pbtn(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || stick_x < -12000;
    pad_k[K_RIGHT] = pbtn(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || stick_x > 12000;
    if (state == ST_PLAY) {
        pad_k[K_W] = pad_k[K_W] || pbtn(ca_btn[CA_GAS]);
        pad_k[K_S] = pad_k[K_S] || pbtn(ca_btn[CA_BRAKE]);
        pad_k[K_SPACE] = pbtn(ca_btn[CA_ROCKET]);
        pad_k[K_LSHIFT] = pbtn(ca_btn[CA_HAND]);
        pad_k[K_F] = pbtn(ca_btn[CA_FLY]);   // held, it climbs
    }
    if (state == ST_STORE) {   // one item large: R2 and L2 tilt it, R1 and L1 zoom
        pad_k[K_W] = pbtn(BT_R2); pad_k[K_S] = pbtn(BT_L2);
        pad_k[K_D] = pbtn(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER); pad_k[K_A] = pbtn(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
    }
}

// ---------- the Controls page: what each button does, A on a row then the new button to change it
// ct_row, ct_wait are declared in gr_plat.h. ct_wait: frames left to press the new button, 0 when not waiting
#define CT_N (CA_N + 2)       // the actions, then Learn Buttons, then Reset to Defaults
#define CT_LEARN CA_N
#define CT_RESET (CA_N + 1)
// Learn Buttons: asks for each action in turn. A button or a key sets it, the one it already has keeps it.
// Esc or Menu stops and puts every button back as it was. Backspace goes back one step.
static bool wz_on;
static int wz_i, wz_bak_b[CA_N], wz_bak_k[CA_N];
static char wz_note[48];
static float wz_note_t;
static void wz_start(void) { wz_on = true; wz_i = 0; memcpy(wz_bak_b, ca_btn, sizeof ca_btn); memcpy(wz_bak_k, ca_key, sizeof ca_key); wz_note_t = 0; }
static void wz_cancel(void) { memcpy(ca_btn, wz_bak_b, sizeof ca_btn); memcpy(ca_key, wz_bak_k, sizeof ca_key); wz_on = false; }
static void wz_next(void) { if (++wz_i >= CA_N) { wz_on = false; ctrl_save(); } }
static void wz_refuse(const char *why) { snprintf(wz_note, sizeof wz_note, "%s", why); wz_note_t = 1.6f; }
static void wz_button(int b) {
    if (b == SDL_CONTROLLER_BUTTON_GUIDE && ca_btn[wz_i] != SDL_CONTROLLER_BUTTON_GUIDE) { wz_cancel(); return; }   // Menu cancels, unless this action is on Menu: then it keeps it
    if (ca_btn[wz_i] == BT_L1R1 && (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) && pbtn(BT_L1R1)) { wz_next(); return; }   // L1 and R1 together keep the pair
    if (ca_btn[wz_i] == BT_L1R1 && (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) return;   // maybe the first of the pair, wait for the second
    if (ca_btn[wz_i] < 0 && b == SDL_CONTROLLER_BUTTON_DPAD_DOWN) { wz_next(); return; }   // no button, and it stays that way
    if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT || b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) { wz_refuse("Left and Right Steer, Press Another"); return; }
    for (int a = 0; a < wz_i; a++) if (ca_btn[a] == b) { char m[48]; snprintf(m, sizeof m, "Already Used by %s", CA_NAME[a]); wz_refuse(m); return; }
    for (int a = wz_i + 1; a < CA_N; a++) if (ca_btn[a] == b) ca_btn[a] = -1;   // a later action gives it up and is asked for later
    ca_btn[wz_i] = b;
    wz_next();
}
static void wz_key(int sc) {
    if (sc == K_ESC) { wz_cancel(); return; }
    if (sc == K_BKSP) { if (wz_i > 0) wz_i--; return; }
    if (sc == K_LEFT || sc == K_RIGHT || sc == K_A || sc == K_D) { wz_refuse("That Key Steers, Press Another"); return; }
    for (int a = 0; a < wz_i; a++) if (ca_key[a] == sc || (!ca_key[a] && ka_match(a, (uint16_t)sc))) { char m[48]; snprintf(m, sizeof m, "Already Used by %s", CA_NAME[a]); wz_refuse(m); return; }
    for (int a = wz_i + 1; a < CA_N; a++) if (ca_key[a] == sc) ca_key[a] = 0;
    ca_key[wz_i] = ka_match(wz_i, (uint16_t)sc) ? 0 : sc;   // its usual key keeps it as it was
    wz_next();
}
static void draw_wizard(void) {
    darken(0, 0, RW, RH);
    text_c(F1, "Learn Buttons", RW / 2, 8, GOLD);
    char b[48];
    snprintf(b, sizeof b, "Step %d of %d", wz_i + 1, CA_N);
    text_c(F0, b, RW / 2, 40, DIM);
    text_c(F0, "Press the Button or Key For", RW / 2, 70, WHITE);
    text_c(F1, CA_NAME[wz_i], RW / 2, 88, GOLD);
    snprintf(b, sizeof b, "Now %s and %s", btn_name(ca_btn[wz_i]), key_name(wz_i));
    text_c(F0, b, RW / 2, 120, DIM);
    text_c(F0, ca_btn[wz_i] < 0 ? "D-Pad Down Leaves It Without a Button" : "Press the Same One to Keep It", RW / 2, 134, DIM);
    if (wz_note_t > 0) text_c(F0, wz_note, RW / 2, 156, rgb565(240, 120, 90));
    text_c(F0, "Menu or Esc Cancels and Keeps the Old Buttons", RW / 2, RH - 34, WHITE);
    text_c(F0, "Backspace Goes Back a Step", RW / 2, RH - 20, DIM);
}
static void draw_ctrl_page(void) {
    if (wz_on) { draw_wizard(); return; }
    darken(0, 0, RW, RH);
    text_c(F1, "Controls", RW / 2, 4, GOLD);
    text(F0, "Action", 10, 22, DIM); text(F0, "Button", 118, 22, DIM); text(F0, "Key", 214, 22, DIM);
    for (int r = 0; r < CT_N; r++) {
        int y = 34 + r * 11;
        uint16_t col = r == ct_row ? GOLD : WHITE;
        if (r == CT_LEARN) { text(F0, "Learn Buttons", 10, y + 3, col); continue; }
        if (r == CT_RESET) { text(F0, "Reset to Defaults", 10, y + 2, col); continue; }
        text(F0, CA_NAME[r], 10, y, col);
        text(F0, r == ct_row && ct_wait ? "Press One" : btn_name(ca_btn[r]), 118, y, col);
        text(F0, key_name(r), 214, y, ca_key[r] ? col : DIM);
    }
    int y = 34 + CT_N * 11 + 2;
    text(F0, "Steer", 10, y, DIM); text(F0, "D-Pad or Stick", 118, y, DIM); text(F0, "Left Right or A D", 214, y, DIM);
    text(F0, "Fly Tip and Roll", 10, y + 12, DIM); text(F0, "D-Pad", 118, y + 12, DIM); text(F0, "Arrows", 214, y + 12, DIM);
    text(F0, "Fly Up and Down", 10, y + 24, DIM); text(F0, "Gas and Brake", 118, y + 24, DIM); text(F0, "W and S", 214, y + 24, DIM);
    text(F0, "Quit", 10, y + 36, DIM); text(F0, "Menu + Start", 118, y + 36, DIM); text(F0, "Alt F4", 214, y + 36, DIM);
}
static void ctrl_assign(int b) {   // the new button for the waiting row, swapped with any action that had it
    for (int i = 0; i < CA_N; i++) if (i != ct_row && ca_btn[i] == b) ca_btn[i] = ca_btn[ct_row];
    ca_btn[ct_row] = b;
    ct_wait = 0;
    ctrl_save();
}
static void ctrl_assign_key(int sc) {   // a key for the waiting row, swapped with any action that had it learned
    ct_wait = 0;
    if (sc == K_ESC || sc == K_LEFT || sc == K_RIGHT || sc == K_A || sc == K_D) return;
    int nk = ka_match(ct_row, (uint16_t)sc) ? 0 : sc;
    for (int i = 0; i < CA_N; i++) if (i != ct_row && ca_key[i] && ca_key[i] == sc) ca_key[i] = ca_key[ct_row];
    ca_key[ct_row] = nk;
    ctrl_save();
}
static void ctrl_key(uint16_t c) {
    if (wz_on) { wz_key(c); return; }
    if (ct_wait) { ctrl_assign_key(c); return; }
    if (c == K_UP) ct_row = (ct_row + CT_N - 1) % CT_N;
    else if (c == K_DOWN) ct_row = (ct_row + 1) % CT_N;
    else if (c == K_ENTER) {
        if (ct_row == CT_RESET) { for (int i = 0; i < CA_N; i++) { ca_btn[i] = CA_DEF[i]; ca_key[i] = 0; } ctrl_save(); }
        else if (ct_row == CT_LEARN) wz_start();
        else ct_wait = 360;
    }
    else if (c == K_ESC || c == K_M) state = (state_t)page_back;
}

static void play_press(int b) {   // a button pressed while driving: the actions that happen once per press
    if (ca_btn[CA_FLY] == BT_L1R1 && (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) && pbtn(BT_L1R1)) {
        int first = b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER ? SDL_CONTROLLER_BUTTON_RIGHTSHOULDER : SDL_CONTROLLER_BUTTON_LEFTSHOULDER;   // the one pressed first already did its job, take it back
        if (ca_btn[CA_CRUISE] == first) pc.cruise = false;
        if (ca_btn[CA_FAR] == first) handle_key(K_MINUS);
        if (ca_btn[CA_NEAR] == first) handle_key(K_EQUAL);
        if (ca_btn[CA_HUD] == first) handle_key(K_H);
        handle_key(K_F);
        return;
    }
    if (b == ca_btn[CA_FLY]) { handle_key(K_F); return; }
    if (b == ca_btn[CA_BRAKE]) handle_key(K_S);   // a tap on the brake ends cruise
    if (b == ca_btn[CA_CRUISE]) handle_key(K_CAPS);
    if (b == ca_btn[CA_MAP]) handle_key(K_TAB);
    if (b == ca_btn[CA_NEAR]) handle_key(K_MINUS);
    if (b == ca_btn[CA_FAR]) handle_key(K_EQUAL);
    if (b == ca_btn[CA_HUD]) handle_key(K_H);
    if (b == ca_btn[CA_MENU]) handle_key(K_ESC);
    else if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN) handle_key(K_DOWN);
}
static void pad_button(int b) {
    if (b == SDL_CONTROLLER_BUTTON_START && pbtn(SDL_CONTROLLER_BUTTON_GUIDE)) { if (state == ST_PLAY && ca_btn[CA_HUD] == SDL_CONTROLLER_BUTTON_GUIDE) { gx[GX_HUD] = !gx[GX_HUD]; gx_save(); } platform_exit(); return; }   // Menu came first and flipped the HUD, put it back
    if (b == SDL_CONTROLLER_BUTTON_GUIDE && pbtn(SDL_CONTROLLER_BUTTON_START)) { platform_exit(); return; }
    if (state == ST_CTRL && wz_on) { wz_button(b); return; }
    if (state == ST_CTRL && ct_wait) { ctrl_assign(b); return; }
    if (state == ST_PLAY) { play_press(b); return; }
    switch (b) {
    case SDL_CONTROLLER_BUTTON_B: handle_key(K_ENTER); break;
    case SDL_CONTROLLER_BUTTON_A: handle_key(K_ESC); break;
    case SDL_CONTROLLER_BUTTON_DPAD_UP: handle_key(K_UP); break;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: handle_key(K_DOWN); break;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: handle_key(K_LEFT); break;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: handle_key(K_RIGHT); break;
    default:
        if ((state == ST_STORE || state == ST_COLL) && b == SDL_CONTROLLER_BUTTON_X) handle_key(K_O);   // the button marked Y: switch the sort
        else if ((state == ST_STORE || state == ST_COLL) && b == SDL_CONTROLLER_BUTTON_Y) handle_key(K_V);   // the button marked X: buy or sell, or the item alone and back
        else if ((state == ST_COLL || state == ST_FOUND || state == ST_RUMOR) && (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || b == BT_L2)) handle_key(K_Q);   // Inventory tabs
        else if ((state == ST_COLL || state == ST_FOUND || state == ST_RUMOR) && (b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER || b == BT_R2)) handle_key(K_E);
        else if (state == ST_MAP && (b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER || b == BT_R2)) handle_key(K_EQUAL);   // shoulders zoom: right in, left out
        else if (state == ST_MAP && (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || b == BT_L2)) handle_key(K_MINUS);
        else if (state == ST_MAP && b == ca_btn[CA_MAP]) handle_key(K_TAB);
        else if ((state == ST_MENU || state == ST_MAP) && b == ca_btn[CA_MENU]) handle_key(K_ESC);
        break;
    }
}
static void pad_trigger(int axis) { pad_button(axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? BT_L2 : BT_R2); }

// ---------- touch controls for phones and tablets
// The buttons show when the screen is touched, or from the start on a phone or tablet, and hide again when keys or a game
// pad are used (Auto). Driving: a stick that appears wherever the thumb lands on the steering side, or two arrows, and Gas,
// Brake, Rocket, Fly, Handbrake, Menu, Map and View buttons that can each be dragged to a new place. Pages: a D-pad, A and B,
// X for the item alone in a store and + and - on the map. Size, opacity, which side has the Gas, and vibration are settings.
// A press works exactly like the key it stands for: held for as long as the finger stays on it.
enum { TB_GAS, TB_BRAKE, TB_ROCKET, TB_FLY, TB_HAND, TB_MENU, TB_MAP, TB_CAM, TB_LEFT, TB_RIGHT, TB_N };
static const char *const TB_LABEL[TB_N] = {"Gas", "Brake", "Rocket", "Fly", "Handbrake", "Menu", "Map", "View", "<", ">"};
static const float TB_DEF[TB_N][2] = {{0.90f, 0.76f}, {0.75f, 0.85f}, {0.91f, 0.48f}, {0.77f, 0.60f}, {0.61f, 0.89f}, {0.06f, 0.10f}, {0.15f, 0.10f}, {0.94f, 0.25f}, {0.09f, 0.78f}, {0.25f, 0.78f}};
static const float TB_R[TB_N] = {30, 25, 19, 19, 16, 13, 13, 13, 26, 26};
static const uint16_t TB_KEY[TB_N] = {K_UP, K_DOWN, K_SPACE, K_F, K_LSHIFT, K_ESC, K_TAB, 0, K_LEFT, K_RIGHT};
enum { PB_UP, PB_DOWN, PB_LEFT, PB_RIGHT, PB_A, PB_B, PB_X, PB_Y, PB_PLUS, PB_MINUS, PB_TL, PB_TR, PB_DONE, PB_RESET, PB_N };
static const uint16_t PB_KEY[PB_N] = {K_UP, K_DOWN, K_LEFT, K_RIGHT, K_ENTER, K_ESC, K_V, K_O, K_EQUAL, K_MINUS, K_Q, K_E, 0, 0};
static const char *const PB_LABEL[PB_N] = {"^", "v", "<", ">", "A", "B", "X", "Y", "+", "-", "L", "R", "Done", "Reset"};
enum { TS_MODE, TS_STEER, TS_SIZE, TS_OP, TS_SIDE, TS_VIB, TS_FULL, TS_MOVE, TS_RESET, TS_N };
static int tc_set[6] = {0, 0, 1, 1, 0, 0};   // Touch Controls Auto, Steering Stick, Size Medium, Opacity Medium, Gas on the Right, Vibrate On
static const int TS_COUNT[6] = {3, 2, 4, 4, 2, 2};
static const char *const TS_NAME[TS_N] = {"Touch Controls", "Steering", "Size", "Opacity", "Gas On", "Vibrate", "Full Screen", "Move Buttons", "Reset Button Places"};
static const char *const TS_VAL[6][4] = {{"Auto", "Always", "Off"}, {"Stick", "Arrows"}, {"Small", "Medium", "Large", "Extra Large"}, {"Light", "Medium", "Strong", "Solid"}, {"Right", "Left"}, {"On", "Off"}};
static const char *const TS_HELP[TS_N] = {"Auto shows them when you touch the screen.", "Stick appears where your thumb lands.", "How big the buttons are.", "How solid the buttons look.", "Puts Gas and Brake on the left instead.", "A short buzz on each press, on phones that can.", "Fills the whole screen, where the browser allows.", "Drag any driving button to a new place.", "Puts every driving button back where it began."};
static int32_t tc_pos[TB_N];   // a moved button: x and y as thousandths of the screen, x*1000+y. -1: where it began
static bool tc_seen, tc_edit, tc_loaded;
typedef struct { SDL_FingerID id; int role; float x0, y0, x, y, t; bool on; } Finger;   // role: 0 to TB_N-1 a driving button, 100 the stick, 200+ a page button, 300+ dragging a button
static Finger fg[10];
static bool tk_hold[512];   // keys held by fingers
static void touch_load(void) {
    if (tc_loaded) return;
    tc_loaded = true;
    static const char *const K[6] = {"gr_tcm", "gr_tcs", "gr_tcz", "gr_tco", "gr_tch", "gr_tcv"};
    for (int i = 0; i < 6; i++) { int v = settings_get(K[i], tc_set[i]); tc_set[i] = v < 0 || v >= TS_COUNT[i] ? tc_set[i] : v; }
    for (int i = 0; i < TB_N; i++) { char k[12]; snprintf(k, sizeof k, "gr_tp%d", i); int32_t v = settings_get(k, -1); tc_pos[i] = v < 0 || v > 1000999 || v % 1000 > 1000 ? -1 : v; }
}
static void touch_save(void) {
    static const char *const K[6] = {"gr_tcm", "gr_tcs", "gr_tcz", "gr_tco", "gr_tch", "gr_tcv"};
    for (int i = 0; i < 6; i++) settings_set(K[i], tc_set[i]);
    for (int i = 0; i < TB_N; i++) { char k[12]; snprintf(k, sizeof k, "gr_tp%d", i); settings_set(k, tc_pos[i]); }
}
#ifdef __EMSCRIPTEN__
EM_JS(int, web_coarse, (void), { return (window.matchMedia && window.matchMedia("(pointer: coarse)").matches) ? 1 : 0; });
EM_JS(void, web_vibrate, (int ms), { try { if (navigator.vibrate) navigator.vibrate(ms); } catch (e) {} });
EM_JS(int, web_fs_ok, (void), { var d = document; return (d.fullscreenEnabled || d.webkitFullscreenEnabled) ? 1 : 0; });
EM_JS(void, web_fs_want, (void), { window.grWantFs = true; });   // the page asks on the finger or key coming up, which the browser counts as the player asking
static bool touch_menu(void) { return true; }
#else
static int web_coarse(void) { return 0; }
static void web_vibrate(int ms) { (void)ms; }
static int web_fs_ok(void) { return 0; }
static void web_fs_want(void) {}
static bool touch_menu(void) { return tc_seen; }
#endif
static float tc_k(void) { static const float S[4] = {0.8f, 1.0f, 1.22f, 1.45f}; return S[tc_set[TS_SIZE]]; }
static void tb_xy(int i, float *x, float *y) {   // where a driving button is now, in canvas units
    float nx = tc_pos[i] >= 0 ? (tc_pos[i] / 1000) / 1000.0f : TB_DEF[i][0], ny = tc_pos[i] >= 0 ? (tc_pos[i] % 1000) / 1000.0f : TB_DEF[i][1];
    if (tc_set[TS_SIDE]) nx = 1 - nx;
    *x = nx * RW; *y = ny * RH;
}
static bool tb_shown(int i) {
    if (i == TB_LEFT || i == TB_RIGHT) return tc_set[TS_STEER] == 1;
    return true;
}
static bool pb_shown(int i) {
    if (tc_edit) return i == PB_DONE || i == PB_RESET;
    if (i == PB_DONE || i == PB_RESET) return false;
    if (i == PB_X) return state == ST_STORE || state == ST_COLL;
    if (i == PB_Y) return state == ST_STORE || state == ST_COLL;
    if (i == PB_PLUS || i == PB_MINUS) return state == ST_MAP;
    if (i == PB_TL || i == PB_TR) return state == ST_COLL || state == ST_FOUND || state == ST_RUMOR;
    return true;
}
static void pb_xy(int i, float *x, float *y, float *r) {
    float k = tc_k(), dx = 0.14f * RW, dy = 0.74f * RH, arm = 25 * k;
    switch (i) {
    case PB_UP: *x = dx; *y = dy - arm; *r = 14 * k; break;
    case PB_DOWN: *x = dx; *y = dy + arm; *r = 14 * k; break;
    case PB_LEFT: *x = dx - arm; *y = dy; *r = 14 * k; break;
    case PB_RIGHT: *x = dx + arm; *y = dy; *r = 14 * k; break;
    case PB_A: *x = 0.90f * RW; *y = 0.74f * RH; *r = 22 * k; break;
    case PB_B: *x = 0.77f * RW; *y = 0.85f * RH; *r = 19 * k; break;
    case PB_X: *x = 0.91f * RW; *y = 0.47f * RH; *r = 15 * k; break;
    case PB_Y: *x = 0.78f * RW; *y = 0.56f * RH; *r = 15 * k; break;
    case PB_PLUS: *x = 0.91f * RW; *y = 0.47f * RH; *r = 15 * k; break;
    case PB_MINUS: *x = 0.78f * RW; *y = 0.56f * RH; *r = 15 * k; break;
    case PB_TL: *x = 16 * k; *y = 14 * k; *r = 13 * k; break;
    case PB_TR: *x = RW - 16 * k; *y = 14 * k; *r = 13 * k; break;
    case PB_DONE: *x = RW * 0.42f; *y = 30; *r = 18; break;
    default: *x = RW * 0.58f; *y = 30; *r = 18; break;
    }
    if (tc_set[TS_SIDE] && i < PB_DONE) *x = RW - *x;
}
static void tc_press(uint16_t k) {
    if (tc_set[TS_VIB] == 0) web_vibrate(12);
    if (k) handle_key(k);
}
static void touch_reset_fingers(void) { memset(fg, 0, sizeof fg); memset(tk_hold, 0, sizeof tk_hold); touch_steer = 0; }
static void touch_update_on(void) {
    touch_load();
    bool was = tc_on;
    tc_on = tc_set[TS_MODE] == 1 || (tc_set[TS_MODE] == 0 && tc_seen);
    if (was && !tc_on) touch_reset_fingers();
}
static void touch_any_key(void) { if (tc_set[TS_MODE] == 0 && tc_seen) { tc_seen = false; touch_update_on(); } }   // a key or game pad: Auto hides the buttons
static int tc_hit_tb(float px, float py, bool slide_only) {   // the driving button under a finger, generous by a fifth
    int best = -1; float bd = 1e9f;
    for (int i = 0; i < TB_N; i++) {
        if (!tb_shown(i)) continue;
        if (slide_only && i != TB_GAS && i != TB_BRAKE && i != TB_LEFT && i != TB_RIGHT) continue;
        float x, y; tb_xy(i, &x, &y);
        float r = TB_R[i] * tc_k() * 1.2f, d = (px - x) * (px - x) + (py - y) * (py - y);
        if (d < r * r && d < bd) { bd = d; best = i; }
    }
    return best;
}
static int tc_hit_pb(float px, float py) {
    for (int i = 0; i < PB_N; i++) {
        if (!pb_shown(i)) continue;
        float x, y, r; pb_xy(i, &x, &y, &r);
        r *= 1.25f;
        if ((px - x) * (px - x) + (py - y) * (py - y) < r * r) return i;
    }
    return -1;
}
static bool tc_steer_side(float px, float py) { return py > RH * 0.28f && (tc_set[TS_SIDE] ? px > RW * 0.55f : px < RW * 0.45f); }
static void tc_finger_down(SDL_FingerID id, float px, float py) {
    int s = -1;
    for (int i = 0; i < 10; i++) if (!fg[i].on) { s = i; break; }
    if (s < 0) return;
    Finger *f = &fg[s];
    memset(f, 0, sizeof *f);
    f->id = id; f->on = true; f->x0 = f->x = px; f->y0 = f->y = py; f->role = -1;
    if (tc_edit) {
        int p = tc_hit_pb(px, py);
        if (p == PB_DONE) { tc_edit = false; touch_save(); f->on = false; return; }
        if (p == PB_RESET) { for (int i = 0; i < TB_N; i++) tc_pos[i] = -1; f->on = false; return; }
        int b = tc_hit_tb(px, py, false);
        if (b >= 0) f->role = 300 + b;
        return;
    }
    if (state == ST_PLAY) {
        int b = tc_hit_tb(px, py, false);
        if (b >= 0) {
            f->role = b;
            if (b == TB_CAM) { if (tc_set[TS_VIB] == 0) web_vibrate(12); view_set(view_idx() + 1); view_save(); }
            else { tc_press(TB_KEY[b]); tk_hold[TB_KEY[b]] = true; }
            return;
        }
        if (tc_set[TS_STEER] == 0 && tc_steer_side(px, py)) { f->role = 100; return; }
        return;
    }
    int p = tc_hit_pb(px, py);
    if (p >= 0) { f->role = 200 + p; tc_press(PB_KEY[p]); tk_hold[PB_KEY[p]] = true; }
}
static void tc_recount(void) {   // the keys still held by some finger
    memset(tk_hold, 0, sizeof tk_hold);
    touch_steer = 0;
    for (int i = 0; i < 10; i++) {
        Finger *f = &fg[i];
        if (!f->on) continue;
        if (f->role >= 0 && f->role < TB_N && TB_KEY[f->role] && f->role != TB_MENU && f->role != TB_MAP) tk_hold[TB_KEY[f->role]] = true;
        else if (f->role >= 200 && f->role < 200 + PB_N && PB_KEY[f->role - 200]) tk_hold[PB_KEY[f->role - 200]] = true;
        else if (f->role == 100) {
            float R = 34 * tc_k(), v = (f->x - f->x0) / R;
            v = v < -1 ? -1 : v > 1 ? 1 : v;
            float a = fabsf(v), dead = 0.12f;
            touch_steer = a < dead ? 0 : (v > 0 ? 1 : -1) * (a - dead) / (1 - dead);
        }
    }
}
static void tc_finger_move(SDL_FingerID id, float px, float py) {
    for (int i = 0; i < 10; i++) {
        Finger *f = &fg[i];
        if (!f->on || f->id != id) continue;
        f->x = px; f->y = py;
        if (f->role >= 300) {   // dragging a button to a new place, kept inside the screen
            int b = f->role - 300;
            float nx = fminf(0.97f, fmaxf(0.03f, px / RW)), ny = fminf(0.96f, fmaxf(0.05f, py / RH));
            if (tc_set[TS_SIDE]) nx = 1 - nx;
            tc_pos[b] = (int32_t)lrintf(nx * 1000) * 1000 + (int32_t)lrintf(ny * 1000);
        } else if (f->role == TB_GAS || f->role == TB_BRAKE || f->role == TB_LEFT || f->role == TB_RIGHT) {   // a thumb slides from Gas to Brake, or arrow to arrow
            int b = tc_hit_tb(px, py, true);
            if (b >= 0 && b != f->role) { f->role = b; tc_press(TB_KEY[b]); }
        } else if (f->role == 100) {
            float R = 34 * tc_k(), dx = f->x - f->x0, dy = f->y - f->y0, d = sqrtf(dx * dx + dy * dy);
            if (d > R * 1.6f) { f->x0 = f->x - dx / d * R * 1.6f; f->y0 = f->y - dy / d * R * 1.6f; }   // a thumb that runs far drags the stick along
        }
    }
    tc_recount();
}
static void tc_finger_up(SDL_FingerID id) {
    for (int i = 0; i < 10; i++) if (fg[i].on && fg[i].id == id) fg[i].on = false;
    tc_recount();
}
static void touch_event(const SDL_Event *e) {
    float px = e->tfinger.x * RW, py = e->tfinger.y * RH;
    if (e->type == SDL_FINGERDOWN) {
        if (!tc_seen) { tc_seen = true; touch_update_on(); }
        if (!tc_on) return;
        tc_finger_down(e->tfinger.fingerId, px, py);
        tc_recount();
    } else if (e->type == SDL_FINGERMOTION) { if (tc_on) tc_finger_move(e->tfinger.fingerId, px, py); }
    else if (e->type == SDL_FINGERUP) tc_finger_up(e->tfinger.fingerId);
}
static void touch_hold(float dt) {   // after the game pad is read: the keys fingers hold, and the D-pad repeats while held
    static bool init;
    if (!init) { init = true; touch_load(); if (web_coarse() || getenv("GR_TOUCH")) tc_seen = true; touch_update_on(); }   // test: GR_TOUCH shows them on a computer
    static int last_state = -1;
    if ((int)state != last_state) {   // a new page: fingers held from the last one do nothing until lifted
        if (last_state >= 0) for (int i = 0; i < 10; i++) if (fg[i].on && fg[i].role < 300) fg[i].role = -1;
        last_state = (int)state;
        tc_recount();
    }
    if (!tc_on) return;
    for (int k = 0; k < 512; k++) if (tk_hold[k]) pad_k[k] = true;
    for (int i = 0; i < 10; i++) {
        Finger *f = &fg[i];
        if (!f->on || f->role < 200 || f->role > 200 + PB_RIGHT) continue;
        f->t += dt;
        if (f->t > 0.4f) { f->t -= 0.11f; handle_key(PB_KEY[f->role - 200]); }   // held: it repeats like a key
    }
}
// drawing: soft see-through discs over everything, the label in the canvas under them
static void tc_disc(float cx, float cy, float r, int fr, int fgc, int fb, float fa, float ra) {
    GV *v = bat_room(&bat[BT_TOUCH], 24 * 3 + 24 * 6);
    float op = (0.35f + 0.22f * tc_set[TS_OP]) * (tc_set[TS_OP] == 3 ? 1.5f : 1);
    int A = (int)fminf(255, 255 * fa * op), RA = (int)fminf(255, 255 * ra * op);
    for (int i = 0; i < 24; i++) {
        float a0 = i * 6.2832f / 24, a1 = (i + 1) * 6.2832f / 24;
        float x0 = cx + cosf(a0) * r, y0 = cy + sinf(a0) * r, x1 = cx + cosf(a1) * r, y1 = cy + sinf(a1) * r;
        gvc(v++, cx, cy - r * 0.3f, fr, fgc, fb, A); gvc(v++, x0, y0, fr / 2, fgc / 2, fb / 2, A); gvc(v++, x1, y1, fr / 2, fgc / 2, fb / 2, A);
        float ri = r - 1.6f, xi0 = cx + cosf(a0) * ri, yi0 = cy + sinf(a0) * ri, xi1 = cx + cosf(a1) * ri, yi1 = cy + sinf(a1) * ri;
        gvc(v++, xi0, yi0, 255, 255, 255, RA); gvc(v++, x0, y0, 255, 255, 255, RA); gvc(v++, x1, y1, 255, 255, 255, RA);
        gvc(v++, xi0, yi0, 255, 255, 255, RA); gvc(v++, x1, y1, 255, 255, 255, RA); gvc(v++, xi1, yi1, 255, 255, 255, RA);
    }
}
static bool tc_held_tb(int b) { for (int i = 0; i < 10; i++) if (fg[i].on && (fg[i].role == b || fg[i].role == 300 + b)) return true; return false; }
static bool tc_held_pb(int p) { for (int i = 0; i < 10; i++) if (fg[i].on && fg[i].role == 200 + p) return true; return false; }
static void touch_draw(void) {
    if (!tc_on) return;
    bool play = state == ST_PLAY || tc_edit;
    if (play) {
        for (int i = 0; i < TB_N; i++) {
            if (!tb_shown(i)) continue;
            float x, y; tb_xy(i, &x, &y);
            float r = TB_R[i] * tc_k();
            bool h = tc_held_tb(i);
            int cr = i == TB_GAS ? 60 : i == TB_BRAKE ? 150 : i == TB_ROCKET ? 160 : i == TB_FLY ? 60 : 70, cg = i == TB_GAS ? 160 : i == TB_BRAKE ? 50 : i == TB_ROCKET ? 100 : i == TB_FLY ? 120 : 80, cb = i == TB_GAS ? 80 : i == TB_BRAKE ? 50 : i == TB_ROCKET ? 30 : i == TB_FLY ? 180 : 100;
            tc_disc(x, y, h ? r * 0.92f : r, h ? 255 : cr, h ? 210 : cg, h ? 70 : cb, h ? 0.95f : 0.45f, 0.7f);   // held: gold
            const a11_font_t *f = text_w(F0, TB_LABEL[i]) < r * 1.9f ? F0 : F0;
            text_c(f, TB_LABEL[i], (int)x, (int)y - 4, WHITE);
        }
        if (tc_set[TS_STEER] == 0) {   // the stick where the thumb is, or a faint ring where it usually goes
            Finger *sf = NULL;
            for (int i = 0; i < 10; i++) if (fg[i].on && fg[i].role == 100) sf = &fg[i];
            float R = 34 * tc_k();
            if (sf && !tc_edit) {
                tc_disc(sf->x0, sf->y0, R, 40, 44, 60, 0.35f, 0.5f);
                float dx = fminf(R, fmaxf(-R, sf->x - sf->x0));
                tc_disc(sf->x0 + dx, sf->y0, R * 0.45f, 230, 230, 240, 0.7f, 0.8f);
            } else {
                float x = (tc_set[TS_SIDE] ? 0.86f : 0.14f) * RW, y = 0.76f * RH;
                tc_disc(x, y, R, 40, 44, 60, 0.18f, 0.3f);
                text_c(F0, "Steer", (int)x, (int)y - 4, rgb565(200, 200, 210));
            }
        }
    }
    if (!play || tc_edit) for (int i = 0; i < PB_N; i++) {
        if (!pb_shown(i)) continue;
        float x, y, r; pb_xy(i, &x, &y, &r);
        bool h = tc_held_pb(i);
        tc_disc(x, y, h ? r * 0.92f : r, h ? 255 : 60, h ? 210 : 66, h ? 70 : 90, h ? 0.95f : 0.45f, 0.7f);
        text_c(F0, PB_LABEL[i], (int)x, (int)y - 4, WHITE);
    }
    if (tc_edit) { text_c(F0, "Drag any button to move it.", RW / 2, 56, WHITE); }
}
// the Touch Controls page
static void draw_touch_page(void) {
    touch_load();
    if (tc_edit) return;   // moving buttons: only the buttons and Done show, over the view
    darken(0, 0, RW, RH);
    text_c(F1, "Touch Controls", RW / 2, 4, GOLD);
    for (int r = 0; r < TS_N; r++) {
        char b[48];
        int y = 26 + r * 14;
        uint16_t col = r == tp_row ? GOLD : WHITE;
        if (r == tp_row) gloss_rect(6, y - 1, RW - 6, y + 12, sel_bar());
        text(F0, TS_NAME[r], 10, y, col);
        if (r < 6) { snprintf(b, sizeof b, r == tp_row ? "< %s >" : "  %s", TS_VAL[r][tc_set[r]]); text(F0, b, 130, y, col); }
        else if (r == TS_FULL && !web_fs_ok()) text(F0, "  Not in This Browser", 130, y, DIM);
    }
    text_c(F0, TS_HELP[tp_row], RW / 2, 26 + TS_N * 14 + 6, DIM);
    if (tc_set[TS_MODE] == 2) text_c(F0, "Touch Controls are off. Touch the screen and turn them back on here.", RW / 2, 26 + TS_N * 14 + 20, DIM);
    if (KEY_HINTS) text(F0, "Enter Changes   Esc Back", 10, RH - 12, DIM);
}
static void touch_page_key(uint16_t c) {
    touch_load();
    if (tc_edit) { if (c == K_ESC || c == K_ENTER) { tc_edit = false; touch_save(); } return; }
    if (c == K_UP || c == K_W) tp_row = (tp_row + TS_N - 1) % TS_N;
    else if (c == K_DOWN || c == K_S) tp_row = (tp_row + 1) % TS_N;
    else if (c == K_ESC || c == K_M) state = (state_t)page_back;
    else if (tp_row < 6 && (c == K_LEFT || c == K_RIGHT || c == K_ENTER || c == K_A || c == K_D)) {
        int d = c == K_LEFT || c == K_A ? -1 : 1;
        tc_set[tp_row] = (tc_set[tp_row] + d + TS_COUNT[tp_row]) % TS_COUNT[tp_row];
        if (tp_row == TS_MODE && tc_set[TS_MODE] != 2) tc_seen = true;   // turned on from here: show them now
        touch_save(); touch_update_on(); touch_reset_fingers();
    } else if (c == K_ENTER) {
        if (tp_row == TS_FULL) { if (web_fs_ok()) web_fs_want(); }
        else if (tp_row == TS_MOVE) { tc_seen = true; touch_update_on(); if (tc_on) { touch_reset_fingers(); tc_edit = true; } }
        else if (tp_row == TS_RESET) { for (int i = 0; i < TB_N; i++) tc_pos[i] = -1; touch_save(); pop("Buttons Back in Place"); }
    }
}

// ---------- the main loop
static SDL_Window *win;
static Uint64 t_last, t_meter;
static int meter_frames;
static float meter_fps, meter_ms;
static double work_ms, present_ms, swap_ms;
static int auto_frames = -1;   // test: GR_SHOT=file and GR_FRAMES=n save the screen after n frames and quit
static bool trig_l, trig_r;
// Test GR_ECOTEST: a trader's 40 trips at each Economy from $1,000, a sharp one who reads every price nearby, and a casual one who picks a near town and things at random.
static void eco_test(void) {
    static Site ss[160]; static Item cat[200];
    Site home; { int n = store_near(pc.p.x, pc.p.z, 6000, ss, 160); if (!n) return; home = ss[0]; }
    int day0 = t_day;
    for (int lv = 0; lv < 6; lv++) for (int who = 0; who < 2; who++) {
        eco_v = lv; t_day = day0;
        Site at = home; double cash = 1000, sum_m = 0, gas_all = 0; int trips = 0, lost = 0, stuck = 0; uint32_t r = 77 + (uint32_t)who;
        double c10 = 0, c20 = 0;
        for (int tr = 0; tr < 40; tr++) {
            st_cur = at; chunks_update(at.x, at.z, 1000); store_catalog();
            int nc = ncat; memcpy(cat, cat_it, sizeof cat);
            int n = store_near(at.x, at.z, 7000, ss, 160); double best = -1e18, bcost = 0, bgas = 0; int bd = -1, tries = who ? 1 : n;
            for (int q = 0; q < tries; q++) {
                int d = q;
                if (who) { int near[4], nn = 0; for (int k = 0; k < 4; k++) { float bb = 1e18f; int bi = -1; for (int i = 0; i < n; i++) { bool used = ss[i].key == at.key; for (int u = 0; u < nn; u++) used |= near[u] == i; float dd = hypotf(ss[i].x - at.x, ss[i].z - at.z); if (!used && dd < bb) { bb = dd; bi = i; } } if (bi >= 0) near[nn++] = bi; } if (!nn) break; d = near[(r = r * 1664525u + 1013904223u) >> 8 & 0xffff % (unsigned)nn] ; }
                if (ss[d].key == at.key) continue;
                double km = hypotf(ss[d].x - at.x, ss[d].z - at.z) / 1000 * 1.3, gas = km / 30 * gas_price(&at) / TANK_X[tank_ix()], left = cash - gas, cost = 0, back = 0;
                bool taken[200] = {0};
                for (int b = 0; b < 8; b++) {   // up to eight things a trip
                    double bg = who ? -1e18 : 0; int bi = -1;
                    if (who) { for (int t = 0; t < 30 && bi < 0; t++) { int i = (int)(((r = r * 1664525u + 1013904223u) >> 8) % (unsigned)(nc ? nc : 1)); if (nc && !taken[i] && buy_at(&cat[i], &at, t_day) <= left && sell_at(&cat[i], &ss[d], t_day + 1) > buy_at(&cat[i], &at, t_day) * 0.95) bi = i; } }
                    else for (int i = 0; i < nc; i++) if (!taken[i]) { int p = buy_at(&cat[i], &at, t_day); if (p > left) continue; double g = sell_at(&cat[i], &ss[d], t_day + 1) - p; if (g > bg) { bg = g; bi = i; } }
                    if (bi < 0) break;
                    double p = buy_at(&cat[bi], &at, t_day); taken[bi] = true; left -= p; cost += p; back += sell_at(&cat[bi], &ss[d], t_day + 1);
                }
                double net = back - cost - gas;
                if (net / (1 + km * 0) > best) { best = net; bd = d; bcost = cost; bgas = gas; }
            }
            if (bd < 0) { stuck++; t_day++; continue; }
            cash += best; trips++; gas_all += bgas; if (bcost > 0) sum_m += (best + bgas) / bcost; lost += best < 0;
            if (tr == 9) c10 = cash;
            if (tr == 19) c20 = cash;
            at = ss[bd]; t_day++;
        }
        SDL_Log("eco %-9s %s: $1000 to $%.0f after 10, $%.0f after 20, $%.0f after 40 trips. margin %.0f%% a trip before gas, gas $%.0f a trip, %d trips at a loss, %d stuck", ECO[lv].name, who ? "casual" : "sharp ", c10, c20, cash, trips ? sum_m / trips * 100 : 0, trips ? gas_all / trips : 0, lost, stuck);
    }
}
static void save_shot(const char *path) {
    if (getenv("GR_ECOTEST")) eco_test();
    if (getenv("GR_COUNT")) {   // test: how many of each kind are in the land made so far
        int n[P_COUNT] = {0};
        for (int i = 0; i < CHN * CHN; i++) if (chunks[i].ok) for (int k = 0; k < chunks[i].n; k++) n[chunks[i].o[k].type]++;
        SDL_Log("parts %d of %d, count: cow %d sheep %d horse %d goat %d pig %d deer %d rabbit %d ffence %d prize %d barn %d silo %d garage %d bldg %d", lib_used, LIB_CAP, n[P_COW], n[P_SHEEP], n[P_HORSE], n[P_GOAT], n[P_PIG], n[P_DEER], n[P_RABBIT], n[P_FFENCE], n[P_PRIZE], n[P_BARN], n[P_SILO], n[P_GARAGE], n[P_BLDG]);
        int gn = 0; for (int i = 0; i < CHN * CHN; i++) if (chunks[i].ok) for (int k = 0; k < chunks[i].n; k++) gn += chunks[i].o[k].alive && chunks[i].o[k].sc > 3 && is_animal(chunks[i].o[k].type);
        SDL_Log("giants %d", gn);
        for (int i = 0; i < MAXVEH; i++) if (veh[i].on) { Veh *v = &veh[i]; float t = road_top(v->p.x, v->p.z, v->p.y + 1); SDL_Log("veh %d kind %d who %d act %d lat %.1f cur %.1f brk %d state %d above road %.2f pitch %.3f bridge %.1f bp %.3f br %.3f", i, v->kind, v->who, v->act, v->lat, v->cur, v->brk, v->state, v->p.y - t, v->pitch, deck_h(v->p.x, v->p.z) > -1e8f ? deck_h(v->p.x, v->p.z) - road_h(v->p.x, v->p.z) : 0.0f, v->bp, v->br); }
        SDL_Log("dog %d cat %d lizard %d ostrich %d camel %d llama %d bear %d zebra %d giraffe %d elephant %d acacia %d", n[P_DOG], n[P_CAT], n[P_LIZARD], n[P_OSTRICH], n[P_CAMEL], n[P_LLAMA], n[P_BEAR], n[P_ZEBRA], n[P_GIRAFFE], n[P_ELEPHANT], n[P_ACACIA]);
    }
    uint8_t *px = malloc((size_t)scr_w * scr_h * 4);
    glReadPixels(0, 0, scr_w, scr_h, GL_RGBA, GL_UNSIGNED_BYTE, px);
    FILE *f = fopen(path, "wb");
    if (f) {
        fprintf(f, "P6\n%d %d\n255\n", scr_w, scr_h);
        for (int y = scr_h - 1; y >= 0; y--) for (int x = 0; x < scr_w; x++) fwrite(px + ((size_t)y * scr_w + x) * 4, 1, 3, f);
        fclose(f);
    }
    free(px);
}
#ifdef __EMSCRIPTEN__
static EM_BOOL web_hidden(int t, const EmscriptenVisibilityChangeEvent *e, void *u) { (void)t; (void)u; if (e->hidden) { save_all(); settings_flush(); } return 0; }
static const char *web_leave(int t, const void *e, void *u) { (void)t; (void)e; (void)u; save_all(); settings_flush(); return NULL; }
#endif
static void main_step(void) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT: platform_exit(); break;
        case SDL_WINDOWEVENT:   // the browser page changed shape: match the canvas to it
            if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED || e.window.event == SDL_WINDOWEVENT_RESIZED) {
                SDL_GL_GetDrawableSize(win, &scr_w, &scr_h);
                int nw = (int)lrintf(240.0f * scr_w / (scr_h > 0 ? scr_h : 1)) & ~1;
                RW = nw < RW_MIN ? RW_MIN : nw > RW_MAX ? RW_MAX : nw;
                foc = fminf(RW, RH * 4 / 3.0f) * 0.5f / tanf(36.0f * DEG);
                midx = RW / 2.0f; midy = RH / 2.0f;
                map_row = 0;   // redraw the map at the new width
            }
            break;
        case SDL_TEXTINPUT: if (state == ST_RENAME) rename_text(e.text.text); break;
        case SDL_FINGERDOWN: case SDL_FINGERMOTION: case SDL_FINGERUP: touch_event(&e); break;
        case SDL_KEYDOWN:
            if (!e.key.repeat) touch_any_key();
            if (e.key.keysym.scancode == SDL_SCANCODE_F4 && (e.key.keysym.mod & KMOD_ALT)) { platform_exit(); break; }
            if (e.key.keysym.scancode < 512) {
                int sc = e.key.keysym.scancode, o = state == ST_PLAY ? key_owner(sc) : -1;
                if (e.key.repeat && state == ST_CTRL) break;
                if (e.key.repeat && state == ST_STORE && sc != K_UP && sc != K_DOWN && sc != K_LEFT && sc != K_RIGHT && sc != K_W && sc != K_A && sc != K_S && sc != K_D) break;   // a held key buys or sells once
                if (e.key.repeat && state == ST_PLAY && (sc == K_ENTER || sc == K_F || sc == K_Y)) break;   // a Fly key held from a menu, or held while landing, never takes off by itself
                handle_key((uint16_t)(o >= 0 ? CA_KDEF[o] : sc));   // a learned key does its action's job while driving
            }
            break;
        case SDL_CONTROLLERDEVICEADDED: if (!pad) pad = SDL_GameControllerOpen(e.cdevice.which); break;
        case SDL_CONTROLLERBUTTONDOWN: touch_any_key(); pad_poll(); pad_button(e.cbutton.button); break;
        case SDL_CONTROLLERAXISMOTION:
            if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT) { bool d = e.caxis.value > 16000; if (d && !trig_l) pad_trigger(e.caxis.axis); trig_l = d; }
            if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) { bool d = e.caxis.value > 16000; if (d && !trig_r) pad_trigger(e.caxis.axis); trig_r = d; }
            break;
        }
    }
    pad_poll();
    touch_hold(1 / 60.0f);
    if (ct_wait && --ct_wait == 0) {}   // no button pressed in time: the old one stays
    if (wz_note_t > 0) wz_note_t -= 1 / 60.0f;
    Uint64 now = SDL_GetPerformanceCounter(), fq = SDL_GetPerformanceFrequency();
    float dt = (float)((double)(now - t_last) / fq);
    t_last = now;
    if (dt > 0.06f) dt = 0.06f;
    gl_begin_frame();
    game_frame(dt);
    if (gx[GX_METER] && state == ST_PLAY && !dash_on()) {   // the frame meter, while driving only so it never covers a page. Frames a second, and the main chip time a frame.
        char s[32];
        if (gx[GX_METER] == 1) snprintf(s, sizeof s, "%.0f fps", meter_fps);
        else if (gx[GX_METER] == 2) snprintf(s, sizeof s, "%.1f ms", meter_ms);
        else snprintf(s, sizeof s, "%.0f fps %.1f ms", meter_fps, meter_ms);
        int my = RH - 24;   // just above the health bar
        if (gx[GX_GLASS]) gl_glass(1, my - 1, 6 + text_w(F0, s), my + 12, 0);
        text(F0, s, 4, my, rgb565(200, 230, 200));
    }
    work_ms += (double)(SDL_GetPerformanceCounter() - now) * 1000.0 / fq;
    Uint64 tp = SDL_GetPerformanceCounter();
    gl_present();
    Uint64 ts = SDL_GetPerformanceCounter();
    SDL_GL_SwapWindow(win);
#ifdef __EMSCRIPTEN__
    static bool told; if (!told) { told = true; web_ready(); }   // the first picture is up: the page takes its Loading away
#endif
    present_ms += (double)(ts - tp) * 1000.0 / fq;
    swap_ms += (double)(SDL_GetPerformanceCounter() - ts) * 1000.0 / fq;
    meter_frames++;
    if ((double)(now - t_meter) / fq >= 1.0) {
        meter_fps = meter_frames / (float)((double)(now - t_meter) / fq);
        meter_ms = (float)(work_ms / meter_frames);
        static int logn;
        if (getenv("GR_LOG") || logn++ % 10 == 0) SDL_Log("fps %.1f, game %.1f ms, GL calls %.1f ms, swap %.1f ms a frame, %d faces", meter_fps, meter_ms, present_ms / meter_frames, swap_ms / meter_frames, last_items);
        // Auto Quality: frames late, the view comes in a step. Plenty of time left, it goes back out toward the setting.
        float busy = meter_ms + (float)(present_ms / meter_frames);
        if (gx[GX_AUTO] && state == ST_PLAY) {
            if (meter_fps < 55 && auto_k * DIST_M[gx[GX_DIST]] > 1.0f) auto_k *= 0.88f;   // never nearer than Medium
            else if (meter_fps >= 58 && busy < 10 && auto_k < 1) auto_k = fminf(1, auto_k * 1.06f);
        }
        meter_frames = 0; work_ms = 0; present_ms = 0; swap_ms = 0; t_meter = now;
        settings_flush();
    }
    if (auto_frames == 2 && getenv("GR_FACELOG")) { face_log = true; memset(face_by, 0, sizeof face_by); }
    if (auto_frames > 0 && --auto_frames == 0) { if (face_log) for (int i = 0; i < P_COUNT; i++) if (face_by[i] > 400) SDL_Log("faces %d %s", face_by[i], TY_NAME[i] ? TY_NAME[i] : "other"); SDL_Log("shot taken, state %d, %d faces, %d dropped", state, last_items, ndrop); save_shot(getenv("GR_SHOT")); sdl_quit = true; }
}
int main(int argc, char **argv) {
    (void)argc; (void)argv;
#ifndef __APPLE__
    SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER, "1");
#endif
#ifdef __APPLE__
    if (getenv("GR_SHOT")) SDL_SetHint(SDL_HINT_MAC_BACKGROUND_APP, "1");   // test pictures: a background app, so it never takes the focus
#endif
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) { SDL_Log("SDL_Init: %s", SDL_GetError()); return 1; }
#ifndef __APPLE__   // the Mac test build uses the Mac's own OpenGL 2.1, which runs the same shaders
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#endif
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    settings_load_all();
    if (settings_get("gr_g3", 1)) { SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4); }   // Smooth Edges
#ifdef __EMSCRIPTEN__
    win = SDL_CreateWindow("Grode Road", 0, 0, 960, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);   // the page sets the canvas size
#else
    SDL_DisplayMode dm;
    int ww = 640, wh = 480;
    if (SDL_GetCurrentDisplayMode(0, &dm) == 0 && dm.w > 0) { ww = dm.w; wh = dm.h; }
    if (getenv("GR_WINDOW")) { ww = 640; wh = 480; if (getenv("GR_SIZE")) sscanf(getenv("GR_SIZE"), "%dx%d", &ww, &wh); }
    win = SDL_CreateWindow("Grode Road", 0, 0, ww, wh, SDL_WINDOW_OPENGL | (getenv("GR_WINDOW") ? 0 : SDL_WINDOW_FULLSCREEN) | (getenv("GR_HIDE") ? SDL_WINDOW_HIDDEN : 0));
#endif
    if (!win && settings_get("gr_g3", 1)) {   // no smooth edges on this screen: try again without
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 0); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 0);
#ifdef __EMSCRIPTEN__
        win = SDL_CreateWindow("Grode Road", 0, 0, 960, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);   // the page sets the canvas size
#else
        win = SDL_CreateWindow("Grode Road", 0, 0, ww, wh, SDL_WINDOW_OPENGL | (getenv("GR_WINDOW") ? 0 : SDL_WINDOW_FULLSCREEN) | (getenv("GR_HIDE") ? SDL_WINDOW_HIDDEN : 0));
#endif
    }
    if (!win) { SDL_Log("window: %s", SDL_GetError()); return 1; }
    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    if (!ctx) { SDL_Log("GL context: %s", SDL_GetError()); return 1; }
#ifndef __EMSCRIPTEN__
    if (!gl_load()) return 1;
#endif
    SDL_GL_SetSwapInterval(0);   // Loading never waits for the screen
    SDL_GL_GetDrawableSize(win, &scr_w, &scr_h);
    RH = 240;
    RW = (int)lrintf(240.0f * scr_w / scr_h) & ~1;
    if (RW < RW_MIN) RW = RW_MIN;
    if (RW > RW_MAX) RW = RW_MAX;
    SDL_ShowCursor(SDL_DISABLE);
    fb_a = calloc((size_t)RW_MAX * RH, 2);   // room for the widest window, the browser page can change shape
    bg_buf = calloc((size_t)RW_MAX * RH, 2);
    fb = fb_a;
    gl_setup();
    for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_IsGameController(i)) { pad = SDL_GameControllerOpen(i); break; }
    game_init();
    SDL_GL_SetSwapInterval(getenv("GR_VSYNC") ? atoi(getenv("GR_VSYNC")) : 1);
    ctrl_load();
    SDL_Log("screen %dx%d, canvas %dx%d, %s", scr_w, scr_h, RW, RH, pad ? SDL_GameControllerName(pad) : "no game pad");
    if (getenv("GR_SHOT")) {
        auto_frames = getenv("GR_FRAMES") ? atoi(getenv("GR_FRAMES")) : 60;
        if (getenv("GR_DRIVE")) start_drive();
        if (getenv("GR_SCENE")) {   // test: time of day, night look and weather held still, as tod,night,weather
            float t = 0.92f; int nl = 0, w = 0;
            sscanf(getenv("GR_SCENE"), "%f,%d,%d", &t, &nl, &w);
            tod = t; sk[SK_NIGHT] = nl; sk[SK_DAYLEN] = 0; wx_from = wx_to = w; wx_k = 1; sk[SK_WCHANGE] = 0;
        }
        if (getenv("GR_NOHUD")) { gx[GX_HUD] = 0; gx[GX_METER] = 0; }   // test: a clean picture
        bf_all = getenv("GR_BLDGFREE") != NULL;
        if (getenv("GR_FREECOUNT")) { int nf[2] = {0, 0}, na[2] = {0, 0}; for (int i = 0; i < CHN * CHN; i++) if (chunks[i].ok) for (int k = 0; k < chunks[i].n; k++) { Obj *o = &chunks[i].o[k]; int w = o->type == P_BLDG ? 0 : o->type == P_HOUSE ? 1 : -1; if (w < 0) continue; na[w]++; if (lib_free0[o->type] && o->var >= lib_free0[o->type]) nf[w]++; } SDL_Log("free buildings: city %d of %d, houses %d of %d, free0 %d %d, nv %d %d, detail %d", nf[0], na[0], nf[1], na[1], lib_free0[P_BLDG], lib_free0[P_HOUSE], lib_nv[P_BLDG], lib_nv[P_HOUSE], gx[GX_DETAIL]); }   // test: how many free model buildings are near
        if (getenv("GR_BRAKETEST")) {   // test: Brake, Handbrake and both from 30 m/s, straight, half and full steer: the same stop, then reverse. Then let go and press again while backing up
            start_drive();
            for (int s = 0; s < 3; s++) for (int w = 0; w < 3; w++) {
                place_on_road(ns_x(0, 0), 0, 0); pc.hp = 100; pc.rev = false; pc.air = false; fuel_put(1);
                v3 p0 = pc.p; float y0 = pc.yaw, t = 0, stop = -1, back = -1, far = 0, side = 0;
                pc.vel = V3(sinf(pc.yaw) * 30, 0, cosf(pc.yaw) * 30);
                for (; t < 8; t += 1 / 60.0f) {
                    player_update(1 / 60.0f, 0, w != 1, s * 0.5f, w != 0);
                    float sp = hypotf(pc.vel.x, pc.vel.z);
                    if (stop < 0) { side = fmaxf(side, fabsf(wrap_pi(atan2f(pc.vel.x, pc.vel.z) - pc.yaw)) * (sp > 3)); far = hypotf(pc.p.x - p0.x, pc.p.z - p0.z); if (sp < 0.6f) stop = t; }
                    else if (back < 0 && pc.spd < -1) back = t;
                }
                float r1 = pc.spd; player_update(1 / 60.0f, 0, 0, 0, false); for (int k = 0; k < 20; k++) player_update(1 / 60.0f, 0, w != 1, 0, w != 0);
                SDL_Log("brake %s, steer %.1f: stopped in %.2f s and %.1f m, turned %.0f, slide %.0f degrees, backing up at %.2f s, %.1f m/s, pressed again %.1f m/s", w == 0 ? "Brake" : w == 1 ? "Handbrake" : "both", s * 0.5f, stop, far, wrap_pi(pc.yaw - y0) / DEG, side / DEG, back, r1, pc.spd);
            }
        }
        if (getenv("GR_TAKETEST")) {   // test: pick up prizes near the start, then they stay gone with the land made again, at another Detail and through a saved game. Run it twice: the second run finds them gone from the start
            static Chunk tc; int seen = 0, gone0 = 0, took = 0, back = 0, backd = 0, backw = 0, other = 0, dn0 = tk_n, det = gx[GX_DETAIL];
            taken_load(); dn0 = tk_n;
            for (int p = 0; p < 5; p++) {
                if (p == 2) gx[GX_DETAIL] = det ? 0 : 2;
                if (p == 3) { gx[GX_DETAIL] = det; char *w = world_file_text(); tk_n = 0; blob_save("taken", ""); if (!w || !world_file_apply(w)) SDL_Log("FAIL: saved game not read"); free(w); }
                if (p == 4) wseed ^= 0x55;
                for (int cz = -20; cz < 20; cz++) for (int cx = -20; cx < 20; cx++) {
                    gen_chunk(&tc, cx, cz);
                    for (int i = 0; i < tc.n; i++) if (tc.o[i].type == P_PRIZE) {
                        Obj *o = &tc.o[i];
                        if (p == 0) { seen++; if (!o->alive) gone0++; else { if (!took) SDL_Log("first prize %s at %.1f %.1f", prize_name(o->var), o->x, o->z); if (!getenv("GR_TAKELOOK")) { prize_take(o); took++; } } }
                        else if (o->alive) { if (p == 1) back++; else if (p == 2) backd++; else if (p == 3) backw++; else other++; }
                    }
                }
                if (p == 4) wseed ^= 0x55;
                if (getenv("GR_TAKELOOK")) break;
            }
            SDL_Log("prizes %d, kept from before %d, gone at the start %d, taken now %d. Back after: made again %d, other Detail %d, saved game %d. Another world has %d", seen, dn0, gone0, took, back, backd, backw, other);
        }
        if (getenv("GR_PRIZECOUNT")) {   // test: how many prizes each kind of land gets, on roofs and on the ground, over a wide area
            static Chunk tc; int nc[8] = {0}, nr[8] = {0}, ng[8] = {0};
            for (int cz = -150; cz < 150; cz += 3) for (int cx = -300; cx < 300; cx += 3) {
                BMix bm; biome_mix(cx * CHUNK + CHUNK / 2, cz * CHUNK + CHUNK / 2, &bm);
                gen_chunk(&tc, cx, cz); nc[bm.dom]++;
                for (int i = 0; i < tc.n; i++) if (tc.o[i].type == P_PRIZE) { if (tc.o[i].y > ground_h(tc.o[i].x, tc.o[i].z) + 2) nr[bm.dom]++; else ng[bm.dom]++; }
            }
            for (int b = 0; b < 6; b++) SDL_Log("land %d: %d pieces, %.1f roof and %.1f ground prizes a square km", b, nc[b], nr[b] / (nc[b] * 0.004096f + 1e-6f), ng[b] / (nc[b] * 0.004096f + 1e-6f));
        }
        if (getenv("GR_UFO")) { ufo.st = UF_CHASE; ufo.var = 0; ufo.p = vadd(pc.p, V3(30, 15, 0)); ufo.t = 0; }   // test: a saucer starts chasing at once
        if (getenv("GR_BIOME")) {   // test: drive in the land given, 0 city to 5 forest
            int want = atoi(getenv("GR_BIOME")), woods = want == 6, sav = want == 7;   // 6: the autumn woods, 7: the savanna
            if (woods) want = B_FOREST;
            if (sav) want = B_DESERT;
            for (int k = -6, done = 0; k <= 6 && !done; k++) for (int zz = -8000; zz <= 8000 && !done; zz += 100) {
                float x = ns_x(k, (float)zz);
                BMix bm; biome_mix(x, (float)zz, &bm);
                if (bm.dom == want && bm.w[want] > (getenv("GR_DEEP") ? 0.99f : 0.85f) && (!woods || woods_at(x, (float)zz)) && (!sav || savanna_at(x, (float)zz))) { place_on_road(x, (float)zz, 0); chunks_update(pc.p.x, pc.p.z, 1000); place_on_road(x, (float)zz, 0); new_map(); done = 1; }
            }
        }
        if (getenv("GR_PAGE")) { page_back = ST_TITLE; state = (state_t)atoi(getenv("GR_PAGE")); if (state == ST_MAP) map_open(); }
        if (getenv("GR_WIZ")) { wz_start(); wz_i = 2; }   // test: Learn Buttons at its third step
        if (getenv("GR_CARRY")) { ufo.st = UF_CARRY; ufo.var = 0; ufo.p = vadd(pc.p, V3(0, 25, 0)); pc.p = vadd(ufo.p, V3(0, -5, 0)); ufo.goal = pc.p; ufo.t = 0; }   // test: a saucer already carrying the car
        if (getenv("GR_BRIDGE")) {   // test: on the lower road, facing the nearest bridge from GR_BRIDGE meters away
            int bk = 99, bj = 0, k0 = (int)floorf(pc.p.x / NS_SP + 0.5f), j0 = (int)floorf(pc.p.z / EW_SP + 0.5f);
            for (int r = 0; r < 12 && bk == 99; r++) for (int j = -r; j <= r && bk == 99; j++) for (int k = -r; k <= r; k++) if (bridge_on(k0 + k, j0 + j)) { bk = k0 + k; bj = j0 + j; break; }
            if (bk != 99) {
                float zc = ew_z(bj, bk * NS_SP), xc = ns_x(bk, zc), back = (float)atof(getenv("GR_BRIDGE"));
                zc = ew_z(bj, xc); xc = ns_x(bk, zc);
                chunks_update(xc, zc - back, 1000);
                place_on_road(ns_x(bk, zc - back), zc - back, 0);
                pc.yaw = atan2f(ns_x(bk, zc) - pc.p.x, zc - pc.p.z);
            }
        }
        if (getenv("GR_GARAGE") || getenv("GR_ROOF")) {   // test: start at the foot of a parking garage ramp, or over a building roof
            bool roof = getenv("GR_ROOF") != NULL, done = false;
            for (int r = 1; r < 40 && !done; r++) {
                for (int k = -r; k <= r && !done; k++) for (int m = 0; m < 4 && !done; m++) {
                    int cx = (int)floorf(pc.p.x / CHUNK) + (m == 0 ? k : m == 1 ? r : m == 2 ? -k : -r), cz = (int)floorf(pc.p.z / CHUNK) + (m == 0 ? -r : m == 1 ? k : m == 2 ? r : -k);
                    chunks_update(cx * CHUNK, cz * CHUNK, 10);
                    Chunk *c = chunk_get(cx, cz);
                    for (int i = 0; c && i < c->n && !done; i++) {
                        Obj *o = &c->o[i];
                        if (o->type != (roof ? P_BLDG : P_GARAGE) || (roof && lib[o->type][o->var].roof < 0)) continue;
                        float cy = cosf(o->yaw), sy = sinf(o->yaw);
                        if (roof) { pc.p = V3(o->x, roof_top(o, NULL, NULL) + 6, o->z); fly.on = false; fly_toggle(); }
                        else { float lx = GA_L * 0.5f + 8, lz = -GA_W * 0.5f + GA_RW * 0.5f; pc.p = V3(o->x + lx * cy + lz * sy, o->y + 0.3f, o->z - lx * sy + lz * cy); pc.yaw = atan2f(-cy, sy); }
                        pc.vel = V3(0, 0, 0); pc.spd = 0;
                        chunks_update(pc.p.x, pc.p.z, 1000);
                        done = true;
                    }
                }
            }
            if (!done) SDL_Log("test: none found");
        }
        if (getenv("GR_LINEUP")) {   // test: nine vehicle kinds from the number given, parked in a row beside the road, side on
            int k0 = atoi(getenv("GR_LINEUP"));
            for (int n = 0; n < 3 && k0 + n < V_KINDS; n++) {
                Veh *v = &veh[n];
                memset(v, 0, sizeof *v);
                mset(v->parts, 34);
                veh_look = getenv("GR_CARLOOK") ? (uint8_t)atoi(getenv("GR_CARLOOK")) : 0;   // test: this free look, 1 up
                build_vehicle(k0 + n, &v->d); veh_look = 0;
                v->np = (uint8_t)cmn; v->kind = (uint8_t)(k0 + n);
                v->on = 1; v->state = 1; v->hp = 100; v->burn = 1; v->pers = 1;
                v->yaw = pc.yaw - 1.5708f;
                float f = 9 + n * 4.2f, side = (n - 1) * 7.5f;
                v->p = V3(pc.p.x + sinf(pc.yaw) * f + cosf(pc.yaw) * side, 0, pc.p.z + cosf(pc.yaw) * f - sinf(pc.yaw) * side);
                v->p.y = floor_at(v->p.x, v->p.z, pc.p.y + 3);
            }
            spawn_t = 1e9f;
        }
        if (getenv("GR_FACECHEST") && chest.on) { pc.yaw = atan2f(chest.p.x - pc.p.x, chest.p.z - pc.p.z); player_W(pc.W); }   // test: look toward the treasure
        if (getenv("GR_GANTRY")) {   // test: on a north to south road, this many meters before the nearest crossing that is not a bridge
            float bd = 1e18f, bz = 0; int bk = 0;
            for (int k = -4; k <= 4; k++) for (int j = -6; j <= 6; j++) { float xc, zc; tl_at(k, j, &xc, &zc); if (!bridge_on(k, j) && ground_h(xc, zc) > 0.5f && xc * xc + zc * zc < bd) { bd = xc * xc + zc * zc; bz = zc; bk = k; } }
            float z = bz - atoi(getenv("GR_GANTRY"));
            place_on_road(ns_x(bk, z), z, 0); player_W(pc.W); chunks_update(pc.p.x, pc.p.z, 1000);
        }
        if (getenv("GR_LOOP")) {   // test: "w,k,back,up": on the nearest beltway side (0 to 3) or diagonal (4), back meters before its crossing number k with a main road, up meters in the air
            int w = 0, k = 0; float back = 60, up = 0, bd = 1e18f; const XCity *bc = NULL; sscanf(getenv("GR_LOOP"), "%d,%d,%f,%f", &w, &k, &back, &up);
            for (int a = -3; a <= 3; a++) for (int b = -3; b <= 3; b++) { const XCity *c = xcity_at(a, b); float d = c->cx * c->cx + c->cz * c->cz; if (w == 4) d = c->x0 * c->x0 + c->z0 * c->z0; int n = 0; for (int i = 0; i < c->nc; i++) n += c->c[i].w == w && c->c[i].oaxis < 2; if (xr_has(c, w) && n > k && d < bd) { bd = d; bc = c; } }
            if (bc) {
                const XCross *q = NULL; int n = 0; for (int i = 0; i < bc->nc; i++) if (bc->c[i].w == w && bc->c[i].oaxis < 2 && n++ == k) q = &bc->c[i];
                int ax = xr_axis(w), id = xr_idx(bc->ix, bc->iz, w); float s = q->s - back, tx, tz; v3 p;
                road_point(ax, id, s, &p, &tx, &tz); pc.p = V3(p.x + tz * 2, p.y + 0.3f, p.z - tx * 2); pc.yaw = atan2f(tx, tz); pc.vel = V3(0, 0, 0); player_W(pc.W); chunks_update(pc.p.x, pc.p.z, 1000);
                if (up > 0) { fly_toggle(); pc.p.y += up; pc.air = true; }
                for (int e = 0; e < 60; e++) veh_spawn();
                SDL_Log("loop: %s meets %s", road_name(ax, id), road_name(q->oaxis, q->oidx));
            }
        }
        if (getenv("GR_XING")) {   // test: GR_XING meters before the nearest country crossing, on the east to west road, coming from the west
            float bd = 1e18f, bx = 0, bz = 0; int bj = 0;
            for (int k = -4; k <= 4; k++) for (int j = -6; j <= 6; j++) { float xc, zc; if (tl_at(k, j, NULL, NULL) || bridge_on(k, j)) continue; xing_pos(k, j, &xc, &zc); if (xc * xc + zc * zc < bd) { bd = xc * xc + zc * zc; bx = xc; bz = zc; bj = j; } }
            float x = bx - (float)atof(getenv("GR_XING")); place_on_road(x, ew_z(bj, x), PI_F / 2); player_W(pc.W); chunks_update(pc.p.x, pc.p.z, 1000); SDL_Log("crossing at %.0f %.0f", bx, bz);
        }
        if (getenv("GR_TL")) {   // test: 50 m before the nearest crossing with traffic lights, on the north to south road, with traffic
            float bd = 1e18f, bx = 0, bz = 0; int bk = 0;
            for (int k = -8; k <= 8; k++) for (int j = -12; j <= 12; j++) { float xc, zc; if (tl_at(k, j, &xc, &zc) && xc * xc + zc * zc < bd) { bd = xc * xc + zc * zc; bx = xc; bz = zc; bk = k; } }
            if (bd < 1e18f) { float z = bz - (getenv("GR_TL")[0] == '2' ? 22 : 50); place_on_road(ns_x(bk, z), z, 0); player_W(pc.W); chunks_update(pc.p.x, pc.p.z, 1000); for (int k = 0; k < 60; k++) veh_spawn(); SDL_Log("lights at %.0f %.0f", bx, bz); }
        }
        if (getenv("GR_STREETS") && getenv("GR_STREETS")[0] == '2') {   // test: onto a street in the middle of the nearest city
            float bd = 1e18f; int bx = 0, bz = 0;
            for (int i = -6; i <= 6; i++) for (int j = -6; j <= 6; j++) if (biome_cell(i, j) == B_CITY && i * i + j * j < bd) { bd = (float)(i * i + j * j); bx = i; bz = j; }
            place_on_road(bx * BCELL + ST_NS, bz * BCELL - ST_EW * 1.5f, 0); player_W(pc.W); chunks_update(pc.p.x, pc.p.z, 1000);
        }
        if (getenv("GR_STREETS")) {   // test: how much of the land near the start has city streets
            int on = 0, tot = 0;
            for (int i = -20; i <= 20; i++) for (int j = -20; j <= 20; j++) { tot++; on += street_on(pc.p.x + i * 100, pc.p.z + j * 100); }
            RoadHit rh; float d = road_dist(pc.p.x + 200, pc.p.z, &rh);
            SDL_Log("streets: BCELL %.0f, %d of %d points, here %d, near road axis %d idx %d d %.1f", (double)BCELL, on, tot, street_on(pc.p.x, pc.p.z), rh.axis, rh.idx, d);
        }
        if (getenv("GR_TONE")) {   // test: onto a road in an upscale (u) or run-down (r) part of a city near the start
            bool up = getenv("GR_TONE")[0] == 'u';
            float bx = 0, bz = 0, bd = 1e18f;
            for (int i = -60; i <= 60; i++) for (int j = -60; j <= 60; j++) {
                float x = i * 64.0f, z = j * 64.0f, t = city_tone(x, z);
                BMix m; biome_mix(x, z, &m);
                if (m.dom == B_CITY && m.w[B_CITY] > 0.85f && (up ? t > 0.4f : t < -0.4f) && road_dist(x, z, NULL) < 30 && x * x + z * z < bd) { bd = x * x + z * z; bx = x; bz = z; }
            }
            if (bd < 1e18f) { place_on_road(bx, bz, 0); player_W(pc.W); chunks_update(pc.p.x, pc.p.z, 1000); for (int k = 0; k < 20; k++) veh_spawn(); }
        }
        if (getenv("GR_HWY")) { place_on_road(ns_x(1, 300), 300, 0); player_W(pc.W); chunks_update(pc.p.x, pc.p.z, 1000); for (int k = 0; k < 60; k++) veh_spawn(); }   // test: on the first highway, with traffic
        if (getenv("GR_OWN")) {   // test: own a car of a kind, kind,var,paint,pattern,lights, and drive it
            int k = 0, vr = 5, pt = 0, pa = 0, li = 1;
            sscanf(getenv("GR_OWN"), "%d,%d,%d,%d,%d", &k, &vr, &pt, &pa, &li);
            Item it; memset(&it, 0, sizeof it);
            it.type = (uint8_t)(IT_CAR + k % V_KINDS); it.var = (uint8_t)vr; it.cat = CT_CARS; it.paint = (uint8_t)pt; it.pat = (uint8_t)pa; it.patc = 4; it.lights = (uint8_t)li;
            item_name(&it);
            if (ncoll < NCOLL) { coll[ncoll++] = it; drive_set(ncoll - 1); }
        }
        if (getenv("GR_WF")) {   // test: save or load the world file
            const char *w = getenv("GR_WF");
            if (!strncmp(w, "save:", 5)) world_file_save_as(w + 5);
#ifndef __EMSCRIPTEN__
            else if (!strncmp(w, "load:", 5)) { world_file_load(); for (int i = 0; i < wl_n; i++) if (!strcmp(wl_name[i], w + 5)) { wl_sel = i; wlist_key(K_ENTER); } }
#endif
            else world_file_load();
            SDL_Log("world file: %s, coins %d, collection %d, seed %u", wf_msg, coins, ncoll, wseed);
        }
        if (getenv("GR_STORE")) {   // test: stand in front of the nearest store of a zone, by number, -1 for any
            int zw = atoi(getenv("GR_STORE"));
            static Site ss[200];
            int n = store_near(pc.p.x, pc.p.z, 9000, ss, 200), bi = -1;
            float best = 1e18f;
            for (int i = 0; i < n; i++) { if (zw >= 0 && ss[i].zone != zw) continue; float d = (ss[i].x - pc.p.x) * (ss[i].x - pc.p.x) + (ss[i].z - pc.p.z) * (ss[i].z - pc.p.z); if (d < best) { best = d; bi = i; } }
            SDL_Log("stores found %d, zone %d pick %d", n, zw, bi);
            if (bi >= 0) {
                Site *st = &ss[bi];
                float back = getenv("GR_BACK") ? (float)atof(getenv("GR_BACK")) : 30, a = st->yaw + 0.5f;
                pc.p = V3(st->x + sinf(a) * back, 0, st->z + cosf(a) * back);
                chunks_update(pc.p.x, pc.p.z, 1000);
                pc.p.y = floor_at(pc.p.x, pc.p.z, 200) + 0.5f;
                pc.yaw = a + PI_F; pc.vel = V3(0, 0, 0); pc.spd = 0;
                player_W(pc.W);
                SDL_Log("store zone %d var %d at %.0f %.0f", st->zone, st->var, st->x, st->z);
                if (getenv("GR_COINS")) coins = atoi(getenv("GR_COINS"));
                if (getenv("GR_SELLTEST")) {   // test: own this many trees and other things at mixed prices, then sell from the list. Only the row chosen may go, the rest must stay in order
                    store_open(st); ncoll = 0; int rows = 0, bad = 0, more = 0;
                    for (int i = 0; i < ncat && ncoll < 40; i++) for (int k = 0; k < 3 && cat_it[i].cat != CT_CARS; k++) { coll[ncoll] = cat_it[i]; coll[ncoll].uid = 0; coll[ncoll].ret = false; coll[ncoll].paid = 20 + (int)(rnd32() % 300); snprintf(coll[ncoll].name, sizeof coll[0].name, "%.20s %d", cat_it[i].name, ncoll); ncoll++; }
                    st_lv = 4; sl_cat = -1; sl_sub = -1; st_sel[3] = 3; sell_sort(); int p0 = sell_at(&coll[0], &st_cur, t_day), moved = 0; Item first = coll[0];
                    while (nsell > 4) { static char was[NCOLL][28]; int n = nsell; for (int i = 0; i < n; i++) memcpy(was[i], coll[sell_ord[i]].name, 28); int row = st_sel[3]; store_key(K_B); moved += sell_at(&first, &st_cur, t_day) != p0; sell_sort(); rows++; more += nsell != n - 1; for (int i = 0; i < nsell; i++) if (strcmp(coll[sell_ord[i]].name, was[i < row ? i : i + 1])) { bad++; break; } }
                    SDL_Log("selltest: %d sold one at a time, %d times the order moved, %d times more or fewer than one went, %d times a price moved", rows, bad, more, moved);
                    store_close(); { Site c = *st; store_open(&c); } SDL_Log("selltest: the first thing paid $%d, next visit $%d", p0, sell_at(&first, &st_cur, t_day));
                }
                if (getenv("GR_INSTORE")) {   // test: open the store and press keys: E Enter, D Down, U Up, B Back
                    for (int k = 0; k < 80; k++) veh_spawn();   // the traffic that would have passed on the way in
                    seen_update();
                    if (getenv("GR_BLOW")) for (int i = 0; i < CHN * CHN; i++) if (chunks[i].ok) for (int k = 0; k < chunks[i].n; k++) { Obj *o = &chunks[i].o[k]; if ((o->id & 1) && o->alive) { o->alive = 0; mark_dead_why(o->id, is_animal(o->type)); } }   // test: half of everything gone
                    store_open(st);
                    for (const char *k = getenv("GR_INSTORE"); *k; k++) { if (*k == 'T') { rename_text("Bluebell"); continue; } handle_key(*k == 'E' ? K_ENTER : *k == 'D' ? K_DOWN : *k == 'U' ? K_UP : *k == 'L' ? K_LEFT : *k == 'K' ? K_BKSP : *k == 'X' ? 0 : *k == 'O' ? K_O : *k == 'V' ? K_V : *k == 'B' ? K_B : K_ESC); }
                    SDL_Log("catalog %d things, collection %d, coins %d, state %d page_back %d, leave asked %d", ncat, ncoll, coins, state, page_back, leave_ask);
                }
            }
        }
        if (getenv("GR_NEAR")) {   // test: park facing the nearest thing of a kind, by name
            static const char *const NM[] = {"board", "busstop", "cow", "sheep", "horse", "goat", "pig", "deer", "rabbit", "ffence", "prize", "barn", "silo", "wtower", "windmill", "dog", "cat", "lizard", "ostrich", "camel", "llama", "bear", "zebra", "giraffe", "elephant", "acacia"};
            static const int TY[] = {P_BOARD, P_BUSSTOP, P_COW, P_SHEEP, P_HORSE, P_GOAT, P_PIG, P_DEER, P_RABBIT, P_FFENCE, P_PRIZE, P_BARN, P_SILO, P_WTOWER, P_WINDMILL, P_DOG, P_CAT, P_LIZARD, P_OSTRICH, P_CAMEL, P_LLAMA, P_BEAR, P_ZEBRA, P_GIRAFFE, P_ELEPHANT, P_ACACIA};
            int want = -1;
            for (int i = 0; i < 26; i++) if (!strcmp(getenv("GR_NEAR"), NM[i])) want = TY[i];
            if (!strcmp(getenv("GR_NEAR"), "giant")) want = -2;
            float best = 1e9f; Obj *bo = NULL;
            for (int i = 0; i < CHN * CHN; i++) if (chunks[i].ok) for (int k = 0; k < chunks[i].n; k++) {
                Obj *o = &chunks[i].o[k];
                if ((want == -2 ? !(is_animal(o->type) && o->sc > 3) : o->type != want) || !o->alive) continue;
                float d = (o->x - pc.p.x) * (o->x - pc.p.x) + (o->z - pc.p.z) * (o->z - pc.p.z);
                if (d < best) { best = d; bo = o; }
            }
            if (bo) {
                float back = getenv("GR_BACK") ? (float)atof(getenv("GR_BACK")) : 12, a = (bo->id & 255) / 40.0f;
                pc.p = V3(bo->x - sinf(a) * back, 0, bo->z - cosf(a) * back);
                pc.p.y = floor_at(pc.p.x, pc.p.z, bo->y + 30) + 0.5f;
                if (bo->type == P_PRIZE) pc.p.y = bo->y + 4;
                SDL_Log("near: type %d sc %.1f y %.1f ground %.1f", bo->type, bo->sc, bo->y, ground_h(bo->x, bo->z));
                pc.yaw = a; pc.vel = V3(0, 0, 0); pc.spd = 0;
                player_W(pc.W);
                chunks_update(pc.p.x, pc.p.z, 1000);
                if (getenv("GR_SCARE") && is_animal(bo->type)) animal_flee(bo, vadd(pc.p, V3(-cosf(a) * 30 + sinf(a) * back, 0, sinf(a) * 30 + cosf(a) * back)));   // test: it runs across the view
            }
        }
        if (getenv("GR_PVIEW")) pview_first = atoi(getenv("GR_PVIEW"));
        if (getenv("GR_ZOO")) { sscanf(getenv("GR_ZOO"), "%d,%d,%d", &pview_type, &pview_hi, &pview_first); if (pview_first < 0) pview_first = 0; }
        if (getenv("GR_BROW")) {   // test: four building looks from the number given (or another kind with GR_BTYPE), in a row high in the sky, facing the camera
            cam_sky = true; chunks_update(pc.p.x, pc.p.z, 1000);
            int v0 = atoi(getenv("GR_BROW")), ty = getenv("GR_BTYPE") ? atoi(getenv("GR_BTYPE")) : P_BLDG;
            for (int n = 0; n < 4; n++) {
                float f = getenv("GR_BDIST") ? (float)atof(getenv("GR_BDIST")) : ty == P_BLDG ? 120 : 16, side = (n - 1.5f) * f * (ty == P_BLDG ? 0.28f : 0.32f);
                float x = pc.p.x + sinf(pc.yaw) * f + cosf(pc.yaw) * side, z = pc.p.z + cosf(pc.yaw) * f - sinf(pc.yaw) * side;
                Chunk *c = chunk_get((int)floorf(x / CHUNK), (int)floorf(z / CHUNK));
                if (!c) continue;
                add_free = true; force_var = v0 + n;
                Obj *o = chunk_add(c, ty, x, z, pc.yaw + PI_F, 1, 0);
                add_free = false;
                if (o) o->y = pc.p.y + 400 - (ty == P_BLDG ? 30 : 2.5f);
            }
        }
        if (getenv("GR_PRIZES")) {   // test: all prizes in rows ahead of the car
            v3 f = V3(sinf(pc.yaw), 0, cosf(pc.yaw)), r = V3(cosf(pc.yaw), 0, -sinf(pc.yaw));
            int first = atoi(getenv("GR_PRIZES"));
            for (int i = 0; i < 16; i++) {
                v3 q = vadd(pc.p, vadd(vmul(f, 9 + (i / 4) * 5.0f), vmul(r, ((i % 4) - 1.5f) * 4.5f)));
                Chunk *c = chunk_get((int)floorf(q.x / CHUNK), (int)floorf(q.z / CHUNK));
                if (!c) continue;
                add_free = true; force_var = (first + i) % NPRIZE;
                Obj *o = chunk_add(c, P_PRIZE, q.x, q.z, 0, 1, 0);
                add_free = false; force_var = -1;
                if (o) { o->y = ground_h(q.x, q.z); o->id = 7; }
            }
        }
        if (getenv("GR_BIRDS")) for (int k = 0; k < 3; k++) birds_flock(pc.p.x + sinf(pc.yaw + k * 0.4f - 0.4f) * (14 + k * 6), pc.p.z + cosf(pc.yaw + k * 0.4f - 0.4f) * (14 + k * 6));   // test: flocks just ahead
        if (getenv("GR_FLY") && !fly.on) fly_toggle();
        if (getenv("GR_NAV")) { chunks_update(pc.p.x, pc.p.z, 1000); nav_open(); int r = atoi(getenv("GR_NAV")); if (r > 0) { nv_sel = r - 1; nav_key(K_ENTER); } }   // test: the Navigator page, or go to row n
        if (getenv("GR_GOTO")) {   // test: the Navigator going to this store in the list, 0 nearest
            nav_open(); state = ST_PLAY; int r = atoi(getenv("GR_GOTO")); if (r < nv_n) { nav_st = nv_st[r]; nav_on = true; }
        }
        if (getenv("GR_FUZZ")) {   // test: thousands of broken, cut and hostile car and world files. Run it with the memory checker on
            int took = 0, off = 0, wt = 0, wo2 = 0; uint32_t z = 12345; char b[1100];
            #define ZR() (z ^= z << 13, z ^= z >> 17, z ^= z << 5, z)
            SCar me = sc_now();
            for (int t = 0; t < 200000; t++) {
                int o = snprintf(b, sizeof b, "%s\n", CF_HEAD); o += sc_line(&me, b + o, 300);
                int n = 1 + ZR() % 4; for (int k = 0; k < n; k++) { int at = strlen(CF_HEAD) + ZR() % (uint32_t)(o - (int)strlen(CF_HEAD)); b[at] = (char)(ZR() % 3 ? '0' + ZR() % 10 : ZR() & 255); }
                if (ZR() % 5 == 0) b[ZR() % (uint32_t)o] = 0;
                SCar c; if (sc_file(b, &c)) { took++; if (t % 400 < 2) { sc_drive(&c); for (int k = 0; k < 14; k++) { char q[48]; if (k < 8) car_row_text(k, q, sizeof q); } } } else off++;
            }
            char *base = world_file_text(); size_t L = strlen(base); int runs = atoi(getenv("GR_FUZZ"));
            for (int t = 0; t < runs; t++) {
                char *w = malloc(L + 4096); memcpy(w, base, L + 1); size_t l = L;
                char *it = strstr(w, "[items]"); int keep = (int)strlen(WF_HEAD) + 1; (void)it;
                static const char *const EV[] = {"-1", "2147483647", "-2147483648", "99999999999999999999", "255", "256", "-999999", "%n%s%s", "nan", "1e30", "/../../x", "<script>"};
                for (int k = 0, n = 1 + ZR() % 60; k < n; k++) {   // a value swapped for a nasty one
                    char *eq = w + keep + ZR() % (uint32_t)(l - (size_t)keep); eq = strchr(eq, ZR() % 4 ? '=' : ' '); if (!eq) continue;
                    char *end = eq + 1; while (*end && *end != '\n' && *end != ' ') end++;
                    const char *v = EV[ZR() % 12]; size_t vl = strlen(v), el = (size_t)(end - eq - 1);
                    if (l + vl > L + 4000) break;
                    memmove(eq + 1 + vl, end, l - (size_t)(end - w) + 1); memcpy(eq + 1, v, vl); l = l + vl - el;
                }
                if (ZR() % 4 == 0) { size_t cut = ZR() % l; w[cut] = 0; }
                if (ZR() % 4 == 0) for (int k = 0; k < 20 && strlen(w) > 40; k++) { size_t at = ZR() % strlen(w); w[at] = (char)(1 + ZR() % 255); }
                if (world_file_apply(w)) wt++; else wo2++;
                state = ST_MENU;
                static const int PG[] = {ST_MAP, ST_SHOP, ST_WORLD, ST_SKY, ST_CAR, ST_GFX, ST_CTRL, ST_FOUND, ST_COLL, ST_RUMOR, ST_NAV, ST_CARS, ST_MENU, ST_PLAY};
                for (int k = 0; k < 14; k++) { state = PG[k]; page_back = ST_MENU; if (state == ST_MAP) map_open(); if (state == ST_NAV) nav_open(); gl_begin_frame(); game_frame(1 / 60.0f); handle_key(K_DOWN); handle_key(K_RIGHT); if (state != ST_CARS && state != ST_WORLD) handle_key(K_ENTER); gl_begin_frame(); game_frame(1 / 60.0f); }
                free(w);
            }
            free(base);
            SDL_Log("fuzz: car files taken %d, turned away %d. World files taken %d, turned away %d", took, off, wt, wo2);
        }
        if (getenv("GR_BIRDTEST")) {   // test: five minutes of birds, scared up now and then. How they spend it, and any jerk in how they move
            int st[6] = {0}, gl = 0, fl = 0, walk = 0, jerk = 0, land = 0; float beats = 0, wj = 0, slide = 0; static float y0[NBIRD], pp[NBIRD]; static v3 q0[NBIRD]; static uint8_t s0[NBIRD];
            for (int f = 0; f < 18000; f++) {
                game_t += 1 / 60.0f; if (f % 1200 == 1100) { scare_t = 0.5f; scare_p = pc.p; }
                birds_update(1 / 60.0f);
                for (int i = 0; i < NBIRD; i++) {
                    Bird *b = &bird[i]; if (!b->on) { s0[i] = 255; continue; }
                    st[b->st]++; bool air = bird_flies(b); if (air) { if (b->a.gl > 0.5f) gl++; else fl++; } else walk += b->a.walk > 0.5f;
                    if (vlen(vsub(b->p, q0[i])) > 5) s0[i] = 255;   // another bird in its place
                    if (s0[i] != 255) { float d = fmaxf(fabsf(b->pitch - pp[i]), fabsf(wrap_pi(b->yaw - y0[i]))); if (d > wj) wj = d; jerk += d > 0.25f; if (d > 0.25f && jerk < 5) SDL_Log("jerk: %d to %d, pitch %.2f to %.2f, yaw %.2f to %.2f", s0[i], b->st, pp[i], b->pitch, y0[i], b->yaw); if (s0[i] == BS_FLY && !air) land++; float m = vlen(vsub(b->p, q0[i])); if (!air && !b->ride && s0[i] == b->st && m > slide) slide = m; }
                    s0[i] = b->st; y0[i] = b->yaw; pp[i] = b->pitch; q0[i] = b->p; beats = fmaxf(beats, b->a.amp);
                }
            }
            SDL_Log("birds: ground %d fly %d perch %d soar %d buddy %d, beating %d gliding %d walking %d, %d landings, %d jerks, most turn in a frame %.2f, most step %.2f m, widest beat %.2f", st[0], st[1], st[2], st[3], st[5], fl, gl, walk, land, jerk, wj, slide, beats);
        }
        if (getenv("GR_LOOPCARS")) {   // test: traffic near a beltway and a diagonal for ten minutes. No car may jump, and nothing solid may stand on a road
            int on = 0, jump = 0, ends = 0, corners = 0, solid = 0; float worst = 0; static v3 was[MAXVEH]; static int wax[MAXVEH], wid[MAXVEH]; static uint32_t wu[MAXVEH];
            for (int c = 0; c < CHN * CHN; c++) if (chunks[c].ok) for (int i = 0; i < chunks[c].n; i++) { const Obj *o = &chunks[c].o[i]; RoadHit h; if (!o->alive || PT[o->type].hgt <= 0 || o->type == P_BRIDGE || o->type == P_RAMP || is_animal(o->type)) continue; if (road_dist(o->x, o->z, &h) < ROAD_HW + (PT[o->type].crad > 0 ? -0.2f : 1) && h.axis >= 4) { solid++; SDL_Log("on a new road: type %d at %.0f %.0f", o->type, o->x, o->z); } }
            for (int f = 0; f < 36000; f++) {
                game_t += 1 / 60.0f; veh_update(1 / 60.0f);
                for (int i = 0; i < MAXVEH; i++) {
                    Veh *v = &veh[i]; if (!v->on || v->state) { wu[i] = 0; continue; }
                    on += v->axis >= 4;
                    if (wu[i] == v->uid) { float d = hypotf(v->p.x - was[i].x, v->p.z - was[i].z); if (d > worst) worst = d; if (d > 1.2f) { jump++; if (jump < 6) SDL_Log("jump %.1f m, road %d %d to %d %d", d, wax[i], wid[i] & 7, v->axis, v->idx & 7); } if (wax[i] >= 4 && (v->axis != wax[i] || v->idx != wid[i])) { if ((wid[i] & 7) == 4) ends++; else corners++; } }
                    wu[i] = v->uid; was[i] = v->p; wax[i] = v->axis; wid[i] = v->idx;
                }
            }
            SDL_Log("cars: %d frames on new roads, %d corners, %d turns off a diagonal, %d jumps, most %.2f m in a frame, %d solid things on them", on, corners, ends, jump, worst, solid);
        }
        if (getenv("GR_LOOPTEST")) {   // test: over many worlds, how many beltways and diagonals, and the stores there are
            uint32_t keep = wseed; int belts = 0, diags = 0, cities = 0, areas = 0, nst = 0, most = 0; uint32_t sum = 0; double ms = 0, top = 0;
            for (int w = 0; w < 30; w++) {
                wseed = hash3((uint32_t)w, 77, 5) | 1u;
                for (int a = -3; a <= 3; a++) for (int b = -3; b <= 3; b++) {
                    uint64_t t0 = SDL_GetPerformanceCounter(); const XCity *c = xcity_at(a, b); double t = (double)(SDL_GetPerformanceCounter() - t0) * 1000 / (double)SDL_GetPerformanceFrequency(); ms += t; if (t > top) top = t;
                    areas++; if (biome_cell(a, b) == B_CITY) cities++;
                    belts += c->belt; diags += c->diag; if (c->nc > most) most = c->nc;
                    if (w == 0 && c->belt) SDL_Log("belt at %d %d, middle %.0f %.0f, %.0f by %.0f", a, b, c->cx, c->cz, c->A * 2, c->B * 2);
                    if (w == 0 && c->diag) SDL_Log("diagonal at %d %d, %.0f %.0f to %.0f %.0f", a, b, c->x0, c->z0, c->x1, c->z1);
                }
                memset(site_cache, 0, sizeof site_cache);
                for (int ax = 0; ax < 2; ax++) for (int i = -6; i <= 6; i++) for (int m = -6; m <= 6; m++) { Site st; if (store_site(ax, i, m, &st)) { nst++; sum += st.key; FILE *f = fopen(getenv("GR_LOOPTEST"), "a"); if (f) { fprintf(f, "%d %08x\n", w, st.key); fclose(f); } } }
            }
            SDL_Log("loops: %d areas of %.0f m, %d cities, %d beltways, %d diagonals, most crossings %d, %.2f ms each, longest %.2f, %d stores", areas, (double)BCELL, cities, belts, diags, most, ms / areas, top, nst);
            wseed = keep; memset(site_cache, 0, sizeof site_cache);
        }
        if (getenv("GR_HERDTEST")) {   // test: drive straight at every animal around, at five speeds, and count the ones the car touches
            static const float SP[5] = {8, 15, 25, 40, 58};
            for (int s = 0; s < 5; s++) {
                int runs = 0, hit = 0, near = 0; float far = 0;
                for (int c = 0; c < CHN * CHN; c++) if (chunks[c].ok) for (int i = 0; i < chunks[c].n; i++) {
                    Obj *o = &chunks[c].o[i];
                    if (!o->alive || !is_animal(o->type) || o->sc >= 3 || runs >= 150) continue;
                    memset(mind, 0, sizeof mind); memset(flee, 0, sizeof flee);
                    float a = frange(0, 6.28f), v = SP[s], back = 25 + v * 1.6f; Obj keep = *o;
                    pc.p = V3(o->x - sinf(a) * back, o->y, o->z - cosf(a) * back); pc.yaw = a; pc.vel = V3(sinf(a) * v, 0, cosf(a) * v); pc.dead = false;
                    bool h = false; mind_scan = 0; runs++;
                    for (int f = 0; f < (int)((back + 12) / v * 60); f++) {
                        minds_update(1 / 60.0f); flee_update(1 / 60.0f); game_t += 1 / 60.0f; pc.p.x += pc.vel.x / 60; pc.p.z += pc.vel.z / 60; pc.p.y = o->y;
                        if (hypotf(o->x - pc.p.x, o->z - pc.p.z) < PT[o->type].crad * o->sc + 1.2f) h = true;
                    }
                    hit += h; float mv = hypotf(o->x - keep.x, o->z - keep.z); if (mv > far) far = mv; near += mv > 0.5f;
                    if (o->alive) *o = keep;
                }
                SDL_Log("herd: %.0f mph, %d drives, touched %d, moved %d", SP[s] * 2.237f, runs, hit, near);
            }
        }
        if (getenv("GR_BLOCKTEST")) {   // test: stand still in a lane in many places for a minute each, and count who hits the car
            for (int t = 0; t < 40; t++) {
                float tx, tz; v3 p; int ax = t & 1, ix = (t * 7) % 9 - 4; road_point(ax, ix, (t * 977) % 6000 - 3000.0f, &p, &tx, &tz);
                float lane = road_is_hwy(ax, ix) ? 5.8f : 1.8f; int far = 0;
                pc.yaw = atan2f(tx, tz) + (t % 3 == 0 ? 1.2f : 0); pc.p = V3(p.x + tz * lane, p.y + 0.3f, p.z - tx * lane); v3 at = pc.p;
                for (int k = 0; k < MAXVEH; k++) veh[k].on = 0;
                pc.dead = false; state = ST_PLAY; chunks_update(pc.p.x, pc.p.z, 1000);
                for (int f = 0; f < 5400; f++) { pc.hp = 100; pc.p = at; pc.vel = V3(0, 0, 0); pc.spd = 0; veh_update(1 / 60.0f); game_t += 1 / 60.0f; collide_vehicles(); if (vlen(vsub(pc.p, at)) > 0.05f) far++; }
                int w = 0; for (int k = 0; k < MAXVEH; k++) w += veh[k].on && vlen(vsub(veh[k].p, at)) < 30;
                SDL_Log("block %d axis %d: touched %d frames, %d vehicles within 30 m at the end", t, ax, far, w);
            }
        }
        if (getenv("GR_ROUTETEST")) {   // test: many trips. Every point must be on a road, every turn at a real crossing, and driving the way must count down to the store
            int trips = 0, bad = 0, none = 0, turns = 0, wrong = 0, slow = 0; double ms = 0, worst = 0; float ratio = 0; v3 p0 = pc.p; float y0 = pc.yaw;
            for (int t = 0; t < 60; t++) {
                float tx, tz; v3 p; int ax = t & 1; road_point(ax, (t * 7) % 23 - 11, (t * 977) % 16000 - 8000.0f, &p, &tx, &tz);
                pc.p = p; pc.yaw = atan2f(tx, tz) + (t % 3 == 0 ? PI_F : 0); nav_open(); state = ST_PLAY;
                for (int k = 0; k < nv_n; k += 6) {
                    nav_st = nv_st[k]; nav_on = true; pc.p = p; trips++;
                    Uint64 a = SDL_GetPerformanceCounter(); bool ok = route_make(); double m = (double)(SDL_GetPerformanceCounter() - a) * 1000 / SDL_GetPerformanceFrequency();
                    ms += m; if (m > worst) worst = m;
                    if (!ok) { none++; continue; }
                    turns += rstn - 1;
                    float dx = nav_st.x - p.x, dz = nav_st.z - p.z; ratio += rt[rtn - 1].d / fmaxf(1, sqrtf(dx * dx + dz * dz));
                    for (int i = 0; i < rtn; i++) if (road_dist(rt[i].x, rt[i].z, NULL) > 6) { bad++; break; }
                    if (sqrtf((rt[rtn - 1].x - nav_st.x) * (rt[rtn - 1].x - nav_st.x) + (rt[rtn - 1].z - nav_st.z) * (rt[rtn - 1].z - nav_st.z)) > 40) wrong++;
                    float last = 1e9f; int seen = 0, lk = -1; char lr[40] = "";
                    for (int i = 0; i + 1 < rtn; i++) {   // drive it
                        pc.p = V3(rt[i].x, 0, rt[i].z); pc.yaw = atan2f(rt[i + 1].x - rt[i].x, rt[i + 1].z - rt[i].z); pc.spd = 20;
                        float rx = rt[i].x; nav_update(0.01f); if (rt[i].x != rx) { slow++; break; }   // it must not look for a new way
                        if (nn.trip > last + 25) slow++;
                        last = nn.trip;
                        if (nn.kind != lk || strcmp(nn.road, lr)) { seen++; lk = nn.kind; snprintf(lr, sizeof lr, "%s", nn.road); }
                    }
                    if (seen < rstn - 1) slow++;
                    if (t == 5 && k == 12) for (int i = 0; i < rstn; i++) SDL_Log("step %d: at %.0f m %s %s", i, rst[i].d, rst[i].kind == NK_LEFT ? "left" : rst[i].kind == NK_RIGHT ? "right" : "arrive", rst[i].kind == NK_ARRIVE ? store_name(nav_st.x, nav_st.z) : road_name(rst[i].axis, rst[i].idx));
                }
            }
            SDL_Log("routes: %d trips, %d no way, %d off a road, %d ending away from the store, %d counting wrong, %.1f turns, %.2f times straight, %.2f ms each, worst %.1f", trips, none, bad, wrong, slow, turns / (float)trips, ratio / trips, ms / trips, worst);
            pc.p = p0; pc.yaw = y0; nav_on = false;
        }
        if (getenv("GR_DRIVEKIND")) { memset(&coll[0], 0, sizeof coll[0]); coll[0].type = (uint8_t)(IT_CAR + atoi(getenv("GR_DRIVEKIND"))); if (ncoll < 1) ncoll = 1; drive_it = 0; build_player(); }   // test: drive this kind of vehicle
        if (getenv("GR_VIEW")) view_set(atoi(getenv("GR_VIEW")));   // test: 0 bumper, 1 hood, 2 dash, 3 to 7 chase
        if (getenv("GR_DAY")) t_day = atoi(getenv("GR_DAY"));   // test: this day, for town events and rare finds
        if (getenv("GR_MAP")) { map_mpp = (float)atof(getenv("GR_MAP")); map_open(); state = ST_MAP; }   // test: the map at this many meters a dot
        if (getenv("GR_WCHECK")) {   // test: flush wheels moved on every car kind and look, then a second check that finds none left
            int tot = 0;
            for (int k = 0; k < V_KINDS; k++) { int m0 = wheel_moves; for (int v = 0; v < 32; v++) car_build(k, v, 0); if (wheel_moves > m0) SDL_Log("kind %d: %d wheel moves", k, wheel_moves - m0); tot += wheel_moves - m0; }
            int left = 0;
            for (int k = 0; k < V_KINDS; k++) for (int v = 0; v < 32; v++) { car_build(k, v, 0); MPart *km = cm; int kn = cmn, kc = cmcap; cm = car_parts; cmn = car_n; cmcap = car_n; int m0 = wheel_moves; wheel_clear(0); left += wheel_moves - m0; cm = km; cmn = kn; cmcap = kc; }
            int sp = 0; for (int md = 0; md < 4; md++) { CarSpec c = {md, 0, 0, 0, 0}; MPart tmp[64]; MPart *km = cm; int kn = cmn, kc = cmcap; mset(tmp, 64); int m0 = wheel_moves; build_sports(&c); sp += wheel_moves - m0; cm = km; cmn = kn; cmcap = kc; }
            SDL_Log("wheel check: %d moves on traffic, %d left after, %d on garage cars", tot, left, sp);
        }
        if (getenv("GR_MENU")) { static Site ss[160]; int nn = store_near(pc.p.x, pc.p.z, 4200, ss, 160); near_n = 0; for (int i = 0; i < nn; i++) { float d = (ss[i].x - pc.p.x) * (ss[i].x - pc.p.x) + (ss[i].z - pc.p.z) * (ss[i].z - pc.p.z), d0 = near_n ? (near_st[0].x - pc.p.x) * (near_st[0].x - pc.p.x) + (near_st[0].z - pc.p.z) * (near_st[0].z - pc.p.z) : 1e18f; if (d < d0) { near_st[0] = ss[i]; near_n = 1; } } st_left = true; st_leave_x = pc.p.x; st_leave_z = pc.p.z; state = ST_MENU; m_sel = 0; }   // test: the pause menu, as if just out of the store   // test: start flying, after the place is picked
        if (getenv("GR_KEYS")) for (const char *k = getenv("GR_KEYS"); *k; k++) handle_key(*k == 'E' ? K_ENTER : *k == 'D' ? K_DOWN : *k == 'U' ? K_UP : *k == 'L' ? K_LEFT : *k == 'R' ? K_RIGHT : *k == 'Q' ? K_Q : *k == 'W' ? K_E : K_ESC);   // test: keys after the menu opens
        if (getenv("GR_FLEELOG")) { Obj *bo = NULL; float bd = 1e9f; for (int i = 0; i < CHN * CHN; i++) if (chunks[i].ok) for (int k = 0; k < chunks[i].n; k++) { Obj *o = &chunks[i].o[k]; float d = (o->x - pc.p.x) * (o->x - pc.p.x) + (o->z - pc.p.z) * (o->z - pc.p.z); if (o->alive && is_animal(o->type) && d < bd) { bd = d; bo = o; } } if (bo) obj_destroy(bo, pc.p, 0); }   // test: the nearest animal is hit
        if (getenv("GR_FACE")) { pc.yaw = atan2f(-0.9f, 0.42f) + atof(getenv("GR_FACE")) - 1; player_W(pc.W); }   // test: face the evening sun, plus an angle
    }
    t_last = t_meter = SDL_GetPerformanceCounter();
#ifdef __EMSCRIPTEN__
    emscripten_set_visibilitychange_callback(NULL, 0, web_hidden);   // tab hidden or closed: save at once
    emscripten_set_beforeunload_callback(NULL, web_leave);
    emscripten_set_main_loop(main_step, 0, 1);
#else
    while (!sdl_quit) main_step();
    settings_flush();
    SDL_Quit();
#endif
    return 0;
}
