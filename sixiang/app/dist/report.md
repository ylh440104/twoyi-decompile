# SiXiang.apk

commit: `cbe66e175268d38c37efbc55426ed824d17627ef`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46211802323

## dist
```
total 4312
-rw-r--r-- 1 runner runner 4145947 Nov 29 01:35 SiXiang.apk
-rw-r--r-- 1 runner runner    4611 Nov 29 01:35 build.log
-rw-r--r-- 1 runner runner    1648 Nov 29 01:35 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 29 01:35 report.md
-rw-r--r-- 1 runner runner   10036 Nov 29 01:34 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 29 01:34 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 29 01:34 ui.txt
```
## sha256
```
49ea6a663218435d778b15ee10cdc03e3b23f33b47fcdb7394787086b2ab1eb3  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.uJzjnylszN/classes/io/sixiang/BinderBridge.class
  /tmp/tmp.uJzjnylszN/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.uJzjnylszN/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.uJzjnylszN/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.uJzjnylszN/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.uJzjnylszN/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.uJzjnylszN/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.uJzjnylszN/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.uJzjnylszN/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.uJzjnylszN/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.uJzjnylszN/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 49144 Nov 29 01:35 /tmp/tmp.uJzjnylszN/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 29 01:35 /tmp/tmp.uJzjnylszN/base.apk

== stage payload ==
/tmp/tmp.uJzjnylszN/stage/assets:
total 3644
-rw-r--r-- 1 runner runner 3671047 Nov 29 01:35 guest.zip
-rwxr-xr-x 1 runner runner   56352 Nov 29 01:35 sx

/tmp/tmp.uJzjnylszN/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 29 01:35 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    49144  2026-11-29 01:35   classes.dex
        0  2026-11-29 01:35   lib/
        0  2026-11-29 01:35   lib/arm64-v8a/
   892584  2026-11-29 01:35   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-29 01:35   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-29 01:35   assets/
  3671047  2026-11-29 01:35   assets/guest.zip
    56352  2026-11-29 01:35   assets/sx
---------                     -------
  4688875                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 29 01:35 sixiang/app/dist/SiXiang.apk

sha256: 49ea6a663218435d778b15ee10cdc03e3b23f33b47fcdb7394787086b2ab1eb3
DONE
```
