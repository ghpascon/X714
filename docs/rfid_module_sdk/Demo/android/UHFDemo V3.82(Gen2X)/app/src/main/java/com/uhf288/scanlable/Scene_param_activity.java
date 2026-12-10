package com.uhf288.scanlable;

import android.app.Activity;
import android.os.Bundle;
import android.view.View;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.EditText;
import android.widget.RadioButton;
import android.widget.Spinner;
import android.widget.Toast;

import com.rfid.trans.ReaderParameter;

public class Scene_param_activity extends Activity implements View.OnClickListener {

    String[] strprofile =  new String[]{ "1:  PR_ASK, pie: 2.0, tari_us: 7.5, lf_khz: 640, M: 2",
            "3:  PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 320, M: 2",
            "5:  PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 320, M: 4",
            "7:  PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 250, M: 4",
            "11: PR_ASK, pie: 2.0, tari_us: 7.5, lf_khz: 640, M: 1",
            "12: PR_ASK, pie: 2.0, tari_us: 15.0,lf_khz: 320, M: 2",
            "13: PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 160, M: 8",
            "15: PR_ASK, pie: 2.0, tari_us: 7.5, lf_khz: 640, M: 4",
            "102:PR_ASK, pie: 2.0, tari_us: 7.5, lf_khz: 640, M: 1",
            "103:DSB,    pie: 1.5, tari_us: 6.25,lf_khz: 640, M: 1",
            "104:DSB,    pie: 1.5, tari_us: 6.25,lf_khz: 320, M: 1",
            "120:DSB,    pie: 1.5, tari_us: 6.25,lf_khz: 640, M: 2",
            "123:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 320, M: 2",
            "124:PR_ASK, pie: 2.0, tari_us: 7.5, lf_khz: 640, M: 2",
            "125:PR_ASK, pie: 2.0, tari_us: 15.0,lf_khz: 320, M: 2",
            "126:PR_ASK, pie: 1.5, tari_us: 12.5,lf_khz: 320, M: 2",
            "141:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 320, M: 4",
            "146:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 250, M: 4",
            "147:PR_ASK, pie: 2.0, tari_us: 7.5, lf_khz: 640, M: 4",
            "148:PR_ASK, pie: 1.5, tari_us: 7.5, lf_khz: 640, M: 4",
            "185:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 160, M: 8",
            "202:PR_ASK, pie: 2.0, tari_us: 15.0,lf_khz: 426, M: 1",
            "203:PR_ASK, pie: 1.5, tari_us: 12.5,lf_khz: 426, M: 1",
            "205:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 50,  M: 1",
            "222:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 320, M: 2",
            "223:PR_ASK, pie: 2.0, tari_us: 15.0,lf_khz: 320, M: 2",
            "224:PR_ASK, pie: 1.5, tari_us: 12.5,lf_khz: 320, M: 2",
            "225:PR_ASK, pie: 2.0, tari_us: 15.0,lf_khz: 426, M: 2",
            "226:PR_ASK, pie: 1.5, tari_us: 12.5,lf_khz: 426, M: 2",
            "241:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 320, M: 4",
            "244:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 250, M: 4",
            "285:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 160, M: 8",
            "302:PR_ASK, pie: 2.0, tari_us: 7.5, lf_khz: 640, M: 1",
            "323:PR_ASK, pie: 2.0, tari_us: 7.5, lf_khz: 640, M: 2",
            "324:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 320, M: 2",
            "325:PR_ASK, pie: 2.0, tari_us: 15.0,lf_khz: 320, M: 2",
            "326:PR_ASK, pie: 1.5, tari_us: 12.5,lf_khz: 320, M: 2",
            "342:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 320, M: 4",
            "343:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 250, M: 4",
            "344:PR_ASK, pie: 2.0, tari_us: 7.5 ,lf_khz: 640, M: 4",
            "345:PR_ASK, pie: 1.5, tari_us: 7.5 ,lf_khz: 640, M: 4",
            "382:PR_ASK, pie: 2.0, tari_us: 20.0,lf_khz: 160, M: 8",
            "4123:PR_ASK,pie: 2.0, tari_us: 20.0,lf_khz: 320, PSK2",
            "4124:PR_ASK,pie: 2.0, tari_us: 7.5, lf_khz: 640, BPSK2",
            "4141:PR_ASK,pie: 2.0, tari_us: 20.0,lf_khz: 320, BPSK4",
            "4146:PR_ASK,pie: 2.0, tari_us: 20.0,lf_khz: 250, BPSK4",
            "4148:PR_ASK,pie: 1.5, tari_us: 7.5, lf_khz: 640, BPSK4",
            "4185:PR_ASK,pie: 2.0, tari_us: 20.0,lf_khz: 160, BPSK8",
    };
    Button btSetQS,btGetQS;
    Button btSetMask,btGetMask;
    Button btSetProfile,btGetProfile;
    Spinner q_sp;
    Spinner session_sp;
    Spinner pro1_sp;
    Spinner pro2_sp;
    Spinner pro3_sp;
    RadioButton rb_EPC,rb_TID,rb_User;
    EditText txt_MaskAddr,txt_MaskLen,txt_MaskData;
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_scene_param);

        btSetQS = (Button)findViewById(R.id.btSetQS);
        btGetQS = (Button)findViewById(R.id.btGetQS);
        btSetMask = (Button)findViewById(R.id.btSetParam);
        btGetMask = (Button)findViewById(R.id.btGetParam);
        btSetProfile = (Button)findViewById(R.id.btSetCust);
        btGetProfile = (Button)findViewById(R.id.btGetCust);
        btSetQS.setOnClickListener(this);
        btGetQS.setOnClickListener(this);
        btSetMask.setOnClickListener(this);
        btGetMask.setOnClickListener(this);
        btSetProfile.setOnClickListener(this);
        btGetProfile.setOnClickListener(this);
        q_sp =(Spinner)findViewById(R.id.q_spinner);
        session_sp =(Spinner)findViewById(R.id.s_spinner);

        txt_MaskAddr = (EditText)findViewById(R.id.et_mask_address);
        txt_MaskLen = (EditText)findViewById(R.id.et_mask_length);
        txt_MaskData = (EditText)findViewById(R.id.et_mask_data);

        rb_EPC =  (RadioButton) findViewById(R.id.rb_epc);
        rb_TID =  (RadioButton) findViewById(R.id.rb_tid);
        rb_User =  (RadioButton) findViewById(R.id.rb_user);

        pro1_sp =(Spinner)findViewById(R.id.pro1_spinner);
        pro2_sp =(Spinner)findViewById(R.id.pro2_spinner);
        pro3_sp =(Spinner)findViewById(R.id.pro3_spinner);
        ArrayAdapter<String> spada_pro = new ArrayAdapter<String>(Scene_param_activity.this,
                android.R.layout.simple_spinner_item, strprofile);
        spada_pro.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        pro1_sp.setAdapter(spada_pro);
        pro1_sp.setSelection(0,false);
        pro2_sp.setAdapter(spada_pro);
        pro2_sp.setSelection(2,false);
        pro3_sp.setAdapter(spada_pro);
        pro3_sp.setSelection(6,false);
    }

    void GetQS()
    {
        new Thread(new Runnable() {
            @Override
            public void run() {
                // 后台操作...
                byte cfgNo = 9;
                byte[] cfgData = new byte[256];
                int[] len = new int[1];
                int fCmdRet = Reader.rrlib.GetCfgParameter(cfgNo,cfgData,len);
                if (fCmdRet == 0)
                {
                    // 更新 UI
                    runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            if(len[0]==2)
                            {
                               q_sp.setSelection(cfgData[0],true);
                               int session = cfgData[1]&0xFF;
                               if(session<4)
                                   session_sp.setSelection(session,true);
                               else if(session==254)
                                   session_sp.setSelection(4,true);
                               else if(session==253)
                                   session_sp.setSelection(5,true);
                               else if(session==128)
                                   session_sp.setSelection(6,true);
                               ReaderParameter param = Reader.rrlib.GetInventoryPatameter();
                               param.SceneMode = session;
                               param.QValue = cfgData[0];
                               Reader.rrlib.SetInventoryPatameter(param);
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
    void GetMask()
    {
        new Thread(new Runnable() {
            @Override
            public void run() {
                // 更新 UI
                runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        txt_MaskData.setText("");
                        txt_MaskLen.setText("0");
                        txt_MaskAddr.setText("0");
                    }
                });

                byte cfgNo = 11;
                byte[] cfgData = new byte[256];
                int[] len = new int[1];
                int fCmdRet = Reader.rrlib.GetCfgParameter(cfgNo,cfgData,len);
                if (fCmdRet == 0)
                {
                    // 更新 UI
                    runOnUiThread(new Runnable() {
                        @Override
                        public void run() {
                            if(len[0]>=4)
                            {
                                if(cfgData[0]==1)
                                    rb_EPC.setChecked(true);
                                else if(cfgData[0]==2)
                                    rb_TID.setChecked(true);
                                else if(cfgData[0]==3)
                                    rb_User.setChecked(true);
                                int maskaddr = ((cfgData[1]&255)<<8)|(cfgData[2]&255);
                                int masklen = cfgData[3]&255;
                                txt_MaskAddr.setText(maskaddr+"");
                                txt_MaskLen.setText(masklen+"");
                                if(masklen>0)
                                {
                                    int bytes = (masklen+7)/8;
                                    byte[]data = new byte[bytes];
                                    System.arraycopy(cfgData,4,data,0,data.length);
                                    String temp = Util.bytesToHexString(data,0,data.length);
                                    txt_MaskData.setText(temp);
                                }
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

    void GetCustomProfile()
    {
        ReaderParameter param = Reader.rrlib.GetInventoryPatameter();
        UpdateProfile(pro1_sp,param.CustomProfile[0]);
        UpdateProfile(pro2_sp,param.CustomProfile[1]);
        UpdateProfile(pro3_sp,param.CustomProfile[2]);
    }

    void UpdateProfile(Spinner spProfile,int ExtProfile)
    {
        if (ExtProfile == 1) spProfile.setSelection(0,true);
        if (ExtProfile == 3) spProfile.setSelection(1,true);
        if (ExtProfile == 5) spProfile.setSelection(2,true);
        if (ExtProfile == 7) spProfile.setSelection(3,true);
        if (ExtProfile == 11) spProfile.setSelection(4,true);
        if (ExtProfile == 12) spProfile.setSelection(5,true);
        if (ExtProfile == 13) spProfile.setSelection(6,true);
        if (ExtProfile == 15) spProfile.setSelection(7,true);
        if (ExtProfile == 102) spProfile.setSelection(8,true);
        if (ExtProfile == 103) spProfile.setSelection(9,true);
        if (ExtProfile == 104) spProfile.setSelection(10,true);
        if (ExtProfile == 120) spProfile.setSelection(11,true);
        if (ExtProfile == 123) spProfile.setSelection(12,true);
        if (ExtProfile == 124) spProfile.setSelection(13,true);
        if (ExtProfile == 125) spProfile.setSelection(14,true);
        if (ExtProfile == 126) spProfile.setSelection(15,true);
        if (ExtProfile == 141) spProfile.setSelection(16,true);
        if (ExtProfile == 146) spProfile.setSelection(17,true);
        if (ExtProfile == 147) spProfile.setSelection(18,true);
        if (ExtProfile == 148) spProfile.setSelection(19,true);
        if (ExtProfile == 185) spProfile.setSelection(20,true);
        if (ExtProfile == 202) spProfile.setSelection(21,true);
        if (ExtProfile == 203) spProfile.setSelection(22,true);
        if (ExtProfile == 205) spProfile.setSelection(23,true);
        if (ExtProfile == 222) spProfile.setSelection(24,true);
        if (ExtProfile == 223) spProfile.setSelection(25,true);
        if (ExtProfile == 224) spProfile.setSelection(26,true);
        if (ExtProfile == 225) spProfile.setSelection(27,true);
        if (ExtProfile == 226) spProfile.setSelection(28,true);
        if (ExtProfile == 241) spProfile.setSelection(29,true);
        if (ExtProfile == 244) spProfile.setSelection(30,true);
        if (ExtProfile == 285) spProfile.setSelection(30,true);
        if (ExtProfile == 302) spProfile.setSelection(32,true);
        if (ExtProfile == 323) spProfile.setSelection(33,true);
        if (ExtProfile == 324) spProfile.setSelection(34,true);
        if (ExtProfile == 325) spProfile.setSelection(35,true);
        if (ExtProfile == 326) spProfile.setSelection(36,true);
        if (ExtProfile == 342) spProfile.setSelection(37,true);
        if (ExtProfile == 343) spProfile.setSelection(38,true);
        if (ExtProfile == 344) spProfile.setSelection(39,true);
        if (ExtProfile == 345) spProfile.setSelection(40,true);
        if (ExtProfile == 382) spProfile.setSelection(41,true);

        if (ExtProfile == 4123) spProfile.setSelection(42,true);
        if (ExtProfile == 4124) spProfile.setSelection(43,true);
        if (ExtProfile == 4141) spProfile.setSelection(44,true);
        if (ExtProfile == 4146) spProfile.setSelection(45,true);
        if (ExtProfile == 4148) spProfile.setSelection(46,true);
        if (ExtProfile == 4185) spProfile.setSelection(47,true);
    }
    @Override
    public void onClick(View v) {
        if(v==btSetQS)
        {
            byte QValue = (byte)q_sp.getSelectedItemPosition();
            byte session = (byte)session_sp.getSelectedItemPosition();
            if(session==4)
                session = (byte)254;
            if(session==5)
                session = (byte)253;
            if(session==6)
                session = (byte)128;
            ReaderParameter param = Reader.rrlib.GetInventoryPatameter();
            param.SceneMode = session;
            param.QValue =QValue;
            Reader.rrlib.SetInventoryPatameter(param);
            byte finalSession = session;
            new Thread(new Runnable() {
                @Override
                public void run() {
                    byte cfgNo = 9;
                    byte[] cfgData = new byte[256];
                    int len = 2;
                    cfgData[0]=QValue;
                    cfgData[1]= finalSession;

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
        else if(v==btGetQS)
        {
            GetQS();
        }
        else if(v==btGetMask)
        {
            GetMask();
        }
        else if(v==btSetMask)
        {
            if(txt_MaskAddr.getText()==null || txt_MaskAddr.getText().toString().length()==0
                    ||txt_MaskLen.getText()==null || txt_MaskAddr.getText().toString().length()==0)return;
            int mask_Addr = (int)Integer.valueOf(txt_MaskAddr.getText().toString(),10);
            int mask_len = (int)Integer.valueOf(txt_MaskLen.getText().toString(),10);
            String mask_data = "";
            if(txt_MaskData.getText()!=null)
            {
                mask_data = txt_MaskData.getText().toString();
            }
            if(mask_data.length()%2!=0 ||mask_data.length()*8<mask_len)
            {
                return;
            }
            byte[]MaskData = Util.hexStringToBytes(mask_data);
            byte MaskMem = 1;
            if(rb_EPC.isChecked())MaskMem=1;
            if(rb_TID.isChecked())MaskMem=2;
            if(rb_User.isChecked())MaskMem=3;


            byte finalMaskMem = MaskMem;
            new Thread(new Runnable() {
                @Override
                public void run() {
                    byte cfgNo = 11;
                    byte[] cfgData = new byte[256];
                    int len = 0;
                    cfgData[len]= finalMaskMem;
                    len++;
                    cfgData[len]= (byte)(mask_Addr>>8);
                    len++;
                    cfgData[len]= (byte)(mask_Addr);
                    len++;
                    cfgData[len]= (byte)(mask_len);
                    len++;
                    int maskbyte = (mask_len+7)/8;
                    if(MaskData!=null && MaskData.length>0)
                        System.arraycopy(MaskData,0,cfgData,len,maskbyte);
                    len+=maskbyte;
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
        else if(v==btSetProfile)
        {
            ReaderParameter param = Reader.rrlib.GetInventoryPatameter();
            String temp = pro1_sp.getSelectedItem().toString();
            String[] file = temp.split(":");
            param.CustomProfile[0] = (int)Integer.valueOf(file[0],10);

            temp = pro2_sp.getSelectedItem().toString();
            file = temp.split(":");
            param.CustomProfile[1] = (int)Integer.valueOf(file[0],10);

            temp = pro3_sp.getSelectedItem().toString();
            file = temp.split(":");
            param.CustomProfile[2] = (int)Integer.valueOf(file[0],10);

            Reader.rrlib.SetInventoryPatameter(param);

        }
        else if(v==btGetProfile)
        {
            GetCustomProfile();
        }
    }
}