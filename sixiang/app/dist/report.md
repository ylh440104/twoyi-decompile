# SiXiang.apk

commit: `5df842d0035547977bb7843e2ba44bbc92fb411a`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46180254191

## dist
```
total 4288
-rw-r--r-- 1 runner runner 4125467 Nov 28 19:16 SiXiang.apk
-rw-r--r-- 1 runner runner    3904 Nov 28 19:16 build.log
-rw-r--r-- 1 runner runner    1648 Nov 28 19:16 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 28 19:16 report.md
-rw-r--r-- 1 runner runner   10036 Nov 28 19:16 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 28 19:16 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 28 19:16 ui.txt
```
## sha256
```
5dc929d22bb17c59f5be691ae8caea7272e86079d341563126d8a81f128b8f00  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.xvvJOet8D0/classes/io/sixiang/MainActivity$19$1.class
  /tmp/tmp.xvvJOet8D0/classes/io/sixiang/BinderBridge.class
  /tmp/tmp.xvvJOet8D0/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.xvvJOet8D0/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.xvvJOet8D0/classes/io/sixiang/MainActivity$7$1.class
  /tmp/tmp.xvvJOet8D0/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.xvvJOet8D0/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.xvvJOet8D0/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.xvvJOet8D0/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.xvvJOet8D0/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.xvvJOet8D0/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 36176 Nov 28 19:16 /tmp/tmp.xvvJOet8D0/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 28 19:16 /tmp/tmp.xvvJOet8D0/base.apk

== stage payload ==
/tmp/tmp.xvvJOet8D0/stage/assets:
total 3632
-rw-r--r-- 1 runner runner 3671043 Nov 28 19:16 guest.zip
-rwxr-xr-x 1 runner runner   43752 Nov 28 19:16 sx

/tmp/tmp.xvvJOet8D0/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 28 19:16 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (6864 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    36176  2026-11-28 19:16   classes.dex
        0  2026-11-28 19:16   lib/
        0  2026-11-28 19:16   lib/arm64-v8a/
   892584  2026-11-28 19:16   lib/arm64-v8a/libmini_loader.so
     6864  2026-11-28 19:16   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-28 19:16   assets/
  3671043  2026-11-28 19:16   assets/guest.zip
    43752  2026-11-28 19:16   assets/sx
---------                     -------
  4652967                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 28 19:16 sixiang/app/dist/SiXiang.apk

sha256: 5dc929d22bb17c59f5be691ae8caea7272e86079d341563126d8a81f128b8f00
DONE
```
