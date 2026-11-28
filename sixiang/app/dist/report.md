# SiXiang.apk

commit: `4937b8167d363b51c2fb322c0cd35a39ffdb5652`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46187036612

## dist
```
total 4300
-rw-r--r-- 1 runner runner 4133659 Nov 28 20:34 SiXiang.apk
-rw-r--r-- 1 runner runner    4105 Nov 28 20:34 build.log
-rw-r--r-- 1 runner runner    1648 Nov 28 20:34 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 28 20:34 report.md
-rw-r--r-- 1 runner runner   10036 Nov 28 20:33 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 28 20:33 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 28 20:33 ui.txt
```
## sha256
```
de7ea4b8da03b1ba33aff6c5f129e348101b8ef77e3111ade2425d6b593c3914  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.P7cXIq4Ziy/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.P7cXIq4Ziy/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.P7cXIq4Ziy/classes/io/sixiang/MainActivity$7$1.class
  /tmp/tmp.P7cXIq4Ziy/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.P7cXIq4Ziy/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.P7cXIq4Ziy/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.P7cXIq4Ziy/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.P7cXIq4Ziy/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.P7cXIq4Ziy/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.P7cXIq4Ziy/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.P7cXIq4Ziy/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 41060 Nov 28 20:34 /tmp/tmp.P7cXIq4Ziy/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 28 20:34 /tmp/tmp.P7cXIq4Ziy/base.apk

== stage payload ==
/tmp/tmp.P7cXIq4Ziy/stage/assets:
total 3636
-rw-r--r-- 1 runner runner 3671043 Nov 28 20:34 guest.zip
-rwxr-xr-x 1 runner runner   48408 Nov 28 20:34 sx

/tmp/tmp.P7cXIq4Ziy/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 28 20:34 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (12688 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    41060  2026-11-28 20:34   classes.dex
        0  2026-11-28 20:34   lib/
        0  2026-11-28 20:34   lib/arm64-v8a/
   892584  2026-11-28 20:34   lib/arm64-v8a/libmini_loader.so
    12688  2026-11-28 20:34   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-28 20:34   assets/
  3671043  2026-11-28 20:34   assets/guest.zip
    48408  2026-11-28 20:34   assets/sx
---------                     -------
  4668331                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 28 20:34 sixiang/app/dist/SiXiang.apk

sha256: de7ea4b8da03b1ba33aff6c5f129e348101b8ef77e3111ade2425d6b593c3914
DONE
```
