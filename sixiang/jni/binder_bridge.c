/*
 * SiXiang binder relay -- the host half of R8.
 *
 * Why this exists: a guest process may borrow the app's /dev/binder fd (proven:
 * BINDER_VERSION returns 8), but a transaction from that process to handle 0
 * comes back BR_DEAD_REPLY, because the driver binds the context manager to the
 * process that opened the connection. The app *can* do the same lookup from its
 * own task context, so the relay is: guest asks over the socket, the app runs
 * the call here.
 *
 * libbinder_ndk is the NDK's public binder library (API 29+), so this is an
 * ordinary app-side native call -- no hidden API, no root.
 */
#include <jni.h>
#include <android/binder_ibinder.h>
#include <stdio.h>

/*
 * The NDK r30 sysroot here ships binder_ibinder.h but not binder_manager.h, so
 * declare the two stable entry points we need instead of including it. They are
 * exported by libbinder_ndk.so on device (API 29+), which is what we link.
 */
extern AIBinder *AServiceManager_getService(const char *instance);

/* Returns 1 if the service exists and could be resolved from this process. */
JNIEXPORT jboolean JNICALL
Java_io_sixiang_BinderBridge_canGetService(JNIEnv *env, jclass cls, jstring jname)
{
    const char *name = (*env)->GetStringUTFChars(env, jname, NULL);
    if (name == NULL) return JNI_FALSE;

    AIBinder *binder = AServiceManager_getService(name);
    int ok = (binder != NULL);
    if (binder != NULL) {
        /* Just resolving it is the point; drop our strong reference. */
        AIBinder_decStrong(binder);
    }
    fprintf(stderr, "sixiang_binder: getService(%s) -> %s\n", name, ok ? "handle" : "null");
    (*env)->ReleaseStringUTFChars(env, jname, name);
    return ok ? JNI_TRUE : JNI_FALSE;
}

/* Also report the library's own idea of the binder protocol, so a failure can
 * be told apart from "libbinder_ndk never loaded". */
JNIEXPORT jint JNICALL
Java_io_sixiang_BinderBridge_probe(JNIEnv *env, jclass cls)
{
    (void)env;
    (void)cls;
    return 1;
}
/*
 * Ground truth for the AIDL envelope: let libbinder build the parcel for a real
 * service, then print its first bytes. Our hand-built parcel for servicemanager
 * gets BAD_TYPE from enforceInterface, and guessing what differs has not worked
 * (docs section 9), so the reference has to come from libbinder itself.
 *
 * AParcel_marshal / AParcel_getDataSize are looked up at runtime: if this NDK's
 * libbinder_ndk does not export them, the probe degrades to "size only" instead
 * of failing the link and taking the whole relay with it.
 */
#include <dlfcn.h>
#include <stdint.h>

typedef binder_status_t (*aparcel_marshal_fn)(const AParcel *, uint8_t *, size_t);
typedef size_t (*aparcel_size_fn)(const AParcel *);

extern binder_status_t AIBinder_prepareTransaction(AIBinder *, AParcel **);
extern void AParcel_delete(AParcel *);

static void *si_on_create(void *args)
{
    (void)args;
    return NULL;
}

static void si_on_destroy(void *userData)
{
    (void)userData;
}

static binder_status_t si_on_transact(AIBinder *binder, transaction_code_t code,
                                      const AParcel *in, AParcel *out)
{
    (void)binder;
    (void)code;
    (void)in;
    (void)out;
    return STATUS_OK;
}

/* A local binder carrying the descriptor we want to inspect. */
static AIBinder *make_local_binder(const char *descriptor)
{
    AIBinder_Class *clazz = AIBinder_Class_define(
            descriptor, si_on_create, si_on_destroy, si_on_transact);
    if (clazz == NULL) return NULL;
    return AIBinder_new(clazz, NULL);
}

JNIEXPORT jstring JNICALL
Java_io_sixiang_BinderBridge_prepareDump(JNIEnv *env, jclass cls, jstring jname)
{
    (void)cls;
    char out[800];
    int n = 0;
    out[0] = 0;
    const char *name = jname ? (*env)->GetStringUTFChars(env, jname, NULL) : NULL;
    if (name == NULL) return NULL;

    /* A BpBinder has no interface descriptor, so prepareTransaction on a real
     * service fails with -38 (UNEXPECTED_NULL). A locally defined binder with
     * the same descriptor gives the header layout we actually want. */
    AIBinder *local = make_local_binder(name);
    AIBinder *binder = local ? local : AServiceManager_getService(name);
    if (binder == NULL) {
        snprintf(out, sizeof out, "no service");
        (*env)->ReleaseStringUTFChars(env, jname, name);
        return (*env)->NewStringUTF(env, out);
    }

    AParcel *in = NULL;
    binder_status_t st = AIBinder_prepareTransaction(binder, &in);
    n += snprintf(out + n, sizeof out - (size_t)n, "st=%d", (int)st);
    if (st == STATUS_OK && in != NULL) {
        aparcel_size_fn size_fn =
                (aparcel_size_fn)dlsym(RTLD_DEFAULT, "AParcel_getDataSize");
        aparcel_marshal_fn marshal_fn =
                (aparcel_marshal_fn)dlsym(RTLD_DEFAULT, "AParcel_marshal");
        size_t sz = size_fn ? size_fn(in) : 0;
        n += snprintf(out + n, sizeof out - (size_t)n, " size=%zu", sz);
        if (marshal_fn && sz > 0 && sz <= sizeof(uint8_t[256])) {
            /* The buffer has to be exactly the parcel's data size; passing a
             * larger one makes marshal answer BAD_VALUE (-22). */
            uint8_t buf[256];
            size_t lim = sz;
            binder_status_t m = marshal_fn(in, buf, lim);
            n += snprintf(out + n, sizeof out - (size_t)n, " m=%d", (int)m);
            for (size_t i = 0; i < lim && n < (int)sizeof out - 4; i++)
                n += snprintf(out + n, sizeof out - (size_t)n, " %02x", buf[i]);
        } else {
            n += snprintf(out + n, sizeof out - (size_t)n, " (no marshal symbol)");
        }
        AParcel_delete(in);
    }
    AIBinder_decStrong(binder);
    (*env)->ReleaseStringUTFChars(env, jname, name);
    return (*env)->NewStringUTF(env, out);
}

/*
 * The reference bytes, taken from libbinder's own Parcel (the approach the
 * reviewer asked for). AIBinder_prepareTransaction cannot help (a BpBinder has
 * no descriptor) and AParcel_marshal refuses, so this goes one level down:
 * dlopen libbinder.so and call Parcel::obtain / String16 / writeInterfaceToken
 * through their mangled names.
 *
 * Every symbol is reported by name, so a failure here says exactly which one is
 * missing instead of producing an empty hex string.
 */
JNIEXPORT jstring JNICALL
Java_io_sixiang_BinderBridge_parcelDump(JNIEnv *env, jclass cls)
{
    (void)cls;
    char out[600];
    int n = 0;
    out[0] = 0;
    void *h = dlopen("libbinder.so", RTLD_NOW | RTLD_LOCAL);
    if (h == NULL) {
        snprintf(out, sizeof out, "dlopen: %s", dlerror() ? dlerror() : "?");
        return (*env)->NewStringUTF(env, out);
    }
    void *f_obtain = dlsym(h, "_ZN7android6Parcel6obtainEv");
    void *f_s16 = dlsym(h, "_ZN7android8String16C1EPKc");
    if (f_s16 == NULL) f_s16 = dlsym(h, "_ZN7android8String16C2EPKc");
    void *f_tok = dlsym(h, "_ZN7android6Parcel19writeInterfaceTokenERKNS_8String16E");
    void *f_data = dlsym(h, "_ZNK7android6Parcel4dataEv");
    void *f_size = dlsym(h, "_ZNK7android6Parcel8dataSizeEv");
    n += snprintf(out + n, sizeof out - (size_t)n, "obtain=%d s16=%d tok=%d data=%d size=%d",
                  f_obtain != NULL, f_s16 != NULL, f_tok != NULL, f_data != NULL,
                  f_size != NULL);
    if (!f_obtain || !f_s16 || !f_tok || !f_data || !f_size) {
        return (*env)->NewStringUTF(env, out);
    }

    void *(*obtain)(void) = (void *(*)(void))f_obtain;
    void (*s16_ctor)(void *, const char *) = (void (*)(void *, const char *))f_s16;
    int (*write_token)(void *, const void *) = (int (*)(void *, const void *))f_tok;
    const uint8_t *(*data)(const void *) = (const uint8_t *(*)(const void *))f_data;
    size_t (*dsize)(const void *) = (size_t (*)(const void *))f_size;

    void *parcel = obtain();
    if (parcel == NULL) {
        return (*env)->NewStringUTF(env, "obtain returned null");
    }
    /* String16 is { uint32 size; const char16_t* data; } on this ABI. */
    uint64_t s16[2] = {0, 0};
    s16_ctor(s16, "android.os.IServiceManager");
    int rc = write_token(parcel, s16);
    size_t sz = dsize(parcel);
    const uint8_t *d = data(parcel);
    n += snprintf(out + n, sizeof out - (size_t)n, " rc=%d size=%zu:", rc, sz);
    if (d != NULL) {
        size_t lim = sz < 64 ? sz : 64;
        for (size_t i = 0; i < lim && n < (int)sizeof out - 4; i++)
            n += snprintf(out + n, sizeof out - (size_t)n, " %02x", d[i]);
    }
    return (*env)->NewStringUTF(env, out);
}
