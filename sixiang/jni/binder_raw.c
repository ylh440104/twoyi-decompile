/*
 * Arbitrary-parcel binder relay (R8, the part that was missing).
 *
 * The guest cannot drive the app's binder connection itself: when a *different*
 * process issues BC_TRANSACTION on a borrowed fd, the driver answers
 * BR_DEAD_REPLY (that is measured, see docs). But the app's own task context is
 * allowed to talk to servicemanager, so the transaction is executed here:
 *
 *     guest: interface token + code + raw parcel bytes
 *     host : BC_TRANSACTION on handle N, BC_FREE_BUFFER, raw reply bytes
 *     guest: parses the reply the way any AIDL client would
 *
 * No libbinder_ndk involved on this path: this is the binder wire protocol over
 * ioctl(BINDER_WRITE_READ), which is what makes "arbitrary parcel" possible at
 * all (libbinder_ndk only lets you build typed parcels for a known interface).
 */
#include <jni.h>
#include <errno.h>
#include <fcntl.h>
#include <dirent.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

typedef uint64_t bptr_t;

struct btd {                            /* binder_transaction_data, 64-bit */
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

struct bwr {                            /* binder_write_read, 64-bit */
    uint64_t write_size;
    uint64_t write_consumed;
    bptr_t write_buffer;
    uint64_t read_size;
    uint64_t read_consumed;
    bptr_t read_buffer;
};

struct binder_version_probe {
    int32_t protocol_version;
};

#define BINDER_WRITE_READ _IOWR('b', 1, struct bwr)
#define BINDER_VERSION _IOWR('b', 9, struct binder_version_probe)
#define BINDER_SET_MAX_THREADS _IOW('b', 5, uint32_t)

#define BC_TRANSACTION _IOW('c', 0, struct btd)
#define BC_FREE_BUFFER _IOW('c', 3, bptr_t)

struct ptr_cookie {
    bptr_t ptr;
    bptr_t cookie;
};

/* Read-side commands. The ones that carry a struct encode its size in the
 * ioctl number, so a hand-written 0x7203 would never match BR_REPLY. */
#define BR_ERROR _IOR('r', 0, int32_t)
#define BR_TRANSACTION _IOR('r', 2, struct btd)
#define BR_REPLY _IOR('r', 3, struct btd)
#define BR_DEAD_REPLY _IO('r', 5)
#define BR_TRANSACTION_COMPLETE _IO('r', 6)
#define BR_INCREFS _IOW('r', 7, struct ptr_cookie)
#define BR_ACQUIRE _IOW('r', 8, struct ptr_cookie)
#define BR_RELEASE _IOW('r', 9, struct ptr_cookie)
#define BR_DECREFS _IOW('r', 10, struct ptr_cookie)
#define BR_NOOP _IO('r', 12)
#define BR_SPAWN_LOOPER _IO('r', 13)
#define BR_DEAD_BINDER _IOW('r', 15, bptr_t)
#define BR_CLEAR_DEATH_NOTIFICATION_DONE _IOW('r', 16, bptr_t)
#define BR_FAILED_REPLY _IO('r', 17)

#define TYPE_BINDER 1u
#define TYPE_HANDLE 2u

static int g_fd = -1;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static uint8_t g_rbuf[128 * 1024];

static int ensure_open(void)
{
    if (g_fd >= 0) return 0;
    /* Prefer the binder fd libbinder already opened and mmap'd for this
     * process: our own second connection gets every real method rejected with
     * BAD_TYPE before the code is even looked at, which points at the calling
     * context rather than at the parcel. */
    int fd = -1;
    DIR *d = opendir("/proc/self/fd");
    if (d != NULL) {
        struct dirent *e;
        char path[64];
        char link[256];
        while ((e = readdir(d)) != NULL) {
            if (e->d_name[0] == '.') continue;
            snprintf(path, sizeof path, "/proc/self/fd/%s", e->d_name);
            ssize_t n = readlink(path, link, sizeof link - 1);
            if (n <= 0) continue;
            link[n] = 0;
            if (strstr(link, "/dev/binder") != NULL) {
                int cand = atoi(e->d_name);
                if (cand > 2) {
                    fd = dup(cand);
                    if (fd >= 0) {
                        fprintf(stderr, "sixiang_binder: reusing libbinder fd %d\n",
                                cand);
                        break;
                    }
                }
            }
        }
        closedir(d);
    }
    if (fd < 0) {
        fd = open("/dev/binder", O_RDWR | O_CLOEXEC);
        if (fd < 0) {
            fprintf(stderr, "sixiang_binder: open /dev/binder: %s\n", strerror(errno));
            return -1000 - errno;
        }
    }
    struct binder_version_probe v;
    v.protocol_version = 0;
    if (ioctl(fd, BINDER_VERSION, &v) != 0) {
        fprintf(stderr, "sixiang_binder: BINDER_VERSION: %s\n", strerror(errno));
        int e = -2000 - errno;
        close(fd);
        return e;
    }
    uint32_t max = 0;
    ioctl(fd, BINDER_SET_MAX_THREADS, &max);

    /* The driver allocates *incoming* transaction buffers inside this
     * process's mapping; without the mmap a reply cannot be delivered at all
     * (the sender would get BR_FAILED_REPLY). libbinder maps 1MB the same way. */
    void *map = mmap(NULL, 1024 * 1024, PROT_READ,
                     MAP_PRIVATE | MAP_NORESERVE, fd, 0);
    if (map == MAP_FAILED) {
        /* An fd borrowed from libbinder is already mapped for this process, so
         * a second mmap is not fatal. */
        fprintf(stderr, "sixiang_binder: mmap /dev/binder: %s (continuing)\n",
                strerror(errno));
    }
    fprintf(stderr, "sixiang_binder: raw fd=%d protocol=%d map=%p\n", fd,
            v.protocol_version, map);
    g_fd = fd;
    return 0;
}

/* Write one command with no read side. */
static int write_cmd(const void *buf, size_t n)
{
    struct bwr b;
    memset(&b, 0, sizeof b);
    b.write_size = n;
    b.write_buffer = (bptr_t)(uintptr_t)buf;
    return ioctl(g_fd, BINDER_WRITE_READ, &b);
}

static void free_buffer(bptr_t ptr)
{
    uint8_t wb[16];
    uint32_t c = BC_FREE_BUFFER;
    memcpy(wb, &c, 4);
    memcpy(wb + 4, &ptr, 8);
    write_cmd(wb, 12);
}

/*
 * Walks the read buffer. Returns 0 with the reply copied into out, -4 when the
 * reply has not arrived yet (another round is needed), or a negative error.
 */
static int handle_read(size_t n, uint8_t *out, int out_cap, int *out_len)
{
    size_t off = 0;
    while (off + 4 <= n) {
        uint32_t cmd;
        memcpy(&cmd, g_rbuf + off, 4);
        off += 4;
        switch (cmd) {
        case BR_NOOP:
        case BR_TRANSACTION_COMPLETE:
        case BR_SPAWN_LOOPER:
            break;
        case BR_INCREFS:
        case BR_ACQUIRE:
        case BR_RELEASE:
        case BR_DECREFS:
            off += 16;                       /* struct binder_ptr_cookie */
            break;
        case BR_DEAD_BINDER:
        case BR_CLEAR_DEATH_NOTIFICATION_DONE:
            off += 8;
            break;
        case BR_REPLY: {
            if (off + sizeof(struct btd) > n) return -4020;
            struct btd tr;
            memcpy(&tr, g_rbuf + off, sizeof tr);
            off += sizeof tr;
            size_t len = (size_t)tr.data_size;
            if (len > (size_t)out_cap) len = (size_t)out_cap;
            if (len) memcpy(out, (const void *)(uintptr_t)tr.data.ptr.buffer, len);
            *out_len = (int)len;
            free_buffer(tr.data.ptr.buffer);
            return 0;
        }
        case BR_FAILED_REPLY:
            return -2;
        case BR_DEAD_REPLY:
            return -3;
        case BR_ERROR: {
            int32_t e = 0;
            if (off + 4 <= n) memcpy(&e, g_rbuf + off, 4);
            return e ? (int)e : -21;
        }
        case BR_TRANSACTION: {
            /* Nothing should call into us (we publish no node); free the
             * buffer so the driver does not leak it and keep going. */
            if (off + sizeof(struct btd) > n) return -4022;
            struct btd tr;
            memcpy(&tr, g_rbuf + off, sizeof tr);
            off += sizeof tr;
            free_buffer(tr.data.ptr.buffer);
            break;
        }
        default:
            fprintf(stderr, "sixiang_binder: unexpected cmd 0x%x\n", cmd);
            return -4023;
        }
    }
    return -4;
}

static int txn_locked(int handle, int code, const uint8_t *in, int in_len,
                      uint8_t *out, int out_cap, int *out_len)
{
    size_t head = 4 + sizeof(struct btd);
    uint8_t *wb = (uint8_t *)malloc(head + (size_t)(in_len > 0 ? in_len : 0));
    if (!wb) return -ENOMEM;

    uint32_t cmd = BC_TRANSACTION;
    struct btd tr;
    memset(&tr, 0, sizeof tr);
    tr.target.handle = (uint32_t)handle;
    tr.code = (uint32_t)code;
    tr.data_size = (uint64_t)(in_len > 0 ? in_len : 0);
    tr.data.ptr.buffer = (bptr_t)(uintptr_t)(wb + head);
    memcpy(wb, &cmd, 4);
    memcpy(wb + 4, &tr, sizeof tr);
    if (in_len > 0) memcpy(wb + head, in, (size_t)in_len);

    struct bwr b;
    memset(&b, 0, sizeof b);
    /* Only the command stream goes in write_size. Counting the parcel as well
     * makes the kernel parse it as a second command and fail with EINVAL. */
    b.write_size = head;
    b.write_buffer = (bptr_t)(uintptr_t)wb;
    b.read_size = sizeof g_rbuf;
    b.read_buffer = (bptr_t)(uintptr_t)g_rbuf;

    int rc = 0;
    int rounds = 0;
    for (;;) {
        if (ioctl(g_fd, BINDER_WRITE_READ, &b) != 0) {
            int e = errno;
            fprintf(stderr, "sixiang_binder: WRITE_READ: %s\n", strerror(e));
            rc = -5000 - e;
            break;
        }
        rc = handle_read((size_t)b.read_consumed, out, out_cap, out_len);
        if (rc != -4) break;
        if (++rounds > 8) {
            rc = -5008;
            break;
        }
        /* the transaction is in flight: wait for BR_REPLY with write_size 0 */
        b.write_size = 0;
        b.write_consumed = 0;
    }
    free(wb);
    return rc;
}

/* --------------------------------------------------------------- JNI ---- */

JNIEXPORT jint JNICALL
Java_io_sixiang_BinderBridge_rawTxn(JNIEnv *env, jclass cls, jint handle, jint code,
                                    jbyteArray in, jbyteArray out)
{
    (void)cls;
    int rc = ensure_open();
    if (rc != 0) return rc;

    jsize in_len = in ? (*env)->GetArrayLength(env, in) : 0;
    jsize out_cap = out ? (*env)->GetArrayLength(env, out) : 0;
    uint8_t *in_buf = NULL;
    if (in_len > 0) {
        in_buf = (uint8_t *)malloc((size_t)in_len);
        if (!in_buf) return -ENOMEM;
        (*env)->GetByteArrayRegion(env, in, 0, in_len, (jbyte *)in_buf);
    }
    uint8_t *out_buf = NULL;
    if (out_cap > 0) {
        out_buf = (uint8_t *)malloc((size_t)out_cap);
        if (!out_buf) {
            free(in_buf);
            return -ENOMEM;
        }
    }

    int out_len = 0;
    pthread_mutex_lock(&g_lock);
    rc = txn_locked(handle, code, in_buf, (int)in_len, out_buf, (int)out_cap, &out_len);
    pthread_mutex_unlock(&g_lock);

    if (rc == 0 && out_len > 0 && out_buf != NULL)
        (*env)->SetByteArrayRegion(env, out, 0, out_len, (jbyte *)out_buf);
    if (out_buf) free(out_buf);
    if (in_buf) free(in_buf);

    fprintf(stderr, "sixiang_binder: raw txn handle=%d code=%d in=%d rc=%d out=%d\n",
            (int)handle, (int)code, (int)in_len, rc, out_len);
    return rc == 0 ? (jint)out_len : (jint)rc;
}

/*
 * servicemanager GET_SERVICE(name) over the same path: the reply carries a
 * flat_binder_object whose handle is already translated into this process, so
 * the guest can then address that service by handle.
 */
JNIEXPORT jint JNICALL
Java_io_sixiang_BinderBridge_rawService(JNIEnv *env, jclass cls, jstring jname)
{
    (void)cls;
    const char *name = jname ? (*env)->GetStringUTFChars(env, jname, NULL) : NULL;
    if (name == NULL) return -EINVAL;

    int rc = ensure_open();
    if (rc != 0) {
        (*env)->ReleaseStringUTFChars(env, jname, name);
        return rc;
    }

    uint8_t parcel[256];
    size_t n = 0;
    uint32_t zero = 0;
    memcpy(parcel + n, &zero, 4);                    /* strict mode policy */
    n += 4;
    const char *tok = "android.os.IServiceManager";
    uint32_t tl = (uint32_t)strlen(tok);
    memcpy(parcel + n, &tl, 4);
    n += 4;
    for (uint32_t i = 0; i < tl; i++) {
        uint16_t c = (uint16_t)(unsigned char)tok[i];
        memcpy(parcel + n, &c, 2);
        n += 2;
    }
    memset(parcel + n, 0, 2);
    n += 2;
    while (n & 3) parcel[n++] = 0;

    uint32_t sl = (uint32_t)strlen(name);
    memcpy(parcel + n, &sl, 4);
    n += 4;
    for (uint32_t i = 0; i < sl; i++) {
        uint16_t c = (uint16_t)(unsigned char)name[i];
        memcpy(parcel + n, &c, 2);
        n += 2;
    }
    memset(parcel + n, 0, 2);
    n += 2;
    while (n & 3) parcel[n++] = 0;

    uint8_t reply[512];
    int out_len = 0;
    pthread_mutex_lock(&g_lock);
    rc = txn_locked(0, 1 /* GET_SERVICE */, parcel, (int)n, reply, (int)sizeof reply,
                    &out_len);
    pthread_mutex_unlock(&g_lock);

    /* The reply is a flat_binder_object; the driver rewrote it into a handle
     * that belongs to this process, so scanning for it is enough. */
    int handle = -1;
    if (rc == 0 && out_len >= 12) {
        for (int off = 0; off + 12 <= out_len; off += 4) {
            uint32_t t = 0, h = 0;
            memcpy(&t, reply + off, 4);
            memcpy(&h, reply + off + 8, 4);
            if (t == TYPE_HANDLE && h > 0 && h < 100000) {
                handle = (int)h;
                break;
            }
        }
    }
    fprintf(stderr, "sixiang_binder: raw getService(%s) rc=%d reply=%d handle=%d\n",
            name, rc, out_len, handle);
    (*env)->ReleaseStringUTFChars(env, jname, name);
    return handle;
}

/* Lets Java log the exact step that fails, since app stderr is not in logcat. */
JNIEXPORT jint JNICALL
Java_io_sixiang_BinderBridge_selfCheck(JNIEnv *env, jclass cls)
{
    (void)env;
    (void)cls;
    return (jint)ensure_open();
}
