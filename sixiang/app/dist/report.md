# SiXiang.apk

commit: `9a689a5c7aff69ca2be02356911cc911c15dfb99`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46207918373

## dist
```
total 4312
-rw-r--r-- 1 runner runner 4145947 Nov 29 00:46 SiXiang.apk
-rw-r--r-- 1 runner runner    4611 Nov 29 00:46 build.log
-rw-r--r-- 1 runner runner    1648 Nov 29 00:46 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 29 00:46 report.md
-rw-r--r-- 1 runner runner   10036 Nov 29 00:45 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 29 00:45 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 29 00:45 ui.txt
```
## sha256
```
4662ff3f5830687e7eaee54b88a5d53bdf2d26989fcc5da546335755e4767784  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.FruciVlEvz/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.FruciVlEvz/classes/io/sixiang/BinderBridge.class
  /tmp/tmp.FruciVlEvz/classes/io/sixiang/MainActivity$9$1.class
  /tmp/tmp.FruciVlEvz/classes/io/sixiang/MainActivity$24.class
  /tmp/tmp.FruciVlEvz/classes/io/sixiang/MainActivity$18$1.class
  /tmp/tmp.FruciVlEvz/classes/io/sixiang/MainActivity$3.class
  /tmp/tmp.FruciVlEvz/classes/io/sixiang/MainActivity$2.class
  /tmp/tmp.FruciVlEvz/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.FruciVlEvz/classes/io/sixiang/MainActivity$19.class
  /tmp/tmp.FruciVlEvz/classes/io/sixiang/MainActivity$27$1.class
  /tmp/tmp.FruciVlEvz/classes/io/sixiang/MainActivity$16.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 49144 Nov 29 00:46 /tmp/tmp.FruciVlEvz/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 29 00:46 /tmp/tmp.FruciVlEvz/base.apk

== stage payload ==
/tmp/tmp.FruciVlEvz/stage/assets:
total 3644
-rw-r--r-- 1 runner runner 3671043 Nov 29 00:46 guest.zip
-rwxr-xr-x 1 runner runner   56392 Nov 29 00:46 sx

/tmp/tmp.FruciVlEvz/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 29 00:46 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    49144  2026-11-29 00:46   classes.dex
        0  2026-11-29 00:46   lib/
        0  2026-11-29 00:46   lib/arm64-v8a/
   892584  2026-11-29 00:46   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-29 00:46   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-29 00:46   assets/
    56392  2026-11-29 00:46   assets/sx
  3671043  2026-11-29 00:46   assets/guest.zip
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
-rw-r--r-- 1 runner runner 4.0M Nov 29 00:46 sixiang/app/dist/SiXiang.apk

sha256: 4662ff3f5830687e7eaee54b88a5d53bdf2d26989fcc5da546335755e4767784
DONE
```
