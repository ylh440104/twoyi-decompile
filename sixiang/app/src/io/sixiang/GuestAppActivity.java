package io.sixiang;

import android.app.Activity;
import android.content.Intent;
import android.graphics.Color;
import android.os.Bundle;
import android.util.Log;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

/**
 * Hosts a guest APK Activity stack inside one real SiXiang Activity.
 *
 * The loading itself lives in GuestAppRuntime: both this screen and the
 * embedded container in MainActivity use the same Resources, PackageManager,
 * native library path and Activity stack, so startActivity/back behave the
 * same in both places.
 */
public class GuestAppActivity extends Activity {

    private static final String TAG = "SiXiang";

    private GuestAppRuntime runtime;
    private FrameLayout container;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Intent it = getIntent();
        String apkPath = it.getStringExtra("apk");
        String activityName = it.getStringExtra("activity");
        Log.i(TAG, "GuestAppActivity onCreate apk=" + apkPath + " activity=" + activityName);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(0xFF0A0E12);

        LinearLayout bar = new LinearLayout(this);
        bar.setOrientation(LinearLayout.HORIZONTAL);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        bar.setBackgroundColor(0xFF101820);
        float d = getResources().getDisplayMetrics().density;
        int pad = (int) (8 * d);
        bar.setPadding(pad, 0, pad, 0);

        TextView title = new TextView(this);
        title.setText("SiXiang · 容器");
        title.setTextColor(0xFF7FD1FF);
        title.setTextSize(11);
        bar.addView(title, new LinearLayout.LayoutParams(0,
                ViewGroup.LayoutParams.WRAP_CONTENT, 1f));

        Button back = new Button(this);
        back.setText("← 容器");
        back.setTextSize(10);
        back.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                if (runtime != null) runtime.back();
                else finish();
            }
        });
        bar.addView(back);
        root.addView(bar, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        container = new FrameLayout(this);
        container.setBackgroundColor(0xFF0A0E12);
        root.addView(container, new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));
        setContentView(root);

        try {
            runtime = GuestAppRuntime.start(this, container, apkPath, activityName,
                    new Runnable() {
                        public void run() {
                            finish();
                        }
                    }, null);
        } catch (Throwable t) {
            Log.e(TAG, "launch failed", t);
            TextView tv = new TextView(this);
            tv.setText("guest app 启动失败: " + t);
            tv.setTextSize(12);
            tv.setTextColor(Color.rgb(255, 128, 128));
            tv.setPadding(16, 60, 16, 16);
            container.addView(tv);
        }
    }

    @Override
    public void onBackPressed() {
        if (runtime != null && runtime.back()) return;
        super.onBackPressed();
    }

    @Override
    protected void onDestroy() {
        if (runtime != null) {
            runtime.destroy();
            runtime = null;
        }
        super.onDestroy();
    }
}