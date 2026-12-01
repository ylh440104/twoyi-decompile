package io.sixiang;

import android.app.Activity;
import android.app.Application;
import android.app.Fragment;
import android.app.Instrumentation;
import android.content.ComponentName;
import android.content.Context;
import android.content.ContextWrapper;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.res.AssetManager;
import android.content.res.Resources;
import android.graphics.Color;
import android.os.Bundle;
import android.os.IBinder;
import android.util.Log;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewParent;
import android.view.Window;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.lang.reflect.Field;
import java.lang.reflect.Method;

import dalvik.system.DexClassLoader;

/**
 * Hosts one Activity from a guest APK inside a real SiXiang Activity.
 *
 * This is the first step of the user-space container (the route that does not
 * need root): the guest APK is loaded with DexClassLoader, the guest Activity is
 * instantiated, its window is given the guest context/resources/theme, and its
 * decor view is inserted into this activity's content view. Touch, focus and
 * the back button stay in the host process; no package installation and no
 * ActivityManager token of the guest are involved.
 */
public class GuestAppActivity extends Activity {

    private static final String TAG = "SiXiang";

    private FrameLayout root;
    private Activity guest;
    private Window guestWindow;
    private Application guestApp;
    private boolean guestResumed;

    private String apkPath;
    private String activityName;
    private String packageName;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Intent it = getIntent();
        apkPath = it.getStringExtra("apk");
        activityName = it.getStringExtra("activity");
        Log.i(TAG, "GuestAppActivity onCreate apk=" + apkPath + " activity=" + activityName);
        if ("sample".equals(apkPath)) {
            try {
                apkPath = extractAsset("sample.apk");
            } catch (Throwable t) {
                fail("解包 sample.apk 失败: " + t);
                return;
            }
        }

        root = new FrameLayout(this);
        root.setBackgroundColor(0xFF0A0E12);
        setContentView(root);

        TextView title = new TextView(this);
        title.setText("guest app");
        title.setTextSize(10);
        title.setTextColor(0xFF7FD1FF);
        title.setPadding(12, 6, 12, 6);
        root.addView(title, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT,
                ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.TOP | Gravity.START));

        Button back = new Button(this);
        back.setText("← 容器");
        back.setTextSize(11);
        back.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                closeGuest();
                finish();
            }
        });
        root.addView(back, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT,
                ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.TOP | Gravity.END));

        try {
            launch();
        } catch (Throwable t) {
            Log.e(TAG, "launch failed", t);
            fail("guest app 启动失败: " + t);
        }
    }

    private void step(String s) {
        Log.i(TAG, "guest step: " + s);
    }

    private void fail(String msg) {
        TextView tv = new TextView(this);
        tv.setText(msg);
        tv.setTextSize(12);
        tv.setTextColor(0xFFFF8080);
        tv.setPadding(16, 60, 16, 16);
        if (root != null) root.addView(tv);
        Log.e(TAG, msg);
    }

    private String extractAsset(String name) throws Exception {
        File dir = new File(getFilesDir(), "guestapps");
        if (!dir.isDirectory()) dir.mkdirs();
        File out = new File(dir, name);
        InputStream in = getAssets().open(name);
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
        step("package");
        PackageManager pm = getPackageManager();
        PackageInfo pi = pm.getPackageArchiveInfo(apkPath,
                PackageManager.GET_ACTIVITIES | PackageManager.GET_META_DATA);
        if (pi == null || pi.applicationInfo == null) throw new Exception("bad apk: " + apkPath);
        ApplicationInfo ai = pi.applicationInfo;
        ai.sourceDir = apkPath;
        ai.publicSourceDir = apkPath;
        packageName = pi.packageName;
        String libDir = GuestApkLibs.extract(this, apkPath, packageName);
        if (libDir != null) ai.nativeLibraryDir = libDir;
        step("package ok " + packageName);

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
            info.packageName = packageName;
            info.name = className;
            info.applicationInfo = ai;
            info.exported = true;
        }
        if (info.applicationInfo == null) info.applicationInfo = ai;

        DexClassLoader loader = new DexClassLoader(apkPath,
                getCodeCacheDir().getAbsolutePath(), libDir, getClassLoader());
        step("classloader");

        AssetManager am = AssetManager.class.newInstance();
        Method addAssetPath = AssetManager.class.getMethod("addAssetPath", String.class);
        /* PhoneWindow inflates framework layouts (screen_simple etc.) through
         * this Resources; without framework-res the guest's first
         * setContentView fails with Resources.NotFoundException. */
        try {
            addAssetPath.invoke(am, "/system/framework/framework-res.apk");
            step("framework resources");
        } catch (Throwable t) {
            Log.w(TAG, "framework-res", t);
        }
        addAssetPath.invoke(am, apkPath);
        Resources res = new Resources(am, getResources().getDisplayMetrics(),
                getResources().getConfiguration());
        step("resources");

        GuestContext ctx = new GuestContext(this, loader, res, pi, packageName);
        int theme = info.theme != 0 ? info.theme : ai.theme;
        if (theme != 0) ctx.setTheme(theme);
        step("context");

        guestApp = makeApplication(loader, ai, ctx);
        if (guestApp != null) {
            try { guestApp.onCreate(); } catch (Throwable t) { Log.w(TAG, "app onCreate", t); }
        }
        step("application");

        Class<?> cls = loader.loadClass(className);
        guest = (Activity) cls.newInstance();
        step("activity " + className);

        IBinder token = activityToken();
        Intent guestIntent = new Intent();
        guestIntent.setComponent(new ComponentName(packageName, className));

        setField(guest, "mBase", ctx);
        setField(guest, "mResources", res);
        setField(guest, "mApplication", guestApp);
        setField(guest, "mIntent", guestIntent);
        setField(guest, "mComponent", new ComponentName(packageName, className));
        setField(guest, "mActivityInfo", info);
        setField(guest, "mMainThread", mainThread());
        setField(guest, "mUiThread", Thread.currentThread());
        setField(guest, "mInstrumentation", new Instrumentation());
        setField(guest, "mToken", token);
        setField(guest, "mWindowManager", getWindowManager());
        setField(guest, "mParent", null);
        step("fields");

        Class<?> phoneWindow = Class.forName("com.android.internal.policy.PhoneWindow");
        guestWindow = (Window) phoneWindow.getConstructor(Context.class).newInstance(ctx);
        guestWindow.setCallback(guest);
        try {
            Method swm = Window.class.getMethod("setWindowManager",
                    WindowManager.class, IBinder.class, String.class);
            swm.invoke(guestWindow, getWindowManager(), token, packageName);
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
        guestResumed = true;
        try { call(guest, "onPostResume", new Class[0]); } catch (Throwable t) { Log.w(TAG, "onPostResume", t); }

        View decor = guestWindow.findViewById(android.R.id.content);
        if (decor == null) decor = guestWindow.getDecorView();
        ViewParent parent = decor.getParent();
        if (parent instanceof ViewGroup) ((ViewGroup) parent).removeView(decor);
        decor.setLayoutParams(new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));
        root.addView(decor, 0);
        step("decor added");
        Log.i(TAG, "guest started: " + packageName + "/" + className);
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
        Method m = at.getMethod("currentActivityThread");
        return m.invoke(null);
    }

    private IBinder activityToken() {
        try {
            Method m = Activity.class.getMethod("getActivityToken");
            Object v = m.invoke(this);
            if (v instanceof IBinder) return (IBinder) v;
        } catch (Throwable ignored) {
        }
        try {
            View decor = getWindow().getDecorView();
            return decor.getWindowToken();
        } catch (Throwable ignored) {
            return null;
        }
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

    private void closeGuest() {
        if (guest == null) return;
        try { if (guestResumed) call(guest, "onPause", new Class[0]); } catch (Throwable ignored) {}
        try { if (guestResumed) call(guest, "onStop", new Class[0]); } catch (Throwable ignored) {}
        try { call(guest, "onDestroy", new Class[0]); } catch (Throwable ignored) {}
        guestResumed = false;
        guest = null;
        guestWindow = null;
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
            if (f == null) {
                step("no mFragments");
                return;
            }
            f.setAccessible(true);
            Object fc = f.get(guest);
            if (fc == null) {
                step("mFragments null");
                return;
            }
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

    @Override
    public void onBackPressed() {
        if (guest != null) {
            try {
                guest.onBackPressed();
                if (guest.isFinishing()) {
                    closeGuest();
                    finish();
                }
                return;
            } catch (Throwable t) {
                Log.w(TAG, "guest back", t);
            }
        }
        closeGuest();
        super.onBackPressed();
    }

    @Override
    protected void onDestroy() {
        closeGuest();
        super.onDestroy();
    }

    /** A Context that maps the guest package onto the host process. */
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
            this.extDir = new File(base.getExternalFilesDir(null) == null
                    ? base.getFilesDir() : base.getExternalFilesDir(null),
                    "guestapps/" + pkg);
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