/* Texture size tracking for OpenGX (see wii_compat.h). */
/* wii_compat.h is force-included: drop its wrapping macros here */
#undef glBindTexture
#undef glTexImage2D
#undef glGetTexLevelParameteriv
#undef glClear
#undef glEnable
#undef glColor4dv
#undef glVertex2dv
#undef glTexCoord2dv
#undef glOrtho
#include <GL/gl.h>

#define MAX_TEX 2048
static unsigned short tex_w[MAX_TEX], tex_h[MAX_TEX];
static GLuint bound;

void wii_glBindTexture(unsigned int target, unsigned int tex)
{
    if (target == GL_TEXTURE_2D) bound = tex;
    glBindTexture(target, tex);
}

void wii_glTexImage2D(unsigned int target, int level, int internalformat,
                      int width, int height, int border, unsigned int format,
                      unsigned int type, const void *pixels)
{
    if (target == GL_TEXTURE_2D && level == 0 && bound < MAX_TEX) {
        tex_w[bound] = width;
        tex_h[bound] = height;
    }
    wii_crumb("glTexImage2D", "");
    glTexImage2D(target, level, internalformat, width, height, border,
                 format, type, pixels);
}

void wii_glGetTexLevelParameteriv(unsigned int target, int level,
                                  unsigned int pname, int *params)
{
    int w = bound < MAX_TEX ? tex_w[bound] : 0;
    int h = bound < MAX_TEX ? tex_h[bound] : 0;
    (void)target;
    if (level > 0) { w >>= level; h >>= level; }
    if (pname == GL_TEXTURE_WIDTH) *params = w;
    else if (pname == GL_TEXTURE_HEIGHT) *params = h;
    else *params = 0;
}

/* ---- render variants + on-console self test ----
 * Variant bits (WII_DIAG builds cycle through them; otherwise wii_variant
 * is fixed at build time):
 *   1 = glClear never clears the (emulated) stencil buffer
 *   2 = GL_BLEND is never enabled
 *   4 = double-precision glColor/glVertex/glTexCoord sent as floats
 */
#include <stdio.h>
#include <stdlib.h>
void wii_log(const char *fmt, ...);

#ifndef WII_VARIANT
#define WII_VARIANT 0
#endif
static int wii_variant = WII_VARIANT;

void wii_glClear(unsigned int mask)
{
    if (wii_variant & 1) mask &= ~GL_STENCIL_BUFFER_BIT;
    glClear(mask);
}

void wii_glEnable(unsigned int cap)
{
    if ((wii_variant & 2) && cap == GL_BLEND) return;
    glEnable(cap);
}

void wii_glColor4dv(const double *v)
{
    if (wii_variant & 4) glColor4f(v[0], v[1], v[2], v[3]);
    else glColor4dv(v);
}

void wii_glVertex2dv(const double *v)
{
    if (wii_variant & 4) glVertex2f(v[0], v[1]);
    else glVertex2dv(v);
}

void wii_glTexCoord2dv(const double *v)
{
    if (wii_variant & 4) glTexCoord2f(v[0], v[1]);
    else glTexCoord2dv(v);
}

void wii_before_swap(void)
{
#ifdef WII_DIAG
    static const int variants[] = { 0, 1, 2, 4, 3, 7 };
    static unsigned n;
    static int vi;
    GLenum err = glGetError();
    if (err != GL_NO_ERROR && n < 3000)
        wii_log("[diag] glGetError 0x%x at swap %u (variant %d)\n", err, n, wii_variant);

    /* Every 240 frames: measure what the game drew, then try the next
       variant. Read a 9x7 grid of pixels and count those that differ from
       the corner pixel (the clear colour). */
    if (n % 240 == 200) {
        unsigned char px[4], bg[4];
        int x, y, diff = 0;
        glReadPixels(2, 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, bg);
        for (y = 0; y < 7; y++)
            for (x = 0; x < 9; x++) {
                glReadPixels(40 + x * 70, 30 + y * 70, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
                if (abs(px[0] - bg[0]) + abs(px[1] - bg[1]) + abs(px[2] - bg[2]) > 24) diff++;
            }
        wii_log("[selftest] variant %d: %d/63 sample pixels differ from background (bg %02x%02x%02x)\n",
                wii_variant, diff, bg[0], bg[1], bg[2]);
    }
    if (n % 240 == 239) {
        vi = (vi + 1) % (int)(sizeof variants / sizeof variants[0]);
        wii_variant = variants[vi];
        wii_log("[selftest] switching to variant %d\n", wii_variant);
    }
    n++;
#endif
}

/* The UI uses glOrtho(...,-1,1) then glTranslatef(..,..,-1): every vertex
   lies exactly on the far plane. Dolphin keeps it, real GX hardware clips
   it away (blank screen). Widen the depth range slightly. */
void wii_glOrtho(double l, double r, double b, double t, double n, double f)
{
    double e = (f - n) * 0.01;
    glOrtho(l, r, b, t, n - e, f + e);
}
