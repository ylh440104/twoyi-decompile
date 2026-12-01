/* Minimal stand-in for bionic's property area.
 *
 * The guest is an Android 17 binary but the host only exposes an Android 13
 * /dev/__properties__. This shim serves the handful of read-only properties
 * servicemanager needs, so the binary can reach the next real blocker.
 *
 * Built with -nostdlib: it must not depend on the host libc.
 */
typedef unsigned int uint32_t;

struct fake_prop {
    const char *name;
    const char *value;
};

static const struct fake_prop props[] = {
    {"ro.debuggable", "0"},
    {"ro.secure", "1"},
    {"ro.build.version.sdk", "37"},
    {"ro.build.version.release", "17"},
    {"ro.product.cpu.abi", "arm64-v8a"},
    {"ro.product.cpu.abilist", "arm64-v8a"},
    {"ro.zygote", "zygote64"},
    {"ro.hardware", "goldfish"},
    {"ro.boot.hardware", "goldfish"},
    {"ro.serialno", "sixiang"},
    {"ro.boot.serialno", "sixiang"},
    {"ro.build.type", "user"},
    {"ro.build.tags", "test-keys"},
    {"ro.build.fingerprint",
     "Android/sixiang_arm64/sixiang_arm64:17/CP2A/eng:user/test-keys"},
    {"ro.product.model", "SiXiang"},
    {"ro.product.brand", "Android"},
    {"ro.product.name", "sixiang_arm64"},
    {"ro.product.device", "sixiang_arm64"},
};

static unsigned long slen(const char *s) {
    unsigned long n = 0;
    while (s && s[n]) n++;
    return n;
}

static int same(const char *a, const char *b) {
    unsigned long i = 0;
    if (!a || !b) return 0;
    while (a[i] && b[i] && a[i] == b[i]) i++;
    return a[i] == b[i];
}

static void copy(char *dst, const char *src, unsigned long cap) {
    unsigned long i = 0;
    while (src && src[i] && i + 1 < cap) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}

const void *__system_property_find(const char *name) {
    unsigned long i;
    for (i = 0; i < sizeof(props) / sizeof(props[0]); i++) {
        if (same(name, props[i].name)) return &props[i];
    }
    return 0;
}

void __system_property_read_callback(const void *pi,
                                     void (*cb)(void *, const char *,
                                                const char *, uint32_t),
                                     void *cookie) {
    const struct fake_prop *p = (const struct fake_prop *) pi;
    if (p && cb) cb(cookie, p->name, p->value, 1);
}

int __system_property_get(const char *name, char *value) {
    const struct fake_prop *p = (const struct fake_prop *) __system_property_find(name);
    if (!p) {
        if (value) value[0] = 0;
        return 0;
    }
    copy(value, p->value, 92);
    return (int) slen(value);
}

unsigned int __system_property_serial(const void *pi) {
    (void) pi;
    return 1;
}

int __system_property_area_init(void) { return 0; }

int __system_property_foreach(void *cb, void *cookie) {
    (void) cb;
    (void) cookie;
    return 0;
}

int __system_property_add(const char *name, unsigned int namelen,
                          const char *value, unsigned int vallen) {
    (void) name; (void) namelen; (void) value; (void) vallen;
    return -1;
}

int __system_property_update(void *pi, const char *value, unsigned int len) {
    (void) pi; (void) value; (void) len;
    return -1;
}

int __system_property_set(const char *name, const char *value) {
    (void) name; (void) value;
    return -1;
}

int __system_property_wait(const void *pi, unsigned int old_serial,
                           unsigned int *new_serial, void *timeout) {
    (void) pi; (void) old_serial; (void) new_serial; (void) timeout;
    return 0;
}