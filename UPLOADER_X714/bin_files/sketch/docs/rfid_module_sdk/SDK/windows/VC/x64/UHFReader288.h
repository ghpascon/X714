#line 1 "/home/gabriel/Desktop/_SMARTX/projects/X714/docs/rfid_module_sdk/SDK/windows/VC/x64/UHFReader288.h"
// 下列 ifdef 块是创建使从 DLL 导出更简单的
// 宏的标准方法。此 DLL 中的所有文件都是用命令行上定义的 UHFREADER288_EXPORTS
// 符号编译的。在使用此 DLL 的
// 任何其他项目上不应定义此符号。这样，源文件中包含此文件的任何其他项目都会将
// UHFREADER288_API 函数视为是从 DLL 导入的，而此 DLL 则将用此宏定义的
// 符号视为是被导出的。
#ifdef UHFREADER288_EXPORTS
#define UHFREADER288_API __declspec(dllexport)
#else
#define UHFREADER288_API __declspec(dllimport)
#endif

// 此类是从 UHFReader288.dll 导出的
class UHFREADER288_API CUHFReader288 {
public:
	CUHFReader288(void);
	// TODO: 在此添加您的方法。
};

#include "Reader.h"

#ifdef __cplusplus
extern "C" {
#endif
	UHFREADER288_API void InitRFIDCallBack(pRFIDCallBack pUIDback,BOOL isBackUID,int FrmHandle);
	UHFREADER288_API int CloseNetPort(int FrmHandle);
	UHFREADER288_API int OpenNetPort(int Port,
		LPCTSTR IPaddr,
		BYTE*ComAdr,
		int *Frmhandle);
	UHFREADER288_API int OpenUSBPort(BYTE *address,int* FrmHandle);
	UHFREADER288_API int CloseUSBPort(int FrmHandle);
	UHFREADER288_API int CloseComPort();

	UHFREADER288_API int CloseSpecComPort(int FrmHandle);

	UHFREADER288_API int GetReaderInformation(BYTE* ComAdr,				//读写器地址		
		BYTE* VersionInfo,			//软件版本
		BYTE* ReaderType,				//读写器型号
		BYTE* TrType,		//支持的协议
		BYTE* dmaxfre,           //当前读写器使用的最高频率
		BYTE* dminfre,           //当前读写器使用的最低频率
		BYTE* powerdBm,             //读写器的输出功率
		BYTE* ScanTime,
		BYTE*Ant,
		BYTE*BeepEn,
		BYTE*OutputRep,
		BYTE*CheckAnt,
		int FrmHandle);//最大询查时间

	UHFREADER288_API int OpenComPort(int port,
		BYTE *address,
		BYTE baud,
		int* FrmHandle);

	UHFREADER288_API int AutoOpenComPort(int *port,
		BYTE *address,
		BYTE baud,
		int *FrmHandle);

	UHFREADER288_API int Inventory_G2(BYTE *address,
		BYTE QValue,
		BYTE Session,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		BYTE MaskFlag,
		BYTE AdrTID,
		BYTE LenTID,
		BYTE TIDFlag,
		BYTE Target,
		BYTE InAnt,
		BYTE Scantime,
		BYTE FastFlag,
		BYTE *pEPCList,
		BYTE *Ant,
		int *Totallen,		
		int *CardNum,
		int FrmHandle);


	UHFREADER288_API int Fast_EPC_Inventory_G2(BYTE *address,
		BYTE QValue,
		BYTE Session,
		BYTE Target,
		BYTE ScanTime,
		BYTE *Ant,
		BYTE *pEPCList, 
		int *Totallen,		
		int *CardNum,
		int FrmHandle);
	UHFREADER288_API int InventoryMix_G2(BYTE *address,
		BYTE QValue,
		BYTE Session,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		BYTE MaskFlag,
		BYTE ReadMem,
		BYTE *ReadAdr,
		BYTE ReadLen,
		BYTE *Psd,
		BYTE Target,
		BYTE InAnt,
		BYTE Scantime,
		BYTE FastFlag,///////////////
		BYTE *pEPCList,
		BYTE *Ant,
		int *Totallen,		
		int *CardNum,
		int FrmHandle);

	UHFREADER288_API int InventoryExtMix_G2(unsigned char *address,
		unsigned char QValue,
		unsigned char Session,
		unsigned char ParamCount,
		unsigned char *param,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char MaskFlag,
		unsigned char *Psd,
		unsigned char Target,
		unsigned char InAnt,
		unsigned char Scantime,
		unsigned char FastFlag,///////////////
		unsigned char *pEPCList,
		unsigned char *Ant,
		int *Totallen,		
		int *CardNum,
		int FrmHandle);



	UHFREADER288_API int Inventory_EPC_G2(BYTE *address,
		BYTE MatchType,
		BYTE *MatchLen,
		BYTE *MatchOffset,
		BYTE *EPCData,///////////////
		BYTE *pEPCList,
		BYTE *Ant,
		int *Totallen,		
		int *CardNum,
		int FrmHandle)	;

	UHFREADER288_API int Inventory_QT_G2(BYTE *address,
		BYTE QValue,
		BYTE Session,
		BYTE Target,
		BYTE InAnt,///////////////
		BYTE Scantime,
		BYTE FastFlag,
		BYTE *pEPCList,
		BYTE *Ant,
		int *Totallen,		
		int *CardNum,
		int FrmHandle);

	UHFREADER288_API int ReadData_G2(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE Mem,
		BYTE WordPtr,
		BYTE Num,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		BYTE *Data,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int WriteData_G2(BYTE *address,
		BYTE *EPC,
		BYTE WNum,
		BYTE ENum,
		BYTE Mem,
		BYTE WordPtr,
		BYTE *Wdt,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int WriteEPC_G2(BYTE *address,						       
		BYTE *Password,
		BYTE *WriteEPC,
		BYTE ENum,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int KillTag_G2(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE *Killpwd,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int Lock_G2(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE select,
		BYTE setprotect,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int BlockErase_G2(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE Mem,
		BYTE WordPtr,
		BYTE Num,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int SetPrivacyByEPC_G2(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int SetPrivacyWithoutEPC_G2(BYTE *address,
		BYTE *Password,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int ResetPrivacy_G2(BYTE *address,
		BYTE *Password,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int CheckPrivacy_G2(BYTE *address,
		BYTE *readpro,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int EASConfigure_G2(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE *Password,
		BYTE EAS,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int EASAlarm_G2(BYTE *address,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int BlockLock_G2(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE *Password,
		BYTE WrdPointer,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int SingleTagInventory_G2(BYTE *address,
		BYTE* EPC,
		int *EPCLength,		
		int *CardNum,
		int FrmHandle);

	UHFREADER288_API int BlockWrite_G2(BYTE *address,
		BYTE *EPC,
		BYTE WNum,
		BYTE ENum,
		BYTE Mem,
		BYTE WordPtr,
		BYTE *Wdt,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int InventorySingle_6B(BYTE *address,
		BYTE *Ant,
		BYTE* ID_6B,
		int FrmHandle);

	UHFREADER288_API int InventoryMultiple_6B(BYTE *address,
		BYTE Condition,
		BYTE StartAddress,
		BYTE mask,
		BYTE *ConditionContent,
		BYTE *Ant,
		BYTE* ID_6B,
		int *Cardnum,
		int FrmHandle);

	UHFREADER288_API int ReadData_6B(BYTE *address,
		BYTE* ID_6B,
		BYTE StartAddress,
		BYTE Num,
		BYTE *Data,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int WriteData_6B(BYTE *address,
		BYTE *ID_6B,
		BYTE StartAddress,
		BYTE *Writedata,
		BYTE Writedatalen,
		BYTE *writtenbyte,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int Lock_6B(BYTE *address,
		BYTE *ID_6B,
		BYTE StartAddress,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int CheckLock_6B(BYTE *address,
		BYTE *ID_6B,
		BYTE StartAddress,
		BYTE *ReLockState,
		int *Errorcode,
		int FrmHandle)	;

	UHFREADER288_API int SetRegion(BYTE *address,
		BYTE dmaxfre,
		BYTE dminfre,
		int FrmHandle);

	UHFREADER288_API int SetAddress(BYTE *address,
		BYTE ComAdrData,
		int FrmHandle);

	UHFREADER288_API int SetInventoryScanTime(BYTE *address,
		BYTE ScanTime,
		int FrmHandle);

	UHFREADER288_API int InSelfTestMode(BYTE *address,
		BOOL IsSelfTestMode,
		int FrmHandle);

	UHFREADER288_API int SetBaudRate(BYTE *address,
		BYTE baud,
		int FrmHandle);

	UHFREADER288_API int SetDAC(BYTE *address,
		BYTE DACdata,
		int FrmHandle);

	UHFREADER288_API int GetDAC(BYTE *address,
		BYTE *DACdata,
		int FrmHandle);

	UHFREADER288_API int CheckPowerParameter(BYTE *address,
		BYTE *code,
		int FrmHandle);

	UHFREADER288_API int SolidifyDACandPowerlist(BYTE *address,
		BYTE *dBm_list,
		BYTE *code,
		int FrmHandle);

	UHFREADER288_API int GetStartInformation(BYTE *address,
		BYTE *FreE,
		BYTE *addrE,
		BYTE *scnE,
		BYTE *xpwrE,
		BYTE *wgE,
		BYTE *xRreadModeE,
		BYTE *xModeParaE,
		BYTE *xbpsE,
		BYTE *xEasAccuE,
		int FrmHandle);

	UHFREADER288_API int SetRfPower(BYTE *address,
		BYTE PowerDbm,
		int FrmHandle);

	UHFREADER288_API int RfOutput(BYTE *address,
		BYTE OnOff,
		int FrmHandle);

	UHFREADER288_API int DeleteRfOutput(BYTE *address,
		BYTE *Reinfo,
		int FrmHandle);

	UHFREADER288_API int BuzzerAndLEDControl(BYTE *address,
		BYTE AvtiveTime,
		BYTE SilentTime,
		BYTE Times,
		int FrmHandle);

	UHFREADER288_API int SetWorkMode(BYTE *address,
		BYTE Read_mode,
		int FrmHandle);

	UHFREADER288_API int GetSystemParameter(BYTE *address,
		BYTE *Read_mode,
		BYTE *Accuracy,
		BYTE *RepCondition,
		BYTE *RepPauseTime,
		BYTE *ReadPauseTim,
		BYTE *TagProtocol,
		BYTE *MaskMem,
		BYTE *MaskAdr,
		BYTE *MaskLen,
		BYTE *MaskData,
		BYTE *TriggerTime,
		BYTE *AdrTID,
		BYTE *LenTID,
		int FrmHandle);

	UHFREADER288_API int SetEASSensitivity(BYTE *ComAdr,
		BYTE Accuracy,
		int FrmHandle);

	UHFREADER288_API int SetTriggerTime(BYTE *ComAdr,
		BYTE TriggerTime,
		int FrmHandle);

	UHFREADER288_API int SetMask(BYTE *ComAdr,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		int FrmHandle);

	UHFREADER288_API int SetResponsePamametersofAuto_runningMode(BYTE *ComAdr,
		BYTE RepCondition,
		BYTE RepPauseTime,
		int FrmHandle);

	UHFREADER288_API int SetInventoryInterval(BYTE *ComAdr,
		BYTE ReadPauseTim,
		int FrmHandle);

	UHFREADER288_API int SelectTagType(BYTE *ComAdr,
		BYTE TagProtocol,
		int FrmHandle);

	UHFREADER288_API int SetAntennaMultiplexing(BYTE *ComAdr,
		BYTE Ant,
		int FrmHandle);

	UHFREADER288_API int SetBeepNotification(BYTE *ComAdr,
		BYTE BeepEn,
		int FrmHandle);

	UHFREADER288_API int SetReal_timeClock(BYTE *ComAdr,
		BYTE *paramer,
		int FrmHandle);

	UHFREADER288_API int GetTime(BYTE *ComAdr,
		BYTE *paramer,
		int FrmHandle);

	UHFREADER288_API int GetTagBufferInfo(BYTE *ComAdr,
		BYTE *Data,
		int *dataLength,
		int FrmHandle);

	UHFREADER288_API int ClearTagBuffer(BYTE *ComAdr,
		int FrmHandle);

	UHFREADER288_API int SetRelay(BYTE *ComAdr,
		BYTE RelayTime,
		int FrmHandle);

	UHFREADER288_API int SetRevDelay(BYTE *ComAdr,
		BYTE RevDelay,
		int FrmHandle);

	UHFREADER288_API int GetRevDelay(BYTE *ComAdr,
		BYTE *RevDelay,
		int FrmHandle);

	UHFREADER288_API int GetGPIOStatus(BYTE *ComAdr,
		BYTE *OutputPin,
		int FrmHandle);

	UHFREADER288_API int SetGPIO(BYTE *ComAdr,
		BYTE OutputPin,
		int FrmHandle);

	UHFREADER288_API int SetNotificationPulseOutput(BYTE *ComAdr,
		BYTE OutputRep,
		int FrmHandle);

	UHFREADER288_API int ReadActiveModeData(BYTE * ScanModeData,
		int *ValidDatalength,
		int FrmHandle);

	UHFREADER288_API int SetTIDParameter(BYTE *address,
		BYTE AdrTID,
		BYTE LenTID,
		int FrmHandle);

	UHFREADER288_API int ChangeATMode(BYTE *address,
		BYTE ATMode,
		int FrmHandle);

	UHFREADER288_API int TransparentCMD(BYTE *ComAdr,
		BYTE timeout,
		BYTE nlen,
		BYTE *cmddata,
		BYTE *recvLen,
		BYTE *recvdata,
		int FrmHandle);

	UHFREADER288_API int SetSeriaNo(BYTE *address,
		BYTE* SeriaNo,
		int FrmHandle);

	UHFREADER288_API int GetSeriaNo(BYTE *address,
		BYTE* SeriaNo,
		int FrmHandle);

	UHFREADER288_API int EnableTestFreq(BYTE *address,
		BYTE* TestFreq,
		BYTE GainIndex,
		int FrmHandle);

	UHFREADER288_API int GetADValue(BYTE *address,
		BYTE nFlag,
		BYTE* ADValue,
		int FrmHandle);

	UHFREADER288_API int SetAValue(BYTE *address,
		BYTE nFlag,
		BYTE* A1,
		BYTE* A0,
		int FrmHandle);

	UHFREADER288_API int AutoTable(BYTE *address,
		int FrmHandle);

	UHFREADER288_API int AutoOffset(BYTE *address,
		int FrmHandle);

	UHFREADER288_API int GetAdjustPara(BYTE *address,
		BYTE *data,
		int FrmHandle);

	UHFREADER288_API int SetCheckAnt(BYTE *address,
		BYTE CheckAnt,
		int FrmHandle);

	UHFREADER288_API int GetCheckPWR(BYTE *address,
		BYTE *FWDPWR,
		BYTE *REVPWR,
		int FrmHandle);


	UHFREADER288_API int SetTagCustomFunction(BYTE *address,
		BYTE *InlayType,
		int FrmHandle);

	UHFREADER288_API int GetMonza4QTWorkParamter_G2(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		BYTE *QTcontrol,
		int *Errorcode,
		int FrmHandle)	;

	UHFREADER288_API int SetMonza4QTWorkParamter_G2(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE QTcontrol,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		int *Errorcode,
		int FrmHandle);


	UHFREADER288_API int SetCommType(BYTE *address,
		BYTE CommType,
		int FrmHandle);

	UHFREADER288_API int SetDCOffset(BYTE *address,
		BYTE* DCOffset,
		int FrmHandle);

	UHFREADER288_API int SetQS(BYTE *address,
		BYTE Qvalue,
		BYTE Session,
		int FrmHandle);

	UHFREADER288_API int GetQS(BYTE *address,
		BYTE *Qvalue,
		BYTE *Session,
		int FrmHandle);

	UHFREADER288_API int GetModuleVersion(BYTE *address,
		BYTE *Version,
		int FrmHandle);
	UHFREADER288_API int SetFlashRom(BYTE *address,
		int FrmHandle);

	UHFREADER288_API int ExtReadData_G2(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE Mem,
		BYTE *WordPtr,
		BYTE Num,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		BYTE *Data,
		int *Errorcode,
		int FrmHandle)	;

	UHFREADER288_API int ExtWriteData_G2(BYTE *address,
		BYTE *EPC,
		BYTE WNum,
		BYTE ENum,
		BYTE Mem,
		BYTE *WordPtr,
		BYTE *Wdt,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int InventoryBuffer_G2(BYTE *address,
		BYTE QValue,
		BYTE Session,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		BYTE MaskFlag,
		BYTE AdrTID,
		BYTE LenTID,
		BYTE TIDFlag,///////////
		BYTE Target,
		BYTE InAnt,
		BYTE Scantime,
		BYTE FastFlag,///////////////
		int *BufferCount,		
		int *TagNum,
		int FrmHandle);

	UHFREADER288_API int SetSaveLen(BYTE *ComAdr,
		BYTE SaveLen,
		int FrmHandle);
	UHFREADER288_API int GetSaveLen(BYTE *ComAdr,
		BYTE *SaveLen,
		int FrmHandle);
	UHFREADER288_API int ReadBuffer_G2(BYTE *ComAdr,
		int *Totallen,
		int *CardNum,
		BYTE *pEPCList,
		int FrmHandle);
	UHFREADER288_API int ClearBuffer_G2(BYTE *ComAdr,
		int FrmHandle);
	UHFREADER288_API int GetBufferCnt_G2(BYTE *ComAdr,
		int *Count,
		int FrmHandle);
	UHFREADER288_API int SetReadMode(BYTE *ComAdr,
		BYTE ReadMode	,
		int FrmHandle);
	UHFREADER288_API int SetReadParameter(BYTE *ComAdr,
		BYTE *Parameter,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		BYTE MaskFlag,
		BYTE AdrTID,
		BYTE LenTID,
		BYTE TIDFlag,///////////
		int FrmHandle);
	UHFREADER288_API int GetReadParameter(BYTE *ComAdr,
		BYTE *Parameter,
		int FrmHandle);
	UHFREADER288_API int WriteRfPower(BYTE *address,
		BYTE PowerDbm,
		int FrmHandle);

	UHFREADER288_API int ReadRfPower(BYTE *address,
		BYTE *PowerDbm,
		int FrmHandle);

	UHFREADER288_API int RetryTimes(BYTE *address,
		BYTE *Times,
		int FrmHandle);



	UHFREADER288_API int GetTMP_G2(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE WordPtr,
		BYTE WaitTime,
		BYTE *Data,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int ConfigAntNum(BYTE *address,
		BYTE *AntNum,
		int FrmHandle);

	UHFREADER288_API int SetUserPwd(BYTE *address,
		BYTE *UserPwd,
		int FrmHandle);

	UHFREADER288_API int GetUserPwd(BYTE *address,
		BYTE *UserPwd,
		int FrmHandle);//
	UHFREADER288_API int SetUTCTime(BYTE *address,
		BYTE *UTCTime,
		int FrmHandle);
	UHFREADER288_API int GetEMTmpData(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE SendUID,
		BYTE NewSample,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		BYTE *UID,
		BYTE *SenserData,
		BYTE *UTC,
		int *Errorcode,
		int FrmHandle);
	UHFREADER288_API int GetSPI(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE SPICmdSize,
		BYTE SPIResSize,
		BYTE SPISclk,
		BYTE SPIInitDelay,
		BYTE SPIInterval,
		BYTE* SPICmd,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		BYTE *SPIResData,
		int *Errorcode,
		int FrmHandle);
	UHFREADER288_API int ResetAlarm(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE *Password,
		BYTE MaskMem,
		BYTE *MaskAdr,
		BYTE MaskLen,
		BYTE *MaskData,
		int *Errorcode,
		int FrmHandle);
	UHFREADER288_API int SetCarrierTime(BYTE *address,
		BYTE *CarrierTime,
		int FrmHandle);
	UHFREADER288_API int SecondIdentify(BYTE *address,
		BYTE *Token1,
		BYTE *Token2,
		BYTE *Handle,
		int FrmHandle);
	UHFREADER288_API int FirstIdentify(BYTE *address,
		BYTE *RT,
		int FrmHandle);
	UHFREADER288_API int QueryAndIdentify(BYTE *address,
		BYTE *EPC,
		BYTE ENum,
		BYTE *EPCLen,
		BYTE *NewEPC,
		BYTE *RSSI,
		BYTE *KI,
		BYTE *TID,
		int FrmHandle);
	UHFREADER288_API int SetHeartBeatTime(BYTE *address,
		BYTE *HeartBeatTime,
		int FrmHandle);
	UHFREADER288_API int SetFTime(BYTE *address,
		BYTE FTime,
		int FrmHandle);
	UHFREADER288_API int GetFTime(BYTE *address,
		BYTE* FTime,
		int FrmHandle);
	UHFREADER288_API int SetDRM(BYTE *address,
		BYTE DRM,
		int FrmHandle);
	UHFREADER288_API int GetDRM(BYTE *address,
		BYTE* DRM,
		int FrmHandle);

	UHFREADER288_API int SetAntennaA12(BYTE *ComAdr,
		BYTE SetOnce,
		BYTE AntCfg1,
		BYTE AntCfg2,
		int FrmHandle);

	UHFREADER288_API int OptAntenna(unsigned char *ComAdr,
									   unsigned char opt,
									   unsigned char SetOnce,
									   unsigned char *AntCfg,int FrmHandle);

	UHFREADER288_API int GetReaderTemperature(BYTE *address,
		BYTE* PlusMinus,
		BYTE* Temperature,
		int FrmHandle);

	UHFREADER288_API int MeasureReturnLoss(BYTE *address,
		BYTE* TestFreq,
		BYTE Ant,
		BYTE*ReturnLoss,
		int FrmHandle);
	
	UHFREADER288_API int StopImmediately(BYTE *address,int FrmHandle);

	UHFREADER288_API int Untraceable_G2(unsigned char *address,
										unsigned char *EPC,
										unsigned char ENum,
										unsigned char UFlag,
										unsigned char EPCHide,
										unsigned char NewEPCLen,
										unsigned char TIDHide,
										unsigned char UserHide,
										unsigned char Range,
										unsigned char *Password,
										unsigned char MaskMem,
										unsigned char *MaskAdr,
										unsigned char MaskLen,
										unsigned char *MaskData,
										int *Errorcode,
										int FrmHandle);
	UHFREADER288_API int SetRfPowerByAnt(unsigned char *address,unsigned char* PowerDbm,int FrmHandle);
	UHFREADER288_API int GetRfPowerByAnt(unsigned char *address,unsigned char* PowerDbm,int FrmHandle);
	UHFREADER288_API int Inventory_FastBID_NXP(unsigned char *address,
								unsigned char QValue,
								unsigned char Session,
								unsigned char Target,
								unsigned char InAnt,
								unsigned char Scantime,
								unsigned char FastFlag,
								unsigned char *pEPCList,
								unsigned char *Ant,
								int *Totallen,		
								int *CardNum,int FrmHandle);

	UHFREADER288_API int Inventory_FastTID_NXP(unsigned char *address,
								unsigned char QValue,
								unsigned char Session,
								unsigned char Target,
								unsigned char InAnt,
								unsigned char Scantime,
								unsigned char FastFlag,
								unsigned char *pEPCList,
								unsigned char *Ant,
								int *Totallen,		
								int *CardNum,int FrmHandle);
	UHFREADER288_API int SetPowerMode(unsigned char *address,
		unsigned char* PowerMode,int FrmHandle);
	UHFREADER288_API int SetFilterTime(unsigned char *address,
		unsigned char FilterTime,int FrmHandle);
	UHFREADER288_API int GetFilterTime(unsigned char *address,
		unsigned char* FilterTime,int FrmHandle);

	UHFREADER288_API int GetTagTemperature(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char WordPtr,
		unsigned char WaitTime,
		unsigned char ReadWordPtr,
		unsigned char ReadWordCnt,
		unsigned char ReadWordFlag,
		unsigned char *Data,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int GetTagTemperatureByTime(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char WordPtr,
		unsigned char WaitTime,
		unsigned char* tTime,
		unsigned char ReadWordPtr,
		unsigned char ReadWordCnt,
		unsigned char ReadWordFlag,
		unsigned char *Data,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int Inventory_Temperature(unsigned char *address,
		unsigned char ENum,
		unsigned char *EPC,
		unsigned char SelTarget,
		unsigned char SelAction,
		unsigned char WaitTime,
		unsigned char QValue,
		unsigned char Session,
		unsigned char Target,
		unsigned char inAnt,
		unsigned char Scantime,
		unsigned char *pEPCList,
		unsigned char *Ant,
		int *Totallen,		
		int *CardNum,
		int FrmHandle);

	UHFREADER288_API int Inventory_Temperature_ltu32(unsigned char *address,
		unsigned char ENum,
		unsigned char *EPC,
		unsigned char SelTarget,
		unsigned char SelAction,
		unsigned char WaitTime,
		unsigned char QValue,
		unsigned char Session,
		unsigned char Target,
		unsigned char inAnt,
		unsigned char Scantime,
		unsigned char *pEPCList,
		unsigned char *Ant,
		int *Totallen,		
		int *CardNum,
		int FrmHandle);

	UHFREADER288_API int Inventory_Temperature_Ast010(unsigned char *address,
		unsigned char QValue,
		unsigned char Session,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char MaskFlag,
		unsigned char Target,
		unsigned char InAnt,
		unsigned char Scantime,
		unsigned char FastFlag,
		unsigned char *pEPCList,
		unsigned char *Ant,
		int *Totallen,		
		int *CardNum,int FrmHandle);


	UHFREADER288_API int Inventory_GB(unsigned char *address,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char MaskFlag,
		unsigned char InAnt,
		unsigned char Scantime,
		unsigned char FastFlag,
		unsigned char *pEPCList,
		unsigned char *Ant,
		int *Totallen,		
		int *CardNum,
		int FrmHandle);

	UHFREADER288_API int InventoryMix_GB(unsigned char *address,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char MaskFlag,
		unsigned char ReadMem,
		unsigned char *ReadAdr,
		unsigned char ReadLen,
		unsigned char *Psd,
		unsigned char InAnt,
		unsigned char Scantime,
		unsigned char FastFlag,///////////////
		unsigned char *pEPCList,
		unsigned char *Ant,
		int *Totallen,		
		int *CardNum,
		int FrmHandle);

	UHFREADER288_API int ReadData_GB(unsigned char *address,
		unsigned char *TagID,
		unsigned char TNum,
		unsigned char ReadMem,
		unsigned char *WordPtr,
		unsigned char WordNum,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char *Data,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int WriteData_GB(unsigned char *address,
		unsigned char *TagID,
		unsigned char WNum,
		unsigned char TNum,
		unsigned char WMem,
		unsigned char *WordPtr,
		unsigned char *Wdt,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int BlockErase_GB(unsigned char *address,
		unsigned char *EPC,
		unsigned char TNum,
		unsigned char EMem,
		unsigned char *WordPtr,
		unsigned char *ENum,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int Lock_GB(unsigned char *address,
		unsigned char *TagID,
		unsigned char TNum,
		unsigned char LockMem,
		unsigned char Cfg,
		unsigned char Action,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int KillTag_GB(unsigned char *address,
		unsigned char *TagID,
		unsigned char TNum,
		unsigned char *Killpwd,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int Inventory_JB(unsigned char *address,
		unsigned char Algo,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char MaskFlag,
		unsigned char InAnt,
		unsigned char Scantime,
		unsigned char FastFlag,
		unsigned char *pEPCList,
		unsigned char *Ant,
		int *Totallen,		
		int *CardNum,
		int FrmHandle);

	UHFREADER288_API int InventoryMix_JB(unsigned char *address,
		unsigned char Algo,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char MaskFlag,
		unsigned char ReadMem,
		unsigned char *ReadAdr,
		unsigned char ReadLen,
		unsigned char *Psd,
		unsigned char InAnt,
		unsigned char Scantime,
		unsigned char FastFlag,///////////////
		unsigned char *pEPCList,
		unsigned char *Ant,
		int *Totallen,		
		int *CardNum,
		int FrmHandle);

	UHFREADER288_API int ReadData_JB(unsigned char *address,
		unsigned char *TagID,
		unsigned char TNum,
		unsigned char ReadMem,
		unsigned char *WordPtr,
		unsigned char WordNum,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char *Data,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int WriteData_JB(unsigned char *address,
		unsigned char *TagID,
		unsigned char WNum,
		unsigned char TNum,
		unsigned char WMem,
		unsigned char *WordPtr,
		unsigned char *Wdt,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int BlockErase_JB(unsigned char *address,
		unsigned char *EPC,
		unsigned char TNum,
		unsigned char EMem,
		unsigned char *WordPtr,
		unsigned char *ENum,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int Lock_JB(unsigned char *address,
		unsigned char *TagID,
		unsigned char TNum,
		unsigned char LockMem,
		unsigned char Cfg,
		unsigned char Action,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int KillTag_JB(unsigned char *address,
		unsigned char *TagID,
		unsigned char TNum,
		unsigned char *Killpwd,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,
		int FrmHandle);

	UHFREADER288_API int SelectCMD(unsigned char *address,
			  unsigned char ant,
			  unsigned char Session,
			  unsigned char Selaction,
			  unsigned char MaskMem,
			  unsigned char *MaskAdr,
			  unsigned char MaskLen,
			  unsigned char *MaskData,
			  unsigned char Truncate,
			  int FrmHandle);
	UHFREADER288_API int RelayControll(unsigned char *address,
		unsigned char* RelayTime,int FrmHandle);

	UHFREADER288_API int Fd_InitRegfile(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int Fd_ReadReg(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char *RegAddr,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char *Data,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int Fd_WriteReg(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char *RegAddr,
		unsigned char *RegData,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int Fd_ReadMemory(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char *StartAddr,
		unsigned char ReadLen,
		unsigned char *Password,
		unsigned char AuthType,
		unsigned char *AuthPwd,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char *Data,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int Fd_ExtReadMemory(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char *StartAddr,
		unsigned char *ReadLen,
		unsigned char *Password,
		unsigned char AuthType,
		unsigned char *AuthPwd,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char *Data,
		int *RecvLen,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int Fd_WriteMemory(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char *StartAddr,
		unsigned char WriteLen,
		unsigned char *WriteData,
		unsigned char *Password,
		unsigned char AuthType,
		unsigned char *AuthPwd,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int Fd_GetTemperature(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char MeaType,
		unsigned char ResultSel,
		unsigned char FieldChkEn,
		unsigned char EPStorageEn,
		unsigned char UserBlockAddr,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char *Temp,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int Fd_StartLogging(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char* StartDelay,
		unsigned char* VdetStep,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int Fd_StopLogging(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char *Password,
		unsigned char *StopPwd,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int Fd_OP_Mode_Chk(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char RefreshCfg,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char *ModeStatus,
		int *Errorcode,int FrmHandle);


	UHFREADER288_API int Fd_LedCtr(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char LedCtrl,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int Fd_DeepSleep(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int SelectCmdWithCarrier(unsigned char *address,
		unsigned char ant,
		unsigned char Session,
		unsigned char Selaction,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char Truncate,
		unsigned char CarrierTime,int FrmHandle);
	UHFREADER288_API int CheckSense(unsigned char* sense);
	UHFREADER288_API float GetTemperature(unsigned char* sense,unsigned char* adj);
	UHFREADER288_API int SetProfile(unsigned char *address,
		unsigned char *Profile,int FrmHandle);
	UHFREADER288_API int SetExtProfile(unsigned char *address,
		unsigned char Opt,
		int *Profile,int FrmHandle);

	UHFREADER288_API int SetReaderPwd(unsigned char *ComAdr,
		unsigned char *Password,int FrmHandle);

	UHFREADER288_API int GetReaderPwd(unsigned char *ComAdr,
		unsigned char *Password,int FrmHandle);

	UHFREADER288_API int GetBxTagTemperature(unsigned char *ComAdr,
		unsigned char ENum, 
		unsigned char *EPC, 
		unsigned char *TempData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int YL_GetTempData(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char *Data,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int YL_LED_Controll(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char Mode,
		unsigned char CarrTime,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int ON_GetTempData(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char *Data,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int Fast_switch_ant_inventory(unsigned char *address,unsigned char AntA,unsigned char StayA,
		unsigned char AntB,unsigned char StayB,
		unsigned char AntC,unsigned char StayC,
		unsigned char AntD,unsigned char StayD,
		unsigned char Interval,
		unsigned char Repeat,int FrmHandle);

	UHFREADER288_API int KLW_LED_Controll(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char CarrTime,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int BX_LED_Controll(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char CarrTime,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int SwitchProtocol(unsigned char *address,
		unsigned char *protocol,int FrmHandle);

	UHFREADER288_API int ExtBlockWrite_G2(unsigned char *address,
		unsigned char *EPC,
		unsigned char WNum,
		unsigned char ENum,
		unsigned char Mem,
		unsigned char *WordPtr,
		unsigned char *Wdt,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int SetAntenna(unsigned char *ComAdr,
		unsigned char SetOnce,
		unsigned char AntCfg1,
		unsigned char AntCfg2,
		int FrmHandle);
	UHFREADER288_API int SetAntennaPower(unsigned char *address,
		unsigned char* PowerDbm,int length,int FrmHandle);

	UHFREADER288_API int GetAntennaPower(unsigned char *address,
		unsigned char* PowerDbm,int* length,int FrmHandle);

	UHFREADER288_API int SetDwellTime(unsigned char *address,unsigned char flag,unsigned char FCCOnTime,unsigned char S1Times,int FrmHandle);

	UHFREADER288_API int GetDwellTime(unsigned char *address,unsigned char *FCCOnTime,unsigned char *S1Times,int FrmHandle);

	UHFREADER288_API int SetCfgParameter(unsigned char *address,unsigned char opt,unsigned char cfgNo,unsigned char *cfgData,int len,int FrmHandle);
	UHFREADER288_API int GetCfgParameter(unsigned char *address,unsigned char cfgNo,unsigned char *cfgData,int *len,int FrmHandle);
	UHFREADER288_API int StartRead(unsigned char *address,unsigned char target,int FrmHandle);
	UHFREADER288_API int StopRead(unsigned char *address,int FrmHandle);
	UHFREADER288_API int GetRfidTagData(unsigned char *address,unsigned char *data,int* length,int FrmHandle);
	UHFREADER288_API int SelectCMDByAntenna(unsigned char *address,
			  int Antenna,unsigned char portNum,
			  unsigned char Session,
			  unsigned char Selaction,
			  unsigned char MaskMem,
			  unsigned char *MaskAdr,
			  unsigned char MaskLen,
			  unsigned char *MaskData,
			  unsigned char Truncate,int FrmHandle);
	UHFREADER288_API int SetCustomRegion(unsigned char *address,unsigned char FLAG,unsigned char freSpace,unsigned char freNum,unsigned char *freStart,int FrmHandle);
	UHFREADER288_API int GetCustomRegion(unsigned char *address,unsigned char *freSpace,unsigned char *freNum,unsigned char *freStart,int FrmHandle);
	UHFREADER288_API int SetCalibrationPowerType(unsigned char *address,unsigned char powerType,int FrmHandle);
	UHFREADER288_API int GetModuleDescribe(unsigned char *address,unsigned char *describeInfor,int FrmHandle);
	UHFREADER288_API int SetRegionType(unsigned char *address,unsigned char regionType,int FrmHandle);

	UHFREADER288_API int Find_epc_list_cfg(unsigned char *address,unsigned char opt,unsigned char CardNum,unsigned char *epc,int epclen,int FrmHandle);
	UHFREADER288_API int Find_epc_by_list(unsigned char *address,unsigned char Fixed_Q,int Antenna,int *CardNum,unsigned char *epc,int *epclen,int FrmHandle);
	UHFREADER288_API int SetTempSelect(unsigned char *address,unsigned char TempSelect,int FrmHandle);
	UHFREADER288_API int MutipleAntennaSwitch(unsigned char *address,unsigned char TargetAddr,unsigned char antenna,int FrmHandle);
	UHFREADER288_API int GetModuleDetails(unsigned char *address,unsigned char *Version,unsigned char *mType,unsigned char *Tr_Type,int FrmHandle);
	UHFREADER288_API int SetTriggerLinkageParam(unsigned char *address,unsigned char Action,unsigned char mode,unsigned char mtime,unsigned char RFU,
		unsigned char Union,unsigned char Condition1,unsigned char Condition2,int FrmHandle);
	UHFREADER288_API int GetTriggerLinkageParam(unsigned char *address,unsigned char Action,unsigned char *mode,unsigned char *mtime,unsigned char *RFU,
		unsigned char *Union,unsigned char *Condition1,unsigned char *Condition2,int FrmHandle);
	UHFREADER288_API int SelectCMDByMutipleAntenna(unsigned char *address,
			  unsigned char* Antenna,
			  unsigned char Session,
			  unsigned char Selaction,
			  unsigned char MaskMem,
			  unsigned char *MaskAdr,
			  unsigned char MaskLen,
			  unsigned char *MaskData,
			  unsigned char Truncate,int FrmHandle);

	UHFREADER288_API int SetMacAddr(unsigned char *address,unsigned char* mac,int FrmHandle);
	UHFREADER288_API int GetMacAddr(unsigned char *address,unsigned char* mac,int FrmHandle);
	UHFREADER288_API int ResetReader(unsigned char *address,int FrmHandle);

	UHFREADER288_API int Protected_mode_G2(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char enableflag,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int Authenticate_G2(unsigned char *address,
		unsigned char *EPC,
		unsigned char ENum,
		unsigned char sendRep,
		unsigned char increpLen,
		unsigned char CSI,
		unsigned char MsgLen,
		unsigned char *MsgData,
		unsigned char *Password,
		unsigned char MaskMem,
		unsigned char *MaskAdr,
		unsigned char MaskLen,
		unsigned char *MaskData,
		unsigned char *auth_rep_len,
		unsigned char *auth_rep_data,
		int *Errorcode,int FrmHandle);

	UHFREADER288_API int ExtGetRegion(unsigned char *address,
		unsigned char *Band,
		unsigned char *dmaxfre,
		unsigned char *dminfre,int FrmHandle);

	UHFREADER288_API int ExtSetRegion(unsigned char *address,
		unsigned char FLAG,
		unsigned char Band,
		unsigned char dmaxfre,
		unsigned char dminfre,int FrmHandle);

	UHFREADER288_API int SetGPOParam(unsigned char *address,
		unsigned char Enableflag,
		unsigned char ActiveTime,int FrmHandle);

	UHFREADER288_API int GetGPOParam(unsigned char *address,
		unsigned char* Enableflag,
		unsigned char* ActiveTime,int FrmHandle);


	UHFREADER288_API int SearchWIFI(unsigned char *address,unsigned char *APInfo,int* length,int* Count,int FrmHandle);

	UHFREADER288_API int SetRJ45MacAddr(unsigned char *address,unsigned char *mac,int FrmHandle);
	UHFREADER288_API int GetRJ45MacAddr(unsigned char *address,unsigned char *mac,int FrmHandle);
	UHFREADER288_API int GetWIFIMacAddr(unsigned char *address,unsigned char *mac,int FrmHandle);
	UHFREADER288_API int GetBluetoothMacAddr(unsigned char *address,unsigned char *mac,int FrmHandle);
	UHFREADER288_API int GetBleMacAddr(unsigned char *address,unsigned char *mac,int FrmHandle);
	UHFREADER288_API int RelaysControll(unsigned char *address,unsigned char num,unsigned char status,unsigned char ntime,int FrmHandle);

	UHFREADER288_API int ReadRJ45ConnectStatus(unsigned char *address,unsigned char *rj45state,unsigned char *localIP,unsigned char *subnet,unsigned char *gatewayIp,int FrmHandle);
	UHFREADER288_API int ReadWIFIConnectStatus(unsigned char *address,unsigned char *WIFIstate,unsigned char *localIP,unsigned char *subnet,unsigned char *gatewayIp,int FrmHandle);

	UHFREADER288_API int ChangeToUpdateMode(unsigned char *ComAdr,int FrmHandle);
	UHFREADER288_API int FwUpdate(unsigned char *ComAdr, unsigned char *SRFU,unsigned char *DATA,int FrmHandle);
	UHFREADER288_API int WriteBinData(unsigned char *ComAdr,unsigned char Index,unsigned char len,unsigned char *data,int FrmHandle);
	UHFREADER288_API int CheckCRC32(unsigned char *ComAdr,unsigned char* crc32,int FrmHandle);
	UHFREADER288_API int WriteMark(unsigned char *ComAdr,int FrmHandle);
	UHFREADER288_API int SetWieGandParam(unsigned char *ComAdr,unsigned char WgCfg,unsigned char DataInvl,unsigned char PulWidth,unsigned char PulsInvl,unsigned char OffsetAdr,int FrmHandle);
	UHFREADER288_API int GetWieGandParam(unsigned char *ComAdr,unsigned char *WgCfg,unsigned char *DataInvl,unsigned char *PulWidth,unsigned char *PulsInvl,unsigned char *OffsetAdr,int FrmHandle);
	UHFREADER288_API int SetFilterParam(unsigned char *ComAdr,unsigned char FilterTime,unsigned char MinReadCount,unsigned char MinRssi,int FrmHandle);
	UHFREADER288_API int GetFilterParam(unsigned char *ComAdr,unsigned char *FilterTime,unsigned char *MinReadCount,unsigned char *MinRssi,int FrmHandle);
	UHFREADER288_API int GetGPSInformation(unsigned char *ComAdr,
							unsigned char *NUM_SV,
							unsigned char *GPS_State,
							unsigned char *NorthSouth,
							unsigned char *Latitude_dd,
							unsigned char *Latitude_mm,
							unsigned char *Latitude_mmFraction,
							unsigned char *EastWest,
							unsigned char *Longitude_dd,
							unsigned char *Longitude_mm,
							unsigned char *Longitude_mmFraction,
							unsigned char *Date_Year,
							unsigned char *Date_Month,
							unsigned char *Date_Day,
							unsigned char *UTC_hh,
							unsigned char *UTC_mm,
							unsigned char *UTC_ss,int FrmHandle);

	UHFREADER288_API int Get4GConnectStatus(unsigned char *ComAdr,unsigned char *State4G,unsigned char *RSSI,
						  unsigned char *IMEILen,unsigned char *IMEI,
						  unsigned char *IMSILen,unsigned char *IMSI,
						  unsigned char *ICCIDLen,unsigned char *ICCID,int FrmHandle);

	UHFREADER288_API int Set4GRemoteServerInformation(unsigned char *ComAdr,
						  unsigned char ServerAddrLen,unsigned char *ServerAddr,
						  int ServerPort,int FrmHandle);

	UHFREADER288_API int Get4GRemoteServerInformation(unsigned char *ComAdr,
						  unsigned char *ServerAddrLen,unsigned char *ServerAddr,
						  int *ServerPort,int FrmHandle);

	UHFREADER288_API int SetHeartBeatAndDeviceName(unsigned char *ComAdr,
						  unsigned char *HeartBeat,unsigned char Dnlen,
						  unsigned char *deviceName,int FrmHandle);

	UHFREADER288_API int GetHeartBeatAndDeviceName(unsigned char *ComAdr,
						  unsigned char *HeartBeat,unsigned char* Dnlen,
						  unsigned char *deviceName,int FrmHandle);
	UHFREADER288_API int GetMuxAntennaGroup(unsigned char *ComAdr,unsigned char *ANTS,unsigned char *GroupNumber,int FrmHandle);
	UHFREADER288_API int SetMuxAntenna(unsigned char *ComAdr,unsigned char ANTS,unsigned char *ANTState,int FrmHandle);
	UHFREADER288_API int PositionAntenna(unsigned char *ComAdr,unsigned char ANTS,unsigned char *ANTState,int FrmHandle);
	UHFREADER288_API int Measure_AS3213T_G2(unsigned char *address,
		unsigned char ENum,unsigned char *EPC,unsigned char Psd[4],
		unsigned char InAnt,
		unsigned char *tagTemp,	
		int *tagCardNum,int FrmHandle);

	UHFREADER288_API int GetEx10Version(unsigned char *address,unsigned char* TVersion,unsigned char *Ex10Type,int FrmHandle);


	UHFREADER288_API int InventoryExt_G2(unsigned char *address,
		unsigned char QValue,
		unsigned char Session,
		unsigned char Target,
		unsigned char InAnt,
		unsigned char Scantime,
		unsigned short Option,
		unsigned short Metadata,
		unsigned char MaskMem,
		unsigned char* MaskAdr,
		unsigned char MaskLen,
		unsigned char* MaskData,
		unsigned char ReadMem,
		unsigned char* ReadAdr,
		unsigned char ReadLen,
		unsigned char* Pwd,
		unsigned char *TagList,
		int *listLen,
		int *TagNum,
		int FrmHandle);

	int MarginRead_G2(BYTE *ComAddr, 
		unsigned char *EPC, 
		unsigned char ENum, 
		unsigned char Mem, 
		unsigned char* WordPtr, 
		unsigned char MatchLength, 
		unsigned char *MatchData,
		unsigned char *Password, 
		unsigned char MaskMem, 
		unsigned char *MaskAdr, 
		unsigned char MaskLen, 
		unsigned char *MaskData, 
		int *Errorcode,
		int FrmHandle);


#ifdef __cplusplus
}
#endif
