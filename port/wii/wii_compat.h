/* Force-included in every game file of the Wii build. */
#ifndef WII_COMPAT_H
#define WII_COMPAT_H
#include <sys/types.h>

/* Root of the game on the SD card (data/ holds the original data files) */
#define WII_APP_DIR "sd:/apps/tuxracer"

/* getpwuid(): the "home" of the only user is the app folder */
#define getpwuid wii_getpwuid
#ifdef __cplusplus
extern "C" {
#endif
struct passwd;
struct passwd *wii_getpwuid(uid_t uid);
void wii_early_init(void);
void wii_input_frame(int racing, int mode);
void wii_log(const char *fmt, ...);
void wii_before_swap(void);
void wii_exit(int code);
void wii_frame_timing(void);
void wii_section(const char *name);
void wii_crumb(const char *where, const char *detail);
extern volatile unsigned wii_swaps;
#include <stdio.h>
FILE *wii_fopen_mem(const char *name);

/* OpenGX does not implement glGetTexLevelParameteriv: track texture sizes
   ourselves (wii_gl.c) by wrapping the calls that create/bind textures. */
#if 1
#define glBindTexture            wii_glBindTexture
#define glTexImage2D             wii_glTexImage2D
#define glGetTexLevelParameteriv wii_glGetTexLevelParameteriv
#define glClear                  wii_glClear
#define glEnable                 wii_glEnable
#define glColor4dv               wii_glColor4dv
#define glVertex2dv              wii_glVertex2dv
#define glTexCoord2dv            wii_glTexCoord2dv
#define glOrtho                  wii_glOrtho
void wii_glOrtho(double l, double r, double b, double t, double n, double f);
#endif
void wii_glBindTexture(unsigned int target, unsigned int tex);
void wii_glTexImage2D(unsigned int target, int level, int internalformat,
                      int width, int height, int border, unsigned int format,
                      unsigned int type, const void *pixels);
void wii_glClear(unsigned int mask);
void wii_glEnable(unsigned int cap);
void wii_glColor4dv(const double *v);
void wii_glVertex2dv(const double *v);
void wii_glTexCoord2dv(const double *v);
void wii_glGetTexLevelParameteriv(unsigned int target, int level,
                                  unsigned int pname, int *params);
#ifdef __cplusplus
}
#endif
#endif
