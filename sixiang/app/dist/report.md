# SiXiang.apk

commit: `22ab029572d2672d71a898ca08851a54cbe86b2a`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46226590847

## dist
```
total 4312
-rw-r--r-- 1 runner runner 4145947 Nov 29 04:51 SiXiang.apk
-rw-r--r-- 1 runner runner    4674 Nov 29 04:51 build.log
-rw-r--r-- 1 runner runner    1648 Nov 29 04:51 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 29 04:51 report.md
-rw-r--r-- 1 runner runner   10036 Nov 29 04:51 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 29 04:51 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 29 04:51 ui.txt
```
## sha256
```
b923c62eee49c293088d04b047842acb009debe475e6c0bd9e165794e7078ce7  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.fKfWizPxVy/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.fKfWizPxVy/classes/io/sixiang/BinderBridge.class
  /tmp/tmp.fKfWizPxVy/classes/io/sixiang/MainActivity$9$1.class
  /tmp/tmp.fKfWizPxVy/classes/io/sixiang/MainActivity$24.class
  /tmp/tmp.fKfWizPxVy/classes/io/sixiang/MainActivity$18$1.class
  /tmp/tmp.fKfWizPxVy/classes/io/sixiang/MainActivity$3.class
  /tmp/tmp.fKfWizPxVy/classes/io/sixiang/MainActivity$2.class
  /tmp/tmp.fKfWizPxVy/classes/io/sixiang/MainActivity$28$1.class
  /tmp/tmp.fKfWizPxVy/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.fKfWizPxVy/classes/io/sixiang/MainActivity$19.class
  /tmp/tmp.fKfWizPxVy/classes/io/sixiang/MainActivity$16.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 50148 Nov 29 04:51 /tmp/tmp.fKfWizPxVy/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1571 Nov 29 04:51 /tmp/tmp.fKfWizPxVy/base.apk

== stage payload ==
/tmp/tmp.fKfWizPxVy/stage/assets:
total 3644
-rw-r--r-- 1 runner runner 3671047 Nov 29 04:51 guest.zip
-rwxr-xr-x 1 runner runner   56720 Nov 29 04:51 sx

/tmp/tmp.fKfWizPxVy/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 29 04:51 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
     2040  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    50148  2026-11-29 04:51   classes.dex
        0  2026-11-29 04:51   lib/
        0  2026-11-29 04:51   lib/arm64-v8a/
   892584  2026-11-29 04:51   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-29 04:51   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-29 04:51   assets/
    56720  2026-11-29 04:51   assets/sx
  3671047  2026-11-29 04:51   assets/guest.zip
---------                     -------
  4690299                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 29 04:51 sixiang/app/dist/SiXiang.apk

sha256: b923c62eee49c293088d04b047842acb009debe475e6c0bd9e165794e7078ce7
DONE
```
