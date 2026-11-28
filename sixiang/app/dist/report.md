# SiXiang.apk

commit: `d1bc04f554a71d6f182cf9e71e3722e7c64fb038`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46202885945

## dist
```
total 4308
-rw-r--r-- 1 runner runner 4141851 Nov 28 23:43 SiXiang.apk
-rw-r--r-- 1 runner runner    4422 Nov 28 23:43 build.log
-rw-r--r-- 1 runner runner    1648 Nov 28 23:43 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 28 23:43 report.md
-rw-r--r-- 1 runner runner   10036 Nov 28 23:42 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 28 23:42 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 28 23:42 ui.txt
```
## sha256
```
f76d4dd47060fea2c2ea52512fb770b0e88bb1d6942fa0ab4aa87b3bb984b3c8  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.FS266RnWPl/classes/io/sixiang/BinderBridge.class
  /tmp/tmp.FS266RnWPl/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.FS266RnWPl/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.FS266RnWPl/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.FS266RnWPl/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.FS266RnWPl/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.FS266RnWPl/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.FS266RnWPl/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.FS266RnWPl/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.FS266RnWPl/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.FS266RnWPl/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 45248 Nov 28 23:43 /tmp/tmp.FS266RnWPl/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 28 23:43 /tmp/tmp.FS266RnWPl/base.apk

== stage payload ==
/tmp/tmp.FS266RnWPl/stage/assets:
total 3644
-rw-r--r-- 1 runner runner 3671043 Nov 28 23:43 guest.zip
-rwxr-xr-x 1 runner runner   55320 Nov 28 23:43 sx

/tmp/tmp.FS266RnWPl/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 28 23:43 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    45248  2026-11-28 23:43   classes.dex
        0  2026-11-28 23:43   lib/
        0  2026-11-28 23:43   lib/arm64-v8a/
   892584  2026-11-28 23:43   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-28 23:43   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-28 23:43   assets/
  3671043  2026-11-28 23:43   assets/guest.zip
    55320  2026-11-28 23:43   assets/sx
---------                     -------
  4683943                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 28 23:43 sixiang/app/dist/SiXiang.apk

sha256: f76d4dd47060fea2c2ea52512fb770b0e88bb1d6942fa0ab4aa87b3bb984b3c8
DONE
```
