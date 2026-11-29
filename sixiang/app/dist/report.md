# SiXiang.apk

commit: `6fe7658ff4e2c8d978c9abf9f093c49854e636e7`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46210536215

## dist
```
total 4312
-rw-r--r-- 1 runner runner 4145947 Nov 29 01:18 SiXiang.apk
-rw-r--r-- 1 runner runner    4611 Nov 29 01:18 build.log
-rw-r--r-- 1 runner runner    1648 Nov 29 01:18 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 29 01:18 report.md
-rw-r--r-- 1 runner runner   10036 Nov 29 01:18 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 29 01:18 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 29 01:18 ui.txt
```
## sha256
```
15e8a45b50953a5395377251b7543c500da2ffdc49667591775d3922afda4b69  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.6rzJJjsfW1/classes/io/sixiang/BinderBridge.class
  /tmp/tmp.6rzJJjsfW1/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.6rzJJjsfW1/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.6rzJJjsfW1/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.6rzJJjsfW1/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.6rzJJjsfW1/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.6rzJJjsfW1/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.6rzJJjsfW1/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.6rzJJjsfW1/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.6rzJJjsfW1/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.6rzJJjsfW1/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 49144 Nov 29 01:18 /tmp/tmp.6rzJJjsfW1/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 29 01:18 /tmp/tmp.6rzJJjsfW1/base.apk

== stage payload ==
/tmp/tmp.6rzJJjsfW1/stage/assets:
total 3644
-rw-r--r-- 1 runner runner 3671043 Nov 29 01:18 guest.zip
-rwxr-xr-x 1 runner runner   56392 Nov 29 01:18 sx

/tmp/tmp.6rzJJjsfW1/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 29 01:18 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    49144  2026-11-29 01:18   classes.dex
        0  2026-11-29 01:18   lib/
        0  2026-11-29 01:18   lib/arm64-v8a/
   892584  2026-11-29 01:18   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-29 01:18   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-29 01:18   assets/
  3671043  2026-11-29 01:18   assets/guest.zip
    56392  2026-11-29 01:18   assets/sx
---------                     -------
  4688911                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 29 01:18 sixiang/app/dist/SiXiang.apk

sha256: 15e8a45b50953a5395377251b7543c500da2ffdc49667591775d3922afda4b69
DONE
```
