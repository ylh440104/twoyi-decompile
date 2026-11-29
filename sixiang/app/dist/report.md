# SiXiang.apk

commit: `d0beb4fb6ed8bb2f5df95c15744d78456e1902d4`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46210919408

## dist
```
total 4312
-rw-r--r-- 1 runner runner 4145947 Nov 29 01:23 SiXiang.apk
-rw-r--r-- 1 runner runner    4611 Nov 29 01:23 build.log
-rw-r--r-- 1 runner runner    1648 Nov 29 01:23 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 29 01:23 report.md
-rw-r--r-- 1 runner runner   10036 Nov 29 01:23 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 29 01:23 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 29 01:23 ui.txt
```
## sha256
```
02d3ac01d2dad86a83976556b8198bd25aa6485ca6d7b645b7cfcb4091f4be3a  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.wg407COxzC/classes/io/sixiang/BinderBridge.class
  /tmp/tmp.wg407COxzC/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.wg407COxzC/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.wg407COxzC/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.wg407COxzC/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.wg407COxzC/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.wg407COxzC/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.wg407COxzC/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.wg407COxzC/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.wg407COxzC/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.wg407COxzC/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 49144 Nov 29 01:23 /tmp/tmp.wg407COxzC/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 29 01:23 /tmp/tmp.wg407COxzC/base.apk

== stage payload ==
/tmp/tmp.wg407COxzC/stage/assets:
total 3644
-rw-r--r-- 1 runner runner 3671043 Nov 29 01:23 guest.zip
-rwxr-xr-x 1 runner runner   56352 Nov 29 01:23 sx

/tmp/tmp.wg407COxzC/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 29 01:23 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    49144  2026-11-29 01:23   classes.dex
        0  2026-11-29 01:23   lib/
        0  2026-11-29 01:23   lib/arm64-v8a/
   892584  2026-11-29 01:23   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-29 01:23   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-29 01:23   assets/
  3671043  2026-11-29 01:23   assets/guest.zip
    56352  2026-11-29 01:23   assets/sx
---------                     -------
  4688871                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 29 01:23 sixiang/app/dist/SiXiang.apk

sha256: 02d3ac01d2dad86a83976556b8198bd25aa6485ca6d7b645b7cfcb4091f4be3a
DONE
```
