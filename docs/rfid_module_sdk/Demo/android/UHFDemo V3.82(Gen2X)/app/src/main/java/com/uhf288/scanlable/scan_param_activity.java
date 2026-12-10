package com.uhf288.scanlable;

import android.app.Activity;
import android.os.Bundle;
import android.view.View;
import android.widget.Button;
import android.widget.Spinner;
import android.widget.Toast;

public class scan_param_activity extends Activity implements View.OnClickListener {

    Button btGet;
    Button btSet;
    Spinner spCode;
    Spinner spCR;
    Spinner spProtect;
    Spinner spID;
    Spinner spCopy;
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_scan_paran);
        btGet = (Button) findViewById(R.id.btGetParam);
        btSet = (Button) findViewById(R.id.btSetParam);
        btGet.setOnClickListener(this);
        btSet.setOnClickListener(this);
        spCode = (Spinner) findViewById(R.id.code_spinner);
        spCR = (Spinner) findViewById(R.id.cr_spinner);
        spProtect = (Spinner) findViewById(R.id.protect_spinner);
        spID = (Spinner) findViewById(R.id.id_spinner);
        spCopy = (Spinner) findViewById(R.id.copy_spinner);
        GetScanParam();
    }

    void GetScanParam()
    {
        new Thread(new Runnable() {
            @Override
            public void run() {
                // 后台操作...
                byte cfgNo = 25;
                byte[] cfgData = new byte[256];
                int[] len = new int[1];
                int fCmdRet = Reader.rrlib.GetCfgParameter(cfgNo,cfgData,len);
                if (fCmdRet == 0)
                {
                    // 更新 UI
                    runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            if(len[0]==6)
                            {
                                spCode.setSelection(cfgData[1],true);
                                spCR.setSelection(cfgData[2],true);
                                spProtect.setSelection(cfgData[3],true);
                                spID.setSelection(cfgData[4],true);
                                spCopy.setSelection(cfgData[5],true);
                                Toast.makeText(getApplicationContext(),getString(R.string.get_success),Toast.LENGTH_SHORT).show();
                            }
                            else
                            {
                                Toast.makeText(getApplicationContext(),getString(R.string.get_failed),Toast.LENGTH_SHORT).show();
                            }
                        }
                    });

                }
                else
                {
                    // 更新 UI
                    runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            Toast.makeText(getApplicationContext(),getString(R.string.get_failed),Toast.LENGTH_SHORT).show();
                        }
                    });
                }

            }
        }).start();
    }
    @Override
    public void onClick(View v) {
        if(v==btGet)
        {
            GetScanParam();
        }
        else if(v==btSet)
        {
            byte code = (byte)spCode.getSelectedItemPosition();
            byte CR = (byte)spCR.getSelectedItemPosition();
            byte protect = (byte)spProtect.getSelectedItemPosition();
            byte id = (byte)spID.getSelectedItemPosition();
            byte copyto = (byte)spCopy.getSelectedItemPosition();
            new Thread(new Runnable() {
                @Override
                public void run() {
                    byte cfgNo = 25;
                    byte[] cfgData = new byte[256];
                    int len = 6;
                    cfgData[0]=0x0F;
                    cfgData[1]=code;
                    cfgData[2]=CR;
                    cfgData[3]=protect;
                    cfgData[4]=id;
                    cfgData[5]=copyto;
                    int fCmdRet = Reader.rrlib.SetCfgParameter((byte)0,cfgNo,cfgData,len);
                    if (fCmdRet != 0)
                    {
                        // 更新 UI
                        runOnUiThread(new Runnable() {
                            @Override
                            public void run() {
                                Toast.makeText(getApplicationContext(),getString(R.string.set_failed),Toast.LENGTH_SHORT).show();
                            }
                        });
                    }
                    else
                    {
                        // 更新 UI
                        runOnUiThread(new Runnable() {
                            @Override
                            public void run() {
                                Toast.makeText(getApplicationContext(),getString(R.string.set_success),Toast.LENGTH_SHORT).show();
                            }
                        });
                    }
                }
            }).start();
        }
    }
}