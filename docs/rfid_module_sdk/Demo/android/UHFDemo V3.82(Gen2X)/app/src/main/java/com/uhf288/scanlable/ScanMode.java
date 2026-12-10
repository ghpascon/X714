package com.uhf288.scanlable;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Timer;
import java.util.TimerTask;

import com.rfid.trans.ReadTag;
import com.rfid.trans.ReaderParameter;
import com.rfid.trans.TagCallback;
//import com.UHF.scanlable.UHfData.InventoryTagMap;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.os.Handler;
import android.os.Message;
import android.os.SystemClock;
import android.view.LayoutInflater;
import android.view.View;
import android.view.View.OnClickListener;
import android.view.ViewGroup;
import android.widget.AdapterView;
import android.widget.AdapterView.OnItemClickListener;
import android.widget.AdapterView.OnItemSelectedListener;
import android.widget.BaseAdapter;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.ListView;
import android.widget.Spinner;
import android.widget.TextView;

public class ScanMode extends Activity implements OnClickListener, OnItemClickListener,OnItemSelectedListener{
	
	private String mode;
	Button scan;
	ListView listView;
	TextView txNum;
	TextView txTime;

	CheckBox chk_mode;
	long beginTime =0;
	private Timer timer;
	private MyAdapter myAdapter;
	private Handler mHandler;
	private boolean isCanceled = true;
	Spinner s_mem;
	private static final int SCAN_INTERVAL = 20;
	private static final int MSG_UPDATE_LISTVIEW = 0;
	private static final int MSG_UPDATE_TIME = 1;
	private static final int MSG_UPDATE_BUTTON = 2;
    private int MaxAntennaNum=4;
	public static class InventoryTagMap  {
		public String strEPC;
		public String strMem;
		public int antenna;
		public String strRSSI;
		public int phase;
		public int Freqkhz;
		public int nReadCount;
	}
	public static List<InventoryTagMap> lsTagList = new ArrayList<InventoryTagMap>();
	public Map<String, Integer> dtIndexMap =new LinkedHashMap<String, Integer>();
	private List<InventoryTagMap> data;

	private Thread workerThread;
	private volatile boolean isRunning;
	private final Object lock = new Object();
	int Box_Type=0;
	Spinner s_mode;
	static int ex10_version = 0;
	static int ex10_Type = 7;

	@SuppressLint("MissingInflatedId")
	@Override
	protected void onCreate(Bundle savedInstanceState) {
		// TODO Auto-generated method stub
		super.onCreate(savedInstanceState);
		try
		{
			setContentView(R.layout.query);	
			scan = (Button)findViewById(R.id.button_scan);
			scan.setOnClickListener(this);
			
			listView = (ListView)findViewById(R.id.tag_real_list_view);
			listView.setOnItemClickListener(this);
			data = new ArrayList<InventoryTagMap>();
			txNum = (TextView)findViewById(R.id.tx_num);
			txTime = (TextView)findViewById(R.id.tx_time);
			chk_mode =  (CheckBox)findViewById(R.id.check_mode);
			s_mode = (Spinner)findViewById(R.id.spMode);
			s_mode.setSelection(1,true);
			mHandler = new Handler(){

				@Override
				public void handleMessage(Message msg) {
					// TODO Auto-generated method stub
					switch (msg.what) {
					case MSG_UPDATE_LISTVIEW:
						if(isCanceled)return;
						data = lsTagList;
						if(myAdapter == null){
							myAdapter = new MyAdapter(ScanMode.this, new ArrayList(data));
							listView.setAdapter(myAdapter);
						}else{
							myAdapter.mList = new ArrayList(data);
						}
						txNum.setText(String.valueOf(myAdapter.getCount()));
						myAdapter.notifyDataSetChanged();
						break;
					case MSG_UPDATE_TIME:
						long endTime = System.currentTimeMillis();
						txTime.setText(String.valueOf(endTime-beginTime));
						break;
					case MSG_UPDATE_BUTTON:
						scan.setText(getString(R.string.btscan));
						break;
					default:
						break;
					}
					super.handleMessage(msg);
				}
				
			};
		}
		catch(Exception e)
		{
			
		}
	}
	
	@Override
	protected void onResume() {
		// TODO Auto-generated method stub
		super.onResume();
		scan.setText(getString(R.string.btscan));
	}
	
	@Override
	public void onClick(View arg0) {
		try
		{
			if(scan.getText().toString().equals(getString(R.string.btscan))){
				isCanceled=false;
				MsgCallback callback = new MsgCallback();
				Reader.rrlib.SetCallBack(callback);
				ReaderParameter param = Reader.rrlib.GetInventoryPatameter();


				int result = 0x30;
				if(!chk_mode.isChecked())
				{
					Reader.rrlib.SetInventoryPatameter(param);
					result = Reader.rrlib.StartRead();
				}
				else
				{
					result = startThread();
				}
				if(result==0)
				{
					MaxAntennaNum = Reader.rrlib.GetInventoryPatameter().MaxAntennaNum;
					if (myAdapter != null) {
						txNum.setText("0");
						txTime.setText("0");
						myAdapter.notifyDataSetChanged();
						mHandler.removeMessages(MSG_UPDATE_LISTVIEW);
						mHandler.sendEmptyMessage(MSG_UPDATE_LISTVIEW);
					}
					beginTime = System.currentTimeMillis();
					timer = new Timer();
					timer.schedule(new TimerTask() {
						@Override
						public void run() {
							mHandler.removeMessages(MSG_UPDATE_TIME);
							mHandler.sendEmptyMessage(MSG_UPDATE_TIME);
						}
					}, 0, SCAN_INTERVAL);
					scan.setText(getString(R.string.btstop));
					lsTagList = new ArrayList<InventoryTagMap>();
					dtIndexMap =new LinkedHashMap<String, Integer>();
				}

			}else{
				cancelScan();
			}
		}
		catch(Exception e)
		{
			cancelScan();
		}
	}
	
	private void cancelScan(){
		if(chk_mode.isChecked()==false)
			Reader.rrlib.StopRead();
		else
			stopThread();
		scan.setText(getString(R.string.btstoping));
		isCanceled = true;
		if(timer != null){
			timer.cancel();
			timer = null;
		}
	}


	public int startThread() {
		if (isRunning) {
			return -1;
		}
		Box_Type = s_mode.getSelectedItemPosition();
		isRunning = true;
		workerThread = new Thread(new Runnable() {
			@Override
			public void run() {
				GetEx10Version();
				if(Box_Type<6)
				{
					//设置自定义profile方式
					SetBoxType((byte)128,(byte)6);
					//设置自定义使用的profile值
					SetCustomProfile(Box_Type);
				}
				else
				{
					ReaderParameter param = Reader.rrlib.GetInventoryPatameter();
					SetBoxType((byte)param.SceneMode,(byte)param.QValue);
					if(param.SceneMode==128)
						SetCustomProfile(Box_Type);
				}


				ResetTagStatus();
				int Result = Reader.rrlib.StartSceneMode((byte)0);
				if(Result==0)
					isRunning = true;
				else
					isRunning = false;
			}
		});
		workerThread.start();
		return 0;
	}

	public void stopThread() {
		if (!isRunning) return;
		isRunning = false;
		Thread mThread = new Thread(new Runnable()
		{
			@Override
			public void run()
			{
				int result = Reader.rrlib.StopSceneMode();
			}
		});
		mThread.start();
		try
		{
			workerThread.join();
		}catch(Exception ex)
		{}
	}
	private void GetEx10Version()
	{
		byte[]ex10version = new byte[2];
		byte[]ex10Type = new byte[1];
		int result = Reader.rrlib.GetEx10Version(ex10version,ex10Type);
		if(result==0)
		{
			ex10_version = ((ex10version[0]&255)<<8)|(ex10version[1]&255);
			ex10_Type = ex10Type[0];
		}
	}
	private void SetBoxType(byte Session,byte Qvalue)
	{
		byte opt = 0x01;
		byte cfgNum = 0x09;
		byte[] data = new byte[256];
		int len = 2;
		data[0] = (byte)Qvalue;
		data[1] = Session;
		int fCmdRet = Reader.rrlib.SetCfgParameter(opt, cfgNum, data, len);
	}
	private void SetCustomProfile(int boxType)
	{
		int ExtProfile1 = 1;
		int ExtProfile2 = 1;
		int ExtProfile3 = 1;

		if (boxType == 0)
		{
			if(ex10_Type==3)//320K,M2
			{
				ExtProfile1 = 3;
				ExtProfile2 = 3;
				ExtProfile3 = 3;
			}
			else//640K,M2
			{
				ExtProfile1 = 1;
				ExtProfile2 = 1;
				ExtProfile3 = 1;
			}

		}
		else if (boxType == 1)
		{
			if(ex10_Type==3)//320K,M2
			{
				ExtProfile1 = 3;
				ExtProfile2 = 3;
			}
			else
			{
				ExtProfile1 = 1;
				ExtProfile2 = 1;
			}
			ExtProfile3 = 7;
		}
		else if (boxType == 2)
		{
			if(ex10_Type==3)//320K,M2
			{
				ExtProfile1 = 3;
			}
			else
			{
				ExtProfile1 = 1;
			}
			ExtProfile2 = 5;
			ExtProfile3 = 13;
		}
		else if (boxType == 3)
		{
			if(ex10_Type==3)//320K,M2
			{
				ExtProfile1 = 4123;
				ExtProfile2 = 4123;
				ExtProfile3 = 4123;
			}
			else
			{
				ExtProfile1 = 4124;
				ExtProfile2 = 4124;
				ExtProfile3 = 4124;
			}

		}
		else if (boxType == 4)
		{
			if(ex10_Type==3)
			{
				ExtProfile1 = 4123;
				ExtProfile2 = 4123;
			}
			else
			{
				ExtProfile1 = 4124;
				ExtProfile2 = 4124;
			}
			ExtProfile3 = 4141;
		}
		else if (boxType == 5)
		{
			if(ex10_Type==3)
			{
				ExtProfile1 = 4123;
			}
			else
			{
				ExtProfile1 = 4124;
			}
			ExtProfile2 = 4141;
			ExtProfile3 = 4185;
		}
		else if(boxType==6)
		{
			ReaderParameter param = Reader.rrlib.GetInventoryPatameter();
			ExtProfile1 = param.CustomProfile[0];
			ExtProfile2 = param.CustomProfile[1];;
			ExtProfile3 = param.CustomProfile[2];;
		}
		byte opt = 0x01;
		byte cfgNum = 0x1F;
		byte[] data = new byte[256];
		int len = 6;
		data[0] = (byte)(ExtProfile1 >> 8);
		data[1] = (byte)(ExtProfile1);

		data[2] = (byte)(ExtProfile2 >> 8);
		data[3] = (byte)(ExtProfile2);

		data[4] = (byte)(ExtProfile3 >> 8);
		data[5] = (byte)(ExtProfile3);

		int fCmdRet = Reader.rrlib.SetCfgParameter(opt, cfgNum, data, len);
	}

	private void ResetTagStatus()
	{
		byte MaskMem = 1;
		byte[] MaskAdr = new byte[2];
		byte[] MaskData = new byte[100];
		byte MaskLen = 0;
		int SelectAntenna = 0xFFFF;
		byte Target = 0;
		byte ACTION = 0;
		int fCmdRet = 0;
		if (Target == 1)
			ACTION = 4;
		ReaderParameter param = Reader.rrlib.GetInventoryPatameter();
		for (int m = 0; m < 1; m++)
		{
			fCmdRet = Reader.rrlib.SelectCmd(SelectAntenna,param.MaxAntennaNum, (byte)2, (byte)0, MaskMem, MaskAdr, MaskLen, MaskData, (byte)0);
			SystemClock.sleep(5);
		}
		for (int m = 0; m < 1; m++)
		{
			fCmdRet = Reader.rrlib.SelectCmd(SelectAntenna,param.MaxAntennaNum, (byte)3, (byte)0, MaskMem, MaskAdr, MaskLen, MaskData, (byte)0);
			SystemClock.sleep(5);
		}

	}

	public class MsgCallback implements TagCallback {

		@Override
		public void tagCallback(ReadTag arg0) {
			// TODO Auto-generated method stub
			String epc = arg0.epcId.toUpperCase();
			String memid = arg0.memId.toUpperCase();
			String DevName = arg0.DevName;
			InventoryTagMap m;
			Integer findIndex = dtIndexMap.get(epc+","+memid);
			if (findIndex == null) {
				dtIndexMap.put(epc+","+memid,dtIndexMap.size());
				 m = new InventoryTagMap();
				 m.strEPC = epc;
				 m.strMem = arg0.memId;
				 m.phase = arg0.phase_begin;
				 m.Freqkhz = arg0.Freqkhz;
				 m.antenna = 1<<(arg0.antId-1);
				 m.strRSSI = String.valueOf(arg0.rssi);
				 m.nReadCount =1;
				 lsTagList.add(m);
			}
			else
			{
				 m= lsTagList.get(findIndex);
				 m.antenna |= 1<<(arg0.antId-1);
				 m.nReadCount++;
				 m.phase = arg0.phase_begin;
				 m.Freqkhz = arg0.Freqkhz;
				 m.strRSSI = String.valueOf(arg0.rssi);
			}
			mHandler.removeMessages(MSG_UPDATE_LISTVIEW);
			mHandler.sendEmptyMessage(MSG_UPDATE_LISTVIEW);
		}

		@Override
		public int tagCallbackFailed(int reason) {
			// TODO Auto-generated method stub
			return 0;
		}

		@Override
		public int BoxInvenoryCallBack(int i, int i1) {
			return 0;
		}

		@Override
		public void ReadOver() {
			mHandler.removeMessages(MSG_UPDATE_BUTTON);
			mHandler.sendEmptyMessage(MSG_UPDATE_BUTTON);
		}
	};
	
	@Override
	public void onItemClick(AdapterView<?> arg0, View arg1, int position, long arg3) {

	}
	
	@Override
	protected void onPause() {
		// TODO Auto-generated method stub
		super.onPause();
		cancelScan();
	}
	
	@Override
	protected void onDestroy() {
		// TODO Auto-generated method stub
		super.onDestroy();
	}
	
	class MyAdapter extends BaseAdapter{
		
		private Context mContext;
		private List<InventoryTagMap> mList;
		private LayoutInflater layoutInflater;
		
		public MyAdapter(Context context, List<InventoryTagMap> list) {
			mContext = context;
			mList = list;
			layoutInflater = LayoutInflater.from(context);
		}

		@Override
		public int getCount() {
			// TODO Auto-generated method stub
			return mList.size();
		}

		@Override
		public Object getItem(int position) {
			// TODO Auto-generated method stub
			return mList.get(position);
		}

		@Override
		public long getItemId(int arg0) {
			// TODO Auto-generated method stub
			return 0;
		}

		@Override
		public View getView(int position, View view, ViewGroup viewParent) {
			// TODO Auto-generated method stub
			ItemView iv = null;
			if(view == null){
				iv = new ItemView();
				view = layoutInflater.inflate(R.layout.list, null);
				iv.tvId = (TextView)view.findViewById(R.id.id_text);
				iv.tvEpc = (TextView)view.findViewById(R.id.epc_text);
				iv.tvTime = (TextView)view.findViewById(R.id.times_text);
				iv.tvRssi = (TextView)view.findViewById(R.id.rssi_text);
				iv.tvAnt = (TextView)view.findViewById(R.id.ant_text);
				iv.tvPhase = (TextView)view.findViewById(R.id.phase_text);
				iv.tvFreq = (TextView)view.findViewById(R.id.freq_text);
				view.setTag(iv);
			}else{
				iv = (ItemView)view.getTag();
			}
			String epc = mList.get(position).strEPC;
			String memid = mList.get(position).strMem;
			Integer findIndex = dtIndexMap.get(epc+","+memid);
			if(findIndex!=null)
			{
				iv.tvId.setText(String.valueOf(findIndex+1));
				if(memid==null||memid.length()==0)
					iv.tvEpc.setText(epc);
				else
					iv.tvEpc.setText(epc+","+memid);
				iv.tvTime.setText(String.valueOf(mList.get(position).nReadCount));
				iv.tvRssi.setText(mList.get(position).strRSSI);

				int ant = mList.get(position).antenna;
				String str = Integer.toBinaryString(ant);
				String temp = str;
				for(int m=0;m<MaxAntennaNum-str.length();m++)
				{
					temp="0"+temp;
				}
				iv.tvAnt.setText(temp);
				iv.tvFreq.setText(mList.get(position).Freqkhz+"");
				int phase = mList.get(position).phase;
				java.text.DecimalFormat   df= new   java.text.DecimalFormat("#.###");
				String temps = df.format(phase*0.087%180);
				iv.tvPhase.setText(temps);
			}
		
			return view;
		}
		
		public class ItemView{
			TextView tvId;
			TextView tvEpc;
			TextView tvTime;
			TextView tvRssi;
			TextView tvAnt;
			TextView tvPhase;
			TextView tvFreq;
		}
	}
	
	@Override
	public void onItemSelected(AdapterView<?> arg0, View arg1, int position,
			long arg3) {
	}



	@Override
	public void onNothingSelected(AdapterView<?> arg0) {
		// TODO Auto-generated method stub
		
	}
}
