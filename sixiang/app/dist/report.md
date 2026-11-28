# SiXiang.apk

commit: `90d1ecf7e8077b3d39775664fb7729c05b8f9f23`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46186270110

## dist
```
total 4300
-rw-r--r-- 1 runner runner 4133659 Nov 28 20:25 SiXiang.apk
-rw-r--r-- 1 runner runner    4105 Nov 28 20:25 build.log
-rw-r--r-- 1 runner runner    1648 Nov 28 20:25 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 28 20:25 report.md
-rw-r--r-- 1 runner runner   10036 Nov 28 20:25 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 28 20:25 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 28 20:25 ui.txt
```
## sha256
```
7fb20a57acef568f7afe43cb4ea3b31015006dffe4fd893b7e38f9e61422e4ab  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
  /tmp/tmp.nFP1Nl9CWb/classes/io/sixiang/MainActivity$18.class
  /tmp/tmp.nFP1Nl9CWb/classes/io/sixiang/MainActivity$11.class
  /tmp/tmp.nFP1Nl9CWb/classes/io/sixiang/MainActivity$7$1.class
  /tmp/tmp.nFP1Nl9CWb/classes/io/sixiang/MainActivity$FrameView$1.class
  /tmp/tmp.nFP1Nl9CWb/classes/io/sixiang/MainActivity$FrameView.class
  /tmp/tmp.nFP1Nl9CWb/classes/io/sixiang/MainActivity$10.class
  /tmp/tmp.nFP1Nl9CWb/classes/io/sixiang/MainActivity$15.class
  /tmp/tmp.nFP1Nl9CWb/classes/io/sixiang/MainActivity$4.class
  /tmp/tmp.nFP1Nl9CWb/classes/io/sixiang/MainActivity$14.class
  /tmp/tmp.nFP1Nl9CWb/classes/io/sixiang/MainActivity$20.class
  /tmp/tmp.nFP1Nl9CWb/classes/io/sixiang/MainActivity$9.class

== d8 (dex) ==
-rw-r--r-- 1 runner runner 41044 Nov 28 20:25 /tmp/tmp.nFP1Nl9CWb/classes.dex

== aapt2 ==
values_strings.arsc.flat
-rw-r--r-- 1 runner runner 1555 Nov 28 20:25 /tmp/tmp.nFP1Nl9CWb/base.apk

== stage payload ==
/tmp/tmp.nFP1Nl9CWb/stage/assets:
total 3636
-rw-r--r-- 1 runner runner 3671043 Nov 28 20:25 guest.zip
-rwxr-xr-x 1 runner runner   48408 Nov 28 20:25 sx

/tmp/tmp.nFP1Nl9CWb/stage/lib/arm64-v8a:
total 872
-rwxr-xr-x 1 runner runner 892584 Nov 28 20:25 libmini_loader.so
  ndk sysroot: /usr/local/lib/android/sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
  binder headers: binder_ibinder.h binder_ibinder_jni.h binder_parcel.h binder_parcel_jni.h binder_status.h 
  jni: lib/arm64-v8a/libsixiang_binder.so (12688 B)

== assemble ==
     1988  1980-01-01 00:00   AndroidManifest.xml
      560  1980-01-01 00:00   resources.arsc
    41044  2026-11-28 20:25   classes.dex
        0  2026-11-28 20:25   lib/
        0  2026-11-28 20:25   lib/arm64-v8a/
   892584  2026-11-28 20:25   lib/arm64-v8a/libmini_loader.so
    12688  2026-11-28 20:25   lib/arm64-v8a/libsixiang_binder.so
        0  2026-11-28 20:25   assets/
  3671043  2026-11-28 20:25   assets/guest.zip
    48408  2026-11-28 20:25   assets/sx
---------                     -------
  4668315                     10 files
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
-rw-r--r-- 1 runner runner 4.0M Nov 28 20:25 sixiang/app/dist/SiXiang.apk

sha256: 7fb20a57acef568f7afe43cb4ea3b31015006dffe4fd893b7e38f9e61422e4ab
DONE
```
