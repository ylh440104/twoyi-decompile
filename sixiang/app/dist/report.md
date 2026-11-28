# SiXiang.apk

commit: `94706006d31eb944bf79c563f912fc022614d121`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46200024140

## dist
```
total 4304
-rw-r--r-- 1 runner runner 4137755 Nov 28 23:08 SiXiang.apk
-rw-r--r-- 1 runner runner    4296 Nov 28 23:08 build.log
-rw-r--r-- 1 runner runner    1648 Nov 28 23:08 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 28 23:08 report.md
-rw-r--r-- 1 runner runner   10036 Nov 28 23:07 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 28 23:07 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 28 23:07 ui.txt
```
## sha256
```
52105ad9c0308b886261130c857265559bbd288858e8f55d8cab7e5ce29e21d2  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.XvPKV9VwZF/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.XvPKV9VwZF/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.XvPKV9VwZF/classes/io/sixiang/MainActivity$7$1.class
  /tmp/tmp.XvPKV9VwZF/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.XvPKV9VwZF/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.XvPKV9VwZF/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.XvPKV9VwZF/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.XvPKV9VwZF/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.XvPKV9VwZF/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.XvPKV9VwZF/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.XvPKV9VwZF/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 43664 Nov 28 23:08 /tmp/tmp.XvPKV9VwZF/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 28 23:08 /tmp/tmp.XvPKV9VwZF/base.apk

== stage payload ==
/tmp/tmp.XvPKV9VwZF/stage/assets:
total 3640
-rw-r--r-- 1 runner runner 3671043 Nov 28 23:08 guest.zip
-rwxr-xr-x 1 runner runner   53216 Nov 28 23:08 sx

/tmp/tmp.XvPKV9VwZF/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 28 23:08 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    43664  2026-11-28 23:08   classes.dex
        0  2026-11-28 23:08   lib/
        0  2026-11-28 23:08   lib/arm64-v8a/
   892584  2026-11-28 23:08   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-28 23:08   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-28 23:08   assets/
  3671043  2026-11-28 23:08   assets/guest.zip
    53216  2026-11-28 23:08   assets/sx
---------                     -------
  4680255                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 28 23:08 sixiang/app/dist/SiXiang.apk

sha256: 52105ad9c0308b886261130c857265559bbd288858e8f55d8cab7e5ce29e21d2
DONE
```
