/*
 * proot leaks its own file descriptors into the guest's /proc/<pid>/fd
 * listing.  The zygote walks that listing (FileDescriptorTable::Create) and
 * aborts after forkSystemServer() with "Unable to stat N" for a descriptor
 * that never existed.  Drop such entries from readdir().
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

static void* (*real_opendir)(const char*);
static void* (*real_readdir)(void*);
static int (*real_closedir)(void*);
static void* marked[16];
static int nmarked;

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
    }
  }
}

void* opendir(const char* path) {
  init();
  if (!real_opendir) return 0;
  void* d = real_opendir(path);
  if (d && is_fd_dir(path)) {
    putstr("FDSHIM fd-dir ");
    putstr(path);
    putstr("\n");
    if (nmarked < 16) marked[nmarked++] = d;
  }
  return d;
}

int closedir(void* d) {
  for (int i = 0; i < nmarked; i++) {
    if (marked[i] == d) {
      marked[i] = marked[--nmarked];
      break;
    }
  }
  return real_closedir ? real_closedir(d) : -1;
}

void* readdir(void* d) {
  init();
  if (!real_readdir) return 0;
  int mark = 0;
  for (int i = 0; i < nmarked; i++) {
    if (marked[i] == d) mark = 1;
  }
  for (;;) {
    void* e = real_readdir(d);
    if (!e || !mark) return e;
    struct dirent_compat* de = (struct dirent_compat*)e;
    long fd = to_long(de->d_name);
    if (fd < 0) return e;
    if (sc6(25, fd, 1, 0, 0, 0, 0) >= 0) return e;
    putstr("FDSHIM drop fd ");
    putnum(fd);
    putstr("\n");
  }
}


static int (*real_fstat)(int, void*);

int fstat(int fd, void* st) {
  init();
  if (!real_fstat) {
    void* h = dlopen("/system/lib64/libc.so", 6);
    if (h) real_fstat = (int (*)(int, void*))dlsym(h, "fstat");
  }
  if (!real_fstat) return -1;
  int r = real_fstat(fd, st);
  if (fd >= 5 && fd <= 8) {
    putstr("FDSHIM fstat fd=");
    putnum(fd);
    putstr(" r=");
    putnum(r);
    putstr("\n");
  }
  if (r < 0) {
    putstr("FDSHIM fstat fail fd=");
    putnum(fd);
    putstr("\n");
  }
  return r;
}

/* ------------------------------------------------------------------ *
 * FileDescriptorTable::Create(const std::vector<int>&) wrapper.
 * ------------------------------------------------------------------ */

struct dl_phdr_info_min {
    unsigned long dlpi_addr;
    const char* dlpi_name;
    const void* dlpi_phdr;
    unsigned short dlpi_phnum;
};

extern int dl_iterate_phdr(int (*cb)(struct dl_phdr_info_min*, unsigned long, void*), void* data);

__attribute__((visibility("hidden"))) void* g_create;

static int find_lib(struct dl_phdr_info_min* info, unsigned long size, void* data) {
    if (size < sizeof(struct dl_phdr_info_min)) return 0;
    if (info->dlpi_name && contains(info->dlpi_name, "libandroid_runtime.so")) {
        g_create = (void*)(info->dlpi_addr + 0x26df88UL);
        return 1;
    }
    return 0;
}

typedef struct {
    int* begin;
    int* end;
    int* cap;
} intvec;

void fd_filter_vec(void* p) {
    intvec* v = (intvec*)p;
    if (!v || !v->begin) return;
    int* b = v->begin;
    int* e = v->end;
    int* out = b;
    for (int* q = b; q < e; q++) {
        if (sc6(25, *q, 1, 0, 0, 0, 0) >= 0) *out++ = *q;
    }
    v->end = out;
}

__attribute__((constructor)) static void fdshim_init(void) {
    dl_iterate_phdr(find_lib, 0);
    putstr(g_create ? "FDSHIM create hook ready\n" : "FDSHIM create hook missing\n");
}