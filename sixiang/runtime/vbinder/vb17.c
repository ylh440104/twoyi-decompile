/* Android 17 vbinder shim (probe).
 * Interposes libbinder's binder syscalls and forwards them to the 8.1
 * userspace driver loaded from l8bbinder.so.  Build with build.sh.
 */
/* Android 17-side vbinder shim. Interposes binder syscalls in libbinder and
 * forwards them to an 8.1 vbinder userspace driver (loaded from l8bbinder.so).
 */
typedef unsigned long size_t;
typedef long ssize_t;
typedef long off_t;
#define NULL ((void*)0)

extern void* dlopen(const char*, int);
extern char* dlerror(void);
extern char* getenv(const char*);
extern void* dlsym(void*, const char*);
static void* (*vb_real_get_ns)(const char*);
void* android_get_exported_namespace(const char* n) {
  if (!vb_real_get_ns) {
    void* h = dlopen("libdl_android.so", 2);
    if (h) vb_real_get_ns = (void* (*)(const char*))dlsym(h, "android_get_exported_namespace");
  }
  return vb_real_get_ns ? vb_real_get_ns(n) : 0;
}

#define SYS_read 63
#define SYS_write 64
#define SYS_close 57
#define SYS_ioctl 29
#define SYS_openat 56
#define SYS_mmap 222
#define SYS_ppoll 73

static long sc6(long n,long a,long b,long c,long d,long e,long f){
  register long x8 asm("x8")=n; register long x0 asm("x0")=a; register long x1 asm("x1")=b;
  register long x2 asm("x2")=c; register long x3 asm("x3")=d; register long x4 asm("x4")=e; register long x5 asm("x5")=f;
  asm volatile("svc #0":"+r"(x0):"r"(x8),"r"(x1),"r"(x2),"r"(x3),"r"(x4),"r"(x5):"memory");
  return x0;
}
#define sc3(n,a,b,c) sc6(n,(long)(a),(long)(b),(long)(c),0,0,0)
#define sc1(n,a) sc6(n,(long)(a),0,0,0,0,0)

static long slen(const char*s){long n=0;while(s[n])n++;return n;}
static void logmsg(const char*s){ sc3(SYS_write,2,s,slen(s)); }
static void lognum(long v){char b[24];int i=23;b[i--]=0;if(v<0){b[i--]='-';v=-v;}if(!v)b[i--]='0';while(v){b[i--]='0'+(v%10);v/=10;}logmsg(&b[i+1]);}

static int (*vb_driver_main)(const char*, int);
static int (*vb_open)(const char*, int);
static int (*vb_ioctl)(int, unsigned long, void*);
static void* (*vb_mmap)(void*, size_t, int, int, int);
static int (*vb_setup_polling)(int, int*);
static int vb_ready;
static char vb_dir[128] = "/tmp/vbinder";

#define MAXFD 1024
static unsigned char vbfd[MAXFD];
static int evfd_for[MAXFD];
static int driver_started;

static int is_binder_path(const char* p){
  if(!p) return 0;
  const char* want="/dev/binder";
  int i=0; while(want[i] && p[i]==want[i]) i++;
  return want[i]==0 && (p[i]==0 || p[i]=='/');
}

static int is_vbdir(const char* p){
  int i=0; while(vb_dir[i] && p[i]==vb_dir[i]) i++;
  return vb_dir[i]==0 && (p[i]==0 || p[i]=='/');
}

static void start_driver(void){
  if(driver_started) return;
  driver_started=1;
  logmsg("VB17 driver start\n");
  int r=vb_driver_main(vb_dir, 0);
  logmsg("VB17 driver r="); lognum(r); logmsg("\n");
}

static void init_vb(void){
  if(vb_ready) return;
  void* h=dlopen("/system/lib64/l8bbinder.so",2);
  if(!h){ logmsg("VB17 dlopen failed: "); char*e=dlerror(); if(e)logmsg(e); logmsg("\n"); return; }
  vb_driver_main=(int(*)(const char*,int))dlsym(h,"virtual_binder_driver_main");
  vb_open=(int(*)(const char*,int))dlsym(h,"virtual_binder_open");
  vb_ioctl=(int(*)(int,unsigned long,void*))dlsym(h,"virtual_binder_ioctl");
  vb_mmap=(void*(*)(void*,size_t,int,int,int))dlsym(h,"virtual_binder_mmap");
  vb_setup_polling=(int(*)(int,int*))dlsym(h,"virtual_binder_setup_polling");
  if(!vb_driver_main||!vb_open||!vb_ioctl||!vb_mmap){ logmsg("VB17 missing syms\n"); return; }
  for(int i=0;i<MAXFD;i++){vbfd[i]=0;evfd_for[i]=-1;}
  vb_ready=1;
  if(getenv("VB17_START_DRIVER")) start_driver();
}

__attribute__((constructor)) static void vb17_ctor(void){ init_vb(); }

int open(const char* path, int flags, ...){
  unsigned mode=0;
  __builtin_va_list ap; __builtin_va_start(ap,flags); mode=__builtin_va_arg(ap,unsigned); __builtin_va_end(ap);
  if(is_binder_path(path)){
    init_vb();
    if(vb_ready){
      int fd=vb_open(vb_dir, flags);
      logmsg("VB17 open fd="); lognum(fd); logmsg("\n");
      if(fd>=0 && fd<MAXFD){ vbfd[fd]=1; evfd_for[fd]=-1; }
      return fd;
    }
  }
  return (int)sc6(SYS_openat,-100,(long)path,flags,mode,0,0);
}

int __open_2(const char* path, int flags){
  return open(path, flags, 0);
}

int openat(int dirfd, const char* path, int flags, ...){
  unsigned mode=0;
  __builtin_va_list ap; __builtin_va_start(ap,flags); mode=__builtin_va_arg(ap,unsigned); __builtin_va_end(ap);
  if(dirfd==-100 && is_binder_path(path)) return open(path, flags, mode);
  return (int)sc6(SYS_openat,dirfd,(long)path,flags,mode,0,0);
}

int ioctl(int fd, unsigned long req, void* arg){
  if(fd>=0 && fd<MAXFD && vbfd[fd]){
    if(req==0xc0306201UL && arg){ unsigned long long* b=(unsigned long long*)arg; logmsg("VB17 BWR-IN ws="); lognum((long)b[0]); logmsg(" rs="); lognum((long)b[3]); if(b[0]>=4 && b[2]){ logmsg(" cmd="); lognum((long)(*(unsigned int*)(unsigned long)b[2])); } logmsg("\n"); }
    int r=vb_ioctl(fd, req, arg);
    if(req!=0xc0306201UL){ logmsg("VB17 ioctl cmd="); lognum((long)req); logmsg(" r="); lognum(r); logmsg("\n"); }
    logmsg("VB17 BWR r="); lognum(r); logmsg("\n");
    return r;
  }
  return (int)sc3(SYS_ioctl,fd,req,arg);
}

void* mmap(void* addr, size_t len, int prot, int flags, int fd, off_t off){
  if(fd>=0 && fd<MAXFD && vbfd[fd]){
    void* r=vb_mmap(addr, len, prot, flags, fd);
    logmsg("VB17 mmap fd="); lognum(fd); logmsg(" len="); lognum((long)len); logmsg(" r="); lognum((long)r); logmsg("\n");
    return r;
  }
  return (void*)sc6(SYS_mmap,(long)addr,len,prot,flags,fd,off);
}

int close(int fd){
  if(fd>=0 && fd<MAXFD && vbfd[fd]){
    vbfd[fd]=0;
    if(evfd_for[fd]>=0){ sc1(SYS_close,evfd_for[fd]); evfd_for[fd]=-1; }
  }
  return (int)sc1(SYS_close,fd);
}

struct pollfd { int fd; short events; short revents; };
int poll(struct pollfd* fds, unsigned long nfds, int timeout){
  struct pollfd tmp[64];
  unsigned char vb[64];
  if(nfds>64) return -22;
  for(unsigned long i=0;i<nfds;i++) vb[i]=0;
  for(unsigned long i=0;i<nfds;i++){
    tmp[i]=fds[i];
    if(fds[i].fd>=0 && fds[i].fd<MAXFD && vbfd[fds[i].fd]){
      vb[i]=1;
      if(evfd_for[fds[i].fd]<0 && vb_setup_polling){
        int ef=-1;
        if(vb_setup_polling(fds[i].fd,&ef)==0) evfd_for[fds[i].fd]=ef;
      }
      tmp[i].fd = evfd_for[fds[i].fd]>=0 ? evfd_for[fds[i].fd] : -1;

    }
  }
  struct { long sec; long nsec; } ts;
  long tsp=0;
  if(timeout>=0){ ts.sec=timeout/1000; ts.nsec=(long)(timeout%1000)*1000000L; tsp=(long)&ts; }
  long r=sc6(SYS_ppoll,(long)tmp,nfds,tsp,0,0,0);
  { int any=0; for(unsigned long i=0;i<nfds;i++) if(vb[i]) any=1; if(any){ logmsg("VB17 poll r="); lognum(r); logmsg(" fd="); lognum(nfds?fds[0].fd:-1); logmsg("\n"); } }
  if(r>0){
    for(unsigned long i=0;i<nfds;i++){
      fds[i].revents=tmp[i].revents;
      if(vb[i] && tmp[i].fd>=0 && tmp[i].revents && (tmp[i].events&1)){
        unsigned long long v=0; sc3(SYS_read,tmp[i].fd,(long)&v,8);
      }
    }
  }
  return (int)r;
}
void android_set_abort_message(const char* msg){ logmsg("VB17 abortmsg="); logmsg(msg?msg:"?"); logmsg("\n"); }
void abort(void){ logmsg("VB17 abort()\n"); sc1(94,134); for(;;){} }
int selinux_status_open(int fallback){ (void)fallback; return 0; }
/* the container has no SELinux policy for the guest: pretend success */
int selinux_android_setcontext(unsigned int uid, int is_system_server, const char* seinfo, const char* name){ (void)uid; (void)is_system_server; (void)seinfo; (void)name; return 0; }
int selinux_android_setcon(const char* con){ (void)con; return 0; }
int selinux_android_restorecon(const char* path, unsigned int flags){ (void)path; (void)flags; return 0; }
int selinux_status_getenforce(void){ return 0; }
unsigned int selinux_status_policyload(void){ return 1; }
int selinux_status_updated(void){ return 0; }
void selinux_status_close(void){ }
int is_selinux_enabled(void){ return 0; }
/* Android 17 libbinder gates clients on the `servicemanager.ready` property,
 * which a static property area never gets.  The probe returns "ready". */
int vb17_wait_for_property(void* name, void* value, long timeout)
    __asm__("_ZN7android4base15WaitForPropertyERKNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEES9_NS1_6chrono8durationIxNS1_5ratioILl1ELl1000EEEEE");
int vb17_wait_for_property(void* name, void* value, long timeout) {
    (void)name; (void)value; (void)timeout; return 1;
}

int vb17_wait_for_property_creation(void* name, long timeout)
    __asm__("_ZN7android4base23WaitForPropertyCreationERKNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEENS1_6chrono8durationIxNS1_5ratioILl1ELl1000EEEEE");
int vb17_wait_for_property_creation(void* name, long timeout) {
    (void)name; (void)timeout; return 1;
}/* epoll: Android 17 loopers wait in epoll_wait(); the 8.1 driver signals a
 * separate eventfd, so a client's binder fd has to be registered as that
 * eventfd.  Raw syscall only - calling the libc symbol via dlsym would resolve
 * back to this wrapper and recurse.  The driver process (VB17_START_DRIVER)
 * keeps its own descriptors untouched. */
int epoll_ctl(int epfd, int op, int fd, void* ev) {
  if (!driver_started && fd >= 0 && fd < MAXFD && vbfd[fd]) {
    if (evfd_for[fd] < 0 && vb_setup_polling) {
      int ef = -1;
      if (vb_setup_polling(fd, &ef) == 0) evfd_for[fd] = ef;
    }
    if (evfd_for[fd] >= 0) {
      logmsg("VB17 epoll_ctl fd=");
      lognum(fd);
      logmsg(" ef=");
      lognum(evfd_for[fd]);
      logmsg("\n");
      return (int)sc6(21, epfd, op, evfd_for[fd], (long)ev, 0, 0);
    }
  }
  return (int)sc6(21, epfd, op, fd, (long)ev, 0, 0);
}
