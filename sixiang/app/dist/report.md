# SiXiang.apk

commit: `4adad89152b679dcca4a60a14373296c8a13b775`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46231792144

## dist
```
total 4480
-rw-r--r-- 1 runner runner 4318066 Nov 29 06:04 SiXiang.apk
-rw-r--r-- 1 runner runner    5463 Nov 29 06:04 build.log
-rw-r--r-- 1 runner runner    1684 Nov 29 06:04 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 29 06:04 report.md
-rw-r--r-- 1 runner runner   10036 Nov 29 06:03 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 29 06:03 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 29 06:03 ui.txt
```
## sha256
```
2ff752d11def4a1ee541ac5f9e88952ed48759463f48388f6fc541c95c3e0487  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.xd8p28fF29/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.xd8p28fF29/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.xd8p28fF29/classes/io/sixiang/MainActivity$9.class
  /tmp/tmp.xd8p28fF29/classes/io/sixiang/GuestAppActivity.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 61556 Nov 29 06:04 /tmp/tmp.xd8p28fF29/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1615 Nov 29 06:04 /tmp/tmp.xd8p28fF29/base.apk

== sample guest APK (runs in GuestAppActivity) ==
Note: sixiang/guestapp/src/io/sixiang/sample/MainActivity.java uses or overrides a deprecated API.
Note: Recompile with -Xlint:deprecation for details.
-rw-r--r-- 1 runner runner 16809 Nov 29 06:04 /tmp/tmp.xd8p28fF29/stage/assets/sample.apk

== stage payload ==
/tmp/tmp.xd8p28fF29/stage/assets:
total 3816
-rw-r--r-- 1 runner runner 3828868 Nov 29 06:04 guest.zip
-rw-r--r-- 1 runner runner   16809 Nov 29 06:04 sample.apk
-rwxr-xr-x 1 runner runner   56720 Nov 29 06:04 sx

/tmp/tmp.xd8p28fF29/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 29 06:04 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
      560  1980-01-01 00:00   resources.arsc
    61556  2026-11-29 06:04   classes.dex
        0  2026-11-29 06:04   lib/
        0  2026-11-29 06:04   lib/arm64-v8a/
   892584  2026-11-29 06:04   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-29 06:04   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-29 06:04   assets/
  3828868  2026-11-29 06:04   assets/guest.zip
    16809  2026-11-29 06:04   assets/sample.apk
    56720  2026-11-29 06:04   assets/sx
---------                     -------
  4876501                     11 files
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
-rw-r--r-- 1 runner runner 4.2M Nov 29 06:04 sixiang/app/dist/SiXiang.apk

sha256: 2ff752d11def4a1ee541ac5f9e88952ed48759463f48388f6fc541c95c3e0487
DONE
```
