package io.sixiang;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.ApplicationInfo;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.net.LocalServerSocket;
import android.net.LocalSocket;
import android.net.LocalSocketAddress;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.text.InputType;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.HorizontalScrollView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.nio.Buffer;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.IntBuffer;
import java.nio.MappedByteBuffer;
import java.nio.channels.FileChannel;
import java.util.ArrayList;
import java.util.List;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/**
 * SiXiang -- a container UI in the shape twoyi has: status bar, the guest's
 * screen, settings, recents, and a terminal.
 *
 * Transport (R5): the guest owns the pixels. It allocates buffers with
 * memfd_create and hands them over an abstract unix socket as (pid, fd); this
 * side opens /proc/&lt;pid&gt;/fd/&lt;n&gt;, which resolves to the same memfd, maps it and
 * blits. Control messages (tap / hit / focus / rel) travel on the same socket,
 * so there is no agreed-upon file and no layout knowledge on this side: the
 * guest decides which tile a tap hit.
 */
public class MainActivity extends Activity {

    private static final String CTL = "sixiang-fb";
    private static final int REQ_APK = 1001;

    private static final int[][] RES = {{320, 568}, {360, 640}, {480, 854}};
    private static final int[] FPSS = {15, 20, 30};
    private static final int[] DPIS = {80, 100, 130};

    private static final String[][] APPLETS = {
            {"win", "clock"}, {"win", "paint"}, {"win", "meter"}, {"uname", "-a"},
            {"id"}, {"date"}, {"uptime"}, {"ls", "/"},
            {"ls", "/system"}, {"ls", "/system/lib64"}, {"ls", "/proc"}, {"cat", "/proc/version"},
            {"head", "-3", "/proc/cpuinfo"}, {"free"}, {"df"}, {"echo", "SiXiang"},
    };

    private static final String[] LABELS = {
            "CLOCK", "PAINT", "METER", "UNAME",
            "ID", "DATE", "UPTIME", "LS /",
            "SYSTEM", "LIB64", "PROC", "VERSION",
            "CPUINFO", "FREE", "DF", "ECHO",
    };

    private final Handler ui = new Handler(Looper.getMainLooper());

    private TextView status;
    private TextView console;
    private ScrollView consoleScroll;
    private EditText input;
    private FrameView screen;
    private FrameLayout appLayer;
    private GuestAppRuntime guestRuntime;
    private LinearLayout recents;
    private LinearLayout tasks;
    private TextView recentsEmpty;

    private volatile boolean busy;
    private volatile boolean alive = true;
    private volatile boolean streaming;
    private volatile int frames;
    private int fpsBase;
    private long fpsT0;

    private int fbW = 320, fbH = 568, fps = 20, dpi = 100;

    private File guestDir;
    private File loader;
    private Process screenProc;
    private String wmName = "sixiang-wm";

    /* The container's shell service (`sx sh`) is a real `toybox sh`; it publishes
     * an abstract socket named "<wm>-sh" that is a byte pipe to that shell's
     * stdin/stdout. Once attached, a line typed in the terminal is a real command
     * running inside the guest, and what comes back is its real output. */
    private LocalSocket shSock;
    private OutputStream shIn;
    private volatile boolean shUp;
    private volatile boolean shellRun;

    /* The "system" panel: the guest's live service table, asked for over the ctl
     * socket (`svcs` -> `svc <n>` / `svcitem <name> <pid>` / `svcend`). */
    private TextView sysPanel;
    private boolean sysOn;
    private int svcCount;
    private StringBuilder svcBuf;
    private StringBuilder propBuf;
    private int propCount;

    private LocalServerSocket server;
    private LocalSocket conn;
    private OutputStream toGuest;
    private int guestPid;
    private int slotCount;
    private int ready;
    private android.os.ParcelFileDescriptor[] slotPfd;
    private android.os.ParcelFileDescriptor binderPfd;
    private MappedByteBuffer[] slotMap;
    private IntBuffer[] slotInts;

    private volatile int touchSeq;
    private volatile int focusTile = -1;

    /* ------------------------------------------------------------------ ui */

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        android.util.Log.i("SiXiang", "onCreate " + Integer.toHexString(hashCode())
                + " task=" + getTaskId());

        SharedPreferences sp = getSharedPreferences("sixiang", MODE_PRIVATE);
        fbW = sp.getInt("w", 320);
        fbH = sp.getInt("h", 568);
        fps = sp.getInt("fps", 20);
        dpi = sp.getInt("dpi", 100);

        float d = getResources().getDisplayMetrics().density;
        int pad = (int) (10 * d);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(0xFF0A0E12);
        root.setPadding(pad, pad, pad, pad);

        LinearLayout head = new LinearLayout(this);
        head.setOrientation(LinearLayout.HORIZONTAL);
        head.setGravity(Gravity.CENTER_VERTICAL);

        TextView title = new TextView(this);
        title.setText("SiXiang");
        title.setTextSize(20);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        title.setTextColor(0xFF7FD1FF);
        head.addView(title, new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        status = new TextView(this);
        status.setTextSize(11);
        status.setGravity(Gravity.END);
        status.setTextColor(0xFF8A9AA6);
        status.setText("容器未启动");
        head.addView(status);
        root.addView(head);

        screen = new FrameView(this);
        screen.setTapListener(new TapListener() {
            public void onTap(int gx, int gy) {
                onGuestTap(gx, gy);
            }

            public void onDrag(int phase, int gx, int gy) {
                if (toGuest != null) send("drag " + phase + " " + gx + " " + gy);
            }
        });
        LinearLayout.LayoutParams slp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f);
        slp.topMargin = pad;
        root.addView(screen, slp);

        LinearLayout recentRow = new LinearLayout(this);
        recentRow.setOrientation(LinearLayout.HORIZONTAL);
        recentRow.setGravity(Gravity.CENTER_VERTICAL);

        TextView rlab = new TextView(this);
        rlab.setText("最近");
        rlab.setTextSize(10);
        rlab.setTextColor(0xFF8A9AA6);
        recentRow.addView(rlab);

        recents = new LinearLayout(this);
        recents.setOrientation(LinearLayout.HORIZONTAL);
        HorizontalScrollView rh = new HorizontalScrollView(this);
        rh.setHorizontalScrollBarEnabled(false);
        rh.addView(recents);
        recentRow.addView(rh, new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        LinearLayout taskRow = new LinearLayout(this);
        taskRow.setOrientation(LinearLayout.HORIZONTAL);
        taskRow.setGravity(Gravity.CENTER_VERTICAL);

        TextView tlab = new TextView(this);
        tlab.setText("任务");
        tlab.setTextSize(10);
        tlab.setTextColor(0xFF8A9AA6);
        taskRow.addView(tlab);

        tasks = new LinearLayout(this);
        tasks.setOrientation(LinearLayout.HORIZONTAL);
        HorizontalScrollView th = new HorizontalScrollView(this);
        th.setHorizontalScrollBarEnabled(false);
        th.addView(tasks);
        taskRow.addView(th, new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        /* Fixed height: chips appear when a window opens, and if this row grew
         * at that moment the guest surface would shrink under the finger --
         * which also invalidates any cached tap geometry. */
        root.addView(taskRow, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, (int) (34 * d)));

        recentsEmpty = new TextView(this);
        recentsEmpty.setText("（还没有启动过 guest 程序）");
        recentsEmpty.setTextSize(10);
        recentsEmpty.setTextColor(0xFF4A5A66);
        recents.addView(recentsEmpty);
        root.addView(recentRow);

        LinearLayout controls = new LinearLayout(this);
        controls.setOrientation(LinearLayout.HORIZONTAL);

        controls.addView(btn("启动容器", new View.OnClickListener() {
            public void onClick(View v) {
                new Thread(new Runnable() {
                    public void run() {
                        boot();
                    }
                }).start();
            }
        }), weight());
        controls.addView(btn("停止", new View.OnClickListener() {
            public void onClick(View v) {
                shutdown();
            }
        }));
        controls.addView(btn("设置", new View.OnClickListener() {
            public void onClick(View v) {
                showSettings();
            }
        }));
        controls.addView(btn("关闭窗口", new View.OnClickListener() {
            public void onClick(View v) {
                send("close");
            }
        }));
        controls.addView(btn("终端", new View.OnClickListener() {
            public void onClick(View v) {
                consoleScroll.setVisibility(
                        consoleScroll.getVisibility() == View.VISIBLE ? View.GONE : View.VISIBLE);
            }
        }));
        controls.addView(btn("系统", new View.OnClickListener() {
            public void onClick(View v) {
                sysOn = !sysOn;
                sysPanel.setVisibility(sysOn ? View.VISIBLE : View.GONE);
                if (sysOn) {
                    sysPanel.setText("查询容器服务与属性…");
                    svcCount = 0;
                    propCount = 0;
                    send("svcs");
                    send("props");
                }
            }
        }));
        controls.addView(btn("应用", new View.OnClickListener() {
            public void onClick(View v) {
                startActivity(new Intent(MainActivity.this, AppsActivity.class));
            }
        }));
        controls.addView(btn("镜像", new View.OnClickListener() {
            public void onClick(View v) {
                showRoms();
            }
        }));
        root.addView(controls);

        console = new TextView(this);
        console.setTextSize(9);
        console.setTypeface(Typeface.MONOSPACE);
        console.setTextColor(0xFFC8F0D0);
        console.setTextIsSelectable(true);
        consoleScroll = new ScrollView(this);
        consoleScroll.setBackgroundColor(0xFF05070A);
        consoleScroll.addView(console);
        LinearLayout.LayoutParams clp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, (int) (128 * d));
        clp.topMargin = pad;
        root.addView(consoleScroll, clp);

        sysPanel = new TextView(this);
        sysPanel.setTextSize(10);
        sysPanel.setTypeface(Typeface.MONOSPACE);
        sysPanel.setTextColor(0xFF9FD8FF);
        sysPanel.setBackgroundColor(0xFF0A1018);
        sysPanel.setPadding(pad, pad / 2, pad, pad / 2);
        sysPanel.setVisibility(View.GONE);
        root.addView(sysPanel);

        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.setGravity(Gravity.CENTER_VERTICAL);

        input = new EditText(this);
        input.setText("uname -a");
        input.setTextSize(11);
        input.setSingleLine(true);
        input.setTextColor(0xFFC8F0D0);
        input.setInputType(InputType.TYPE_CLASS_TEXT);
        row.addView(input, new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        row.addView(btn("运行", new View.OnClickListener() {
            public void onClick(View v) {
                final String line = input.getText().toString().trim();
                if (line.length() == 0) return;
                send("text " + line);          /* typed text also lands in the guest */
                if (shUp) {
                    shellWrite(line);          /* and runs in the guest's real shell */
                    return;
                }
                new Thread(new Runnable() {
                    public void run() {
                        runGuestCommand(line);
                    }
                }).start();
            }
        }));
        root.addView(row);

        appLayer = new FrameLayout(this);
        appLayer.setBackgroundColor(0xFF0A0E12);
        appLayer.setVisibility(View.GONE);
        FrameLayout shell = new FrameLayout(this);
        shell.addView(root, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));
        shell.addView(appLayer, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT));
        setContentView(shell);
        ui.post(statusTick);

        String startApk = getIntent().getStringExtra("sixiang.apk");
        String startActivity = getIntent().getStringExtra("sixiang.activity");
        android.util.Log.i("SiXiang", "intent: apk=" + startApk
                + " activity=" + startActivity
                + " second=" + getIntent().getBooleanExtra("sixiang.second", false));
        if (startApk != null) {
            Bundle guestExtras = null;
            if (getIntent().getBooleanExtra("sixiang.second", false)) {
                guestExtras = new Bundle();
                guestExtras.putBoolean("sixiang.second", true);
            }
            openGuestApp(startApk, startActivity, guestExtras);
        }
        if (getIntent().getBooleanExtra("sixiang.apps", false)) showGuestApps();

        new Thread(new Runnable() {
            public void run() {
                boot();
            }
        }).start();
    }

private void showGuestApps() {
        final java.util.List<GuestApps.App> apps = GuestApps.scan(this);
        say("应用列表: " + apps.size() + " 个");
        final AlertDialog[] holder = new AlertDialog[1];

        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        int pad = (int) (8 * getResources().getDisplayMetrics().density);
        box.setPadding(pad, pad, pad, pad);

        if (apps.isEmpty()) {
            TextView empty = new TextView(this);
            empty.setText("还没有安装容器应用");
            empty.setTextSize(11);
            empty.setTextColor(0xFF8A9AA6);
            box.addView(empty);
        }

        for (final GuestApps.App a : apps) {
            LinearLayout row = new LinearLayout(this);
            row.setOrientation(LinearLayout.HORIZONTAL);
            row.setGravity(Gravity.CENTER_VERTICAL);

            TextView tv = new TextView(this);
            tv.setText(a.label + "\n" + a.pkg);
            tv.setTextSize(11);
            tv.setTextColor(0xFFC8F0D0);
            tv.setPadding(0, pad, pad, pad);
            row.addView(tv, new LinearLayout.LayoutParams(0,
                    ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

            Button run = new Button(this);
            run.setText("运行");
            run.setTextSize(10);
            run.setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) {
                    if (holder[0] != null) holder[0].dismiss();
                    openGuestApp(a.file.getAbsolutePath(), a.activity);
                }
            });
            row.addView(run);

            Button del = new Button(this);
            del.setText("删");
            del.setTextSize(10);
            del.setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) {
                    //noinspection ResultOfMethodCallIgnored
                    a.file.delete();
                    if (holder[0] != null) holder[0].dismiss();
                    showGuestApps();
                }
            });
            row.addView(del);
            box.addView(row);
        }

        Button install = new Button(this);
        install.setText("安装 APK…");
        install.setTextSize(11);
        install.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                if (holder[0] != null) holder[0].dismiss();
                pickApk();
            }
        });
        box.addView(install);

        ScrollView sv = new ScrollView(this);
        sv.addView(box);
        holder[0] = new AlertDialog.Builder(this)
                .setTitle("容器应用")
                .setView(sv)
                .setNegativeButton("关闭", null)
                .show();
    }

    private void pickApk() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("application/vnd.android.package-archive");
        try {
            startActivityForResult(i, REQ_APK);
        } catch (Throwable t) {
            say("没有文件选择器: " + t);
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != REQ_APK || resultCode != RESULT_OK || data == null) return;
        Uri uri = data.getData();
        if (uri == null) return;
        try {
            GuestApps.App a = GuestApps.install(this, uri);
            say("已安装容器应用: " + a.label);
            showGuestApps();
        } catch (Throwable t) {
            say("安装 APK 失败: " + t);
        }
    }

    private void openGuestApp(String apk, String activity) {
        openGuestApp(apk, activity, null);
    }

    private void openGuestApp(String apk, String activity, Bundle extras) {
        if (guestRuntime != null) {
            guestRuntime.destroy();
            guestRuntime = null;
        }
        appLayer.removeAllViews();
        appLayer.setVisibility(View.VISIBLE);

        float d = getResources().getDisplayMetrics().density;
        int barH = (int) (36 * d);

        LinearLayout bar = new LinearLayout(this);
        bar.setOrientation(LinearLayout.HORIZONTAL);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        bar.setBackgroundColor(0xFF101820);
        bar.setPadding((int) (8 * d), 0, (int) (8 * d), 0);

        TextView appTitle = new TextView(this);
        appTitle.setText("SiXiang · 容器");
        appTitle.setTextColor(0xFF7FD1FF);
        appTitle.setTextSize(11);
        bar.addView(appTitle, new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        Button back = new Button(this);
        back.setText("← 容器");
        back.setTextSize(10);
        back.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                closeGuestApp();
            }
        });
        bar.addView(back);
        appLayer.addView(bar, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, barH));

        FrameLayout content = new FrameLayout(this);
        FrameLayout.LayoutParams clp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT);
        clp.topMargin = barH;
        appLayer.addView(content, clp);

        try {
            guestRuntime = GuestAppRuntime.start(this, content, apk, activity,
                    new Runnable() {
                        public void run() {
                            closeGuestApp();
                        }
                    }, extras);
            say("guest app: " + apk + " / " + activity);
        } catch (Throwable t) {
            say("guest app 失败: " + t);
            TextView tv = new TextView(this);
            tv.setText("guest app 失败: " + t);
            tv.setTextSize(11);
            tv.setTextColor(0xFFFF8080);
            tv.setPadding(16, 60, 16, 16);
            content.addView(tv);
        }
    }

    private void closeGuestApp() {
        if (guestRuntime != null) {
            guestRuntime.destroy();
            guestRuntime = null;
        }
        if (appLayer != null) {
            appLayer.removeAllViews();
            appLayer.setVisibility(View.GONE);
        }
    }

    @Override
    public void onBackPressed() {
        android.util.Log.i("SiXiang", "host back layer="
                + (appLayer == null ? -1 : appLayer.getVisibility())
                + " rt=" + (guestRuntime != null));
        if (appLayer != null && appLayer.getVisibility() == View.VISIBLE) {
            if (guestRuntime != null && guestRuntime.back()) return;
            closeGuestApp();
            return;
        }
        super.onBackPressed();
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (guestRuntime != null) guestRuntime.resume();
    }

    @Override
    protected void onPause() {
        if (guestRuntime != null) guestRuntime.pause();
        super.onPause();
    }

        /* 两仪形态的界面：镜像管理（列出 / 校验 / 选择 / 持久化）。
     * 选择只影响“启动入口”的状态显示；本环境不引导 AOSP（缺 root/SELinux
     * 与可启动镜像），状态机会把原因写出来，而不是假装启动成功。 */
    private void showRoms() {
        File dir = new File(getExternalFilesDir(null), "rom");
        if (!dir.isDirectory()) dir.mkdirs();
        File[] files = dir.listFiles();
        java.util.List<File> roms = new java.util.ArrayList<File>();
        StringBuilder sb = new StringBuilder();
        if (files != null) {
            java.util.Arrays.sort(files);
            for (int i = 0; i < files.length; i++) {
                File f = files[i];
                String n = f.getName().toLowerCase();
                if (!f.isFile()) continue;
                if (!n.endsWith(".zip") && !n.endsWith(".img") && !n.endsWith(".gz")) continue;
                roms.add(f);
                sb.append(roms.size()).append(". ").append(f.getName())
                        .append("  ").append(f.length() / (1024 * 1024)).append(" MB")
                        .append("  @").append(f.lastModified()).append("\n");
            }
        }
        SharedPreferences sp = getSharedPreferences("sixiang", MODE_PRIVATE);
        String cur = sp.getString("rom.path", "");
        sb.append("\n当前选择：").append(cur.length() > 0 ? new File(cur).getName() : "（无）");
        sb.append("\n目录：").append(dir.getAbsolutePath());
        sb.append("\n\n本环境不引导 AOSP 系统栈（缺 root/SELinux 与可启动镜像），");
        sb.append("\n选择镜像只影响启动状态机的显示。");
        final java.util.List<File> picked = roms;
        String[] names = new String[picked.size()];
        for (int i = 0; i < picked.size(); i++) names[i] = picked.get(i).getName();
        new AlertDialog.Builder(this)
                .setTitle("镜像管理")
                .setMessage(sb.toString())
                .setItems(names, new android.content.DialogInterface.OnClickListener() {
                    public void onClick(android.content.DialogInterface d, int which) {
                        selectRom(picked.get(which));
                    }
                })
                .setNeutralButton("清除选择", new android.content.DialogInterface.OnClickListener() {
                    public void onClick(android.content.DialogInterface d, int which) {
                        getSharedPreferences("sixiang", MODE_PRIVATE).edit()
                                .remove("rom.path").apply();
                        say("镜像：已清除选择");
                    }
                })
                .setPositiveButton("关闭", null)
                .show();
        say("镜像：目录内 " + picked.size() + " 个候选");
    }

    /* 选择镜像 = 按镜像持久化（path / size / mtime），并给启动状态机一个明确状态。 */
    private void selectRom(File f) {
        getSharedPreferences("sixiang", MODE_PRIVATE).edit()
                .putString("rom.path", f.getAbsolutePath())
                .putLong("rom.size", f.length())
                .putLong("rom.mtime", f.lastModified())
                .apply();
        say("镜像：已选择 " + f.getName() + "（" + (f.length() / (1024 * 1024)) + " MB）");
        say("镜像校验：size=" + f.length() + " mtime=" + f.lastModified());
        say("启动状态：已就绪（未引导）— 缺 root/SELinux 与可启动镜像，不进入 booting");
    }

    private Button btn(String text, View.OnClickListener l) {
        Button b = new Button(this);
        b.setText(text);
        b.setTextSize(12);
        b.setOnClickListener(l);
        return b;
    }

    private LinearLayout.LayoutParams weight() {
        return new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f);
    }

    @Override
    protected void onDestroy() {
        closeGuestApp();
        android.util.Log.i("SiXiang", "onDestroy " + Integer.toHexString(hashCode())
                + " changing=" + isChangingConfigurations());
        /* A relaunch creates the new instance before the old boot thread has
         * finished. Stop this instance's container and mark it dead so that
         * thread cannot bind the ctl socket after the new instance starts. */
        alive = false;
        shutdown();
        closeQuietly(server);
        server = null;
        super.onDestroy();
    }

    @Override
    protected void onNewIntent(android.content.Intent intent) {
        super.onNewIntent(intent);
        setIntent(intent);
        android.util.Log.i("SiXiang", "onNewIntent " + Integer.toHexString(hashCode()));
        String apk = intent.getStringExtra("sixiang.apk");
        if (apk != null) {
            Bundle guestExtras = null;
            if (intent.getBooleanExtra("sixiang.second", false)) {
                guestExtras = new Bundle();
                guestExtras.putBoolean("sixiang.second", true);
            }
            openGuestApp(apk, intent.getStringExtra("sixiang.activity"), guestExtras);
        }
        if (intent.getBooleanExtra("sixiang.apps", false)) showGuestApps();
    }

    private final Runnable statusTick = new Runnable() {
        public void run() {
            long now = System.currentTimeMillis();
            if (fpsT0 == 0) {
                fpsT0 = now;
                fpsBase = frames;
            }
            double f = 0;
            long dt = now - fpsT0;
            if (dt > 0) f = (frames - fpsBase) * 1000.0 / dt;
            if (fpsT0 + 2000 < now) {
                fpsT0 = now;
                fpsBase = frames;
            }
            if (streaming) {
                status.setText(String.format("%dx%d · %d fps · frame %d · %.0f",
                        fbW, fbH, fps, frames, f));
            } else if (frames > 0) {
                status.setText("已停止 · 最后 frame " + frames);
            }
            ui.postDelayed(this, 500);
        }
    };

    // ------------------------------------------------------------- settings

    private void showSettings() {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        addGroup(box, "分辨率（guest 画面）", new String[]{"320x568", "360x640", "480x854"},
                resIndex(), 0);
        addGroup(box, "帧率", new String[]{"15", "20", "30"}, fpsIndex(), 1);
        addGroup(box, "DPI（guest 布局缩放）", new String[]{"80", "100", "130"}, dpiIndex(), 2);

        new AlertDialog.Builder(this)
                .setTitle("容器设置")
                .setView(box)
                .setPositiveButton("关闭", null)
                .show();
    }

    private int resIndex() {
        for (int i = 0; i < RES.length; i++)
            if (RES[i][0] == fbW && RES[i][1] == fbH) return i;
        return 0;
    }

    private int fpsIndex() {
        for (int i = 0; i < FPSS.length; i++) if (FPSS[i] == fps) return i;
        return 1;
    }

    private int dpiIndex() {
        for (int i = 0; i < DPIS.length; i++) if (DPIS[i] == dpi) return i;
        return 1;
    }

    private void addGroup(LinearLayout box, String titleText, String[] items,
                          int selected, final int kind) {
        float d = getResources().getDisplayMetrics().density;
        int pad = (int) (10 * d);

        TextView t = new TextView(this);
        t.setText(titleText);
        t.setTextSize(11);
        t.setTextColor(0xFF6B7A88);
        t.setPadding(0, pad, 0, 2);
        box.addView(t);

        LinearLayout row = new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        for (int i = 0; i < items.length; i++) {
            final int idx = i;
            Button b = new Button(this);
            b.setText(items[i]);
            b.setTextSize(11);
            if (i == selected) b.setTypeface(Typeface.DEFAULT_BOLD);
            b.setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) {
                    pick(kind, idx);
                }
            });
            row.addView(b, new LinearLayout.LayoutParams(0,
                    ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        }
        box.addView(row);
    }

    private void pick(int kind, int idx) {
        if (kind == 0) {
            fbW = RES[idx][0];
            fbH = RES[idx][1];
        } else if (kind == 1) {
            fps = FPSS[idx];
        } else {
            dpi = DPIS[idx];
        }
        getSharedPreferences("sixiang", MODE_PRIVATE).edit()
                .putInt("w", fbW).putInt("h", fbH)
                .putInt("fps", fps).putInt("dpi", dpi).apply();
        say("设置: " + fbW + "x" + fbH + " · " + fps + "fps · dpi " + dpi + "（重启容器生效）");
        restartContainer();
    }

    private void restartContainer() {
        shutdown();
        screen.alloc();
        new Thread(new Runnable() {
            public void run() {
                boot();
            }
        }).start();
    }

    // ---------------------------------------------------------------- output

    private void say(final String s) {
        android.util.Log.i("SiXiang", s);
        ui.post(new Runnable() {
            public void run() {
                console.append(s);
                console.append("\n");
                consoleScroll.post(new Runnable() {
                    public void run() {
                        consoleScroll.fullScroll(View.FOCUS_DOWN);
                    }
                });
            }
        });
    }

    /* The panel shows what the container says about itself: its service table
     * (from sx sm) and the properties its init set from init.rc. */
    private void showSys() {
        final StringBuilder sb = new StringBuilder();
        sb.append("容器服务 ").append(svcCount).append(" 个\n");
        if (svcBuf != null) sb.append(svcBuf);
        sb.append("容器属性 ").append(propCount).append(" 条\n");
        if (propBuf != null) sb.append(propBuf);
        final String text = sb.toString();
        ui.post(new Runnable() {
            public void run() {
                if (sysPanel != null) sysPanel.setText(text);
            }
        });
        say("系统: " + svcCount + " 个服务 / " + propCount + " 条属性");
    }

    /* Attach the terminal to the guest's shell service. The guest keeps one
     * shell process alive across attaches, so `cd` / variables survive; the
     * socket is only a pipe to it. Reconnects when the guest reboots. */
    private void attachShell() {
        final String name = wmName + "-sh";
        for (int attempt = 0; attempt < 60 && shellRun; attempt++) {
            LocalSocket s = new LocalSocket();
            try {
                s.connect(new LocalSocketAddress(name,
                        LocalSocketAddress.Namespace.ABSTRACT));
            } catch (Throwable t) {
                closeQuietly(s);
                try {
                    Thread.sleep(200);
                } catch (InterruptedException e) {
                    return;
                }
                continue;
            }
            try {
                shIn = s.getOutputStream();
                shSock = s;
                shUp = true;
                sayBoth("容器 shell", "已接入 " + name + "（真 toybox sh）");
                InputStream in = s.getInputStream();
                byte[] buf = new byte[1024];
                int n;
                while (shellRun && (n = in.read(buf)) > 0) {
                    final String out = new String(buf, 0, n, "UTF-8");
                    ui.post(new Runnable() {
                        public void run() {
                            console.append(out);
                            CharSequence t = console.getText();
                            if (t.length() > 12000) {
                                console.setText(t.subSequence(t.length() - 8000, t.length()));
                            }
                            consoleScroll.post(new Runnable() {
                                public void run() {
                                    consoleScroll.fullScroll(View.FOCUS_DOWN);
                                }
                            });
                        }
                    });
                }
            } catch (Throwable ignored) {
                /* the guest went away; retry below */
            }
            shUp = false;
            shIn = null;
            closeQuietly(shSock);
            shSock = null;
            if (!shellRun) return;
            say("容器 shell 断开，重连…");
            try {
                Thread.sleep(500);
            } catch (InterruptedException e) {
                return;
            }
        }
    }

    private void shellWrite(String line) {
        OutputStream o = shIn;
        if (o == null) return;
        say("$ " + line);                 /* terminal echo, also greppable */
        try {
            o.write((line + "\n").getBytes("UTF-8"));
            o.flush();
        } catch (Throwable t) {
            say("  !! shell 写入失败: " + t);
        }
    }

    private void sayBoth(String k, String v) {
        say("  " + k + ": " + v);
    }

    // ------------------------------------------------------------------ boot

    private void boot() {
        if (!alive) return;
        if (busy) {
            say("(正在运行，忽略)");
            return;
        }
        busy = true;
        try {
            ui.post(new Runnable() {
                public void run() {
                    console.setText("");
                }
            });

            say("SiXiang container v0.4  " + fbW + "x" + fbH + " @" + fps + "fps dpi" + dpi);
            sayBoth("device", Build.MANUFACTURER + " " + Build.MODEL + " / API " + Build.VERSION.SDK_INT);

            guestDir = new File(getFilesDir(), "guest");
            File toybox = new File(guestDir, "system/bin/toybox");
            File linker64 = new File(guestDir, "system/bin/linker64");
            File libc = new File(guestDir, "system/lib64/libc.so");
            if (!toybox.isFile() || !linker64.isFile() || !libc.isFile()) {
                File override = new File(getFilesDir(), "guest.zip");
                boolean useOverride = override.isFile();
                say("解包 " + (useOverride ? "files/guest.zip" : "assets/guest.zip"));
                long t0 = System.currentTimeMillis();
                InputStream in = useOverride
                        ? new FileInputStream(override)
                        : getAssets().open("guest.zip");
                unzip(in, guestDir);
                sayBoth("解包耗时", (System.currentTimeMillis() - t0) + " ms");
            }
            sayBoth("toybox", toybox.length() + " B");

            loader = chooseLoader();
            if (loader == null) {
                say("FAIL 没有可执行的 mini_loader");
                return;
            }
            sayBoth("loader", loader.getAbsolutePath());

            if (!alive) return;
            say("画面通道（socket + memfd）");
            startScreen(linker64);

            say("容器 shell（sx sh → 真 toybox sh）");
            shellRun = true;
            new Thread(new Runnable() {
                public void run() {
                    attachShell();
                }
            }).start();

            say("guest 程序");
            int a = runToybox(new String[]{"uname", "-a"});
            if (a == 0) {
                runToybox(new String[]{"id"});
                say("== guest 程序已在本 app 内运行 ==");
            } else {
                say("== guest 程序失败 ==");
            }
        } catch (Throwable t) {
            say("!! 异常 " + t);
            t.printStackTrace();
        } finally {
            busy = false;
        }
    }

    private void ensureServer() throws Exception {
        if (server != null) return;
        server = new LocalServerSocket(CTL);
        new Thread(new Runnable() {
            public void run() {
                while (true) {
                    LocalServerSocket srv = server;
                    if (srv == null) return;
                    try {
                        handleConnection(srv.accept());
                    } catch (Throwable t) {
                        say("  ctl 接受失败: " + t);
                        return;
                    }
                }
            }
        }).start();
    }

    private void startScreen(File linker64) {
        if (!alive) return;
        try {
            ensureServer();
            if (!alive) return;

            if (BinderBridge.load()) {
                int sc = BinderBridge.selfCheck();
                say("binder raw: " + (sc == 0 ? "已打开并 mmap" : "失败 step=" + sc));
                /* The AIDL envelope reference: what libbinder writes for a real
                 * service, to compare with the parcel the guest hands over. */
            }
            File bin = new File(guestDir, "sx");
            copyAsset("sx", bin);
            File apps = new File(guestDir, "apps.txt");
            writeLabels(apps, LABELS);
            File applets = new File(guestDir, "applets.txt");
            writeApplets(applets);
            File rc = new File(guestDir, "init.rc");
            writeInitRc(rc);
            slotMap = null;
            slotInts = null;
            slotCount = 0;
            ready = 0;
            frames = 0;
            fpsT0 = 0;
            /* unique per boot: a stale guest from a previous container cannot
             * steal the window server's name */
            wmName = "sixiang-wm-" + Long.toHexString(System.currentTimeMillis() & 0xffffff);

            List<String> cmd = new ArrayList<String>();
            cmd.add(loader.getAbsolutePath());
            cmd.add("--interp");
            cmd.add(linker64.getAbsolutePath());
            cmd.add(bin.getAbsolutePath());
            cmd.add("init");

            ProcessBuilder pb = new ProcessBuilder(cmd);
            pb.environment().put("LD_LIBRARY_PATH",
                    new File(guestDir, "system/lib64").getAbsolutePath());
            pb.environment().put("SIXIANG_CTL", CTL);
            pb.environment().put("SIXIANG_ROOT", guestDir.getAbsolutePath());
            pb.environment().put("SIXIANG_LINKER", linker64.getAbsolutePath());
            pb.environment().put("SIXIANG_SELF", bin.getAbsolutePath());
            pb.environment().put("SIXIANG_TOYBOX",
                    new File(guestDir, "system/bin/toybox").getAbsolutePath());
            pb.environment().put("SIXIANG_SHELL",
                    new File(guestDir, "system/bin/sh").getAbsolutePath());
            pb.environment().put("SIXIANG_WM", wmName);
            pb.environment().put("SIXIANG_APPS", apps.getAbsolutePath());
            pb.environment().put("SIXIANG_APPLETS", applets.getAbsolutePath());
            pb.environment().put("SIXIANG_W", String.valueOf(fbW));
            pb.environment().put("SIXIANG_H", String.valueOf(fbH));
            pb.environment().put("SIXIANG_FPS", String.valueOf(fps));
            pb.environment().put("SIXIANG_DPI", String.valueOf(dpi));
            pb.redirectErrorStream(true);

            if (!alive) return;
            screenProc = pb.start();
            sayBoth("init", bin.length() + " B · " + fbW + "x" + fbH + " · dpi " + dpi);

            final Process p = screenProc;
            new Thread(new Runnable() {
                public void run() {
                    try {
                        BufferedReader r = new BufferedReader(
                                new InputStreamReader(p.getInputStream()));
                        String l;
                        while ((l = r.readLine()) != null) say("  init| " + l);
                        say("  init 退出 exit=" + p.waitFor());
                    } catch (Throwable t) {
                        say("  init 监控失败 " + t);
                    }
                }
            }).start();

            /* The first frame logs PASS from blit(); this only makes a silent
             * failure visible after a generous wait. Do not block the boot
             * thread here: the shell attach starts immediately after this. */
            new Thread(new Runnable() {
                public void run() {
                    try {
                        Thread.sleep(15000);
                    } catch (InterruptedException e) {
                        return;
                    }
                    if (frames == 0) say("  FAIL 画面没有到达（15s）");
                }
            }).start();
        } catch (Throwable t) {
            say("  !! 画面通道失败 " + t);
        }
    }

    /** Reads the guest's control stream until the connection drops. */
    private void handleConnection(LocalSocket s) throws Exception {
        conn = s;
        BufferedReader r = new BufferedReader(new InputStreamReader(s.getInputStream()));
        toGuest = s.getOutputStream();
        ready = 0;
        String line;
        while ((line = r.readLine()) != null) {
            if (line.startsWith("hello ")) {
                String[] p = line.trim().split("\\s+");
                if (p.length >= 5) {
                    guestPid = Integer.parseInt(p[1]);
                    int w = Integer.parseInt(p[2]);
                    int h = Integer.parseInt(p[3]);
                    say("  ctl: guest pid=" + guestPid + " " + w + "x" + h);
                    openSlots();
                    for (int i = 0; i < slotCount; i++) sendFd(i);
                    clearPendingFds();

                    /* The ctl channel is up now, so these requests reach the
                     * guest. Sending them from boot() raced the connect and
                     * lost the system panel data. */
                    send("svcs");
                    send("props");

                    /* R8 probe: an app process is allowed to open /dev/binder
                     * (that is how libbinder works). If we can pass that fd to
                     * the guest, the guest can try to speak binder through it,
                     * which is the gate for init/zygote/system_server. */
                    try {
                        binderPfd = android.os.ParcelFileDescriptor.open(
                                new File("/dev/binder"),
                                android.os.ParcelFileDescriptor.MODE_READ_WRITE);
                        say("binder: 打开 /dev/binder 成功（probe）");
                        conn.setFileDescriptorsForSend(new java.io.FileDescriptor[]{
                                binderPfd.getFileDescriptor()});
                        send("binder");
                        clearPendingFds();
                    } catch (Throwable t) {
                        say("binder: 打不开 /dev/binder: " + t);
                    }

                    /* prove the keyboard path immediately: the guest renders it */
                    send("text READY");
                }
            } else if (line.startsWith("bufok ")) {
                int slot = Integer.parseInt(line.substring(6).trim());
                ready++;
                streaming = ready >= slotCount;
                say("  ctl: guest 已挂上 slot " + slot + "（" + ready + "/" + slotCount + "）");
            } else if (line.startsWith("frame ")) {
                int slot = Integer.parseInt(line.substring(6).trim());
                blit(slot);
                send("rel " + slot);
            } else if (line.startsWith("req ")) {
                /* R8 relay: the guest asks, this process performs the lookup */
                final String name = line.substring(4).trim();
                if (!BinderBridge.load()) {
                    say("relay: JNI 桥不可用，无法替 guest 查询 " + name);
                } else {
                    boolean ok = BinderBridge.canGetService(name);
                    say("relay: getService(\"" + name + "\") -> " + (ok ? "有句柄" : "null"));
                }
            } else if (line.startsWith("launch ")) {
                String[] p = line.trim().split("\\s+");
                if (p.length >= 2) onLaunch(Integer.parseInt(p[1]), p.length > 2 ? p[2] : "");
            } else if (line.startsWith("win ")) {
                String[] p = line.trim().split("\\s+", 4);
                int n = Integer.parseInt(p[1]);
                int focus = p.length > 2 ? Integer.parseInt(p[2]) : -1;
                String[] titles = (p.length > 3 && p[3].length() > 0)
                        ? p[3].split("\\s+") : new String[0];
                setTasks(n, focus, titles);
            } else if (line.startsWith("svc ")) {
                svcCount = Integer.parseInt(line.substring(4).trim());
                svcBuf = new StringBuilder();
            } else if (line.startsWith("svcitem ")) {
                String[] p = line.trim().split("\\s+");
                if (svcBuf != null && p.length >= 3)
                    svcBuf.append("  ").append(p[1]).append(" · pid ").append(p[2]).append("\n");
            } else if (line.startsWith("svcend")) {
                showSys();
            } else if (line.startsWith("prop ")) {
                propCount = Integer.parseInt(line.substring(5).trim());
                propBuf = new StringBuilder();
            } else if (line.startsWith("propitem ")) {
                String[] p = line.trim().split("\\s+", 3);
                if (propBuf != null && p.length >= 2)
                    propBuf.append("  ").append(p[1]).append(" = ")
                            .append(p.length > 2 ? p[2] : "").append("\n");
            } else if (line.startsWith("propend")) {
                showSys();
            } else if (line.startsWith("btxn ")) {
                onBinderTxn(line.substring(5).trim());
            } else {
                say("  ctl: " + line);
            }
        }
        conn = null;
        toGuest = null;
        streaming = false;
        say("  ctl: 连接关闭");
    }

    /**
     * The app creates the buffers and hands the fds to the guest with
     * SCM_RIGHTS (LocalSocket.setFileDescriptorsForSend). The guest maps the
     * same inode, paints into it and tells us "frame &lt;slot&gt;". Android refuses
     * /proc/&lt;pid&gt;/fd for another uid, so this direction is the one that works
     * without native code on the app side.
     */
    private void openSlots() throws Exception {
        slotCount = 2;
        slotMap = new MappedByteBuffer[slotCount];
        slotInts = new IntBuffer[slotCount];
        slotPfd = new android.os.ParcelFileDescriptor[slotCount];
        int size = fbW * fbH * 4;
        for (int i = 0; i < slotCount; i++) {
            File f = new File(getFilesDir(), "frames" + i + ".bin");
            RandomAccessFile raf = new RandomAccessFile(f, "rw");
            raf.setLength(size);
            FileChannel ch = raf.getChannel();
            MappedByteBuffer m = ch.map(FileChannel.MapMode.READ_WRITE, 0, size);
            m.order(ByteOrder.nativeOrder());
            slotMap[i] = m;
            ByteBuffer base = m;
            ByteBuffer dup = base.duplicate();
            dup.order(ByteOrder.nativeOrder());
            slotInts[i] = dup.asIntBuffer();
            /* stay open: Android attaches the queued fds to the *next* write,
             * so closing here would send a dead fd with the following message */
            slotPfd[i] = android.os.ParcelFileDescriptor.open(
                    f, android.os.ParcelFileDescriptor.MODE_READ_WRITE);
        }
        say("  ctl: 建好 " + slotCount + " 个缓冲，每个 " + size + " B");
    }

    private void sendFd(int slot) throws Exception {
        conn.setFileDescriptorsForSend(new java.io.FileDescriptor[]{
                slotPfd[slot].getFileDescriptor()});
        send("fbuf " + slot);
    }

    private void clearPendingFds() {
        try {
            conn.setFileDescriptorsForSend(new java.io.FileDescriptor[0]);
        } catch (Throwable ignored) {
        }
    }

    private synchronized void send(String s) {
        OutputStream o = toGuest;
        if (o == null) return;
        try {
            o.write((s + "\n").getBytes("UTF-8"));
        } catch (Throwable t) {
            say("  !! 发送失败: " + t);
        }
    }

    private void blit(int slot) {
        try {
            if (slotInts == null || slot >= slotInts.length) return;
            IntBuffer ib = slotInts[slot];
            if (ib == null) return;
            ((Buffer) ib).position(0);
            ib.get(screen.px);
            frames++;
            if (frames == 1) {
                say("  ctl: 第一帧（slot " + slot + "）");
                say("  PASS 已连接 guest 画面（socket + memfd）");
            }
            ui.post(new Runnable() {
                public void run() {
                    screen.blit();
                }
            });
        } catch (Throwable t) {
            say("  !! blit 失败: " + t);
        }
    }

    private void shutdown() {
        streaming = false;
        shellRun = false;
        closeQuietly(shSock);
        shSock = null;
        shIn = null;
        shUp = false;
        if (screenProc != null) {
            screenProc.destroy();
            screenProc = null;
        }
        closeQuietly(conn);
        conn = null;
        toGuest = null;
        slotMap = null;
        slotInts = null;
        if (slotPfd != null) {
            for (int i = 0; i < slotPfd.length; i++) {
                if (slotPfd[i] != null) {
                    try {
                        slotPfd[i].close();
                    } catch (Throwable ignored) {
                    }
                }
            }
            slotPfd = null;
        }
    }

    private static void closeQuietly(Object o) {
        try {
            if (o instanceof LocalSocket) ((LocalSocket) o).close();
            else if (o instanceof LocalServerSocket) ((LocalServerSocket) o).close();
        } catch (Throwable ignored) {
        }
    }

    // ------------------------------------------------------------ input path

    /** Forward the tap; the guest answers with the tile index it hit. */
    private void onGuestTap(int gx, int gy) {
        if (toGuest == null) {
            say("tap (" + gx + "," + gy + ") — 容器未启动");
            return;
        }
        touchSeq++;
        send("tap " + gx + " " + gy + " " + touchSeq);
    }

    private void onLaunch(final int idx, final String what) {
        if (idx < 0 || idx >= APPLETS.length) {
            say("tap — guest 说没命中图标");
            return;
        }
        focus(idx);
        addRecent(idx);
        if (what.startsWith("win")) {
            say("tap -> 图标 " + idx + " · 窗口应用 " + join(APPLETS[idx])
                    + "（guest 进程，自己的 surface）");
        } else {
            say("tap -> 图标 " + idx + " · " + join(APPLETS[idx]) + "（guest toybox 进程）");
        }
    }

    /** The guest's window list, as the window server reports it. */
    private void setTasks(final int n, final int focus, final String[] titles) {
        ui.post(new Runnable() {
            public void run() {
                String top = (focus >= 0 && focus < titles.length) ? titles[focus] : "-";
                if (n <= 0) status.setText("容器 · 桌面");
                else status.setText("窗口 " + n + " · " + top);
                if (tasks == null) return;
                tasks.removeAllViews();
                for (int i = 0; i < n && i < titles.length && i < 4; i++) {
                    Button chip = new Button(MainActivity.this);
                    chip.setText(titles[i]);
                    chip.setTextSize(10);
                    chip.setAlpha(i == focus ? 1f : 0.55f);
                    chip.setTag(Integer.valueOf(i));
                    chip.setOnClickListener(new View.OnClickListener() {
                        public void onClick(View v) {
                            send("task " + ((Integer) v.getTag()).intValue());
                        }
                    });
                    tasks.addView(chip);
                }
            }
        });
    }

    /**
     * R8, the arbitrary-parcel half: the guest picks a service, a transaction
     * code and the parcel bytes; this process runs that transaction on its own
     * binder connection (the guest's own attempt gets BR_DEAD_REPLY) and hands
     * the reply back byte for byte.
     */
    private void onBinderTxn(String rest) {
        String[] p = rest.split(" ", 3);
        if (p.length < 2) return;
        final String target = p[0];
        final int code;
        try {
            code = Integer.parseInt(p[1].trim());
        } catch (Throwable t) {
            return;
        }
        final byte[] in = p.length > 2 ? BinderBridge.unhex(p[2].trim()) : new byte[0];
        new Thread(new Runnable() {
            public void run() {
                if (!BinderBridge.load()) {
                    send("btxr -8");
                    return;
                }
                int h = 0;
                if (!"sm".equals(target)) {
                    h = BinderBridge.rawService(target);
                    if (h < 0) {
                        say("btxn: 服务 " + target + " 拿不到句柄 (" + h + ")");
                        send("btxr -9");
                        return;
                    }
                }
                byte[] out = new byte[3072];
                int n = BinderBridge.rawTxn(h, code, in, out);
                if (n < 0) {
                    say("btxn " + target + " #" + code + " -> 错误 " + n);
                    send("btxr " + n);
                } else {
                    say("btxn " + target + " #" + code + " -> " + n + " B");
                    send("btxr " + n + (n > 0 ? " " + BinderBridge.hex(out, n) : ""));
                }
            }
        }).start();
    }

    private void focus(int idx) {
        focusTile = idx;
        send("focus " + idx);
    }

    private void addRecent(final int idx) {
        ui.post(new Runnable() {
            public void run() {
                addRecentOnUi(idx);
            }
        });
    }

    private void addRecentOnUi(int idx) {
        for (int i = 0; i < recents.getChildCount(); i++) {
            View v = recents.getChildAt(i);
            if (v.getTag() instanceof Integer && ((Integer) v.getTag()).intValue() == idx) {
                recents.removeViewAt(i);
                break;
            }
        }
        if (recentsEmpty.getParent() != null) recents.removeView(recentsEmpty);

        final int tile = idx;
        Button chip = new Button(this);
        chip.setText(LABELS[idx]);
        chip.setTextSize(10);
        chip.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                focus(tile);
                say("最近 -> " + join(APPLETS[tile]));
                new Thread(new Runnable() {
                    public void run() {
                        runToybox(APPLETS[tile]);
                    }
                }).start();
            }
        });
        chip.setTag(Integer.valueOf(idx));
        recents.addView(chip, 0);
        while (recents.getChildCount() > 6) recents.removeViewAt(recents.getChildCount() - 1);
    }

    // ------------------------------------------------------------- guest exec

    private File chooseLoader() throws Exception {
        File fromLib = new File(getApplicationInfo().nativeLibraryDir, "libmini_loader.so");
        File fromZip = new File(guestDir, "mini_loader");
        File copy = new File(getFilesDir(), "bin/mini_loader");
        File[] order = new File[]{fromLib, fromZip, copy};
        for (int i = 0; i < order.length; i++) {
            File f = order[i];
            if (!f.isFile()) continue;
            if (!f.canExecute()) f.setExecutable(true, false);
            if (f.canExecute()) return f;
        }
        return null;
    }

    private void runGuestCommand(String line) {
        if (loader == null || guestDir == null) {
            say("先点「启动容器」");
            return;
        }
        runToybox(line.trim().split("\\s+"));
    }

    private int runToybox(String[] args) {
        try {
            List<String> cmd = new ArrayList<String>();
            cmd.add(loader.getAbsolutePath());
            cmd.add("--interp");
            cmd.add(new File(guestDir, "system/bin/linker64").getAbsolutePath());
            cmd.add(new File(guestDir, "system/bin/toybox").getAbsolutePath());
            for (int i = 0; i < args.length; i++) cmd.add(args[i]);

            say("$ toybox " + join(args));
            ProcessBuilder pb = new ProcessBuilder(cmd);
            pb.environment().put("LD_LIBRARY_PATH",
                    new File(guestDir, "system/lib64").getAbsolutePath());
            pb.environment().put("PATH",
                    new File(guestDir, "system/bin").getAbsolutePath() + ":/system/bin");
            pb.environment().put("TMPDIR", new File(guestDir, "tmp").getAbsolutePath());
            pb.redirectErrorStream(true);

            Process p = pb.start();
            BufferedReader r = new BufferedReader(new InputStreamReader(p.getInputStream()));
            String l;
            int n = 0, shown = 0;
            while ((l = r.readLine()) != null) {
                if (shown++ < 40) say("  " + l);
                n++;
            }
            if (n > 40) say("  …（共 " + n + " 行，其余略）");
            int rc = p.waitFor();
            say("  -> exit=" + rc + " (" + n + " lines)");
            return rc;
        } catch (Throwable t) {
            say("  !! " + t);
            return -1;
        }
    }

    // ------------------------------------------------------------------ views

    /** Notification from the screen view: a tap in guest pixel coordinates. */
    interface TapListener {
        void onTap(int gx, int gy);

        void onDrag(int phase, int gx, int gy);
    }

    /** Shows the guest's framebuffer; owns no geometry decisions. */
    private final class FrameView extends View {
        Bitmap bmp;
        int[] px;
        private final Paint paint = new Paint(Paint.FILTER_BITMAP_FLAG);
        private final RectF dst = new RectF();
        private TapListener listener;

        FrameView(Context c) {
            super(c);
            setBackgroundColor(0xFF05070A);
            alloc();
        }

        void alloc() {
            bmp = Bitmap.createBitmap(fbW, fbH, Bitmap.Config.ARGB_8888);
            px = new int[fbW * fbH];
        }

        void blit() {
            bmp.setPixels(px, 0, fbW, 0, 0, fbW, fbH);
            invalidate();
        }

        void setTapListener(TapListener l) {
            listener = l;
        }

        /**
         * The guest pixel -> *screen* transform, in the log, so an automated test
         * can tap a specific guest pixel instead of guessing from the device size.
         * Posted, because getLocationOnScreen is only meaningful after layout.
         */
        @Override
        protected void onSizeChanged(int w, int h, int ow, int oh) {
            super.onSizeChanged(w, h, ow, oh);
            post(new Runnable() {
                public void run() {
                    reportGeom();
                }
            });
        }

        void reportGeom() {
            float s = scale();
            if (s <= 0 || getWidth() <= 0 || getHeight() <= 0) return;
            int[] loc = new int[2];
            getLocationOnScreen(loc);
            int left = loc[0] + (int) ((getWidth() - fbW * s) / 2f);
            int top = loc[1] + (int) ((getHeight() - fbH * s) / 2f);
            say("view: s=" + String.format(java.util.Locale.US, "%.3f", s)
                    + " l=" + left + " t=" + top);
        }

        private float scale() {
            return Math.min(getWidth() / (float) fbW, getHeight() / (float) fbH);
        }

        @Override
        protected void onDraw(Canvas c) {
            if (bmp == null || bmp.getWidth() != fbW || bmp.getHeight() != fbH) return;
            float sw = getWidth(), sh = getHeight();
            if (sw <= 0 || sh <= 0) return;
            float s = scale();
            float w = fbW * s, h = fbH * s;
            dst.set((sw - w) / 2f, (sh - h) / 2f, (sw + w) / 2f, (sh + h) / 2f);
            c.drawBitmap(bmp, null, dst, paint);
        }

        private float downX, downY;
        private boolean moved;

        private int guestX(MotionEvent e) {
            float s = scale();
            return s <= 0 ? -1 : (int) ((e.getX() - (getWidth() - fbW * s) / 2f) / s);
        }

        private int guestY(MotionEvent e) {
            float s = scale();
            return s <= 0 ? -1 : (int) ((e.getY() - (getHeight() - fbH * s) / 2f) / s);
        }

        @Override
        public boolean onTouchEvent(MotionEvent e) {
            if (listener == null) return super.onTouchEvent(e);
            int gx = guestX(e), gy = guestY(e);
            if (gx < 0 || gx >= fbW || gy < 0 || gy >= fbH) return super.onTouchEvent(e);
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    downX = e.getX();
                    downY = e.getY();
                    moved = false;
                    listener.onDrag(0, gx, gy);
                    return true;
                case MotionEvent.ACTION_MOVE: {
                    float slop = 8 * getResources().getDisplayMetrics().density;
                    if (!moved
                            && Math.hypot(e.getX() - downX, e.getY() - downY) > slop)
                        moved = true;
                    if (moved) listener.onDrag(1, gx, gy);
                    return true;
                }
                case MotionEvent.ACTION_UP:
                    listener.onDrag(2, gx, gy);
                    if (!moved) listener.onTap(gx, gy);
                    return true;
                case MotionEvent.ACTION_CANCEL:
                    listener.onDrag(2, gx, gy);
                    return true;
                default:
                    return true;
            }
        }
    }

    // ---------------------------------------------------------------- helpers

    private static String join(String[] a) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < a.length; i++) {
            if (i > 0) sb.append(' ');
            sb.append(a[i]);
        }
        return sb.toString();
    }

    private void copyAsset(String name, File dst) throws Exception {
        InputStream in = getAssets().open(name);
        try {
            OutputStream out = new FileOutputStream(dst);
            try {
                byte[] buf = new byte[65536];
                int n;
                while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
            } finally {
                out.close();
            }
        } finally {
            in.close();
        }
    }

    private static void writeLabels(File f, String[] labels) throws Exception {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < labels.length; i++) sb.append(labels[i]).append('\n');
        OutputStream o = new FileOutputStream(f);
        try {
            o.write(sb.toString().getBytes("UTF-8"));
        } finally {
            o.close();
        }
    }

    /**
     * What the guest launches per tile, one line per tile: a newline-separated
     * argv for the guest's toybox. Tiles 0..2 open window apps instead, so their
     * lines stay empty. The guest, not this process, does the forking.
     */
    private static void writeApplets(File f) throws Exception {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < APPLETS.length; i++) {
            if (i < 3) {
                sb.append('\n');
                continue;
            }
            for (int k = 0; k < APPLETS[i].length; k++) {
                if (k > 0) sb.append(' ');
                sb.append(APPLETS[i][k]);
            }
            sb.append('\n');
        }
        OutputStream o = new FileOutputStream(f);
        try {
            o.write(sb.toString().getBytes("UTF-8"));
        } finally {
            o.close();
        }
    }

    /** The guest's /init.rc: properties first, then the service table. */
    private static void writeInitRc(File f) throws Exception {
        String rc = "setprop ro.sixiang.version 2\n"
                + "setprop ro.sixiang.density " + "100" + "\n"
                + "service wms sx wms\n"
                + "service sm sx sm\n"
                + "service sh sx sh\n";
        OutputStream o = new FileOutputStream(f);
        try {
            o.write(rc.getBytes("UTF-8"));
        } finally {
            o.close();
        }
    }

    private static void unzip(InputStream in, File target) throws Exception {
        ZipInputStream z = new ZipInputStream(in);
        byte[] buf = new byte[65536];
        try {
            ZipEntry e;
            while ((e = z.getNextEntry()) != null) {
                String name = e.getName();
                File f = new File(target, name);
                if (e.isDirectory()) {
                    //noinspection ResultOfMethodCallIgnored
                    f.mkdirs();
                    continue;
                }
                File parent = f.getParentFile();
                if (parent != null) {
                    //noinspection ResultOfMethodCallIgnored
                    parent.mkdirs();
                }
                OutputStream o = new FileOutputStream(f);
                try {
                    int n;
                    while ((n = z.read(buf)) > 0) o.write(buf, 0, n);
                } finally {
                    o.close();
                }
                if (name.indexOf("/bin/") >= 0 || name.indexOf("mini_loader") >= 0) {
                    //noinspection ResultOfMethodCallIgnored
                    f.setExecutable(true, false);
                }
            }
        } finally {
            z.close();
        }
    }
}