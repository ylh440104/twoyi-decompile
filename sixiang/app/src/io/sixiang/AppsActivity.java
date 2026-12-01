package io.sixiang;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.util.Log;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.util.List;

/** The container's app manager: list, run, delete and install APKs. */
public class AppsActivity extends Activity {

    private static final int REQ_APK = 2001;
    private LinearLayout list;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(0xFF0A0E12);
        int pad = (int) (12 * getResources().getDisplayMetrics().density);
        root.setPadding(pad, pad, pad, pad);

        LinearLayout head = new LinearLayout(this);
        head.setGravity(Gravity.CENTER_VERTICAL);
        TextView title = new TextView(this);
        title.setText("容器应用");
        title.setTextSize(18);
        title.setTextColor(0xFF7FD1FF);
        head.addView(title, new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        Button back = new Button(this);
        back.setText("← 容器");
        back.setTextSize(10);
        back.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { finish(); }
        });
        head.addView(back);
        root.addView(head);

        list = new LinearLayout(this);
        list.setOrientation(LinearLayout.VERTICAL);
        ScrollView sv = new ScrollView(this);
        sv.addView(list);
        root.addView(sv, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));

        Button install = new Button(this);
        install.setText("安装 APK…");
        install.setTextSize(11);
        install.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) { pickApk(); }
        });
        root.addView(install);

        setContentView(root);
        String installPath = getIntent().getStringExtra("sixiang.install");
        if (installPath != null) {
            try {
                GuestApps.App a = GuestApps.installPath(this, installPath);
                Log.i("SiXiang", "已安装容器应用: " + a.label);
            } catch (Throwable t) {
                Log.e("SiXiang", "安装失败", t);
            }
        }
        refresh();
    }

    private void refresh() {
        list.removeAllViews();
        List<GuestApps.App> apps = GuestApps.scan(this);
        Log.i("SiXiang", "应用列表: " + apps.size() + " 个");
        int pad = (int) (6 * getResources().getDisplayMetrics().density);
        if (apps.isEmpty()) {
            TextView empty = new TextView(this);
            empty.setText("还没有安装容器应用");
            empty.setTextSize(11);
            empty.setTextColor(0xFF8A9AA6);
            list.addView(empty);
            return;
        }
        for (final GuestApps.App a : apps) {
            LinearLayout row = new LinearLayout(this);
            row.setOrientation(LinearLayout.HORIZONTAL);
            row.setGravity(Gravity.CENTER_VERTICAL);
            row.setPadding(0, pad, 0, pad);

            TextView tv = new TextView(this);
            tv.setText(a.label + "\n" + a.pkg + "\n" + a.file.getName());
            tv.setTextSize(11);
            tv.setTextColor(0xFFC8F0D0);
            row.addView(tv, new LinearLayout.LayoutParams(0,
                    ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

            Button run = new Button(this);
            run.setText("运行");
            run.setTextSize(10);
            run.setOnClickListener(new View.OnClickListener() {
                public void onClick(View v) {
                    Intent i = new Intent(AppsActivity.this, MainActivity.class);
                    i.putExtra("sixiang.apk", a.file.getAbsolutePath());
                    if (a.activity != null) i.putExtra("sixiang.activity", a.activity);
                    startActivity(i);
                    finish();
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
                    refresh();
                }
            });
            row.addView(del);
            list.addView(row);
        }
    }

    private void pickApk() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("application/vnd.android.package-archive");
        try {
            startActivityForResult(i, REQ_APK);
        } catch (Throwable t) {
            Log.w("SiXiang", "picker", t);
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
            Log.i("SiXiang", "已安装容器应用: " + a.label);
            refresh();
        } catch (Throwable t) {
            new AlertDialog.Builder(this)
                    .setTitle("安装失败")
                    .setMessage(String.valueOf(t))
                    .setPositiveButton("关闭", null)
                    .show();
        }
    }
}