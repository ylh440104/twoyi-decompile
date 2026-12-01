package io.sixiang.sample;

import android.app.Activity;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.os.Bundle;
import android.util.Log;
import android.view.View;
import android.widget.Button;
import android.widget.TextView;

/** A real guest APK: XML resources, a click, and a PackageManager self-check. */
public class MainActivity extends Activity {

    private TextView label;
    private int clicks;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Log.i("GuestSample", "onCreate");
        setContentView(R.layout.main);

        label = (TextView) findViewById(R.id.label);
        Button b = (Button) findViewById(R.id.click);
        b.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                clicks++;
                label.setText("GUEST APP CLICKED " + clicks);
                Log.i("GuestSample", "click " + clicks);
            }
        });

        TextView pmLine = (TextView) findViewById(R.id.pm);
        try {
            PackageManager pm = getPackageManager();
            PackageInfo pi = pm.getPackageInfo(getPackageName(), 0);
            String appLabel = String.valueOf(pm.getApplicationLabel(getApplicationInfo()));
            boolean launch = pm.getLaunchIntentForPackage(getPackageName()) != null;
            boolean listed = false;
            for (PackageInfo x : pm.getInstalledPackages(0)) {
                if (getPackageName().equals(x.packageName)) listed = true;
            }
            String msg = "PM OK " + pi.packageName + " label=" + appLabel
                    + " launch=" + launch + " listed=" + listed;
            pmLine.setText(msg);
            Log.i("SiXiang", "GuestSample " + msg);
        } catch (Throwable t) {
            pmLine.setText("PM FAIL " + t);
            Log.e("SiXiang", "GuestSample PM FAIL", t);
        }

        if (getIntent() != null && getIntent().getBooleanExtra("sixiang.second", false)) {
            Log.i("SiXiang", "GuestSample second extra=true");
            startActivity(new android.content.Intent(this, SecondActivity.class));
            Log.i("SiXiang", "GuestSample startActivity returned");
        }
    }

    @Override
    public void onBackPressed() {
        Log.i("GuestSample", "back");
        super.onBackPressed();
    }
}