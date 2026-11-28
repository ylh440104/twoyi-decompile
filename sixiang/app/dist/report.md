# SiXiang.apk

commit: `a7d6cff179306a27a17a2bc4eae9334e76a08e1f`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46184406248

## dist
```
total 4296
-rw-r--r-- 1 runner runner 4133659 Nov 28 20:04 SiXiang.apk
-rw-r--r-- 1 runner runner    4040 Nov 28 20:04 build.log
-rw-r--r-- 1 runner runner    1648 Nov 28 20:04 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 28 20:04 report.md
-rw-r--r-- 1 runner runner   10036 Nov 28 20:04 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 28 20:04 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 28 20:04 ui.txt
```
## sha256
```
1e932c6e3d1d8d47beb2430f4fa1ae9876f5df98284f781fc421cfb91b3e5ab0  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.TuZf6VnT3a/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.TuZf6VnT3a/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.TuZf6VnT3a/classes/io/sixiang/MainActivity$7$1.class
  /tmp/tmp.TuZf6VnT3a/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.TuZf6VnT3a/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.TuZf6VnT3a/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.TuZf6VnT3a/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.TuZf6VnT3a/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.TuZf6VnT3a/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.TuZf6VnT3a/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.TuZf6VnT3a/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 39276 Nov 28 20:04 /tmp/tmp.TuZf6VnT3a/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 28 20:04 /tmp/tmp.TuZf6VnT3a/base.apk

== stage payload ==
/tmp/tmp.TuZf6VnT3a/stage/assets:
total 3636
-rw-r--r-- 1 runner runner 3671043 Nov 28 20:04 guest.zip
-rwxr-xr-x 1 runner runner   46696 Nov 28 20:04 sx

/tmp/tmp.TuZf6VnT3a/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 28 20:04 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (12688 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    39276  2026-11-28 20:04   classes.dex
        0  2026-11-28 20:04   lib/
        0  2026-11-28 20:04   lib/arm64-v8a/
   892584  2026-11-28 20:04   lib/arm64-v8a/libmini_loader.so
    12688  2026-11-28 20:04   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-28 20:04   assets/
  3671043  2026-11-28 20:04   assets/guest.zip
    46696  2026-11-28 20:04   assets/sx
---------                     -------
  4664835                     10 files
  ok: lib/arm64-v8a/libmini_loader.so
  ok: assets/guest.zip
  ok: assets/sx
  ok: classes.dex

== align + sign ==
Signer #1 certificate DN: CN=SiXiang, OU=sixiang, O=sixiang, L=NA, ST=NA, C=CN
Signer #1 certificate SHA-256 digest: 26125d4761c9bc9e1143d90bcf1fd51b398a9cecff82b0d8d30fd3ddc6bdf792
Signer #1 certificate SHA-1 digest: 6d465928339b2db0c2b403794bca95506a721c77
Signer #1 certificate MD5 digest: ef6fc5e26ec56205a07f38564189ae7a
signer sha256: 26125d4761c9bc9e1143d90bcf1fd51b398a9cecff82b0d8d30fd3ddc6bdf792
-rw-r--r-- 1 runner runner 4.0M Nov 28 20:04 sixiang/app/dist/SiXiang.apk

sha256: 1e932c6e3d1d8d47beb2430f4fa1ae9876f5df98284f781fc421cfb91b3e5ab0
DONE
```
