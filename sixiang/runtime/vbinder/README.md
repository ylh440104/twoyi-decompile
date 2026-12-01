# Android 17 vbinder (probe)

Twoyi does not use the kernel binder driver: its 8.1 `libbinder.so` contains a
**userspace port of the binder driver** plus a socket client.  The first
process that calls `virtual_binder_driver_main()` binds two `AF_UNIX`
`SOCK_SEQPACKET` sockets under a directory (default `/dev/vbinder`), then serves
`BINDER_WRITE_READ`/`BINDER_SET_CONTEXT_MGR` for every client that connects.

This directory reuses that implementation on Android 17:

1. `isolate_vb8.py` copies Twoyi's 8.1 `libbinder.so` and its 8.1 C++
   dependencies under `l8b*` names (same length, so `DT_NEEDED` can be patched
   in place).  `liblog` stays at the 17 version.
2. `vb17.c` is an `LD_PRELOAD` shim.  It `dlopen()`s `l8bbinder.so`, starts the
   driver when `VB17_START_DRIVER=1`, and interposes `open`/`__open_2`/
   `ioctl`/`mmap`/`poll` so Android 17's libbinder talks to the userspace
   driver exactly like the 8.1 client does.
3. `build.sh` builds it with a plain aarch64 gcc, no libc link.

## Verified

In the app data directory (no root, no bind mounts, property area on fd 3):

```
VB17 open fd=11
VB17 ioctl cmd=3221512713 r=0     # BINDER_VERSION -> 8
VB17 ioctl cmd=1074029061 r=0     # BINDER_SET_MAX_THREADS
VB17 ioctl cmd=1074029072 r=0     # BINDER_ENABLE_ONEWAY_SPAM_DETECTION
VB17 mmap fd=11 len=1040384 r=... # shared arena
VB17 ioctl cmd=1075339789 r=1-    # SET_CONTEXT_MGR_EXT unknown (8.1 driver)
VB17 ioctl cmd=1074029063 r=0     # BINDER_SET_CONTEXT_MGR -> success
```

i.e. **Android 17's own `servicemanager` becomes the binder context manager**
on the userspace driver and stays in its looper.  A later `checkService` from
a 17 process is still blocked: the client opens/mmaps successfully but the 8.1
driver does not answer its first `BINDER_VERSION` ioctl yet.  That is the next
thing to fix (see the `VBINDER: binder ioctl unknown` log line; the driver
rejects `SET_CONTEXT_MGR_EXT` but accepts the legacy command).

A second probe rules out the driver for external clients: a 17 process that
calls `virtual_binder_open`/`virtual_binder_mmap`/`virtual_binder_ioctl`
directly gets `fd`, a shared arena and `BINDER_VERSION=8` from the 17
servicemanager.  So the driver accepts external filps and ioctls.

The end-to-end transaction is now proven both ways:

```
# 8.1 servicemanager (patched to /tmp/vbinder) + 8.1 service client
service8 list
Found 0 services:

# 8.1 servicemanager + Android 17 client
cmd -l
Currently running services:
```

The 17 client sends `BC_TRANSACTION` (write_size 68), the driver delivers it to
the 8.1 servicemanager, and `cmd` prints the reply.  The missing piece was
libbinder's `ProcessState`: 17 libbinder waits for the property
`servicemanager.ready` before its first transaction (we saw it futex-waiting
inside the `properties_serial` mapping).  A static property area never has that
property, so `vb17.c` stubs `android::base::WaitForProperty` and
`WaitForPropertyCreation`.  For production this should instead be set in the
generated property area or handled by a real property service.

Remaining: the **17** servicemanager still does not answer clients -- it
becomes context manager, sends `BC_ENTER_LOOPER`, and its binder looper thread
disappears instead of blocking on the driver.  The 8.1 servicemanager is a
working context manager for 17 clients, so booting the 17 framework can use it
while that thread issue is fixed.  Next: boot `zygote`/`system_server` with the
shim and the 8.1 service manager.

## Zygote probe

`app_process64 -Xzygote ... --start-system-server` now boots ART, loads
`libandroid_runtime` and reaches `libnativeloader` before aborting.  It
currently dies with a duplicate libc load (`TLS symbol "" in dlopened
.../libc.so referenced from .../libc.so`) because `/system/lib64/libc.so` is a
real file here while the linker also loads
`/apex/com.android.runtime/lib64/bionic/libc.so`.  On a device they are the
same inode; make `/system/lib64/{libc,libm,libdl,libdl_android}.so` symlinks
into the runtime APEX (and patch that single libc with
`patch_a17_libc.py`).  A generated `/linkerconfig/ld.config.txt`
(`linkerconfig --target`) is required too.