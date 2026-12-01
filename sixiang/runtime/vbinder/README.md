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

The end-to-end transaction is proven with the 8.1 client instead:

```
# 8.1 servicemanager (patched to /tmp/vbinder) + 8.1 service client
service8 list
Found 0 services:
```

That is a real `listServices` transaction through the userspace driver with a
reply.  Remaining work: make 17 libbinder issue that transaction.  `cmd -l`
with the shim opens/mmaps but then spins before its first `BC_TRANSACTION`
(its own thread-pool startup was stubbed out for the probe); `service` (17)
stalls earlier in liblog.  Neither is a driver failure.