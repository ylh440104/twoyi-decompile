# SiXiang.apk

commit: `b66c126b1e23eed06ea6003500377a76c1ea69e8`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46543096899

## dist
```
total 4492
-rw-r--r-- 1 runner runner 4330354 Dec  1 00:12 SiXiang.apk
-rw-r--r-- 1 runner runner    6578 Dec  1 00:12 build.log
-rw-r--r-- 1 runner runner    1684 Dec  1 00:12 inspect.txt
-rw-r--r-- 1 runner runner     155 Dec  1 00:12 report.md
-rw-r--r-- 1 runner runner   10036 Dec  1 00:11 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Dec  1 00:11 ui.png
-rw-r--r-- 1 runner runner    1008 Dec  1 00:11 ui.txt
```
## sha256
```
79b6d528e499a57fd10eb780ab378b86d703d4597aa50f1df6130bfb67780919  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.7fL3XrGgn1/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.7fL3XrGgn1/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.7fL3XrGgn1/classes/io/sixiang/MainActivity$9.class
  /tmp/tmp.7fL3XrGgn1/classes/io/sixiang/GuestAppActivity.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 93156 Dec  1 00:12 /tmp/tmp.7fL3XrGgn1/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1635 Dec  1 00:12 /tmp/tmp.7fL3XrGgn1/base.apk

== sample guest APK (runs in GuestAppActivity) ==
Note: sixiang/guestapp/src/io/sixiang/sample/MainActivity.java uses or overrides a deprecated API.
Note: Recompile with -Xlint:deprecation for details.
-rw-r--r-- 1 runner runner 16874 Dec  1 00:12 /tmp/tmp.7fL3XrGgn1/stage/assets/sample.apk

== stage payload ==
/tmp/tmp.7fL3XrGgn1/stage/assets:
total 3816
-rw-r--r-- 1 runner runner 3828868 Dec  1 00:12 guest.zip
-rw-r--r-- 1 runner runner   16874 Dec  1 00:12 sample.apk
-rwxr-xr-x 1 runner runner   56720 Dec  1 00:12 sx

/tmp/tmp.7fL3XrGgn1/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Dec  1 00:12 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
      560  1980-01-01 00:00   resources.arsc
    93156  2026-12-01 00:12   classes.dex
        0  2026-12-01 00:11   lib/
        0  2026-12-01 00:12   lib/arm64-v8a/
   892584  2026-12-01 00:12   lib/arm64-v8a/libmini_loader.so
    17200  2026-12-01 00:12   lib/arm64-v8a/libsixiang_binder.so
        0  2026-12-01 00:12   assets/
  3828868  2026-12-01 00:12   assets/guest.zip
    16874  2026-12-01 00:12   assets/sample.apk
    56720  2026-12-01 00:12   assets/sx
---------                     -------
  4908318                     11 files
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
-rw-r--r-- 1 runner runner 4.2M Dec  1 00:12 sixiang/app/dist/SiXiang.apk

sha256: 79b6d528e499a57fd10eb780ab378b86d703d4597aa50f1df6130bfb67780919
DONE
```
