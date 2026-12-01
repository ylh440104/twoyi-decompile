import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.RandomAccessFile;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicLong;

/**
 * Segmented HTTP(S) downloader for the Android system shell.
 *
 * The proot terminal has no working DNS, but app_process runs with the system
 * resolver. Each worker asks for one byte range and writes it at its offset,
 * so a dropped connection only loses one chunk.
 *
 *   CLASSPATH=/data/local/tmp/segdl.dex app_process /system/bin SegDl URL OUT [THREADS]
 */
public final class SegDl {

    private static String url;
    private static File out;
    private static long total;
    private static final String UA =
            "Mozilla/5.0 (Linux; Android 13) AppleWebKit/537.36 "
                    + "(KHTML, like Gecko) Chrome/120.0 Mobile Safari/537.36";

    public static void main(String[] args) throws Exception {
        if (args.length < 2) {
            System.err.println("usage: SegDl URL OUT [THREADS]");
            System.exit(2);
        }
        url = args[0];
        out = new File(args[1]);
        int threads = args.length > 2 ? Integer.parseInt(args[2]) : 8;

        HttpURLConnection head = open();
        head.setRequestMethod("HEAD");
        int code = head.getResponseCode();
        total = head.getContentLengthLong();
        System.out.println("HEAD " + code + " length=" + total
                + " ranges=" + head.getHeaderField("Accept-Ranges"));
        if (total <= 0) {
            throw new IOException("server did not report a length");
        }

        RandomAccessFile raf = new RandomAccessFile(out, "rw");
        raf.setLength(total);
        raf.close();

        long chunk = (total + threads - 1) / threads;
        ExecutorService pool = Executors.newFixedThreadPool(threads);
        AtomicLong done = new AtomicLong();
        final AtomicLong last = new AtomicLong(System.currentTimeMillis());
        for (int i = 0; i < threads; i++) {
            final long start = i * chunk;
            final long end = Math.min(total - 1, (i + 1) * chunk - 1);
            if (start > end) continue;
            pool.submit(new Runnable() {
                public void run() {
                    try {
                        fetch(start, end, done, last);
                    } catch (Throwable t) {
                        System.out.println("ERR " + start + "-" + end + " " + t);
                    }
                }
            });
        }
        pool.shutdown();
        while (!pool.awaitTermination(5, TimeUnit.SECONDS)) {
            long now = System.currentTimeMillis();
            if (now - last.get() > 30000) {
                System.out.println("stalled at " + done.get() + "/" + total);
                last.set(now);
            }
        }
        System.out.println("DONE " + out.length() + "/" + total);
        if (out.length() != total) System.exit(3);
    }

    private static HttpURLConnection open() throws IOException {
        HttpURLConnection c = (HttpURLConnection) new URL(url).openConnection();
        c.setConnectTimeout(30000);
        c.setReadTimeout(120000);
        c.setInstanceFollowRedirects(true);
        c.setRequestProperty("User-Agent", UA);
        return c;
    }

    private static void fetch(long start, long end, AtomicLong done, AtomicLong last)
            throws Exception {
        long pos = start;
        int tries = 0;
        RandomAccessFile raf = new RandomAccessFile(out, "rw");
        try {
            while (pos <= end) {
                HttpURLConnection c = open();
                c.setRequestProperty("Range", "bytes=" + pos + "-" + end);
                try {
                    int code = c.getResponseCode();
                    if (code != 206 && code != 200) {
                        throw new IOException("http " + code);
                    }
                    InputStream in = c.getInputStream();
                    byte[] buf = new byte[256 * 1024];
                    int n;
                    while ((n = in.read(buf)) > 0) {
                        raf.seek(pos);
                        raf.write(buf, 0, n);
                        pos += n;
                        done.addAndGet(n);
                        last.set(System.currentTimeMillis());
                    }
                    in.close();
                } catch (Throwable t) {
                    if (++tries > 8) throw t;
                    Thread.sleep(2000L * tries);
                }
            }
        } finally {
            raf.close();
        }
    }
}