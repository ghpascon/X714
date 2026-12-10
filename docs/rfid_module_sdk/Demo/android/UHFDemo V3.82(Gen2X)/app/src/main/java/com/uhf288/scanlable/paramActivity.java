package com.uhf288.scanlable;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;
import android.view.View;
import android.widget.Button;

public class paramActivity extends Activity implements View.OnClickListener {
    Button ansmodeparam;
    Button scemodeparam;
    Button scanparam;
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_param);
        ansmodeparam = (Button)findViewById(R.id.button1);
        scemodeparam = (Button)findViewById(R.id.button2);
        scanparam = (Button)findViewById(R.id.button3);

        ansmodeparam.setOnClickListener(this);
        scemodeparam.setOnClickListener(this);
        scanparam.setOnClickListener(this);
    }

    @Override
    public void onClick(View v) {
        if(v==ansmodeparam)
        {
            Intent intent;
            intent = new Intent().setClass(this, IvtParamActivity.class);
            startActivity(intent);
        }
        else if(v==scemodeparam)
        {
            Intent intent;
            intent = new Intent().setClass(this, Scene_param_activity.class);
            startActivity(intent);
        }
        else if(v==scanparam)
        {
            Intent intent;
            intent = new Intent().setClass(this, scan_param_activity.class);
            startActivity(intent);
        }
    }
}