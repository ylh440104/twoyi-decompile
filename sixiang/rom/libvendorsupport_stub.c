/*
 * libvendorsupport.so -- the guest's patch library for the API 37 `init`.
 *
 * init needs libraries/symbols an API 33 device does not have (libvendorsupport
 * itself, plus API 37 libbase / libprocessgroup entry points). This library is
 * already in init's DT_NEEDED chain, so symbols defined here resolve for init.
 *
 * IMPORTANT: each function is given its *mangled* name with
 * `__asm__("...")` on the definition. An earlier version used `.set` aliases,
 * which only produced absolute aliases that were not exported -- the linker
 * kept reporting "cannot locate symbol" although the name was in the file.
 *
 * Build on device (C only, no libc++ needed):
 *   gcc -O2 -fPIC -shared -nostdlib -o libvendorsupport.so libvendorsupport_stub.c
 *   nm -D --defined-only libvendorsupport.so | grep ' T '
 */
#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define EXPORT(name) __asm__(name)

/* Ring of the last shim calls. When init dies, dumping this names the stub that
 * ran right before the fault -- cheaper than guessing which of them is wrong. */
static const char *si_last[8];
static volatile int si_last_i;

static int g_selftest;
static unsigned long g_selftest_pc;

__attribute__((noinline)) static void si_break_here(void)
{
    g_selftest_pc = (unsigned long)(void *)&&here;
here:
    *(volatile int *)0 = 1;
}

static void *si_sret(void);
static unsigned long si_last_sret[8];
static unsigned long si_last_lr[8];

static int si_app_hex(unsigned long v, char *out);

static void si_t(const char *n, void *lr)
{
    int i = si_last_i++ & 7;
    si_last[i] = n;
    si_last_sret[i] = (unsigned long)si_sret();
    si_last_lr[i] = (unsigned long)lr;
}

/* Grab the *incoming* argument registers before anything else can clobber them.
 * The empty asm template keeps x0..x3 live, so the values read here are exactly
 * what the caller passed. */
static unsigned long si_args[4];

static void si_capture_args(void)
{
    register unsigned long a0 __asm__("x0");
    register unsigned long a1 __asm__("x1");
    register unsigned long a2 __asm__("x2");
    register unsigned long a3 __asm__("x3");
    __asm__ volatile("" : "=r"(a0), "=r"(a1), "=r"(a2), "=r"(a3));
    si_args[0] = a0;
    si_args[1] = a1;
    si_args[2] = a2;
    si_args[3] = a3;
}

/* Build a long-mode libc++ string in *sret. Declared here because several
 * shims above its definition need it; the definition documents the layout. */
/* AArch64 AAPCS: a function returning a non-trivial object receives the
 * indirect result address in **x8**, and its arguments still start in x0. The
 * shims below were written as if sret were x0 and arguments started in x1,
 * which shifted every string-returning call by one register -- that is what
 * handed a tagged heap pointer to Trim<std::string const&>, which then read
 * past its page and faulted. */
static void *si_sret(void)
{
    void *p;
    __asm__ volatile("mov %0, x8" : "=r"(p));
    return p;
}

static void si_make_string(void *sret, const char *src, unsigned long len);

/* ---------------------------------------------------------------- libbase -- */

/* android::base::Join(vector<string> const&, char|const char*) -> std::string.
 * A valid empty libc++ string is all zeros (long mode, size 0, even cap). */
#define JOIN_NAME(SEP)                                                        \
    "_ZN7android4base4JoinIRKNSt3__16vectorINS2_12basic_stringIcNS2_11"      \
    "char_traitsIcEENS2_9allocatorIcEEEENS7_IS9_EEEE" SEP "EES9_OT_T0_"

void si_join_char(const void *vec, long sep)
    EXPORT(JOIN_NAME("c"));
void si_join_char(const void *vec, long sep)
{
    si_t("join_char", __builtin_return_address(0));
    /* x8 is caller-saved: calling si_sret() could already have clobbered it.
     * Read it inline as the very first statement instead. */
    void *sret;
    __asm__ volatile("mov %0, x8" : "=r"(sret));
    (void)vec;
    (void)sep;
    si_make_string(sret, "", 0);
}

void si_join_str(const void *vec, const char *sep)
    EXPORT("_ZN7android4base4JoinIRNSt3__16vectorINS2_12basic_stringIcNS2_11char_traitsIcEENS2_9allocatorIcEEEENS7_IS9_EEEEPKcEES9_OT_T0_");
void si_join_str(const void *vec, const char *sep)
{
    si_t("join_str", __builtin_return_address(0));
    /* x8 is caller-saved: calling si_sret() could already have clobbered it.
     * Read it inline as the very first statement instead. */
    void *sret;
    __asm__ volatile("mov %0, x8" : "=r"(sret));
    (void)vec;
    (void)sep;
    si_make_string(sret, "", 0);
}

/* android::base::WriteStringToFd(string_view, borrowed_fd) -> bool. Real. */
void si_write_string_to_fd(const void *ptr, unsigned long size, int fd)
    EXPORT("_ZN7android4base15WriteStringToFdENSt3__117basic_string_viewIcNS1_11char_traitsIcEEEENS0_11borrowed_fdE");
void si_write_string_to_fd(const void *ptr, unsigned long size, int fd)
{
    const char *p = (const char *)ptr;
    unsigned long off = 0;
    while (off < size) {
        ssize_t w = write(fd, p + off, size - off);
        if (w <= 0) return;
        off += (unsigned long)w;
    }
}

/* android::base::MakeResultErrorWithCode(string&&, Errno) -> Result<T>.
 * Probe: zeroed Result; init only builds it on an error path. */
void si_result_error(void *msg, int errno_value)
    EXPORT("_ZN7android4base23MakeResultErrorWithCodeEONSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEENS0_5ErrnoE");
void si_result_error(void *msg, int errno_value)
{
    /* x8 is caller-saved: calling si_sret() could already have clobbered it.
     * Read it inline as the very first statement instead. */
    void *sret;
    __asm__ volatile("mov %0, x8" : "=r"(sret));
    (void)msg;
    (void)errno_value;
    unsigned char *p = (unsigned char *)sret;
    for (int i = 0; i < 32; i++) p[i] = 0;
}

/* ------------------------------------------------------------------ fmt --- */

/* fmt::v12::vformat(string_view, format_args) -> std::string. No libc++
 * dependency: a long-mode string around a malloc'd copy of the format text. */
void si_fmt_vformat(const char *fmt, unsigned long len, ...)
    EXPORT("_ZN3fmt3v127vformatENS0_17basic_string_viewIcEENS0_17basic_format_argsINS0_7contextEEE");
void si_fmt_vformat(const char *fmt, unsigned long len, ...)
{
    si_t("fmt", __builtin_return_address(0));
    /* x8 is caller-saved: calling si_sret() could already have clobbered it.
     * Read it inline as the very first statement instead. */
    void *sret;
    __asm__ volatile("mov %0, x8" : "=r"(sret));
    char **data = (char **)sret;
    unsigned long *size = (unsigned long *)((char *)sret + 8);
    unsigned long *cap = (unsigned long *)((char *)sret + 16);
    char *buf = (char *)malloc(len + 2);
    si_t(buf == NULL ? "mk_null" : "mk_ok", __builtin_return_address(0));
    if (buf == NULL) {
        *data = NULL;
        *size = 0;
        *cap = 0;
        return;
    }
    for (unsigned long i = 0; i < len; i++) buf[i] = fmt[i];
    buf[len] = 0;
    *data = buf;
    *size = len;
    *cap = (len + 1) | 1UL;
}

/* -------------------------------------------------------- libprocessgroup -- */

/* No cgroup hierarchy in the container: group ids are plain pids. */
int si_kill_pg_once(unsigned int uid, int initial_pid, int sig)
    EXPORT("_Z20killProcessGroupOncejii");
int si_kill_pg_once(unsigned int uid, int initial_pid, int sig)
{
    (void)uid;
    if (initial_pid <= 0) return -1;
    return kill(-initial_pid, sig);
}

int si_kill_pg(unsigned int uid, int initial_pid, int sig)
    EXPORT("_Z16killProcessGroupjii");
int si_kill_pg(unsigned int uid, int initial_pid, int sig)
{
    (void)uid;
    if (initial_pid <= 0) return -1;
    return kill(-initial_pid, sig);
}

int si_cgroups_available(void)
    EXPORT("_Z16CgroupsAvailablev");
int si_cgroups_available(void)
{
    return 0;
}

int si_cgroup_get_path(const void *name, void *path)
    EXPORT("_Z23CgroupGetControllerPathRKNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEEPS5_");
int si_cgroup_get_path(const void *name, void *path)
{
    (void)name;
    (void)path;
    return 0;
}

int si_cgroup_get_from_path(const void *name, void *path)
    EXPORT("_Z27CgroupGetControllerFromPathRKNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEEPS5_");
int si_cgroup_get_from_path(const void *name, void *path)
{
    (void)name;
    (void)path;
    return 0;
}

void si_remove_empty_pgs(void)
    EXPORT("_Z27removeAllEmptyProcessGroupsv");
void si_remove_empty_pgs(void)
{
}

/* No cgroup files in the container: setting swappiness is a no-op. */
void si_set_pg_swappiness(unsigned int uid, int pid, int value)
    EXPORT("_Z25setProcessGroupSwappinessjii");
void si_set_pg_swappiness(unsigned int uid, int pid, int value)
{
    (void)uid;
    (void)pid;
    (void)value;
}

void si_set_pg_soft(unsigned int uid, int pid, long limit)
    EXPORT("_Z24setProcessGroupSoftLimitjil");
void si_set_pg_soft(unsigned int uid, int pid, long limit)
{
    (void)uid;
    (void)pid;
    (void)limit;
}

void si_set_pg_hard(unsigned int uid, int pid, long limit)
    EXPORT("_Z24setProcessGroupHardLimitjil");
void si_set_pg_hard(unsigned int uid, int pid, long limit)
{
    (void)uid;
    (void)pid;
    (void)limit;
}

void si_set_pg_limit(unsigned int uid, int pid, long limit)
    EXPORT("_Z20setProcessGroupLimitjil");
void si_set_pg_limit(unsigned int uid, int pid, long limit)
{
    (void)uid;
    (void)pid;
    (void)limit;
}

/* No task profiles in the container: report "not applied". */
int si_set_task_profiles(int pid, const void *profiles, int use_default)
    EXPORT("_Z15SetTaskProfilesiRKNSt3__16vectorINS_12basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEENS4_IS6_EEEEb");
int si_set_task_profiles(int pid, const void *profiles, int use_default)
{
    (void)pid;
    (void)profiles;
    (void)use_default;
    return 0;
}

int si_set_proc_profiles(int uid, int pid, const void *profiles)
    EXPORT("_Z18SetProcessProfilesjiRKNSt3__16vectorINS_12basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEENS4_IS6_EEEE");
int si_set_proc_profiles(int uid, int pid, const void *profiles)
{
    (void)uid;
    (void)pid;
    (void)profiles;
    return 0;
}

/* No cgroup: the "group id" is just the pid. */
int si_create_pg(unsigned int uid, int pid, int lead)
    EXPORT("_Z18createProcessGroupjib");
int si_create_pg(unsigned int uid, int pid, int lead)
{
    (void)uid;
    (void)lead;
    return pid > 0 ? pid : -1;
}

int si_set_proc_profiles_il(int uid, int pid, const void *list)
    EXPORT("_Z18SetProcessProfilesjiSt16initializer_listINSt3__117basic_string_viewIcNS0_11char_traitsIcEEEEE");
int si_set_proc_profiles_il(int uid, int pid, const void *list)
{
    (void)uid;
    (void)pid;
    (void)list;
    return 0;
}

/* Not an FBE device inside the container. */
int si_is_fbe_enabled(void)
    EXPORT("_Z12IsFbeEnabledv");
int si_is_fbe_enabled(void)
{
    return 0;
}

/* android::base::Basename(string_view) -> std::string. Real: the part after the
 * last slash, built as a long-mode libc++ string (no libc++ dependency). */
void si_basename(const char *p, unsigned long n)
    EXPORT("_ZN7android4base8BasenameENSt3__117basic_string_viewIcNS1_11char_traitsIcEEEE");
void si_basename(const char *p, unsigned long n)
{
    si_t("basename", __builtin_return_address(0));
    /* x8 is caller-saved: calling si_sret() could already have clobbered it.
     * Read it inline as the very first statement instead. */
    void *sret;
    __asm__ volatile("mov %0, x8" : "=r"(sret));
    char **data = (char **)sret;
    unsigned long *size = (unsigned long *)((char *)sret + 8);
    unsigned long *cap = (unsigned long *)((char *)sret + 16);
    unsigned long i = n;
    while (i > 0 && p[i - 1] != '/') i--;
    unsigned long len = n - i;
    char *buf = (char *)malloc(len + 2);
    if (buf == NULL) {
        *data = NULL;
        *size = 0;
        *cap = 0;
        return;
    }
    for (unsigned long k = 0; k < len; k++) buf[k] = p[i + k];
    buf[len] = 0;
    *data = buf;
    *size = len;
    *cap = (len + 1) | 1UL;
}

const char si_vendorsupport_stub[] = "sixiang-libvendorsupport-stub";

/* android::base::Dirname(string_view) -> std::string. Real: everything before
 * the last slash ("." when there is none). */
void si_dirname(const char *p, unsigned long n)
    EXPORT("_ZN7android4base7DirnameENSt3__117basic_string_viewIcNS1_11char_traitsIcEEEE");
void si_dirname(const char *p, unsigned long n)
{
    si_t("dirname", __builtin_return_address(0));
    /* x8 is caller-saved: calling si_sret() could already have clobbered it.
     * Read it inline as the very first statement instead. */
    void *sret;
    __asm__ volatile("mov %0, x8" : "=r"(sret));
    char **data = (char **)sret;
    unsigned long *size = (unsigned long *)((char *)sret + 8);
    unsigned long *cap = (unsigned long *)((char *)sret + 16);
    unsigned long i = n;
    while (i > 0 && p[i - 1] != '/') i--;
    unsigned long len = i > 0 ? i - 1 : 0;
    const char *src = (len == 0) ? "." : p;
    if (len == 0) len = 1;
    char *buf = (char *)malloc(len + 2);
    if (buf == NULL) {
        *data = NULL;
        *size = 0;
        *cap = 0;
        return;
    }
    for (unsigned long k = 0; k < len; k++) buf[k] = src[k];
    buf[len] = 0;
    *data = buf;
    *size = len;
    *cap = (len + 1) | 1UL;
}

/* libvendorsupport's own entry points: no vendor data in the container. */
int AVendorSupport_getVendorApiLevelOf(const char *name)
{
    (void)name;
    return 0;
}

int AVendorSupport_getVendorApiLevel(void)
{
    return 0;
}

/* libdm: no device-mapper in the container. */
int si_dm_get_name_uuid(unsigned long dev, void *name, void *uuid)
    EXPORT("_ZN7android2dm12DeviceMapper20GetDeviceNameAndUuidEmPNSt3__112basic_stringIcNS2_11char_traitsIcEENS2_9allocatorIcEEEES9_");
int si_dm_get_name_uuid(unsigned long dev, void *name, void *uuid)
{
    (void)dev;
    (void)name;
    (void)uuid;
    return 0;
}

/* ------------------------------------------------- last 8 for init ------ */
/* These are everything `init` still left undefined against the staged
 * closure. Unlike the earlier probe stubs, the ones that matter are real. */

static void si_make_string(void *sret, const char *src, unsigned long len)
{
    /* Determinism guard: a caller that hands us a bogus {src,len} pair (the
     * measured vector<string> element had data==0x39) used to copy megabytes of
     * whatever followed, so the same run could parse or fail at random. Clamp
     * anything implausible to the empty string instead. */
    if (src == NULL || len > 0x4000UL) {
        si_t("make_string_clamped", 0);
        src = "";
        len = 0;
    }
    /* The disassembly of init shows it passes a vector<string> element as the
     * argument and expects the result in x8; measured objects had data==0x39,
     * i.e. they were written to by something that is not a return slot. Refuse
     * to write far outside our own stack, so a bogus sret cannot corrupt guest
     * data again. */
    char here;
    long delta = (long)((char *)sret - &here);
    if (delta > 32L * 1024 * 1024 || delta < -32L * 1024 * 1024) {
        si_t("sret_skip", 0);
        return;
    }
    si_t("make_string", __builtin_return_address(0));
    char **data = (char **)sret;
    unsigned long *size = (unsigned long *)((char *)sret + 8);
    unsigned long *cap = (unsigned long *)((char *)sret + 16);
    char *buf = (char *)malloc(len + 2);
    if (buf == NULL) {
        *data = NULL;
        *size = 0;
        *cap = 0;
        return;
    }
    for (unsigned long k = 0; k < len; k++) buf[k] = src[k];
    buf[len] = 0;
    *data = buf;
    *size = len;
    *cap = (len + 1) | 1UL;
}

static int si_is_trim(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' ||
           c == '\v';
}

/* android::base::Trim(string_view) -> std::string. Real. */
void si_trim_sv(const char *p, unsigned long n)
    EXPORT("_ZN7android4base4TrimINSt3__117basic_string_viewIcNS2_11char_traitsIcEEEEEENS2_12basic_stringIcS5_NS2_9allocatorIcEEEEOT_");
void si_trim_sv(const char *p, unsigned long n)
{
    /* x8 is caller-saved: calling si_sret() could already have clobbered it.
     * Read it inline as the very first statement instead. */
    void *sret;
    __asm__ volatile("mov %0, x8" : "=r"(sret));
    si_capture_args();
    si_t("trim_sv", __builtin_return_address(0));
    /* Measured from the entry registers of the crashing call: x0 = data, x1 = size.
     * The view is passed by value here, not by reference, so do not dereference
     * x0 -- doing that read the first 8 bytes of the text as a pointer (0x39 for
     * a string starting with '9') and the copy then faulted. */
    if (p == NULL) n = 0;
    unsigned long b = 0;
    unsigned long e = n;
    while (b < e && si_is_trim(p[b])) b++;
    while (e > b && si_is_trim(p[e - 1])) e--;
    si_make_string(sret, p + b, e - b);
}

/* android::base::Trim(std::string const&) -> std::string. Real. */
void si_trim_str(const void *str)
    EXPORT("_ZN7android4base4TrimIRKNSt3__112basic_stringIcNS2_11char_traitsIcEENS2_9allocatorIcEEEEEES8_OT_");
void si_trim_str(const void *str)
{
    si_capture_args();
    si_t("trim_str", __builtin_return_address(0));
    /* Dump the first 24 object bytes of the first few calls, so the libc++ short
     * vs long layout is read off real data instead of guessed. */
    static int dumped;
    if (dumped < 24) {
        dumped++;
        char b[120];
        int o = 0;
        const unsigned char *q = (const unsigned char *)str;
        for (int i = 0; i < 24; i++) {
            o += si_app_hex(q[i], b + o);
            b[o++] = ' ';
        }
        b[o++] = '\n';
        int fd = open("/tmp/si-strings.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd >= 0) {
            write(fd, b, (unsigned long)o);
            close(fd);
        }
    }
    /* x8 is caller-saved: calling si_sret() could already have clobbered it.
     * Read it inline as the very first statement instead. */
    void *sret;
    __asm__ volatile("mov %0, x8" : "=r"(sret));
    const char *p = *(const char *const *)str;
    unsigned long n = *(const unsigned long *)((const char *)str + 8);
    if (p == NULL) n = 0;
    /* libc++ stores short strings inline: the object's first bytes are the text,
     * so reading a pointer at +0 and a size at +8 gives nonsense (with "9..." the
     * "pointer" is 0x39 and the "size" is huge, which then faults). A long-mode
     * string always holds an 8-aligned pointer and a plausible size, so use that
     * to tell them apart and decode the short form (size<<1 stored at byte 0). */
    if ((((unsigned long)p) & 7UL) != 0 || n > 0x1000UL || ((unsigned long)p) < 0x1000UL) {
        unsigned char sz = *(const unsigned char *)str;
        n = (unsigned long)(sz >> 1);
        p = (const char *)str + 1;
        if (n > 22) n = 22;
    }
    unsigned long b = 0;
    unsigned long e = n;
    while (b < e && si_is_trim(p[b])) b++;
    while (e > b && si_is_trim(p[e - 1])) e--;
    si_make_string(sret, p + b, e - b);
}

/* android::base::Join(std::set<std::string>&, char const*) -> std::string.
 * Diagnostics only; an empty (valid) string is safe. */
void si_join_set(const void *set, const void *sep)
    EXPORT("_ZN7android4base4JoinIRNSt3__13setINS2_12basic_stringIcNS2_11char_traitsIcEENS2_9allocatorIcEEEENS2_4lessIS9_EENS7_IS9_EEEEPKcEES9_OT_T0_");
void si_join_set(const void *set, const void *sep)
{
    si_t("join_set", __builtin_return_address(0));
    /* x8 is caller-saved: calling si_sret() could already have clobbered it.
     * Read it inline as the very first statement instead. */
    void *sret;
    __asm__ volatile("mov %0, x8" : "=r"(sret));
    (void)set;
    (void)sep;
    si_make_string(sret, "", 0);
}

/* android::base::WriteFullyAtOffset(borrowed_fd, void const*, size_t, off64_t)
 * -> bool. Real pwrite loop. */
int si_write_at(const int fd, const void *buf, unsigned long len, long long off)
    EXPORT("_ZN7android4base18WriteFullyAtOffsetENS0_11borrowed_fdEPKvml");
int si_write_at(const int fd, const void *buf, unsigned long len, long long off)
{
    si_t("write_at", __builtin_return_address(0));
    const char *p = (const char *)buf;
    unsigned long done = 0;
    while (done < len) {
        ssize_t w = pwrite(fd, p + done, len - done, (long)off + (long)done);
        if (w < 0) return 0;
        if (w == 0) return 0;
        done += (unsigned long)w;
    }
    return 1;
}

/* fs_mgr: the guest has no dynamic partitions; "super" is the AOSP default. */
const char *si_super_name(void)
    EXPORT("_Z31fs_mgr_get_super_partition_namev");
const char *si_super_name(void)
{
    return "super";
}

/* backtrace: nothing to unwind into (no libbacktrace in the closure). */
int si_backtrace(void **buf, int size)
    EXPORT("_Z9backtracePPvi");
int si_backtrace(void **buf, int size)
{
    (void)buf;
    (void)size;
    return 0;
}

/* libc gcov hooks: init is built with coverage instrumentation, but there is
 * no gcov runtime here -- dumping is a no-op. */
void si_gcov_dump(void) EXPORT("__gcov_dump");
void si_gcov_dump(void)
{
}

void si_gcov_flush(void) EXPORT("__gcov_flush");
void si_gcov_flush(void)
{
}

/* ------------------------------------------------------- crash reporter --- */
/* init's own log goes to /dev/kmsg, which this sandbox cannot open, so when it
 * dies we need the faulting address. Signal handling here must use the *kernel*
 * ABI: this library is compiled against musl headers but runs inside a bionic
 * process, and musl's `struct sigaction` layout differs from bionic's -- passing
 * it to bionic's sigaction() installed nothing, which is why the first crash
 * reporter never printed a line. A raw rt_sigaction syscall has no ambiguity. */
#if defined(__aarch64__)
struct k_sigcontext {
    unsigned long fault_address;
    unsigned long regs[31];
    unsigned long sp;
    unsigned long pc;
    unsigned long pstate;
};

struct k_ucontext {
    unsigned long uc_flags;
    void *uc_link;
    unsigned long uc_stack[3];
    unsigned long uc_sigmask;
    unsigned char pad[128];          /* calibrated: uc_mcontext sits at 176, not 168 */
    struct k_sigcontext uc_mcontext;
};

struct k_sigaction {
    void *handler;
    unsigned long flags;
    void *restorer;
    unsigned long mask;
};

static long si_rt_sigaction(int sig, const struct k_sigaction *act)
{
    register long x8 __asm__("x8");
    register long x0 __asm__("x0");
    register long x1 __asm__("x1");
    register long x2 __asm__("x2");
    register long x3 __asm__("x3");
    x8 = 134;                                        /* __NR_rt_sigaction */
    x0 = sig;
    x1 = (long)act;
    x2 = 0;
    x3 = 8;                                          /* sizeof(sigset_t) */
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x1), "r"(x2), "r"(x3), "r"(x8) : "memory");
    return x0;
}

static int si_app_hex(unsigned long v, char *out)
{
    static const char dig[] = "0123456789abcdef";
    char tmp[16];
    int n = 0;
    int o = 0;
    if (v == 0) {
        out[o++] = '0';
        return o;
    }
    while (v != 0) {
        tmp[n++] = dig[v & 0xf];
        v >>= 4;
    }
    while (n > 0) out[o++] = tmp[--n];
    return o;
}

static void si_report(int sig, void *pc, void *lr, void *sp)
{
    char b[256];
    int o = 0;
    const char *p = "si-crash: sig=";
    while (*p) b[o++] = *p++;
    o += si_app_hex((unsigned long)sig, b + o);
    p = " pc=";
    while (*p) b[o++] = *p++;
    o += si_app_hex((unsigned long)pc, b + o);
    p = " lr=";
    while (*p) b[o++] = *p++;
    o += si_app_hex((unsigned long)lr, b + o);
    p = " sp=";
    while (*p) b[o++] = *p++;
    o += si_app_hex((unsigned long)sp, b + o);
    b[o++] = '\n';
    write(2, b, (unsigned long)o);
    /* init redirects stdio to /dev/null in its second stage, so stderr is gone
     * by the time anything crashes; the file is what actually survives. */
    int fd = open("/tmp/si-crash.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd >= 0) {
        write(fd, b, (unsigned long)o);
        close(fd);
    }
}

struct k_stack {
    void *ss_sp;
    int ss_flags;
    unsigned long ss_size;
};

static long si_sigaltstack(const struct k_stack *ss)
{
    register long x8 __asm__("x8");
    register long x0 __asm__("x0");
    register long x1 __asm__("x1");
    x8 = 132;                                        /* __NR_sigaltstack */
    x0 = (long)ss;
    x1 = 0;
    __asm__ volatile("svc #0" : "+r"(x0) : "r"(x1), "r"(x8) : "memory");
    return x0;
}

/* The crash we are chasing may be a stack overflow, in which case the kernel
 * cannot even build a signal frame on the faulting stack and the handler gets a
 * bogus ucontext. A dedicated signal stack removes that failure mode. */
static void si_altstack(void)
{
    static unsigned char alt[64 * 1024] __attribute__((aligned(16)));
    struct k_stack ss;
    ss.ss_sp = alt;
    ss.ss_flags = 0;
    ss.ss_size = sizeof alt;
    si_sigaltstack(&ss);
}

static void si_dump_maps(void)
{
    int in = open("/proc/self/maps", O_RDONLY);
    if (in < 0) return;
    int out = open("/tmp/si-maps.log", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out < 0) {
        close(in);
        return;
    }
    char buf[4096];
    long n;
    while ((n = read(in, buf, sizeof buf)) > 0) {
        long off = 0;
        while (off < n) {
            long w = write(out, buf + off, (unsigned long)(n - off));
            if (w <= 0) break;
            off += w;
        }
    }
    close(out);
    close(in);
}

static void si_handler(int sig, void *info, void *uctx)
{
    (void)info;
    struct k_ucontext *u = (struct k_ucontext *)uctx;
    if (g_selftest) {
        /* Calibration: we know exactly which instruction faulted, so dumping the
         * raw frame tells us where pc/lr/sp really live in the kernel ucontext. */
        char b[1400];
        int o = 0;
        const char *p = "si-selftest: expect=";
        while (*p) b[o++] = *p++;
        o += si_app_hex(g_selftest_pc, b + o);
        p = " words:";
        while (*p) b[o++] = *p++;
        unsigned long *w = (unsigned long *)uctx;
        for (int i = 0; i < 80; i++) {
            b[o++] = ' ';
            o += si_app_hex(w[i], b + o);
        }
        b[o++] = '\n';
        int fd = open("/tmp/si-crash.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd >= 0) {
            write(fd, b, (unsigned long)o);
            close(fd);
        }
        _exit(95);
    }
    si_report(sig, (void *)u->uc_mcontext.pc, (void *)u->uc_mcontext.regs[30],
              (void *)u->uc_mcontext.sp);
    {
        char b[160];
        int o = 0;
        const char *p = "si-crash: fault=";
        while (*p) b[o++] = *p++;
        o += si_app_hex(u->uc_mcontext.fault_address, b + o);
        p = " x0=";
        while (*p) b[o++] = *p++;
        o += si_app_hex(u->uc_mcontext.regs[0], b + o);
        p = " x1=";
        while (*p) b[o++] = *p++;
        o += si_app_hex(u->uc_mcontext.regs[1], b + o);
        b[o++] = '\n';
        int fd = open("/tmp/si-crash.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd >= 0) {
            write(fd, b, (unsigned long)o);
            close(fd);
        }
    }
    si_dump_maps();
    {
        char b[200];
        int o = 0;
        const char *p = "si-last:";
        while (*p) b[o++] = *p++;
        for (int i = 0; i < 8; i++) {
            int k = (si_last_i + i) & 7;
            const char *n = si_last[k];
            if (n == NULL) continue;
            b[o++] = ' ';
            while (*n != 0 && o < 150) b[o++] = *n++;
            b[o++] = '@';
            o += si_app_hex(si_last_sret[k], b + o);
            b[o++] = '/';
            o += si_app_hex(si_last_lr[k], b + o);
        }
        b[o++] = '\n';
        {
            const char *q = "si-args: ";
            while (*q) b[o++] = *q++;
            for (int i = 0; i < 4; i++) {
                o += si_app_hex(si_args[i], b + o);
                b[o++] = ' ';
            }
            b[o - 1] = '\n';
        }
        int fd = open("/tmp/si-crash.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd >= 0) {
            write(fd, b, (unsigned long)o);
            close(fd);
        }
    }
    _exit(97);
}

__attribute__((constructor)) static void si_ctor(void)
{
    struct k_sigaction sa;
    sa.handler = (void *)si_handler;
    sa.flags = 4 /* SA_SIGINFO */ | 0x80000000 /* SA_RESETHAND */ |
               0x08000000 /* SA_ONSTACK */;
    sa.restorer = 0;
    sa.mask = 0;
    si_altstack();
    long r1 = si_rt_sigaction(11, &sa);   /* SIGSEGV */
    long r2 = si_rt_sigaction(7, &sa);    /* SIGBUS  */
    long r3 = si_rt_sigaction(4, &sa);    /* SIGILL  */
    long r4 = si_rt_sigaction(6, &sa);    /* SIGABRT */
    {
        char b[128];
        int o = 0;
        const char *p = "si-shim: armed segv=";
        while (*p) b[o++] = *p++;
        o += si_app_hex((unsigned long)r1, b + o);
        p = " bus=";
        while (*p) b[o++] = *p++;
        o += si_app_hex((unsigned long)r2, b + o);
        p = " ill=";
        while (*p) b[o++] = *p++;
        o += si_app_hex((unsigned long)r3, b + o);
        p = " abrt=";
        while (*p) b[o++] = *p++;
        o += si_app_hex((unsigned long)r4, b + o);
        b[o++] = '\n';
        int fd = open("/tmp/si-crash.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd >= 0) {
            write(fd, b, (unsigned long)o);
            close(fd);
        }
    }
    write(2, "si-shim: crash handlers armed\n", 30);
    if (getenv("SI_SELFTEST") != NULL) {
        g_selftest = 1;
        si_break_here();          /* never returns: the handler calibrates */
    }
}

/* init's LOG(FATAL)/CHECK reaches abort() through libbase's PLT, so when this
 * library is preloaded the call lands here first and the caller's address is
 * still in x30 -- that is the instruction inside init worth disassembling. */
void si_abort(void) EXPORT("abort");
void si_abort(void)
{
    unsigned long lr;
    __asm__ volatile("mov %0, x30" : "=r"(lr));
    si_report(0xdead, (void *)lr, (void *)lr, (void *)0);
    _exit(96);
}
#endif
/* Probe: let init get past property_init(). bionic's area init fails here because
 * this sandbox cannot produce a properties_serial it will map. Reporting success
 * keeps the boot going so the next stage becomes measurable; the log line tells
 * us whether this definition is the one the linker actually picked. */
int si_prop_area_init(const char *dir)
    EXPORT("__system_property_area_init");
int si_prop_area_init(const char *dir)
{
    (void)dir;
    int fd = open("/tmp/kmsg", O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd >= 0) {
        const char *m = "<6>sixiang: property area init intercepted\n";
        write(fd, m, 44);
        close(fd);
    }
    return 0;
}