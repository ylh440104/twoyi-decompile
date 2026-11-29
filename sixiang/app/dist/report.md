# SiXiang.apk

commit: `6f0c662a69874a0de7d7c32a79da50e7ceed71a8`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46230168983

## dist
```
total 4476
-rw-r--r-- 1 runner runner 4313970 Nov 29 05:41 SiXiang.apk
-rw-r--r-- 1 runner runner    5463 Nov 29 05:41 build.log
-rw-r--r-- 1 runner runner    1684 Nov 29 05:41 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 29 05:41 report.md
-rw-r--r-- 1 runner runner   10036 Nov 29 05:40 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 29 05:40 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 29 05:40 ui.txt
```
## sha256
```
ff3124d75f0fe677caaabdb958165f2aff8c299e90289b0770d6aee8a91f273b  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.ndymw6wqqv/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.ndymw6wqqv/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.ndymw6wqqv/classes/io/sixiang/MainActivity$9.class
  /tmp/tmp.ndymw6wqqv/classes/io/sixiang/GuestAppActivity.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 60812 Nov 29 05:41 /tmp/tmp.ndymw6wqqv/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1615 Nov 29 05:41 /tmp/tmp.ndymw6wqqv/base.apk

== sample guest APK (runs in GuestAppActivity) ==
Note: sixiang/guestapp/src/io/sixiang/sample/MainActivity.java uses or overrides a deprecated API.
Note: Recompile with -Xlint:deprecation for details.
-rw-r--r-- 1 runner runner 16809 Nov 29 05:41 /tmp/tmp.ndymw6wqqv/stage/assets/sample.apk

== stage payload ==
/tmp/tmp.ndymw6wqqv/stage/assets:
total 3816
-rw-r--r-- 1 runner runner 3828868 Nov 29 05:41 guest.zip
-rw-r--r-- 1 runner runner   16809 Nov 29 05:41 sample.apk
-rwxr-xr-x 1 runner runner   56720 Nov 29 05:41 sx

/tmp/tmp.ndymw6wqqv/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 29 05:41 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
      560  1980-01-01 00:00   resources.arsc
    60812  2026-11-29 05:41   classes.dex
        0  2026-11-29 05:41   lib/
        0  2026-11-29 05:41   lib/arm64-v8a/
   892584  2026-11-29 05:41   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-29 05:41   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-29 05:41   assets/
  3828868  2026-11-29 05:41   assets/guest.zip
    16809  2026-11-29 05:41   assets/sample.apk
    56720  2026-11-29 05:41   assets/sx
---------                     -------
  4875757                     11 files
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
-rw-r--r-- 1 runner runner 4.2M Nov 29 05:41 sixiang/app/dist/SiXiang.apk

sha256: ff3124d75f0fe677caaabdb958165f2aff8c299e90289b0770d6aee8a91f273b
DONE
```
