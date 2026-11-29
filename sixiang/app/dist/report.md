# SiXiang.apk

commit: `94e31bcebfb65dec6149f0ba8123a576f52443aa`

run: https://github.com/ylh440104/twoyi-decompile/actions/runs/46228892202

## dist
```
total 4460
-rw-r--r-- 1 runner runner 4301595 Nov 29 05:22 SiXiang.apk
-rw-r--r-- 1 runner runner    2262 Nov 29 05:23 build.log
-rw-r--r-- 1 runner runner    1648 Nov 29 05:23 inspect.txt
-rw-r--r-- 1 runner runner     155 Nov 29 05:23 report.md
-rw-r--r-- 1 runner runner   10036 Nov 29 05:22 ui-log.txt
-rw-r--r-- 1 runner runner  232870 Nov 29 05:22 ui.png
-rw-r--r-- 1 runner runner    1008 Nov 29 05:22 ui.txt
```
## sha256
```
8ccdb59aa5dacff6b66edd330d7899fa2e48791811684a138a1d924844f9775e  sixiang/app/dist/SiXiang.apk
```
## build.log tail
```
build-tools: /home/runner/android-sdk/build-tools/33.0.2
platform   : /home/runner/android-sdk/platforms/android-33
javac      : javac 17.0.21.1
work: /tmp/tmp.rsdgxR6GJV

== javac ==
sixiang/app/src/io/sixiang/GuestAppActivity.java:221: error: method onCreate in class Activity cannot be applied to given types;
        guest.onCreate(null);
             ^
  required: Bundle
  found:    <null>
  reason: onCreate(Bundle) has protected access in Activity
sixiang/app/src/io/sixiang/GuestAppActivity.java:222: error: onStart() has protected access in Activity
        guest.onStart();
             ^
sixiang/app/src/io/sixiang/GuestAppActivity.java:223: error: onResume() has protected access in Activity
        guest.onResume();
             ^
sixiang/app/src/io/sixiang/GuestAppActivity.java:225: error: onPostResume() has protected access in Activity
        try { guest.onPostResume(); } catch (Throwable t) { Log.w(TAG, "onPostResume", t); }
                   ^
sixiang/app/src/io/sixiang/GuestAppActivity.java:294: error: onPause() has protected access in Activity
        try { if (guestResumed) guest.onPause(); } catch (Throwable ignored) {}
                                     ^
sixiang/app/src/io/sixiang/GuestAppActivity.java:295: error: onStop() has protected access in Activity
        try { if (guestResumed) guest.onStop(); } catch (Throwable ignored) {}
                                     ^
sixiang/app/src/io/sixiang/GuestAppActivity.java:296: error: onDestroy() has protected access in Activity
        try { guest.onDestroy(); } catch (Throwable ignored) {}
                   ^
sixiang/app/src/io/sixiang/MainActivity.java:294: error: cannot find symbol
                Intent i = new Intent(MainActivity.this, GuestAppActivity.class);
                ^
  symbol: class Intent
sixiang/app/src/io/sixiang/MainActivity.java:294: error: cannot find symbol
                Intent i = new Intent(MainActivity.this, GuestAppActivity.class);
                               ^
  symbol: class Intent
Note: sixiang/app/src/io/sixiang/GuestAppActivity.java uses or overrides a deprecated API.
Note: Recompile with -Xlint:deprecation for details.
Note: Some messages have been simplified; recompile with -Xdiags:verbose to get full output
9 errors
```
