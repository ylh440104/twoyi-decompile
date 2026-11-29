# SiXiang.apk

commit: `06535d7f9532851e6c33b2630accb3329c833a08`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46227577349

## dist
```
total 4464
-rw-r--r-- 1 runner runner 4301595 Nov 29 05:05 SiXiang.apk
-rw-r--r-- 1 runner runner    4674 Nov 29 05:05 build.log
-rw-r--r-- 1 runner runner    1648 Nov 29 05:05 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 29 05:05 report.md
-rw-r--r-- 1 runner runner   10036 Nov 29 05:05 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 29 05:05 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 29 05:05 ui.txt
```
## sha256
```
8ccdb59aa5dacff6b66edd330d7899fa2e48791811684a138a1d924844f9775e  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.0kd97SDcxk/classes/io/sixiang/BinderBridge.class
  /tmp/tmp.0kd97SDcxk/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.0kd97SDcxk/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.0kd97SDcxk/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.0kd97SDcxk/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.0kd97SDcxk/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.0kd97SDcxk/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.0kd97SDcxk/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.0kd97SDcxk/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.0kd97SDcxk/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.0kd97SDcxk/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 50148 Nov 29 05:05 /tmp/tmp.0kd97SDcxk/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1571 Nov 29 05:05 /tmp/tmp.0kd97SDcxk/base.apk

== stage payload ==
/tmp/tmp.0kd97SDcxk/stage/assets:
total 3796
-rw-r--r-- 1 runner runner 3828868 Nov 29 05:05 guest.zip
-rwxr-xr-x 1 runner runner   56720 Nov 29 05:05 sx

/tmp/tmp.0kd97SDcxk/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 29 05:05 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
     2040  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    50148  2026-11-29 05:05   classes.dex
        0  2026-11-29 05:05   lib/
        0  2026-11-29 05:05   lib/arm64-v8a/
   892584  2026-11-29 05:05   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-29 05:05   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-29 05:05   assets/
  3828868  2026-11-29 05:05   assets/guest.zip
    56720  2026-11-29 05:05   assets/sx
---------                     -------
  4848120                     10 files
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
-rw-r--r-- 1 runner runner 4.2M Nov 29 05:05 sixiang/app/dist/SiXiang.apk

sha256: 8ccdb59aa5dacff6b66edd330d7899fa2e48791811684a138a1d924844f9775e
DONE
```
