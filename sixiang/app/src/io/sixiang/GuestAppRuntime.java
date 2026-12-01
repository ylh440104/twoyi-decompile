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
import java.util.ArrayDeque;
import java.util.ArrayList;

import dalvik.system.DexClassLoader;

/**
 * Runs the Activity stack of one guest APK inside a host ViewGroup.
 *
 * The guest is not installed. Its dex is loaded with DexClassLoader; a
 * ContextThemeWrapper per Activity supplies its package name, resources,
 * theme and data directories; the Activity is instantiated and its content
 * view is inserted into the container. A guest startActivity is served by
 * this class too: the current content is paused and the target Activity is
 * created in the same container, with a back stack and onActivityResult.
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
    private PackageInfo packageInfo;
    private ApplicationInfo appInfo;
    private DexClassLoader loader;
    private Resources res;
    private Application guestApp;

    private final ArrayList<ActivityRecord> stack = new ArrayList<>();
    private final ArrayDeque<Pending> pending = new ArrayDeque<>();
    private boolean starting;
    private boolean finishing;
    private boolean destroyed;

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
        packageInfo = pm.getPackageArchiveInfo(path,
                PackageManager.GET_ACTIVITIES | PackageManager.GET_META_DATA);
        if (packageInfo == null || packageInfo.applicationInfo == null)
            throw new Exception("bad apk: " + path);
        appInfo = packageInfo.applicationInfo;
        pkg = packageInfo.packageName;
        appInfo.sourceDir = path;
        appInfo.publicSourceDir = path;
        String libDir = GuestApkLibs.extract(host, path, pkg);
        if (libDir != null) appInfo.nativeLibraryDir = libDir;
        step("package ok " + pkg);

        loader = new DexClassLoader(path,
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
        res = new Resources(am, host.getResources().getDisplayMetrics(),
                host.getResources().getConfiguration());
        step("resources");

        GuestContext appCtx = new GuestContext(host, loader, res, packageInfo, pkg);
        int theme = appInfo.theme;
        if (theme != 0) appCtx.setTheme(theme);
        step("context");

        guestApp = makeApplication(loader, appInfo, appCtx);
        if (guestApp != null) {
            try { guestApp.onCreate(); } catch (Throwable t) { Log.w(TAG, "app onCreate", t); }
        }
        step("application");

        String className = activityName;
        if (className == null) {
            if (packageInfo.activities == null || packageInfo.activities.length == 0)
                throw new Exception("apk has no activity");
            className = packageInfo.activities[0].name;
        }
        openActivity(className, extras, -1);
        drainPending();
    }

    private ActivityInfo activityInfo(String className) {
        if (packageInfo.activities != null) {
            for (ActivityInfo a : packageInfo.activities) {
                if (a.name.equals(className)) {
                    if (a.applicationInfo == null) a.applicationInfo = appInfo;
                    return a;
                }
            }
        }
        ActivityInfo info = new ActivityInfo();
        info.packageName = pkg;
        info.name = className;
        info.applicationInfo = appInfo;
        info.exported = true;
        return info;
    }

    /**
     * Creates one guest Activity in the container and pushes it on the stack.
     * A startActivity issued from onCreate/onResume is deferred until this
     * method has finished, so the new Activity lands on top of the one that
     * asked for it instead of being overwritten.
     */
    private void openActivity(String className, Bundle extra, int requestCode) throws Exception {
        if (destroyed) return;
        ActivityInfo info = activityInfo(className);
        GuestContext ctx = new GuestContext(host, loader, res, packageInfo, pkg);
        int theme = info.theme != 0 ? info.theme : appInfo.theme;
        if (theme != 0) ctx.setTheme(theme);

        ActivityRecord rec = new ActivityRecord();
        rec.className = className;
        rec.requestCode = requestCode;
        rec.activity = (Activity) loader.loadClass(className).newInstance();
        rec.intent = new Intent();
        rec.intent.setComponent(new ComponentName(pkg, className));
        if (extra != null) rec.intent.putExtras(extra);

        IBinder token = activityToken();
        setField(rec.activity, "mBase", ctx);
        setField(rec.activity, "mResources", res);
        setField(rec.activity, "mApplication", guestApp);
        setField(rec.activity, "mIntent", rec.intent);
        setField(rec.activity, "mComponent", new ComponentName(pkg, className));
        setField(rec.activity, "mActivityInfo", info);
        setField(rec.activity, "mMainThread", mainThread());
        setField(rec.activity, "mInstrumentation", new Instrumentation());
        setField(rec.activity, "mToken", token);
        setField(rec.activity, "mWindowManager", host.getWindowManager());
        setField(rec.activity, "mParent", new GuestParent(this));
        step("fields");

        Class<?> phoneWindow = Class.forName("com.android.internal.policy.PhoneWindow");
        rec.window = (Window) phoneWindow.getConstructor(Context.class).newInstance(ctx);
        rec.window.setCallback(rec.activity);
        try {
            Method swm = Window.class.getMethod("setWindowManager",
                    WindowManager.class, IBinder.class, String.class);
            swm.invoke(rec.window, host.getWindowManager(), token, pkg);
        } catch (Throwable t) {
            Log.w(TAG, "setWindowManager", t);
        }
        rec.window.setLayout(WindowManager.LayoutParams.MATCH_PARENT,
                WindowManager.LayoutParams.MATCH_PARENT);
        setField(rec.activity, "mWindow", rec.window);
        step("window");
        attachFragments(rec.activity);

        ActivityRecord prev = top();
        if (prev != null) {
            pauseRecord(prev);
            if (prev.content != null && prev.content.getParent() == container)
                container.removeView(prev.content);
        }

        stack.add(rec);
        starting = true;
        try {
            call(rec.activity, "onCreate", new Class[]{Bundle.class}, new Object[]{null});
            step("guest onCreate");
            call(rec.activity, "onStart", new Class[0]);
            call(rec.activity, "onResume", new Class[0]);
            rec.resumed = true;
            try {
                call(rec.activity, "onPostResume", new Class[0]);
            } catch (Throwable t) {
                Log.w(TAG, "onPostResume", t);
            }

            int contentId = host.getResources().getIdentifier("content", "id", "android");
            View content = rec.window.findViewById(contentId);
            if (content == null) content = rec.window.getDecorView();
            ViewParent parent = content.getParent();
            if (parent instanceof ViewGroup) ((ViewGroup) parent).removeView(content);
            content.setLayoutParams(new FrameLayout.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT,
                    ViewGroup.LayoutParams.MATCH_PARENT));
            rec.content = content;
            container.addView(content, 0);
            step("content added");
        } catch (Exception e) {
            stack.remove(rec);
            destroyRecord(rec);
            if (prev != null) {
                if (prev.content != null && prev.content.getParent() == null)
                    container.addView(prev.content, 0);
                resumeRecord(prev);
            }
            throw e;
        } finally {
            starting = false;
        }
        Log.i(TAG, "guest started: " + pkg + "/" + className);
    }

    private void drainPending() {
        while (!pending.isEmpty() && !destroyed && !starting) {
            Pending p = pending.poll();
            try {
                openActivity(p.className, p.extras, p.requestCode);
            } catch (Throwable t) {
                Log.w(TAG, "guest activity " + p.className, t);
            }
        }
    }

    private String targetClass(Intent intent) {
        ComponentName cn = intent.getComponent();
        if (cn != null) {
            return pkg.equals(cn.getPackageName()) ? cn.getClassName() : null;
        }
        if (intent.getPackage() != null && pkg.equals(intent.getPackage())) {
            return packageInfo.activities != null && packageInfo.activities.length > 0
                    ? packageInfo.activities[0].name : null;
        }
        return null;
    }

    void startGuestIntent(Intent intent) {
        startGuestIntent(intent, -1);
    }

    void startGuestIntent(Intent intent, int requestCode) {
        Log.i(TAG, "startGuestIntent " + intent + " pkg=" + pkg + " apk=" + apkPath);
        final String className = targetClass(intent);
        if (className == null) {
            try {
                host.startActivity(intent);
            } catch (Throwable t) {
                Log.w(TAG, "host intent", t);
            }
            return;
        }
        Pending p = new Pending(className,
                intent.getExtras() != null ? intent.getExtras() : new Bundle(), requestCode);
        if (starting) {
            pending.add(p);
            return;
        }
        try {
            openActivity(p.className, p.extras, p.requestCode);
            drainPending();
        } catch (Throwable t) {
            Log.w(TAG, "start guest activity " + className, t);
        }
    }

    private ActivityRecord top() {
        return stack.isEmpty() ? null : stack.get(stack.size() - 1);
    }

    private void pauseRecord(ActivityRecord r) {
        if (r == null || !r.resumed) return;
        r.resumed = false;
        try { call(r.activity, "onPause", new Class[0]); } catch (Throwable ignored) {}
        try { call(r.activity, "onStop", new Class[0]); } catch (Throwable ignored) {}
    }

    private void resumeRecord(ActivityRecord r) {
        if (r == null || r.resumed) return;
        try { call(r.activity, "onStart", new Class[0]); } catch (Throwable ignored) {}
        try { call(r.activity, "onResume", new Class[0]); } catch (Throwable ignored) {}
        try { call(r.activity, "onPostResume", new Class[0]); } catch (Throwable ignored) {}
        r.resumed = true;
        Log.i(TAG, "guest resumed: " + r.className);
    }

    private void destroyRecord(ActivityRecord r) {
        if (r == null) return;
        pauseRecord(r);
        try { call(r.activity, "onDestroy", new Class[0]); } catch (Throwable ignored) {}
        if (r.content != null) {
            ViewParent p = r.content.getParent();
            if (p instanceof ViewGroup) ((ViewGroup) p).removeView(r.content);
            r.content = null;
        }
        r.activity = null;
        r.window = null;
    }

    /** Pops the top guest Activity; the caller usually is Activity.finish(). */
    void finishTop() {
        if (finishing) return;
        Log.i(TAG, "finishTop size=" + stack.size()
                + " top=" + (stack.isEmpty() ? "none" : top().className));
        if (stack.isEmpty()) {
            finishCurrent();
            return;
        }
        finishing = true;
        try {
            ActivityRecord done = stack.remove(stack.size() - 1);
            int resultCode = resultCode(done.activity);
            Intent resultData = resultData(done.activity);
            destroyRecord(done);
            if (stack.isEmpty()) {
                finishCurrent();
                return;
            }
            ActivityRecord prev = top();
            if (prev.content != null && prev.content.getParent() == null)
                container.addView(prev.content, 0);
            resumeRecord(prev);
            if (done.requestCode >= 0)
                deliverResult(prev.activity, done.requestCode, resultCode, resultData);
        } finally {
            finishing = false;
        }
    }

    private void deliverResult(Activity target, int requestCode, int resultCode, Intent data) {
        try {
            call(target, "onActivityResult",
                    new Class[]{int.class, int.class, Intent.class},
                    requestCode, resultCode, data);
        } catch (Throwable t) {
            Log.w(TAG, "onActivityResult", t);
        }
    }

    private static int resultCode(Activity a) {
        try {
            Field f = field(Activity.class, "mResultCode");
            f.setAccessible(true);
            return f.getInt(a);
        } catch (Throwable t) {
            return 0;
        }
    }

    private static Intent resultData(Activity a) {
        try {
            Field f = field(Activity.class, "mResultData");
            f.setAccessible(true);
            return (Intent) f.get(a);
        } catch (Throwable t) {
            return null;
        }
    }

    private static Field field(Class<?> c, String name) throws NoSuchFieldException {
        while (c != null) {
            try {
                return c.getDeclaredField(name);
            } catch (NoSuchFieldException e) {
                c = c.getSuperclass();
            }
        }
        throw new NoSuchFieldException(name);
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

    private void attachFragments(Activity activity) {
        try {
            Field f = field(Activity.class, "mFragments");
            f.setAccessible(true);
            Object fc = f.get(activity);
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
        pauseRecord(top());
    }

    public void resume() {
        resumeRecord(top());
    }

    public boolean back() {
        ActivityRecord r = top();
        Log.i(TAG, "guest back stack=" + stack.size()
                + " top=" + (r == null ? "none" : r.className));
        if (r == null) return false;
        int before = stack.size();
        try {
            r.activity.onBackPressed();
        } catch (Throwable t) {
            /* A guest Activity has no real fragment host/activity record; if
             * the framework default trips over that, finishing it is still
             * the right answer for the back key. */
            Log.w(TAG, "guest back", t);
            try { r.activity.finish(); } catch (Throwable ignored) {}
        }
        Log.i(TAG, "guest back after stack=" + stack.size() + " before=" + before);
        if (stack.size() != before) return !stack.isEmpty();
        if (r.activity != null && r.activity.isFinishing()) {
            finishTop();
            return !stack.isEmpty();
        }
        return true;
    }

    public void destroy() {
        destroyed = true;
        for (int i = stack.size() - 1; i >= 0; i--) destroyRecord(stack.get(i));
        stack.clear();
        pending.clear();
        guestApp = null;
        res = null;
        loader = null;
    }

    void finishCurrent() {
        if (onFinish != null) onFinish.run();
        else host.finish();
    }

    private static final class Pending {
        final String className;
        final Bundle extras;
        final int requestCode;

        Pending(String className, Bundle extras, int requestCode) {
            this.className = className;
            this.extras = extras;
            this.requestCode = requestCode;
        }
    }

    private static final class ActivityRecord {
        Activity activity;
        Window window;
        View content;
        Intent intent;
        String className;
        int requestCode;
        boolean resumed;
    }

    static class GuestParent extends Activity {
        private final GuestAppRuntime rt;

        GuestParent(GuestAppRuntime rt) {
            this.rt = rt;
        }

        @Override
        public void finishFromChild(Activity child) {
            rt.finishTop();
        }

        @Override
        public void startActivityFromChild(Activity child, Intent intent,
                                           int requestCode, Bundle options) {
            rt.startGuestIntent(intent, requestCode);
        }

        @Override
        public void startActivityFromChild(Activity child, Intent intent,
                                           int requestCode) {
            Log.i(TAG, "parent startActivityFromChild " + intent);
            rt.startGuestIntent(intent, requestCode);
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