# SiXiang.apk

commit: `1bd0bebffd27f87541e5958482f0c2f2b64e26db`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46192717069

## dist
```
total 4304
-rw-r--r-- 1 runner runner 4137755 Nov 28 21:40 SiXiang.apk
-rw-r--r-- 1 runner runner    4105 Nov 28 21:40 build.log
-rw-r--r-- 1 runner runner    1648 Nov 28 21:40 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 28 21:40 report.md
-rw-r--r-- 1 runner runner   10036 Nov 28 21:39 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 28 21:39 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 28 21:39 ui.txt
```
## sha256
```
dffda4571a445cec0c14aa3c0365d9fce2998dad44b386ca52b47572587446e8  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.kJqd5HS5Iz/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.kJqd5HS5Iz/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.kJqd5HS5Iz/classes/io/sixiang/MainActivity$7$1.class
  /tmp/tmp.kJqd5HS5Iz/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.kJqd5HS5Iz/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.kJqd5HS5Iz/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.kJqd5HS5Iz/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.kJqd5HS5Iz/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.kJqd5HS5Iz/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.kJqd5HS5Iz/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.kJqd5HS5Iz/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 41148 Nov 28 21:40 /tmp/tmp.kJqd5HS5Iz/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 28 21:40 /tmp/tmp.kJqd5HS5Iz/base.apk

== stage payload ==
/tmp/tmp.kJqd5HS5Iz/stage/assets:
total 3636
-rw-r--r-- 1 runner runner 3671043 Nov 28 21:40 guest.zip
-rwxr-xr-x 1 runner runner   48680 Nov 28 21:40 sx

/tmp/tmp.kJqd5HS5Iz/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 28 21:40 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    41148  2026-11-28 21:40   classes.dex
        0  2026-11-28 21:40   lib/
        0  2026-11-28 21:40   lib/arm64-v8a/
   892584  2026-11-28 21:40   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-28 21:40   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-28 21:40   assets/
  3671043  2026-11-28 21:40   assets/guest.zip
    48680  2026-11-28 21:40   assets/sx
---------                     -------
  4673203                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 28 21:40 sixiang/app/dist/SiXiang.apk

sha256: dffda4571a445cec0c14aa3c0365d9fce2998dad44b386ca52b47572587446e8
DONE
```
