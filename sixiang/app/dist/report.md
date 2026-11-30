# SiXiang.apk

commit: `35d2c251e2d62633e0759e75bebd10398a8d874f`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46537637839

## dist
```
total 4484
-rw-r--r-- 1 runner runner 4322162 Nov 30 23:34 SiXiang.apk
-rw-r--r-- 1 runner runner    5997 Nov 30 23:34 build.log
-rw-r--r-- 1 runner runner    1684 Nov 30 23:34 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 30 23:34 report.md
-rw-r--r-- 1 runner runner   10036 Nov 30 23:33 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 30 23:33 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 30 23:33 ui.txt
```
## sha256
```
254b0c2e43ebb6810974439edeb240727826f0064aaa66311d1b6cbf0a50e6cd  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.7nWRt05O07/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.7nWRt05O07/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.7nWRt05O07/classes/io/sixiang/MainActivity$9.class
  /tmp/tmp.7nWRt05O07/classes/io/sixiang/GuestAppActivity.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 74444 Nov 30 23:33 /tmp/tmp.7nWRt05O07/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1611 Nov 30 23:33 /tmp/tmp.7nWRt05O07/base.apk

== sample guest APK (runs in GuestAppActivity) ==
Note: sixiang/guestapp/src/io/sixiang/sample/MainActivity.java uses or overrides a deprecated API.
Note: Recompile with -Xlint:deprecation for details.
-rw-r--r-- 1 runner runner 16809 Nov 30 23:34 /tmp/tmp.7nWRt05O07/stage/assets/sample.apk

== stage payload ==
/tmp/tmp.7nWRt05O07/stage/assets:
total 3816
-rw-r--r-- 1 runner runner 3828868 Nov 30 23:34 guest.zip
-rw-r--r-- 1 runner runner   16809 Nov 30 23:34 sample.apk
-rwxr-xr-x 1 runner runner   56720 Nov 30 23:34 sx

/tmp/tmp.7nWRt05O07/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 30 23:34 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
      560  1980-01-01 00:00   resources.arsc
    74444  2026-11-30 23:33   classes.dex
        0  2026-11-30 23:33   lib/
        0  2026-11-30 23:34   lib/arm64-v8a/
   892584  2026-11-30 23:34   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-30 23:34   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-30 23:34   assets/
  3828868  2026-11-30 23:34   assets/guest.zip
    16809  2026-11-30 23:34   assets/sample.apk
    56720  2026-11-30 23:34   assets/sx
---------                     -------
  4889389                     11 files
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
-rw-r--r-- 1 runner runner 4.2M Nov 30 23:34 sixiang/app/dist/SiXiang.apk

sha256: 254b0c2e43ebb6810974439edeb240727826f0064aaa66311d1b6cbf0a50e6cd
DONE
```
