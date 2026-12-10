using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Linq;
using System.Text;
using System.Windows.Forms;
using UHF;
namespace UHFReader288Demo
{
    public partial class ParamSetting : Form
    {
        public ParamSetting()
        {
            InitializeComponent();
        }
        byte ComAddr;
        int FrmHandle;

        public string[] Ex10Profile = { "1:  PR_ASK, pie: 2.0, tari_us: 7.5, lf_khz: 640, M: 2",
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
                                    "4123:PR_ASK,pie: 2.0, tari_us: 20.0,lf_khz: 320, BPSK2",
                                    "4124:PR_ASK,pie: 2.0, tari_us: 7.5, lf_khz: 640, BPSK2",
                                    "4141:PR_ASK,pie: 2.0, tari_us: 20.0,lf_khz: 320, BPSK4",
                                    "4146:PR_ASK,pie: 2.0, tari_us: 20.0,lf_khz: 250, BPSK4",
                                    "4148:PR_ASK,pie: 1.5, tari_us: 7.5, lf_khz: 640, BPSK4",
                                    "4185:PR_ASK,pie: 2.0, tari_us: 20.0,lf_khz: 160, BPSK8",
                                  };



        private void button1_Click(object sender, EventArgs e)
        {
            byte opt = 0x01;
            if (checkBox1.Checked) opt = 0x00;
            else opt = 0x01;
            byte cfgNum = 0x09;
            byte[] data = new byte[256];
            int len = 2;
            data[0] = (byte)com_MQ.SelectedIndex;
            if (checkBox2.Checked) data[0] |= 0x10;
            byte Session = (byte)com_MS.SelectedIndex;
            if (Session == 4)
                Session = 254;
            else if (Session == 5)
                Session = 253;
            else if (Session == 6)
                Session = 128;
            else if (Session == 7)
                Session = 252;
            data[1] = Session;
            int fCmdRet = RWDev.SetCfgParameter(ref ComAddr, opt, cfgNum, data, len, FrmHandle);
            if (fCmdRet==0)
            {
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Set success";
            }
            else
            {
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Set failed";
            }
        }

        private void ParamSetting_Load(object sender, EventArgs e)
        {
            FrmHandle = Form1.frmcomportindex;
            ComAddr = Form1.fComAdr;
            com_MQ.SelectedIndex = 6;
            com_MS.SelectedIndex = 1;

            for (int pt = 0; pt < Ex10Profile.Length; pt++)
            {
                string strPro = Ex10Profile[pt];
                com_profile1.Items.Add(strPro);
                com_profile2.Items.Add(strPro);
                com_profile3.Items.Add(strPro);
            }

            button2_Click(null, null);
            button3_Click(null, null);
            button5_Click(null, null);
            button7_Click(null, null);
        }

        private void button2_Click(object sender, EventArgs e)
        {
            byte cfgNum = 0x09;
            byte[] data = new byte[256];
            int len = 0;
            int fCmdRet = RWDev.GetCfgParameter(ref ComAddr, cfgNum, data,ref len, FrmHandle);
            if (fCmdRet == 0)
            {
                com_MQ.SelectedIndex = data[0] & 0x0F;
                if ((data[0] & 0x10) > 0)
                {
                    checkBox2.Checked = true;
                }
                else
                {
                    checkBox2.Checked = false;
                }
                if (data[1] < 4)
                    com_MS.SelectedIndex = data[1];
                else if (data[1] == 254)
                    com_MS.SelectedIndex = 4;
                else if (data[1] == 253)
                    com_MS.SelectedIndex = 5;
                else if (data[1] == 128)
                    com_MS.SelectedIndex = 6;
                else if (data[1] == 252)
                    com_MS.SelectedIndex = 7;

                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Read success";
            }
            else
            {
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Read failed";
            }
        }

        private void button4_Click(object sender, EventArgs e)
        {
            byte opt = 0x01;
            if (checkBox1.Checked) opt = 0x00;
            else opt = 0x01;
            byte cfgNum = 0x0A;
            byte[] data = new byte[256];
            int len = 2;
            data[0] = Convert.ToByte(txt_mtidaddr.Text,16);
            data[1] = Convert.ToByte(txt_Mtidlen.Text, 16);
            int fCmdRet = RWDev.SetCfgParameter(ref ComAddr, opt, cfgNum, data, len, FrmHandle);
            if (fCmdRet == 0)
            {
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Set success";
            }
            else
            {
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Set failed";
            }
        }

        private void button3_Click(object sender, EventArgs e)
        {
            byte cfgNum = 0x0A;
            byte[] data = new byte[256];
            int len = 0;
            int fCmdRet = RWDev.GetCfgParameter(ref ComAddr, cfgNum, data, ref len, FrmHandle);
            if (fCmdRet == 0)
            {
                txt_mtidaddr.Text = Convert.ToString(data[0],16).PadLeft(2,'0');
                txt_Mtidlen.Text = Convert.ToString(data[1], 16).PadLeft(2, '0');
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Read success";
            }
            else
            {
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Read failed";
            }
        }

        private void button6_Click(object sender, EventArgs e)
        {
            byte opt = 0x01;
            if (checkBox1.Checked) opt = 0x00;
            else opt = 0x01;
            byte cfgNum = 0x0B;
            byte[] data = new byte[256];
            int len = 0;
            if (RBM_EPC.Checked)
                data[len] = 1;
            else if (RBM_TID.Checked)
                data[len] = 2;
            else if (RBM_USER.Checked)
                data[len] = 3;
            len++;
            int MaskAddr = Convert.ToInt32(txt_Maddr.Text, 16);
            data[len] = (byte)(MaskAddr >> 8);
            len++;
            data[len] = (byte)(MaskAddr & 255);
            len++;
            int MaskLen = Convert.ToInt32(txt_Mlen.Text, 16);
            data[len] = (byte)MaskLen;
            len++;
            int datalen = (byte)((MaskLen + 7) / 8);
            byte[] MaskData = RWDev.HexStringToByteArray(txt_Mdata.Text);
            if (MaskData!=null && MaskData.Length < datalen) return;
            if (MaskData!=null)
                Array.Copy(MaskData, 0, data, len, datalen);
            len += datalen;
            int fCmdRet = RWDev.SetCfgParameter(ref ComAddr, opt, cfgNum, data, len, FrmHandle);
            if (fCmdRet == 0)
            {
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Set success";
            }
            else
            {
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Set failed";
            }
        }

        private void button5_Click(object sender, EventArgs e)
        {
            byte cfgNum = 0x0B;
            byte[] data = new byte[256];
            int len = 0;
            int fCmdRet = RWDev.GetCfgParameter(ref ComAddr, cfgNum, data, ref len, FrmHandle);
            if (fCmdRet == 0)
            {
                if (data[0] == 1)
                    RBM_EPC.Checked = true;
                else if(data[0] == 2)
                    RBM_TID.Checked = true;
                else if(data[0] == 3)
                    RBM_USER.Checked = true;
                txt_Maddr.Text = Convert.ToString(data[1] * 256 + data[2], 16).PadLeft(4, '0');

                txt_Mlen.Text = Convert.ToString(data[3], 16).PadLeft(2, '0');
                if (data[3]>0)
                {
                    byte[] daw = new byte[len-4];
                    Array.Copy(data, 4, daw, 0, daw.Length);
                    txt_Mdata.Text = RWDev.ByteArrayToHexString(daw);
                }
                else
                {
                    txt_Mdata.Text = "";
                }
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Read success";
            }
            else
            {
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Read failed";
            }
        }

        private void button8_Click(object sender, EventArgs e)
        {
            if (com_profile1.Text.Length == 0 || com_profile2.Text.Length == 0 || com_profile3.Text.Length == 0)
            {
                return;
            }
            string strPro1 = com_profile1.Text;
            string[] file1 = strPro1.Split(':');
            int ExtProfile1 = Convert.ToInt32(file1[0], 10);

            string strPro2 = com_profile2.Text;
            string[] file2 = strPro2.Split(':');
            int ExtProfile2 = Convert.ToInt32(file2[0], 10);


            string strPro3 = com_profile3.Text;
            string[] file3 = strPro3.Split(':');
            int ExtProfile3 = Convert.ToInt32(file3[0], 10);

            byte opt = 0x01;
            if (checkBox1.Checked) opt = 0x00;
            else opt = 0x01;
            byte cfgNum = 0x1F;
            byte[] data = new byte[256];
            int len = 6;
            data[0] = (byte)(ExtProfile1 >> 8);
            data[1] = (byte)(ExtProfile1);

            data[2] = (byte)(ExtProfile2 >> 8);
            data[3] = (byte)(ExtProfile2);

            data[4] = (byte)(ExtProfile3 >> 8);
            data[5] = (byte)(ExtProfile3);


            int fCmdRet = RWDev.SetCfgParameter(ref ComAddr, opt, cfgNum, data, len, FrmHandle);
            if (fCmdRet == 0)
            {
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Set success";
            }
            else
            {
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Set failed";
            }
        }

        private void button7_Click(object sender, EventArgs e)
        {
            byte cfgNum = 0x1F;
            byte[] data = new byte[256];
            int len = 0;
            int fCmdRet = RWDev.GetCfgParameter(ref ComAddr, cfgNum, data, ref len, FrmHandle);
            if (fCmdRet == 0)
            {
                int ExtProfile1 = (data[0] << 8) + data[1];
                int ExtProfile2 = (data[2] << 8) + data[3];
                int ExtProfile3 = (data[4] << 8) + data[5];
                UpdateProfile(ExtProfile1, com_profile1);
                UpdateProfile(ExtProfile2, com_profile2);
                UpdateProfile(ExtProfile3, com_profile3);
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Read success";
            }
            else
            {
                StatusBar1.Panels[0].Text = DateTime.Now.ToLongTimeString() + " Read failed";
            }
        }

        private void UpdateProfile(int ExtProfile, ComboBox comPro)
        {
            if (ExtProfile == 1) comPro.SelectedIndex = 0;
            if (ExtProfile == 3) comPro.SelectedIndex = 1;
            if (ExtProfile == 5) comPro.SelectedIndex = 2;
            if (ExtProfile == 7) comPro.SelectedIndex = 3;
            if (ExtProfile == 11) comPro.SelectedIndex = 4;
            if (ExtProfile == 12) comPro.SelectedIndex = 5;
            if (ExtProfile == 13) comPro.SelectedIndex = 6;
            if (ExtProfile == 15) comPro.SelectedIndex = 7;
            if (ExtProfile == 102) comPro.SelectedIndex = 8;
            if (ExtProfile == 103) comPro.SelectedIndex = 9;
            if (ExtProfile == 104) comPro.SelectedIndex = 10;
            if (ExtProfile == 120) comPro.SelectedIndex = 11;
            if (ExtProfile == 123) comPro.SelectedIndex = 12;
            if (ExtProfile == 124) comPro.SelectedIndex = 13;
            if (ExtProfile == 125) comPro.SelectedIndex = 14;
            if (ExtProfile == 126) comPro.SelectedIndex = 15;
            if (ExtProfile == 141) comPro.SelectedIndex = 16;
            if (ExtProfile == 146) comPro.SelectedIndex = 17;
            if (ExtProfile == 147) comPro.SelectedIndex = 18;
            if (ExtProfile == 148) comPro.SelectedIndex = 19;
            if (ExtProfile == 185) comPro.SelectedIndex = 20;
            if (ExtProfile == 202) comPro.SelectedIndex = 21;
            if (ExtProfile == 203) comPro.SelectedIndex = 22;
            if (ExtProfile == 205) comPro.SelectedIndex = 23;
            if (ExtProfile == 222) comPro.SelectedIndex = 24;
            if (ExtProfile == 223) comPro.SelectedIndex = 25;
            if (ExtProfile == 224) comPro.SelectedIndex = 26;
            if (ExtProfile == 225) comPro.SelectedIndex = 27;
            if (ExtProfile == 226) comPro.SelectedIndex = 28;
            if (ExtProfile == 241) comPro.SelectedIndex = 29;
            if (ExtProfile == 244) comPro.SelectedIndex = 30;
            if (ExtProfile == 285) comPro.SelectedIndex = 31;
            if (ExtProfile == 302) comPro.SelectedIndex = 32;
            if (ExtProfile == 323) comPro.SelectedIndex = 33;
            if (ExtProfile == 324) comPro.SelectedIndex = 34;
            if (ExtProfile == 325) comPro.SelectedIndex = 35;
            if (ExtProfile == 326) comPro.SelectedIndex = 36;
            if (ExtProfile == 342) comPro.SelectedIndex = 37;
            if (ExtProfile == 343) comPro.SelectedIndex = 38;
            if (ExtProfile == 344) comPro.SelectedIndex = 39;
            if (ExtProfile == 345) comPro.SelectedIndex = 40;
            if (ExtProfile == 382) comPro.SelectedIndex = 41;

            if (ExtProfile == 4123) comPro.SelectedIndex = 42;
            if (ExtProfile == 4124) comPro.SelectedIndex = 43;
            if (ExtProfile == 4141) comPro.SelectedIndex = 44;
            if (ExtProfile == 4146) comPro.SelectedIndex = 45;
            if (ExtProfile == 4148) comPro.SelectedIndex = 46;
            if (ExtProfile == 4185) comPro.SelectedIndex = 47;
        }


    }
}
