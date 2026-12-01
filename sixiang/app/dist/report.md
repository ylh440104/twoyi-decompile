# SiXiang.apk

commit: `c7e1d5f5a93f2d0539ce0cede79664a34e0a4804`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46554185048

## dist
```
total 4496
-rw-r--r-- 1 runner runner 4334450 Dec  1 01:33 SiXiang.apk
-rw-r--r-- 1 runner runner    6716 Dec  1 01:33 build.log
-rw-r--r-- 1 runner runner    1684 Dec  1 01:33 inspect.txt
-rw-r--r-- 1 runner runner     155 Dec  1 01:33 report.md
-rw-r--r-- 1 runner runner   10036 Dec  1 01:33 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Dec  1 01:33 ui.png
-rw-r--r-- 1 runner runner    1008 Dec  1 01:33 ui.txt
```
## sha256
```
7817ba33d6951e91868a33e0900425e6a8a8c610c67c7849a4c0e58b7c6db54c  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.n4ePwFBZ2X/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.n4ePwFBZ2X/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.n4ePwFBZ2X/classes/io/sixiang/MainActivity$9.class
  /tmp/tmp.n4ePwFBZ2X/classes/io/sixiang/GuestAppActivity.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 95736 Dec  1 01:33 /tmp/tmp.n4ePwFBZ2X/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1635 Dec  1 01:33 /tmp/tmp.n4ePwFBZ2X/base.apk

== sample guest APK (runs in GuestAppActivity) ==
Note: sixiang/guestapp/src/io/sixiang/sample/MainActivity.java uses or overrides a deprecated API.
Note: Recompile with -Xlint:deprecation for details.
-rw-r--r-- 1 runner runner 16874 Dec  1 01:33 /tmp/tmp.n4ePwFBZ2X/stage/assets/sample.apk

== stage payload ==
/tmp/tmp.n4ePwFBZ2X/stage/assets:
total 3816
-rw-r--r-- 1 runner runner 3828868 Dec  1 01:33 guest.zip
-rw-r--r-- 1 runner runner   16874 Dec  1 01:33 sample.apk
-rwxr-xr-x 1 runner runner   56720 Dec  1 01:33 sx

/tmp/tmp.n4ePwFBZ2X/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Dec  1 01:33 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
      560  1980-01-01 00:00   resources.arsc
    95736  2026-12-01 01:33   classes.dex
        0  2026-12-01 01:33   lib/
        0  2026-12-01 01:33   lib/arm64-v8a/
   892584  2026-12-01 01:33   lib/arm64-v8a/libmini_loader.so
    17200  2026-12-01 01:33   lib/arm64-v8a/libsixiang_binder.so
        0  2026-12-01 01:33   assets/
  3828868  2026-12-01 01:33   assets/guest.zip
    16874  2026-12-01 01:33   assets/sample.apk
    56720  2026-12-01 01:33   assets/sx
---------                     -------
  4910898                     11 files
  ok: lib/arm64-v8a/libmini_loader.so
  ok: assets/guest.zip
  ok: assets/sx
  ok: assets/sample.apk
  ok: classes.dex

== align + sign ==
Signer #1 certificate DN: CN=SiXiang, OU=sixiang, O=sixiang, L=NA, ST=NA, C=CN
Signer #1 certificate SHA-256 digest: 26125d4761c9bc9e1143d90bcf1fd51b398a9cecff82b0d8d30fd3ddc6bdf792
Signer #1 certificate SHA-1 digest: 6d465928339b2db0c2b403794bca95506a721c77
Signer #1 certificate MD5 digest: ef6fc5e26ec56205a07f38564189ae7a
signer sha256: 26125d4761c9bc9e1143d90bcf1fd51b398a9cecff82b0d8d30fd3ddc6bdf792
-rw-r--r-- 1 runner runner 4.2M Dec  1 01:33 sixiang/app/dist/SiXiang.apk

sha256: 7817ba33d6951e91868a33e0900425e6a8a8c610c67c7849a4c0e58b7c6db54c
DONE
```
