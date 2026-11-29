# SiXiang.apk

commit: `c846c8fcaf251aae8fa9d3981c73578e5f749659`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46205341307

## dist
```
total 4308
-rw-r--r-- 1 runner runner 4141851 Nov 29 00:14 SiXiang.apk
-rw-r--r-- 1 runner runner    4422 Nov 29 00:14 build.log
-rw-r--r-- 1 runner runner    1648 Nov 29 00:14 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 29 00:14 report.md
-rw-r--r-- 1 runner runner   10036 Nov 29 00:13 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 29 00:13 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 29 00:13 ui.txt
```
## sha256
```
c8a0faae4dbc9d78418a9d2c7130abe0536be4fd5d84d41e4c59412348e6aa71  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.JMcHB4MPsZ/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.JMcHB4MPsZ/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.JMcHB4MPsZ/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.JMcHB4MPsZ/classes/io/sixiang/MainActivity$15$1.class
  /tmp/tmp.JMcHB4MPsZ/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.JMcHB4MPsZ/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.JMcHB4MPsZ/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.JMcHB4MPsZ/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.JMcHB4MPsZ/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.JMcHB4MPsZ/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.JMcHB4MPsZ/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 45908 Nov 29 00:14 /tmp/tmp.JMcHB4MPsZ/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 29 00:14 /tmp/tmp.JMcHB4MPsZ/base.apk

== stage payload ==
/tmp/tmp.JMcHB4MPsZ/stage/assets:
total 3644
-rw-r--r-- 1 runner runner 3671043 Nov 29 00:14 guest.zip
-rwxr-xr-x 1 runner runner   56392 Nov 29 00:14 sx

/tmp/tmp.JMcHB4MPsZ/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 29 00:14 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (17200 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    45908  2026-11-29 00:14   classes.dex
        0  2026-11-29 00:14   lib/
        0  2026-11-29 00:14   lib/arm64-v8a/
   892584  2026-11-29 00:14   lib/arm64-v8a/libmini_loader.so
    17200  2026-11-29 00:14   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-29 00:14   assets/
  3671043  2026-11-29 00:14   assets/guest.zip
    56392  2026-11-29 00:14   assets/sx
---------                     -------
  4685675                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 29 00:14 sixiang/app/dist/SiXiang.apk

sha256: c8a0faae4dbc9d78418a9d2c7130abe0536be4fd5d84d41e4c59412348e6aa71
DONE
```
