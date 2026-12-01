package io.sixiang.sample;

import android.app.Activity;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.os.Bundle;
import android.util.Log;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;

/** The smallest real guest APK: one Activity, no resources, one click. */
public class MainActivity extends Activity {

    private TextView label;
    private int clicks;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Log.i("GuestSample", "onCreate");

        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(40, 60, 40, 40);
        box.setBackgroundColor(Color.WHITE);

        label = new TextView(this);
        label.setText("GUEST APP OK");
        label.setTextSize(28);
        label.setTextColor(Color.rgb(20, 80, 180));
        label.setGravity(Gravity.CENTER);
        box.addView(label);

        Button b = new Button(this);
        b.setText("点我 / CLICK");
        b.setTextSize(18);
        b.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                clicks++;
                label.setText("GUEST APP CLICKED " + clicks);
                Log.i("GuestSample", "click " + clicks);
            }
        });
        box.addView(b);

        View art = new View(this);
        art.setBackgroundColor(Color.rgb(63, 81, 181));
        LinearLayout.LayoutParams alp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, 260);
        alp.topMargin = 30;
        box.addView(art, alp);

        TextView pmLine = new TextView(this);
        pmLine.setTextSize(12);
        pmLine.setTextColor(Color.DKGRAY);
        box.addView(pmLine);
        try {
            PackageManager pm = getPackageManager();
            PackageInfo pi = pm.getPackageInfo(getPackageName(), 0);
            String label = String.valueOf(pm.getApplicationLabel(getApplicationInfo()));
            boolean launch = pm.getLaunchIntentForPackage(getPackageName()) != null;
            boolean listed = false;
            for (PackageInfo x : pm.getInstalledPackages(0)) {
                if (getPackageName().equals(x.packageName)) listed = true;
            }
            String msg = "PM OK " + pi.packageName + " label=" + label
                    + " launch=" + launch + " listed=" + listed;
            pmLine.setText(msg);
            Log.i("SiXiang", "GuestSample " + msg);
        } catch (Throwable t) {
            pmLine.setText("PM FAIL " + t);
            Log.e("SiXiang", "GuestSample PM FAIL", t);
        }

        setContentView(box);
    }

    @Override
    public void onBackPressed() {
        Log.i("GuestSample", "back");
        super.onBackPressed();
    }
}