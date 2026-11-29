# SiXiang.apk

commit: `dfb533b92e6ba9214dcc787d84955ace8fef8122`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46229091302

## dist
```
total 4480
-rw-r--r-- 1 runner runner 4318159 Nov 29 05:26 SiXiang.apk
-rw-r--r-- 1 runner runner    5537 Nov 29 05:26 build.log
-rw-r--r-- 1 runner runner    1738 Nov 29 05:26 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 29 05:26 report.md
-rw-r--r-- 1 runner runner   10036 Nov 29 05:25 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 29 05:25 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 29 05:25 ui.txt
```
## sha256
```
991342169ad14d64ece6a635b6a56cdf2a4809feb8c4c8d9ff6ab2116f2539ed  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.mvCOP9Gt5f/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.mvCOP9Gt5f/classes/io/sixiang/MainActivity$9.class
  /tmp/tmp.mvCOP9Gt5f/classes/io/sixiang/GuestAppActivity.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 60036 Nov 29 05:26 /tmp/tmp.mvCOP9Gt5f/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1615 Nov 29 05:26 /tmp/tmp.mvCOP9Gt5f/base.apk

== sample guest APK (runs in GuestAppActivity) ==
Note: sixiang/guestapp/src/io/sixiang/sample/MainActivity.java uses or overrides a deprecated API.
Note: Recompile with -Xlint:deprecation for details.
-rw-r--r-- 1 runner runner 16809 Nov 29 05:26 /tmp/tmp.mvCOP9Gt5f/stage/assets/sample.apk

== stage payload ==
/tmp/tmp.mvCOP9Gt5f/stage/assets:
total 3824
-rw-r--r-- 1 runner runner 3828868 Nov 29 05:26 guest.zip
-rw-r--r-- 1 runner runner   16809 Nov 29 05:26 sample.apk
-rw-r--r-- 1 runner runner    6686 Nov 29 05:26 sample.apk.idsig
-rwxr-xr-x 1 runner runner   56720 Nov 29 05:26 sx

/tmp/tmp.mvCOP9Gt5f/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 29 05:26 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
    60036  2026-11-29 05:26   classes.dex
        0  2026-11-29 05:26   lib/
        0  2026-11-29 05:26   lib/arm64-v8a/
   892584  2026-11-29 05:26   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-29 05:26   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-29 05:26   assets/
  3828868  2026-11-29 05:26   assets/guest.zip
    16809  2026-11-29 05:26   assets/sample.apk
    56720  2026-11-29 05:26   assets/sx
     6686  2026-11-29 05:26   assets/sample.apk.idsig
---------                     -------
  4881667                     12 files
  ok: lib/arm64-v8a/libmini_loader.so
  ok: assets/guest.zip
  ok: assets/sx
  ok: assets/sample.apk
  ok: classes.dex

== align + sign ==
Signer #1 certificate DN: CN=SiXiang, OU=sixiang, O=sixiang, L=NA, ST=NA, C=CN
Signer #1 certificate SHA-256 digest: 26125d4761c9bc9e1143d90bcf1fd51b398a9cecff82b0d8d30fd3ddc6bdf792
Signer #1 certificate SHA-1 digest: 6d465928339b2db0c2b403794bca95506a721c77
Signer #1 certificate MD5 digest: ef6fc5e26ec56205a07f38564189ae7a
signer sha256: 26125d4761c9bc9e1143d90bcf1fd51b398a9cecff82b0d8d30fd3ddc6bdf792
-rw-r--r-- 1 runner runner 4.2M Nov 29 05:26 sixiang/app/dist/SiXiang.apk

sha256: 991342169ad14d64ece6a635b6a56cdf2a4809feb8c4c8d9ff6ab2116f2539ed
DONE
```
