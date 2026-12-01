# Android 17 runtime probe (CP2A)

This is the first real run of an Android 17 framework binary on the app side.
It is not a booted system yet; it fixes the next blocker with evidence.

## Input

- GSI: `aosp_arm64-exp-CP2A.260605.012-15430684-8e545e1e.zip`
- Size: 954,207,230 B
- SHA-256: `8e545e1e1e977c3b43b4e54a3af463f3e7d1c3177b120e772138334e15f48f75`
  (matches the value on developer.android.com)
- `system.img` inside: 1,904,779,264 B, ext4.

The download itself needed `sixiang/tools/segdl.py`: the local link drops long
transfers, so it asks for eight independent byte ranges and writes each at its
offset. The full 954 MB came down with the right SHA.

## Extracted files

`debugfs` from the image:

```
system/bin/servicemanager   137,264
system/bin/app_process64     51,776
system/bin/surfaceflinger  9,783,664
system/bin/zygote_next      253,112
```

`system/bin/linker64` in the GSI is a symlink to
`/apex/com.android.runtime/bin/linker64`. The APEX copy already staged in
`sixiang/guest/out/system/bin/linker64` is the same Android 17 linker (2.4 MB,
ELF64 aarch64) and is used here.

## The run

```
cd /tmp/a17
LD_LIBRARY_PATH=$PWD/system/lib64 \
  /tmp/mini_loader --interp system/bin/linker64 system/bin/servicemanager
```

Output:

```
mini_loader: interp mode
  program  system/bin/servicemanager
  linker   system/bin/linker64
WARNING: linker: failed to find generated linker configuration
         from "/linkerconfig/ld.config.txt"
```

`strace` then shows:

```
openat("/dev/binder", O_RDWR) = 5
ioctl(5, BINDER_VERSION, ...) = 0
ioctl(5, BINDER_SET_MAX_THREADS, ...) = 0
ioctl(5, BINDER_ENABLE_ONEWAY_SPAM_DETECTION, ...) = -1 EINVAL
openat("/sys/fs/selinux/status") = -1 EACCES
--- SIGABRT ---
```

So the Android 17 linker resolves every `DT_NEEDED` from the flattened lib64,
the binary enters bionic, and it reaches the real binder driver. The abort is
after `ProcessState` setup, in the property area: this host exposes an Android
13 `/dev/__properties__`, while the Android 17 libc expects the 17 property
layout. That is a path-prefix/property-service gap in N3, not a missing
library.

## AOT: the GSI is already precompiled

Twoyi ships AOT output to make the guest start instantly; the Android 17 GSI
does the same. Extracting `/system/framework` with `debugfs` gives:

```
197.1M  system/framework
82 .odex   127 .vdex   35 .art      (system/framework/oat/arm64)
```

plus 21 vdex under `system/app/*/oat/arm64` and 42 under
`system/priv-app/*/oat/arm64` (the inventory already in
`AOT-INVENTORY.md`). The runtime must keep this tree (`system/framework`,
including `oat/arm64`) next to `system/bin` and `system/lib64`; there is no
first-boot dex2oat for the framework. `sixiang/aot/extract_gsi_aot.sh`
reproduces the extraction from `system.img` without root.

## APEX and init

`sixiang/apex/unpack.py` now falls back to a raw copy when `simg2img` is
missing; on the CP2A image it expanded **38/38 APEX** into 488 MiB, including
`apex/com.android.runtime/bin/linkerconfig` and the bootstrap linker.

Running `init` for a private property area is not working under proot: a
nested `proot -r` either gets `execve: Permission denied` (app-data exec) or,
through `mini_loader`, exits 255 before creating `/dev/__properties__` — init
still expects to be PID 1 and to mount its own tmpfs. The next attempt is the
CI path already documented in `T3-init-actually-ran.md`: run init under
qemu-aarch64 in a real chroot with a tmpfs `/dev`, let it create
`/dev/__properties__`, then carry that directory into the runtime.

## What this changes

- Android 17 `servicemanager` is runnable far enough to prove the loader path.
- The next N3 pieces, in order:
  1. a guest `/dev/__properties__` area and property service compatible with
     Android 17 (or a loader rewrite for that path);
  2. `ld.config.txt`/APEX linker namespaces instead of one flat lib64;
  3. then `servicemanager` can become context manager (user-space binder, N4).
- The existing `sx`/Activity container is not involved in this path.

Reproduce with the GSI zip in `/sdcard/Download`, `debugfs` from e2fsprogs,
and the `system/lib64` tree staged by `sixiang/guest`. The files are large and
stay outside the repository.