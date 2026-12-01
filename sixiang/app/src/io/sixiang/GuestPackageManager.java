package io.sixiang;

import android.content.ComponentName;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.ResolveInfo;
import android.content.pm.VersionedPackage;
import android.content.res.Resources;
import android.graphics.drawable.Drawable;
import android.os.Process;

import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;
import java.util.ArrayList;
import java.util.List;

/** A PackageManager view for one guest package, delegating everything else. */
public class GuestPackageManager extends PackageManager {

    private final PackageManager base;
    private final String pkg;
    private final PackageInfo guest;
    private final ApplicationInfo ai;
    private final Resources res;

    public GuestPackageManager(PackageManager base, PackageInfo guest, Resources res) {
        this.base = base;
        this.guest = guest;
        this.ai = guest.applicationInfo;
        this.pkg = guest.packageName;
        this.res = res;
    }

    private Object call(String name, Class<?>[] types, Object... args) {
        try {
            Method m = PackageManager.class.getMethod(name, types);
            return m.invoke(base, args);
        } catch (InvocationTargetException e) {
            Throwable c = e.getCause();
            if (c instanceof RuntimeException) throw (RuntimeException) c;
            throw new RuntimeException(c);
        } catch (Throwable t) {
            throw new RuntimeException(t);
        }
    }

    private ActivityInfo findActivity(ComponentName cn) {
        if (cn == null || !pkg.equals(cn.getPackageName()) || guest.activities == null) return null;
        for (ActivityInfo a : guest.activities) {
            if (a.name.equals(cn.getClassName())) return a;
        }
        return null;
    }

    @Override
    public PackageInfo getPackageInfo(String packageName, int flags) throws NameNotFoundException {
        if (pkg.equals(packageName)) return guest;
        return base.getPackageInfo(packageName, flags);
    }

    @Override
    public ApplicationInfo getApplicationInfo(String packageName, int flags) throws NameNotFoundException {
        if (pkg.equals(packageName)) return ai;
        return base.getApplicationInfo(packageName, flags);
    }

    @Override
    public ActivityInfo getActivityInfo(ComponentName cn, int flags) throws NameNotFoundException {
        ActivityInfo a = findActivity(cn);
        if (a != null) return a;
        return base.getActivityInfo(cn, flags);
    }

    @Override
    public Intent getLaunchIntentForPackage(String packageName) {
        if (!pkg.equals(packageName) || guest.activities == null || guest.activities.length == 0) {
            return base.getLaunchIntentForPackage(packageName);
        }
        Intent i = new Intent(Intent.ACTION_MAIN);
        i.addCategory(Intent.CATEGORY_LAUNCHER);
        i.setComponent(new ComponentName(pkg, guest.activities[0].name));
        i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        return i;
    }

    @Override
    public CharSequence getApplicationLabel(ApplicationInfo info) {
        if (info != null && pkg.equals(info.packageName)) {
            if (info.nonLocalizedLabel != null) return info.nonLocalizedLabel;
            if (info.labelRes != 0) {
                try { return res.getText(info.labelRes); } catch (Throwable ignored) {}
            }
            return pkg;
        }
        return base.getApplicationLabel(info);
    }

    @Override
    public Resources getResourcesForApplication(ApplicationInfo info) throws NameNotFoundException {
        if (info != null && pkg.equals(info.packageName)) return res;
        return base.getResourcesForApplication(info);
    }

    @Override
    public Resources getResourcesForApplication(String packageName) throws NameNotFoundException {
        if (pkg.equals(packageName)) return res;
        return base.getResourcesForApplication(packageName);
    }

    @Override
    public ResolveInfo resolveActivity(Intent intent, int flags) {
        ComponentName cn = intent == null ? null : intent.getComponent();
        ActivityInfo a = findActivity(cn);
        if (a == null && cn == null && intent != null && pkg.equals(intent.getPackage())) {
            if (guest.activities != null && guest.activities.length > 0) a = guest.activities[0];
        }
        if (a != null) {
            ResolveInfo ri = new ResolveInfo();
            ri.activityInfo = a;
            ri.resolvePackageName = pkg;
            return ri;
        }
        return base.resolveActivity(intent, flags);
    }

    @Override
    public List<ResolveInfo> queryIntentActivities(Intent intent, int flags) {
        ResolveInfo ri = resolveActivity(intent, flags);
        if (ri != null && pkg.equals(ri.resolvePackageName)) {
            List<ResolveInfo> out = new ArrayList<ResolveInfo>();
            out.add(ri);
            return out;
        }
        return base.queryIntentActivities(intent, flags);
    }

    @Override
    public List<PackageInfo> getInstalledPackages(int flags) {
        List<PackageInfo> out = new ArrayList<PackageInfo>(base.getInstalledPackages(flags));
        out.add(0, guest);
        return out;
    }

    @Override
    public List<ApplicationInfo> getInstalledApplications(int flags) {
        List<ApplicationInfo> out = new ArrayList<ApplicationInfo>(base.getInstalledApplications(flags));
        out.add(0, ai);
        return out;
    }

    @Override
    public int checkPermission(String permName, String packageName) {
        if (pkg.equals(packageName) && guest.requestedPermissions != null) {
            for (String p : guest.requestedPermissions) if (p.equals(permName)) return PERMISSION_GRANTED;
        }
        return base.checkPermission(permName, packageName);
    }

    @Override
    public int getPackageUid(String packageName, int flags) throws NameNotFoundException {
        if (pkg.equals(packageName)) return Process.myUid();
        return base.getPackageUid(packageName, flags);
    }

    @Override
    public String[] getPackagesForUid(int uid) {
        if (uid == Process.myUid()) return new String[]{pkg};
        return base.getPackagesForUid(uid);
    }

    @Override
    public int getComponentEnabledSetting(ComponentName cn) {
        if (cn != null && pkg.equals(cn.getPackageName())) return COMPONENT_ENABLED_STATE_ENABLED;
        return base.getComponentEnabledSetting(cn);
    }

    @Override
    public int getApplicationEnabledSetting(String packageName) {
        if (pkg.equals(packageName)) return COMPONENT_ENABLED_STATE_ENABLED;
        return base.getApplicationEnabledSetting(packageName);
    }

    @Override
    public String getInstallerPackageName(String packageName) {
        if (pkg.equals(packageName)) return null;
        return base.getInstallerPackageName(packageName);
    }

    @Override
    public boolean isSafeMode() { return false; }

    @Override
    public CharSequence getText(String packageName, int resid, ApplicationInfo info) {
        if (pkg.equals(packageName)) {
            try { return res.getText(resid); } catch (Throwable ignored) {}
        }
        return base.getText(packageName, resid, info);
    }

    @Override
    public Drawable getDrawable(String packageName, int resid, ApplicationInfo info) {
        if (pkg.equals(packageName)) {
            try { return res.getDrawable(resid); } catch (Throwable ignored) {}
        }
        return base.getDrawable(packageName, resid, info);
    }

    @Override
    public Drawable getApplicationIcon(ApplicationInfo info) {
        if (info != null && pkg.equals(info.packageName) && info.icon != 0) {
            try { return res.getDrawable(info.icon); } catch (Throwable ignored) {}
        }
        return base.getApplicationIcon(info);
    }

    @Override
    public Drawable getApplicationBanner(ApplicationInfo info) {
        if (info != null && pkg.equals(info.packageName) && info.banner != 0) {
            try { return res.getDrawable(info.banner); } catch (Throwable ignored) {}
        }
        return base.getApplicationBanner(info);
    }

    @Override
    public Drawable getApplicationLogo(ApplicationInfo info) {
        if (info != null && pkg.equals(info.packageName) && info.logo != 0) {
            try { return res.getDrawable(info.logo); } catch (Throwable ignored) {}
        }
        return base.getApplicationLogo(info);
    }

    @Override
    public Drawable getActivityIcon(ComponentName cn) throws NameNotFoundException {
        ActivityInfo a = findActivity(cn);
        if (a != null && a.icon != 0) {
            try { return res.getDrawable(a.icon); } catch (Throwable ignored) {}
        }
        return base.getActivityIcon(cn);
    }

    @Override
    public boolean canRequestPackageInstalls() { return false; }

    @Override
    public int[] getPackageGids(String packageName, int flags) throws NameNotFoundException {
        if (pkg.equals(packageName)) return new int[]{Process.myUid()};
        return base.getPackageGids(packageName, flags);
    }

    @Override
    public android.content.pm.PackageInfo getPackageInfo(android.content.pm.VersionedPackage p0, int p1) {
        return (android.content.pm.PackageInfo) call("getPackageInfo", new Class[]{android.content.pm.VersionedPackage.class, int.class}, p0, p1);
    }
    @Override
    public java.lang.String[] currentToCanonicalPackageNames(java.lang.String[] p0) {
        return (java.lang.String[]) call("currentToCanonicalPackageNames", new Class[]{java.lang.String[].class}, p0);
    }
    @Override
    public java.lang.String[] canonicalToCurrentPackageNames(java.lang.String[] p0) {
        return (java.lang.String[]) call("canonicalToCurrentPackageNames", new Class[]{java.lang.String[].class}, p0);
    }
    @Override
    public android.content.Intent getLeanbackLaunchIntentForPackage(java.lang.String p0) {
        return (android.content.Intent) call("getLeanbackLaunchIntentForPackage", new Class[]{java.lang.String.class}, p0);
    }
    @Override
    public int[] getPackageGids(java.lang.String p0) {
        return (int[]) call("getPackageGids", new Class[]{java.lang.String.class}, p0);
    }
    @Override
    public android.content.pm.PermissionInfo getPermissionInfo(java.lang.String p0, int p1) {
        return (android.content.pm.PermissionInfo) call("getPermissionInfo", new Class[]{java.lang.String.class, int.class}, p0, p1);
    }
    @Override
    public java.util.List queryPermissionsByGroup(java.lang.String p0, int p1) {
        return (java.util.List) call("queryPermissionsByGroup", new Class[]{java.lang.String.class, int.class}, p0, p1);
    }
    @Override
    public android.content.pm.PermissionGroupInfo getPermissionGroupInfo(java.lang.String p0, int p1) {
        return (android.content.pm.PermissionGroupInfo) call("getPermissionGroupInfo", new Class[]{java.lang.String.class, int.class}, p0, p1);
    }
    @Override
    public java.util.List getAllPermissionGroups(int p0) {
        return (java.util.List) call("getAllPermissionGroups", new Class[]{int.class}, p0);
    }
    @Override
    public android.content.pm.ActivityInfo getReceiverInfo(android.content.ComponentName p0, int p1) {
        return (android.content.pm.ActivityInfo) call("getReceiverInfo", new Class[]{android.content.ComponentName.class, int.class}, p0, p1);
    }
    @Override
    public android.content.pm.ServiceInfo getServiceInfo(android.content.ComponentName p0, int p1) {
        return (android.content.pm.ServiceInfo) call("getServiceInfo", new Class[]{android.content.ComponentName.class, int.class}, p0, p1);
    }
    @Override
    public android.content.pm.ProviderInfo getProviderInfo(android.content.ComponentName p0, int p1) {
        return (android.content.pm.ProviderInfo) call("getProviderInfo", new Class[]{android.content.ComponentName.class, int.class}, p0, p1);
    }
    @Override
    public java.util.List getPackagesHoldingPermissions(java.lang.String[] p0, int p1) {
        return (java.util.List) call("getPackagesHoldingPermissions", new Class[]{java.lang.String[].class, int.class}, p0, p1);
    }
    @Override
    public boolean isPermissionRevokedByPolicy(java.lang.String p0, java.lang.String p1) {
        return (Boolean) call("isPermissionRevokedByPolicy", new Class[]{java.lang.String.class, java.lang.String.class}, p0, p1);
    }
    @Override
    public boolean addPermission(android.content.pm.PermissionInfo p0) {
        return (Boolean) call("addPermission", new Class[]{android.content.pm.PermissionInfo.class}, p0);
    }
    @Override
    public boolean addPermissionAsync(android.content.pm.PermissionInfo p0) {
        return (Boolean) call("addPermissionAsync", new Class[]{android.content.pm.PermissionInfo.class}, p0);
    }
    @Override
    public void removePermission(java.lang.String p0) {
        call("removePermission", new Class[]{java.lang.String.class}, p0);
    }
    @Override
    public int checkSignatures(java.lang.String p0, java.lang.String p1) {
        return (Integer) call("checkSignatures", new Class[]{java.lang.String.class, java.lang.String.class}, p0, p1);
    }
    @Override
    public int checkSignatures(int p0, int p1) {
        return (Integer) call("checkSignatures", new Class[]{int.class, int.class}, p0, p1);
    }
    @Override
    public java.lang.String getNameForUid(int p0) {
        return (java.lang.String) call("getNameForUid", new Class[]{int.class}, p0);
    }
    @Override
    public boolean isInstantApp() {
        return (Boolean) call("isInstantApp", new Class[]{});
    }
    @Override
    public boolean isInstantApp(java.lang.String p0) {
        return (Boolean) call("isInstantApp", new Class[]{java.lang.String.class}, p0);
    }
    @Override
    public int getInstantAppCookieMaxBytes() {
        return (Integer) call("getInstantAppCookieMaxBytes", new Class[]{});
    }
    @Override
    public byte[] getInstantAppCookie() {
        return (byte[]) call("getInstantAppCookie", new Class[]{});
    }
    @Override
    public void clearInstantAppCookie() {
        call("clearInstantAppCookie", new Class[]{});
    }
    @Override
    public void updateInstantAppCookie(byte[] p0) {
        call("updateInstantAppCookie", new Class[]{byte.class}, p0);
    }
    @Override
    public java.lang.String[] getSystemSharedLibraryNames() {
        return (java.lang.String[]) call("getSystemSharedLibraryNames", new Class[]{});
    }
    @Override
    public java.util.List getSharedLibraries(int p0) {
        return (java.util.List) call("getSharedLibraries", new Class[]{int.class}, p0);
    }
    @Override
    public android.content.pm.ChangedPackages getChangedPackages(int p0) {
        return (android.content.pm.ChangedPackages) call("getChangedPackages", new Class[]{int.class}, p0);
    }
    @Override
    public android.content.pm.FeatureInfo[] getSystemAvailableFeatures() {
        return (android.content.pm.FeatureInfo[]) call("getSystemAvailableFeatures", new Class[]{});
    }
    @Override
    public boolean hasSystemFeature(java.lang.String p0) {
        return (Boolean) call("hasSystemFeature", new Class[]{java.lang.String.class}, p0);
    }
    @Override
    public boolean hasSystemFeature(java.lang.String p0, int p1) {
        return (Boolean) call("hasSystemFeature", new Class[]{java.lang.String.class, int.class}, p0, p1);
    }
    @Override
    public java.util.List queryIntentActivityOptions(android.content.ComponentName p0, android.content.Intent[] p1, android.content.Intent p2, int p3) {
        return (java.util.List) call("queryIntentActivityOptions", new Class[]{android.content.ComponentName.class, android.content.Intent[].class, android.content.Intent.class, int.class}, p0, p1, p2, p3);
    }
    @Override
    public java.util.List queryBroadcastReceivers(android.content.Intent p0, int p1) {
        return (java.util.List) call("queryBroadcastReceivers", new Class[]{android.content.Intent.class, int.class}, p0, p1);
    }
    @Override
    public android.content.pm.ResolveInfo resolveService(android.content.Intent p0, int p1) {
        return (android.content.pm.ResolveInfo) call("resolveService", new Class[]{android.content.Intent.class, int.class}, p0, p1);
    }
    @Override
    public java.util.List queryIntentServices(android.content.Intent p0, int p1) {
        return (java.util.List) call("queryIntentServices", new Class[]{android.content.Intent.class, int.class}, p0, p1);
    }
    @Override
    public java.util.List queryIntentContentProviders(android.content.Intent p0, int p1) {
        return (java.util.List) call("queryIntentContentProviders", new Class[]{android.content.Intent.class, int.class}, p0, p1);
    }
    @Override
    public android.content.pm.ProviderInfo resolveContentProvider(java.lang.String p0, int p1) {
        return (android.content.pm.ProviderInfo) call("resolveContentProvider", new Class[]{java.lang.String.class, int.class}, p0, p1);
    }
    @Override
    public java.util.List queryContentProviders(java.lang.String p0, int p1, int p2) {
        return (java.util.List) call("queryContentProviders", new Class[]{java.lang.String.class, int.class, int.class}, p0, p1, p2);
    }
    @Override
    public android.content.pm.InstrumentationInfo getInstrumentationInfo(android.content.ComponentName p0, int p1) {
        return (android.content.pm.InstrumentationInfo) call("getInstrumentationInfo", new Class[]{android.content.ComponentName.class, int.class}, p0, p1);
    }
    @Override
    public java.util.List queryInstrumentation(java.lang.String p0, int p1) {
        return (java.util.List) call("queryInstrumentation", new Class[]{java.lang.String.class, int.class}, p0, p1);
    }
    @Override
    public android.graphics.drawable.Drawable getActivityIcon(android.content.Intent p0) {
        return (android.graphics.drawable.Drawable) call("getActivityIcon", new Class[]{android.content.Intent.class}, p0);
    }
    @Override
    public android.graphics.drawable.Drawable getActivityBanner(android.content.ComponentName p0) {
        return (android.graphics.drawable.Drawable) call("getActivityBanner", new Class[]{android.content.ComponentName.class}, p0);
    }
    @Override
    public android.graphics.drawable.Drawable getActivityBanner(android.content.Intent p0) {
        return (android.graphics.drawable.Drawable) call("getActivityBanner", new Class[]{android.content.Intent.class}, p0);
    }
    @Override
    public android.graphics.drawable.Drawable getDefaultActivityIcon() {
        return (android.graphics.drawable.Drawable) call("getDefaultActivityIcon", new Class[]{});
    }
    @Override
    public android.graphics.drawable.Drawable getApplicationIcon(java.lang.String p0) {
        return (android.graphics.drawable.Drawable) call("getApplicationIcon", new Class[]{java.lang.String.class}, p0);
    }
    @Override
    public android.graphics.drawable.Drawable getApplicationBanner(java.lang.String p0) {
        return (android.graphics.drawable.Drawable) call("getApplicationBanner", new Class[]{java.lang.String.class}, p0);
    }
    @Override
    public android.graphics.drawable.Drawable getActivityLogo(android.content.ComponentName p0) {
        return (android.graphics.drawable.Drawable) call("getActivityLogo", new Class[]{android.content.ComponentName.class}, p0);
    }
    @Override
    public android.graphics.drawable.Drawable getActivityLogo(android.content.Intent p0) {
        return (android.graphics.drawable.Drawable) call("getActivityLogo", new Class[]{android.content.Intent.class}, p0);
    }
    @Override
    public android.graphics.drawable.Drawable getApplicationLogo(java.lang.String p0) {
        return (android.graphics.drawable.Drawable) call("getApplicationLogo", new Class[]{java.lang.String.class}, p0);
    }
    @Override
    public android.graphics.drawable.Drawable getUserBadgedIcon(android.graphics.drawable.Drawable p0, android.os.UserHandle p1) {
        return (android.graphics.drawable.Drawable) call("getUserBadgedIcon", new Class[]{android.graphics.drawable.Drawable.class, android.os.UserHandle.class}, p0, p1);
    }
    @Override
    public android.graphics.drawable.Drawable getUserBadgedDrawableForDensity(android.graphics.drawable.Drawable p0, android.os.UserHandle p1, android.graphics.Rect p2, int p3) {
        return (android.graphics.drawable.Drawable) call("getUserBadgedDrawableForDensity", new Class[]{android.graphics.drawable.Drawable.class, android.os.UserHandle.class, android.graphics.Rect.class, int.class}, p0, p1, p2, p3);
    }
    @Override
    public java.lang.CharSequence getUserBadgedLabel(java.lang.CharSequence p0, android.os.UserHandle p1) {
        return (java.lang.CharSequence) call("getUserBadgedLabel", new Class[]{java.lang.CharSequence.class, android.os.UserHandle.class}, p0, p1);
    }
    @Override
    public android.content.res.XmlResourceParser getXml(java.lang.String p0, int p1, android.content.pm.ApplicationInfo p2) {
        return (android.content.res.XmlResourceParser) call("getXml", new Class[]{java.lang.String.class, int.class, android.content.pm.ApplicationInfo.class}, p0, p1, p2);
    }
    @Override
    public android.content.res.Resources getResourcesForActivity(android.content.ComponentName p0) {
        return (android.content.res.Resources) call("getResourcesForActivity", new Class[]{android.content.ComponentName.class}, p0);
    }
    @Override
    public void verifyPendingInstall(int p0, int p1) {
        call("verifyPendingInstall", new Class[]{int.class, int.class}, p0, p1);
    }
    @Override
    public void extendVerificationTimeout(int p0, int p1, long p2) {
        call("extendVerificationTimeout", new Class[]{int.class, int.class, long.class}, p0, p1, p2);
    }
    @Override
    public void setInstallerPackageName(java.lang.String p0, java.lang.String p1) {
        call("setInstallerPackageName", new Class[]{java.lang.String.class, java.lang.String.class}, p0, p1);
    }
    @Override
    public void addPackageToPreferred(java.lang.String p0) {
        call("addPackageToPreferred", new Class[]{java.lang.String.class}, p0);
    }
    @Override
    public void removePackageFromPreferred(java.lang.String p0) {
        call("removePackageFromPreferred", new Class[]{java.lang.String.class}, p0);
    }
    @Override
    public java.util.List getPreferredPackages(int p0) {
        return (java.util.List) call("getPreferredPackages", new Class[]{int.class}, p0);
    }
    @Override
    public void addPreferredActivity(android.content.IntentFilter p0, int p1, android.content.ComponentName[] p2, android.content.ComponentName p3) {
        call("addPreferredActivity", new Class[]{android.content.IntentFilter.class, int.class, android.content.ComponentName[].class, android.content.ComponentName.class}, p0, p1, p2, p3);
    }
    @Override
    public void clearPackagePreferredActivities(java.lang.String p0) {
        call("clearPackagePreferredActivities", new Class[]{java.lang.String.class}, p0);
    }
    @Override
    public int getPreferredActivities(java.util.List p0, java.util.List p1, java.lang.String p2) {
        return (Integer) call("getPreferredActivities", new Class[]{java.util.List.class, java.util.List.class, java.lang.String.class}, p0, p1, p2);
    }
    @Override
    public void setComponentEnabledSetting(android.content.ComponentName p0, int p1, int p2) {
        call("setComponentEnabledSetting", new Class[]{android.content.ComponentName.class, int.class, int.class}, p0, p1, p2);
    }
    @Override
    public void setApplicationEnabledSetting(java.lang.String p0, int p1, int p2) {
        call("setApplicationEnabledSetting", new Class[]{java.lang.String.class, int.class, int.class}, p0, p1, p2);
    }
    @Override
    public void setApplicationCategoryHint(java.lang.String p0, int p1) {
        call("setApplicationCategoryHint", new Class[]{java.lang.String.class, int.class}, p0, p1);
    }
    @Override
    public android.content.pm.PackageInstaller getPackageInstaller() {
        return (android.content.pm.PackageInstaller) call("getPackageInstaller", new Class[]{});
    }
}