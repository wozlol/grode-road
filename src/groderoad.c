// Grode Road, a first person driving game for the cyberdeck. The land is made as you drive: roads with hills and curves
// through city, mountains, beach, plains, desert and forest. Everything can be smashed or blown up, and the pieces fly,
// fall and crumble. Treasure maps lead to chests away from the road, and each chest unlocks a paint or a part in the garage.
// The picture is drawn at 240 by 160 with flat shaded polygons, then doubled to the 480 by 320 screen. A second task sends
// only the 16 pixel tiles that changed while the next frame is drawn.
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "a11_font.h"

#if !defined(HOST) && !defined(SDLGL)
#include "a11_keys.h"
#include "app_bright.h"
#include "app_switch.h"
#include "display.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "launcher_guard.h"
#include "settings.h"
#include "status_led.h"
static const char *TAG = "groderoad";
static void *xalloc(size_t n) {   // big tables go to the extra RAM
    void *p = heap_caps_calloc(1, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return p ? p : calloc(1, n);
}
static void *ialloc(size_t n) {   // the picture and the sort go to fast internal RAM when it has room
    void *p = heap_caps_calloc(1, n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    return p ? p : xalloc(n);
}
static bool kdown(uint16_t c) { return a11_keys_down(c); }
static uint32_t entropy(void) { return esp_random() ^ (uint32_t)esp_timer_get_time(); }
#elif defined(SDLGL)
#include "gr_plat.h"
#if defined(__aarch64__) && defined(__linux__)
#define KEY_HINTS 0   // the handheld: its buttons are known, no Enter or Esc hints at the bottom of pages
#elif defined(__EMSCRIPTEN__)
#define KEY_HINTS (!tc_on)   // with the touch buttons showing, hints name their A, B and X like a handheld
#else
#define KEY_HINTS 1
#endif
#else
static void *xalloc(size_t n) { return calloc(1, n); }
static void *ialloc(size_t n) { return calloc(1, n); }
static bool host_keys[512];
static bool kdown(uint16_t c) { return c < 512 && host_keys[c]; }
static char host_sk[64][16];   // settings kept in memory for the test run
static int32_t host_sv[64];
static int host_sn;
static int32_t settings_get(const char *k, int32_t d) { for (int i = 0; i < host_sn; i++) if (!strcmp(host_sk[i], k)) return host_sv[i]; return d; }
static void settings_set(const char *k, int32_t v) {
    for (int i = 0; i < host_sn; i++) if (!strcmp(host_sk[i], k)) { host_sv[i] = v; return; }
    if (host_sn < 64) { snprintf(host_sk[host_sn], 16, "%s", k); host_sv[host_sn++] = v; }
}
static uint32_t entropy(void) { return 12345u; }
#endif

#ifdef SDLGL
static int RW = 320, RH = 240;   // the canvas for text, menus and the sky. The 3D view is drawn by the graphics chip at the full screen size.
#else
#define RW 240
#define RH 160
#endif
#define PI_F 3.14159265f
#define DEG (PI_F / 180.0f)

// HID usages
#define K_A 4
#define K_B 5
#define K_C 6
#define K_E 8
#define K_Q 20
#define K_PGUP 75
#define K_PGDN 78
#define K_D 7
#define K_M 16
#define K_H 11
#define K_F 9
#define K_R 21
#define K_S 22
#define K_W 26
#define K_V 25
#define K_O 18
#define K_Y 28
#define K_ENTER 40
#define K_ESC 41
#define K_BKSP 42
#define K_TAB 43
#define K_SPACE 44
#define K_MINUS 45
#define K_EQUAL 46
#define K_SLASH 56
#define K_BSLASH 49
#define K_CAPS 57
#define K_RIGHT 79
#define K_LEFT 80
#define K_DOWN 81
#define K_UP 82
#define K_LCTRL 224
#define K_LSHIFT 225
#define K_LGUI 227

// ---------- small helpers
static uint32_t rng = 2463534242u;
static inline uint32_t rnd32(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static inline float frand(void) { return (rnd32() & 0xFFFFFF) / 16777216.0f; }
static inline float frange(float a, float b) { return a + (b - a) * frand(); }
static inline int irange(int a, int b) { return a + (int)(rnd32() % (uint32_t)(b - a + 1)); }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth01(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
static inline float wrap_pi(float a) { while (a > PI_F) a -= 2 * PI_F; while (a < -PI_F) a += 2 * PI_F; return a; }

static inline uint32_t hash2(uint32_t a, uint32_t b) {
    uint32_t h = a * 374761393u + b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static inline uint32_t hash3(uint32_t a, uint32_t b, uint32_t c) { return hash2(hash2(a, b), c * 2246822519u + 0x9E3779B9u); }
static inline float lat1(int i, uint32_t s) { return (hash2((uint32_t)i, s) & 0xFFFF) / 32767.5f - 1.0f; }
static inline float lat2(int x, int y, uint32_t s) { return (hash3((uint32_t)x, (uint32_t)y, s) & 0xFFFF) / 32767.5f - 1.0f; }
static float vnoise(float x, uint32_t s) {
    float fl = floorf(x);
    int i = (int)fl;
    float f = smooth01(x - fl);
    return lat1(i, s) * (1 - f) + lat1(i + 1, s) * f;
}
static float vnoise2(float x, float y, uint32_t s) {
    float fx0 = floorf(x), fy0 = floorf(y);
    int ix = (int)fx0, iy = (int)fy0;
    float fx = smooth01(x - fx0), fy = smooth01(y - fy0);
    float a = lat2(ix, iy, s), b = lat2(ix + 1, iy, s), c = lat2(ix, iy + 1, s), d = lat2(ix + 1, iy + 1, s);
    return lerpf(lerpf(a, b, fx), lerpf(c, d, fx), fy);
}
static float fbm1(float x, int oct, float gain, uint32_t s) {
    float t = 0, a = 1, n = 0;
    for (int o = 0; o < oct; o++) { t += vnoise(x, s + (uint32_t)o * 131u) * a; n += a; a *= gain; x *= 2.03f; }
    return t / n;
}
static float fbm2(float x, float y, int oct, uint32_t s) {
    float t = 0, a = 1, n = 0;
    for (int o = 0; o < oct; o++) { t += vnoise2(x, y, s + (uint32_t)o * 131u) * a; n += a; a *= 0.5f; x *= 2.03f; y *= 2.03f; }
    return t / n;
}

typedef struct { float x, y, z; } v3;
static inline v3 V3(float x, float y, float z) { v3 r = {x, y, z}; return r; }
static inline v3 vadd(v3 a, v3 b) { return V3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline v3 vsub(v3 a, v3 b) { return V3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline v3 vmul(v3 a, float k) { return V3(a.x * k, a.y * k, a.z * k); }
static inline float vdot(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline v3 vcross(v3 a, v3 b) { return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float vlen(v3 a) { return sqrtf(vdot(a, a)); }
static inline v3 vnorm(v3 a) { float l = vlen(a); return l > 1e-9f ? vmul(a, 1.0f / l) : V3(0, 1, 0); }
static v3 rnd_dir(void) {
    v3 d;
    float l;
    do { d = V3(frange(-1, 1), frange(-1, 1), frange(-1, 1)); l = vdot(d, d); } while (l > 1 || l < 0.01f);
    return vmul(d, 1.0f / sqrtf(l));
}
// 3 by 3 matrices, row major. Columns of a rotation are the local x, y and z axes in the world.
static void mat_mul(const float *A, const float *B, float *C) {
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) C[i * 3 + j] = A[i * 3] * B[j] + A[i * 3 + 1] * B[3 + j] + A[i * 3 + 2] * B[6 + j];
}
static inline v3 mat_v(const float *M, v3 v) { return V3(M[0] * v.x + M[1] * v.y + M[2] * v.z, M[3] * v.x + M[4] * v.y + M[5] * v.z, M[6] * v.x + M[7] * v.y + M[8] * v.z); }
// Yaw turns right from north, pitch lifts the nose, roll puts the right side down.
static void rot_ypr(float yaw, float pitch, float roll, float *W) {
    float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
    v3 f = V3(sy * cp, sp, cy * cp), r0 = V3(cy, 0, -sy), u0 = V3(-sy * sp, cp, -cy * sp);
    v3 r = vsub(vmul(r0, cr), vmul(u0, sr)), u = vadd(vmul(u0, cr), vmul(r0, sr));
    W[0] = r.x; W[3] = r.y; W[6] = r.z;
    W[1] = u.x; W[4] = u.y; W[7] = u.z;
    W[2] = f.x; W[5] = f.y; W[8] = f.z;
}
static void mat_axis_angle(v3 a, float ang, float *M) {
    float c = cosf(ang), s = sinf(ang), t = 1 - c;
    M[0] = t * a.x * a.x + c;       M[1] = t * a.x * a.y - s * a.z; M[2] = t * a.x * a.z + s * a.y;
    M[3] = t * a.x * a.y + s * a.z; M[4] = t * a.y * a.y + c;       M[5] = t * a.y * a.z - s * a.x;
    M[6] = t * a.x * a.z - s * a.y; M[7] = t * a.y * a.z + s * a.x; M[8] = t * a.z * a.z + c;
}
static void mat_ortho(float *R) {   // keeps a rotation clean after many small turns
    v3 x = V3(R[0], R[3], R[6]), y = V3(R[1], R[4], R[7]);
    x = vnorm(x);
    y = vnorm(vsub(y, vmul(x, vdot(x, y))));
    v3 z = vcross(x, y);
    R[0] = x.x; R[3] = x.y; R[6] = x.z; R[1] = y.x; R[4] = y.y; R[7] = y.z; R[2] = z.x; R[5] = z.y; R[8] = z.z;
}

// ---------- colors, 0xRRGGBB, made into the screen format when drawn
typedef uint32_t rgb_t;
#define C3(r, g, b) ((rgb_t)(((r) << 16) | ((g) << 8) | (b)))
#define CR(c) ((int)((c) >> 16) & 255)
#define CG(c) ((int)((c) >> 8) & 255)
#define CB(c) ((int)(c) & 255)
static inline uint16_t rgb565(int r, int g, int b) {
    r = r < 0 ? 0 : r > 255 ? 255 : r; g = g < 0 ? 0 : g > 255 ? 255 : g; b = b < 0 ? 0 : b > 255 ? 255 : b;
    return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
static inline uint16_t c565(rgb_t c) { return rgb565(CR(c), CG(c), CB(c)); }
static inline rgb_t cmix(rgb_t a, rgb_t b, float t) {
    return C3((int)lerpf(CR(a), CR(b), t), (int)lerpf(CG(a), CG(b), t), (int)lerpf(CB(a), CB(b), t));
}
static inline rgb_t cscale(rgb_t a, float k) {
    int r = (int)(CR(a) * k), g = (int)(CG(a) * k), b = (int)(CB(a) * k);
    return C3(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
}

#include "gr_mesh.inc"
#include "gr_world.inc"
#include "gr_names.inc"
#include "gr_game.inc"
#include "gr_nav.inc"
#include "gr_weather.inc"
#include "gr_render.inc"
#include "gr_birds.inc"
#include "gr_ui.inc"
#include "gr_store.inc"
#include "gr_sky.inc"
#include "gr_main.inc"
