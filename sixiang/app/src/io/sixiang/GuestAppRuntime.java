package io.sixiang;

import android.app.Activity;
import android.app.Application;
import android.app.Fragment;
import android.app.Instrumentation;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.res.AssetManager;
import android.content.res.Resources;
import android.os.Bundle;
import android.os.IBinder;
import android.util.Log;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewParent;
import android.view.Window;
import android.view.WindowManager;
import android.widget.FrameLayout;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.lang.reflect.Field;
import java.lang.reflect.Method;

import dalvik.system.DexClassLoader;

/**
 * Runs one Activity from a guest APK inside a host ViewGroup.
 *
 * The guest is not installed. Its dex is loaded with DexClassLoader; a
 * ContextThemeWrapper supplies its package name, resources, theme and data
 * directories; the Activity is instantiated and its content view is inserted
 * into the container. This is the app half of the user-space container.
 */
public class GuestAppRuntime {

    private static final String TAG = "SiXiang";

    private final Activity host;
    private final FrameLayout container;
    private final String apkPath;
    private final String activityName;
    private final Runnable onFinish;
    private final Bundle extras;

    private String pkg;
    private Activity guest;
    private Window guestWindow;
    private Application guestApp;
    private View guestContent;
    private boolean resumed;

    private GuestAppRuntime(Activity host, FrameLayout container,
                            String apkPath, String activityName,
                            Runnable onFinish, Bundle extras) {
        this.host = host;
        this.container = container;
        this.apkPath = apkPath;
        this.activityName = activityName;
        this.onFinish = onFinish;
        this.extras = extras;
    }

    public static GuestAppRuntime start(Activity host, FrameLayout container,
                                        String apkPath, String activityName)
            throws Exception {
        return start(host, container, apkPath, activityName, null, null);
    }

    public static GuestAppRuntime start(Activity host, FrameLayout container,
                                        String apkPath, String activityName,
                                        Runnable onFinish, Bundle extras) throws Exception {
        GuestAppRuntime r = new GuestAppRuntime(host, container, apkPath, activityName,
                onFinish, extras);
        r.launch();
        return r;
    }

    private String resolveApk() throws Exception {
        if (!"sample".equals(apkPath)) return apkPath;
        File dir = new File(host.getFilesDir(), "guestapps");
        if (!dir.isDirectory()) dir.mkdirs();
        File out = new File(dir, "sample.apk");
        InputStream in = host.getAssets().open("sample.apk");
        OutputStream o = new FileOutputStream(out);
        try {
            byte[] buf = new byte[65536];
            int n;
            while ((n = in.read(buf)) > 0) o.write(buf, 0, n);
        } finally {
            try { in.close(); } catch (Throwable ignored) {}
            try { o.close(); } catch (Throwable ignored) {}
        }
        return out.getAbsolutePath();
    }

    private void launch() throws Exception {
        String path = resolveApk();
        step("package");
        PackageManager pm = host.getPackageManager();
        PackageInfo pi = pm.getPackageArchiveInfo(path,
                PackageManager.GET_ACTIVITIES | PackageManager.GET_META_DATA);
        if (pi == null || pi.applicationInfo == null) throw new Exception("bad apk: " + path);
        ApplicationInfo ai = pi.applicationInfo;
        pkg = pi.packageName;
        ai.sourceDir = path;
        ai.publicSourceDir = path;
        String libDir = GuestApkLibs.extract(host, path, pi.packageName);
        if (libDir != null) ai.nativeLibraryDir = libDir;

        String className = activityName;
        if (className == null) {
            if (pi.activities == null || pi.activities.length == 0)
                throw new Exception("apk has no activity");
            className = pi.activities[0].name;
        }
        ActivityInfo info = null;
        if (pi.activities != null) {
            for (ActivityInfo a : pi.activities) {
                if (a.name.equals(className)) { info = a; break; }
            }
        }
        if (info == null) {
            info = new ActivityInfo();
            info.packageName = pi.packageName;
            info.name = className;
            info.applicationInfo = ai;
            info.exported = true;
        }
        if (info.applicationInfo == null) info.applicationInfo = ai;
        step("package ok " + pi.packageName);

        DexClassLoader loader = new DexClassLoader(path,
                host.getCodeCacheDir().getAbsolutePath(), libDir, host.getClassLoader());
        step("classloader");

        AssetManager am = AssetManager.class.newInstance();
        Method addAssetPath = AssetManager.class.getMethod("addAssetPath", String.class);
        try {
            addAssetPath.invoke(am, "/system/framework/framework-res.apk");
            step("framework resources");
        } catch (Throwable t) {
            Log.w(TAG, "framework-res", t);
        }
        addAssetPath.invoke(am, path);
        Resources res = new Resources(am, host.getResources().getDisplayMetrics(),
                host.getResources().getConfiguration());
        step("resources");

        GuestContext ctx = new GuestContext(host, loader, res, pi, pi.packageName);
        int theme = info.theme != 0 ? info.theme : ai.theme;
        if (theme != 0) ctx.setTheme(theme);
        step("context");

        guestApp = makeApplication(loader, ai, ctx);
        if (guestApp != null) {
            try { guestApp.onCreate(); } catch (Throwable t) { Log.w(TAG, "app onCreate", t); }
        }
        step("application");

        guest = (Activity) loader.loadClass(className).newInstance();
        step("activity " + className);

        IBinder token = activityToken();
        Intent guestIntent = new Intent();
        guestIntent.setComponent(new ComponentName(pi.packageName, className));
        if (extras != null) guestIntent.putExtras(extras);

        setField(guest, "mBase", ctx);
        setField(guest, "mResources", res);
        setField(guest, "mApplication", guestApp);
        setField(guest, "mIntent", guestIntent);
        setField(guest, "mComponent", new ComponentName(pi.packageName, className));
        setField(guest, "mActivityInfo", info);
        setField(guest, "mMainThread", mainThread());
        setField(guest, "mInstrumentation", new Instrumentation());
        setField(guest, "mToken", token);
        setField(guest, "mWindowManager", host.getWindowManager());
        setField(guest, "mParent", new GuestParent(this));
        step("fields");

        Class<?> phoneWindow = Class.forName("com.android.internal.policy.PhoneWindow");
        guestWindow = (Window) phoneWindow.getConstructor(Context.class).newInstance(ctx);
        guestWindow.setCallback(guest);
        try {
            Method swm = Window.class.getMethod("setWindowManager",
                    WindowManager.class, IBinder.class, String.class);
            swm.invoke(guestWindow, host.getWindowManager(), token, pi.packageName);
        } catch (Throwable t) {
            Log.w(TAG, "setWindowManager", t);
        }
        guestWindow.setLayout(WindowManager.LayoutParams.MATCH_PARENT,
                WindowManager.LayoutParams.MATCH_PARENT);
        setField(guest, "mWindow", guestWindow);
        step("window");
        attachFragments();

        call(guest, "onCreate", new Class[]{Bundle.class}, new Object[]{null});
        step("guest onCreate");
        call(guest, "onStart", new Class[0]);
        call(guest, "onResume", new Class[0]);
        resumed = true;
        try { call(guest, "onPostResume", new Class[0]); } catch (Throwable t) { Log.w(TAG, "onPostResume", t); }

        int contentId = host.getResources().getIdentifier("content", "id", "android");
        View content = guestWindow.findViewById(contentId);
        if (content == null) content = guestWindow.getDecorView();
        ViewParent parent = content.getParent();
        if (parent instanceof ViewGroup) ((ViewGroup) parent).removeView(content);
        content.setLayoutParams(new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));
        guestContent = content;
        container.addView(content, 0);
        step("content added");
        Log.i(TAG, "guest started: " + pi.packageName + "/" + className);
    }

    private Application makeApplication(DexClassLoader loader, ApplicationInfo ai, Context ctx) {
        Application app = null;
        try {
            String cn = ai.className;
            if (cn != null && cn.length() > 0 && !"android.app.Application".equals(cn)) {
                app = (Application) loader.loadClass(cn).newInstance();
            }
        } catch (Throwable t) {
            Log.w(TAG, "custom Application", t);
        }
        if (app == null) app = new Application();
        try {
            Method attach = Application.class.getDeclaredMethod("attach", Context.class);
            attach.setAccessible(true);
            attach.invoke(app, ctx);
        } catch (Throwable t) {
            try { setField(app, "mBase", ctx); } catch (Throwable ignored) {}
        }
        return app;
    }

    private Object mainThread() throws Exception {
        Class<?> at = Class.forName("android.app.ActivityThread");
        return at.getMethod("currentActivityThread").invoke(null);
    }

    private IBinder activityToken() {
        try {
            Method m = Activity.class.getMethod("getActivityToken");
            Object v = m.invoke(host);
            if (v instanceof IBinder) return (IBinder) v;
        } catch (Throwable ignored) {
        }
        try {
            return host.getWindow().getDecorView().getWindowToken();
        } catch (Throwable ignored) {
            return null;
        }
    }

    private void attachFragments() {
        try {
            Field f = null;
            Class<?> c = Activity.class;
            while (c != null) {
                try {
                    f = c.getDeclaredField("mFragments");
                    break;
                } catch (NoSuchFieldException e) {
                    c = c.getSuperclass();
                }
            }
            if (f == null) return;
            f.setAccessible(true);
            Object fc = f.get(guest);
            if (fc == null) return;
            Method m = fc.getClass().getDeclaredMethod("attachHost", Fragment.class);
            m.setAccessible(true);
            m.invoke(fc, new Object[]{null});
            step("fragments attached");
        } catch (Throwable t) {
            Log.w(TAG, "attachFragments", t);
        }
    }

    private static void call(Object target, String name, Class<?>[] types, Object... args)
            throws Exception {
        Method m = null;
        Class<?> c = target.getClass();
        while (c != null) {
            try {
                m = c.getDeclaredMethod(name, types);
                break;
            } catch (NoSuchMethodException e) {
                c = c.getSuperclass();
            }
        }
        if (m == null) throw new NoSuchMethodException(name);
        m.setAccessible(true);
        m.invoke(target, args);
    }

    private static void setField(Object target, String name, Object value) {
        Class<?> c = target.getClass();
        while (c != null) {
            try {
                Field f = c.getDeclaredField(name);
                f.setAccessible(true);
                f.set(target, value);
                return;
            } catch (NoSuchFieldException e) {
                c = c.getSuperclass();
            } catch (Throwable t) {
                Log.w(TAG, "setField " + name, t);
                return;
            }
        }
        Log.w(TAG, "no field " + name + " on " + target.getClass().getName());
    }

    private void step(String s) {
        Log.i(TAG, "guest step: " + s);
    }

    public void pause() {
        if (!resumed) return;
        resumed = false;
        try { call(guest, "onPause", new Class[0]); } catch (Throwable ignored) {}
        try { call(guest, "onStop", new Class[0]); } catch (Throwable ignored) {}
    }

    public void resume() {
        if (resumed || guest == null) return;
        try { call(guest, "onStart", new Class[0]); } catch (Throwable ignored) {}
        try { call(guest, "onResume", new Class[0]); } catch (Throwable ignored) {}
        resumed = true;
    }

    public boolean back() {
        if (guest == null) return false;
        try {
            guest.onBackPressed();
            if (guest.isFinishing()) return false;
            return true;
        } catch (Throwable t) {
            return false;
        }
    }

    public void destroy() {
        if (guest == null) return;
        try { if (resumed) call(guest, "onPause", new Class[0]); } catch (Throwable ignored) {}
        try { if (resumed) call(guest, "onStop", new Class[0]); } catch (Throwable ignored) {}
        try { call(guest, "onDestroy", new Class[0]); } catch (Throwable ignored) {}
        if (guestContent != null) {
            ViewParent p = guestContent.getParent();
            if (p instanceof ViewGroup) ((ViewGroup) p).removeView(guestContent);
        }
        guestContent = null;
        guest = null;
        guestWindow = null;
        guestApp = null;
        resumed = false;
    }

    void finishCurrent() {
        if (onFinish != null) onFinish.run();
        else host.finish();
    }

    void startGuestIntent(Intent intent) {
        Log.i(TAG, "startGuestIntent " + intent + " pkg=" + pkg + " apk=" + apkPath);
        ComponentName cn = intent.getComponent();
        if (cn == null && intent.getPackage() != null && pkg.equals(intent.getPackage())) {
            Intent i = new Intent(host, GuestAppActivity.class);
            i.putExtra("apk", apkPath);
            host.startActivity(i);
            return;
        }
        if (cn != null && pkg.equals(cn.getPackageName())) {
            Intent i = new Intent(host, GuestAppActivity.class);
            i.putExtra("apk", apkPath);
            i.putExtra("activity", cn.getClassName());
            host.startActivity(i);
            return;
        }
        try {
            host.startActivity(intent);
        } catch (Throwable t) {
            Log.w(TAG, "host intent", t);
        }
    }

    static class GuestParent extends Activity {
        private final GuestAppRuntime rt;

        GuestParent(GuestAppRuntime rt) {
            this.rt = rt;
        }

        @Override
        public void finishFromChild(Activity child) {
            rt.finishCurrent();
        }

        @Override
        public void startActivityFromChild(Activity child, Intent intent,
                                           int requestCode, Bundle options) {
            rt.startGuestIntent(intent);
        }

        @Override
        public void startActivityFromChild(Activity child, Intent intent,
                                           int requestCode) {
            Log.i(TAG, "parent startActivityFromChild " + intent);
            rt.startGuestIntent(intent);
        }
    }

    static class GuestContext extends android.view.ContextThemeWrapper {
        private final ClassLoader cl;
        private final Resources res;
        private final PackageInfo guest;
        private final ApplicationInfo ai;
        private final String pkg;
        private PackageManager pm;
        private final File dataDir;
        private final File filesDir;
        private final File cacheDir;
        private final File codeCacheDir;
        private final File extDir;

        GuestContext(Context base, ClassLoader cl, Resources res,
                     PackageInfo guest, String pkg) {
            super(base, 0);
            this.cl = cl;
            this.res = res;
            this.guest = guest;
            this.ai = guest.applicationInfo;
            this.pkg = pkg;
            this.dataDir = new File(base.getFilesDir(), "guestapps/" + pkg);
            this.filesDir = new File(dataDir, "files");
            this.cacheDir = new File(dataDir, "cache");
            this.codeCacheDir = new File(dataDir, "code_cache");
            File extBase = base.getExternalFilesDir(null);
            if (extBase == null) extBase = base.getFilesDir();
            this.extDir = new File(extBase, "guestapps/" + pkg);
            filesDir.mkdirs();
            cacheDir.mkdirs();
            codeCacheDir.mkdirs();
            extDir.mkdirs();
        }

        @Override public ClassLoader getClassLoader() { return cl; }
        @Override public Resources getResources() { return res; }
        @Override public AssetManager getAssets() { return res.getAssets(); }
        @Override public String getPackageName() { return pkg; }
        @Override public PackageManager getPackageManager() {
            if (pm == null) pm = new GuestPackageManager(getBaseContext().getPackageManager(), guest, res);
            return pm;
        }
        @Override public ApplicationInfo getApplicationInfo() { return ai; }
        @Override public Context getApplicationContext() { return this; }
        @Override public File getFilesDir() { return filesDir; }
        @Override public File getCacheDir() { return cacheDir; }
        @Override public File getCodeCacheDir() { return codeCacheDir; }
        @Override public File getNoBackupFilesDir() { return filesDir; }
        @Override public File getDataDir() { return dataDir; }
        @Override public File getObbDir() { return new File(extDir, "obb"); }
        @Override public File getExternalFilesDir(String type) {
            return type == null ? extDir : new File(extDir, type);
        }
        @Override public File getDir(String name, int mode) {
            File f = new File(dataDir, "app_" + name);
            f.mkdirs();
            return f;
        }
    }
}