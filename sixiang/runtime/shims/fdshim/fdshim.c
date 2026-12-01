/*
 * Make /proc/<pid>/fd listings stable inside proot.
 *
 * FileDescriptorTable::Create() walks the descriptors of /proc/<pid>/fd and
 * stats every number from 0 up to the highest listed one.  proot's own short
 * lived descriptors appear in that listing and are closed again before the
 * zygote stats them, so the system server child aborts with
 * "Unable to stat N" right after forkSystemServer().
 *
 * While a listing is consumed we remember which numbers it contained and, at
 * the end of the directory stream, pin every gap to /dev/null.  The scan then
 * only meets valid descriptors.
 */
typedef unsigned long ulong;
extern void* dlopen(const char*, int);
extern void* dlsym(void*, const char*);
extern long write(int, const void*, ulong);

struct dirent_compat {
    ulong d_ino;
    long d_off;
    unsigned short d_reclen;
    unsigned char d_type;
    char d_name[256];
};

static long sc6(long n, long a, long b, long c, long d, long e, long f) {
  register long x8 asm("x8") = n;
  register long x0 asm("x0") = a;
  register long x1 asm("x1") = b;
  register long x2 asm("x2") = c;
  register long x3 asm("x3") = d;
  register long x4 asm("x4") = e;
  register long x5 asm("x5") = f;
  asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5) : "memory");
  return x0;
}

#define MAX_FD 4096

static void* (*real_opendir)(const char*);
static void* (*real_readdir)(void*);
static int (*real_closedir)(void*);
static int (*real_dirfd)(void*);
static void* marked[16];
static int marked_fd[16];
static int nmarked;
static unsigned char seen[MAX_FD];
static int max_seen;
static int null_fd = -1;

static void putstr(const char* s) {
  ulong n = 0;
  while (s[n]) n++;
  write(2, s, n);
}

static void putnum(long v) {
  char buf[24];
  int i = 23;
  int neg = v < 0;
  ulong u = neg ? (ulong)(-v) : (ulong)v;
  buf[i--] = 0;
  do {
    buf[i--] = (char)('0' + (u % 10));
    u /= 10;
  } while (u);
  if (neg) buf[i--] = '-';
  write(2, buf + i + 1, (ulong)(23 - (i + 1)));
}

static int ends_with(const char* s, const char* suf) {
  int n = 0, m = 0;
  while (s[n]) n++;
  while (suf[m]) m++;
  if (m > n) return 0;
  for (int i = 0; i < m; i++) {
    if (s[n - m + i] != suf[i]) return 0;
  }
  return 1;
}

static int contains(const char* s, const char* sub) {
  for (int i = 0; s[i]; i++) {
    int j = 0;
    while (sub[j] && s[i + j] == sub[j]) j++;
    if (!sub[j]) return 1;
  }
  return 0;
}

static int is_fd_dir(const char* p) {
  return p && contains(p, "/proc/") && ends_with(p, "/fd");
}

static long to_long(const char* s) {
  long v = 0;
  for (int i = 0; s[i]; i++) {
    if (s[i] < '0' || s[i] > '9') return -1;
    v = v * 10 + (s[i] - '0');
  }
  return v;
}

static void init(void) {
  if (!real_opendir) {
    void* h = dlopen("/system/lib64/libc.so", 6);
    if (h) {
      real_opendir = (void* (*)(const char*))dlsym(h, "opendir");
      real_readdir = (void* (*)(void*))dlsym(h, "readdir");
      real_closedir = (int (*)(void*))dlsym(h, "closedir");
      real_dirfd = (int (*)(void*))dlsym(h, "dirfd");
    }
  }
  if (null_fd < 0) {
    long r = sc6(56, -100, (long)"/dev/null", 0, 0, 0, 0); /* openat */
    if (r >= 0) null_fd = (int)r;
  }
}

/* pin every number below max_seen that the listing did not contain */
static void fill_gaps(void) {
  if (null_fd < 0) return;
  int pinned = 0;
  for (int fd = 3; fd <= max_seen && fd < MAX_FD; fd++) {
    if (seen[fd]) continue;
    if (sc6(24, null_fd, fd, 0, 0, 0, 0) >= 0) pinned++; /* dup3 */
  }
  if (pinned) {
    putstr("FDSHIM pinned ");
    putnum(pinned);
    putstr(" gaps up to ");
    putnum(max_seen);
    putstr("\n");
  }
  for (int i = 0; i < MAX_FD; i++) seen[i] = 0;
  max_seen = 0;
}

static int starts_with(const char* s, const char* pre) {
  for (int i = 0; pre[i]; i++) {
    if (s[i] != pre[i]) return 0;
  }
  return 1;
}

static int fd_link(int fd, char* buf, long size) {
  char path[40];
  const char* pre = "/proc/self/fd/";
  int i = 0;
  while (pre[i]) {
    path[i] = pre[i];
    i++;
  }
  char num[12];
  int k = 0;
  int v = fd;
  if (fd == 0) num[k++] = '0';
  while (v > 0) {
    num[k++] = (char)('0' + (v % 10));
    v /= 10;
  }
  for (int j = k - 1; j >= 0; j--) path[i++] = num[j];
  path[i] = 0;
  return (int)sc6(78, -100, (long)path, (long)buf, size - 1, 0, 0);
}

/* keep sockets/pipes/anon inodes, replace everything else with /dev/null so
 * the number stays stat-able when the zygote validates its descriptor table */
static void pin_entry(int fd) {
  if (fd < 3 || fd >= MAX_FD || fd == null_fd || null_fd < 0) return;
  char buf[256];
  int n = fd_link(fd, buf, sizeof buf);
  if (n > 0) {
    buf[n] = 0;
    if (starts_with(buf, "socket:") || starts_with(buf, "anon_inode:") ||
        starts_with(buf, "pipe:") || starts_with(buf, "/dev/")) {
      return;
    }
  }
  if (sc6(24, null_fd, fd, 0, 0, 0, 0) >= 0) {
    putstr("FDSHIM pin ");
    putnum(fd);
    putstr("\n");
  }
}

void* opendir(const char* path) {
  init();
  if (!real_opendir) return 0;
  void* d = real_opendir(path);
  if (d && is_fd_dir(path)) {
    if (nmarked < 16) {
      marked_fd[nmarked] = real_dirfd ? real_dirfd(d) : -1;
      marked[nmarked++] = d;
      putstr("FDSHIM fd-dir ");
      putstr(path);
      putstr("\n");
    }
  }
  return d;
}

int closedir(void* d) {
  for (int i = 0; i < nmarked; i++) {
    if (marked[i] == d) {
      marked[i] = marked[--nmarked];
      marked_fd[i] = marked_fd[nmarked];
      break;
    }
  }
  return real_closedir ? real_closedir(d) : -1;
}

void* readdir(void* d) {
  init();
  if (!real_readdir) return 0;
  int is_marked = 0;
  for (int i = 0; i < nmarked; i++) {
    if (marked[i] == d) is_marked = 1;
  }
  if (!is_marked) return real_readdir(d);
  for (;;) {
    void* e = real_readdir(d);
    if (!e) {
      fill_gaps();
      return 0;
    }
    struct dirent_compat* de = (struct dirent_compat*)e;
    long fd = to_long(de->d_name);
    if (fd < 0) return e;
    { int self_fd = -1; for (int i2 = 0; i2 < nmarked; i2++) { if (marked[i2] == d) self_fd = marked_fd[i2]; } if (fd == self_fd) continue; }
    if (fd < MAX_FD) {
      seen[fd] = 1;
      if ((int)fd > max_seen) max_seen = (int)fd;
    }
    pin_entry((int)fd);
    return e;
  }
}
/* ---- raw getdents64 path (libcore lists /proc without readdir) ---- */

static long (*real_getdents64)(int, void*, ulong);

static int fd_name(int fd, char* out) {
  char tmp[12];
  int k = 0;
  int v = fd;
  if (fd == 0) tmp[k++] = '0';
  while (v > 0) {
    tmp[k++] = (char)('0' + (v % 10));
    v /= 10;
  }
  for (int i = 0; i < k; i++) out[i] = tmp[k - 1 - i];
  out[k] = 0;
  return k;
}

static int fd_is_fd_dir(int fd) {
  char path[40];
  const char* pre = "/proc/self/fd/";
  int i = 0;
  while (pre[i]) {
    path[i] = pre[i];
    i++;
  }
  i += fd_name(fd, path + i);
  char buf[256];
  long r = sc6(78, -100, (long)path, (long)buf, 255, 0, 0); /* readlinkat */
  if (r <= 0 || r > 255) return 0;
  buf[r] = 0;
  return ends_with(buf, "/fd");
}

static void note_entries(void* dirp, long n) {
  char* base = (char*)dirp;
  long off = 0;
  while (off + 19 <= n) {
    struct dirent_compat* d = (struct dirent_compat*)(base + off);
    if (d->d_reclen < 19 || off + d->d_reclen > n) break;
    long fd = to_long(d->d_name);
    if (fd >= 0 && fd < MAX_FD) {
      seen[fd] = 1;
      if ((int)fd > max_seen) max_seen = (int)fd;
    }
    off += d->d_reclen;
  }
}

long getdents64(int fd, void* dirp, ulong count) {
  init();
  if (!real_getdents64) {
    void* h = dlopen("/system/lib64/libc.so", 6);
    if (h) real_getdents64 = (long (*)(int, void*, ulong))dlsym(h, "getdents64");
  }
  if (!real_getdents64) return -1;
  long n = real_getdents64(fd, dirp, count);
  if (!fd_is_fd_dir(fd)) return n;
  if (n > 0) {
    note_entries(dirp, n);
  } else {
    fill_gaps();
  }
  return n;
}/* ---- socket names for /proc/self/fd/N -------------------------------
 *
 * FileDescriptorInfo::GetSocketName() falls back to readlink() of the
 * descriptor when getsockname() has no path.  proot fails that readlink for
 * sockets, which aborts the system server child with "Unable to get socket
 * name".  Synthesize the kernel's "socket:[inode]" text in that case.
 */

static long (*real_readlinkat)(int, const char*, char*, ulong);
static long (*real_readlink)(const char*, char*, ulong);

static int parse_fd_path(const char* path) {
  if (!path) return -1;
  if (!contains(path, "/fd/")) return -1;
  const char* p = path;
  const char* slash = 0;
  while (*p) {
    if (*p == '/') slash = p;
    p++;
  }
  if (!slash) return -1;
  long v = to_long(slash + 1);
  return v >= 0 && v < MAX_FD ? (int)v : -1;
}

/* "socket:[<inode>]" */
static int make_socket_name(unsigned long ino, char* out, ulong size) {
  const char* pre = "socket:[";
  int i = 0;
  while (pre[i]) {
    if ((ulong)i + 1 >= size) return -1;
    out[i] = pre[i];
    i++;
  }
  char num[24];
  int k = 0;
  if (ino == 0) num[k++] = '0';
  while (ino > 0) {
    num[k++] = (char)('0' + (ino % 10));
    ino /= 10;
  }
  for (int j = k - 1; j >= 0; j--) {
    if ((ulong)i + 1 >= size) return -1;
    out[i++] = num[j];
  }
  if ((ulong)i + 1 >= size) return -1;
  out[i++] = ']';
  out[i] = 0;
  return i;
}

static long synth_socket_link(int fd, char* buf, ulong size) {
  char st[128];
  if (sc6(80, fd, (long)st, 0, 0, 0, 0) != 0) return -1; /* fstat */
  unsigned int mode = *(unsigned int*)(st + 16);
  if ((mode & 0xF000) != 0xC000) return -1; /* not S_IFSOCK */
  unsigned long ino = *(unsigned long*)(st + 8);
  return make_socket_name(ino, buf, size);
}

long readlinkat(int dirfd, const char* path, char* buf, ulong size) {
  init();
  if (!real_readlinkat) {
    void* h = dlopen("/system/lib64/libc.so", 6);
    if (h) {
      real_readlinkat = (long (*)(int, const char*, char*, ulong))dlsym(h, "readlinkat");
      real_readlink = (long (*)(const char*, char*, ulong))dlsym(h, "readlink");
    }
  }
  long r = real_readlinkat ? real_readlinkat(dirfd, path, buf, size)
                           : sc6(78, dirfd, (long)path, (long)buf, (long)size, 0, 0);
  if (r >= 0) return r;
  int fd = parse_fd_path(path);
  if (fd < 0) return r;
  long s = synth_socket_link(fd, buf, size);
  return s;
}

long readlink(const char* path, char* buf, ulong size) {
  init();
  if (!real_readlink) {
    void* h = dlopen("/system/lib64/libc.so", 6);
    if (h) real_readlink = (long (*)(const char*, char*, ulong))dlsym(h, "readlink");
  }
  long r = real_readlink ? real_readlink(path, buf, size)
                         : sc6(78, -100, (long)path, (long)buf, (long)size, 0, 0);
  if (r >= 0) return r;
  int fd = parse_fd_path(path);
  if (fd < 0) return r;
  return synth_socket_link(fd, buf, size);
}/* ---- getsockname for descriptors proot refuses to describe ---------- */

static int (*real_getsockname)(int, void*, unsigned int*);

int getsockname(int fd, void* addr, unsigned int* len) {
  init();
  if (!real_getsockname) {
    void* h = dlopen("/system/lib64/libc.so", 6);
    if (h) real_getsockname = (int (*)(int, void*, unsigned int*))dlsym(h, "getsockname");
  }
  if (!real_getsockname) return -1;
  int r = real_getsockname(fd, addr, len);
  if (r == 0) return 0;
  char st[128];
  if (sc6(80, fd, (long)st, 0, 0, 0, 0) == 0 && (*(unsigned int*)(st + 16) & 0xF000) == 0xC000) {
    /* report an unnamed AF_UNIX socket; the caller then falls back to
     * readlink(), which this shim answers with "socket:[inode]" */
    unsigned short* family = (unsigned short*)addr;
    *family = 1; /* AF_UNIX */
    if (len) *len = 2;
    putstr("FDSHIM synth getsockname ");
    putnum(fd);
    putstr("\n");
    return 0;
  }
  putstr("FDSHIM getsockname failed ");
  putnum(fd);
  putstr("\n");
  return r;
}