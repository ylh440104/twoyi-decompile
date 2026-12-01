typedef unsigned int uint32_t;
typedef unsigned long size_t;
#define NULL ((void*)0)
extern void* dlopen(const char*, int);
extern void* dlsym(void*, const char*);

static const char* ov_names[] = {
  "ro.product.cpu.abilist",
  "ro.product.cpu.abilist64",
  "ro.zygote",
  "ro.hardware.egl",
  "ro.board.platform",
  "ro.product.board",
  "ro.hardware",
  "ro.boot.hardware",
  "servicemanager.ready",
  "ro.debuggable",
  "dalvik.vm.heapstartsize",
  "dalvik.vm.heapgrowthlimit",
  "dalvik.vm.heapsize",
  "dalvik.vm.heapminfree",
  "dalvik.vm.heapmaxfree",
  "dalvik.vm.heaptargetutilization"
};
static const char* ov_vals[] = {
  "arm64-v8a",
  "arm64-v8a",
  "zygote64",
  "meow",
  "mt6768",
  "mt6768",
  "mt8786",
  "mt8786",
  "true",
  "1",
  "16m",
  "256m",
  "512m",
  "8m",
  "32m",
  "0.75"
};
#define OVN ((int)(sizeof(ov_names)/sizeof(ov_names[0])))

static int same(const char* a, const char* b){ if(!a||!b) return 0; while(*a&&*b){ if(*a!=*b) return 0; a++; b++; } return *a==*b; }
static int find_ov(const char* n){ int i; for(i=0;i<OVN;i++) if(same(n,ov_names[i])) return i; return -1; }

static const void* (*real_find)(const char*);
static void (*real_rcb)(const void*, void (*)(void*, const char*, const char*, uint32_t), void*);
static int (*real_get)(const char*, char*);
static void init(void){
  if(!real_find){
    void* h = dlopen("/system/lib64/libc.so", 6); /* RTLD_NOW|RTLD_NOLOAD */
    if(h){ real_find=(const void* (*)(const char*))dlsym(h,"__system_property_find");
           real_rcb=(void (*)(const void*, void (*)(void*,const char*,const char*,uint32_t), void*))dlsym(h,"__system_property_read_callback");
           real_get=(int (*)(const char*, char*))dlsym(h,"__system_property_get"); }
  }
}

const void* __system_property_find(const char* name){
  int i = find_ov(name);
  if (i >= 0) return (const void*)&ov_vals[i];
  init();
  return real_find ? real_find(name) : 0;
}

void __system_property_read_callback(const void* pi, void (*cb)(void*, const char*, const char*, uint32_t), void* cookie){
  int i;
  for (i = 0; i < OVN; i++) {
    if (pi == (const void*)&ov_vals[i]) { cb(cookie, ov_names[i], ov_vals[i], 1); return; }
  }
  init();
  if (real_rcb) real_rcb(pi, cb, cookie);
}

int __system_property_get(const char* name, char* value){
  int i = find_ov(name);
  if (i >= 0) {
    const char* v = ov_vals[i]; int n = 0;
    while (v[n]) { value[n] = v[n]; n++; }
    value[n] = 0;
    return n;
  }
  init();
  return real_get ? real_get(name, value) : 0;
}
