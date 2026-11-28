/*
 * libvendorsupport.so -- stub, for the guest init closure.
 *
 * Why: the API 37 `init` in sixiang/rom/bionic-api37.zip lists this library in
 * DT_NEEDED, and no build on this device or in this workspace ships it (it is
 * new in API 37). Without it the linker stops before init's first line, which
 * is what rom/init-probe.sh reports:
 *
 *     round 1: MISSING libvendorsupport.so
 *     VERDICT: stuck on the lib closure, not on a syscall
 *
 * The plan is to compile this as an empty shared object with the NDK, drop it
 * next to init, and let the linker name the first missing symbol. Then add
 * stubs one by one until init gets to its own code, which tells us which
 * vendordata entry points this init actually uses.
 *
 * Build (in CI, where the NDK lives):
 *
 *     $NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang \
 *         -O2 -fPIC -shared -nostdlib \
 *         -o sixiang/rom/out/libvendorsupport.so \
 *         sixiang/rom/libvendorsupport_stub.c
 *
 * `-nostdlib` keeps it dependency-free: a stub that itself needs libc++ would
 * just move the problem.
 *
 * Symbols below are guesses taken from the AOSP header (system/libvendorsupport)
 * and are deliberately weak: if a guess collides with a real implementation the
 * linker prefers that one.
 */

typedef void *VendorDataPtr;

__attribute__((weak, visibility("default"))) void *__vendor_data_base = 0;
__attribute__((weak, visibility("default"))) unsigned long __vendor_data_size = 0;

__attribute__((weak, visibility("default"))) VendorDataPtr
si_vendor_data_lookup(const char *name)
{
    (void)name;
    return 0;
}

__attribute__((weak, visibility("default"))) int
si_vendor_data_exists(const char *name)
{
    (void)name;
    return 0;
}

/* A version marker so the library is not completely empty (some linkers warn
 * about shared objects with no dynamic symbols). */
__attribute__((visibility("default"))) const char si_vendorsupport_stub[] =
        "sixiang-libvendorsupport-stub";