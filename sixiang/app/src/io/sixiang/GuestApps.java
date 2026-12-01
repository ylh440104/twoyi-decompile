package io.sixiang;

import android.content.Context;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.net.Uri;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.List;

/** The APKs that live in files/guestapps and the metadata the launcher needs. */
public class GuestApps {

    public static class App {
        public final File file;
        public final String pkg;
        public final String label;
        public final String activity;

        App(File file, String pkg, String label, String activity) {
            this.file = file;
            this.pkg = pkg;
            this.label = label;
            this.activity = activity;
        }
    }

    public static File dir(Context ctx) {
        File d = new File(ctx.getFilesDir(), "guestapps");
        if (!d.isDirectory()) d.mkdirs();
        return d;
    }

    public static void ensureSample(Context ctx) {
        File out = new File(dir(ctx), "sample.apk");
        if (out.isFile() && out.length() > 0) return;
        try {
            InputStream in = ctx.getAssets().open("sample.apk");
            OutputStream o = new FileOutputStream(out);
            try {
                byte[] buf = new byte[65536];
                int n;
                while ((n = in.read(buf)) > 0) o.write(buf, 0, n);
            } finally {
                try { in.close(); } catch (Throwable ignored) {}
                try { o.close(); } catch (Throwable ignored) {}
            }
        } catch (Throwable ignored) {
        }
    }

    public static List<App> scan(Context ctx) {
        ensureSample(ctx);
        List<App> out = new ArrayList<App>();
        File[] files = dir(ctx).listFiles();
        if (files == null) return out;
        PackageManager pm = ctx.getPackageManager();
        for (File f : files) {
            if (!f.isFile() || !f.getName().endsWith(".apk")) continue;
            App a = read(pm, f);
            if (a != null) out.add(a);
        }
        Collections.sort(out, new Comparator<App>() {
            public int compare(App a, App b) {
                return a.label.compareToIgnoreCase(b.label);
            }
        });
        return out;
    }

    private static App read(PackageManager pm, File f) {
        try {
            PackageInfo pi = pm.getPackageArchiveInfo(f.getAbsolutePath(),
                    PackageManager.GET_ACTIVITIES | PackageManager.GET_META_DATA);
            if (pi == null) return null;
            ApplicationInfo ai = pi.applicationInfo;
            if (ai != null) {
                ai.sourceDir = f.getAbsolutePath();
                ai.publicSourceDir = f.getAbsolutePath();
            }
            String label = pi.packageName;
            try {
                if (ai != null) {
                    CharSequence cs = pm.getApplicationLabel(ai);
                    if (cs != null && cs.length() > 0) label = cs.toString();
                }
            } catch (Throwable ignored) {
            }
            String activity = null;
            if (pi.activities != null && pi.activities.length > 0) {
                activity = pi.activities[0].name;
            }
            return new App(f, pi.packageName, label, activity);
        } catch (Throwable t) {
            return null;
        }
    }

    /** Copies a content:// APK into files/guestapps and returns its metadata. */
    public static App install(Context ctx, Uri uri) throws Exception {
        InputStream in = ctx.getContentResolver().openInputStream(uri);
        if (in == null) throw new Exception("cannot open " + uri);
        File out = new File(dir(ctx), "imported-" + System.currentTimeMillis() + ".apk");
        copy(in, out);
        App a = read(ctx.getPackageManager(), out);
        if (a == null) {
            //noinspection ResultOfMethodCallIgnored
            out.delete();
            throw new Exception("not a valid APK");
        }
        return a;
    }

    /** Copies a filesystem APK (used by adb-driven tests and file paths). */
    public static App installPath(Context ctx, String path) throws Exception {
        File src = new File(path);
        if (!src.isFile()) throw new Exception("no file " + path);
        File out = new File(dir(ctx), "imported-" + System.currentTimeMillis() + ".apk");
        InputStream in = new java.io.FileInputStream(src);
        try {
            copy(in, out);
        } finally {
            try { in.close(); } catch (Throwable ignored) {}
        }
        App a = read(ctx.getPackageManager(), out);
        if (a == null) {
            //noinspection ResultOfMethodCallIgnored
            out.delete();
            throw new Exception("not a valid APK");
        }
        return a;
    }

    private static void copy(InputStream in, File out) throws Exception {
        OutputStream o = new FileOutputStream(out);
        try {
            byte[] buf = new byte[65536];
            int n;
            while ((n = in.read(buf)) > 0) o.write(buf, 0, n);
        } finally {
            try { in.close(); } catch (Throwable ignored) {}
            try { o.close(); } catch (Throwable ignored) {}
        }
    }
}