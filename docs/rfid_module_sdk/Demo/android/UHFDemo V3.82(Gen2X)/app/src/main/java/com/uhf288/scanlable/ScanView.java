package com.uhf288.scanlable;

import com.rfid.trans.ReaderParameter;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.os.Bundle;
import android.os.Handler;
import android.os.Message;
import android.view.View;
import android.view.View.OnClickListener;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.Spinner;
import android.widget.TextView;

public class ScanView extends Activity implements OnClickListener{
	
	private TextView tvVersion;
	private TextView tvResult;
	private Spinner tvpowerdBm;
	private Spinner tvBeep;
	private Spinner tvRepeat;
	private Spinner tvprofile;
	private EditText txtDevAddr;

	private Button btSetAddr;
	private Button btGetAddr;

	private Button btSetprofile;
	private Button btGetprofile;


	private Button btSetFre;
	private Button btGetFre;
	
	private Button btSetPower;
	private Button btGetPower;
	
	private Button btSetAntenna;
	private Button btGetAntenna;
	
	private Button btSetBeep;
	private Button btGetBeep;
	
	private Button btSetRepeat;
	private Button btGetRepeat;

	private Button btSetTagfocus;
	private Button btGetTagfocus;
	private Button btsetDwell;
	private Button btgetDwell;
	
	CheckBox Ant1;
	CheckBox Ant2;
	CheckBox Ant3;
	CheckBox Ant4;
	CheckBox Ant5;
	CheckBox Ant6;
	CheckBox Ant7;
	CheckBox Ant8;
	CheckBox Ant9;
	CheckBox Ant10;
	CheckBox Ant11;
	CheckBox Ant12;
	CheckBox Ant13;
	CheckBox Ant14;
	CheckBox Ant15;
	CheckBox Ant16;

	LinearLayout line1;
	LinearLayout line2;
	LinearLayout line3;
	LinearLayout line4;
	
	private int soundid;
	private int tty_speed = 57600;
	private byte addr = (byte) 0xff; 
	private String[] strBand =new String[7];
    private String[] strmaxFrm =null; 
    private String[] strminFrm =null;
	private String[] strAddCount =null;
	private String[] strDwellTime =null;
	private String[] strInterTime =null;
	private String[] strprofile =null;

	Spinner spBand;
    Spinner spmaxFrm;
	Spinner spminFrm;
	private Spinner spTagfocus;
	private Spinner spDwelltime;
	private Spinner spAddcount;
	private Spinner spInterval;

	Spinner spqvalue;
	Spinner spsession;
	Spinner sptidaddr;
	Spinner sptidlen;
	Spinner sptime;
	Button Setparam;
	Button Getparam;
	private ArrayAdapter<String> spada_Band; 
    private ArrayAdapter<String> spada_maxFrm; 
    private ArrayAdapter<String> spada_minFrm; 
    
    private ArrayAdapter<String> spada_qvalue; 
    private ArrayAdapter<String> spada_session; 
    private ArrayAdapter<String> spada_tidaddr; 
    private ArrayAdapter<String> spada_tidlen;

	private ArrayAdapter<String> spada_tagfocus;
	private ArrayAdapter<String> spada_dwelltime;
	private ArrayAdapter<String> spada_addcount;
	private ArrayAdapter<String> spada_interval;
	private ArrayAdapter<String> spada_profile;

	private static final String TAG = "SacnView";
	private Handler mHandler;
	private static final int MSG_SHOW_RESULT = 1;
	private static final int MSG_SHOW_INFO = 2;
	private static final int MSG_SHOW_REPEAT = 3;
	private static final int MSG_SHOW_TAGFOCUS = 4;
	private static final int MSG_SHOW_DWELLTIME = 5;
	private static final int MSG_SHOW_PROFILE = 6;
	
	byte[]Version=new byte[2];
	byte[]ReaderType=new byte[1];
	byte[]Power=new byte[1];
	byte[]aband=new byte[1];
	byte[]aMaxFre=new byte[1];
	byte[]aMinFre=new byte[1];
	byte[]scanTime=new byte[1];
	byte[]BeepEn=new byte[1];
	int[]Ant=new int[1];
	private int band,MaxFre,MinFre,Antenna=0;
	Thread mThread =null;
	int Ex10ChipVersion = 0;
	@Override
	protected void onCreate(Bundle savedInstanceState) {
		// TODO Auto-generated method stub  properties
		super.onCreate(savedInstanceState);	
		setContentView(R.layout.scan_view);
		initView();
		mHandler = new Handler(){
			@Override
			public void handleMessage(Message msg) {
				// TODO Auto-generated method stub
				super.handleMessage(msg);
				switch (msg.what) {
				case MSG_SHOW_RESULT:
					 String temp = (String) msg.obj;
					 Reader.writelog(temp,tvResult);
					 break;
				case MSG_SHOW_REPEAT:
					 String retryStr = (String) msg.obj;
					 int retry = Integer.valueOf(retryStr);
					 tvRepeat.setSelection(retry,true);
					break;
				case MSG_SHOW_TAGFOCUS:
					String strfocus = (String) msg.obj;
					spTagfocus.setSelection((int)(Integer.valueOf(strfocus)),true);
					break;
				case MSG_SHOW_PROFILE:
					String strprofile = (String) msg.obj;
					tvprofile.setSelection((int)(Integer.valueOf(strprofile)),true);
					break;
				case MSG_SHOW_DWELLTIME:
					String strTemp = (String) msg.obj;
					String[] btArr = strTemp.split(",");
					int interval = (int)(Integer.valueOf(btArr[0]));
					int dwelltime = (int)(Integer.valueOf(btArr[1]));
					int addcount = (int)(Integer.valueOf(btArr[2]));
					spInterval.setSelection(interval,true);
					spDwelltime.setSelection(dwelltime-2,true);
					spAddcount.setSelection(addcount,true);
					break;
				case MSG_SHOW_INFO:
					String hvn = String.valueOf(Version[0]);
					if(hvn.length()==1)hvn="0"+hvn;
					String lvn = String.valueOf(Version[1]);
					if(lvn.length()==1)lvn="0"+lvn;
					tvVersion.setText(hvn+"."+lvn);
					tvpowerdBm.setSelection(Power[0],true);
					SetFre(aband[0]);
					int bandindex = aband[0];
					if(bandindex ==8)
					{
						bandindex=bandindex-4;
					}
					else if(bandindex ==0)
					{
						bandindex=5;
					}
					else if(bandindex ==31)
					{
						bandindex=6;
					}
					else
					{
						bandindex=bandindex-1;
					}
					spBand.setSelection(bandindex,true);
					spminFrm.setSelection(aMinFre[0],true);
					spmaxFrm.setSelection(aMaxFre[0],true);
					tvBeep.setSelection(BeepEn[0], true);
					
					int AntInfo=Ant[0];
					if((AntInfo & 0x0001)==0x0001)
					{Ant1.setChecked(true);}
					else
					{Ant1.setChecked(false);}
					
					if((AntInfo & 0x0002)==0x0002)
					{Ant2.setChecked(true);}
					else
					{Ant2.setChecked(false);}
					
					if((AntInfo & 0x0004)==0x0004)
					{Ant3.setChecked(true);}
					else
					{Ant3.setChecked(false);}
					
					if((AntInfo & 0x0008)==0x0008)
					{Ant4.setChecked(true);}
					else
					{Ant4.setChecked(false);}

					if((AntInfo & 0x0010)==0x0010)
					{Ant5.setChecked(true);}
					else
					{Ant5.setChecked(false);}

					if((AntInfo & 0x0020)==0x0020)
					{Ant6.setChecked(true);}
					else
					{Ant6.setChecked(false);}

					if((AntInfo & 0x0040)==0x0040)
					{Ant7.setChecked(true);}
					else
					{Ant7.setChecked(false);}

					if((AntInfo & 0x0080)==0x0080)
					{Ant8.setChecked(true);}
					else
					{Ant8.setChecked(false);}

					if((AntInfo & 0x0100)==0x0100)
					{Ant9.setChecked(true);}
					else
					{Ant9.setChecked(false);}

					if((AntInfo & 0x0200)==0x0200)
					{Ant10.setChecked(true);}
					else
					{Ant10.setChecked(false);}

					if((AntInfo & 0x0400)==0x0400)
					{Ant11.setChecked(true);}
					else
					{Ant11.setChecked(false);}

					if((AntInfo & 0x0800)==0x0800)
					{Ant12.setChecked(true);}
					else
					{Ant12.setChecked(false);}

					if((AntInfo & 0x1000)==0x1000)
					{Ant13.setChecked(true);}
					else
					{Ant13.setChecked(false);}

					if((AntInfo & 0x2000)==0x2000)
					{Ant14.setChecked(true);}
					else
					{Ant14.setChecked(false);}

					if((AntInfo & 0x4000)==0x4000)
					{Ant15.setChecked(true);}
					else
					{Ant15.setChecked(false);}

					if((AntInfo & 0x8000)==0x8000)
					{Ant16.setChecked(true);}
					else
					{Ant16.setChecked(false);}
					
				default:
					break;
				}
			}
		};
	}
	
	private void initView(){

		tvVersion = (TextView)findViewById(R.id.version);
		tvResult = (TextView)findViewById(R.id.param_result);
		//功率
		tvpowerdBm = (Spinner)findViewById(R.id.power_spinner);
		ArrayAdapter<CharSequence> adapter3 =  ArrayAdapter.createFromResource(this, R.array.Power_select, android.R.layout.simple_spinner_item);
		adapter3.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
		tvpowerdBm.setAdapter(adapter3); 
		tvpowerdBm.setSelection(30, true);
		//蜂鸣器
		tvBeep = (Spinner)findViewById(R.id.beep_spinner);
		ArrayAdapter<CharSequence> adapter4 =  ArrayAdapter.createFromResource(this, R.array.beep_select, android.R.layout.simple_spinner_item);
		adapter4.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
		tvBeep.setAdapter(adapter4); 
		tvBeep.setSelection(0, true);
		//重写次数
		tvRepeat = (Spinner)findViewById(R.id.repeat_spinner);
		ArrayAdapter<CharSequence> adapter30 =  ArrayAdapter.createFromResource(this, R.array.repeat_select, android.R.layout.simple_spinner_item);
		adapter30.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
		tvRepeat.setAdapter(adapter30); 
		tvRepeat.setSelection(3, true);
		//天线
		Ant1 = (CheckBox)this.findViewById(R.id.checkAnt1);
	    Ant2 = (CheckBox)this.findViewById(R.id.checkAnt2);
	    Ant3 = (CheckBox)this.findViewById(R.id.checkAnt3);
	    Ant4 = (CheckBox)this.findViewById(R.id.checkAnt4);
		Ant5 = (CheckBox)this.findViewById(R.id.checkAnt5);
		Ant6 = (CheckBox)this.findViewById(R.id.checkAnt6);
		Ant7 = (CheckBox)this.findViewById(R.id.checkAnt7);
		Ant8 = (CheckBox)this.findViewById(R.id.checkAnt8);
		Ant9 = (CheckBox)this.findViewById(R.id.checkAnt9);
		Ant10 = (CheckBox)this.findViewById(R.id.checkAnt10);
		Ant11 = (CheckBox)this.findViewById(R.id.checkAnt11);
		Ant12 = (CheckBox)this.findViewById(R.id.checkAnt12);
		Ant13 = (CheckBox)this.findViewById(R.id.checkAnt13);
		Ant14 = (CheckBox)this.findViewById(R.id.checkAnt14);
		Ant15 = (CheckBox)this.findViewById(R.id.checkAnt15);
		Ant16 = (CheckBox)this.findViewById(R.id.checkAnt16);

		line1 =(LinearLayout)this.findViewById(R.id.antGroup1);
		line2 =(LinearLayout)this.findViewById(R.id.antGroup2);
		line3 =(LinearLayout)this.findViewById(R.id.antGroup3);
		line4 =(LinearLayout)this.findViewById(R.id.antGroup4);
	    
		////////////频段
	    strBand[0]="Chinese band2";
		strBand[1]="US band";
		strBand[2]="Korean band";
		strBand[3]="EU band";
		strBand[4]="Chinese band1";
		strBand[5]="ALL band";
		strBand[6]="Japan band";
		spBand=(Spinner)findViewById(R.id.band_spinner);  
		spada_Band = new ArrayAdapter<String>(ScanView.this,  
	             android.R.layout.simple_spinner_item, strBand);  
		spada_Band.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
		spBand.setAdapter(spada_Band);  
		spBand.setSelection(1,false); 
		SetFre(2);
		spBand.setOnItemSelectedListener(new Spinner.OnItemSelectedListener() {  
	    @SuppressLint("SuspiciousIndentation")
		public void onItemSelected(AdapterView<?> arg0, View arg1,
								   int arg2, long arg3) {
	        // TODO Auto-generated method stub  
	        arg0.setVisibility(View.VISIBLE);  
	        if(arg2==0)SetFre(1);
            if(arg2==1)SetFre(2);
            if(arg2==2)SetFre(3);
            if(arg2==3)SetFre(4);
            if(arg2==4)SetFre(8);
            if(arg2==5)SetFre(0);
			if(arg2==6)SetFre(31);
	    }  
	    public void onNothingSelected(AdapterView<?> arg0) {  
	        // TODO Auto-generated method stub  
	    	}  
		});

		////////////间隔时间
		strInterTime = new String[7];
		strInterTime[0]="0ms";
		strInterTime[1]="10ms";
		strInterTime[2]="20ms";
		strInterTime[3]="30ms";
		strInterTime[4]="40ms";
		strInterTime[5]="50ms";
		strInterTime[6]="60ms";


		spInterval=(Spinner)findViewById(R.id.intertime_spinner);
		spada_interval = new ArrayAdapter<String>(ScanView.this,
				android.R.layout.simple_spinner_item, strInterTime);
		spada_interval.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
		spInterval.setAdapter(spada_interval);
		spInterval.setSelection(3,false);

		////////////追加次数
		strAddCount = new String[5];
		strAddCount[0]="0";
		strAddCount[1]="1";
		strAddCount[2]="2";
		strAddCount[3]="3";
		strAddCount[4]="4";


		spAddcount=(Spinner)findViewById(R.id.add_spinner);
		spada_addcount = new ArrayAdapter<String>(ScanView.this,
				android.R.layout.simple_spinner_item, strAddCount);
		spada_addcount.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
		spAddcount.setAdapter(spada_addcount);
		spAddcount.setSelection(4,false);

		////////////驻留时间
		strDwellTime = new String[254];
		for(int m=2;m<256;m++)
		{
			strDwellTime[m-2]=String.valueOf(m)+"*100ms";
		}

		spDwelltime=(Spinner)findViewById(R.id.dwell_spinner);
		spada_dwelltime = new ArrayAdapter<String>(ScanView.this,
				android.R.layout.simple_spinner_item, strDwellTime);
		spada_dwelltime.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
		spDwelltime.setAdapter(spada_dwelltime);
		spDwelltime.setSelection(48,false);

		////////////profile
		if(Reader.rrlib.ModuleType==2)
		{
			strprofile =  new String[]{ "1:  PR_ASK, pie: 2.0, tari_us: 7.5, lf_khz: 640, M: 2",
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
							"5123:PR_ASK,pie: 2.0, tari_us: 20.0,lf_khz: 320, M+B2",
							"5124:PR_ASK,pie: 2.0, tari_us: 7.5, lf_khz: 640, M+B2",
							"5141:PR_ASK,pie: 2.0, tari_us: 20.0,lf_khz: 320, M+B4",
							"5146:PR_ASK,pie: 2.0, tari_us: 20.0,lf_khz: 250, M+B4",
							"5148:PR_ASK,pie: 1.5, tari_us: 7.5, lf_khz: 640, M+B4",
							"5185:PR_ASK,pie: 2.0, tari_us: 20.0,lf_khz: 160, M+B8"
					};
		}
		else if(Reader.rrlib.ModuleType==3)//C6
		{
			strprofile =new String[5];
			strprofile[0]=" 0:160K,FM0,12.5us";
			strprofile[1]=" 1:160K, M8,12.5us";
			strprofile[2]=" 2:250K,FM0,12.5us";
			strprofile[3]=" 3:320K, M4,6.25us";
			strprofile[4]=" 4:160K, M4,12.5us";
		}
		else if(Reader.rrlib.ModuleType==4)//FD
		{
			strprofile =new String[9];
			strprofile[0]="0:80kHZ,FM0    ,Tari 25 us";
			strprofile[1]="1:250kHZ,Miller4,Tari 25 us";
			strprofile[2]="2:300kHZ,Miller4,Tari 25 us";
			strprofile[3]="3:400kHZ,FM0    ,Tari 6.25us";
			strprofile[4]="4:300kHZ,Miller2,Tari 25 us";
			strprofile[5]="5:300kHZ,Miller8,Tari 25 us";
			strprofile[6]="6: 80kHZ,Miller4,Tari 25 us";
			strprofile[7]="7:160kHZ,Miller4,Tari 25 us";
			strprofile[8]="8:400kHZ,Miller2,Tari 6.25us";
		}
		else //R2000
		{
			strprofile =new String[4];
			strprofile[0]=" 0:40K, FM0,25us";
			strprofile[1]=" 1:250K,M4, 25us";
			strprofile[2]=" 2:300K,M4, 25us";
			strprofile[3]=" 3:400K,FM0,6.25us";
		}

		tvprofile=(Spinner)findViewById(R.id.profile_spinner);
		spada_profile = new ArrayAdapter<String>(ScanView.this,
				android.R.layout.simple_spinner_item, strprofile);
		spada_profile.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
		tvprofile.setAdapter(spada_profile);
		if(Reader.rrlib.ModuleType==2)
			tvprofile.setSelection(3,false);
		else if(Reader.rrlib.ModuleType==1)
			tvprofile.setSelection(1,false);
		else if(Reader.rrlib.ModuleType==3)
			tvprofile.setSelection(0,false);
		else if(Reader.rrlib.ModuleType==4)
			tvprofile.setSelection(1,false);

		spTagfocus = (Spinner)findViewById(R.id.tagfocus_spinner);
		ArrayAdapter<CharSequence> adapter6 =  ArrayAdapter.createFromResource(this, R.array.beep_select, android.R.layout.simple_spinner_item);
		adapter6.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
		spTagfocus.setAdapter(adapter6);
		spTagfocus.setSelection(0, true);

		txtDevAddr =(EditText)findViewById(R.id.txt_addr);
		btSetAddr = (Button)findViewById(R.id.btsetaddr);
		btGetAddr = (Button)findViewById(R.id.btgetaddr);

		btSetFre = (Button)findViewById(R.id.pro_setting);
		btGetFre = (Button)findViewById(R.id.pro_read);
		
		btSetPower = (Button)findViewById(R.id.btsetpwr);
		btGetPower = (Button)findViewById(R.id.btgetpwr);

		btSetAntenna = (Button)findViewById(R.id.btsetant);
		btGetAntenna = (Button)findViewById(R.id.btgetant);

		btSetBeep = (Button)findViewById(R.id.btsetbeep);
		btGetBeep = (Button)findViewById(R.id.btgetbeep);
		
		btSetRepeat = (Button)findViewById(R.id.btsetwtime);
		btGetRepeat = (Button)findViewById(R.id.btgetwtime);

		btSetTagfocus = (Button)findViewById(R.id.btsetfocus);
		btGetTagfocus = (Button)findViewById(R.id.btgetfocus);

		btsetDwell = (Button)findViewById(R.id.btsetdwell);
		btgetDwell = (Button)findViewById(R.id.btgetdwell);

		btSetprofile = (Button)findViewById(R.id.btsetprofile);
		btGetprofile = (Button)findViewById(R.id.btgetprofile);
		btSetAddr.setOnClickListener(this);
		btGetAddr.setOnClickListener(this);
		btSetprofile.setOnClickListener(this);
		btGetprofile.setOnClickListener(this);
		btSetTagfocus.setOnClickListener(this);
		btGetTagfocus.setOnClickListener(this);
		btsetDwell.setOnClickListener(this);
		btgetDwell.setOnClickListener(this);

		btSetFre.setOnClickListener(this);
		btGetFre.setOnClickListener(this);
		btSetPower.setOnClickListener(this);
		btGetPower.setOnClickListener(this);
		btSetAntenna.setOnClickListener(this);
		btGetAntenna.setOnClickListener(this);
		btSetBeep.setOnClickListener(this);
		btGetBeep.setOnClickListener(this);
		btSetRepeat.setOnClickListener(this);
		btGetRepeat.setOnClickListener(this);

		ReaderParameter param = Reader.rrlib.GetInventoryPatameter();
		if(param.MaxAntennaNum<=4)
		{
			line1.setVisibility(View.VISIBLE);
			line2.setVisibility(View.GONE);
			line3.setVisibility(View.GONE);
			line4.setVisibility(View.GONE);
		}
		else if(param.MaxAntennaNum==8)
		{
			line1.setVisibility(View.VISIBLE);
			line2.setVisibility(View.VISIBLE);
			line3.setVisibility(View.GONE);
			line4.setVisibility(View.GONE);
		}else if(param.MaxAntennaNum==16)
		{
			line1.setVisibility(View.VISIBLE);
			line2.setVisibility(View.VISIBLE);
			line3.setVisibility(View.VISIBLE);
			line4.setVisibility(View.VISIBLE);
		}

	}

	@Override
	protected void onResume() {
		// TODO Auto-generated method stub
		super.onResume();
		Thread mThread = new Thread(new Runnable()
		{
			@Override
			public void run()
			{
				getReadinformation();
				Ex10ChipVersion = 0;
				if(Reader.rrlib.ModuleType==2)
				{
					getTagfocus();
					getDwelltime();
					getEx10Version();
				}
				getRepeat();
				ReadProfile();
			}
		});
		mThread.start();
		try {
			mThread.join();
		} catch (InterruptedException e) {
			e.printStackTrace();
		}
		txtDevAddr.setText(Reader.rrlib.GetInventoryPatameter().ComAddr+"");
	}

	private void getReadinformation()
	{
		int result = Reader.rrlib.GetUHFInformation(Version,ReaderType, Power, aband, aMaxFre, aMinFre, BeepEn, Ant);
		if(result==0)
		{
			if(aband[0]==0x0F)
			{
				int[] iband= new int[1];
				int[] iMaxFre= new int[1];
				int[] iMinFre= new int[1];
				result = Reader.rrlib.GetExtRegion(iband, iMaxFre, iMinFre);
				if(result==0)
				{
					aband[0]=(byte)iband[0];
					aMaxFre[0]=(byte)iMaxFre[0];
					aMinFre[0]=(byte)iMinFre[0];
				}
			}
			mHandler.obtainMessage(MSG_SHOW_INFO,getString(R.string.get_success)).sendToTarget();
			mHandler.obtainMessage(MSG_SHOW_RESULT,getString(R.string.get_success)).sendToTarget();
		}
		else
		{
			mHandler.obtainMessage(MSG_SHOW_RESULT,getString(R.string.get_failed)).sendToTarget();
		}
	}

	private void getEx10Version()
	{
		byte[]ex10version = new byte[2];
		byte[]ex10Type = new byte[1];
		int result = Reader.rrlib.GetEx10Version(ex10version,ex10Type);
		if(result==0)
		{
			Ex10ChipVersion = ((ex10version[0]&255)<<8) + (ex10version[1]&255);
		}
	}
	private void getRepeat()
	{
		String temp="";
		byte[]RepeatTime = new byte[1];
		int result = Reader.rrlib.GetRetryTimes(RepeatTime);
		if(result!=0)
			temp=getString(R.string.getrepeat_error);
		else
		{
			mHandler.obtainMessage(MSG_SHOW_REPEAT,String.valueOf(RepeatTime[0])).sendToTarget();
			temp=getString(R.string.get_success);
		}
		mHandler.obtainMessage(MSG_SHOW_RESULT,temp).sendToTarget();
	}

	private void getTagfocus()
	{
		String temp="";
		byte cfgnum=8;
		byte[]data = new byte[256];
		int[] len=new int[1];
		int result = Reader.rrlib.GetCfgParameter(cfgnum,data,len);
		if(result!=0)
			temp=getString(R.string.get_failed);
		else
		{
			mHandler.obtainMessage(MSG_SHOW_TAGFOCUS,String.valueOf(data[0])).sendToTarget();
			temp = getString(R.string.get_success);
		}
		mHandler.obtainMessage(MSG_SHOW_RESULT,temp).sendToTarget();
	}

	private void getDwelltime()
	{
		String temp="";
		byte cfgnum=7;
		byte[]data = new byte[256];
		int[] len=new int[1];
		int result = Reader.rrlib.GetCfgParameter(cfgnum,data,len);
		if(result!=0)
			temp=getString(R.string.get_failed);
		else
		{
			mHandler.obtainMessage(MSG_SHOW_DWELLTIME,String.valueOf(data[0])+","+String.valueOf(data[1])+","+String.valueOf(data[2])).sendToTarget();
			temp = getString(R.string.get_success);
		}
		mHandler.obtainMessage(MSG_SHOW_RESULT,temp).sendToTarget();
	}

	private void ReadProfile()
	{
		byte[]Profile= new byte[1];
		Profile[0]=0x00;
		int result = 0;
		int CurProfile = 0;
		if(Ex10ChipVersion<0x0200) {
			result = Reader.rrlib.SetProfile(Profile);
			if(result==0) CurProfile = Profile[0]&255;
		}
		else
		{
			byte opt =0;
			int[] extProfile = new int[1];
			result = Reader.rrlib.SetExtProfile(opt,extProfile);
			if(result==0) CurProfile = extProfile[0];
		}
		if(result==0)
		{
			int index = 0;
			if(Reader.rrlib.ModuleType==2)
			{
				if (CurProfile == 1) index = 0;
				if (CurProfile == 3) index = 1;
				if (CurProfile == 5) index = 2;
				if (CurProfile == 7) index = 3;
				if (CurProfile == 11) index = 4;
				if (CurProfile == 12) index = 5;
				if (CurProfile == 13) index = 6;
				if (CurProfile == 15) index = 7;
				if (CurProfile == 102) index = 8;
				if (CurProfile == 103) index = 9;
				if (CurProfile == 104) index = 10;
				if (CurProfile == 120) index = 11;
				if (CurProfile == 123) index= 12;
				if (CurProfile == 124) index = 13;
				if (CurProfile == 125) index = 14;
				if (CurProfile == 126) index = 15;
				if (CurProfile == 141) index = 16;
				if (CurProfile == 146) index = 17;
				if (CurProfile == 147) index = 18;
				if (CurProfile == 148) index= 19;
				if (CurProfile == 185) index = 20;
				if (CurProfile == 202) index = 21;
				if (CurProfile == 203) index = 22;
				if (CurProfile == 205) index = 23;
				if (CurProfile == 222) index = 24;
				if (CurProfile == 223) index = 25;
				if (CurProfile == 224) index = 26;
				if (CurProfile == 225) index = 27;
				if (CurProfile == 226) index = 28;
				if (CurProfile == 241) index = 29;
				if (CurProfile == 244) index = 30;
				if (CurProfile == 285) index = 31;
				if (CurProfile == 302) index = 32;
				if (CurProfile == 323) index = 33;
				if (CurProfile == 324) index = 34;
				if (CurProfile == 325) index = 35;
				if (CurProfile == 326) index = 36;
				if (CurProfile == 342) index = 37;
				if (CurProfile == 343) index = 38;
				if (CurProfile == 344) index = 39;
				if (CurProfile == 345) index = 40;
				if (CurProfile == 382) index = 41;

				if (CurProfile == 4123) index = 42;
				if (CurProfile == 4124) index = 43;
				if (CurProfile == 4141) index = 44;
				if (CurProfile == 4146) index = 45;
				if (CurProfile == 4148) index = 46;
				if (CurProfile == 4185) index = 47;

				if (CurProfile == 5123) index = 48;
				if (CurProfile == 5124) index = 49;
				if (CurProfile == 5141) index = 50;
				if (CurProfile == 5146) index = 51;
				if (CurProfile == 5148) index = 52;
				if (CurProfile == 5185) index = 53;
			}
			else if(Reader.rrlib.ModuleType==3)
			{
				index = CurProfile-0x10;
			}
			else if(Reader.rrlib.ModuleType==4)
			{
				index = CurProfile-0x20;
			}
			else
			{
				index = CurProfile;
			}
			mHandler.obtainMessage(MSG_SHOW_PROFILE,String.valueOf(index)).sendToTarget();
			mHandler.obtainMessage(MSG_SHOW_RESULT,getString(R.string.get_success)).sendToTarget();
		}
		else
		{
			mHandler.obtainMessage(MSG_SHOW_RESULT,getString(R.string.get_failed)).sendToTarget();
		}
	}
	int Profile=0;
	@Override
	public void onClick(View view) {
		try{
			if(view == btSetFre)
			{
				int fband = spBand.getSelectedItemPosition();
				band=0;
				if(fband==0)band=1;
				if(fband==1)band=2;
				if(fband==2)band=3;
				if(fband==3)band=4;
				if(fband==4)band=8;
				if(fband==5)band=0;
				if(fband==6)band=31;
				int Frequent= spminFrm.getSelectedItemPosition();
				MinFre = Frequent;
				Frequent= spmaxFrm.getSelectedItemPosition();
				MaxFre = Frequent;
				Thread mThread = new Thread(new Runnable() 
				{  
		            @Override  
		            public void run() 
		            {  
		            	String temp="";
						int result = 0;
						if(band<16)
							result = Reader.rrlib.SetRegion(band,MaxFre,MinFre);
						else
							result = Reader.rrlib.SetExtRegion((byte)0,band,MaxFre,MinFre);
						if(result!=0)
							temp=getString(R.string.frequent_error);
						else
							temp=getString(R.string.set_success);
						mHandler.obtainMessage(MSG_SHOW_RESULT,temp).sendToTarget();
		            }  
		        }); 
				mThread.start();
				
			}
			else if((view == btGetFre)||(view == btGetPower)||(view == btGetAntenna)||(view == btGetBeep))
			{
				if(mThread==null)
				{
					mThread = new Thread(new Runnable()
					{
						@Override
						public void run()
						{
							getReadinformation();
							mThread=null;
						}
					});
					mThread.start();
				}

			}
			else if(view == btSetPower)
			{
				final int Power= tvpowerdBm.getSelectedItemPosition();
				Thread mThread = new Thread(new Runnable() 
				{  
		            @Override  
		            public void run() 
		            {  
		            	String temp="";
		            	int result = Reader.rrlib.SetRfPower(Power);		            	
		            	if(result!=0)
							temp=getString(R.string.power_error);
						else
							temp=getString(R.string.set_success);
						mHandler.obtainMessage(MSG_SHOW_RESULT,temp).sendToTarget();
		            }  
		        }); 
				mThread.start();
			}
			else if(view == btSetAntenna)
			{
				Antenna=0;
				if(Ant1.isChecked())
				{Antenna |= 0x0001;}
				if(Ant2.isChecked())
				{Antenna |= 0x0002;}
				if(Ant3.isChecked())
				{Antenna |= 0x0004;}
				if(Ant4.isChecked())
				{Antenna |= 0x0008;}
				if(Ant5.isChecked())
				{Antenna |= 0x0010;}
				if(Ant6.isChecked())
				{Antenna |= 0x0020;}
				if(Ant7.isChecked())
				{Antenna |= 0x0040;}
				if(Ant8.isChecked())
				{Antenna |= 0x0080;}

				if(Ant9.isChecked())
				{Antenna |= 0x0100;}
				if(Ant10.isChecked())
				{Antenna |= 0x0200;}
				if(Ant11.isChecked())
				{Antenna |= 0x0400;}
				if(Ant12.isChecked())
				{Antenna |= 0x0800;}
				if(Ant13.isChecked())
				{Antenna |= 0x1000;}
				if(Ant14.isChecked())
				{Antenna |= 0x2000;}
				if(Ant15.isChecked())
				{Antenna |= 0x4000;}
				if(Ant16.isChecked())
				{Antenna |= 0x8000;}
				Thread mThread = new Thread(new Runnable() 
				{  
		            @Override  
		            public void run() 
		            {  
		            	String temp="";
		            	int result = Reader.rrlib.SetAntenna((byte)1,Antenna);
		            	if(result!=0)
							temp=getString(R.string.antenna_error);
						else
							temp=getString(R.string.set_success);
						mHandler.obtainMessage(MSG_SHOW_RESULT,temp).sendToTarget();
		            }  
		        }); 
				mThread.start();
				
			}
			else if(view == btSetBeep)
			{
				final int BeepEn = tvBeep.getSelectedItemPosition();
				Thread mThread = new Thread(new Runnable() 
				{  
		            @Override  
		            public void run() 
		            {  
		            	String temp="";
		            	int result = Reader.rrlib.SetBeepNotification(BeepEn);      	
		            	if(result!=0)
							temp=getString(R.string.beep_error);
						else
							temp=getString(R.string.set_success);
						mHandler.obtainMessage(MSG_SHOW_RESULT,temp).sendToTarget();
		            }  
		        }); 
				mThread.start();
			}
			else if(view == btSetRepeat)
			{
				final int RepeatTime = tvRepeat.getSelectedItemPosition();
				Thread mThread = new Thread(new Runnable() 
				{  
		            @Override  
		            public void run() 
		            {  
		            	String temp="";
		            	int result = Reader.rrlib.SetRetryTimes((byte)RepeatTime);      	
		            	if(result!=0)
							temp=getString(R.string.setrepeat_error);
						else
							temp=getString(R.string.set_success);
						mHandler.obtainMessage(MSG_SHOW_RESULT,temp).sendToTarget();
		            }  
		        }); 
				mThread.start();
			}
			else if(view == btGetRepeat)
			{
				Thread mThread = new Thread(new Runnable() 
				{  
		            @Override  
		            public void run() 
		            {
						getRepeat();
		            }  
		        }); 
				mThread.start();
			}
			else if(view == btSetprofile)
			{
				int index = tvprofile.getSelectedItemPosition();
				if(Reader.rrlib.ModuleType==2)
				{
					String temp = tvprofile.getSelectedItem().toString();
					String[] file = temp.split(":");
					Profile = (int)Integer.valueOf(file[0],10);
				}
				else if(Reader.rrlib.ModuleType==3)
				{
					Profile = index+0x10;
				}
				else if(Reader.rrlib.ModuleType==4)
				{
					Profile = index+0x20;
				}
				else
				{
					Profile = index;
				}

				Thread mThread = new Thread(new Runnable()
				{
					@Override
					public void run()
					{
						String temp="";
						int result = 0;
						if(Ex10ChipVersion>=0x0200)
						{
							int[]data = new int[1];
							data[0] = Profile;
							result = Reader.rrlib.SetExtProfile((byte)1,data);
						}
						else
						{
							byte[]data = new byte[1];
							data[0]=(byte)(Profile | 0x80);
							result = Reader.rrlib.SetProfile(data);
						}

						if(result!=0)
							temp=getString(R.string.set_failed);
						else
							temp=getString(R.string.set_success);
						mHandler.obtainMessage(MSG_SHOW_RESULT,temp).sendToTarget();
					}
				});
				mThread.start();
			}
			else if(view == btGetprofile)
			{
				Thread mThread = new Thread(new Runnable()
				{
					@Override
					public void run()
					{
						ReadProfile();
					}
				});
				mThread.start();
			}
			else if(view == btSetTagfocus)
			{
				Thread mThread = new Thread(new Runnable()
				{
					@Override
					public void run()
					{
						final int tagfocusEn = spTagfocus.getSelectedItemPosition();
						Thread mThread = new Thread(new Runnable()
						{
							@Override
							public void run()
							{
								String temp="";
								byte opt=0;//掉电保存，设置为1则不保存
								byte cfgnum=8;
								byte[]data = new byte[2];
								data[0] = (byte)tagfocusEn;
								int len=1;
								int result = Reader.rrlib.SetCfgParameter(opt,cfgnum,data,len);
								if(result!=0)
									temp=getString(R.string.set_failed);
								else
									temp=getString(R.string.set_success);
								mHandler.obtainMessage(MSG_SHOW_RESULT,temp).sendToTarget();
							}
						});
						mThread.start();
					}
				});
				mThread.start();
			}
			else if(view == btGetTagfocus)
			{
				Thread mThread = new Thread(new Runnable()
				{
					@Override
					public void run()
					{
						Thread mThread = new Thread(new Runnable()
						{
							@Override
							public void run()
							{
								getTagfocus();
							}
						});
						mThread.start();
					}
				});
				mThread.start();
			}
			else if(view == btsetDwell)
			{
				Thread mThread = new Thread(new Runnable()
				{
					@Override
					public void run()
					{
						final int interval = spInterval.getSelectedItemPosition();
						final int dwelltime = spDwelltime.getSelectedItemPosition()+2;
						final int addcount = spAddcount.getSelectedItemPosition();
						Thread mThread = new Thread(new Runnable()
						{
							@Override
							public void run()
							{
								String temp="";
								byte opt=0;//掉电保存，设置为1则不保存
								byte cfgnum=7;
								byte[]data = new byte[3];
								data[0] = (byte)interval;
								data[1] = (byte)dwelltime;
								data[2] = (byte)addcount;
								int len=3;
								int result = Reader.rrlib.SetCfgParameter(opt,cfgnum,data,len);
								if(result!=0)
									temp=getString(R.string.set_failed);
								else
									temp=getString(R.string.set_success);
								mHandler.obtainMessage(MSG_SHOW_RESULT,temp).sendToTarget();
							}
						});
						mThread.start();
					}
				});
				mThread.start();
			}
			else if(view == btgetDwell)
			{
				Thread mThread = new Thread(new Runnable()
				{
					@Override
					public void run()
					{
						Thread mThread = new Thread(new Runnable()
						{
							@Override
							public void run()
							{
								getDwelltime();
							}
						});
						mThread.start();
					}
				});
				mThread.start();
			}
			else if(view == btSetAddr)
			{
				final byte ComAddr = (byte)(int)Integer.valueOf(txtDevAddr.getText().toString());
				Thread mThread = new Thread(new Runnable()
				{
					@Override
					public void run()
					{
						String temp="";
						int result = Reader.rrlib.SetAddress(ComAddr);
						if(result!=0)
							temp=getString(R.string.set_failed);
						else
							temp=getString(R.string.set_success);
						mHandler.obtainMessage(MSG_SHOW_RESULT,temp).sendToTarget();
					}
				});
				mThread.start();
			}
			else if(view == btGetAddr)
			{
				byte ComAddr= Reader.rrlib.GetInventoryPatameter().ComAddr;
				txtDevAddr.setText(ComAddr+"");
			}
		}catch(Exception ex)
		{}
	}
	
	int lastBand=0;
	private void SetFre(int m)
	{
		if(lastBand==m)return;
		try{
			if(m==1){ 
			    strmaxFrm=new String[20];
	         	strminFrm=new String[20];
	         	for(int i=0;i<20;i++){
	         		String temp="";
	         		float values=(float) (920.125 + i * 0.25);
	         		temp=String.valueOf(values)+"MHz";
	         		strminFrm[i]=temp;
	         		strmaxFrm[i]=temp;
	         	}
	         	spmaxFrm=(Spinner)findViewById(R.id.max_spinner);  
	         	spada_maxFrm = new ArrayAdapter<String>(ScanView.this,  
	                      android.R.layout.simple_spinner_item, strmaxFrm);  
	         	spada_maxFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
	         	spmaxFrm.setAdapter(spada_maxFrm);  
	         	spmaxFrm.setSelection(19,false);
	         	
	         	spminFrm=(Spinner)findViewById(R.id.min_spinner);  
	         	spada_minFrm = new ArrayAdapter<String>(ScanView.this,  
	                      android.R.layout.simple_spinner_item, strminFrm);  
	         	spada_minFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
	         	spminFrm.setAdapter(spada_minFrm);  
	         	spminFrm.setSelection(0,false);
		     }else if(m==2){
		     	strmaxFrm=new String[50];
		     	strminFrm=new String[50];
		     	for(int i=0;i<50;i++){
		     		String temp="";
		     		float values=(float) (902.75 + i * 0.5);
		     		temp=String.valueOf(values)+"MHz";
		     		strminFrm[i]=temp;
		     		strmaxFrm[i]=temp;
		     	}
		     	spmaxFrm=(Spinner)findViewById(R.id.max_spinner);  
		     	spada_maxFrm = new ArrayAdapter<String>(ScanView.this,  
		                  android.R.layout.simple_spinner_item, strmaxFrm);  
		     	spada_maxFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
		     	spmaxFrm.setAdapter(spada_maxFrm);  
		     	spmaxFrm.setSelection(49,false);
		     	
		     	spminFrm=(Spinner)findViewById(R.id.min_spinner);  
		     	spada_minFrm = new ArrayAdapter<String>(ScanView.this,  
		                  android.R.layout.simple_spinner_item, strminFrm);  
		     	spada_minFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
		     	spminFrm.setAdapter(spada_minFrm);  
		     	spminFrm.setSelection(0,false);
		     }else if(m==3){
		      	strmaxFrm=new String[32];
		      	strminFrm=new String[32];
		      	for(int i=0;i<32;i++){
		      		String temp="";
		      		float values=(float) (917.1 + i * 0.2);
		      		temp=String.valueOf(values)+"MHz";
		      		strminFrm[i]=temp;
		      		strmaxFrm[i]=temp;
		      	}
		      	spmaxFrm=(Spinner)findViewById(R.id.max_spinner);  
		      	spada_maxFrm = new ArrayAdapter<String>(ScanView.this,  
		                   android.R.layout.simple_spinner_item, strmaxFrm);  
		      	spada_maxFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
		      	spmaxFrm.setAdapter(spada_maxFrm);  
		      	spmaxFrm.setSelection(31,false);
		      	
		      	spminFrm=(Spinner)findViewById(R.id.min_spinner);  
		      	spada_minFrm = new ArrayAdapter<String>(ScanView.this,  
		                   android.R.layout.simple_spinner_item, strminFrm);  
		      	spada_minFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
		      	spminFrm.setAdapter(spada_minFrm);  
		      	spminFrm.setSelection(0,false);
		      }else if(m==4){
		       	strmaxFrm=new String[15];
		       	strminFrm=new String[15];
		       	for(int i=0;i<15;i++){
		       		String temp="";
		       		float values=(float) (865.1 + i * 0.2);
		       		temp=String.valueOf(values)+"MHz";
		       		strminFrm[i]=temp;
		       		strmaxFrm[i]=temp;
		       	}
		       	spmaxFrm=(Spinner)findViewById(R.id.max_spinner);  
		       	spada_maxFrm = new ArrayAdapter<String>(ScanView.this,  
		                    android.R.layout.simple_spinner_item, strmaxFrm);  
		       	spada_maxFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
		       	spmaxFrm.setAdapter(spada_maxFrm);  
		       	spmaxFrm.setSelection(14,false);
		       	
		       	spminFrm=(Spinner)findViewById(R.id.min_spinner);  
		       	spada_minFrm = new ArrayAdapter<String>(ScanView.this,  
		                    android.R.layout.simple_spinner_item, strminFrm);  
		       	spada_minFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
		       	spminFrm.setAdapter(spada_minFrm);  
		       	spminFrm.setSelection(0,false);
		       }else if(m==8){
				    strmaxFrm=new String[20];
		         	strminFrm=new String[20];
		         	for(int i=0;i<20;i++){
		         		String temp="";
		         		float values=(float) (840.125 + i * 0.25);
		         		temp=String.valueOf(values)+"MHz";
		         		strminFrm[i]=temp;
		         		strmaxFrm[i]=temp;
		         	}
		         	spmaxFrm=(Spinner)findViewById(R.id.max_spinner);  
		         	spada_maxFrm = new ArrayAdapter<String>(ScanView.this,  
		                      android.R.layout.simple_spinner_item, strmaxFrm);  
		         	spada_maxFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
		         	spmaxFrm.setAdapter(spada_maxFrm);  
		         	spmaxFrm.setSelection(19,false);
		         	
		         	spminFrm=(Spinner)findViewById(R.id.min_spinner);  
		         	spada_minFrm = new ArrayAdapter<String>(ScanView.this,  
		                      android.R.layout.simple_spinner_item, strminFrm);  
		         	spada_minFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
		         	spminFrm.setAdapter(spada_minFrm);  
		         	spminFrm.setSelection(0,false);
		       }
		       else if(m==0){ 
				    strmaxFrm=new String[61];
		        	strminFrm=new String[61];
		        	for(int i=0;i<61;i++){
		        		String temp="";
		        		float values=(float) (840 + i * 2);
		        		temp=String.valueOf(values)+"MHz";
		        		strminFrm[i]=temp;
		        		strmaxFrm[i]=temp;
		        	}
		        	spmaxFrm=(Spinner)findViewById(R.id.max_spinner);  
		        	spada_maxFrm = new ArrayAdapter<String>(ScanView.this,  
		                     android.R.layout.simple_spinner_item, strmaxFrm);  
		        	spada_maxFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
		        	spmaxFrm.setAdapter(spada_maxFrm);  
		        	spmaxFrm.setSelection(60,false);
		        	
		        	spminFrm=(Spinner)findViewById(R.id.min_spinner);  
		        	spada_minFrm = new ArrayAdapter<String>(ScanView.this,  
		                     android.R.layout.simple_spinner_item, strminFrm);  
		        	spada_minFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);  
		        	spminFrm.setAdapter(spada_minFrm);  
		        	spminFrm.setSelection(0,false);
		    }
			else if(m==31){
				strmaxFrm=new String[4];
				strminFrm=new String[4];
				for(int i=0;i<4;i++){
					String temp="";
					float values=(float) (916.8 + i * 1.2);
					temp=String.valueOf(values)+"MHz";
					strminFrm[i]=temp;
					strmaxFrm[i]=temp;
				}
				spmaxFrm=(Spinner)findViewById(R.id.max_spinner);
				spada_maxFrm = new ArrayAdapter<String>(ScanView.this,
						android.R.layout.simple_spinner_item, strmaxFrm);
				spada_maxFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
				spmaxFrm.setAdapter(spada_maxFrm);
				spmaxFrm.setSelection(3,false);

				spminFrm=(Spinner)findViewById(R.id.min_spinner);
				spada_minFrm = new ArrayAdapter<String>(ScanView.this,
						android.R.layout.simple_spinner_item, strminFrm);
				spada_minFrm.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
				spminFrm.setAdapter(spada_minFrm);
				spminFrm.setSelection(0,false);
			}
		}catch(Exception ex)
		{}
		lastBand =m;
	}
}
