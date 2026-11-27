/* Small POSIX bits missing from libogc/newlib. */
#include <string.h>
#include <pwd.h>
#include "sys/utsname.h"

int uname(struct utsname *u)
{
    strcpy(u->sysname, "Wii");
    strcpy(u->nodename, "wii");
    strcpy(u->release, "libogc");
    strcpy(u->version, "1");
    strcpy(u->machine, "ppc");
    return 0;
}

struct passwd *wii_getpwuid(uid_t uid)
{
    static struct passwd pw;
    (void)uid;
    memset(&pw, 0, sizeof pw);
    pw.pw_name = "tux";
    pw.pw_dir = WII_APP_DIR;
    return &pw;
}

uid_t getuid(void) { return 0; }

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/iosupport.h>
#include <ogc/system.h>

/* stdout/stderr go both to sd:/apps/tuxracer/log.txt (synced after every
 * write, so it survives a hang or a power-off) and to the debug channel
 * that Dolphin shows in its log (OSREPORT). */
static int log_fd = -1;
void __real_SYS_Report(const char *fmt, ...);

/* Linked with --wrap=SYS_Report: OpenGX's own messages also reach log.txt */
void __wrap_SYS_Report(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    if (n >= (int)sizeof buf) n = sizeof buf - 1;
    if (log_fd >= 0) { write(log_fd, buf, n); fsync(log_fd); }
    __real_SYS_Report("%s", buf);
}

static ssize_t log_write(struct _reent *r, void *fd, const char *ptr, size_t len)
{
    (void)r; (void)fd;
    if (log_fd >= 0) {
        write(log_fd, ptr, len);
        fsync(log_fd);
    }
    __real_SYS_Report("%.*s", (int)len, ptr);
    return len;
}

static const devoptab_t log_devoptab = {
    .name = "tuxlog",
    .write_r = log_write,
};

void wii_log(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}

#ifdef WII_DIRTY_HEAP
/* Real hardware starts with leftover data in RAM, Dolphin with zeros:
   fill the free heap with garbage to reproduce real-console behaviour. */
static void dirty_heap(void)
{
    void *blocks[256];
    int n = 0, i;
    while (n < 256) {
        void *p = malloc(512 * 1024);
        if (!p) break;
        memset(p, 0xA5, 512 * 1024);
        blocks[n++] = p;
    }
    for (i = n - 1; i >= 0; i--) free(blocks[i]);
}
#endif

/* ---- watchdog: if no frame is shown for a few seconds, write the last
   steps the game went through to log.txt (works even when the main
   thread is stuck, e.g. waiting on the graphics chip). ---- */
#include <ogc/lwp.h>
volatile unsigned wii_swaps;
#define CRUMBS 12
static struct { const char *where; char detail[48]; unsigned swap; } crumbs[CRUMBS];
static volatile unsigned crumb_n;
void wii_crumb(const char *where, const char *detail)
{
    unsigned i = crumb_n % CRUMBS;
    crumbs[i].where = where;
    strncpy(crumbs[i].detail, detail ? detail : "", sizeof crumbs[i].detail - 1);
    crumbs[i].detail[sizeof crumbs[i].detail - 1] = 0;
    crumbs[i].swap = wii_swaps;
    crumb_n++;
}
static lwp_t wd_thread;
static void *watchdog(void *arg)
{
    unsigned last_swaps = 0, last_crumb = 0, still = 0, reported = 0;
    (void)arg;
    for (;;) {
        usleep(1000000);
        if (wii_swaps != last_swaps || crumb_n != last_crumb) {
            last_swaps = wii_swaps; last_crumb = crumb_n; still = 0; reported = 0;
            continue;
        }
        still++;
        if (still >= 4 && !reported) {
            unsigned n = crumb_n, k;
            reported = 1;
            fprintf(stderr, "[watchdog] STUCK for %u s after frame %u. Last steps (oldest first):\n", still, wii_swaps);
            for (k = n > CRUMBS ? n - CRUMBS : 0; k < n; k++)
                fprintf(stderr, "[watchdog]   %s %s (frame %u)\n",
                        crumbs[k % CRUMBS].where, crumbs[k % CRUMBS].detail, crumbs[k % CRUMBS].swap);
        }
    }
    return NULL;
}
static void wii_watchdog_start(void)
{
    LWP_CreateThread(&wd_thread, watchdog, NULL, NULL, 16 * 1024, 100);
}

void wii_early_init(void)
{
#ifdef WII_DIRTY_HEAP
    dirty_heap();
#endif
#ifdef WII_DIAG
    setenv("OPENGX_DEBUG", "warning,texture", 1);
#endif
    mkdir(WII_APP_DIR, 0777);
    log_fd = open(WII_APP_DIR "/log.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    devoptab_list[STD_OUT] = &log_devoptab;
    devoptab_list[STD_ERR] = &log_devoptab;
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);
    fprintf(stderr, "[tuxwii] early init ok (log fd %d)\n", log_fd);
    wii_watchdog_start();
}

/* Read a whole file into RAM and return a FILE* over it. The image loader
   does an fseek+fread per row, which is very slow on a real SD card. */
typedef struct { char *buf; long len, pos; } memfile_t;
static int mf_read(void *c, char *out, _READ_WRITE_BUFSIZE_TYPE n)
{
    memfile_t *m = c;
    if (n > m->len - m->pos) n = m->len - m->pos;
    memcpy(out, m->buf + m->pos, n);
    m->pos += n;
    return n;
}
static fpos_t mf_seek(void *c, fpos_t off, int whence)
{
    memfile_t *m = c;
    long p = whence == SEEK_SET ? off : whence == SEEK_CUR ? m->pos + off : m->len + off;
    if (p < 0 || p > m->len) return -1;
    return m->pos = p;
}
static int mf_close(void *c)
{
    memfile_t *m = c;
    free(m->buf); free(m);
    return 0;
}
FILE *wii_fopen_mem(const char *name)
{
    wii_crumb("loading image", name);
    FILE *f = fopen(name, "rb");
    memfile_t *m;
    FILE *r;
    if (!f) return NULL;
    m = calloc(1, sizeof *m);
    fseek(f, 0, SEEK_END); m->len = ftell(f); fseek(f, 0, SEEK_SET);
    m->buf = malloc(m->len ? m->len : 1);
    if (fread(m->buf, 1, m->len, f) != (size_t)m->len) {
        fclose(f); free(m->buf); free(m); return NULL;
    }
    fclose(f);
    r = funopen(m, mf_read, NULL, mf_seek, mf_close);
    if (!r) { free(m->buf); free(m); }
    return r;
}

/* Quit: SDL_Quit / Mix_CloseAudio hang on the Wii (black screen). Stop
   sound and video by hand, close the SD card cleanly, back to the HBC. */
#include <ogc/audio.h>
#include <ogc/video.h>
#include <wiiuse/wpad.h>
#include <fat.h>
void wii_exit(int code)
{
    fprintf(stderr, "[tuxwii] quit (%d)\n", code);
    AUDIO_StopDMA();
    AUDIO_RegisterDMACallback(NULL);
    VIDEO_SetBlack(true);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    WPAD_Shutdown();
    if (log_fd >= 0) { fsync(log_fd); close(log_fd); log_fd = -1; }
    fatUnmount("sd:");
    _exit(code);
}

/* Stutter hunting: time each part of a racing frame; log slow frames. */
#include <ogc/lwp_watchdog.h>
#define SECTIONS 16
static const char *sec_name[SECTIONS];
static unsigned sec_ms10[SECTIONS];
static int sec_n;
static u64 sec_start;
void wii_section(const char *name)
{
    u64 now = gettime();
    if (sec_n > 0 && sec_n <= SECTIONS)
        sec_ms10[sec_n - 1] = ticks_to_microsecs(now - sec_start) / 100;
    if (sec_n < SECTIONS) sec_name[sec_n] = name;
    sec_n++;
    sec_start = now;
}
void wii_frame_timing(void)
{
    static u64 last;
    static int logged;
    u64 now = gettime();
    if (sec_n > 0 && sec_n <= SECTIONS)
        sec_ms10[sec_n - 1] = ticks_to_microsecs(now - sec_start) / 100;
#ifdef WII_PERF
    if (last && logged < 300) {
        unsigned ms = ticks_to_millisecs(now - last);
        if (ms >= 50) {
            int i;
            logged++;
            fprintf(stderr, "[slow] frame %u took %u ms:", wii_swaps, ms);
            for (i = 0; i < sec_n && i < SECTIONS; i++)
                fprintf(stderr, " %s=%u.%u", sec_name[i], sec_ms10[i] / 10, sec_ms10[i] % 10);
            fprintf(stderr, "\n");
        }
    }
#endif
    sec_n = 0;
    last = now;
}
