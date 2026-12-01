package io.sixiang;

import android.content.Context;
import android.os.Build;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.Enumeration;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

/** Extracts lib/<primary-abi>/*.so from a guest APK for DexClassLoader. */
public class GuestApkLibs {

    public static String extract(Context ctx, String apkPath, String pkg) {
        String abi = Build.SUPPORTED_ABIS.length > 0 ? Build.SUPPORTED_ABIS[0] : Build.CPU_ABI;
        File dir = new File(ctx.getFilesDir(), "guestapps/" + pkg + "/lib");
        if (!dir.isDirectory()) dir.mkdirs();
        ZipFile z = null;
        try {
            z = new ZipFile(apkPath);
            Enumeration<? extends ZipEntry> en = z.entries();
            String prefix = "lib/" + abi + "/";
            while (en.hasMoreElements()) {
                ZipEntry e = en.nextElement();
                String name = e.getName();
                if (e.isDirectory() || !name.startsWith(prefix) || !name.endsWith(".so")) continue;
                File out = new File(dir, name.substring(prefix.length()));
                InputStream in = z.getInputStream(e);
                OutputStream o = new FileOutputStream(out);
                try {
                    byte[] buf = new byte[65536];
                    int n;
                    while ((n = in.read(buf)) > 0) o.write(buf, 0, n);
                } finally {
                    try { in.close(); } catch (Throwable ignored) {}
                    try { o.close(); } catch (Throwable ignored) {}
                }
                //noinspection ResultOfMethodCallIgnored
                out.setExecutable(true, false);
            }
            return dir.getAbsolutePath();
        } catch (Throwable t) {
            return null;
        } finally {
            if (z != null) {
                try { z.close(); } catch (Throwable ignored) {}
            }
        }
    }
}