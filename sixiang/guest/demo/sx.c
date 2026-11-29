/*
 * SiXiang guest user space, in one binary with three faces:
 *
 *   sx init        the guest's init: reads init.rc, sets properties, starts
 *                  services and supervises them (restart on exit). This is the
 *                  piece that turns "one program in a chroot" into a guest that
 *                  boots a service table.
 *   sx wms         the guest's window server: owns the framebuffer the app
 *                  displays, composites every window into it, keeps z-order and
 *                  focus, dispatches input to the window under the finger, and
 *                  is the only guest process that talks to the app.
 *   sx app <kind>  a guest app: a separate process with its own surface (a
 *                  memfd), drawing on its own clock, receiving input from the
 *                  window server. Windows are therefore real guest tasks, not
 *                  regions painted by one painter.
 *   sx sh          the guest's shell service: a *real* `toybox sh` behind two
 *                  pipes, published on the abstract socket "<wm>-sh". The app's
 *                  terminal attaches there and gets a byte pipe to that shell's
 *                  stdin/stdout, so a line typed there is a real command with
 *                  real output (and cd/vars survive between attaches).
 *   sx sm          the guest's name service: name -> pid, so a service can find
 *                  another one (wms registers itself before the first client).
 *
 * Process tree the app starts:
 *   app -> sx init -> sx wms -> sx app 0
 *                            -> sx app 1
 *                            -> toybox ...
 *
 * Transport to the app (R5, unchanged): the app owns two memfd buffers and
 * passes them over an abstract unix socket with SCM_RIGHTS; the guest maps them
 * and reports which one is ready with "frame <slot>". Control messages ride the
 * same socket.
 *
 *   guest -> app   hello <pid> <w> <h> <slots>
 *                  bufok <slot>
 *                  frame <slot>
 *                  launch <tile> <win:N|cmd>
 *                  win <count> <focused title or ->
 *                  req <service>          (host-side binder relay)
 *   app -> guest   fbuf <slot> (+fd)
 *                  rel <slot>
 *                  tap <x> <y> <seq>
 *                  focus <tile>
 *                  text <utf8> / clear
 *                  close                  (close the focused window)
 *                  binder (+fd)           (binder probe)
 *
 * Window server protocol (guest internal, abstract socket SIXIANG_WM):
 *   client -> wms  create <pid> <w> <h> <title> (+fd)
 *                  bye
 *   wms -> client  input <type> <x> <y>     (0=down 1=move 2=up)
 *                  close
 */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* ------------------------------------------------------------------ canvas */

typedef struct {
    uint32_t *px;
    int w, h;
} canv;

static uint32_t rgb(int r, int g, int b)
{
    return 0xff000000u | ((uint32_t)(r & 255) << 16) | ((uint32_t)(g & 255) << 8) |
           (uint32_t)(b & 255);
}

static inline void c_put(canv *c, int x, int y, uint32_t v)
{
    if ((unsigned)x < (unsigned)c->w && (unsigned)y < (unsigned)c->h)
        c->px[y * c->w + x] = v;
}

static void c_rect(canv *c, int x, int y, int w, int h, uint32_t v)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > c->w) w = c->w - x;
    if (y + h > c->h) h = c->h - y;
    if (w <= 0 || h <= 0) return;
    for (int j = 0; j < h; j++) {
        uint32_t *row = c->px + (size_t)(y + j) * c->w + x;
        for (int i = 0; i < w; i++) row[i] = v;
    }
}

static void c_ring(canv *c, int cx, int cy, int r, uint32_t v)
{
    if (r < 2) return;
    c_rect(c, cx - r, cy - r, 2 * r, 2, v);
    c_rect(c, cx - r, cy + r - 2, 2 * r, 2, v);
    c_rect(c, cx - r, cy - r, 2, 2 * r, v);
    c_rect(c, cx + r - 2, cy - r, 2, 2 * r, v);
}

static void c_vgrad(canv *c, int x, int y, int w, int h, uint32_t top, uint32_t bot)
{
    for (int j = 0; j < h; j++) {
        uint32_t t = (uint32_t)(j * 255 / (h > 1 ? h - 1 : 1));
        uint32_t r = ((top >> 16 & 0xff) * (255 - t) + (bot >> 16 & 0xff) * t) / 255;
        uint32_t g = ((top >> 8 & 0xff) * (255 - t) + (bot >> 8 & 0xff) * t) / 255;
        uint32_t b = ((top & 0xff) * (255 - t) + (bot & 0xff) * t) / 255;
        c_rect(c, x, y + j, w, 1, rgb((int)r, (int)g, (int)b));
    }
}

static void c_blit(canv *c, int x, int y, const uint32_t *src, int w, int h)
{
    for (int j = 0; j < h; j++) {
        int dy = y + j;
        if (dy < 0 || dy >= c->h) continue;
        int x0 = x, s0 = 0, n = w;
        if (x0 < 0) { s0 = -x0; n += x0; x0 = 0; }
        if (x0 + n > c->w) n = c->w - x0;
        if (n <= 0) continue;
        memcpy(c->px + (size_t)dy * c->w + x0, src + (size_t)j * w + s0,
               (size_t)n * 4);
    }
}

/* 3x5 bitmap font: rows bit-packed, bit 2 = leftmost column. */
static const uint8_t FONT[40][5] = {
    /* A */ {7, 5, 7, 5, 5}, /* B */ {6, 5, 6, 5, 6}, /* C */ {7, 4, 4, 4, 7},
    /* D */ {6, 5, 5, 5, 6}, /* E */ {7, 4, 6, 4, 7}, /* F */ {7, 4, 6, 4, 4},
    /* G */ {7, 4, 5, 5, 7}, /* H */ {5, 5, 7, 5, 5}, /* I */ {7, 2, 2, 2, 7},
    /* J */ {1, 1, 1, 5, 7}, /* K */ {5, 5, 6, 5, 5}, /* L */ {4, 4, 4, 4, 7},
    /* M */ {5, 7, 7, 5, 5}, /* N */ {6, 5, 5, 5, 5}, /* O */ {7, 5, 5, 5, 7},
    /* P */ {7, 5, 7, 4, 4}, /* Q */ {7, 5, 5, 7, 1}, /* R */ {7, 5, 6, 5, 5},
    /* S */ {7, 4, 7, 1, 7}, /* T */ {7, 2, 2, 2, 2}, /* U */ {5, 5, 5, 5, 7},
    /* V */ {5, 5, 5, 5, 2}, /* W */ {5, 5, 7, 7, 5}, /* X */ {5, 5, 2, 5, 5},
    /* Y */ {5, 5, 2, 2, 2}, /* Z */ {7, 1, 2, 4, 7},
    /* 0 */ {7, 5, 5, 5, 7}, /* 1 */ {2, 6, 2, 2, 7}, /* 2 */ {7, 1, 7, 4, 7},
    /* 3 */ {7, 1, 7, 1, 7}, /* 4 */ {5, 5, 7, 1, 1}, /* 5 */ {7, 4, 7, 1, 7},
    /* 6 */ {7, 4, 7, 5, 7}, /* 7 */ {7, 1, 1, 1, 1}, /* 8 */ {7, 5, 7, 5, 7},
    /* 9 */ {7, 5, 7, 1, 7},
    /* - */ {0, 0, 7, 0, 0}, /* / */ {1, 1, 2, 4, 4}, /* . */ {0, 0, 0, 0, 2},
    /* space */ {0, 0, 0, 0, 0},
};

static int glyph_idx(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a';
    if (c >= '0' && c <= '9') return 26 + (c - '0');
    if (c == '-') return 36;
    if (c == '/') return 37;
    if (c == '.') return 38;
    return 39;
}

static int t_width(const char *s, int sc)
{
    int n = (int)strlen(s);
    return n ? n * 4 * sc - sc : 0;
}

static void c_text(canv *c, int x, int y, const char *s, int sc, uint32_t v)
{
    for (; *s; s++) {
        const uint8_t *g = FONT[glyph_idx(*s)];
        for (int r = 0; r < 5; r++)
            for (int b = 0; b < 3; b++)
                if (g[r] & (4 >> b))
                    c_rect(c, x + b * sc, y + r * sc, sc, sc, v);
        x += 4 * sc;
    }
}

/* --------------------------------------------------------------- transport */

static int env_int(const char *k, int def)
{
    const char *v = getenv(k);
    if (!v || !*v) return def;
    int n = atoi(v);
    return n > 0 ? n : def;
}

static const char *env_str(const char *k, const char *def)
{
    const char *v = getenv(k);
    return (v && *v) ? v : def;
}

static void logf_(const char *who, const char *fmt, ...)
{
    char buf[4096];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    fprintf(stderr, "%s: %s\n", who, buf);
}

static int sock_conn(const char *name)
{
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    struct sockaddr_un a;
    memset(&a, 0, sizeof a);
    a.sun_family = AF_UNIX;
    a.sun_path[0] = 0;                            /* abstract namespace */
    size_t n = strlen(name);
    if (n > sizeof(a.sun_path) - 2) n = sizeof(a.sun_path) - 2;
    memcpy(a.sun_path + 1, name, n);
    socklen_t len = (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + n);
    if (connect(fd, (struct sockaddr *)&a, len) != 0) {
        close(fd);
        return -2;
    }
    return fd;
}

static int sock_srv(const char *name)
{
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    struct sockaddr_un a;
    memset(&a, 0, sizeof a);
    a.sun_family = AF_UNIX;
    a.sun_path[0] = 0;
    size_t n = strlen(name);
    if (n > sizeof(a.sun_path) - 2) n = sizeof(a.sun_path) - 2;
    memcpy(a.sun_path + 1, name, n);
    socklen_t len = (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + n);
    if (bind(fd, (struct sockaddr *)&a, len) != 0 || listen(fd, 4) != 0) {
        close(fd);
        return -2;
    }
    return fd;
}

static void wline(int fd, const char *fmt, ...)
{
    if (fd < 0) return;
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n <= 0) return;
    ssize_t off = 0;
    while (off < n) {
        ssize_t w = write(fd, buf + off, (size_t)(n - off));
        if (w <= 0) return;
        off += w;
    }
}

static int wline_fd(int fd, int pass_fd, const char *line, size_t len)
{
    struct iovec iov;
    iov.iov_base = (void *)line;
    iov.iov_len = len;
    char cbuf[CMSG_SPACE(sizeof(int))];
    memset(cbuf, 0, sizeof cbuf);
    struct msghdr msg;
    memset(&msg, 0, sizeof msg);
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    if (pass_fd >= 0) {
        msg.msg_control = cbuf;
        msg.msg_controllen = sizeof cbuf;
        struct cmsghdr *c = CMSG_FIRSTHDR(&msg);
        c->cmsg_level = SOL_SOCKET;
        c->cmsg_type = SCM_RIGHTS;
        c->cmsg_len = CMSG_LEN(sizeof(int));
        memcpy(CMSG_DATA(c), &pass_fd, sizeof(int));
    }
    return sendmsg(fd, &msg, 0) < 0 ? -1 : 0;
}

static int memfd_new(const char *name)
{
    return (int)syscall(__NR_memfd_create, name, 0);
}

/* ------------------------------------------------------------ binder probe */

struct binder_version_probe {
    int32_t protocol_version;
};
#define BINDER_VERSION _IOWR('b', 9, struct binder_version_probe)

typedef uint64_t bptr_t;

struct btd {
    union {
        uint32_t handle;
        bptr_t ptr;
    } target;
    bptr_t cookie;
    uint32_t code;
    uint32_t flags;
    int32_t sender_pid;
    uint32_t sender_euid;
    uint64_t data_size;
    uint64_t offsets_size;
    union {
        struct {
            bptr_t buffer;
            bptr_t offsets;
        } ptr;
        uint8_t buf[16];
    } data;
};

struct bwr {
    uint64_t write_size;
    uint64_t write_consumed;
    bptr_t write_buffer;
    uint64_t read_size;
    uint64_t read_consumed;
    bptr_t read_buffer;
};

#define BINDER_WRITE_READ _IOWR('b', 1, struct bwr)
#define BC_TRANSACTION _IOW('c', 0, struct btd)
#define BC_FREE_BUFFER _IOW('c', 3, bptr_t)
#define BR_REPLY _IOW('r', 3, struct btd)
#define BR_TRANSACTION_COMPLETE _IO('r', 6)
#define BR_FAILED_REPLY _IO('r', 17)
#define BR_DEAD_REPLY _IO('r', 5)

static size_t put_u32(uint8_t *b, size_t n, uint32_t v)
{
    memcpy(b + n, &v, 4);
    return n + 4;
}

static size_t put_s16(uint8_t *b, size_t n, const char *s)
{
    int len = (int)strlen(s);
    n = put_u32(b, n, (uint32_t)len);
    for (int i = 0; i < len; i++) {
        uint16_t c = (uint16_t)(unsigned char)s[i];
        memcpy(b + n, &c, 2);
        n += 2;
    }
    b[n++] = 0;
    b[n++] = 0;
    while (n & 3) b[n++] = 0;
    return n;
}

static void binder_probe(int fd)
{
    uint8_t payload[192];
    size_t plen = 0;
    plen = put_u32(payload, plen, 0);                 /* strict mode */
    plen = put_s16(payload, plen, "android.os.IServiceManager");
    plen = put_s16(payload, plen, "activity");

    uint8_t wbuf[128];
    memset(wbuf, 0, sizeof wbuf);
    uint32_t cmd = BC_TRANSACTION;
    memcpy(wbuf, &cmd, 4);
    struct btd tr;
    memset(&tr, 0, sizeof tr);
    tr.target.handle = 0;
    tr.code = 1;                                       /* GET_SERVICE */
    tr.data_size = plen;
    tr.data.ptr.buffer = (bptr_t)(uintptr_t)payload;
    memcpy(wbuf + 4, &tr, sizeof tr);

    static uint8_t rbuf[1024];
    struct bwr b;
    memset(&b, 0, sizeof b);
    b.write_size = 4 + sizeof tr;
    b.write_buffer = (bptr_t)(uintptr_t)wbuf;
    b.read_size = sizeof rbuf;
    b.read_buffer = (bptr_t)(uintptr_t)rbuf;

    int rc = ioctl(fd, BINDER_WRITE_READ, &b);
    logf_("sx", "binder txn rc=%d errno=%d w=%llu/%llu r=%llu", rc, rc ? errno : 0,
          (unsigned long long)b.write_consumed, (unsigned long long)b.write_size,
          (unsigned long long)b.read_consumed);

    size_t off = 0;
    int guard = 0;
    while (off + 4 <= b.read_consumed && guard++ < 8) {
        uint32_t c;
        memcpy(&c, rbuf + off, 4);
        off += 4;
        if (c == BR_REPLY) {
            struct btd r;
            if (off + sizeof r > b.read_consumed) break;
            memcpy(&r, rbuf + off, sizeof r);
            off += sizeof r;
            logf_("sx", "binder reply size=%llu code=%u",
                  (unsigned long long)r.data_size, r.code);
            uint8_t fbuf[16];
            uint32_t fcmd = BC_FREE_BUFFER;
            memcpy(fbuf, &fcmd, 4);
            bptr_t ptr = r.data.ptr.buffer;
            memcpy(fbuf + 4, &ptr, 8);
            struct bwr fb;
            memset(&fb, 0, sizeof fb);
            fb.write_size = 12;
            fb.write_buffer = (bptr_t)(uintptr_t)fbuf;
            ioctl(fd, BINDER_WRITE_READ, &fb);
            return;
        }
        if (c == BR_TRANSACTION_COMPLETE || c == 0x720c || c == 0x720d) continue;
        if (c == BR_FAILED_REPLY || c == BR_DEAD_REPLY) {
            logf_("sx", "binder reply failed cmd=0x%x", c);
            return;
        }
        logf_("sx", "binder unexpected cmd=0x%x", c);
        return;
    }
    logf_("sx", "binder no reply in this read");
}

/* ==========================================================================
 * init
 * ========================================================================== */

#define MAXSVC 4

struct svc {
    char name[16];
    char path[96];
    char arg[32];
    pid_t pid;
    time_t started;
};

static volatile sig_atomic_t g_stop;

static void on_term(int sig)
{
    (void)sig;
    g_stop = 1;
}

static int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

/* Splits off the first word; returns the rest (leading spaces skipped). */
static char *next_word(char **p)
{
    char *s = *p;
    while (*s && is_space(*s)) s++;
    if (!*s) { *p = s; return NULL; }
    char *start = s;
    while (*s && !is_space(*s)) s++;
    if (*s) { *s = 0; s++; }
    *p = s;
    return start;
}

static void prop_set(const char *root, const char *k, const char *v)
{
    char dir[160], file[224];
    snprintf(dir, sizeof dir, "%s/prop", root);
    mkdir(dir, 0700);
    snprintf(file, sizeof file, "%s/%s", dir, k);
    FILE *f = fopen(file, "w");
    if (f) {
        fprintf(f, "%s\n", v);
        fclose(f);
    }
    logf_("init", "property %s=%s", k, v);
}

static pid_t svc_start(struct svc *s, const char *linker)
{
    pid_t p = fork();
    if (p < 0) {
        logf_("init", "fork %s: %s", s->name, strerror(errno));
        return -1;
    }
    if (p == 0) {
        char *argv[5];
        int n = 0;
        argv[n++] = (char *)linker;
        argv[n++] = s->path;
        if (s->arg[0]) argv[n++] = s->arg;
        argv[n] = NULL;
        execv(linker, argv);
        fprintf(stderr, "init: exec %s: %s\n", s->path, strerror(errno));
        _exit(127);
    }
    s->pid = p;
    s->started = time(NULL);
    logf_("init", "started %s pid=%d (%s %s)", s->name, (int)p, s->path, s->arg);
    return p;
}

static int cmd_init(void)
{
    {   /* boot state machine, step 1: booting */
        const char *r0 = env_str("SIXIANG_ROOT", ".");
        prop_set(r0, "ro.boot.state", "booting");
    }
    const char *root = env_str("SIXIANG_ROOT", ".");
    const char *linker = env_str("SIXIANG_LINKER", "");
    struct svc svcs[MAXSVC];
    int nsvc = 0;

    memset(svcs, 0, sizeof svcs);
    signal(SIGTERM, on_term);
    signal(SIGINT, on_term);

    logf_("init", "SiXiang guest init pid=%d root=%s", (int)getpid(), root);
    if (!*linker) {
        logf_("init", "SIXIANG_LINKER not set, cannot start services");
        return 2;
    }

    char rc[200];
    snprintf(rc, sizeof rc, "%s/init.rc", root);
    FILE *f = fopen(rc, "r");
    if (!f) {
        logf_("init", "no init.rc in %s, using the built-in table", root);
    } else {
        char line[200];
        while (fgets(line, sizeof line, f)) {
            char *p = line;
            char *cmd = next_word(&p);
            if (!cmd || cmd[0] == '#') continue;
            if (strcmp(cmd, "setprop") == 0) {
                char *k = next_word(&p);
                char *v = next_word(&p);
                if (k && v) prop_set(root, k, v);
            } else if (strcmp(cmd, "service") == 0) {
                char *name = next_word(&p);
                char *path = next_word(&p);
                char *arg = next_word(&p);
                if (!name || !path || nsvc >= MAXSVC) continue;
                snprintf(svcs[nsvc].name, sizeof svcs[nsvc].name, "%s", name);
                if (path[0] == '/')
                    snprintf(svcs[nsvc].path, sizeof svcs[nsvc].path, "%s", path);
                else
                    snprintf(svcs[nsvc].path, sizeof svcs[nsvc].path, "%s/%s", root, path);
                if (arg) snprintf(svcs[nsvc].arg, sizeof svcs[nsvc].arg, "%s", arg);
                svcs[nsvc].pid = -1;
                logf_("init", "rc: service %s -> %s %s", svcs[nsvc].name,
                      svcs[nsvc].path, svcs[nsvc].arg);
                nsvc++;
            } else {
                logf_("init", "rc: ignoring '%s'", cmd);
            }
        }
        fclose(f);
    }
    if (nsvc == 0) {
        /* No init.rc (or an empty one): the built-in minimum is a wms. */
        snprintf(svcs[0].name, sizeof svcs[0].name, "wms");
        snprintf(svcs[0].path, sizeof svcs[0].path, "%s/sx", root);
        snprintf(svcs[0].arg, sizeof svcs[0].arg, "wms");
        svcs[0].pid = -1;
        nsvc = 1;
    }

    for (int i = 0; i < nsvc; i++) svc_start(&svcs[i], linker);
    prop_set(root, "ro.boot.state", "running");
    logf_("init", "boot complete (%d services)", nsvc);

    int restarts[MAXSVC];
    memset(restarts, 0, sizeof restarts);

    while (!g_stop) {
        int st = 0;
        pid_t p = waitpid(-1, &st, 0);
        if (p < 0) {
            if (errno == EINTR) continue;
            if (errno == ECHILD) {
                struct timespec ts = {0, 200 * 1000 * 1000};
                nanosleep(&ts, NULL);
                continue;
            }
            logf_("init", "waitpid: %s", strerror(errno));
            break;
        }
        for (int i = 0; i < nsvc; i++) {
            if (svcs[i].pid != p) continue;
            if (time(NULL) - svcs[i].started > 5) restarts[i] = 0;
            logf_("init", "%s exited (status=%d)", svcs[i].name, st);
            svcs[i].pid = -1;
            if (g_stop) break;
            if (++restarts[i] > 5) {
                logf_("init", "%s keeps dying, giving up", svcs[i].name);
                int alive = 0;
                for (int k = 0; k < nsvc; k++)
                    if (svcs[k].pid > 0) alive++;
                if (!alive) {
                    logf_("init", "no services left, stopping");
                    return 0;
                }
                break;
            }
            struct timespec ts = {0, 300 * 1000 * 1000};
            nanosleep(&ts, NULL);
            svc_start(&svcs[i], linker);
        }
    }

    logf_("init", "shutting down");
    for (int i = 0; i < nsvc; i++)
        if (svcs[i].pid > 0) kill(svcs[i].pid, SIGTERM);
    return 0;
}

/* ==========================================================================
 * wms -- window server (compositor + window manager + input dispatcher)
 * ========================================================================== */

#define NSLOT 2
#define MAXWIN 6
#define NTILE 16
#define TITLE_H 18
#define NWIN 3                       /* tiles 0..2 open windows */

struct client {
    int used;
    int fd;
    pid_t pid;
    int w, h, x, y, z;
    uint32_t *px;
    char title[16];
    char rx[8192];
    size_t rxlen;
};

static struct client g_cl[MAXWIN];
static int g_z;

static int g_w = 320, g_h = 568, g_s = 2;
static int g_hh, g_pad, g_gap, g_tw, g_th, g_top, g_dock;

static int g_ctl = -1, g_srv = -1;
static uint32_t *g_slot[NSLOT];
static uint32_t *g_fb;               /* the buffer being composed */
static int g_busy[NSLOT];
static int g_cur = -1, g_ready;
static int g_pending_fd = -1;
static int g_binder_fd = -1;

static int g_focus = -1;             /* focused window index */
static int g_drag_win = -1;          /* window being dragged, if any */
static int g_touch_win = -1;         /* window receiving a body gesture */
static int g_drag_dx, g_drag_dy;     /* finger offset inside that window */
static int g_desk;                   /* 1 = windows rolled up, desktop visible */
static int g_tile = -1;              /* highlighted tile (recents) */
static char g_input[24];
static int g_inlen;
/* Filled once the guest has read the real system service list through the
 * host's binder connection (R8): shown in the guest's own status bar. */
static char g_svc[16];
static int g_nsvc;
static int g_tx = -1, g_ty = -1, g_age = -1;

static char g_labels[NTILE][16];
static int g_nlabels;
static char g_applets[NTILE][64];
static int g_napplets;

static const char *g_linker, *g_self, *g_toybox, *g_root;

static void layout(void)
{
    int s = g_s;
    g_hh = 18 + 4 * s;
    g_pad = 8 + 2 * s;
    g_gap = 6 + 2 * s;
    g_tw = (g_w - 2 * g_pad - g_gap * 3) / 4;
    g_th = g_tw + 6 + 2 * s;
    g_top = g_hh + 8 + 4 * s;
    g_dock = 30 + 6 * s;
}

static void tile_rect(int idx, int *x, int *y)
{
    *x = g_pad + (idx % 4) * (g_tw + g_gap);
    *y = g_top + (idx / 4) * (g_th + g_gap);
}

static int tile_index(int x, int y)
{
    if (x < g_pad || x > g_w - g_pad) return -1;
    if (y < g_top - g_gap / 2 || y > g_top + 4 * (g_th + g_gap)) return -1;
    int cx = (x - g_pad) / (g_tw + g_gap);
    int cy = (y - g_top) / (g_th + g_gap);
    if (cx < 0) cx = 0;
    if (cx > 3) cx = 3;
    if (cy < 0) cy = 0;
    if (cy > 3) cy = 3;
    return cy * 4 + cx;
}

static void load_text_file(const char *path, char (*dst)[64], int max, int *count)
{
    *count = 0;
    if (!path || !*path) return;
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[128];
    while (*count < max && fgets(line, sizeof line, f)) {
        size_t n = strlen(line);
        while (n && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        snprintf(dst[*count], 64, "%s", line);
        (*count)++;
    }
    fclose(f);
}

static void load_labels(const char *path)
{
    if (!path || !*path) return;
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[32];
    while (g_nlabels < NTILE && fgets(line, sizeof line, f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        int n = 0;
        while (*p && *p != '\n' && *p != '\r' && n < 15) {
            char c = *p++;
            if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
            g_labels[g_nlabels][n++] = c;
        }
        g_labels[g_nlabels][n] = 0;
        if (n > 0) g_nlabels++;
    }
    fclose(f);
}

/* ------------------------------------------------------------ window table */

static int nwin(void)
{
    int n = 0;
    for (int i = 0; i < MAXWIN; i++)
        if (g_cl[i].used) n++;
    return n;
}

/* The container's property store: init writes one file per key under
 * <root>/prop (see prop_set), so the panel can list exactly what the boot set. */
static void report_properties(void)
{
    const char *root = env_str("SIXIANG_ROOT", ".");
    char dir[200];
    snprintf(dir, sizeof dir, "%s/prop", root);

    DIR *d = opendir(dir);
    int count = 0;
    if (d == NULL) {
        wline(g_ctl, "prop 0\n");
        wline(g_ctl, "propend\n");
        return;
    }
    struct dirent *e;
    while ((e = readdir(d)) != NULL)
        if (e->d_name[0] != '.') count++;
    wline(g_ctl, "prop %d\n", count);
    rewinddir(d);
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        char path[320], val[128];
        snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        val[0] = 0;
        FILE *f = fopen(path, "r");
        if (f != NULL) {
            if (fgets(val, sizeof val, f) == NULL) val[0] = 0;
            fclose(f);
        }
        val[strcspn(val, "\r\n")] = 0;
        wline(g_ctl, "propitem %s %s\n", e->d_name, val);
    }
    closedir(d);
    wline(g_ctl, "propend\n");
    logf_("wms", "properties: %d", count);
}

/* The host's "system" panel asks for the live service table. The registry lives
 * in `sx sm`, so wms is only a relay: it queries sm and forwards the pairs. */
static void report_services(void)
{
    const char *smn = env_str("SIXIANG_SM", "sixiang-sm");
    char buf[768];
    int total = 0;
    int fd = sock_conn(smn);

    if (fd >= 0) {
        if (write(fd, "list\n", 5) != 5) {
            close(fd);
            fd = -1;
        }
    }
    if (fd < 0) {
        wline(g_ctl, "svc 0\n");
        wline(g_ctl, "svcend\n");
        return;
    }
    for (;;) {
        if (total >= (int)sizeof buf - 1) break;
        ssize_t r = read(fd, buf + total, (size_t)(sizeof buf - 1 - total));
        if (r <= 0) break;
        total += (int)r;
        buf[total] = 0;
        if (strstr(buf, "\n.\n") != NULL || strcmp(buf, ".\n") == 0) break;
    }
    close(fd);
    buf[total] = 0;

    int count = 0;
    char name[64];
    int pid = 0;
    const char *p = buf;
    while (*p != 0) {
        if (sscanf(p, "%63s %d", name, &pid) == 2) count++;
        const char *nl = strchr(p, '\n');
        if (nl == NULL) break;
        p = nl + 1;
    }
    wline(g_ctl, "svc %d\n", count);
    p = buf;
    while (*p != 0) {
        if (sscanf(p, "%63s %d", name, &pid) == 2) wline(g_ctl, "svcitem %s %d\n", name, pid);
        const char *nl = strchr(p, '\n');
        if (nl == NULL) break;
        p = nl + 1;
    }
    wline(g_ctl, "svcend\n");
    logf_("wms", "service table: %d entries", count);
}

static void report_windows(void)
{
    char buf[192];
    int k = 0, n = 0, focus_i = -1;
    buf[0] = 0;
    for (int i = 0; i < MAXWIN; i++) {
        if (!g_cl[i].used) continue;
        if (i == g_focus) focus_i = n;
        if (k < (int)sizeof buf - 24)
            k += snprintf(buf + k, sizeof buf - (size_t)k, " %s", g_cl[i].title);
        n++;
    }
    wline(g_ctl, "win %d %d%s\n", n, n ? focus_i : -1, buf);
}

static void win_remove(int i, const char *why)
{
    struct client *c = &g_cl[i];
    if (!c->used) return;
    logf_("wms", "window %d '%s' closed (%s)", i, c->title, why);
    if (c->px) munmap(c->px, (size_t)c->w * c->h * 4);
    if (c->fd >= 0) close(c->fd);
    memset(c, 0, sizeof *c);
    c->fd = -1;
    if (g_focus == i) {
        g_focus = -1;
        for (int k = 0; k < MAXWIN; k++)
            if (g_cl[k].used && (g_focus < 0 || g_cl[k].z > g_cl[g_focus].z)) g_focus = k;
    }
    report_windows();
}

static void win_focus(int i)
{
    if (i < 0 || i >= MAXWIN || !g_cl[i].used) return;
    g_focus = i;
    g_cl[i].z = ++g_z;
    logf_("wms", "focus window %d '%s'", i, g_cl[i].title);
    report_windows();
}

static int win_at(int x, int y)
{
    int best = -1;
    if (g_desk) return -1;
    for (int i = 0; i < MAXWIN; i++) {
        struct client *c = &g_cl[i];
        if (!c->used) continue;
        if (x < c->x || x >= c->x + c->w + 2) continue;
        if (y < c->y - TITLE_H || y >= c->y + c->h) continue;
        if (best < 0 || c->z > g_cl[best].z) best = i;
    }
    return best;
}

static void win_place(struct client *c)
{
    int n = nwin();
    int x = 10 + (n % 3) * 16;
    int y = g_top - 4 + (n % 3) * 20;
    if (x + c->w + 2 > g_w) x = g_w - c->w - 2;
    if (y - TITLE_H < g_hh + 2) y = g_hh + TITLE_H + 2;
    if (y + c->h > g_h - g_dock - 2) y = g_h - g_dock - 2 - c->h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    c->x = x;
    c->y = y;
}

/* --------------------------------------------------------------- spawning */

static pid_t spawn(char *const argv[])
{
    pid_t p = fork();
    if (p < 0) {
        logf_("wms", "fork: %s", strerror(errno));
        return -1;
    }
    if (p == 0) {
        execv(argv[0], argv);
        fprintf(stderr, "wms: exec %s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    return p;
}

/* Same, with stdout+stderr captured into a file: that file is what the TEXT
 * window renders, so a tile's program runs in its own window. */
static pid_t spawn_to(char *const argv[], const char *out)
{
    pid_t p = fork();
    if (p < 0) {
        logf_("wms", "fork: %s", strerror(errno));
        return -1;
    }
    if (p == 0) {
        if (out != NULL) {
            int fd = open(out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd >= 0) {
                dup2(fd, 1);
                dup2(fd, 2);
                if (fd > 2) close(fd);
            }
        }
        execv(argv[0], argv);
        fprintf(stderr, "wms: exec %s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    return p;
}

static void spawn_window_app(int kind)
{
    char k[8];
    snprintf(k, sizeof k, "%d", kind);
    if (!g_self || !*g_self || !g_linker || !*g_linker) {
        logf_("wms", "cannot start a window: SIXIANG_SELF/LINKER unset");
        return;
    }
    char *argv[5];
    argv[0] = (char *)g_linker;
    argv[1] = (char *)g_self;
    argv[2] = (char *)"app";
    argv[3] = k;
    argv[4] = NULL;
    pid_t p = spawn(argv);
    logf_("wms", "started window app %d pid=%d", kind, (int)p);
}

static void spawn_toybox(int tile)
{
    const char *root = env_str("SIXIANG_ROOT", ".");
    char dir[256];
    char outp[320];
    char name[24];

    int n = 0;
    for (const char *q = g_applets[tile]; *q != 0 && n < 15; q++) {
        char ch = *q;
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
        if (ch == ' ' || ch == '/' || ch == '.') ch = '_';
        name[n++] = ch;
    }
    name[n] = 0;
    if (n == 0) return;

    /* window title: the program's name, not its whole command line */
    char title[24];
    int tn = 0;
    for (const char *q = g_applets[tile]; *q != 0 && *q != ' ' && tn < 15; q++) {
        char ch = *q;
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
        if (ch == '/' || ch == '.') ch = '_';
        title[tn++] = ch;
    }
    title[tn] = 0;
    if (tn == 0) snprintf(title, sizeof title, "%s", name);

    snprintf(dir, sizeof dir, "%s/tmp", root);
    mkdir(dir, 0755);
    snprintf(outp, sizeof outp, "%s/%d-%s.txt", dir, tile, name);

    char *argv[16];
    int c = 0;
    argv[c++] = (char *)g_linker;
    argv[c++] = (char *)g_toybox;
    char buf[64];
    snprintf(buf, sizeof buf, "%s", g_applets[tile]);
    char *save = buf;
    char *word;
    while ((word = next_word(&save)) != NULL && c < 15) argv[c++] = word;
    argv[c] = NULL;
    if (c <= 2) return;

    pid_t p = spawn_to(argv, outp);
    logf_("wms", "started toybox '%s' pid=%d out=%s", g_applets[tile], (int)p, outp);

    /* The program's output is a window, not a console dump: same binary, same
     * linker, one more guest process with its own surface. */
    if (g_self != NULL && *g_self != 0) {
        char *wargv[7];
        int k = 0;
        wargv[k++] = (char *)g_linker;
        wargv[k++] = (char *)g_self;
        wargv[k++] = (char *)"app";
        wargv[k++] = (char *)"3";
        wargv[k++] = outp;
        wargv[k++] = title;
        wargv[k] = NULL;
        pid_t wp = spawn(wargv);
        logf_("wms", "output window '%s' pid=%d", title, (int)wp);
    }
}

static void launch_tile(int idx)
{
    if (idx < 0 || idx >= NTILE) return;
    g_desk = 0;                                  /* show what we just started */
    if (idx < NWIN) {
        spawn_window_app(idx);
        wline(g_ctl, "launch %d win:%d\n", idx, idx);
        logf_("wms", "tile %d -> window app %d", idx, idx);
    } else {
        spawn_toybox(idx);
        wline(g_ctl, "launch %d cmd\n", idx);
        logf_("wms", "tile %d -> toybox", idx);
    }
}

/* ---------------------------------------------------------------- hex ---- */

static int hexval_(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int unhex_(const char *s, uint8_t *out, int cap)
{
    int n = 0;
    while (s[0] && s[1] && n < cap) {
        int hi = hexval_(s[0]), lo = hexval_(s[1]);
        if (hi < 0 || lo < 0) break;
        out[n++] = (uint8_t)((hi << 4) | lo);
        s += 2;
    }
    return n;
}

static void hexenc_(const uint8_t *b, int n, char *out, int cap)
{
    static const char H[] = "0123456789abcdef";
    int o = 0;
    for (int i = 0; i < n && o + 2 < cap; i++) {
        out[o++] = H[b[i] >> 4];
        out[o++] = H[b[i] & 15];
    }
    out[o] = 0;
}

/* -------------------------------------------------- raw binder (R8) ----- */

/*
 * Two real transactions, executed by the app on its own binder connection:
 *   sm #4 listServices(0)   -> String16[]  (the device's whole service list)
 *   sm #2 checkService("activity") -> flat_binder_object
 * Neither is something the guest can do itself: the driver answers
 * BR_DEAD_REPLY for a transaction issued by another process on a borrowed fd.
 */
static void binder_raw_probe(void)
{
    uint8_t p[256];
    char hx[700];
    int n = 0;

    /* First the decisive one: a code servicemanager cannot know. -74
     * (UNKNOWN_TRANSACTION) can only come from a node that saw the parcel, and
     * it is immune to whatever the AIDL envelope check does. */
    n = (int)put_u32(p, (size_t)n, 0);                 /* strict mode policy */
    n = (int)put_s16(p, (size_t)n, "android.os.IServiceManager");
    hexenc_(p, n, hx, (int)sizeof hx);
    wline(g_ctl, "btxn sm 65535 %s\n", hx);
    logf_("wms", "binder: probe 65535 sent (%d B parcel)", n);

    n = 0;
    n = (int)put_u32(p, (size_t)n, 0);
    n = (int)put_s16(p, (size_t)n, "android.os.IServiceManager");
    n = (int)put_s16(p, (size_t)n, "activity");
    hexenc_(p, n, hx, (int)sizeof hx);
    wline(g_ctl, "btxn sm 2 %s\n", hx);
    logf_("wms", "binder: probe checkService sent (%d B parcel)", n);

    n = 0;
    n = (int)put_u32(p, (size_t)n, 0);
    n = (int)put_s16(p, (size_t)n, "android.os.IServiceManager");
    n = (int)put_u32(p, (size_t)n, 0);                 /* dumpPriority */
    hexenc_(p, n, hx, (int)sizeof hx);
    wline(g_ctl, "btxn sm 4 %s\n", hx);
    logf_("wms", "binder: probe listServices sent (%d B parcel)", n);
}

static void binder_reply(char *line)
{
    int st = 0;
    char hex[7000];
    hex[0] = 0;
    if (sscanf(line + 5, "%d %6999s", &st, hex) < 1) return;
    if (st <= 0) {
        logf_("wms", "binder relay: status=%d", st);
        return;
    }
    uint8_t buf[3200];
    int n = unhex_(hex, buf, (int)sizeof buf);
    logf_("wms", "binder relay: %d B 回报（首字节 %02x %02x %02x %02x）", n,
          n > 0 ? buf[0] : 0, n > 1 ? buf[1] : 0, n > 2 ? buf[2] : 0,
          n > 3 ? buf[3] : 0);
    if (n == 4) {
        uint32_t st = 0;
        memcpy(&st, buf, 4);
        if (st == 0xffffffb6u) {
            logf_("wms", "binder: UNKNOWN_TRANSACTION —— parcel 已到真实 servicemanager");
            return;
        }
        if (st == 0x80000001u) {
            logf_("wms", "binder: BAD_TYPE —— 真实节点拒了我们的 AIDL 信封");
            return;
        }
    }

    /* listServices() replies with a String16 vector. Depending on the AIDL
     * version it starts at offset 0 or after a status word, so try both. */
    for (int off = 0; off <= 8; off += 4) {
        int count = 0;
        if (off + 4 > n) break;
        memcpy(&count, buf + off, 4);
        if (count <= 0 || count > 2000) continue;
        int p = off + 4, got = 0, nn = 0;
        char names[220];
        names[0] = 0;
        for (int i = 0; i < count; i++) {
            int len = 0;
            if (p + 4 > n) break;
            memcpy(&len, buf + p, 4);
            p += 4;
            if (len < 0 || len > 64 || p + len * 2 + 2 > n) break;
            char nm[66];
            for (int j = 0; j < len; j++) {
                uint16_t c = 0;
                memcpy(&c, buf + p + j * 2, 2);
                nm[j] = (char)(c & 0x7f);
            }
            nm[len] = 0;
            p += len * 2 + 2;
            if (got < 10 && nn < (int)sizeof names - 24)
                nn += snprintf(names + nn, sizeof names - (size_t)nn, "%s ", nm);
            got++;
        }
        if (got >= 1) {
            g_nsvc = count;
            snprintf(g_svc, sizeof g_svc, "SVC %d", count);
            logf_("wms", "binder listServices: %d 个服务，前缀: %s", count, names);
            return;
        }
    }

    /* Not a list: checkService() answers with a flat_binder_object, which the
     * driver rewrote into a handle belonging to the host process. */
    for (int off = 0; off + 12 <= n; off += 4) {
        uint32_t t = 0, h = 0;
        memcpy(&t, buf + off, 4);
        memcpy(&h, buf + off + 8, 4);
        if (t == 1 || t == 2) {
            logf_("wms", "binder object: type=%u %s=%u", t,
                  t == 2 ? "handle" : "ptr", h);
            break;
        }
    }
}

/* ------------------------------------------------------------- compositing */

static void draw_system_bar(canv *c, int t)
{
    c_rect(c, 0, 0, g_w, g_hh, rgb(0x16, 0x22, 0x2e));
    c_text(c, g_pad, g_hh / 2 - 5 * 2 / 2, "SIXIANG", 2, rgb(0x7f, 0xd1, 0xff));
    time_t now = time(NULL);
    struct tm tm;
    localtime_r(&now, &tm);
    char clock[16];
    snprintf(clock, sizeof clock, "%02d.%02d", tm.tm_hour, tm.tm_min);
    c_text(c, g_w - g_pad - t_width(clock, 2), g_hh / 2 - 5, clock, 2,
           rgb(0xd8, 0xe6, 0xf0));
    if (g_nsvc > 0) {
        c_text(c, g_w / 2 - t_width(g_svc, 2) / 2, g_hh / 2 - 5, g_svc, 2,
               rgb(0x57, 0xe3, 0x9a));
    }
    (void)t;
}

static void draw_tiles(canv *c)
{
    for (int i = 0; i < NTILE; i++) {
        int x, y;
        tile_rect(i, &x, &y);
        uint32_t base = rgb(0x22 + (i * 7) % 40, 0x2e + (i * 11) % 30,
                            0x3c + (i * 13) % 40);
        if (i < NWIN) base = rgb(0x24, 0x3a, 0x4a);
        c_rect(c, x + 1, y, g_tw - 2, g_th, base);
        c_rect(c, x, y + 1, g_tw, g_th - 2, base);

        int icon = g_tw - 2 * (6 + 2 * g_s);
        int ix = x + (g_tw - icon) / 2;
        int iy = y + (4 + 2 * g_s);
        c_rect(c, ix, iy, icon, icon, rgb(0x7f, 0xd1, 0xff));
        c_rect(c, ix + icon / 4, iy + icon / 4, icon / 2, icon / 2, base);

        const char *lab = (i < g_nlabels) ? g_labels[i] : "APP";
        int sc = (g_tw >= 84) ? 3 : 2;
        while (sc > 1 && t_width(lab, sc) > g_tw - 4) sc--;
        c_text(c, x + (g_tw - t_width(lab, sc)) / 2, y + g_th - 4 - 5 * sc, lab, sc,
               rgb(0xd8, 0xe6, 0xf0));

        if (i == g_tile) {
            int b = 2 + g_s / 2;
            c_rect(c, x - b, y - b, g_tw + 2 * b, b, rgb(0x57, 0xe3, 0x9a));
            c_rect(c, x - b, y + g_th, g_tw + 2 * b, b, rgb(0x57, 0xe3, 0x9a));
            c_rect(c, x - b, y - b, b, g_th + 2 * b, rgb(0x57, 0xe3, 0x9a));
            c_rect(c, x + g_tw, y - b, b, g_th + 2 * b, rgb(0x57, 0xe3, 0x9a));
        }
    }
}

static void draw_window(canv *c, int i, int t)
{
    struct client *w = &g_cl[i];
    int focused = (i == g_focus);
    int x = w->x, y = w->y;

    c_rect(c, x - 3, y - TITLE_H - 3, w->w + 6, w->h + TITLE_H + 6, rgb(0x02, 0x04, 0x06));
    c_rect(c, x, y - TITLE_H, w->w, TITLE_H,
           focused ? rgb(0x2b, 0x6d, 0x8f) : rgb(0x1d, 0x27, 0x31));
    c_text(c, x + 4, y - TITLE_H + (TITLE_H - 5 * 2) / 2, w->title, 2,
           focused ? rgb(0xf2, 0xfb, 0xff) : rgb(0x9f, 0xb0, 0xbc));

    /* close box */
    int cx = x + w->w - TITLE_H + 2, cy = y - TITLE_H + 2;
    c_rect(c, cx, cy, TITLE_H - 4, TITLE_H - 4, rgb(0x38, 0x1c, 0x22));
    for (int k = 0; k < 3; k++) {
        c_put(c, cx + 3 + k, cy + 3 + k, rgb(0xff, 0xb4, 0xc0));
        c_put(c, cx + TITLE_H - 7 - k, cy + 3 + k, rgb(0xff, 0xb4, 0xc0));
        c_put(c, cx + 4 + k, cy + 3 + k, rgb(0xff, 0xb4, 0xc0));
        c_put(c, cx + TITLE_H - 6 - k, cy + 3 + k, rgb(0xff, 0xb4, 0xc0));
    }

    c_blit(c, x, y, w->px, w->w, w->h);
    if (focused) {
        c_rect(c, x - 1, y - TITLE_H - 1, w->w + 2, 1, rgb(0x57, 0xe3, 0x9a));
        c_rect(c, x - 1, y + w->h, w->w + 2, 1, rgb(0x57, 0xe3, 0x9a));
        c_rect(c, x - 1, y - TITLE_H - 1, 1, w->h + TITLE_H + 1, rgb(0x57, 0xe3, 0x9a));
        c_rect(c, x + w->w, y - TITLE_H - 1, 1, w->h + TITLE_H + 1, rgb(0x57, 0xe3, 0x9a));
    }
    (void)t;
}

static void draw_dock(canv *c, int t)
{
    c_rect(c, 0, g_h - g_dock, g_w, g_dock, rgb(0x0d, 0x13, 0x1a));
    int n = nwin();
    if (n == 0) {
        c_text(c, g_pad, g_h - g_dock / 2 - 5, "NO TASKS", 2, rgb(0x3d, 0x50, 0x60));
    } else {
        int chip = (g_w - 2 * g_pad) / (n > 4 ? 4 : n);
        int k = 0;
        for (int i = 0; i < MAXWIN && k < 4; i++) {
            if (!g_cl[i].used) continue;
            int x = g_pad + k * chip;
            int w = chip - 4;
            c_rect(c, x, g_h - g_dock + 5, w, g_dock - 10,
                   i == g_focus ? rgb(0x2b, 0x6d, 0x8f) : rgb(0x1b, 0x28, 0x35));
            c_text(c, x + 3, g_h - g_dock + 5 + (g_dock - 10 - 5 * 2) / 2,
                   g_cl[i].title, 2, rgb(0xd8, 0xe6, 0xf0));
            k++;
        }
    }
    if (g_inlen > 0) {
        int sc = 2;
        while (sc > 1 && t_width(g_input, sc) > g_w - 2 * g_pad) sc--;
        c_rect(c, 0, g_h - g_dock - 14, g_w, 14, rgb(0x0a, 0x0f, 0x14));
        c_text(c, g_pad, g_h - g_dock - 12, g_input, sc, rgb(0xff, 0xd4, 0x7f));
    }
    if (g_tx >= 0 && g_age >= 0 && g_age < 24) {
        int r = 6 + g_age * 2;
        c_ring(c, g_tx, g_ty, r, rgb(0xff, 0xff, 0xff));
        c_ring(c, g_tx, g_ty, r + 4 + g_s, rgb(0x7f, 0xd1, 0xff));
    }
    (void)t;
}

static void compose(int t)
{
    canv c;
    c.px = g_fb;
    c.w = g_w;
    c.h = g_h;
    c_vgrad(&c, 0, 0, g_w, g_h, rgb(0x10, 0x18, 0x22), rgb(0x05, 0x07, 0x0a));
    draw_system_bar(&c, t);
    draw_tiles(&c);
    if (!g_desk)
        for (int z = 0; z <= g_z; z++)
            for (int i = 0; i < MAXWIN; i++)
                if (g_cl[i].used && g_cl[i].z == z) draw_window(&c, i, t);
    draw_dock(&c, t);
}

/* ------------------------------------------------------------------ clients */

static void client_accept(void)
{
    for (;;) {
        int fd = accept(g_srv, NULL, NULL);
        if (fd < 0) return;
        int slot = -1;
        for (int i = 0; i < MAXWIN; i++)
            if (g_cl[i].fd <= 0 && !g_cl[i].used) { slot = i; break; }
        if (slot < 0) {
            logf_("wms", "no free window slot, refusing a client");
            close(fd);
            continue;
        }
        struct client *c = &g_cl[slot];
        memset(c, 0, sizeof *c);
        c->fd = fd;
        c->pid = -1;
        c->z = 0;
        snprintf(c->title, sizeof c->title, "?");
        logf_("wms", "client connected on slot %d", slot);
    }
}

static void client_line(int i, char *line)
{
    struct client *c = &g_cl[i];
    if (strncmp(line, "create ", 7) == 0) {
        int pid = 0, w = 0, h = 0;
        char title[16];
        snprintf(title, sizeof title, "APP");
        if (sscanf(line + 7, "%d %d %d %15s", &pid, &w, &h, title) < 3) {
            logf_("wms", "bad create line '%s'", line);
            if (g_pending_fd >= 0) { close(g_pending_fd); g_pending_fd = -1; }
            return;
        }
        if (g_pending_fd < 0) {
            logf_("wms", "create without a surface fd");
            return;
        }
        if (w <= 0 || h <= 0 || w > g_w || h > g_h) {
            logf_("wms", "surface %dx%d does not fit the %dx%d screen", w, h, g_w, g_h);
            close(g_pending_fd);
            g_pending_fd = -1;
            return;
        }
        void *p = mmap(NULL, (size_t)w * h * 4, PROT_READ | PROT_WRITE, MAP_SHARED,
                       g_pending_fd, 0);
        close(g_pending_fd);
        g_pending_fd = -1;
        if (p == MAP_FAILED) {
            logf_("wms", "mmap surface %dx%d: %s", w, h, strerror(errno));
            return;
        }
        c->pid = pid;
        c->w = w;
        c->h = h;
        c->px = (uint32_t *)p;
        c->used = 1;
        snprintf(c->title, sizeof c->title, "%s", title);
        win_place(c);
        win_focus(i);
        logf_("wms", "window %d '%s' %dx%d pid=%d at %d,%d", i, c->title, w, h, pid,
              c->x, c->y);
        report_windows();
    } else if (strncmp(line, "bye", 3) == 0) {
        win_remove(i, "client said bye");
    } else {
        logf_("wms", "client %d: unknown line '%s'", i, line);
    }
}

static void client_read(int i)
{
    struct client *c = &g_cl[i];
    if (c->fd <= 0) return;
    char buf[4096];
    struct iovec iov;
    iov.iov_base = buf;
    iov.iov_len = sizeof buf - 1;
    char cbuf[CMSG_SPACE(sizeof(int))];
    struct msghdr msg;
    memset(&msg, 0, sizeof msg);
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    msg.msg_control = cbuf;
    msg.msg_controllen = sizeof cbuf;
    ssize_t n = recvmsg(c->fd, &msg, MSG_DONTWAIT);
    if (n <= 0) {
        if (n == 0 || (errno != EAGAIN && errno != EINTR)) win_remove(i, "socket closed");
        return;
    }
    for (struct cmsghdr *cm = CMSG_FIRSTHDR(&msg); cm; cm = CMSG_NXTHDR(&msg, cm)) {
        if (cm->cmsg_level == SOL_SOCKET && cm->cmsg_type == SCM_RIGHTS &&
            cm->cmsg_len >= CMSG_LEN(sizeof(int))) {
            if (g_pending_fd >= 0) close(g_pending_fd);
            g_pending_fd = *(int *)CMSG_DATA(cm);
        }
    }
    if (c->rxlen + (size_t)n >= sizeof c->rx - 1) c->rxlen = 0;
    memcpy(c->rx + c->rxlen, buf, (size_t)n);
    c->rxlen += (size_t)n;
    c->rx[c->rxlen] = 0;
    char *nl;
    while ((nl = strchr(c->rx, '\n')) != NULL) {
        *nl = 0;
        size_t adv = (size_t)(nl - c->rx) + 1;
        client_line(i, c->rx);
        memmove(c->rx, c->rx + adv, c->rxlen - adv + 1);
        c->rxlen -= adv;
        if (!c->used && c->fd <= 0) break;      /* the client was dropped */
    }
}

/* ---------------------------------------------------------------- input */

static void input_tap(int x, int y)
{
    g_tx = x;
    g_ty = y;
    g_age = 0;

    if (y < g_hh) {                             /* system bar: desktop / tasks */
        g_desk = !g_desk;
        logf_("wms", "desktop mode %s", g_desk ? "on (windows rolled up)" : "off");
        return;
    }

    if (y >= g_h - g_dock) {                    /* task bar */
        int n = nwin();
        if (n > 0) {
            int cols = n > 4 ? 4 : n;
            int chip = (g_w - 2 * g_pad) / cols;
            int k = chip > 0 ? (x - g_pad) / chip : 0;
            int j = 0;
            for (int i = 0; i < MAXWIN; i++) {
                if (!g_cl[i].used) continue;
                if (j == k) {
                    win_focus(i);
                    return;
                }
                j++;
            }
        }
        return;
    }

    int wi = win_at(x, y);
    if (wi >= 0) {
        struct client *w = &g_cl[wi];
        win_focus(wi);
        if (y < w->y) {                          /* title bar */
            int cx = w->x + w->w - TITLE_H + 2, cy = w->y - TITLE_H + 2;
            if (x >= cx && x < cx + TITLE_H - 4 && y >= cy && y < cy + TITLE_H - 4) {
                wline(w->fd, "close\n");
                win_remove(wi, "close box");
            }
            return;
        }
        int lx = x - w->x, ly = y - w->y;
        wline(w->fd, "input 0 %d %d\n", lx, ly);
        wline(w->fd, "input 2 %d %d\n", lx, ly);
        return;
    }

    int tile = tile_index(x, y);
    if (tile >= 0) {
        g_tile = tile;
        launch_tile(tile);
    }
}

/* Drag moves a window by its title bar: down anywhere on the bar arms it,
 * motion repositions, up ends it. A press-and-release without motion is a tap,
 * which the app sends as well -- focusing twice is harmless. */
static void input_drag(int phase, int x, int y)
{
    if (phase == 0) {
        int i = win_at(x, y);
        if (i < 0 || !g_cl[i].used) return;
        struct client *w = &g_cl[i];
        if (y >= w->y) {
            /* Inside the window body: this is a gesture for the window, not a
             * window move. Forward it so a client can scroll / drag content. */
            win_focus(i);
            g_touch_win = i;
            wline(w->fd, "input 0 %d %d\n", x - w->x, y - w->y);
            return;
        }
        win_focus(i);
        g_drag_win = i;
        g_drag_dx = x - w->x;
        g_drag_dy = y - w->y;
        logf_("wms", "drag start window %d '%s'", i, w->title);
    } else if (phase == 1) {
        if (g_touch_win >= 0) {
            if (g_cl[g_touch_win].used)
                wline(g_cl[g_touch_win].fd, "input 1 %d %d\n",
                      x - g_cl[g_touch_win].x, y - g_cl[g_touch_win].y);
            return;
        }
        if (g_drag_win < 0 || !g_cl[g_drag_win].used) return;
        struct client *w = &g_cl[g_drag_win];
        int nx = x - g_drag_dx, ny = y - g_drag_dy;
        if (nx < -w->w / 2) nx = -w->w / 2;
        if (nx > g_w - w->w / 2) nx = g_w - w->w / 2;
        if (ny < g_hh + TITLE_H) ny = g_hh + TITLE_H;
        if (ny > g_h - g_dock - TITLE_H) ny = g_h - g_dock - TITLE_H;
        w->x = nx;
        w->y = ny;
    } else if (phase == 2) {
        if (g_touch_win >= 0) {
            if (g_cl[g_touch_win].used)
                wline(g_cl[g_touch_win].fd, "input 2 %d %d\n",
                      x - g_cl[g_touch_win].x, y - g_cl[g_touch_win].y);
            g_touch_win = -1;
            return;
        }
        if (g_drag_win >= 0 && g_cl[g_drag_win].used)
            logf_("wms", "window %d '%s' moved to %d,%d", g_drag_win,
                  g_cl[g_drag_win].title, g_cl[g_drag_win].x, g_cl[g_drag_win].y);
        g_drag_win = -1;
    }
}

/* Switch to the i-th open window (the app's task switcher). */
static void focus_task(int n)
{
    int j = 0;
    for (int i = 0; i < MAXWIN; i++) {
        if (!g_cl[i].used) continue;
        if (j == n) {
            win_focus(i);
            return;
        }
        j++;
    }
}

static void host_line(char *line, int *dirty)
{
    if (strncmp(line, "tap ", 4) == 0) {
        int x = -1, y = -1, seq = 0;
        if (sscanf(line + 4, "%d %d %d", &x, &y, &seq) == 3) input_tap(x, y);
    } else if (strncmp(line, "drag ", 5) == 0) {
        int ph = -1, x = 0, y = 0;
        if (sscanf(line + 5, "%d %d %d", &ph, &x, &y) == 3) input_drag(ph, x, y);
    } else if (strncmp(line, "svcs", 4) == 0) {
        report_services();
    } else if (strncmp(line, "props", 5) == 0) {
        report_properties();
    } else if (strncmp(line, "task ", 5) == 0) {
        focus_task(atoi(line + 5));
    } else if (strncmp(line, "focus ", 6) == 0) {
        g_tile = atoi(line + 6);
        *dirty = 1;
    } else if (strncmp(line, "rel ", 4) == 0) {
        int s = atoi(line + 4);
        if (s >= 0 && s < NSLOT) g_busy[s] = 0;
    } else if (strncmp(line, "text ", 5) == 0) {
        int n = 0;
        for (const char *p = line + 5; *p && n < (int)sizeof(g_input) - 1; p++) {
            char ch = *p;
            if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
            if (glyph_idx(ch) >= 0) g_input[n++] = ch;
        }
        g_input[n] = 0;
        g_inlen = n;
        logf_("wms", "text=%s", g_input);
        *dirty = 1;
    } else if (strncmp(line, "clear", 5) == 0) {
        g_input[0] = 0;
        g_inlen = 0;
        logf_("wms", "text=");
        *dirty = 1;
    } else if (strncmp(line, "close", 5) == 0) {
        if (g_focus >= 0 && g_cl[g_focus].used) {
            wline(g_cl[g_focus].fd, "close\n");
            win_remove(g_focus, "app pressed close");
        } else {
            logf_("wms", "close: no focused window");
        }
    } else if (strncmp(line, "binder", 6) == 0) {
        if (g_pending_fd >= 0) {
            struct binder_version_probe v;
            v.protocol_version = 0;
            int rc = ioctl(g_pending_fd, BINDER_VERSION, &v);
            logf_("wms", "binder fd=%d ioctl rc=%d errno=%d version=%d", g_pending_fd,
                  rc, rc ? errno : 0, v.protocol_version);
            g_binder_fd = g_pending_fd;
            g_pending_fd = -1;
            if (rc == 0) binder_probe(g_binder_fd);
            binder_raw_probe();
            wline(g_ctl, "req activity\n");
        }
    } else if (strncmp(line, "btxr", 4) == 0) {
        binder_reply(line);
    } else if (strncmp(line, "fbuf ", 5) == 0) {
        int s = atoi(line + 5);
        if (g_pending_fd >= 0 && s >= 0 && s < NSLOT) {
            void *p = mmap(NULL, (size_t)g_w * g_h * 4, PROT_READ | PROT_WRITE,
                           MAP_SHARED, g_pending_fd, 0);
            if (p != MAP_FAILED) {
                g_slot[s] = (uint32_t *)p;
                g_ready++;
            } else {
                logf_("wms", "mmap slot %d: %s", s, strerror(errno));
            }
            close(g_pending_fd);
            g_pending_fd = -1;
            wline(g_ctl, "bufok %d\n", s);
        }
    }
}

/* ------------------------------------------------------------------- main */

static void sm_register(const char *svc);

static int cmd_wms(void)
{
    const char *ctl = env_str("SIXIANG_CTL", "");
    if (!*ctl) {
        logf_("wms", "SIXIANG_CTL not set");
        return 2;
    }
    g_w = env_int("SIXIANG_W", 320);
    g_h = env_int("SIXIANG_H", 568);
    if (g_w < 160 || g_h < 240 || g_w > 2000 || g_h > 4000) {
        logf_("wms", "bad screen size %dx%d", g_w, g_h);
        return 2;
    }
    g_s = env_int("SIXIANG_DPI", 100) / 100;
    if (g_s < 1) g_s = 1;
    if (g_s > 3) g_s = 3;
    int fps = env_int("SIXIANG_FPS", 20);
    if (fps > 60) fps = 60;

    g_linker = env_str("SIXIANG_LINKER", "");
    g_self = env_str("SIXIANG_SELF", "");
    g_toybox = env_str("SIXIANG_TOYBOX", "");
    g_root = env_str("SIXIANG_ROOT", ".");

    layout();
    load_labels(getenv("SIXIANG_APPS"));
    load_text_file(getenv("SIXIANG_APPLETS"), g_applets, NTILE, &g_napplets);

    for (int i = 0; i < MAXWIN; i++) g_cl[i].fd = -1;
    signal(SIGCHLD, SIG_IGN);        /* window apps are reaped by the kernel */
    signal(SIGPIPE, SIG_IGN);        /* a dead client must not kill the server */

    const char *wm = env_str("SIXIANG_WM", "sixiang-wm");
    g_srv = sock_srv(wm);
    if (g_srv < 0) {
        logf_("wms", "cannot listen on %s: %s", wm, strerror(errno));
    } else {
        int fl = fcntl(g_srv, F_GETFL, 0);
        fcntl(g_srv, F_SETFL, fl | O_NONBLOCK);
    }

    g_ctl = sock_conn(ctl);
    if (g_ctl < 0) {
        logf_("wms", "connect %s: %s", ctl, strerror(errno));
        return 3;
    }

    sm_register("wms");
    wline(g_ctl, "hello %d %d %d %d\n", (int)getpid(), g_w, g_h, NSLOT);
    logf_("wms", "up %dx%d dpi=%d tiles=%dx%d labels=%d applets=%d pid=%d wm=%s",
          g_w, g_h, g_s * 100, g_tw, g_th, g_nlabels, g_napplets, (int)getpid(), wm);

    struct timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = 1000000000L / fps;
    char rx[8192];
    size_t rxlen = 0;

    for (int t = 0;; t++) {
        /* host -> guest */
        for (;;) {
            struct pollfd pf = {g_ctl, POLLIN, 0};
            if (poll(&pf, 1, 0) <= 0) break;
            char buf[4096];
            struct iovec iov;
            iov.iov_base = buf;
            iov.iov_len = sizeof buf - 1;
            char cbuf[CMSG_SPACE(sizeof(int))];
            struct msghdr msg;
            memset(&msg, 0, sizeof msg);
            msg.msg_iov = &iov;
            msg.msg_iovlen = 1;
            msg.msg_control = cbuf;
            msg.msg_controllen = sizeof cbuf;
            ssize_t n = recvmsg(g_ctl, &msg, MSG_DONTWAIT);
            if (n <= 0) {
                if (n == 0) {
                    /* the app went away: no point in drawing into a dead pipe */
                    logf_("wms", "host closed the socket, exiting");
                    return 0;
                }
                break;
            }
            for (struct cmsghdr *c = CMSG_FIRSTHDR(&msg); c;
                 c = CMSG_NXTHDR(&msg, c)) {
                if (c->cmsg_level == SOL_SOCKET && c->cmsg_type == SCM_RIGHTS &&
                    c->cmsg_len >= CMSG_LEN(sizeof(int))) {
                    if (g_pending_fd >= 0) close(g_pending_fd);
                    g_pending_fd = *(int *)CMSG_DATA(c);
                }
            }
            if (rxlen + (size_t)n >= sizeof(rx) - 1) rxlen = 0;
            memcpy(rx + rxlen, buf, (size_t)n);
            rxlen += (size_t)n;
            rx[rxlen] = 0;
            char *nl;
            while ((nl = strchr(rx, '\n')) != NULL) {
                *nl = 0;
                size_t adv = (size_t)(nl - rx) + 1;
                int dirty = 0;
                host_line(rx, &dirty);
                memmove(rx, rx + adv, rxlen - adv + 1);
                rxlen -= adv;
            }
        }

        /* guest apps */
        if (g_srv >= 0) client_accept();
        for (int i = 0; i < MAXWIN; i++)
            if (g_cl[i].fd > 0) client_read(i);

        if (g_ready < NSLOT) {
            nanosleep(&ts, NULL);
            continue;
        }
        if (g_age >= 0 && g_age < 64) g_age++;

        int slot = -1;
        for (int k = 0; k < NSLOT; k++) {
            int cand = (g_cur + 1 + k) % NSLOT;
            if (!g_busy[cand]) { slot = cand; break; }
        }
        if (slot < 0) slot = (g_cur + 1) % NSLOT;

        g_cur = slot;
        g_fb = g_slot[slot];
        compose(t);
        __sync_synchronize();
        g_busy[slot] = 1;
        wline(g_ctl, "frame %d\n", slot);

        if ((t % 50) == 0)
            logf_("wms", "frame %d slot=%d windows=%d focus=%d", t, slot, nwin(), g_focus);
        nanosleep(&ts, NULL);
    }
}

/* ==========================================================================
 * app -- a guest application with its own surface
 * ========================================================================== */

static int tri(int t, int period)
{
    int p = t % (period > 0 ? period : 1);
    return p < period / 2 ? p * 2 : (period - p) * 2;
}

/* A window that shows the output of a real guest program. wms redirects the
 * program's stdout/stderr into a file and starts `sx app 3 <file> <title>`, so
 * the text in this surface is literally what that process printed. */
#define TEXT_LINES 16
#define TEXT_COLS 40
#define TEXT_MAX 240

static char g_text[TEXT_MAX][TEXT_COLS];
static int g_ntext;      /* lines loaded from the program's output */
static int g_text_off;   /* first visible line */
static int g_drag_y = -1;
static const char *g_text_path;

static void text_scroll(int lines)
{
    g_text_off += lines;
    if (g_text_off < 0) g_text_off = 0;
    int max = g_ntext > TEXT_LINES ? g_ntext - TEXT_LINES : 0;
    if (g_text_off > max) g_text_off = max;
}

static void text_reload(void)
{
    g_ntext = 0;
    if (g_text_path == NULL) return;
    FILE *f = fopen(g_text_path, "r");
    if (f == NULL) {
        snprintf(g_text[0], TEXT_COLS, "(NO OUTPUT YET)");
        g_ntext = 1;
        return;
    }
    char line[TEXT_COLS * 2];
    while (g_ntext < TEXT_MAX && fgets(line, sizeof line, f) != NULL) {
        int n = 0;
        for (int i = 0; line[i] != 0 && n < TEXT_COLS - 1; i++) {
            unsigned char ch = (unsigned char)line[i];
            if (ch == '\n' || ch == '\r') break;
            if (ch == '\t') ch = ' ';
            if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - 'a' + 'A');
            if (ch < ' ' || ch > '~') ch = '?';
            g_text[g_ntext][n++] = (char)ch;
        }
        g_text[g_ntext][n] = 0;
        g_ntext++;
    }
    fclose(f);
    if (g_ntext == 0) {
        snprintf(g_text[0], TEXT_COLS, "(NO OUTPUT YET)");
        g_ntext = 1;
    }
    text_scroll(0);          /* clamp after the content changed size */
}

static void draw_app(int kind, canv *c, int t, int tx, int ty)
{
    switch (kind) {
    case 0: {                                    /* CLOCK: the guest's own time */
        c_vgrad(c, 0, 0, c->w, c->h, rgb(0x0e, 0x2a, 0x3a), rgb(0x05, 0x10, 0x18));
        time_t now = time(NULL);
        struct tm tm;
        localtime_r(&now, &tm);
        char b[24];
        snprintf(b, sizeof b, "%02d %02d %02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
        int sc = 6;
        while (sc > 2 && t_width(b, sc) > c->w - 8) sc--;
        c_text(c, (c->w - t_width(b, sc)) / 2, c->h / 2 - 5 * sc / 2, b, sc,
               rgb(0x7f, 0xff, 0xd1));
        c_text(c, 4, c->h - 12, "LOCAL TIME", 2, rgb(0x4a, 0x6a, 0x7a));
        break;
    }
    case 1: {                                    /* PAINT: clocks + touch */
        c_vgrad(c, 0, 0, c->w, c->h, rgb(0x24, 0x10, 0x2e), rgb(0x08, 0x04, 0x12));
        int cx = c->w / 2, cy = c->h / 2;
        for (int i = 0; i < 6; i++) {
            int r = 8 + i * 10 + tri(t + i * 9, 26);
            c_ring(c, cx, cy, r, rgb(0x40 + i * 22, 0xd1 - i * 14, 0xff - i * 20));
        }
        if (tx >= 0) {
            c_rect(c, tx - 4, ty - 1, 9, 3, rgb(0xff, 0xd4, 0x7f));
            c_rect(c, tx - 1, ty - 4, 3, 9, rgb(0xff, 0xd4, 0x7f));
        }
        c_text(c, 4, c->h - 12, "TAP IN ME", 2, rgb(0x9a, 0x7a, 0xb0));
        break;
    }
    case 2: {                                    /* METER: five bars, moving */
        c_vgrad(c, 0, 0, c->w, c->h, rgb(0x10, 0x22, 0x18), rgb(0x05, 0x0c, 0x08));
        int base = c->h - 18;
        int bw = (c->w - 24) / 5;
        for (int i = 0; i < 5; i++) {
            int hgt = 8 + tri(t + i * 11, 40) / 2;
            int x = 12 + i * bw;
            c_rect(c, x, base - hgt, bw - 8, hgt, rgb(0x57, 0xe3, 0x9a));
            char lab[4];
            snprintf(lab, sizeof lab, "B%d", i);
            c_text(c, x, base + 4, lab, 1, rgb(0x7a, 0xa8, 0x90));
        }
        break;
    }
    case 3: {                                    /* TEXT: a program's output */
        c_rect(c, 0, 0, c->w, c->h, rgb(0x08, 0x0c, 0x10));
        if ((t & 3) == 0) text_reload();
        if (g_ntext <= 0) {
            c_text(c, 4, 5, "(RUNNING)", 1, rgb(0x60, 0x80, 0x90));
        }
        for (int i = 0; i < TEXT_LINES; i++) {
            int li = g_text_off + i;
            if (li >= g_ntext) break;
            c_text(c, 4, 5 + i * 9, g_text[li], 1, rgb(0xc8, 0xf0, 0xd0));
        }
        /* scroll indicator: only when there is more text than fits */
        if (g_ntext > TEXT_LINES) {
            int track = c->h - 8;
            int span = track * TEXT_LINES / g_ntext;
            if (span < 8) span = 8;
            int max = g_ntext - TEXT_LINES;
            int pos = max > 0 ? (track - span) * g_text_off / max : 0;
            c_rect(c, c->w - 4, 4, 2, track, rgb(0x18, 0x24, 0x2c));
            c_rect(c, c->w - 4, 4 + pos, 2, span, rgb(0x4a, 0x9a, 0x80));
        }
        break;
    }
    default:
        c_rect(c, 0, 0, c->w, c->h, rgb(0x30, 0x30, 0x30));
        break;
    }
    (void)t;
}

static int cmd_app(int kind, const char *a1, const char *a2)
{
    const char *wm = env_str("SIXIANG_WM", "sixiang-wm");
    int w = 232, h = 148;
    const char *title = "APP";
    switch (kind) {
    case 0: title = "CLOCK"; w = 200; h = 120; break;
    case 1: title = "PAINT"; w = 236; h = 150; break;
    case 2: title = "METER"; w = 220; h = 130; break;
    case 3:
        g_text_path = a1;
        title = (a2 != NULL && *a2 != 0) ? a2 : "OUT";
        w = 4 + TEXT_COLS * 6;
        h = 10 + TEXT_LINES * 9;
        if (w > g_w - 8) w = g_w - 8;
        break;
    }

    int fd = memfd_new("sx-surface");
    if (fd < 0) {
        logf_("app", "memfd_create: %s", strerror(errno));
        return 3;
    }
    if (ftruncate(fd, (off_t)w * h * 4) != 0) {
        logf_("app", "ftruncate: %s", strerror(errno));
        return 3;
    }
    uint32_t *px = mmap(NULL, (size_t)w * h * 4, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (px == MAP_FAILED) {
        logf_("app", "mmap: %s", strerror(errno));
        return 3;
    }
    memset(px, 0, (size_t)w * h * 4);

    int s = sock_conn(wm);
    if (s < 0) {
        logf_("app", "connect %s: %s", wm, strerror(errno));
        return 4;
    }
    char line[96];
    int n = snprintf(line, sizeof line, "create %d %d %d %s\n", (int)getpid(), w, h, title);
    if (wline_fd(s, fd, line, (size_t)n) != 0) {
        logf_("app", "send create: %s", strerror(errno));
        return 5;
    }
    close(fd);
    logf_("app", "window '%s' %dx%d pid=%d", title, w, h, (int)getpid());

    canv c;
    c.px = px;
    c.w = w;
    c.h = h;

    int tx = -1, ty = -1;
    char rx[192];
    size_t rxlen = 0;

    for (int t = 0;; t++) {
        draw_app(kind, &c, t, tx, ty);
        struct pollfd pf = {s, POLLIN, 0};
        if (poll(&pf, 1, 100) <= 0) continue;
        char buf[160];
        ssize_t r = read(s, buf, sizeof buf - 1);
        if (r <= 0) {
            logf_("app", "window server closed the socket");
            return 0;
        }
        buf[r] = 0;
        if (rxlen + (size_t)r >= sizeof rx - 1) rxlen = 0;
        memcpy(rx + rxlen, buf, (size_t)r);
        rxlen += (size_t)r;
        rx[rxlen] = 0;
        char *nl;
        while ((nl = strchr(rx, '\n')) != NULL) {
            *nl = 0;
            size_t adv = (size_t)(nl - rx) + 1;
            if (strncmp(rx, "input ", 6) == 0) {
                int k = 0, x = 0, y = 0;
                if (sscanf(rx + 6, "%d %d %d", &k, &x, &y) == 3) {
                    tx = x;
                    ty = y;
                    logf_("app", "%s touch %d,%d", title, x, y);
                    /* a vertical drag inside a TEXT window scrolls its output */
                    if (kind == 3) {
                        if (k == 0) {
                            g_drag_y = y;
                        } else if (k == 1 && g_drag_y >= 0) {
                            int d = y - g_drag_y;
                            if (d >= 9 || d <= -9) {
                                text_scroll(-d / 9);
                                g_drag_y = y;
                                logf_("app", "TEXT scroll %d/%d", g_text_off, g_ntext);
                            }
                        } else if (k == 2) {
                            g_drag_y = -1;
                        }
                    }
                }
            } else if (strncmp(rx, "close", 5) == 0) {
                logf_("app", "%s closed by the window server", title);
                return 0;
            }
            memmove(rx, rx + adv, rxlen - adv + 1);
            rxlen -= adv;
        }
    }
}

/* ------------------------------------------------------------ servicemanager
 * The guest's own service registry: name -> pid over an abstract socket. It is
 * what `servicemanager` does for Android, at the scale this container needs,
 * and it makes the boot a real multi-service stack (sm, logd-ish sh, wms).
 */
static int cmd_sm(void)
{
    const char *name = env_str("SIXIANG_SM", "sixiang-sm");
    int srv = sock_srv(name);
    if (srv < 0) {
        logf_("sm", "listen @%s: %s", name, strerror(errno));
        return 2;
    }
    logf_("sm", "ready @%s pid=%d", name, (int)getpid());
    char reg[32][24];
    int pids[32];
    int n = 0;
    for (;;) {
        int fd = accept(srv, NULL, NULL);
        if (fd < 0) {
            struct timespec ts = {0, 100 * 1000 * 1000};
            nanosleep(&ts, NULL);
            continue;
        }
        char buf[160];
        ssize_t r = read(fd, buf, sizeof buf - 1);
        if (r > 0) {
            buf[r] = 0;
            buf[strcspn(buf, "\r\n")] = 0;
            if (strncmp(buf, "add ", 4) == 0) {
                char nm[24];
                int pid = 0;
                if (sscanf(buf + 4, "%23s %d", nm, &pid) == 2 && n < 32) {
                    snprintf(reg[n], sizeof reg[n], "%s", nm);
                    pids[n] = pid;
                    n++;
                    logf_("sm", "add %s pid=%d (%d services)", nm, pid, n);
                    wline(fd, "ok\n");
                } else {
                    wline(fd, "err\n");
                }
            } else if (strncmp(buf, "get ", 4) == 0) {
                int found = -1;
                for (int i = 0; i < n; i++)
                    if (strcmp(reg[i], buf + 4) == 0) found = pids[i];
                logf_("sm", "get %s -> %d", buf + 4, found);
                wline(fd, "%d\n", found);
            } else if (strncmp(buf, "list", 4) == 0) {
                for (int i = 0; i < n; i++) wline(fd, "%s %d\n", reg[i], pids[i]);
                wline(fd, ".\n");
            }
        }
        close(fd);
    }
    return 0;
}

/* Client side: register this process under a name. */
static void sm_register(const char *svc)
{
    const char *nm = env_str("SIXIANG_SM", "sixiang-sm");
    int fd = -1;
    for (int i = 0; i < 40; i++) {          /* sm may still be binding */
        fd = sock_conn(nm);
        if (fd >= 0) break;
        struct timespec ts = {0, 100 * 1000 * 1000};
        nanosleep(&ts, NULL);
    }
    if (fd < 0) {
        logf_("wms", "sm: cannot reach @%s (%d)", nm, fd);
        return;
    }
    wline(fd, "add %s %d\n", svc, (int)getpid());
    char buf[32];
    ssize_t r = read(fd, buf, sizeof buf - 1);
    if (r > 0) {
        buf[r] = 0;
        buf[strcspn(buf, "\r\n")] = 0;
        logf_("wms", "sm: registered %s -> %s", svc, buf);
    }
    close(fd);
}

/* ------------------------------------------------------------------- sh --
 * A second service in the guest's table: it stays up, prints a line, and is
 * restarted by init when it dies. Enough to show the boot is a service table
 * and not one hard-coded process.
 */
static int cmd_sh(void)
{
    const char *root = env_str("SIXIANG_ROOT", ".");
    const char *linker = env_str("SIXIANG_LINKER", "");
    const char *toybox = env_str("SIXIANG_TOYBOX", "");
    const char *shell = env_str("SIXIANG_SHELL", "");
    const char *wm = env_str("SIXIANG_WM", "sixiang-wm");
    char name[96];
    snprintf(name, sizeof name, "%s-sh", wm);

    signal(SIGPIPE, SIG_IGN);

    /* The app attaches to this name; retry because init may start us before the
     * window server has published SIXIANG_WM (it does not, but the socket is
     * cheap to re-try). */
    int srv = -1;
    for (int i = 0; i < 50; i++) {
        srv = sock_srv(name);
        if (srv >= 0) break;
        struct timespec ts = {0, 100000000L};
        nanosleep(&ts, NULL);
    }
    if (srv < 0) {
        logf_("sh", "cannot listen on %s (errno %d)", name, errno);
        return 1;
    }

    int pin[2], pout[2];
    if (pipe(pin) != 0 || pipe(pout) != 0) {
        logf_("sh", "pipe: %s", strerror(errno));
        return 1;
    }

    pid_t p = fork();
    if (p == 0) {
        dup2(pin[0], 0);
        dup2(pout[1], 1);
        dup2(pout[1], 2);
        close(pin[0]); close(pin[1]);
        close(pout[0]); close(pout[1]);
        close(srv);
        if (chdir(root) != 0) { /* the root is advisory; carry on */ }
        char *argv[6];
        int n = 0;
        /* toybox is a real bionic binary; the real linker64 loads it, exactly
         * like the window apps. No execve of app data, no root. Android's
         * toybox has no `sh` applet, so SIXIANG_SHELL normally points at the
         * guest's /system/bin/sh (mksh). */
        if (*linker) argv[n++] = (char *)linker;
        if (*shell) {
            argv[n++] = (char *)shell;
        } else {
            argv[n++] = (char *)toybox;
            argv[n++] = (char *)"sh";
        }
        argv[n] = NULL;
        execv(argv[0], argv);
        fprintf(stderr, "sh: exec %s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }
    if (p < 0) {
        logf_("sh", "fork: %s", strerror(errno));
        return 1;
    }
    close(pin[0]);
    close(pout[1]);
    logf_("sh", "ready (root=%s pid=%d shell=%d)", root, (int)getpid(), (int)p);

    int dead = 0;
    char buf[512];
    while (!dead) {
        int cli = accept(srv, NULL, NULL);
        if (cli < 0) {
            if (errno == EINTR) continue;
            break;
        }
        logf_("sh", "terminal attached");
        for (;;) {
            struct pollfd pfd[2] = {{cli, POLLIN, 0}, {pout[0], POLLIN, 0}};
            if (poll(pfd, 2, 500) < 0 && errno != EINTR) break;

            if (pfd[0].revents & (POLLIN | POLLHUP)) {
                ssize_t n = read(cli, buf, sizeof buf);
                if (n <= 0) break;
                for (ssize_t off = 0; off < n;) {
                    ssize_t w = write(pin[1], buf + off, (size_t)(n - off));
                    if (w <= 0) break;
                    off += w;
                }
            }
            if (pfd[1].revents & (POLLIN | POLLHUP)) {
                ssize_t n = read(pout[0], buf, sizeof buf);
                if (n <= 0) break;
                for (ssize_t off = 0; off < n;) {
                    ssize_t w = write(cli, buf + off, (size_t)(n - off));
                    if (w <= 0) break;
                    off += w;
                }
            }
            int st = 0;
            if (waitpid(p, &st, WNOHANG) == p) {
                logf_("sh", "shell exited status=%d", WEXITSTATUS(st));
                dead = 1;
                break;
            }
        }
        close(cli);
        if (!dead) logf_("sh", "terminal detached (shell kept)");
    }

    kill(p, SIGTERM);
    close(srv);
    return dead ? 1 : 0;
}

int main(int argc, char **argv)
{
    const char *mode = (argc > 1 && argv[1][0]) ? argv[1] : "wms";
    if (strcmp(mode, "init") == 0) return cmd_init();
    if (strcmp(mode, "wms") == 0) return cmd_wms();
    if (strcmp(mode, "app") == 0)
        return cmd_app(argc > 2 ? atoi(argv[2]) : 0, argc > 3 ? argv[3] : NULL,
                       argc > 4 ? argv[4] : NULL);
    if (strcmp(mode, "sh") == 0) return cmd_sh();
    if (strcmp(mode, "sm") == 0) return cmd_sm();
    fprintf(stderr, "sx: unknown mode '%s' (want init|wms|app)\n", mode);
    return 2;
}