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
        "sixiang-libvendorsupport-stub";/* Probe-only shim: defines the exact mangled symbol the API 37 init wants,
 * so the linker keeps walking and names the NEXT missing thing. The body is a
 * zeroed libc++ string (24 bytes: data/size/cap); it is never meant to be called
 * for real -- this exists to move the probe forward, not to run init. */
#include <string.h>

void si_join_stub(void *sret, const void *vec, char sep)
{
    (void)vec;
    (void)sep;
    memset(sret, 0, 24);
}

__asm__(".globl _ZN7android4base4JoinIRKNSt3__16vectorINS2_12basic_stringIcNS2_11char_traitsIcEENS2_9allocatorIcEEEENS7_IS9_EEEEcEES9_OT_T0_\n"
        ".set _ZN7android4base4JoinIRKNSt3__16vectorINS2_12basic_stringIcNS2_11char_traitsIcEENS2_9allocatorIcEEEENS7_IS9_EEEEcEES9_OT_T0_, si_join_stub\n");

/* Second Join instantiation: separator is `char const*`. Same body. */
__asm__(".globl _ZN7android4base4JoinIRNSt3__16vectorINS2_12basic_stringIcNS2_11char_traitsIcEENS2_9allocatorIcEEEENS7_IS9_EEEEPKcEES9_OT_T0_\n"
        ".set _ZN7android4base4JoinIRNSt3__16vectorINS2_12basic_stringIcNS2_11char_traitsIcEENS2_9allocatorIcEEEENS7_IS9_EEEEPKcEES9_OT_T0_, si_join_stub\n");/* fmt::v12::vformat -- probe stub. Returns a zeroed libc++ string (24 B), same
 * trick as Join: it only lets the linker continue so the next missing symbol
 * gets named. NOT a working formatter. */
void si_fmt_vformat(void *sret, const void *fmt, const void *args)
{
    (void)fmt;
    (void)args;
    unsigned char *p = (unsigned char *)sret;
    for (int i = 0; i < 24; i++) p[i] = 0;
}

__asm__(".globl _ZN3fmt3v127vformatENS0_17basic_string_viewIcEENS0_17basic_format_argsINS0_7contextEEE\n"
        ".set _ZN3fmt3v127vformatENS0_17basic_string_viewIcEENS0_17basic_format_argsINS0_7contextEEE, si_fmt_vformat\n");/* android::base::WriteStringToFd(std::string_view, borrowed_fd) -> bool
 *
 * A real implementation, not a stub: string_view is {ptr,size} (16 bytes, two
 * registers), borrowed_fd is an int. Writing the bytes and reporting success is
 * exactly what libbase does here. */
#include <unistd.h>

int si_write_string_to_fd(const void *ptr, unsigned long size, int fd)
{
    const char *p = (const char *)ptr;
    unsigned long off = 0;
    while (off < size) {
        ssize_t w = write(fd, p + off, size - off);
        if (w <= 0) return 0;
        off += (unsigned long)w;
    }
    return 1;
}

__asm__(".globl _ZN7android4base15WriteStringToFdENSt3__117basic_string_viewIcNS1_11char_traitsIcEEEENS0_11borrowed_fdE\n"
        ".set _ZN7android4base15WriteStringToFdENSt3__117basic_string_viewIcNS1_11char_traitsIcEEEENS0_11borrowed_fdE, si_write_string_to_fd\n");/* libprocessgroup: killProcessGroupOnce(uid, initialPid, signal)
 *
 * Real enough for a container: the process group id equals the initial pid, so
 * signalling the negative pid reaches the group. The uid is only used by the
 * cgroup-based implementation on a real device. */
#include <signal.h>
#include <unistd.h>

int si_kill_pg_once(unsigned int uid, int initial_pid, int sig)
{
    (void)uid;
    if (initial_pid <= 0) return -1;
    return kill(-initial_pid, sig);
}

__asm__(".globl _Z20killProcessGroupOncejii\n"
        ".set _Z20killProcessGroupOncejii, si_kill_pg_once\n");

__asm__(".globl _Z16killProcessGroupjii\n"
        ".set _Z16killProcessGroupjii, si_kill_pg_once\n");

/* The container has no cgroup hierarchy of its own: "not available" is the
 * truthful answer, and it makes init fall back to plain process groups. */
int si_cgroups_available(void)
{
    return 0;
}

__asm__(".globl _Z16CgroupsAvailablev\n"
        ".set _Z16CgroupsAvailablev, si_cgroups_available\n");

/* No cgroup hierarchy in the container: "controller not found" is the honest
 * answer, and init then falls back to the plain process-group path. */
int si_cgroup_get_path(const void *name, void *path)
{
    (void)name;
    (void)path;
    return 0;
}

__asm__(".globl _Z23CgroupGetControllerPathRKNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEEPS5_\n"
        ".set _Z23CgroupGetControllerPathRKNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEEPS5_, si_cgroup_get_path\n");

__asm__(".globl _Z27CgroupGetControllerFromPathRKNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEEPS5_\n"
        ".set _Z27CgroupGetControllerFromPathRKNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEEPS5_, si_cgroup_get_path\n");