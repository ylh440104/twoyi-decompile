package io.sixiang.sample;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import android.util.Log;
import android.widget.TextView;

/** Second real guest Activity, opened by MainActivity.startActivity. */
public class SecondActivity extends Activity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Log.i("SiXiang", "GuestSample SECOND OK");
        TextView tv = new TextView(this);
        tv.setText("SECOND ACTIVITY");
        tv.setTextSize(30);
        tv.setTextColor(Color.rgb(20, 120, 60));
        tv.setBackgroundColor(Color.WHITE);
        setContentView(tv);
    }
}