# SiXiang.apk

commit: `fd3a57bcbf967dc4bc6e232b9fe55b60a3c611d4`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46198609848

## dist
```
total 4304
-rw-r--r-- 1 runner runner 4137755 Nov 28 22:50 SiXiang.apk
-rw-r--r-- 1 runner runner    4296 Nov 28 22:50 build.log
-rw-r--r-- 1 runner runner    1648 Nov 28 22:50 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 28 22:50 report.md
-rw-r--r-- 1 runner runner   10036 Nov 28 22:50 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 28 22:50 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 28 22:50 ui.txt
```
## sha256
```
c3b9a0e69f7af2f5bf9f7c34d21ca1d1ba58e8922899f3fb8fa131c9719ef34c  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.MakrBvsiWY/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.MakrBvsiWY/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.MakrBvsiWY/classes/io/sixiang/MainActivity$7$1.class
  /tmp/tmp.MakrBvsiWY/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.MakrBvsiWY/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.MakrBvsiWY/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.MakrBvsiWY/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.MakrBvsiWY/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.MakrBvsiWY/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.MakrBvsiWY/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.MakrBvsiWY/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 43664 Nov 28 22:50 /tmp/tmp.MakrBvsiWY/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 28 22:50 /tmp/tmp.MakrBvsiWY/base.apk

== stage payload ==
/tmp/tmp.MakrBvsiWY/stage/assets:
total 3640
-rw-r--r-- 1 runner runner 3671043 Nov 28 22:50 guest.zip
-rwxr-xr-x 1 runner runner   51544 Nov 28 22:50 sx

/tmp/tmp.MakrBvsiWY/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 28 22:50 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    43664  2026-11-28 22:50   classes.dex
        0  2026-11-28 22:50   lib/
        0  2026-11-28 22:50   lib/arm64-v8a/
   892584  2026-11-28 22:50   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-28 22:50   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-28 22:50   assets/
  3671043  2026-11-28 22:50   assets/guest.zip
    51544  2026-11-28 22:50   assets/sx
---------                     -------
  4678583                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 28 22:50 sixiang/app/dist/SiXiang.apk

sha256: c3b9a0e69f7af2f5bf9f7c34d21ca1d1ba58e8922899f3fb8fa131c9719ef34c
DONE
```
