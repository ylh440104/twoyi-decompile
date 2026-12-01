# SiXiang.apk

commit: `cccf3d78770379cd83ee0b065d09a1084b718674`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46225939075

## dist
```
total 4312
-rw-r--r-- 1 runner runner 4145947 Nov 29 04:42 SiXiang.apk
-rw-r--r-- 1 runner runner    4674 Nov 29 04:42 build.log
-rw-r--r-- 1 runner runner    1648 Nov 29 04:42 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 29 04:42 report.md
-rw-r--r-- 1 runner runner   10036 Nov 29 04:42 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 29 04:42 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 29 04:42 ui.txt
```
## sha256
```
f33dee6775361af7272fbe1209069e070a3d8e63cd1df0c31fc5a0b7088aad62  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.iuzoE2erJq/classes/io/sixiang/BinderBridge.class
  /tmp/tmp.iuzoE2erJq/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.iuzoE2erJq/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.iuzoE2erJq/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.iuzoE2erJq/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.iuzoE2erJq/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.iuzoE2erJq/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.iuzoE2erJq/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.iuzoE2erJq/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.iuzoE2erJq/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.iuzoE2erJq/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 50064 Nov 29 04:42 /tmp/tmp.iuzoE2erJq/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1571 Nov 29 04:42 /tmp/tmp.iuzoE2erJq/base.apk

== stage payload ==
/tmp/tmp.iuzoE2erJq/stage/assets:
total 3644
-rw-r--r-- 1 runner runner 3671047 Nov 29 04:42 guest.zip
-rwxr-xr-x 1 runner runner   56656 Nov 29 04:42 sx

/tmp/tmp.iuzoE2erJq/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 29 04:42 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
     2040  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    50064  2026-11-29 04:42   classes.dex
        0  2026-11-29 04:42   lib/
        0  2026-11-29 04:42   lib/arm64-v8a/
   892584  2026-11-29 04:42   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-29 04:42   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-29 04:42   assets/
  3671047  2026-11-29 04:42   assets/guest.zip
    56656  2026-11-29 04:42   assets/sx
---------                     -------
  4690151                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 29 04:42 sixiang/app/dist/SiXiang.apk

sha256: f33dee6775361af7272fbe1209069e070a3d8e63cd1df0c31fc5a0b7088aad62
DONE
```
