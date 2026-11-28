# SiXiang.apk

commit: `dc68dff7148f127027c98b48fe3396d550ea6797`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46194355218

## dist
```
total 4304
-rw-r--r-- 1 runner runner 4137755 Nov 28 22:00 SiXiang.apk
-rw-r--r-- 1 runner runner    4105 Nov 28 22:00 build.log
-rw-r--r-- 1 runner runner    1648 Nov 28 22:00 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 28 22:00 report.md
-rw-r--r-- 1 runner runner   10036 Nov 28 21:59 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 28 21:59 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 28 21:59 ui.txt
```
## sha256
```
a07bce1abdc61ab4533b62d18c9f3fcfa835028464ecc2d0ee37e081fd6e46a2  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.dRDEfra98B/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.dRDEfra98B/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.dRDEfra98B/classes/io/sixiang/MainActivity$7$1.class
  /tmp/tmp.dRDEfra98B/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.dRDEfra98B/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.dRDEfra98B/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.dRDEfra98B/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.dRDEfra98B/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.dRDEfra98B/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.dRDEfra98B/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.dRDEfra98B/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 41164 Nov 28 22:00 /tmp/tmp.dRDEfra98B/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 28 22:00 /tmp/tmp.dRDEfra98B/base.apk

== stage payload ==
/tmp/tmp.dRDEfra98B/stage/assets:
total 3640
-rw-r--r-- 1 runner runner 3671043 Nov 28 22:00 guest.zip
-rwxr-xr-x 1 runner runner   50232 Nov 28 22:00 sx

/tmp/tmp.dRDEfra98B/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 28 22:00 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (16064 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    41164  2026-11-28 22:00   classes.dex
        0  2026-11-28 22:00   lib/
        0  2026-11-28 22:00   lib/arm64-v8a/
   892584  2026-11-28 22:00   lib/arm64-v8a/libmini_loader.so
    16064  2026-11-28 22:00   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-28 22:00   assets/
  3671043  2026-11-28 22:00   assets/guest.zip
    50232  2026-11-28 22:00   assets/sx
---------                     -------
  4673635                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 28 22:00 sixiang/app/dist/SiXiang.apk

sha256: a07bce1abdc61ab4533b62d18c9f3fcfa835028464ecc2d0ee37e081fd6e46a2
DONE
```
