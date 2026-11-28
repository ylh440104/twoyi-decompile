# SiXiang.apk

commit: `ebc10dc98f89485348dc6dbb58583744a9a9df08`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46177862742

## dist
```
total 4280
-rw-r--r-- 1 runner runner 4117279 Nov 28 18:49 SiXiang.apk
-rw-r--r-- 1 runner runner    3853 Nov 28 18:49 build.log
-rw-r--r-- 1 runner runner    1652 Nov 28 18:49 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 28 18:49 report.md
-rw-r--r-- 1 runner runner   10036 Nov 28 18:48 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 28 18:48 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 28 18:48 ui.txt
```
## sha256
```
a8605dac8e4d26a2f8006c5ede3a70ec49a9573eced4a526a2409d25a3bff3ef  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.mdamx0nSLZ/classes/io/sixiang/MainActivity.class
  /tmp/tmp.mdamx0nSLZ/classes/io/sixiang/MainActivity$8.class
  /tmp/tmp.mdamx0nSLZ/classes/io/sixiang/BinderBridge.class
  /tmp/tmp.mdamx0nSLZ/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.mdamx0nSLZ/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.mdamx0nSLZ/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.mdamx0nSLZ/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.mdamx0nSLZ/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.mdamx0nSLZ/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.mdamx0nSLZ/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.mdamx0nSLZ/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 34268 Nov 28 18:49 /tmp/tmp.mdamx0nSLZ/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 28 18:49 /tmp/tmp.mdamx0nSLZ/base.apk

== stage payload ==
/tmp/tmp.mdamx0nSLZ/stage/assets:
total 3624
-rw-r--r-- 1 runner runner 3671043 Nov 28 18:49 guest.zip
-rwxr-xr-x 1 runner runner   33768 Nov 28 18:49 screen

/tmp/tmp.mdamx0nSLZ/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 28 18:49 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (6864 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    34268  2026-11-28 18:49   classes.dex
        0  2026-11-28 18:49   lib/
        0  2026-11-28 18:49   lib/arm64-v8a/
   892584  2026-11-28 18:49   lib/arm64-v8a/libmini_loader.so
     6864  2026-11-28 18:49   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-28 18:49   assets/
  3671043  2026-11-28 18:49   assets/guest.zip
    33768  2026-11-28 18:49   assets/screen
---------                     -------
  4641075                     10 files
  ok: lib/arm64-v8a/libmini_loader.so
  ok: assets/guest.zip
  ok: assets/screen
  ok: classes.dex

== align + sign ==
Signer #1 certificate DN: CN=SiXiang, OU=sixiang, O=sixiang, L=NA, ST=NA, C=CN
Signer #1 certificate SHA-256 digest: 26125d4761c9bc9e1143d90bcf1fd51b398a9cecff82b0d8d30fd3ddc6bdf792
Signer #1 certificate SHA-1 digest: 6d465928339b2db0c2b403794bca95506a721c77
Signer #1 certificate MD5 digest: ef6fc5e26ec56205a07f38564189ae7a
signer sha256: 26125d4761c9bc9e1143d90bcf1fd51b398a9cecff82b0d8d30fd3ddc6bdf792
-rw-r--r-- 1 runner runner 4.0M Nov 28 18:49 sixiang/app/dist/SiXiang.apk

sha256: a8605dac8e4d26a2f8006c5ede3a70ec49a9573eced4a526a2409d25a3bff3ef
DONE
```
