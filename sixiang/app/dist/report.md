# SiXiang.apk

commit: `eef3d2220ff99bc9c5c762cf7f7cbf1cd94843da`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46181572809

## dist
```
total 4288
-rw-r--r-- 1 runner runner 4125467 Nov 28 19:31 SiXiang.apk
-rw-r--r-- 1 runner runner    3976 Nov 28 19:31 build.log
-rw-r--r-- 1 runner runner    1648 Nov 28 19:31 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 28 19:31 report.md
-rw-r--r-- 1 runner runner   10036 Nov 28 19:31 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 28 19:31 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 28 19:31 ui.txt
```
## sha256
```
547237410641a1f1b9e10f12bc26044e11579dd1536b9d5799834db27fd14e78  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.LrHI92UkQE/classes/io/sixiang/MainActivity$TapListener.class
  /tmp/tmp.LrHI92UkQE/classes/io/sixiang/MainActivity$13.class
  /tmp/tmp.LrHI92UkQE/classes/io/sixiang/MainActivity$8.class
  /tmp/tmp.LrHI92UkQE/classes/io/sixiang/MainActivity$9.class
  /tmp/tmp.LrHI92UkQE/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.LrHI92UkQE/classes/io/sixiang/BinderBridge.class
  /tmp/tmp.LrHI92UkQE/classes/io/sixiang/MainActivity$3.class
  /tmp/tmp.LrHI92UkQE/classes/io/sixiang/MainActivity$2.class
  /tmp/tmp.LrHI92UkQE/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.LrHI92UkQE/classes/io/sixiang/MainActivity$19.class
  /tmp/tmp.LrHI92UkQE/classes/io/sixiang/MainActivity$16.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 37076 Nov 28 19:31 /tmp/tmp.LrHI92UkQE/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 28 19:31 /tmp/tmp.LrHI92UkQE/base.apk

== stage payload ==
/tmp/tmp.LrHI92UkQE/stage/assets:
total 3632
-rw-r--r-- 1 runner runner 3671043 Nov 28 19:31 guest.zip
-rwxr-xr-x 1 runner runner   43752 Nov 28 19:31 sx

/tmp/tmp.LrHI92UkQE/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 28 19:31 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (6864 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    37076  2026-11-28 19:31   classes.dex
        0  2026-11-28 19:31   lib/
        0  2026-11-28 19:31   lib/arm64-v8a/
   892584  2026-11-28 19:31   lib/arm64-v8a/libmini_loader.so
     6864  2026-11-28 19:31   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-28 19:31   assets/
    43752  2026-11-28 19:31   assets/sx
  3671043  2026-11-28 19:31   assets/guest.zip
---------                     -------
  4653867                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 28 19:31 sixiang/app/dist/SiXiang.apk

sha256: 547237410641a1f1b9e10f12bc26044e11579dd1536b9d5799834db27fd14e78
DONE
```
