package io.sixiang;

/**
 * Host half of R8: run binder transactions from *this* process's context. The
 * guest cannot do it itself (a transaction on a borrowed fd comes back
 * BR_DEAD_REPLY), so it asks over the socket and this runs instead.
 *
 * Two entry points, one for each level of "arbitrary":
 *
 *   canGetService(name)  libbinder_ndk's own getService -- typed, safe, enough
 *                        to prove the relay works.
 *   rawTxn(handle, code, in, out)
 *                        the binder wire protocol over ioctl; the parcel comes
 *                        from the guest byte for byte, so the guest can call any
 *                        method of any service it is allowed to reach.
 *   rawService(name)     GET_SERVICE over the same raw path; returns the handle
 *                        that the driver translated into this process, which the
 *                        guest can then pass back to rawTxn().
 *
 * If libsixiang_binder.so is missing or libbinder_ndk is unavailable, load()
 * returns false and the container keeps working without the relay.
 */
final class BinderBridge {

    private static boolean loaded;

    private BinderBridge() {
    }

    static synchronized boolean load() {
        if (loaded) return true;
        try {
            System.loadLibrary("sixiang_binder");
            loaded = true;
        } catch (Throwable t) {
            android.util.Log.w("SiXiang", "binder relay 不可用: " + t);
        }
        return loaded;
    }

    static native boolean canGetService(String name);

    /** Runs one transaction; returns the reply length, or a negative error. */
    static native int rawTxn(int handle, int code, byte[] in, byte[] out);

    /** servicemanager GET_SERVICE; returns a handle in this process or < 0. */
    static native int rawService(String name);

    /** 0 when the raw connection (open + version + mmap) is usable. */
    static native int selfCheck();

    /** libbinder's own parcel for this service, as hex -- the reference we compare against. */
    static native String prepareDump(String name);

    /** The token bytes libbinder itself writes (Parcel::writeInterfaceToken). */
    static native String parcelDump();

    private static final char[] HEX = "0123456789abcdef".toCharArray();

    static String hex(byte[] b, int n) {
        StringBuilder sb = new StringBuilder(n * 2);
        for (int i = 0; i < n; i++) {
            int v = b[i] & 0xff;
            sb.append(HEX[v >>> 4]).append(HEX[v & 15]);
        }
        return sb.toString();
    }

    static byte[] unhex(String s) {
        int n = s.length() / 2;
        byte[] out = new byte[n];
        for (int i = 0; i < n; i++) {
            int hi = Character.digit(s.charAt(i * 2), 16);
            int lo = Character.digit(s.charAt(i * 2 + 1), 16);
            out[i] = (byte) (((hi < 0 ? 0 : hi) << 4) | (lo < 0 ? 0 : lo));
        }
        return out;
    }
}
