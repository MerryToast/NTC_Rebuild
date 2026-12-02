using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.IO.Ports;
using System.Linq;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using NPOI.HSSF.UserModel;
using NPOI.SS.UserModel;
using NPOI.XSSF.UserModel;
using OfficeOpenXml;

namespace usart;

public class Form1 : Form
{
	private readonly TextBox[] channelTextBoxes = new TextBox[24];

	private SerialPort SpCom = new SerialPort();

	private byte[] Hand_reacv_dat = new byte[160];

	private int reacav_flag = 0;

	private int Flag_get_pt100_test_temp = 0;

	private int Flag_get_pt100_test_temp_no_racav_100mscount = 0;

	private int Flag_get_all_pt100_set_temp = 0;

	private int Flag_get_all_pt100_test_temp_no_racav_100mscount = 0;

	private int Flag_get_jg = 0;

	private int Flag_get_addr = 0;

	private int Flag_get_R = 0;

	private int Flag_get_B = 0;

	private int Flag_get_R_2 = 0;

	private int Flag_get_B_2 = 0;

	private int FLAG_READ_PIANYI = 0;

	private int Flag_get_addr_no_racav_100mscount = 0;

	private int Flag_get_type = 0;

	private int Flag_get_type_no_racav_100mscount = 0;

	private int Flag_get_benji_temp = 0;

	private int Flag_get_benji_temp_no_racav_100mscount = 0;

	private ulong jilu_num = 0uL;

	private byte[] Flag_get_pt100_set_temp = new byte[32];

	private byte[] Flag_get_pt100_set_temp_no_racav_100mscount = new byte[32];

	private string[] portnames = SerialPort.GetPortNames();

	private int SET_1LU_BC_TEMP = 22;

	private int SET_2LU_BC_TEMP = 23;

	private int SET_3LU_BC_TEMP = 24;

	private int SET_4LU_BC_TEMP = 25;

	private int SET_5LU_BC_TEMP = 26;

	private int SET_6LU_BC_TEMP = 27;

	private int SET_7LU_BC_TEMP = 28;

	private int SET_8LU_BC_TEMP = 29;

	private int SET_9LU_BC_TEMP = 30;

	private int SET_10LU_BC_TEMP = 31;

	private int SET_11LU_BC_TEMP = 32;

	private int SET_12LU_BC_TEMP = 33;

	private int SET_13LU_BC_TEMP = 34;

	private int SET_14LU_BC_TEMP = 35;

	private int SET_15LU_BC_TEMP = 36;

	private int SET_16LU_BC_TEMP = 37;

	private int SET_17LU_BC_TEMP = 128;

	private int SET_18LU_BC_TEMP = 129;

	private int SET_19LU_BC_TEMP = 130;

	private int SET_20LU_BC_TEMP = 131;

	private int SET_21LU_BC_TEMP = 132;

	private int SET_22LU_BC_TEMP = 133;

	private int SET_23LU_BC_TEMP = 134;

	private int SET_24LU_BC_TEMP = 135;

	private int Flag_UartRX_data = 0;

	private volatile bool my_reset = false;

	private CancellationTokenSource cts = new CancellationTokenSource();

	private Task task = null;

	private IContainer components = null;

	private Button btnOpenPort;

	private Label label1;

	private Label label2;

	private Label label3;

	private Label label4;

	private Label label5;

	private ComboBox cboPortName;

	private ComboBox cboBaudRate;

	private ComboBox cboTest;

	private ComboBox cboData;

	private ComboBox cboStop;

	private Panel panel1;

	private CheckBox checkBox3;

	private Label label9;

	private TextBox textBox3;

	private Label label11;

	private TextBox new_addr_textBox;

	private Button set_addr_button;

	private Button cal_button;

	private Label label12;

	private System.Windows.Forms.Timer timer1;

	private System.Windows.Forms.Timer timer2;

	private ComboBox comboBox1;

	private Label label16;

	private TextBox textBox5;

	private Panel panel4;

	private Label label40;

	private TextBox textBox20;

	private Label label41;

	private Label label42;

	private TextBox textBox19;

	private Label label43;

	private Label label44;

	private TextBox textBox18;

	private Label label45;

	private Label label46;

	private TextBox textBox17;

	private Label label47;

	private Label label32;

	private TextBox textBox16;

	private Label label33;

	private Label label34;

	private TextBox textBox15;

	private Label label35;

	private Label label36;

	private TextBox textBox14;

	private Label label37;

	private Label label38;

	private TextBox textBox13;

	private Label label39;

	private Label label24;

	private TextBox textBox12;

	private Label label25;

	private Label label26;

	private TextBox textBox11;

	private Label label27;

	private Label label28;

	private TextBox textBox10;

	private Label label29;

	private Label label30;

	private TextBox textBox9;

	private Label label31;

	private Label label22;

	private TextBox textBox8;

	private Label label23;

	private Label label20;

	private TextBox textBox7;

	private Label label21;

	private Label label18;

	private TextBox textBox6;

	private Label label19;

	private Label label17;

	private CheckBox checkBox1;

	private CheckBox checkBox2;

	private CheckBox checkBox4;

	private CheckBox checkBox5;

	private Label label7;

	private DomainUpDown PYL_Temp1;

	private Button Read_PYL1;

	private Button SET_PYL1;

	private Label label8;

	private Label label13;

	private Button SET_PYL2;

	private Button Read_PYL2;

	private DomainUpDown PYL_Temp2;

	private Label label14;

	private Label label15;

	private Button SET_PYL3;

	private Button Read_PYL3;

	private DomainUpDown PYL_Temp3;

	private Label label48;

	private Label label49;

	private Button SET_PYL4;

	private Button Read_PYL4;

	private DomainUpDown PYL_Temp4;

	private Label label50;

	private Label label51;

	private Button SET_PYL5;

	private Button Read_PYL5;

	private DomainUpDown PYL_Temp5;

	private Label label52;

	private Label label53;

	private Button SET_PYL6;

	private Button Read_PYL6;

	private DomainUpDown PYL_Temp6;

	private Label label54;

	private Label label55;

	private Button SET_PYL7;

	private Button Read_PYL7;

	private DomainUpDown PYL_Temp7;

	private Label label56;

	private Label label57;

	private Button SET_PYL8;

	private Button Read_PYL8;

	private DomainUpDown PYL_Temp8;

	private Label label58;

	private Label label59;

	private Button SET_PYL16;

	private Button Read_PYL16;

	private DomainUpDown PYL_Temp16;

	private Label label60;

	private Label label61;

	private Button SET_PYL15;

	private Button Read_PYL15;

	private DomainUpDown PYL_Temp15;

	private Label label62;

	private Label label63;

	private Button SET_PYL14;

	private Button Read_PYL14;

	private DomainUpDown PYL_Temp14;

	private Label label64;

	private Label label65;

	private Button SET_PYL13;

	private Button Read_PYL13;

	private DomainUpDown PYL_Temp13;

	private Label label66;

	private Label label67;

	private Button SET_PYL12;

	private Button Read_PYL12;

	private DomainUpDown PYL_Temp12;

	private Label label68;

	private Label label69;

	private Button SET_PYL11;

	private Button Read_PYL11;

	private DomainUpDown PYL_Temp11;

	private Label label70;

	private Label label71;

	private Button SET_PYL10;

	private Button Read_PYL10;

	private DomainUpDown PYL_Temp10;

	private Label label72;

	private Label label73;

	private Button SET_PYL9;

	private Button Read_PYL9;

	private DomainUpDown PYL_Temp9;

	private Label label74;

	private System.Windows.Forms.Timer timer3;

	private Button button1;

	private Button button5;

	private DomainUpDown domainUpDown1;

	private Label label77;

	private TextBox textBox2;

	private Button button6;

	private FolderBrowserDialog folderBrowserDialog1;

	private SaveFileDialog saveFileDialog1;

	private System.Windows.Forms.Timer timer4;

	private TextBox temp_save_dat;

	private Button button2;

	private Button button13;

	private Label label75;

	private ComboBox comboBox2;

	private Button button7;

	private Button button9;

	private Label label76;

	private ComboBox comboBox3;

	private ComboBox comboBox4;

	private Button button10;

	private Button button11;

	private Label label78;

	private Button button15;

	private Button button16;

	private Label label79;

	private Button button17;

	private Button button18;

	private Label label80;

	private TextBox textBox4;

	private TextBox textBox21;

	private Label label81;

	private Label label82;

	private TextBox textBox22;

	private Label label83;

	private Label label84;

	private TextBox textBox23;

	private Label label85;

	private Label label86;

	private TextBox textBox24;

	private Label label87;

	private Label label88;

	private TextBox textBox25;

	private Label label89;

	private Label label90;

	private TextBox textBox26;

	private Label label91;

	private Label label92;

	private TextBox textBox27;

	private Label label93;

	private Label label94;

	private TextBox textBox28;

	private Label label95;

	private Label label96;

	private TextBox textBox29;

	private Label label97;

	private CheckBox checkBox6;

	private Label label98;

	private Button button19;

	private Button button20;

	private DomainUpDown PYL_Temp24;

	private Label label99;

	private Label label100;

	private Button button21;

	private Button button22;

	private DomainUpDown PYL_Temp23;

	private Label label101;

	private Label label102;

	private Button button23;

	private Button button24;

	private DomainUpDown PYL_Temp22;

	private Label label103;

	private Label label104;

	private Button button25;

	private Button button26;

	private DomainUpDown PYL_Temp21;

	private Label label105;

	private Label label106;

	private Button button27;

	private Button button28;

	private DomainUpDown PYL_Temp20;

	private Label label107;

	private Label label108;

	private Button button29;

	private Button button30;

	private DomainUpDown PYL_Temp19;

	private Label label109;

	private Label label110;

	private Button button31;

	private Button button32;

	private DomainUpDown PYL_Temp18;

	private Label label111;

	private Label label112;

	private Button button33;

	private Button button34;

	private DomainUpDown PYL_Temp17;

	private Label label113;

	private Button scan_port;

	private Button button_clear_txt;

	private CheckBox checkBox7;

	private Label label10;

	private RichTextBox txtReceive;

	private Label label6;

	public Form1()
	{
		InitializeComponent();
		InitChannelTextBoxes();
		PYL_Temp1.SelectedIndex = 100;
		PYL_Temp2.SelectedIndex = 100;
		PYL_Temp3.SelectedIndex = 100;
		PYL_Temp4.SelectedIndex = 100;
		PYL_Temp5.SelectedIndex = 100;
		PYL_Temp6.SelectedIndex = 100;
		PYL_Temp7.SelectedIndex = 100;
		PYL_Temp8.SelectedIndex = 100;
		PYL_Temp9.SelectedIndex = 100;
		PYL_Temp10.SelectedIndex = 100;
		PYL_Temp11.SelectedIndex = 100;
		PYL_Temp12.SelectedIndex = 100;
		PYL_Temp13.SelectedIndex = 100;
		PYL_Temp14.SelectedIndex = 100;
		PYL_Temp15.SelectedIndex = 100;
		PYL_Temp16.SelectedIndex = 100;
		PYL_Temp17.SelectedIndex = 100;
		PYL_Temp18.SelectedIndex = 100;
		PYL_Temp19.SelectedIndex = 100;
		PYL_Temp20.SelectedIndex = 100;
		PYL_Temp21.SelectedIndex = 100;
		PYL_Temp22.SelectedIndex = 100;
		PYL_Temp23.SelectedIndex = 100;
		PYL_Temp24.SelectedIndex = 100;
		cboPortName.Items.Clear();
		string[] array = portnames;
		foreach (string item in array)
		{
			cboPortName.Items.Add(item);
		}
		if (portnames != null && portnames.Count() > 0)
		{
			cboPortName.Text = portnames[0];
		}
	}

	private void InitChannelTextBoxes()
	{
		channelTextBoxes[0] = textBox5;
		channelTextBoxes[1] = textBox6;
		channelTextBoxes[2] = textBox7;
		channelTextBoxes[3] = textBox8;
		channelTextBoxes[4] = textBox9;
		channelTextBoxes[5] = textBox10;
		channelTextBoxes[6] = textBox11;
		channelTextBoxes[7] = textBox12;
		channelTextBoxes[8] = textBox13;
		channelTextBoxes[9] = textBox14;
		channelTextBoxes[10] = textBox15;
		channelTextBoxes[11] = textBox16;
		channelTextBoxes[12] = textBox17;
		channelTextBoxes[13] = textBox18;
		channelTextBoxes[14] = textBox19;
		channelTextBoxes[15] = textBox20;
		channelTextBoxes[16] = textBox29;
		channelTextBoxes[17] = textBox28;
		channelTextBoxes[18] = textBox27;
		channelTextBoxes[19] = textBox26;
		channelTextBoxes[20] = textBox25;
		channelTextBoxes[21] = textBox24;
		channelTextBoxes[22] = textBox23;
		channelTextBoxes[23] = textBox22;
	}

	private void comboBox2_SelectedIndexChanged(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "关闭串口")
		{
			SpCom.DataReceived -= SpCom_DataReceived;
			SpCom.Close();
			SpCom.PortName = cboPortName.Text;
			SpCom.BaudRate = int.Parse(cboBaudRate.Text);
			SpCom.DataBits = int.Parse(cboData.Text);
			SpCom.Parity = (Parity)Enum.Parse(typeof(Parity), cboTest.Text);
			SpCom.StopBits = (StopBits)Enum.Parse(typeof(StopBits), cboStop.Text);
			SpCom.Open();
			SpCom.DataReceived += SpCom_DataReceived;
		}
	}

	private void Form1_Load(object sender, EventArgs e)
	{
		CheckSerialPortDriver();
	}

	private void CheckSerialPortDriver()
	{
		try
		{
			string[] portNames = SerialPort.GetPortNames();
			if (portNames.Length == 0)
			{
				MessageBox.Show("检测到电脑没有串口驱动！\n\n请安装USB转485串口驱动（如CH340、CP2102、FT232等），\n否则上位机无法与设备通信！\n\n安装驱动后请重新打开本软件。", "串口驱动缺失", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
		}
		catch (Exception ex)
		{
			MessageBox.Show("检测串口驱动时发生异常：" + ex.Message + "\n\n可能缺少串口驱动，请安装USB转485串口驱动（如CH340、CP2102、FT232等），\n否则上位机无法与设备通信！", "串口驱动检测异常", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
		}
	}

	private void SpCom_DataReceived(object sender, SerialDataReceivedEventArgs e)
	{
		int length = SpCom.BytesToRead;
		if (length < 6)
		{
			return;
		}
		List<byte> list = new List<byte>();
		if (!SpCom.IsOpen)
		{
			return;
		}
		while (SpCom.BytesToRead > 0)
		{
			byte[] array = new byte[SpCom.BytesToRead];
			SpCom.Read(array, 0, array.Length);
			byte[] array2 = array;
			foreach (byte item in array2)
			{
				list.Add(item);
			}
			Thread.Sleep(150);
		}
		byte[] recData = list.ToArray();
		length = recData.Length;
		if (Flag_get_pt100_test_temp == 1 && checkBox3.Checked && ((checkBox4.Checked && length < 21) || (checkBox5.Checked && length < 37) || (checkBox6.Checked && length < 53) || (checkBox1.Checked && length < 8) || (checkBox2.Checked && length < 10)))
		{
			return;
		}
		int usart_length = 0;
		int[] temp = new int[160];
		string text = Encoding.GetEncoding("GB2312").GetString(recData);
		string result = string.Empty;
		string[] temp_strinng = new string[32];
		byte[] arr = new byte[2];
		string result2 = string.Empty;
		DateTime time1 = DateTime.Now;
		try
		{
			int ph;
			string temp_pyl_strinng;
			int len;
			txtReceive.BeginInvoke((EventHandler)delegate
			{
				for (int j = 0; j < length; j++)
				{
					result += Convert.ToString(recData[j], 16).PadLeft(2, '0');
					result += " ";
				}
				if (txtReceive.Text.Length > 10000)
				{
					txtReceive.Text = string.Empty;
				}
				result = result.ToUpper();
				txtReceive.SelectionStart = txtReceive.TextLength;
				txtReceive.SelectionColor = Color.Red;
				time1 = Convert.ToDateTime(time1);
				result2 = "[" + time1.ToLongTimeString() + time1.AddHours(8.0).ToString(".fff]-");
				txtReceive.AppendText(result2);
				txtReceive.AppendText("RX:-> ");
				txtReceive.AppendText(result);
				txtReceive.AppendText("\r\n");
				txtReceive.ScrollToCaret();
				if (reacav_flag == 1)
				{
					reacav_flag = 0;
					for (int k = 0; k < length; k++)
					{
						Hand_reacv_dat[k + 32] = recData[k];
					}
					length += 32;
					for (int l = 0; l < length; l++)
					{
						recData[l] = Hand_reacv_dat[l];
						Hand_reacv_dat[l] = 0;
					}
				}
				if ((recData[0] == Convert.ToByte(new_addr_textBox.Text) || recData[0] == 254) && length > 6)
				{
					arr = CRC16LH(recData, length - 2);
					if (recData[length - 2] == arr[0] && recData[length - 1] == arr[1])
					{
						if (recData[1] == 3)
						{
							usart_length = Convert.ToInt16(recData[2]) / 2;
							Flag_UartRX_data = 1;
							if (Flag_get_jg == 1)
							{
								Flag_get_jg = 0;
								ph = Convert.ToInt16(recData[3]) * 256 + Convert.ToInt16(recData[4]);
							}
							else if (Flag_get_pt100_test_temp == 1)
							{
								Flag_get_pt100_test_temp = 0;
								for (int m = 0; m < usart_length; m++)
								{
									temp[m] = Convert.ToUInt16(Convert.ToDecimal(recData[3 + m * 2]) * 256m + Convert.ToDecimal(recData[4 + m * 2]));
									if (temp[m] == 60536)
									{
										temp_strinng[m] = "故障";
									}
									else if (Convert.ToInt16(recData[3 + m * 2] >> 7) == 0)
									{
										temp_strinng[m] = Convert.ToString(temp[m] / 10) + "." + Convert.ToString(temp[m] % 10);
									}
									else
									{
										temp_strinng[m] = "-" + Convert.ToString((65536 - temp[m]) / 10) + "." + Convert.ToString((65536 - temp[m]) % 10);
									}
								}
								textBox5.Text = temp_strinng[0];
								textBox6.Text = temp_strinng[1];
								textBox7.Text = temp_strinng[2];
								textBox8.Text = temp_strinng[3];
								textBox9.Text = temp_strinng[4];
								textBox10.Text = temp_strinng[5];
								textBox11.Text = temp_strinng[6];
								textBox12.Text = temp_strinng[7];
								textBox13.Text = temp_strinng[8];
								textBox14.Text = temp_strinng[9];
								textBox15.Text = temp_strinng[10];
								textBox16.Text = temp_strinng[11];
								textBox17.Text = temp_strinng[12];
								textBox18.Text = temp_strinng[13];
								textBox19.Text = temp_strinng[14];
								textBox20.Text = temp_strinng[15];
								textBox29.Text = temp_strinng[16];
								textBox28.Text = temp_strinng[17];
								textBox27.Text = temp_strinng[18];
								textBox26.Text = temp_strinng[19];
								textBox25.Text = temp_strinng[20];
								textBox24.Text = temp_strinng[21];
								textBox23.Text = temp_strinng[22];
								textBox22.Text = temp_strinng[23];
							}
							else if (Flag_get_all_pt100_set_temp == 1)
							{
								Flag_get_all_pt100_set_temp = 0;
								for (int n = 0; n < 24; n++)
								{
									if (Flag_get_pt100_set_temp[n] == 1)
									{
										Flag_get_pt100_set_temp[n] = 0;
										Flag_get_pt100_set_temp_no_racav_100mscount[n] = 0;
										temp[n] = Convert.ToUInt16(Convert.ToDecimal(recData[3]) * 256m + Convert.ToDecimal(recData[4]));
										if (Convert.ToInt16(recData[3] >> 7) == 0)
										{
											temp_pyl_strinng = Convert.ToString(temp[n] / 10) + "." + Convert.ToString(temp[n] % 10);
										}
										else
										{
											temp_pyl_strinng = "-" + Convert.ToString((65536 - temp[n]) / 10) + "." + Convert.ToString((65536 - temp[n]) % 10);
										}
										if (n == 0)
										{
											PYL_Temp1.Text = temp_pyl_strinng;
										}
										else
										{
											switch (n)
											{
											case 0:
												PYL_Temp1.Text = temp_pyl_strinng;
												break;
											case 1:
												PYL_Temp2.Text = temp_pyl_strinng;
												break;
											case 2:
												PYL_Temp3.Text = temp_pyl_strinng;
												break;
											case 3:
												PYL_Temp4.Text = temp_pyl_strinng;
												break;
											case 4:
												PYL_Temp5.Text = temp_pyl_strinng;
												break;
											case 5:
												PYL_Temp6.Text = temp_pyl_strinng;
												break;
											case 6:
												PYL_Temp7.Text = temp_pyl_strinng;
												break;
											case 7:
												PYL_Temp8.Text = temp_pyl_strinng;
												break;
											case 8:
												PYL_Temp9.Text = temp_pyl_strinng;
												break;
											case 9:
												PYL_Temp10.Text = temp_pyl_strinng;
												break;
											case 10:
												PYL_Temp11.Text = temp_pyl_strinng;
												break;
											case 11:
												PYL_Temp12.Text = temp_pyl_strinng;
												break;
											case 12:
												PYL_Temp13.Text = temp_pyl_strinng;
												break;
											case 13:
												PYL_Temp14.Text = temp_pyl_strinng;
												break;
											case 14:
												PYL_Temp15.Text = temp_pyl_strinng;
												break;
											case 15:
												PYL_Temp16.Text = temp_pyl_strinng;
												break;
											case 16:
												PYL_Temp17.Text = temp_pyl_strinng;
												break;
											case 17:
												PYL_Temp18.Text = temp_pyl_strinng;
												break;
											case 18:
												PYL_Temp19.Text = temp_pyl_strinng;
												break;
											case 19:
												PYL_Temp20.Text = temp_pyl_strinng;
												break;
											case 20:
												PYL_Temp21.Text = temp_pyl_strinng;
												break;
											case 21:
												PYL_Temp22.Text = temp_pyl_strinng;
												break;
											case 22:
												PYL_Temp23.Text = temp_pyl_strinng;
												break;
											case 23:
												PYL_Temp24.Text = temp_pyl_strinng;
												break;
											}
										}
									}
								}
							}
							else if (Flag_get_addr == 1)
							{
								Flag_get_addr = 0;
								ph = Convert.ToInt16(recData[3]) * 256 + Convert.ToInt16(recData[4]);
								new_addr_textBox.Text = Convert.ToString(ph);
							}
							else if (Flag_get_type == 1)
							{
								Flag_get_type = 0;
								len = Convert.ToInt16(recData[3] * 256 + recData[4]);
							}
							else if (Flag_get_R == 1)
							{
								Flag_get_R = 0;
								ph = Convert.ToInt16(recData[3]) * 256 + Convert.ToInt16(recData[4]);
								comboBox3.SelectedIndex = ph;
							}
							else if (Flag_get_B == 1)
							{
								Flag_get_B = 0;
								ph = Convert.ToInt16(recData[3]) * 256 + Convert.ToInt16(recData[4]);
								comboBox4.SelectedIndex = ph;
							}
							else if (Flag_get_R_2 == 1)
							{
								Flag_get_R_2 = 0;
								ph = Convert.ToInt16(recData[3]) * 256 + Convert.ToInt16(recData[4]);
								textBox4.Text = Convert.ToString(ph);
							}
							else if (Flag_get_B_2 == 1)
							{
								Flag_get_B_2 = 0;
								ph = Convert.ToInt16(recData[3]) * 256 + Convert.ToInt16(recData[4]);
								textBox21.Text = Convert.ToString(ph);
							}
							if (FLAG_READ_PIANYI > 0)
							{
								short num = (short)((recData[3] << 8) | recData[4]);
								double num2 = (double)num / 10.0;
								switch (FLAG_READ_PIANYI)
								{
								case 1:
									PYL_Temp1.Text = num2.ToString("0.0");
									break;
								case 2:
									PYL_Temp2.Text = num2.ToString("0.0");
									break;
								case 3:
									PYL_Temp3.Text = num2.ToString("0.0");
									break;
								case 4:
									PYL_Temp4.Text = num2.ToString("0.0");
									break;
								case 5:
									PYL_Temp5.Text = num2.ToString("0.0");
									break;
								case 6:
									PYL_Temp6.Text = num2.ToString("0.0");
									break;
								case 7:
									PYL_Temp7.Text = num2.ToString("0.0");
									break;
								case 8:
									PYL_Temp8.Text = num2.ToString("0.0");
									break;
								case 9:
									PYL_Temp9.Text = num2.ToString("0.0");
									break;
								case 10:
									PYL_Temp10.Text = num2.ToString("0.0");
									break;
								case 11:
									PYL_Temp11.Text = num2.ToString("0.0");
									break;
								case 12:
									PYL_Temp12.Text = num2.ToString("0.0");
									break;
								case 13:
									PYL_Temp13.Text = num2.ToString("0.0");
									break;
								case 14:
									PYL_Temp14.Text = num2.ToString("0.0");
									break;
								case 15:
									PYL_Temp15.Text = num2.ToString("0.0");
									break;
								case 16:
									PYL_Temp16.Text = num2.ToString("0.0");
									break;
								case 17:
									PYL_Temp17.Text = num2.ToString("0.0");
									break;
								case 18:
									PYL_Temp18.Text = num2.ToString("0.0");
									break;
								case 19:
									PYL_Temp19.Text = num2.ToString("0.0");
									break;
								case 20:
									PYL_Temp20.Text = num2.ToString("0.0");
									break;
								case 21:
									PYL_Temp21.Text = num2.ToString("0.0");
									break;
								case 22:
									PYL_Temp22.Text = num2.ToString("0.0");
									break;
								case 23:
									PYL_Temp23.Text = num2.ToString("0.0");
									break;
								case 24:
									PYL_Temp24.Text = num2.ToString("0.0");
									break;
								}
							}
						}
						if (recData[1] == 6)
						{
							Flag_UartRX_data = 1;
							if (recData[3] == 20)
							{
								MessageBox.Show("站号设置成功！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Asterisk);
							}
							else if (recData[3] == 21)
							{
								MessageBox.Show("波特率设置成功,已立即生效！请使用新的串口进行通信连接！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Asterisk);
							}
							else if (recData[3] == 19)
							{
								MessageBox.Show("校验位设置成功,已立即生效！请使用新的串口进行通信连接！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Asterisk);
							}
							else if (recData[3] == 17)
							{
								MessageBox.Show("电阻值设置成功！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Asterisk);
							}
							else if (recData[3] == 18)
							{
								MessageBox.Show("B值设置成功！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Asterisk);
							}
							else if (recData[3] == 48)
							{
								my_reset = true;
							}
							if (!my_reset)
							{
								my_reset = true;
							}
						}
						if (recData[1] == 16)
						{
							Flag_UartRX_data = 1;
						}
					}
					else if (length == 32)
					{
						reacav_flag = 1;
						for (int num3 = 0; num3 < length; num3++)
						{
							Hand_reacv_dat[num3] = recData[num3];
						}
					}
				}
			});
		}
		catch (Exception)
		{
		}
		Thread.Sleep(20);
	}

	private void btnClearSend_Click(object sender, EventArgs e)
	{
	}

	private void btnClearRec_Click(object sender, EventArgs e)
	{
		txtReceive.Text = string.Empty;
	}

	private void btnOpenPor_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		button6.Text = "启动存储";
		button5.Enabled = true;
		timer4.Stop();
		if (cts != null)
		{
			cts.Cancel();
		}
		if (SpCom.IsOpen)
		{
			SpCom.DataReceived -= SpCom_DataReceived;
			checkBox3.Checked = false;
			SpCom.Close();
			btnOpenPort.Text = "打开串口";
			return;
		}
		InitPort();
		try
		{
			SpCom.Open();
			SpCom.DataReceived += SpCom_DataReceived;
			btnOpenPort.Text = "关闭串口";
			timer3.Interval = 10;
			timer3.Start();
		}
		catch (Exception ex)
		{
			MessageBox.Show(ex.Message);
		}
	}

	private void btnSend_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = 0;
			array[4] = 0;
			array[5] = 2;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	public void InitPort()
	{
		SpCom.PortName = cboPortName.Text;
		SpCom.BaudRate = int.Parse(cboBaudRate.Text);
		SpCom.DataBits = int.Parse(cboData.Text);
		SpCom.Parity = (Parity)Enum.Parse(typeof(Parity), cboTest.Text);
		SpCom.StopBits = (StopBits)Enum.Parse(typeof(StopBits), cboStop.Text);
		SpCom.ReceivedBytesThreshold = 1;
		SpCom.ReadTimeout = 500;
		SpCom.WriteTimeout = 500;
	}

	private static byte[] CRC16LH(byte[] pDataBytes, int Length)
	{
		ushort num = ushort.MaxValue;
		ushort num2 = 40961;
		for (int i = 0; i < Length; i++)
		{
			num ^= pDataBytes[i];
			for (int j = 0; j < 8; j++)
			{
				if ((num & 1) == 1)
				{
					num >>= 1;
					num ^= num2;
				}
				else
				{
					num >>= 1;
				}
			}
		}
		return BitConverter.GetBytes(num);
	}

	private void label5_Click(object sender, EventArgs e)
	{
	}

	private void label8_Click(object sender, EventArgs e)
	{
	}

	private void textBox2_TextChanged(object sender, EventArgs e)
	{
	}

	private void checkBox3_CheckedChanged(object sender, EventArgs e)
	{
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		if (checkBox3.Checked)
		{
			Flag_get_pt100_test_temp = 1;
			timer1.Interval = Convert.ToInt32(textBox3.Text);
			timer1.Start();
			return;
		}
		Flag_get_pt100_test_temp = 0;
		timer1.Stop();
		button6.Text = "启动存储";
		button5.Enabled = true;
		timer4.Stop();
		if (cts != null)
		{
			cts.Cancel();
		}
	}

	private void label11_Click(object sender, EventArgs e)
	{
	}

	private async void timer1_Tick(object sender, EventArgs e)
	{
		timer1.Stop();
		byte[] buffer = new byte[40];
		_ = new byte[2];
		string result = string.Empty;
		_ = string.Empty;
		DateTime time1 = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			Flag_get_pt100_test_temp = 1;
			SpCom.DiscardInBuffer();
			buffer[0] = Convert.ToByte(new_addr_textBox.Text);
			buffer[1] = 3;
			buffer[2] = 0;
			buffer[3] = 0;
			buffer[4] = 0;
			if (checkBox1.Checked)
			{
				buffer[5] = 2;
			}
			else if (checkBox2.Checked)
			{
				buffer[5] = 4;
			}
			else if (checkBox4.Checked)
			{
				buffer[5] = 8;
			}
			else if (checkBox5.Checked)
			{
				buffer[5] = 16;
			}
			else if (checkBox7.Checked)
			{
				buffer[5] = 12;
			}
			else if (checkBox6.Checked)
			{
				buffer[5] = 24;
				buffer[3] = 64;
			}
			byte[] arr = CRC16LH(buffer, 6);
			buffer[6] = arr[0];
			buffer[7] = arr[1];
			SpCom.Write(buffer, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				result += Convert.ToString(buffer[i], 16).PadLeft(2, '0');
				result += " ";
			}
			time1 = Convert.ToDateTime(time1);
			string result2 = "[" + time1.ToLongTimeString() + time1.AddHours(8.0).ToString(".fff]-");
			result = result.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(result2);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(result);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			await Task.Delay(500);
			if (Flag_UartRX_data == 0)
			{
				txtReceive.AppendText("读取数据失败！请检查接线、端口号或者波特率、站号是否正确！\r\n");
			}
			else
			{
				txtReceive.AppendText("读取数据成功！\r\n");
			}
			if (txtReceive.Text.Length > 20000)
			{
				txtReceive.Clear();
			}
			if (checkBox3.Checked)
			{
				timer1.Interval = Convert.ToInt32(textBox3.Text);
				timer1.Start();
			}
		}
	}

	private void checkBox1_CheckedChanged(object sender, EventArgs e)
	{
	}

	private void checkBox2_CheckedChanged(object sender, EventArgs e)
	{
	}

	private void checkBox6_CheckedChanged(object sender, EventArgs e)
	{
	}

	private void panel2_Paint(object sender, PaintEventArgs e)
	{
	}

	private void checkBox4_CheckedChanged(object sender, EventArgs e)
	{
	}

	private void checkBox5_CheckedChanged(object sender, EventArgs e)
	{
	}

	private void set_addr_button_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		DialogResult dialogResult = MessageBox.Show("只允许接一个设备，否则所有设备都会被设置！\n点击确定进行设置，点击取消退出设置。", "警告", MessageBoxButtons.OKCancel, MessageBoxIcon.Exclamation, MessageBoxDefaultButton.Button2);
		if (dialogResult == DialogResult.Cancel)
		{
			comboBox2.SelectedIndexChanged -= comboBox2_SelectedIndexChanged_1;
			comboBox2.SelectedIndex = -1;
			comboBox2.SelectedIndexChanged += comboBox2_SelectedIndexChanged_1;
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = 254;
			array[1] = 6;
			array[2] = 0;
			array[3] = 20;
			array[4] = 0;
			array[5] = Convert.ToByte(new_addr_textBox.Text);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("设置站号失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("设置站号成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void cal_button_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		DialogResult dialogResult = MessageBox.Show("只允许接一个设备，否则所有设备都会被设置！\n点击确定进行设置，点击取消退出设置。", "警告", MessageBoxButtons.OKCancel, MessageBoxIcon.Exclamation, MessageBoxDefaultButton.Button2);
		if (dialogResult == DialogResult.Cancel)
		{
			comboBox2.SelectedIndexChanged -= comboBox2_SelectedIndexChanged_1;
			comboBox2.SelectedIndex = -1;
			comboBox2.SelectedIndexChanged += comboBox2_SelectedIndexChanged_1;
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		uint num = 0u;
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = 21;
			array[4] = 0;
			switch (Convert.ToUInt32(comboBox1.Text))
			{
			case 1200u:
				array[5] = 0;
				break;
			case 2400u:
				array[5] = 1;
				break;
			case 4800u:
				array[5] = 2;
				break;
			case 9600u:
				array[5] = 3;
				break;
			case 19200u:
				array[5] = 4;
				break;
			case 38400u:
				array[5] = 5;
				break;
			case 57600u:
				array[5] = 6;
				break;
			case 115200u:
				array[5] = 7;
				break;
			}
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("设置波特率失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("设置波特率成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void set_mode_button_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = 3;
			array[5] = 0;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void panel3_Paint(object sender, PaintEventArgs e)
	{
	}

	private void timer2_Tick(object sender, EventArgs e)
	{
	}

	private void label14_Click(object sender, EventArgs e)
	{
	}

	private void textBox22_TextChanged(object sender, EventArgs e)
	{
	}

	private void checkBox1_CheckedChanged_1(object sender, EventArgs e)
	{
		if (checkBox1.Checked)
		{
			checkBox2.Checked = false;
			checkBox4.Checked = false;
			checkBox5.Checked = false;
			checkBox6.Checked = false;
			checkBox7.Checked = false;
		}
	}

	private void checkBox2_CheckedChanged_1(object sender, EventArgs e)
	{
		if (checkBox2.Checked)
		{
			checkBox1.Checked = false;
			checkBox4.Checked = false;
			checkBox5.Checked = false;
			checkBox6.Checked = false;
			checkBox7.Checked = false;
		}
	}

	private void checkBox4_CheckedChanged_1(object sender, EventArgs e)
	{
		if (checkBox4.Checked)
		{
			checkBox1.Checked = false;
			checkBox2.Checked = false;
			checkBox5.Checked = false;
			checkBox6.Checked = false;
			checkBox7.Checked = false;
		}
	}

	private void checkBox5_CheckedChanged_1(object sender, EventArgs e)
	{
		if (checkBox5.Checked)
		{
			checkBox2.Checked = false;
			checkBox1.Checked = false;
			checkBox4.Checked = false;
			checkBox6.Checked = false;
			checkBox7.Checked = false;
		}
	}

	private void groupBox1_Enter(object sender, EventArgs e)
	{
	}

	private void domainUpDown1_SelectedItemChanged(object sender, EventArgs e)
	{
	}

	private void button1_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		FLAG_READ_PIANYI = 1;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[0] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_1LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL2_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 2;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[1] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_2LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL3_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 3;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[2] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_3LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL4_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 4;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[3] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_4LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL5_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 5;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[4] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_5LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL6_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 6;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[5] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_6LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL7_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 7;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[6] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_7LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL8_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 8;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[7] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_8LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL9_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 9;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[8] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_9LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL10_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 10;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[9] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_10LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL11_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 11;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[10] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_11LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL12_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 12;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[11] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_12LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL13_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 13;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[12] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_13LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL14_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 14;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[13] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_14LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL15_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 15;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[14] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_15LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void Read_PYL16_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 16;
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[15] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_16LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button2_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_1LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp1.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp1.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL2_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_2LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp2.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp2.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL3_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_3LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp3.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp3.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL4_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_4LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp4.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp4.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL5_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_5LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp5.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp5.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL6_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_6LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp6.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp6.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL7_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_7LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp7.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp7.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL8_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_8LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp8.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp8.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL9_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_9LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp9.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp9.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL10_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_10LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp10.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp10.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL11_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_11LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp11.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp11.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL12_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_12LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp12.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp12.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL13_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_13LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp13.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp13.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL14_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_14LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp14.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp14.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL15_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_15LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp15.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp15.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void SET_PYL16_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_16LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp16.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp16.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void timer3_Tick(object sender, EventArgs e)
	{
		if (Flag_get_pt100_test_temp == 1)
		{
			Flag_get_pt100_test_temp_no_racav_100mscount++;
			if (Flag_get_pt100_test_temp_no_racav_100mscount >= 4)
			{
				Flag_get_pt100_test_temp_no_racav_100mscount = 0;
			}
		}
		else
		{
			Flag_get_pt100_test_temp_no_racav_100mscount = 0;
		}
		for (short num = 0; num < 24; num++)
		{
			if (Flag_get_pt100_set_temp[num] == 1)
			{
				Flag_get_pt100_set_temp_no_racav_100mscount[num]++;
				if (Flag_get_pt100_set_temp_no_racav_100mscount[num] >= 4)
				{
					Flag_get_pt100_set_temp_no_racav_100mscount[num] = 0;
					Flag_get_pt100_set_temp[num] = 0;
				}
			}
			else
			{
				Flag_get_pt100_set_temp_no_racav_100mscount[num] = 0;
			}
		}
		if (Flag_get_all_pt100_set_temp == 1)
		{
			Flag_get_all_pt100_test_temp_no_racav_100mscount++;
			if (Flag_get_all_pt100_test_temp_no_racav_100mscount >= 4)
			{
				Flag_get_all_pt100_test_temp_no_racav_100mscount = 0;
				Flag_get_all_pt100_set_temp = 0;
			}
		}
		else
		{
			Flag_get_all_pt100_test_temp_no_racav_100mscount = 0;
		}
		if (Flag_get_addr == 1)
		{
			Flag_get_addr_no_racav_100mscount++;
			if (Flag_get_addr_no_racav_100mscount >= 4)
			{
				Flag_get_addr_no_racav_100mscount = 0;
				Flag_get_addr = 0;
			}
		}
		else
		{
			Flag_get_addr_no_racav_100mscount = 0;
		}
		if (Flag_get_type == 1)
		{
			Flag_get_type_no_racav_100mscount++;
			if (Flag_get_type_no_racav_100mscount >= 4)
			{
				Flag_get_type_no_racav_100mscount = 0;
				Flag_get_type = 0;
			}
		}
		else
		{
			Flag_get_type_no_racav_100mscount = 0;
		}
		if (Flag_get_benji_temp == 1)
		{
			Flag_get_benji_temp_no_racav_100mscount++;
			if (Flag_get_benji_temp_no_racav_100mscount >= 4)
			{
				Flag_get_benji_temp_no_racav_100mscount = 0;
				Flag_get_benji_temp = 0;
			}
		}
		else
		{
			Flag_get_benji_temp_no_racav_100mscount = 0;
		}
	}

	private void pl_set_button_Click(object sender, EventArgs e)
	{
		Flag_get_all_pt100_set_temp = 1;
	}

	private void button1_Click_1(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			Flag_get_addr = 1;
			array[0] = 254;
			array[1] = 3;
			array[2] = 0;
			array[3] = 20;
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("读取站号失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("读取站号成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void panel1_Paint(object sender, PaintEventArgs e)
	{
	}

	private void button5_Click(object sender, EventArgs e)
	{
		saveFileDialog1.Filter = "Excel文件(*.xlsx)|*.xlsx|所有文件(*.*)|*.*";
		saveFileDialog1.DefaultExt = "xlsx";
		saveFileDialog1.AddExtension = true;
		if (saveFileDialog1.ShowDialog() != DialogResult.OK)
		{
			return;
		}
		string text = saveFileDialog1.FileName;
		if (!Path.GetExtension(text).Equals(".xlsx", StringComparison.OrdinalIgnoreCase))
		{
			text = Path.ChangeExtension(text, ".xlsx");
		}
		try
		{
			string directoryName = Path.GetDirectoryName(text);
			if (!Directory.Exists(directoryName))
			{
				Directory.CreateDirectory(directoryName);
			}
			if (!File.Exists(text))
			{
				CreateSimpleExcelFile(text);
				MessageBox.Show("已创建Excel文件: " + Path.GetFileName(text), "创建成功", MessageBoxButtons.OK, MessageBoxIcon.Asterisk);
			}
			else
			{
				MessageBox.Show("文件已存在: " + Path.GetFileName(text), "文件已存在", MessageBoxButtons.OK, MessageBoxIcon.Asterisk);
			}
			textBox2.Text = text;
		}
		catch (Exception ex)
		{
			MessageBox.Show("创建文件时出错: " + ex.Message, "错误", MessageBoxButtons.OK, MessageBoxIcon.Hand);
		}
	}

	private void CreateSimpleExcelFile(string filePath)
	{
		ExcelPackage.License.SetNonCommercialPersonal("My Name");
		using ExcelPackage excelPackage = new ExcelPackage();
		excelPackage.Workbook.Worksheets.Add("数据");
		excelPackage.SaveAs(new FileInfo(filePath));
	}

	private void domainUpDown1_SelectedItemChanged_1(object sender, EventArgs e)
	{
	}

	private void button6_Click(object sender, EventArgs e)
	{
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
		}
		else if (button6.Text == "启动存储")
		{
			button6.Text = "停止存储";
			string path = textBox2.Text;
			if (!File.Exists(path))
			{
				button6.Text = "启动存储";
				button5.Enabled = true;
				if (cts != null)
				{
					cts.Cancel();
				}
				MessageBox.Show("请选择保存目录");
			}
			else
			{
				jilu_num = 1uL;
				timer4.Interval = 1000;
				timer4.Start();
				cts = new CancellationTokenSource();
				StartSave();
			}
		}
		else
		{
			button6.Text = "启动存储";
			button5.Enabled = true;
			timer4.Stop();
			if (cts != null)
			{
				cts.Cancel();
			}
		}
	}

	private void StartSave()
	{
		Task task = new Task(delegate
		{
			AsyncMethod(cts.Token);
		}, cts.Token);
		task.Start();
	}

	private IWorkbook CreateWorkBook(string filepath)
	{
		if (Path.GetExtension(filepath) == ".xls")
		{
			return new HSSFWorkbook();
		}
		return new XSSFWorkbook();
	}

	private void AsyncMethod(CancellationToken token)
	{
		while (!token.IsCancellationRequested)
		{
			Console.WriteLine(DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") + "记录数据");
			try
			{
				string text = textBox2.Text;
				IWorkbook workbook = WorkbookFactory.Create(text);
				ISheet sheetAt = workbook.GetSheetAt(0);
				int lastRowNum = sheetAt.LastRowNum;
				Console.WriteLine("当前行数" + lastRowNum);
				if (lastRowNum == 0)
				{
					Console.WriteLine("创建新行");
					IRow row = sheetAt.CreateRow(0);
					ICell cell = row.CreateCell(0);
					cell.SetCellValue("时间");
					for (int i = 1; i <= 24; i++)
					{
						ICell cell2 = row.CreateCell(i);
						cell2.SetCellValue("通道" + i);
					}
				}
				lastRowNum++;
				IRow row2 = sheetAt.CreateRow(lastRowNum);
				ICell cell3 = row2.CreateCell(0);
				cell3.SetCellValue(DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss"));
				ICell cell4 = row2.CreateCell(1);
				cell4.SetCellValue(textBox5.Text);
				ICell cell5 = row2.CreateCell(2);
				cell5.SetCellValue(textBox6.Text);
				ICell cell6 = row2.CreateCell(3);
				cell6.SetCellValue(textBox7.Text);
				ICell cell7 = row2.CreateCell(4);
				cell7.SetCellValue(textBox8.Text);
				ICell cell8 = row2.CreateCell(5);
				cell8.SetCellValue(textBox9.Text);
				ICell cell9 = row2.CreateCell(6);
				cell9.SetCellValue(textBox10.Text);
				ICell cell10 = row2.CreateCell(7);
				cell10.SetCellValue(textBox11.Text);
				ICell cell11 = row2.CreateCell(8);
				cell11.SetCellValue(textBox12.Text);
				ICell cell12 = row2.CreateCell(9);
				cell12.SetCellValue(textBox13.Text);
				ICell cell13 = row2.CreateCell(10);
				cell13.SetCellValue(textBox14.Text);
				ICell cell14 = row2.CreateCell(11);
				cell14.SetCellValue(textBox15.Text);
				ICell cell15 = row2.CreateCell(12);
				cell15.SetCellValue(textBox16.Text);
				ICell cell16 = row2.CreateCell(13);
				cell16.SetCellValue(textBox17.Text);
				ICell cell17 = row2.CreateCell(14);
				cell17.SetCellValue(textBox18.Text);
				ICell cell18 = row2.CreateCell(15);
				cell18.SetCellValue(textBox19.Text);
				ICell cell19 = row2.CreateCell(16);
				cell19.SetCellValue(textBox20.Text);
				ICell cell20 = row2.CreateCell(17);
				cell20.SetCellValue(textBox29.Text);
				ICell cell21 = row2.CreateCell(18);
				cell21.SetCellValue(textBox28.Text);
				ICell cell22 = row2.CreateCell(19);
				cell22.SetCellValue(textBox27.Text);
				ICell cell23 = row2.CreateCell(20);
				cell23.SetCellValue(textBox26.Text);
				ICell cell24 = row2.CreateCell(21);
				cell24.SetCellValue(textBox25.Text);
				ICell cell25 = row2.CreateCell(22);
				cell25.SetCellValue(textBox24.Text);
				ICell cell26 = row2.CreateCell(23);
				cell26.SetCellValue(textBox23.Text);
				ICell cell27 = row2.CreateCell(24);
				cell27.SetCellValue(textBox22.Text);
				using Stream stream = File.OpenWrite(text);
				Console.WriteLine("处理完成");
				workbook.Write(stream);
			}
			catch (Exception ex)
			{
				Console.WriteLine(ex.Message);
			}
			if (int.TryParse(domainUpDown1.Text, out var result))
			{
				Thread.Sleep(TimeSpan.FromSeconds(result));
			}
			else
			{
				Thread.Sleep(TimeSpan.FromSeconds(1.0));
			}
		}
		Console.WriteLine("被停止");
	}

	public void dingshi_save()
	{
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		jilu_num++;
		now = Convert.ToDateTime(now);
	}

	private void timer4_Tick(object sender, EventArgs e)
	{
		dingshi_save();
	}

	private async void button2_Click_2(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			MessageBox.Show("请打开串口！！！");
			checkBox3.Checked = false;
			return;
		}
		string[] baudRates = new string[8] { "1200", "2400", "4800", "9600", "19200", "38400", "57600", "115200" };
		string[] parities = new string[3] { "None", "Odd", "Even" };
		string originalPortName = SpCom.PortName;
		_ = SpCom.BaudRate;
		_ = SpCom.Parity;
		button2.Enabled = false;
		try
		{
			if (SpCom.IsOpen)
			{
				SpCom.DataReceived -= SpCom_DataReceived;
				await Task.Delay(300);
				SpCom.DiscardInBuffer();
				SpCom.DiscardOutBuffer();
				SpCom.Close();
			}
			string[] array = baudRates;
			foreach (string baudRateStr in array)
			{
				string[] array2 = parities;
				foreach (string parityStr in array2)
				{
					try
					{
						int baudRate = int.Parse(baudRateStr);
						Parity parity = Parity.None;
						if (parityStr == "Odd")
						{
							parity = Parity.Odd;
						}
						else if (parityStr == "Even")
						{
							parity = Parity.Even;
						}
						SpCom.PortName = originalPortName;
						SpCom.BaudRate = baudRate;
						SpCom.Parity = parity;
						SpCom.DataBits = 8;
						SpCom.StopBits = StopBits.One;
						SpCom.Open();
						SpCom.DataReceived += SpCom_DataReceived;
						byte[] buffer = new byte[40];
						_ = new byte[2];
						buffer[0] = 254;
						buffer[1] = 6;
						buffer[2] = 0;
						buffer[3] = 48;
						buffer[4] = 0;
						buffer[5] = 1;
						byte[] arr = CRC16LH(buffer, 6);
						buffer[6] = arr[0];
						buffer[7] = arr[1];
						SpCom.DiscardInBuffer();
						SpCom.DiscardOutBuffer();
						SpCom.Write(buffer, 0, 8);
						my_reset = false;
						string result = string.Empty;
						DateTime time1 = DateTime.Now;
						for (int k = 0; k < 8; k++)
						{
							result += Convert.ToString(buffer[k], 16).PadLeft(2, '0');
							result += " ";
						}
						string result2 = "[" + time1.ToLongTimeString() + time1.AddHours(8.0).ToString(".fff]-");
						result = result.ToUpper();
						if (txtReceive.InvokeRequired)
						{
							txtReceive.Invoke((Action)delegate
							{
								txtReceive.SelectionStart = txtReceive.TextLength;
								txtReceive.SelectionColor = Color.Blue;
								txtReceive.AppendText(result2);
								txtReceive.AppendText($"TX-> (Baud:{baudRate}, Parity:{parityStr}): ");
								txtReceive.AppendText(result);
								txtReceive.AppendText("\r\n");
								txtReceive.ScrollToCaret();
							});
						}
						else
						{
							txtReceive.SelectionStart = txtReceive.TextLength;
							txtReceive.SelectionColor = Color.Blue;
							txtReceive.AppendText(result2);
							txtReceive.AppendText($"TX-> (Baud:{baudRate}, Parity:{parityStr}): ");
							txtReceive.AppendText(result);
							txtReceive.AppendText("\r\n");
							txtReceive.ScrollToCaret();
						}
						await Task.Delay(250);
						try
						{
							_ = SpCom.BytesToRead;
						}
						catch
						{
							if (SpCom.IsOpen)
							{
								SpCom.DataReceived -= SpCom_DataReceived;
								SpCom.DiscardInBuffer();
								SpCom.Close();
							}
							goto end_IL_0300;
						}
						if (SpCom.IsOpen)
						{
							SpCom.DataReceived -= SpCom_DataReceived;
							SpCom.DiscardInBuffer();
							SpCom.Close();
						}
						await Task.Delay(50);
						goto IL_096a;
						end_IL_0300:;
					}
					catch (Exception)
					{
						await Task.Delay(10);
					}
					continue;
					IL_096a:
					if (my_reset)
					{
						MessageBox.Show("恢复出厂设置成功！ 当前站号1、波特率9600、校验位无校验", "提示", MessageBoxButtons.OK, MessageBoxIcon.Asterisk);
						txtReceive.AppendText("恢复出厂设置成功！\r\n");
						if (SpCom.IsOpen)
						{
							SpCom.DataReceived -= SpCom_DataReceived;
							SpCom.Close();
						}
						await Task.Delay(100);
						SpCom.PortName = cboPortName.Text;
						SpCom.BaudRate = 9600;
						SpCom.Parity = Parity.None;
						SpCom.DataBits = 8;
						SpCom.StopBits = StopBits.One;
						SpCom.Open();
						SpCom.DataReceived += SpCom_DataReceived;
						cboBaudRate.Text = "9600";
						cboTest.Text = "None";
						cboData.Text = "8";
						cboStop.Text = "1";
						new_addr_textBox.Text = "1";
						break;
					}
				}
			}
		}
		catch (Exception)
		{
		}
		finally
		{
			if (!my_reset)
			{
				MessageBox.Show("恢复出厂失败，请检查接线和端口号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
				txtReceive.AppendText("恢复出厂失败，请检查接线和端口号是否正确！\r\n");
			}
			try
			{
				if (SpCom.IsOpen)
				{
					SpCom.DataReceived -= SpCom_DataReceived;
					SpCom.Close();
				}
				await Task.Delay(100);
				SpCom.PortName = originalPortName;
				SpCom.BaudRate = 9600;
				SpCom.Parity = Parity.None;
				SpCom.DataBits = 8;
				SpCom.StopBits = StopBits.One;
				SpCom.Open();
				SpCom.DataReceived += SpCom_DataReceived;
			}
			catch
			{
			}
			if (button2.InvokeRequired)
			{
				button2.Invoke((Action)delegate
				{
					button2.Enabled = true;
				});
			}
			else
			{
				button2.Enabled = true;
			}
		}
	}

	private void button9_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		DialogResult dialogResult = MessageBox.Show("只允许接一个设备，否则所有设备都会被设置！\n点击确定进行设置，点击取消退出设置。", "警告", MessageBoxButtons.OKCancel, MessageBoxIcon.Exclamation, MessageBoxDefaultButton.Button2);
		if (dialogResult == DialogResult.Cancel)
		{
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		uint num = 0u;
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = 17;
			array[4] = 0;
			array[5] = (byte)comboBox3.SelectedIndex;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("设置电阻值失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("设置电阻值成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button13_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		DialogResult dialogResult = MessageBox.Show("只允许接一个设备，否则所有设备都会被设置！\n点击确定进行设置，点击取消退出设置。", "警告", MessageBoxButtons.OKCancel, MessageBoxIcon.Exclamation, MessageBoxDefaultButton.Button2);
		if (dialogResult == DialogResult.Cancel)
		{
			comboBox2.SelectedIndexChanged -= comboBox2_SelectedIndexChanged_1;
			comboBox2.SelectedIndex = -1;
			comboBox2.SelectedIndexChanged += comboBox2_SelectedIndexChanged_1;
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		uint num = 0u;
		byte[] bytes = new byte[40];
		string text = Encoding.GetEncoding("GB2312").GetString(bytes);
		string text2 = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = 19;
			array[4] = 0;
			if (comboBox2.Text == "None")
			{
				array[5] = 0;
			}
			else if (comboBox2.Text == "Odd")
			{
				array[5] = 1;
			}
			else if (comboBox2.Text == "Even")
			{
				array[5] = 2;
			}
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text2 += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text2 += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text2 = text2.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text2);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("设置校验位失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("设置校验位成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button11_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		DialogResult dialogResult = MessageBox.Show("只允许接一个设备，否则所有设备都会被设置！\n点击确定进行设置，点击取消退出设置。", "警告", MessageBoxButtons.OKCancel, MessageBoxIcon.Exclamation, MessageBoxDefaultButton.Button2);
		if (dialogResult == DialogResult.Cancel)
		{
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		uint num = 0u;
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = 18;
			array[4] = 0;
			array[5] = (byte)comboBox4.SelectedIndex;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("设置B值失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("设置B值成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button7_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			Flag_get_R = 1;
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = 17;
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("读取电阻值失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("读取电阻值成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button10_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			Flag_get_B = 1;
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = 18;
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("读取B值失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("读取B值成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button12_Click(object sender, EventArgs e)
	{
	}

	private void button14_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		uint num = 0u;
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = 17;
			array[4] = 0;
			array[5] = 6;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("设置B值失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("设置B值成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button18_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = 17;
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(textBox4.Text)) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(textBox4.Text));
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("设置电阻值失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("设置电阻值成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button16_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = 18;
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(textBox21.Text)) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(textBox21.Text));
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("设置B失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("设置B值成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button17_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			Flag_get_R_2 = 1;
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = 17;
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("读取电阻值失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("读取电阻值成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button15_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "打开串口")
		{
			checkBox3.Checked = false;
			MessageBox.Show("请打开串口！！！");
			return;
		}
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			Flag_get_B_2 = 1;
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = 18;
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			Flag_UartRX_data = 0;
			Stopwatch stopwatch = Stopwatch.StartNew();
			while (stopwatch.ElapsedMilliseconds < 500)
			{
				Application.DoEvents();
			}
			if (Flag_UartRX_data == 0)
			{
				MessageBox.Show("读取B失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
			else
			{
				txtReceive.AppendText("读取B值成功！\r\n");
			}
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void checkBox6_CheckedChanged_1(object sender, EventArgs e)
	{
		if (checkBox6.Checked)
		{
			checkBox2.Checked = false;
			checkBox1.Checked = false;
			checkBox4.Checked = false;
			checkBox5.Checked = false;
			checkBox7.Checked = false;
		}
	}

	private void domainUpDown3_SelectedItemChanged(object sender, EventArgs e)
	{
	}

	private void button33_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[16] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_17LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button31_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_18LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp18.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp18.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button29_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_19LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp19.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp19.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button27_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_20LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp20.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp20.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button25_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_21LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp21.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp21.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button23_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_22LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp22.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp22.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button21_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_23LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp23.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp23.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button19_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 6;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_24LU_BC_TEMP);
			array[4] = (byte)(Convert.ToInt16(Convert.ToDouble(PYL_Temp24.Text) * 10.0) >> 8);
			array[5] = (byte)Convert.ToInt16(Convert.ToDouble(PYL_Temp24.Text) * 10.0);
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_set_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button34_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 17;
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[16] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_17LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button32_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 18;
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[17] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_18LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button30_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 19;
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[18] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_19LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button28_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 20;
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[19] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_20LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button26_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 21;
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[20] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_21LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button24_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 22;
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[21] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_22LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button22_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 23;
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[22] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_23LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button20_Click(object sender, EventArgs e)
	{
		FLAG_READ_PIANYI = 24;
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		Flag_get_pt100_set_temp[23] = 1;
		Flag_get_all_pt100_set_temp = 1;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = Convert.ToByte(new_addr_textBox.Text);
			array[1] = 3;
			array[2] = 0;
			array[3] = (byte)Convert.ToUInt16(SET_24LU_BC_TEMP);
			array[4] = 0;
			array[5] = 1;
			array2 = CRC16LH(array, 6);
			array[6] = array2[0];
			array[7] = array2[1];
			SpCom.Write(array, 0, 8);
			string text = string.Empty;
			string empty = string.Empty;
			DateTime now = DateTime.Now;
			for (int i = 0; i < 8; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
			pianyi_read_UartResponse(ref Flag_UartRX_data);
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void cboTest_SelectedIndexChanged(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "关闭串口")
		{
			SpCom.DataReceived -= SpCom_DataReceived;
			SpCom.Close();
			SpCom.PortName = cboPortName.Text;
			SpCom.BaudRate = int.Parse(cboBaudRate.Text);
			SpCom.DataBits = int.Parse(cboData.Text);
			SpCom.Parity = (Parity)Enum.Parse(typeof(Parity), cboTest.Text);
			SpCom.StopBits = (StopBits)Enum.Parse(typeof(StopBits), cboStop.Text);
			SpCom.Open();
			SpCom.DataReceived += SpCom_DataReceived;
		}
	}

	private void cboPortName_SelectedIndexChanged(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "关闭串口")
		{
			try
			{
				SpCom.DataReceived -= SpCom_DataReceived;
				SpCom.Close();
				SpCom.PortName = cboPortName.Text;
				SpCom.BaudRate = int.Parse(cboBaudRate.Text);
				SpCom.DataBits = int.Parse(cboData.Text);
				SpCom.Parity = (Parity)Enum.Parse(typeof(Parity), cboTest.Text);
				SpCom.StopBits = (StopBits)Enum.Parse(typeof(StopBits), cboStop.Text);
				SpCom.Open();
				SpCom.DataReceived += SpCom_DataReceived;
				return;
			}
			catch (UnauthorizedAccessException)
			{
				string text = cboPortName.Text;
				bool flag = false;
				foreach (string item in cboPortName.Items)
				{
					if (item != text)
					{
						try
						{
							using SerialPort serialPort = new SerialPort();
							serialPort.PortName = item;
							serialPort.Open();
							serialPort.Close();
							cboPortName.SelectedItem = item;
							flag = true;
							MessageBox.Show("端口 " + text + " 被占用，已自动切换到 " + item, "端口切换提示", MessageBoxButtons.OK, MessageBoxIcon.Asterisk);
						}
						catch
						{
							continue;
						}
						break;
					}
				}
				if (!flag)
				{
					MessageBox.Show("端口 " + text + " 被占用，且未找到其他可用端口！", "端口占用提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
				}
				return;
			}
			catch (Exception ex2)
			{
				MessageBox.Show("打开端口失败: " + ex2.Message, "错误提示", MessageBoxButtons.OK, MessageBoxIcon.Hand);
				return;
			}
		}
		try
		{
			using SerialPort serialPort2 = new SerialPort();
			serialPort2.PortName = cboPortName.Text;
			serialPort2.Open();
			serialPort2.Close();
		}
		catch (UnauthorizedAccessException)
		{
			string text3 = cboPortName.Text;
			bool flag2 = false;
			foreach (string item2 in cboPortName.Items)
			{
				if (!(item2 != text3))
				{
					continue;
				}
				try
				{
					using SerialPort serialPort3 = new SerialPort();
					serialPort3.PortName = item2;
					serialPort3.Open();
					serialPort3.Close();
					cboPortName.SelectedItem = item2;
					flag2 = true;
					MessageBox.Show("端口 " + text3 + " 被占用，已自动切换到 " + item2, "端口切换提示", MessageBoxButtons.OK, MessageBoxIcon.Asterisk);
				}
				catch
				{
					continue;
				}
				break;
			}
			if (!flag2)
			{
				MessageBox.Show("端口 " + text3 + " 被占用，且未找到其他可用端口！", "端口占用提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
		}
		catch (Exception ex4)
		{
			MessageBox.Show("检查端口时出错: " + ex4.Message, "错误提示", MessageBoxButtons.OK, MessageBoxIcon.Hand);
		}
	}

	private void cboBaudRate_SelectedIndexChanged(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "关闭串口")
		{
			SpCom.DataReceived -= SpCom_DataReceived;
			SpCom.Close();
			SpCom.PortName = cboPortName.Text;
			SpCom.BaudRate = int.Parse(cboBaudRate.Text);
			SpCom.DataBits = int.Parse(cboData.Text);
			SpCom.Parity = (Parity)Enum.Parse(typeof(Parity), cboTest.Text);
			SpCom.StopBits = (StopBits)Enum.Parse(typeof(StopBits), cboStop.Text);
			SpCom.Open();
			SpCom.DataReceived += SpCom_DataReceived;
		}
	}

	private void scan_port_Click(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		try
		{
			string[] portNames = SerialPort.GetPortNames();
			cboPortName.Items.Clear();
			if (portNames.Length != 0)
			{
				string[] array = portNames;
				foreach (string item in array)
				{
					cboPortName.Items.Add(item);
				}
				cboPortName.Text = portNames[0];
			}
			else
			{
				MessageBox.Show("未检测到可用串口！\n\n请安装USB转485串口驱动（如CH340、CP2102、FT232等），\n安装后重新点击【扫描串口】按钮。", "无可用串口", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
			}
		}
		catch (Exception ex)
		{
			MessageBox.Show("扫描串口时发生异常：" + ex.Message + "\n\n可能缺少串口驱动，请安装USB转485串口驱动。", "串口扫描异常", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
		}
	}

	private void comboBox1_SelectedIndexChanged(object sender, EventArgs e)
	{
	}

	private void comboBox2_SelectedIndexChanged_1(object sender, EventArgs e)
	{
	}

	private void label6_Click(object sender, EventArgs e)
	{
	}

	private void button_clear_txt_Click(object sender, EventArgs e)
	{
		txtReceive.Clear();
	}

	private void txtReceive_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox2_TextChanged_1(object sender, EventArgs e)
	{
	}

	private void cboData_SelectedIndexChanged(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		if (btnOpenPort.Text == "关闭串口")
		{
			SpCom.DataReceived -= SpCom_DataReceived;
			SpCom.Close();
			SpCom.PortName = cboPortName.Text;
			SpCom.BaudRate = int.Parse(cboBaudRate.Text);
			SpCom.DataBits = int.Parse(cboData.Text);
			SpCom.Parity = (Parity)Enum.Parse(typeof(Parity), cboTest.Text);
			SpCom.StopBits = (StopBits)Enum.Parse(typeof(StopBits), cboStop.Text);
			SpCom.Open();
			SpCom.DataReceived += SpCom_DataReceived;
		}
	}

	private void button3_Click_1(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = 254;
			array[1] = 5;
			array[2] = 0;
			array[3] = 5;
			array[4] = 106;
			array[5] = 105;
			array[6] = 97;
			array[7] = 109;
			array[8] = 105;
			array[9] = 58;
			array[10] = 11;
			SpCom.Write(array, 0, 11);
			for (int i = 0; i < 11; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void button4_Click_2(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
		byte[] array = new byte[40];
		byte[] array2 = new byte[2];
		string text = string.Empty;
		string empty = string.Empty;
		DateTime now = DateTime.Now;
		if (btnOpenPort.Text == "关闭串口")
		{
			array[0] = 254;
			array[1] = 8;
			array[2] = 0;
			array[3] = 5;
			array[4] = 106;
			array[5] = 105;
			array[6] = 97;
			array[7] = 109;
			array[8] = 105;
			array[9] = 251;
			array[10] = 146;
			SpCom.Write(array, 0, 11);
			for (int i = 0; i < 11; i++)
			{
				text += Convert.ToString(array[i], 16).PadLeft(2, '0');
				text += " ";
			}
			now = Convert.ToDateTime(now);
			empty = "[" + now.ToLongTimeString() + now.AddHours(8.0).ToString(".fff]-");
			text = text.ToUpper();
			txtReceive.SelectionStart = txtReceive.TextLength;
			txtReceive.SelectionColor = Color.Blue;
			txtReceive.AppendText(empty);
			txtReceive.AppendText("TX:-> ");
			txtReceive.AppendText(text);
			txtReceive.AppendText("\r\n");
			txtReceive.ScrollToCaret();
		}
		else
		{
			MessageBox.Show("请打开串口！！！");
		}
	}

	private void new_addr_textBox_TextChanged(object sender, EventArgs e)
	{
	}

	private void comboBox3_SelectedIndexChanged(object sender, EventArgs e)
	{
	}

	private void comboBox4_SelectedIndexChanged(object sender, EventArgs e)
	{
	}

	private void textBox5_TextChanged(object sender, EventArgs e)
	{
	}

	private void label10_Click_1(object sender, EventArgs e)
	{
	}

	private void textBox6_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox7_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox8_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox9_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox12_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox10_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox11_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox13_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox14_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox15_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox16_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox17_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox18_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox19_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox20_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox29_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox28_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox27_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox26_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox25_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox24_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox23_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox22_TextChanged_1(object sender, EventArgs e)
	{
	}

	private void textBox1_TextChanged(object sender, EventArgs e)
	{
	}

	private void textBox30_TextChanged(object sender, EventArgs e)
	{
	}

	private void button8_Click_1(object sender, EventArgs e)
	{
		checkBox3.Checked = false;
	}

	private void pianyi_read_UartResponse(ref int Flag_UartRX_data)
	{
		txtReceive.ScrollToCaret();
		Flag_UartRX_data = 0;
		Stopwatch stopwatch = Stopwatch.StartNew();
		while (stopwatch.ElapsedMilliseconds < 500)
		{
			Application.DoEvents();
		}
		if (Flag_UartRX_data == 0)
		{
			MessageBox.Show("读取偏移量失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
		}
		else
		{
			txtReceive.AppendText("读取偏移量成功！\r\n");
		}
	}

	private void pianyi_set_UartResponse(ref int Flag_UartRX_data)
	{
		txtReceive.ScrollToCaret();
		Flag_UartRX_data = 0;
		Stopwatch stopwatch = Stopwatch.StartNew();
		while (stopwatch.ElapsedMilliseconds < 500)
		{
			Application.DoEvents();
		}
		if (Flag_UartRX_data == 0)
		{
			MessageBox.Show("设置偏移量失败！请检查接线、端口号或者波特率、站号是否正确！", "提示", MessageBoxButtons.OK, MessageBoxIcon.Exclamation);
		}
		else
		{
			txtReceive.AppendText("设置偏移量成功！\r\n");
		}
	}

	private void ChannelTextBox_TextChanged(object sender, EventArgs e)
	{
		int num = 0;
		if (checkBox6.Checked)
		{
			num = 24;
		}
		else if (checkBox5.Checked)
		{
			num = 16;
		}
		else if (checkBox4.Checked)
		{
			num = 8;
		}
		else if (checkBox2.Checked)
		{
			num = 4;
		}
		else if (checkBox1.Checked)
		{
			num = 2;
		}
		bool flag = false;
		for (int i = 0; i < num; i++)
		{
			TextBox textBox = channelTextBoxes[i];
			if (!double.TryParse(textBox.Text, out var _))
			{
				textBox.BackColor = Color.Red;
				flag = true;
			}
		}
	}

	private void PYL_Temp24_SelectedItemChanged(object sender, EventArgs e)
	{
	}

	private void PYL_Temp22_SelectedItemChanged(object sender, EventArgs e)
	{
	}

	private void PYL_Temp21_SelectedItemChanged(object sender, EventArgs e)
	{
	}

	private void PYL_Temp20_SelectedItemChanged(object sender, EventArgs e)
	{
	}

	private void PYL_Temp19_SelectedItemChanged(object sender, EventArgs e)
	{
	}

	private void PYL_Temp18_SelectedItemChanged(object sender, EventArgs e)
	{
	}

	private void PYL_Temp17_SelectedItemChanged(object sender, EventArgs e)
	{
	}

	private void checkBox7_CheckedChanged(object sender, EventArgs e)
	{
		if (checkBox7.Checked)
		{
			checkBox2.Checked = false;
			checkBox1.Checked = false;
			checkBox4.Checked = false;
			checkBox5.Checked = false;
			checkBox6.Checked = false;
		}
	}

	private void label10_Click(object sender, EventArgs e)
	{
	}

	protected override void Dispose(bool disposing)
	{
		if (disposing && components != null)
		{
			components.Dispose();
		}
		base.Dispose(disposing);
	}

	private void InitializeComponent()
	{
		this.components = new System.ComponentModel.Container();
		this.btnOpenPort = new System.Windows.Forms.Button();
		this.label1 = new System.Windows.Forms.Label();
		this.label2 = new System.Windows.Forms.Label();
		this.label3 = new System.Windows.Forms.Label();
		this.label4 = new System.Windows.Forms.Label();
		this.label5 = new System.Windows.Forms.Label();
		this.cboPortName = new System.Windows.Forms.ComboBox();
		this.cboBaudRate = new System.Windows.Forms.ComboBox();
		this.cboTest = new System.Windows.Forms.ComboBox();
		this.cboData = new System.Windows.Forms.ComboBox();
		this.cboStop = new System.Windows.Forms.ComboBox();
		this.panel1 = new System.Windows.Forms.Panel();
		this.checkBox3 = new System.Windows.Forms.CheckBox();
		this.label9 = new System.Windows.Forms.Label();
		this.textBox3 = new System.Windows.Forms.TextBox();
		this.label11 = new System.Windows.Forms.Label();
		this.new_addr_textBox = new System.Windows.Forms.TextBox();
		this.set_addr_button = new System.Windows.Forms.Button();
		this.cal_button = new System.Windows.Forms.Button();
		this.label12 = new System.Windows.Forms.Label();
		this.timer1 = new System.Windows.Forms.Timer(this.components);
		this.timer2 = new System.Windows.Forms.Timer(this.components);
		this.comboBox1 = new System.Windows.Forms.ComboBox();
		this.label16 = new System.Windows.Forms.Label();
		this.textBox5 = new System.Windows.Forms.TextBox();
		this.panel4 = new System.Windows.Forms.Panel();
		this.label40 = new System.Windows.Forms.Label();
		this.label82 = new System.Windows.Forms.Label();
		this.textBox20 = new System.Windows.Forms.TextBox();
		this.label41 = new System.Windows.Forms.Label();
		this.textBox22 = new System.Windows.Forms.TextBox();
		this.label42 = new System.Windows.Forms.Label();
		this.label83 = new System.Windows.Forms.Label();
		this.textBox19 = new System.Windows.Forms.TextBox();
		this.label43 = new System.Windows.Forms.Label();
		this.label84 = new System.Windows.Forms.Label();
		this.label44 = new System.Windows.Forms.Label();
		this.textBox18 = new System.Windows.Forms.TextBox();
		this.textBox23 = new System.Windows.Forms.TextBox();
		this.label45 = new System.Windows.Forms.Label();
		this.label46 = new System.Windows.Forms.Label();
		this.label85 = new System.Windows.Forms.Label();
		this.textBox17 = new System.Windows.Forms.TextBox();
		this.label47 = new System.Windows.Forms.Label();
		this.label86 = new System.Windows.Forms.Label();
		this.label32 = new System.Windows.Forms.Label();
		this.textBox16 = new System.Windows.Forms.TextBox();
		this.textBox24 = new System.Windows.Forms.TextBox();
		this.label33 = new System.Windows.Forms.Label();
		this.label87 = new System.Windows.Forms.Label();
		this.label34 = new System.Windows.Forms.Label();
		this.textBox15 = new System.Windows.Forms.TextBox();
		this.label88 = new System.Windows.Forms.Label();
		this.label35 = new System.Windows.Forms.Label();
		this.label36 = new System.Windows.Forms.Label();
		this.textBox25 = new System.Windows.Forms.TextBox();
		this.textBox14 = new System.Windows.Forms.TextBox();
		this.label37 = new System.Windows.Forms.Label();
		this.label89 = new System.Windows.Forms.Label();
		this.label38 = new System.Windows.Forms.Label();
		this.textBox13 = new System.Windows.Forms.TextBox();
		this.label90 = new System.Windows.Forms.Label();
		this.label39 = new System.Windows.Forms.Label();
		this.label24 = new System.Windows.Forms.Label();
		this.textBox26 = new System.Windows.Forms.TextBox();
		this.textBox12 = new System.Windows.Forms.TextBox();
		this.label25 = new System.Windows.Forms.Label();
		this.label91 = new System.Windows.Forms.Label();
		this.label26 = new System.Windows.Forms.Label();
		this.textBox11 = new System.Windows.Forms.TextBox();
		this.label92 = new System.Windows.Forms.Label();
		this.label27 = new System.Windows.Forms.Label();
		this.label28 = new System.Windows.Forms.Label();
		this.textBox27 = new System.Windows.Forms.TextBox();
		this.textBox10 = new System.Windows.Forms.TextBox();
		this.label29 = new System.Windows.Forms.Label();
		this.label93 = new System.Windows.Forms.Label();
		this.label30 = new System.Windows.Forms.Label();
		this.textBox9 = new System.Windows.Forms.TextBox();
		this.label94 = new System.Windows.Forms.Label();
		this.label31 = new System.Windows.Forms.Label();
		this.label22 = new System.Windows.Forms.Label();
		this.textBox28 = new System.Windows.Forms.TextBox();
		this.textBox8 = new System.Windows.Forms.TextBox();
		this.label23 = new System.Windows.Forms.Label();
		this.label95 = new System.Windows.Forms.Label();
		this.label20 = new System.Windows.Forms.Label();
		this.textBox7 = new System.Windows.Forms.TextBox();
		this.label96 = new System.Windows.Forms.Label();
		this.label21 = new System.Windows.Forms.Label();
		this.label18 = new System.Windows.Forms.Label();
		this.textBox29 = new System.Windows.Forms.TextBox();
		this.textBox6 = new System.Windows.Forms.TextBox();
		this.label19 = new System.Windows.Forms.Label();
		this.label97 = new System.Windows.Forms.Label();
		this.label17 = new System.Windows.Forms.Label();
		this.checkBox1 = new System.Windows.Forms.CheckBox();
		this.checkBox2 = new System.Windows.Forms.CheckBox();
		this.checkBox4 = new System.Windows.Forms.CheckBox();
		this.checkBox5 = new System.Windows.Forms.CheckBox();
		this.label7 = new System.Windows.Forms.Label();
		this.PYL_Temp1 = new System.Windows.Forms.DomainUpDown();
		this.Read_PYL1 = new System.Windows.Forms.Button();
		this.SET_PYL1 = new System.Windows.Forms.Button();
		this.label8 = new System.Windows.Forms.Label();
		this.label13 = new System.Windows.Forms.Label();
		this.SET_PYL2 = new System.Windows.Forms.Button();
		this.Read_PYL2 = new System.Windows.Forms.Button();
		this.PYL_Temp2 = new System.Windows.Forms.DomainUpDown();
		this.label14 = new System.Windows.Forms.Label();
		this.label15 = new System.Windows.Forms.Label();
		this.SET_PYL3 = new System.Windows.Forms.Button();
		this.Read_PYL3 = new System.Windows.Forms.Button();
		this.PYL_Temp3 = new System.Windows.Forms.DomainUpDown();
		this.label48 = new System.Windows.Forms.Label();
		this.label49 = new System.Windows.Forms.Label();
		this.SET_PYL4 = new System.Windows.Forms.Button();
		this.Read_PYL4 = new System.Windows.Forms.Button();
		this.PYL_Temp4 = new System.Windows.Forms.DomainUpDown();
		this.label50 = new System.Windows.Forms.Label();
		this.label51 = new System.Windows.Forms.Label();
		this.SET_PYL5 = new System.Windows.Forms.Button();
		this.Read_PYL5 = new System.Windows.Forms.Button();
		this.PYL_Temp5 = new System.Windows.Forms.DomainUpDown();
		this.label52 = new System.Windows.Forms.Label();
		this.label53 = new System.Windows.Forms.Label();
		this.SET_PYL6 = new System.Windows.Forms.Button();
		this.Read_PYL6 = new System.Windows.Forms.Button();
		this.PYL_Temp6 = new System.Windows.Forms.DomainUpDown();
		this.label54 = new System.Windows.Forms.Label();
		this.label55 = new System.Windows.Forms.Label();
		this.SET_PYL7 = new System.Windows.Forms.Button();
		this.Read_PYL7 = new System.Windows.Forms.Button();
		this.PYL_Temp7 = new System.Windows.Forms.DomainUpDown();
		this.label56 = new System.Windows.Forms.Label();
		this.label57 = new System.Windows.Forms.Label();
		this.SET_PYL8 = new System.Windows.Forms.Button();
		this.Read_PYL8 = new System.Windows.Forms.Button();
		this.PYL_Temp8 = new System.Windows.Forms.DomainUpDown();
		this.label58 = new System.Windows.Forms.Label();
		this.label59 = new System.Windows.Forms.Label();
		this.SET_PYL16 = new System.Windows.Forms.Button();
		this.Read_PYL16 = new System.Windows.Forms.Button();
		this.PYL_Temp16 = new System.Windows.Forms.DomainUpDown();
		this.label60 = new System.Windows.Forms.Label();
		this.label61 = new System.Windows.Forms.Label();
		this.SET_PYL15 = new System.Windows.Forms.Button();
		this.Read_PYL15 = new System.Windows.Forms.Button();
		this.PYL_Temp15 = new System.Windows.Forms.DomainUpDown();
		this.label62 = new System.Windows.Forms.Label();
		this.label63 = new System.Windows.Forms.Label();
		this.SET_PYL14 = new System.Windows.Forms.Button();
		this.Read_PYL14 = new System.Windows.Forms.Button();
		this.PYL_Temp14 = new System.Windows.Forms.DomainUpDown();
		this.label64 = new System.Windows.Forms.Label();
		this.label65 = new System.Windows.Forms.Label();
		this.SET_PYL13 = new System.Windows.Forms.Button();
		this.Read_PYL13 = new System.Windows.Forms.Button();
		this.PYL_Temp13 = new System.Windows.Forms.DomainUpDown();
		this.label66 = new System.Windows.Forms.Label();
		this.label67 = new System.Windows.Forms.Label();
		this.SET_PYL12 = new System.Windows.Forms.Button();
		this.Read_PYL12 = new System.Windows.Forms.Button();
		this.PYL_Temp12 = new System.Windows.Forms.DomainUpDown();
		this.label68 = new System.Windows.Forms.Label();
		this.label69 = new System.Windows.Forms.Label();
		this.SET_PYL11 = new System.Windows.Forms.Button();
		this.Read_PYL11 = new System.Windows.Forms.Button();
		this.PYL_Temp11 = new System.Windows.Forms.DomainUpDown();
		this.label70 = new System.Windows.Forms.Label();
		this.label71 = new System.Windows.Forms.Label();
		this.SET_PYL10 = new System.Windows.Forms.Button();
		this.Read_PYL10 = new System.Windows.Forms.Button();
		this.PYL_Temp10 = new System.Windows.Forms.DomainUpDown();
		this.label72 = new System.Windows.Forms.Label();
		this.label73 = new System.Windows.Forms.Label();
		this.SET_PYL9 = new System.Windows.Forms.Button();
		this.Read_PYL9 = new System.Windows.Forms.Button();
		this.PYL_Temp9 = new System.Windows.Forms.DomainUpDown();
		this.label74 = new System.Windows.Forms.Label();
		this.timer3 = new System.Windows.Forms.Timer(this.components);
		this.button1 = new System.Windows.Forms.Button();
		this.button5 = new System.Windows.Forms.Button();
		this.domainUpDown1 = new System.Windows.Forms.DomainUpDown();
		this.label77 = new System.Windows.Forms.Label();
		this.textBox2 = new System.Windows.Forms.TextBox();
		this.button6 = new System.Windows.Forms.Button();
		this.folderBrowserDialog1 = new System.Windows.Forms.FolderBrowserDialog();
		this.saveFileDialog1 = new System.Windows.Forms.SaveFileDialog();
		this.timer4 = new System.Windows.Forms.Timer(this.components);
		this.temp_save_dat = new System.Windows.Forms.TextBox();
		this.button2 = new System.Windows.Forms.Button();
		this.button13 = new System.Windows.Forms.Button();
		this.label75 = new System.Windows.Forms.Label();
		this.comboBox2 = new System.Windows.Forms.ComboBox();
		this.button7 = new System.Windows.Forms.Button();
		this.button9 = new System.Windows.Forms.Button();
		this.label76 = new System.Windows.Forms.Label();
		this.comboBox3 = new System.Windows.Forms.ComboBox();
		this.comboBox4 = new System.Windows.Forms.ComboBox();
		this.button10 = new System.Windows.Forms.Button();
		this.button11 = new System.Windows.Forms.Button();
		this.label78 = new System.Windows.Forms.Label();
		this.button15 = new System.Windows.Forms.Button();
		this.button16 = new System.Windows.Forms.Button();
		this.label79 = new System.Windows.Forms.Label();
		this.button17 = new System.Windows.Forms.Button();
		this.button18 = new System.Windows.Forms.Button();
		this.label80 = new System.Windows.Forms.Label();
		this.textBox4 = new System.Windows.Forms.TextBox();
		this.textBox21 = new System.Windows.Forms.TextBox();
		this.label81 = new System.Windows.Forms.Label();
		this.checkBox6 = new System.Windows.Forms.CheckBox();
		this.label98 = new System.Windows.Forms.Label();
		this.button19 = new System.Windows.Forms.Button();
		this.button20 = new System.Windows.Forms.Button();
		this.PYL_Temp24 = new System.Windows.Forms.DomainUpDown();
		this.label99 = new System.Windows.Forms.Label();
		this.label100 = new System.Windows.Forms.Label();
		this.button21 = new System.Windows.Forms.Button();
		this.button22 = new System.Windows.Forms.Button();
		this.PYL_Temp23 = new System.Windows.Forms.DomainUpDown();
		this.label101 = new System.Windows.Forms.Label();
		this.label102 = new System.Windows.Forms.Label();
		this.button23 = new System.Windows.Forms.Button();
		this.button24 = new System.Windows.Forms.Button();
		this.PYL_Temp22 = new System.Windows.Forms.DomainUpDown();
		this.label103 = new System.Windows.Forms.Label();
		this.label104 = new System.Windows.Forms.Label();
		this.button25 = new System.Windows.Forms.Button();
		this.button26 = new System.Windows.Forms.Button();
		this.PYL_Temp21 = new System.Windows.Forms.DomainUpDown();
		this.label105 = new System.Windows.Forms.Label();
		this.label106 = new System.Windows.Forms.Label();
		this.button27 = new System.Windows.Forms.Button();
		this.button28 = new System.Windows.Forms.Button();
		this.PYL_Temp20 = new System.Windows.Forms.DomainUpDown();
		this.label107 = new System.Windows.Forms.Label();
		this.label108 = new System.Windows.Forms.Label();
		this.button29 = new System.Windows.Forms.Button();
		this.button30 = new System.Windows.Forms.Button();
		this.PYL_Temp19 = new System.Windows.Forms.DomainUpDown();
		this.label109 = new System.Windows.Forms.Label();
		this.label110 = new System.Windows.Forms.Label();
		this.button31 = new System.Windows.Forms.Button();
		this.button32 = new System.Windows.Forms.Button();
		this.PYL_Temp18 = new System.Windows.Forms.DomainUpDown();
		this.label111 = new System.Windows.Forms.Label();
		this.label112 = new System.Windows.Forms.Label();
		this.button33 = new System.Windows.Forms.Button();
		this.button34 = new System.Windows.Forms.Button();
		this.PYL_Temp17 = new System.Windows.Forms.DomainUpDown();
		this.label113 = new System.Windows.Forms.Label();
		this.scan_port = new System.Windows.Forms.Button();
		this.button_clear_txt = new System.Windows.Forms.Button();
		this.checkBox7 = new System.Windows.Forms.CheckBox();
		this.label10 = new System.Windows.Forms.Label();
		this.txtReceive = new System.Windows.Forms.RichTextBox();
		this.label6 = new System.Windows.Forms.Label();
		this.panel1.SuspendLayout();
		this.panel4.SuspendLayout();
		base.SuspendLayout();
		this.btnOpenPort.Location = new System.Drawing.Point(94, 254);
		this.btnOpenPort.Margin = new System.Windows.Forms.Padding(4);
		this.btnOpenPort.Name = "btnOpenPort";
		this.btnOpenPort.Size = new System.Drawing.Size(77, 30);
		this.btnOpenPort.TabIndex = 4;
		this.btnOpenPort.Text = "打开串口";
		this.btnOpenPort.UseVisualStyleBackColor = true;
		this.btnOpenPort.Click += new System.EventHandler(btnOpenPor_Click);
		this.label1.AutoSize = true;
		this.label1.Font = new System.Drawing.Font("宋体", 11.25f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label1.ForeColor = System.Drawing.SystemColors.ControlText;
		this.label1.Location = new System.Drawing.Point(4, 27);
		this.label1.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
		this.label1.Name = "label1";
		this.label1.Size = new System.Drawing.Size(67, 15);
		this.label1.TabIndex = 6;
		this.label1.Text = "端口号：";
		this.label2.AutoSize = true;
		this.label2.Font = new System.Drawing.Font("宋体", 11.25f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label2.ForeColor = System.Drawing.SystemColors.ControlText;
		this.label2.Location = new System.Drawing.Point(4, 72);
		this.label2.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
		this.label2.Name = "label2";
		this.label2.Size = new System.Drawing.Size(67, 15);
		this.label2.TabIndex = 7;
		this.label2.Text = "波特率：";
		this.label3.AutoSize = true;
		this.label3.Font = new System.Drawing.Font("宋体", 11.25f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label3.ForeColor = System.Drawing.SystemColors.ControlText;
		this.label3.Location = new System.Drawing.Point(4, 116);
		this.label3.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
		this.label3.Name = "label3";
		this.label3.Size = new System.Drawing.Size(67, 15);
		this.label3.TabIndex = 8;
		this.label3.Text = "校验位：";
		this.label4.AutoSize = true;
		this.label4.Font = new System.Drawing.Font("宋体", 11.25f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label4.ForeColor = System.Drawing.SystemColors.ControlText;
		this.label4.Location = new System.Drawing.Point(4, 161);
		this.label4.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
		this.label4.Name = "label4";
		this.label4.Size = new System.Drawing.Size(52, 15);
		this.label4.TabIndex = 9;
		this.label4.Text = "数据位";
		this.label5.AutoSize = true;
		this.label5.ForeColor = System.Drawing.SystemColors.ControlText;
		this.label5.Location = new System.Drawing.Point(4, 204);
		this.label5.Margin = new System.Windows.Forms.Padding(4, 0, 4, 0);
		this.label5.Name = "label5";
		this.label5.Size = new System.Drawing.Size(52, 15);
		this.label5.TabIndex = 10;
		this.label5.Text = "停止位";
		this.label5.Click += new System.EventHandler(label5_Click);
		this.cboPortName.FormattingEnabled = true;
		this.cboPortName.Items.AddRange(new object[10] { "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9", "COM10" });
		this.cboPortName.Location = new System.Drawing.Point(77, 20);
		this.cboPortName.Margin = new System.Windows.Forms.Padding(4);
		this.cboPortName.Name = "cboPortName";
		this.cboPortName.Size = new System.Drawing.Size(63, 23);
		this.cboPortName.TabIndex = 11;
		this.cboPortName.Text = "COM5";
		this.cboPortName.SelectedIndexChanged += new System.EventHandler(cboPortName_SelectedIndexChanged);
		this.cboBaudRate.FormattingEnabled = true;
		this.cboBaudRate.Items.AddRange(new object[8] { "1200", "2400", "4800", "9600", "19200", "38400", "57600", "115200" });
		this.cboBaudRate.Location = new System.Drawing.Point(77, 65);
		this.cboBaudRate.Margin = new System.Windows.Forms.Padding(4);
		this.cboBaudRate.Name = "cboBaudRate";
		this.cboBaudRate.Size = new System.Drawing.Size(77, 23);
		this.cboBaudRate.TabIndex = 12;
		this.cboBaudRate.Text = "9600";
		this.cboBaudRate.SelectedIndexChanged += new System.EventHandler(cboBaudRate_SelectedIndexChanged);
		this.cboTest.FormattingEnabled = true;
		this.cboTest.Items.AddRange(new object[3] { "None", "Odd", "Even" });
		this.cboTest.Location = new System.Drawing.Point(77, 112);
		this.cboTest.Margin = new System.Windows.Forms.Padding(4);
		this.cboTest.Name = "cboTest";
		this.cboTest.Size = new System.Drawing.Size(63, 23);
		this.cboTest.TabIndex = 13;
		this.cboTest.Text = "None";
		this.cboTest.SelectedIndexChanged += new System.EventHandler(cboTest_SelectedIndexChanged);
		this.cboData.FormattingEnabled = true;
		this.cboData.Items.AddRange(new object[3] { "9", "8", "7" });
		this.cboData.Location = new System.Drawing.Point(77, 158);
		this.cboData.Margin = new System.Windows.Forms.Padding(4);
		this.cboData.Name = "cboData";
		this.cboData.Size = new System.Drawing.Size(63, 23);
		this.cboData.TabIndex = 14;
		this.cboData.Text = "8";
		this.cboData.SelectedIndexChanged += new System.EventHandler(cboData_SelectedIndexChanged);
		this.cboStop.FormattingEnabled = true;
		this.cboStop.Items.AddRange(new object[2] { "1", "2" });
		this.cboStop.Location = new System.Drawing.Point(77, 202);
		this.cboStop.Margin = new System.Windows.Forms.Padding(4);
		this.cboStop.Name = "cboStop";
		this.cboStop.Size = new System.Drawing.Size(63, 23);
		this.cboStop.TabIndex = 15;
		this.cboStop.Text = "1";
		this.cboStop.SelectedIndexChanged += new System.EventHandler(comboBox2_SelectedIndexChanged);
		this.panel1.Controls.Add(this.label1);
		this.panel1.Controls.Add(this.label2);
		this.panel1.Controls.Add(this.label3);
		this.panel1.Controls.Add(this.cboStop);
		this.panel1.Controls.Add(this.label4);
		this.panel1.Controls.Add(this.cboData);
		this.panel1.Controls.Add(this.label5);
		this.panel1.Controls.Add(this.cboTest);
		this.panel1.Controls.Add(this.cboPortName);
		this.panel1.Controls.Add(this.cboBaudRate);
		this.panel1.Location = new System.Drawing.Point(17, 6);
		this.panel1.Name = "panel1";
		this.panel1.Size = new System.Drawing.Size(158, 242);
		this.panel1.TabIndex = 17;
		this.panel1.Paint += new System.Windows.Forms.PaintEventHandler(panel1_Paint);
		this.checkBox3.AutoSize = true;
		this.checkBox3.Location = new System.Drawing.Point(192, 226);
		this.checkBox3.Name = "checkBox3";
		this.checkBox3.Size = new System.Drawing.Size(86, 19);
		this.checkBox3.TabIndex = 25;
		this.checkBox3.Text = "自动读取";
		this.checkBox3.UseVisualStyleBackColor = true;
		this.checkBox3.CheckedChanged += new System.EventHandler(checkBox3_CheckedChanged);
		this.label9.AutoSize = true;
		this.label9.Location = new System.Drawing.Point(284, 228);
		this.label9.Name = "label9";
		this.label9.Size = new System.Drawing.Size(99, 15);
		this.label9.TabIndex = 27;
		this.label9.Text = "读取周期(ms)";
		this.textBox3.Location = new System.Drawing.Point(389, 223);
		this.textBox3.Name = "textBox3";
		this.textBox3.Size = new System.Drawing.Size(43, 25);
		this.textBox3.TabIndex = 26;
		this.textBox3.Text = "1000";
		this.textBox3.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label11.AutoSize = true;
		this.label11.Location = new System.Drawing.Point(192, 14);
		this.label11.Name = "label11";
		this.label11.Size = new System.Drawing.Size(75, 15);
		this.label11.TabIndex = 31;
		this.label11.Text = "地址/站号";
		this.label11.Click += new System.EventHandler(label11_Click);
		this.new_addr_textBox.Location = new System.Drawing.Point(266, 10);
		this.new_addr_textBox.Name = "new_addr_textBox";
		this.new_addr_textBox.Size = new System.Drawing.Size(49, 25);
		this.new_addr_textBox.TabIndex = 30;
		this.new_addr_textBox.Text = "1";
		this.new_addr_textBox.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.new_addr_textBox.TextChanged += new System.EventHandler(new_addr_textBox_TextChanged);
		this.set_addr_button.Location = new System.Drawing.Point(377, 5);
		this.set_addr_button.Margin = new System.Windows.Forms.Padding(4);
		this.set_addr_button.Name = "set_addr_button";
		this.set_addr_button.Size = new System.Drawing.Size(49, 32);
		this.set_addr_button.TabIndex = 32;
		this.set_addr_button.Text = "设置";
		this.set_addr_button.UseVisualStyleBackColor = true;
		this.set_addr_button.Click += new System.EventHandler(set_addr_button_Click);
		this.cal_button.Location = new System.Drawing.Point(330, 43);
		this.cal_button.Margin = new System.Windows.Forms.Padding(4);
		this.cal_button.Name = "cal_button";
		this.cal_button.Size = new System.Drawing.Size(94, 33);
		this.cal_button.TabIndex = 35;
		this.cal_button.Text = "设置波特率";
		this.cal_button.UseVisualStyleBackColor = true;
		this.cal_button.Click += new System.EventHandler(cal_button_Click);
		this.label12.AutoSize = true;
		this.label12.Location = new System.Drawing.Point(194, 54);
		this.label12.Name = "label12";
		this.label12.Size = new System.Drawing.Size(52, 15);
		this.label12.TabIndex = 34;
		this.label12.Text = "波特率";
		this.timer1.Tick += new System.EventHandler(timer1_Tick);
		this.timer2.Tick += new System.EventHandler(timer2_Tick);
		this.comboBox1.FormattingEnabled = true;
		this.comboBox1.Items.AddRange(new object[8] { "1200", "2400", "4800", "9600", "19200", "38400", "57600", "115200" });
		this.comboBox1.Location = new System.Drawing.Point(253, 49);
		this.comboBox1.Margin = new System.Windows.Forms.Padding(4);
		this.comboBox1.Name = "comboBox1";
		this.comboBox1.Size = new System.Drawing.Size(70, 23);
		this.comboBox1.TabIndex = 42;
		this.comboBox1.Text = "9600";
		this.comboBox1.SelectedIndexChanged += new System.EventHandler(comboBox1_SelectedIndexChanged);
		this.label16.AutoSize = true;
		this.label16.Location = new System.Drawing.Point(20, 27);
		this.label16.Name = "label16";
		this.label16.Size = new System.Drawing.Size(60, 15);
		this.label16.TabIndex = 48;
		this.label16.Text = "第1路：";
		this.textBox5.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox5.Location = new System.Drawing.Point(87, 19);
		this.textBox5.Name = "textBox5";
		this.textBox5.Size = new System.Drawing.Size(74, 25);
		this.textBox5.TabIndex = 47;
		this.textBox5.Text = "0";
		this.textBox5.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox5.TextChanged += new System.EventHandler(textBox5_TextChanged);
		this.panel4.Controls.Add(this.label40);
		this.panel4.Controls.Add(this.label82);
		this.panel4.Controls.Add(this.textBox20);
		this.panel4.Controls.Add(this.label41);
		this.panel4.Controls.Add(this.textBox22);
		this.panel4.Controls.Add(this.label42);
		this.panel4.Controls.Add(this.label83);
		this.panel4.Controls.Add(this.textBox19);
		this.panel4.Controls.Add(this.label43);
		this.panel4.Controls.Add(this.label84);
		this.panel4.Controls.Add(this.label44);
		this.panel4.Controls.Add(this.textBox18);
		this.panel4.Controls.Add(this.textBox23);
		this.panel4.Controls.Add(this.label45);
		this.panel4.Controls.Add(this.label46);
		this.panel4.Controls.Add(this.label85);
		this.panel4.Controls.Add(this.textBox17);
		this.panel4.Controls.Add(this.label47);
		this.panel4.Controls.Add(this.label86);
		this.panel4.Controls.Add(this.label32);
		this.panel4.Controls.Add(this.textBox16);
		this.panel4.Controls.Add(this.textBox24);
		this.panel4.Controls.Add(this.label33);
		this.panel4.Controls.Add(this.label87);
		this.panel4.Controls.Add(this.label34);
		this.panel4.Controls.Add(this.textBox15);
		this.panel4.Controls.Add(this.label88);
		this.panel4.Controls.Add(this.label35);
		this.panel4.Controls.Add(this.label36);
		this.panel4.Controls.Add(this.textBox25);
		this.panel4.Controls.Add(this.textBox14);
		this.panel4.Controls.Add(this.label37);
		this.panel4.Controls.Add(this.label89);
		this.panel4.Controls.Add(this.label38);
		this.panel4.Controls.Add(this.textBox13);
		this.panel4.Controls.Add(this.label90);
		this.panel4.Controls.Add(this.label39);
		this.panel4.Controls.Add(this.label24);
		this.panel4.Controls.Add(this.textBox26);
		this.panel4.Controls.Add(this.textBox12);
		this.panel4.Controls.Add(this.label25);
		this.panel4.Controls.Add(this.label91);
		this.panel4.Controls.Add(this.label26);
		this.panel4.Controls.Add(this.textBox11);
		this.panel4.Controls.Add(this.label92);
		this.panel4.Controls.Add(this.label27);
		this.panel4.Controls.Add(this.label28);
		this.panel4.Controls.Add(this.textBox27);
		this.panel4.Controls.Add(this.textBox10);
		this.panel4.Controls.Add(this.label29);
		this.panel4.Controls.Add(this.label93);
		this.panel4.Controls.Add(this.label30);
		this.panel4.Controls.Add(this.textBox9);
		this.panel4.Controls.Add(this.label94);
		this.panel4.Controls.Add(this.label31);
		this.panel4.Controls.Add(this.label22);
		this.panel4.Controls.Add(this.textBox28);
		this.panel4.Controls.Add(this.textBox8);
		this.panel4.Controls.Add(this.label23);
		this.panel4.Controls.Add(this.label95);
		this.panel4.Controls.Add(this.label20);
		this.panel4.Controls.Add(this.textBox7);
		this.panel4.Controls.Add(this.label96);
		this.panel4.Controls.Add(this.label21);
		this.panel4.Controls.Add(this.label18);
		this.panel4.Controls.Add(this.textBox29);
		this.panel4.Controls.Add(this.textBox6);
		this.panel4.Controls.Add(this.label19);
		this.panel4.Controls.Add(this.label97);
		this.panel4.Controls.Add(this.label17);
		this.panel4.Controls.Add(this.textBox5);
		this.panel4.Controls.Add(this.label16);
		this.panel4.Location = new System.Drawing.Point(17, 293);
		this.panel4.Name = "panel4";
		this.panel4.RightToLeft = System.Windows.Forms.RightToLeft.No;
		this.panel4.Size = new System.Drawing.Size(1170, 199);
		this.panel4.TabIndex = 49;
		this.label40.AutoSize = true;
		this.label40.Location = new System.Drawing.Point(747, 157);
		this.label40.Name = "label40";
		this.label40.Size = new System.Drawing.Size(22, 15);
		this.label40.TabIndex = 94;
		this.label40.Text = "℃";
		this.label82.AutoSize = true;
		this.label82.Location = new System.Drawing.Point(1125, 153);
		this.label82.Name = "label82";
		this.label82.Size = new System.Drawing.Size(22, 15);
		this.label82.TabIndex = 118;
		this.label82.Text = "℃";
		this.textBox20.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox20.Location = new System.Drawing.Point(675, 151);
		this.textBox20.Name = "textBox20";
		this.textBox20.Size = new System.Drawing.Size(74, 25);
		this.textBox20.TabIndex = 92;
		this.textBox20.Text = "0";
		this.textBox20.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox20.TextChanged += new System.EventHandler(textBox20_TextChanged);
		this.label41.AutoSize = true;
		this.label41.Location = new System.Drawing.Point(608, 159);
		this.label41.Name = "label41";
		this.label41.Size = new System.Drawing.Size(68, 15);
		this.label41.TabIndex = 93;
		this.label41.Text = "第16路：";
		this.textBox22.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox22.Location = new System.Drawing.Point(1053, 147);
		this.textBox22.Name = "textBox22";
		this.textBox22.Size = new System.Drawing.Size(74, 25);
		this.textBox22.TabIndex = 116;
		this.textBox22.Text = "0";
		this.textBox22.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox22.TextChanged += new System.EventHandler(textBox22_TextChanged_1);
		this.label42.AutoSize = true;
		this.label42.Location = new System.Drawing.Point(747, 112);
		this.label42.Name = "label42";
		this.label42.Size = new System.Drawing.Size(22, 15);
		this.label42.TabIndex = 91;
		this.label42.Text = "℃";
		this.label83.AutoSize = true;
		this.label83.Location = new System.Drawing.Point(986, 155);
		this.label83.Name = "label83";
		this.label83.Size = new System.Drawing.Size(68, 15);
		this.label83.TabIndex = 117;
		this.label83.Text = "第24路：";
		this.textBox19.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox19.Location = new System.Drawing.Point(675, 106);
		this.textBox19.Name = "textBox19";
		this.textBox19.Size = new System.Drawing.Size(74, 25);
		this.textBox19.TabIndex = 89;
		this.textBox19.Text = "0";
		this.textBox19.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox19.TextChanged += new System.EventHandler(textBox19_TextChanged);
		this.label43.AutoSize = true;
		this.label43.Location = new System.Drawing.Point(608, 114);
		this.label43.Name = "label43";
		this.label43.Size = new System.Drawing.Size(68, 15);
		this.label43.TabIndex = 90;
		this.label43.Text = "第15路：";
		this.label84.AutoSize = true;
		this.label84.Location = new System.Drawing.Point(1125, 108);
		this.label84.Name = "label84";
		this.label84.Size = new System.Drawing.Size(22, 15);
		this.label84.TabIndex = 115;
		this.label84.Text = "℃";
		this.label44.AutoSize = true;
		this.label44.Location = new System.Drawing.Point(747, 70);
		this.label44.Name = "label44";
		this.label44.Size = new System.Drawing.Size(22, 15);
		this.label44.TabIndex = 88;
		this.label44.Text = "℃";
		this.textBox18.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox18.Location = new System.Drawing.Point(675, 64);
		this.textBox18.Name = "textBox18";
		this.textBox18.Size = new System.Drawing.Size(74, 25);
		this.textBox18.TabIndex = 86;
		this.textBox18.Text = "0";
		this.textBox18.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox18.TextChanged += new System.EventHandler(textBox18_TextChanged);
		this.textBox23.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox23.Location = new System.Drawing.Point(1053, 102);
		this.textBox23.Name = "textBox23";
		this.textBox23.Size = new System.Drawing.Size(74, 25);
		this.textBox23.TabIndex = 113;
		this.textBox23.Text = "0";
		this.textBox23.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox23.TextChanged += new System.EventHandler(textBox23_TextChanged);
		this.label45.AutoSize = true;
		this.label45.Location = new System.Drawing.Point(608, 72);
		this.label45.Name = "label45";
		this.label45.Size = new System.Drawing.Size(68, 15);
		this.label45.TabIndex = 87;
		this.label45.Text = "第14路：";
		this.label46.AutoSize = true;
		this.label46.Location = new System.Drawing.Point(747, 25);
		this.label46.Name = "label46";
		this.label46.Size = new System.Drawing.Size(22, 15);
		this.label46.TabIndex = 85;
		this.label46.Text = "℃";
		this.label85.AutoSize = true;
		this.label85.Location = new System.Drawing.Point(986, 110);
		this.label85.Name = "label85";
		this.label85.Size = new System.Drawing.Size(68, 15);
		this.label85.TabIndex = 114;
		this.label85.Text = "第23路：";
		this.textBox17.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox17.Location = new System.Drawing.Point(675, 19);
		this.textBox17.Name = "textBox17";
		this.textBox17.Size = new System.Drawing.Size(74, 25);
		this.textBox17.TabIndex = 83;
		this.textBox17.Text = "0";
		this.textBox17.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox17.TextChanged += new System.EventHandler(textBox17_TextChanged);
		this.label47.AutoSize = true;
		this.label47.Location = new System.Drawing.Point(608, 27);
		this.label47.Name = "label47";
		this.label47.Size = new System.Drawing.Size(68, 15);
		this.label47.TabIndex = 84;
		this.label47.Text = "第13路：";
		this.label86.AutoSize = true;
		this.label86.Location = new System.Drawing.Point(1125, 66);
		this.label86.Name = "label86";
		this.label86.Size = new System.Drawing.Size(22, 15);
		this.label86.TabIndex = 112;
		this.label86.Text = "℃";
		this.label32.AutoSize = true;
		this.label32.Location = new System.Drawing.Point(547, 157);
		this.label32.Name = "label32";
		this.label32.Size = new System.Drawing.Size(22, 15);
		this.label32.TabIndex = 82;
		this.label32.Text = "℃";
		this.textBox16.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox16.Location = new System.Drawing.Point(475, 151);
		this.textBox16.Name = "textBox16";
		this.textBox16.Size = new System.Drawing.Size(74, 25);
		this.textBox16.TabIndex = 80;
		this.textBox16.Text = "0";
		this.textBox16.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox16.TextChanged += new System.EventHandler(textBox16_TextChanged);
		this.textBox24.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox24.Location = new System.Drawing.Point(1053, 60);
		this.textBox24.Name = "textBox24";
		this.textBox24.Size = new System.Drawing.Size(74, 25);
		this.textBox24.TabIndex = 110;
		this.textBox24.Text = "0";
		this.textBox24.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox24.TextChanged += new System.EventHandler(textBox24_TextChanged);
		this.label33.AutoSize = true;
		this.label33.Location = new System.Drawing.Point(408, 159);
		this.label33.Name = "label33";
		this.label33.Size = new System.Drawing.Size(68, 15);
		this.label33.TabIndex = 81;
		this.label33.Text = "第12路：";
		this.label87.AutoSize = true;
		this.label87.Location = new System.Drawing.Point(986, 68);
		this.label87.Name = "label87";
		this.label87.Size = new System.Drawing.Size(68, 15);
		this.label87.TabIndex = 111;
		this.label87.Text = "第22路：";
		this.label34.AutoSize = true;
		this.label34.Location = new System.Drawing.Point(547, 112);
		this.label34.Name = "label34";
		this.label34.Size = new System.Drawing.Size(22, 15);
		this.label34.TabIndex = 79;
		this.label34.Text = "℃";
		this.textBox15.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox15.Location = new System.Drawing.Point(475, 106);
		this.textBox15.Name = "textBox15";
		this.textBox15.Size = new System.Drawing.Size(74, 25);
		this.textBox15.TabIndex = 77;
		this.textBox15.Text = "0";
		this.textBox15.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox15.TextChanged += new System.EventHandler(textBox15_TextChanged);
		this.label88.AutoSize = true;
		this.label88.Location = new System.Drawing.Point(1125, 21);
		this.label88.Name = "label88";
		this.label88.Size = new System.Drawing.Size(22, 15);
		this.label88.TabIndex = 109;
		this.label88.Text = "℃";
		this.label35.AutoSize = true;
		this.label35.Location = new System.Drawing.Point(408, 114);
		this.label35.Name = "label35";
		this.label35.Size = new System.Drawing.Size(68, 15);
		this.label35.TabIndex = 78;
		this.label35.Text = "第11路：";
		this.label36.AutoSize = true;
		this.label36.Location = new System.Drawing.Point(547, 70);
		this.label36.Name = "label36";
		this.label36.Size = new System.Drawing.Size(22, 15);
		this.label36.TabIndex = 76;
		this.label36.Text = "℃";
		this.textBox25.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox25.Location = new System.Drawing.Point(1053, 15);
		this.textBox25.Name = "textBox25";
		this.textBox25.Size = new System.Drawing.Size(74, 25);
		this.textBox25.TabIndex = 107;
		this.textBox25.Text = "0";
		this.textBox25.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox25.TextChanged += new System.EventHandler(textBox25_TextChanged);
		this.textBox14.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox14.Location = new System.Drawing.Point(475, 64);
		this.textBox14.Name = "textBox14";
		this.textBox14.Size = new System.Drawing.Size(74, 25);
		this.textBox14.TabIndex = 74;
		this.textBox14.Text = "0";
		this.textBox14.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox14.TextChanged += new System.EventHandler(textBox14_TextChanged);
		this.label37.AutoSize = true;
		this.label37.Location = new System.Drawing.Point(408, 72);
		this.label37.Name = "label37";
		this.label37.Size = new System.Drawing.Size(68, 15);
		this.label37.TabIndex = 75;
		this.label37.Text = "第10路：";
		this.label89.AutoSize = true;
		this.label89.Location = new System.Drawing.Point(986, 23);
		this.label89.Name = "label89";
		this.label89.Size = new System.Drawing.Size(68, 15);
		this.label89.TabIndex = 108;
		this.label89.Text = "第21路：";
		this.label38.AutoSize = true;
		this.label38.Location = new System.Drawing.Point(547, 25);
		this.label38.Name = "label38";
		this.label38.Size = new System.Drawing.Size(22, 15);
		this.label38.TabIndex = 73;
		this.label38.Text = "℃";
		this.textBox13.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox13.Location = new System.Drawing.Point(475, 19);
		this.textBox13.Name = "textBox13";
		this.textBox13.Size = new System.Drawing.Size(74, 25);
		this.textBox13.TabIndex = 71;
		this.textBox13.Text = "0";
		this.textBox13.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox13.TextChanged += new System.EventHandler(textBox13_TextChanged);
		this.label90.AutoSize = true;
		this.label90.Location = new System.Drawing.Point(942, 157);
		this.label90.Name = "label90";
		this.label90.Size = new System.Drawing.Size(22, 15);
		this.label90.TabIndex = 106;
		this.label90.Text = "℃";
		this.label39.AutoSize = true;
		this.label39.Location = new System.Drawing.Point(408, 27);
		this.label39.Name = "label39";
		this.label39.Size = new System.Drawing.Size(60, 15);
		this.label39.TabIndex = 72;
		this.label39.Text = "第9路：";
		this.label24.AutoSize = true;
		this.label24.Location = new System.Drawing.Point(350, 157);
		this.label24.Name = "label24";
		this.label24.Size = new System.Drawing.Size(22, 15);
		this.label24.TabIndex = 70;
		this.label24.Text = "℃";
		this.textBox26.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox26.Location = new System.Drawing.Point(870, 151);
		this.textBox26.Name = "textBox26";
		this.textBox26.Size = new System.Drawing.Size(74, 25);
		this.textBox26.TabIndex = 104;
		this.textBox26.Text = "0";
		this.textBox26.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox26.TextChanged += new System.EventHandler(textBox26_TextChanged);
		this.textBox12.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox12.Location = new System.Drawing.Point(278, 151);
		this.textBox12.Name = "textBox12";
		this.textBox12.Size = new System.Drawing.Size(74, 25);
		this.textBox12.TabIndex = 68;
		this.textBox12.Text = "0";
		this.textBox12.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox12.TextChanged += new System.EventHandler(textBox12_TextChanged);
		this.label25.AutoSize = true;
		this.label25.Location = new System.Drawing.Point(211, 159);
		this.label25.Name = "label25";
		this.label25.Size = new System.Drawing.Size(60, 15);
		this.label25.TabIndex = 69;
		this.label25.Text = "第8路：";
		this.label91.AutoSize = true;
		this.label91.Location = new System.Drawing.Point(803, 159);
		this.label91.Name = "label91";
		this.label91.Size = new System.Drawing.Size(68, 15);
		this.label91.TabIndex = 105;
		this.label91.Text = "第20路：";
		this.label26.AutoSize = true;
		this.label26.Location = new System.Drawing.Point(350, 112);
		this.label26.Name = "label26";
		this.label26.Size = new System.Drawing.Size(22, 15);
		this.label26.TabIndex = 67;
		this.label26.Text = "℃";
		this.textBox11.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox11.Location = new System.Drawing.Point(278, 106);
		this.textBox11.Name = "textBox11";
		this.textBox11.Size = new System.Drawing.Size(74, 25);
		this.textBox11.TabIndex = 65;
		this.textBox11.Text = "0";
		this.textBox11.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox11.TextChanged += new System.EventHandler(textBox11_TextChanged);
		this.label92.AutoSize = true;
		this.label92.Location = new System.Drawing.Point(942, 112);
		this.label92.Name = "label92";
		this.label92.Size = new System.Drawing.Size(22, 15);
		this.label92.TabIndex = 103;
		this.label92.Text = "℃";
		this.label27.AutoSize = true;
		this.label27.Location = new System.Drawing.Point(211, 114);
		this.label27.Name = "label27";
		this.label27.Size = new System.Drawing.Size(60, 15);
		this.label27.TabIndex = 66;
		this.label27.Text = "第7路：";
		this.label28.AutoSize = true;
		this.label28.Location = new System.Drawing.Point(350, 70);
		this.label28.Name = "label28";
		this.label28.Size = new System.Drawing.Size(22, 15);
		this.label28.TabIndex = 64;
		this.label28.Text = "℃";
		this.textBox27.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox27.Location = new System.Drawing.Point(870, 106);
		this.textBox27.Name = "textBox27";
		this.textBox27.Size = new System.Drawing.Size(74, 25);
		this.textBox27.TabIndex = 101;
		this.textBox27.Text = "0";
		this.textBox27.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox27.TextChanged += new System.EventHandler(textBox27_TextChanged);
		this.textBox10.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox10.Location = new System.Drawing.Point(278, 64);
		this.textBox10.Name = "textBox10";
		this.textBox10.Size = new System.Drawing.Size(74, 25);
		this.textBox10.TabIndex = 62;
		this.textBox10.Text = "0";
		this.textBox10.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox10.TextChanged += new System.EventHandler(textBox10_TextChanged);
		this.label29.AutoSize = true;
		this.label29.Location = new System.Drawing.Point(211, 72);
		this.label29.Name = "label29";
		this.label29.Size = new System.Drawing.Size(60, 15);
		this.label29.TabIndex = 63;
		this.label29.Text = "第6路：";
		this.label93.AutoSize = true;
		this.label93.Location = new System.Drawing.Point(803, 114);
		this.label93.Name = "label93";
		this.label93.Size = new System.Drawing.Size(68, 15);
		this.label93.TabIndex = 102;
		this.label93.Text = "第19路：";
		this.label30.AutoSize = true;
		this.label30.Location = new System.Drawing.Point(350, 25);
		this.label30.Name = "label30";
		this.label30.Size = new System.Drawing.Size(22, 15);
		this.label30.TabIndex = 61;
		this.label30.Text = "℃";
		this.textBox9.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox9.Location = new System.Drawing.Point(278, 19);
		this.textBox9.Name = "textBox9";
		this.textBox9.Size = new System.Drawing.Size(74, 25);
		this.textBox9.TabIndex = 59;
		this.textBox9.Text = "0";
		this.textBox9.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox9.TextChanged += new System.EventHandler(textBox9_TextChanged);
		this.label94.AutoSize = true;
		this.label94.Location = new System.Drawing.Point(942, 70);
		this.label94.Name = "label94";
		this.label94.Size = new System.Drawing.Size(22, 15);
		this.label94.TabIndex = 100;
		this.label94.Text = "℃";
		this.label31.AutoSize = true;
		this.label31.Location = new System.Drawing.Point(211, 27);
		this.label31.Name = "label31";
		this.label31.Size = new System.Drawing.Size(60, 15);
		this.label31.TabIndex = 60;
		this.label31.Text = "第5路：";
		this.label22.AutoSize = true;
		this.label22.Location = new System.Drawing.Point(159, 157);
		this.label22.Name = "label22";
		this.label22.Size = new System.Drawing.Size(22, 15);
		this.label22.TabIndex = 58;
		this.label22.Text = "℃";
		this.textBox28.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox28.Location = new System.Drawing.Point(870, 64);
		this.textBox28.Name = "textBox28";
		this.textBox28.Size = new System.Drawing.Size(74, 25);
		this.textBox28.TabIndex = 98;
		this.textBox28.Text = "0";
		this.textBox28.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox28.TextChanged += new System.EventHandler(textBox28_TextChanged);
		this.textBox8.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox8.Location = new System.Drawing.Point(87, 151);
		this.textBox8.Name = "textBox8";
		this.textBox8.Size = new System.Drawing.Size(74, 25);
		this.textBox8.TabIndex = 56;
		this.textBox8.Text = "0";
		this.textBox8.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox8.TextChanged += new System.EventHandler(textBox8_TextChanged);
		this.label23.AutoSize = true;
		this.label23.Location = new System.Drawing.Point(20, 159);
		this.label23.Name = "label23";
		this.label23.Size = new System.Drawing.Size(60, 15);
		this.label23.TabIndex = 57;
		this.label23.Text = "第4路：";
		this.label95.AutoSize = true;
		this.label95.Location = new System.Drawing.Point(803, 72);
		this.label95.Name = "label95";
		this.label95.Size = new System.Drawing.Size(68, 15);
		this.label95.TabIndex = 99;
		this.label95.Text = "第18路：";
		this.label20.AutoSize = true;
		this.label20.Location = new System.Drawing.Point(159, 112);
		this.label20.Name = "label20";
		this.label20.Size = new System.Drawing.Size(22, 15);
		this.label20.TabIndex = 55;
		this.label20.Text = "℃";
		this.textBox7.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox7.Location = new System.Drawing.Point(87, 106);
		this.textBox7.Name = "textBox7";
		this.textBox7.Size = new System.Drawing.Size(74, 25);
		this.textBox7.TabIndex = 53;
		this.textBox7.Text = "0";
		this.textBox7.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox7.TextChanged += new System.EventHandler(textBox7_TextChanged);
		this.label96.AutoSize = true;
		this.label96.Location = new System.Drawing.Point(942, 25);
		this.label96.Name = "label96";
		this.label96.Size = new System.Drawing.Size(22, 15);
		this.label96.TabIndex = 97;
		this.label96.Text = "℃";
		this.label21.AutoSize = true;
		this.label21.Location = new System.Drawing.Point(20, 114);
		this.label21.Name = "label21";
		this.label21.Size = new System.Drawing.Size(60, 15);
		this.label21.TabIndex = 54;
		this.label21.Text = "第3路：";
		this.label18.AutoSize = true;
		this.label18.Location = new System.Drawing.Point(159, 70);
		this.label18.Name = "label18";
		this.label18.Size = new System.Drawing.Size(22, 15);
		this.label18.TabIndex = 52;
		this.label18.Text = "℃";
		this.textBox29.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox29.Location = new System.Drawing.Point(870, 19);
		this.textBox29.Name = "textBox29";
		this.textBox29.Size = new System.Drawing.Size(74, 25);
		this.textBox29.TabIndex = 95;
		this.textBox29.Text = "0";
		this.textBox29.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox29.TextChanged += new System.EventHandler(textBox29_TextChanged);
		this.textBox6.BackColor = System.Drawing.SystemColors.ScrollBar;
		this.textBox6.Location = new System.Drawing.Point(87, 64);
		this.textBox6.Name = "textBox6";
		this.textBox6.Size = new System.Drawing.Size(74, 25);
		this.textBox6.TabIndex = 50;
		this.textBox6.Text = "0";
		this.textBox6.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox6.TextChanged += new System.EventHandler(textBox6_TextChanged);
		this.label19.AutoSize = true;
		this.label19.Location = new System.Drawing.Point(20, 72);
		this.label19.Name = "label19";
		this.label19.Size = new System.Drawing.Size(60, 15);
		this.label19.TabIndex = 51;
		this.label19.Text = "第2路：";
		this.label97.AutoSize = true;
		this.label97.Location = new System.Drawing.Point(803, 27);
		this.label97.Name = "label97";
		this.label97.Size = new System.Drawing.Size(68, 15);
		this.label97.TabIndex = 96;
		this.label97.Text = "第17路：";
		this.label17.AutoSize = true;
		this.label17.Location = new System.Drawing.Point(159, 25);
		this.label17.Name = "label17";
		this.label17.Size = new System.Drawing.Size(22, 15);
		this.label17.TabIndex = 49;
		this.label17.Text = "℃";
		this.checkBox1.AutoSize = true;
		this.checkBox1.Checked = true;
		this.checkBox1.CheckState = System.Windows.Forms.CheckState.Checked;
		this.checkBox1.Location = new System.Drawing.Point(188, 198);
		this.checkBox1.Name = "checkBox1";
		this.checkBox1.Size = new System.Drawing.Size(49, 19);
		this.checkBox1.TabIndex = 51;
		this.checkBox1.Text = "2路";
		this.checkBox1.UseVisualStyleBackColor = true;
		this.checkBox1.CheckedChanged += new System.EventHandler(checkBox1_CheckedChanged_1);
		this.checkBox2.AutoSize = true;
		this.checkBox2.Location = new System.Drawing.Point(244, 198);
		this.checkBox2.Name = "checkBox2";
		this.checkBox2.Size = new System.Drawing.Size(49, 19);
		this.checkBox2.TabIndex = 52;
		this.checkBox2.Text = "4路";
		this.checkBox2.UseVisualStyleBackColor = true;
		this.checkBox2.CheckedChanged += new System.EventHandler(checkBox2_CheckedChanged_1);
		this.checkBox4.AutoSize = true;
		this.checkBox4.Location = new System.Drawing.Point(300, 198);
		this.checkBox4.Name = "checkBox4";
		this.checkBox4.Size = new System.Drawing.Size(49, 19);
		this.checkBox4.TabIndex = 53;
		this.checkBox4.Text = "8路";
		this.checkBox4.UseVisualStyleBackColor = true;
		this.checkBox4.CheckedChanged += new System.EventHandler(checkBox4_CheckedChanged_1);
		this.checkBox5.AutoSize = true;
		this.checkBox5.Location = new System.Drawing.Point(420, 198);
		this.checkBox5.Name = "checkBox5";
		this.checkBox5.Size = new System.Drawing.Size(57, 19);
		this.checkBox5.TabIndex = 54;
		this.checkBox5.Text = "16路";
		this.checkBox5.UseVisualStyleBackColor = true;
		this.checkBox5.CheckedChanged += new System.EventHandler(checkBox5_CheckedChanged_1);
		this.label7.AutoSize = true;
		this.label7.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label7.Location = new System.Drawing.Point(17, 500);
		this.label7.Name = "label7";
		this.label7.Size = new System.Drawing.Size(115, 21);
		this.label7.TabIndex = 56;
		this.label7.Text = "第1路偏移量：";
		this.PYL_Temp1.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp1.Items.Add("10.0");
		this.PYL_Temp1.Items.Add("9.9");
		this.PYL_Temp1.Items.Add("9.8");
		this.PYL_Temp1.Items.Add("9.7");
		this.PYL_Temp1.Items.Add("9.6");
		this.PYL_Temp1.Items.Add("9.5");
		this.PYL_Temp1.Items.Add("9.4");
		this.PYL_Temp1.Items.Add("9.3");
		this.PYL_Temp1.Items.Add("9.2");
		this.PYL_Temp1.Items.Add("9.1");
		this.PYL_Temp1.Items.Add("9.0");
		this.PYL_Temp1.Items.Add("8.9");
		this.PYL_Temp1.Items.Add("8.8");
		this.PYL_Temp1.Items.Add("8.7");
		this.PYL_Temp1.Items.Add("8.6");
		this.PYL_Temp1.Items.Add("8.5");
		this.PYL_Temp1.Items.Add("8.4");
		this.PYL_Temp1.Items.Add("8.3");
		this.PYL_Temp1.Items.Add("8.2");
		this.PYL_Temp1.Items.Add("8.1");
		this.PYL_Temp1.Items.Add("8.0");
		this.PYL_Temp1.Items.Add("7.9");
		this.PYL_Temp1.Items.Add("7.8");
		this.PYL_Temp1.Items.Add("7.7");
		this.PYL_Temp1.Items.Add("7.6");
		this.PYL_Temp1.Items.Add("7.5");
		this.PYL_Temp1.Items.Add("7.4");
		this.PYL_Temp1.Items.Add("7.3");
		this.PYL_Temp1.Items.Add("7.2");
		this.PYL_Temp1.Items.Add("7.1");
		this.PYL_Temp1.Items.Add("7.0");
		this.PYL_Temp1.Items.Add("6.9");
		this.PYL_Temp1.Items.Add("6.8");
		this.PYL_Temp1.Items.Add("6.7");
		this.PYL_Temp1.Items.Add("6.6");
		this.PYL_Temp1.Items.Add("6.5");
		this.PYL_Temp1.Items.Add("6.4");
		this.PYL_Temp1.Items.Add("6.3");
		this.PYL_Temp1.Items.Add("6.2");
		this.PYL_Temp1.Items.Add("6.1");
		this.PYL_Temp1.Items.Add("6.0");
		this.PYL_Temp1.Items.Add("5.9");
		this.PYL_Temp1.Items.Add("5.8");
		this.PYL_Temp1.Items.Add("5.7");
		this.PYL_Temp1.Items.Add("5.6");
		this.PYL_Temp1.Items.Add("5.5");
		this.PYL_Temp1.Items.Add("5.4");
		this.PYL_Temp1.Items.Add("5.3");
		this.PYL_Temp1.Items.Add("5.2");
		this.PYL_Temp1.Items.Add("5.1");
		this.PYL_Temp1.Items.Add("5.0");
		this.PYL_Temp1.Items.Add("4.9");
		this.PYL_Temp1.Items.Add("4.8");
		this.PYL_Temp1.Items.Add("4.7");
		this.PYL_Temp1.Items.Add("4.6");
		this.PYL_Temp1.Items.Add("4.5");
		this.PYL_Temp1.Items.Add("4.4");
		this.PYL_Temp1.Items.Add("4.3");
		this.PYL_Temp1.Items.Add("4.2");
		this.PYL_Temp1.Items.Add("4.1");
		this.PYL_Temp1.Items.Add("4.0");
		this.PYL_Temp1.Items.Add("3.9");
		this.PYL_Temp1.Items.Add("3.8");
		this.PYL_Temp1.Items.Add("3.7");
		this.PYL_Temp1.Items.Add("3.6");
		this.PYL_Temp1.Items.Add("3.5");
		this.PYL_Temp1.Items.Add("3.4");
		this.PYL_Temp1.Items.Add("3.3");
		this.PYL_Temp1.Items.Add("3.2");
		this.PYL_Temp1.Items.Add("3.1");
		this.PYL_Temp1.Items.Add("3.0");
		this.PYL_Temp1.Items.Add("2.9");
		this.PYL_Temp1.Items.Add("2.8");
		this.PYL_Temp1.Items.Add("2.7");
		this.PYL_Temp1.Items.Add("2.6");
		this.PYL_Temp1.Items.Add("2.5");
		this.PYL_Temp1.Items.Add("2.4");
		this.PYL_Temp1.Items.Add("2.3");
		this.PYL_Temp1.Items.Add("2.2");
		this.PYL_Temp1.Items.Add("2.1");
		this.PYL_Temp1.Items.Add("2.0");
		this.PYL_Temp1.Items.Add("1.9");
		this.PYL_Temp1.Items.Add("1.8");
		this.PYL_Temp1.Items.Add("1.7");
		this.PYL_Temp1.Items.Add("1.6");
		this.PYL_Temp1.Items.Add("1.5");
		this.PYL_Temp1.Items.Add("1.4");
		this.PYL_Temp1.Items.Add("1.3");
		this.PYL_Temp1.Items.Add("1.2");
		this.PYL_Temp1.Items.Add("1.1");
		this.PYL_Temp1.Items.Add("1.0");
		this.PYL_Temp1.Items.Add("0.9");
		this.PYL_Temp1.Items.Add("0.8");
		this.PYL_Temp1.Items.Add("0.7");
		this.PYL_Temp1.Items.Add("0.6");
		this.PYL_Temp1.Items.Add("0.5");
		this.PYL_Temp1.Items.Add("0.4");
		this.PYL_Temp1.Items.Add("0.3");
		this.PYL_Temp1.Items.Add("0.2");
		this.PYL_Temp1.Items.Add("0.1");
		this.PYL_Temp1.Items.Add("0.0");
		this.PYL_Temp1.Items.Add("-0.1");
		this.PYL_Temp1.Items.Add("-0.2");
		this.PYL_Temp1.Items.Add("-0.3");
		this.PYL_Temp1.Items.Add("-0.4");
		this.PYL_Temp1.Items.Add("-0.5");
		this.PYL_Temp1.Items.Add("-0.6");
		this.PYL_Temp1.Items.Add("-0.7");
		this.PYL_Temp1.Items.Add("-0.8");
		this.PYL_Temp1.Items.Add("-0.9");
		this.PYL_Temp1.Items.Add("-1.0");
		this.PYL_Temp1.Items.Add("-1.1");
		this.PYL_Temp1.Items.Add("-1.2");
		this.PYL_Temp1.Items.Add("-1.3");
		this.PYL_Temp1.Items.Add("-1.4");
		this.PYL_Temp1.Items.Add("-1.5");
		this.PYL_Temp1.Items.Add("-1.6");
		this.PYL_Temp1.Items.Add("-1.7");
		this.PYL_Temp1.Items.Add("-1.8");
		this.PYL_Temp1.Items.Add("-1.9");
		this.PYL_Temp1.Items.Add("-2.0");
		this.PYL_Temp1.Items.Add("-2.1");
		this.PYL_Temp1.Items.Add("-2.2");
		this.PYL_Temp1.Items.Add("-2.3");
		this.PYL_Temp1.Items.Add("-2.4");
		this.PYL_Temp1.Items.Add("-2.5");
		this.PYL_Temp1.Items.Add("-2.6");
		this.PYL_Temp1.Items.Add("-2.7");
		this.PYL_Temp1.Items.Add("-2.8");
		this.PYL_Temp1.Items.Add("-2.9");
		this.PYL_Temp1.Items.Add("-3.0");
		this.PYL_Temp1.Items.Add("-3.1");
		this.PYL_Temp1.Items.Add("-3.2");
		this.PYL_Temp1.Items.Add("-3.3");
		this.PYL_Temp1.Items.Add("-3.4");
		this.PYL_Temp1.Items.Add("-3.5");
		this.PYL_Temp1.Items.Add("-3.6");
		this.PYL_Temp1.Items.Add("-3.7");
		this.PYL_Temp1.Items.Add("-3.8");
		this.PYL_Temp1.Items.Add("-3.9");
		this.PYL_Temp1.Items.Add("-4.0");
		this.PYL_Temp1.Items.Add("-4.1");
		this.PYL_Temp1.Items.Add("-4.2");
		this.PYL_Temp1.Items.Add("-4.3");
		this.PYL_Temp1.Items.Add("-4.4");
		this.PYL_Temp1.Items.Add("-4.5");
		this.PYL_Temp1.Items.Add("-4.6");
		this.PYL_Temp1.Items.Add("-4.7");
		this.PYL_Temp1.Items.Add("-4.8");
		this.PYL_Temp1.Items.Add("-4.9");
		this.PYL_Temp1.Items.Add("-5.0");
		this.PYL_Temp1.Items.Add("-5.1");
		this.PYL_Temp1.Items.Add("-5.2");
		this.PYL_Temp1.Items.Add("-5.3");
		this.PYL_Temp1.Items.Add("-5.4");
		this.PYL_Temp1.Items.Add("-5.5");
		this.PYL_Temp1.Items.Add("-5.6");
		this.PYL_Temp1.Items.Add("-5.7");
		this.PYL_Temp1.Items.Add("-5.8");
		this.PYL_Temp1.Items.Add("-5.9");
		this.PYL_Temp1.Items.Add("-6.0");
		this.PYL_Temp1.Items.Add("-6.1");
		this.PYL_Temp1.Items.Add("-6.2");
		this.PYL_Temp1.Items.Add("-6.3");
		this.PYL_Temp1.Items.Add("-6.4");
		this.PYL_Temp1.Items.Add("-6.5");
		this.PYL_Temp1.Items.Add("-6.6");
		this.PYL_Temp1.Items.Add("-6.7");
		this.PYL_Temp1.Items.Add("-6.8");
		this.PYL_Temp1.Items.Add("-6.9");
		this.PYL_Temp1.Items.Add("-7.0");
		this.PYL_Temp1.Items.Add("-7.1");
		this.PYL_Temp1.Items.Add("-7.2");
		this.PYL_Temp1.Items.Add("-7.3");
		this.PYL_Temp1.Items.Add("-7.4");
		this.PYL_Temp1.Items.Add("-7.5");
		this.PYL_Temp1.Items.Add("-7.6");
		this.PYL_Temp1.Items.Add("-7.7");
		this.PYL_Temp1.Items.Add("-7.8");
		this.PYL_Temp1.Items.Add("-7.9");
		this.PYL_Temp1.Items.Add("-8.0");
		this.PYL_Temp1.Items.Add("-8.1");
		this.PYL_Temp1.Items.Add("-8.2");
		this.PYL_Temp1.Items.Add("-8.3");
		this.PYL_Temp1.Items.Add("-8.4");
		this.PYL_Temp1.Items.Add("-8.5");
		this.PYL_Temp1.Items.Add("-8.6");
		this.PYL_Temp1.Items.Add("-8.7");
		this.PYL_Temp1.Items.Add("-8.8");
		this.PYL_Temp1.Items.Add("-8.9");
		this.PYL_Temp1.Items.Add("-9.0");
		this.PYL_Temp1.Items.Add("-9.1");
		this.PYL_Temp1.Items.Add("-9.2");
		this.PYL_Temp1.Items.Add("-9.3");
		this.PYL_Temp1.Items.Add("-9.4");
		this.PYL_Temp1.Items.Add("-9.5");
		this.PYL_Temp1.Items.Add("-9.6");
		this.PYL_Temp1.Items.Add("-9.7");
		this.PYL_Temp1.Items.Add("-9.8");
		this.PYL_Temp1.Items.Add("-9.9");
		this.PYL_Temp1.Items.Add("-10.0");
		this.PYL_Temp1.Items.Add("-10.1");
		this.PYL_Temp1.Items.Add("-10.2");
		this.PYL_Temp1.Items.Add("-10.3");
		this.PYL_Temp1.Items.Add("-10.4");
		this.PYL_Temp1.Items.Add("-10.5");
		this.PYL_Temp1.Items.Add("-10.6");
		this.PYL_Temp1.Items.Add("-10.7");
		this.PYL_Temp1.Items.Add("-10.8");
		this.PYL_Temp1.Items.Add("-10.9");
		this.PYL_Temp1.Items.Add("-11.0");
		this.PYL_Temp1.Items.Add("-11.1");
		this.PYL_Temp1.Items.Add("-11.2");
		this.PYL_Temp1.Items.Add("-11.3");
		this.PYL_Temp1.Items.Add("-11.4");
		this.PYL_Temp1.Items.Add("-11.5");
		this.PYL_Temp1.Items.Add("-11.6");
		this.PYL_Temp1.Items.Add("-11.7");
		this.PYL_Temp1.Items.Add("-11.8");
		this.PYL_Temp1.Items.Add("-1.9");
		this.PYL_Temp1.Items.Add("-12.0");
		this.PYL_Temp1.Items.Add("-12.1");
		this.PYL_Temp1.Items.Add("-12.2");
		this.PYL_Temp1.Items.Add("-12.3");
		this.PYL_Temp1.Items.Add("-12.4");
		this.PYL_Temp1.Items.Add("-12.5");
		this.PYL_Temp1.Items.Add("-12.6");
		this.PYL_Temp1.Items.Add("-12.7");
		this.PYL_Temp1.Items.Add("-12.8");
		this.PYL_Temp1.Items.Add("-12.9");
		this.PYL_Temp1.Items.Add("-13.0");
		this.PYL_Temp1.Items.Add("-13.1");
		this.PYL_Temp1.Items.Add("-13.2");
		this.PYL_Temp1.Items.Add("-13.3");
		this.PYL_Temp1.Items.Add("-13.4");
		this.PYL_Temp1.Items.Add("-13.5");
		this.PYL_Temp1.Items.Add("-13.6");
		this.PYL_Temp1.Items.Add("-13.7");
		this.PYL_Temp1.Items.Add("-13.8");
		this.PYL_Temp1.Items.Add("-13.9");
		this.PYL_Temp1.Items.Add("-14.0");
		this.PYL_Temp1.Items.Add("-14.1");
		this.PYL_Temp1.Items.Add("-14.2");
		this.PYL_Temp1.Items.Add("-14.3");
		this.PYL_Temp1.Items.Add("-14.4");
		this.PYL_Temp1.Items.Add("-14.5");
		this.PYL_Temp1.Items.Add("-14.6");
		this.PYL_Temp1.Items.Add("-14.7");
		this.PYL_Temp1.Items.Add("-14.8");
		this.PYL_Temp1.Items.Add("-14.9");
		this.PYL_Temp1.Items.Add("-15.0");
		this.PYL_Temp1.Items.Add("-15.1");
		this.PYL_Temp1.Items.Add("-15.2");
		this.PYL_Temp1.Items.Add("-15.3");
		this.PYL_Temp1.Items.Add("-15.4");
		this.PYL_Temp1.Items.Add("-15.5");
		this.PYL_Temp1.Items.Add("-15.6");
		this.PYL_Temp1.Items.Add("-15.7");
		this.PYL_Temp1.Items.Add("-15.8");
		this.PYL_Temp1.Items.Add("-15.9");
		this.PYL_Temp1.Items.Add("-16.0");
		this.PYL_Temp1.Items.Add("-16.1");
		this.PYL_Temp1.Items.Add("-16.2");
		this.PYL_Temp1.Items.Add("-16.3");
		this.PYL_Temp1.Items.Add("-16.4");
		this.PYL_Temp1.Items.Add("-16.5");
		this.PYL_Temp1.Items.Add("-16.6");
		this.PYL_Temp1.Items.Add("-16.7");
		this.PYL_Temp1.Items.Add("-16.8");
		this.PYL_Temp1.Items.Add("-16.9");
		this.PYL_Temp1.Items.Add("-17.0");
		this.PYL_Temp1.Items.Add("-17.1");
		this.PYL_Temp1.Items.Add("-17.2");
		this.PYL_Temp1.Items.Add("-17.3");
		this.PYL_Temp1.Items.Add("-17.4");
		this.PYL_Temp1.Items.Add("-17.5");
		this.PYL_Temp1.Items.Add("-17.6");
		this.PYL_Temp1.Items.Add("-17.7");
		this.PYL_Temp1.Items.Add("-17.8");
		this.PYL_Temp1.Items.Add("-17.9");
		this.PYL_Temp1.Items.Add("-18.0");
		this.PYL_Temp1.Items.Add("-18.1");
		this.PYL_Temp1.Items.Add("-18.2");
		this.PYL_Temp1.Items.Add("-18.3");
		this.PYL_Temp1.Items.Add("-18.4");
		this.PYL_Temp1.Items.Add("-18.5");
		this.PYL_Temp1.Items.Add("-18.6");
		this.PYL_Temp1.Items.Add("-18.7");
		this.PYL_Temp1.Items.Add("-18.8");
		this.PYL_Temp1.Items.Add("-18.9");
		this.PYL_Temp1.Items.Add("-19.0");
		this.PYL_Temp1.Items.Add("-19.1");
		this.PYL_Temp1.Items.Add("-19.2");
		this.PYL_Temp1.Items.Add("-19.3");
		this.PYL_Temp1.Items.Add("-19.4");
		this.PYL_Temp1.Items.Add("-19.5");
		this.PYL_Temp1.Items.Add("-19.6");
		this.PYL_Temp1.Items.Add("-19.7");
		this.PYL_Temp1.Items.Add("-19.8");
		this.PYL_Temp1.Items.Add("-19.9");
		this.PYL_Temp1.Items.Add("-20.0");
		this.PYL_Temp1.Location = new System.Drawing.Point(129, 498);
		this.PYL_Temp1.Name = "PYL_Temp1";
		this.PYL_Temp1.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp1.TabIndex = 57;
		this.PYL_Temp1.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.PYL_Temp1.SelectedItemChanged += new System.EventHandler(domainUpDown1_SelectedItemChanged);
		this.Read_PYL1.Location = new System.Drawing.Point(236, 498);
		this.Read_PYL1.Name = "Read_PYL1";
		this.Read_PYL1.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL1.TabIndex = 0;
		this.Read_PYL1.Text = "读取";
		this.Read_PYL1.UseVisualStyleBackColor = true;
		this.Read_PYL1.Click += new System.EventHandler(button1_Click);
		this.SET_PYL1.Location = new System.Drawing.Point(316, 498);
		this.SET_PYL1.Name = "SET_PYL1";
		this.SET_PYL1.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL1.TabIndex = 59;
		this.SET_PYL1.Text = "设置";
		this.SET_PYL1.UseVisualStyleBackColor = true;
		this.SET_PYL1.Click += new System.EventHandler(button2_Click);
		this.label8.AutoSize = true;
		this.label8.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label8.Location = new System.Drawing.Point(191, 502);
		this.label8.Name = "label8";
		this.label8.Size = new System.Drawing.Size(26, 22);
		this.label8.TabIndex = 71;
		this.label8.Text = "℃";
		this.label13.AutoSize = true;
		this.label13.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label13.Location = new System.Drawing.Point(191, 542);
		this.label13.Name = "label13";
		this.label13.Size = new System.Drawing.Size(26, 22);
		this.label13.TabIndex = 76;
		this.label13.Text = "℃";
		this.SET_PYL2.Location = new System.Drawing.Point(316, 538);
		this.SET_PYL2.Name = "SET_PYL2";
		this.SET_PYL2.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL2.TabIndex = 75;
		this.SET_PYL2.Text = "设置";
		this.SET_PYL2.UseVisualStyleBackColor = true;
		this.SET_PYL2.Click += new System.EventHandler(SET_PYL2_Click);
		this.Read_PYL2.Location = new System.Drawing.Point(236, 538);
		this.Read_PYL2.Name = "Read_PYL2";
		this.Read_PYL2.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL2.TabIndex = 72;
		this.Read_PYL2.Text = "读取";
		this.Read_PYL2.UseVisualStyleBackColor = true;
		this.Read_PYL2.Click += new System.EventHandler(Read_PYL2_Click);
		this.PYL_Temp2.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp2.Items.Add("10.0");
		this.PYL_Temp2.Items.Add("9.9");
		this.PYL_Temp2.Items.Add("9.8");
		this.PYL_Temp2.Items.Add("9.7");
		this.PYL_Temp2.Items.Add("9.6");
		this.PYL_Temp2.Items.Add("9.5");
		this.PYL_Temp2.Items.Add("9.4");
		this.PYL_Temp2.Items.Add("9.3");
		this.PYL_Temp2.Items.Add("9.2");
		this.PYL_Temp2.Items.Add("9.1");
		this.PYL_Temp2.Items.Add("9.0");
		this.PYL_Temp2.Items.Add("8.9");
		this.PYL_Temp2.Items.Add("8.8");
		this.PYL_Temp2.Items.Add("8.7");
		this.PYL_Temp2.Items.Add("8.6");
		this.PYL_Temp2.Items.Add("8.5");
		this.PYL_Temp2.Items.Add("8.4");
		this.PYL_Temp2.Items.Add("8.3");
		this.PYL_Temp2.Items.Add("8.2");
		this.PYL_Temp2.Items.Add("8.1");
		this.PYL_Temp2.Items.Add("8.0");
		this.PYL_Temp2.Items.Add("7.9");
		this.PYL_Temp2.Items.Add("7.8");
		this.PYL_Temp2.Items.Add("7.7");
		this.PYL_Temp2.Items.Add("7.6");
		this.PYL_Temp2.Items.Add("7.5");
		this.PYL_Temp2.Items.Add("7.4");
		this.PYL_Temp2.Items.Add("7.3");
		this.PYL_Temp2.Items.Add("7.2");
		this.PYL_Temp2.Items.Add("7.1");
		this.PYL_Temp2.Items.Add("7.0");
		this.PYL_Temp2.Items.Add("6.9");
		this.PYL_Temp2.Items.Add("6.8");
		this.PYL_Temp2.Items.Add("6.7");
		this.PYL_Temp2.Items.Add("6.6");
		this.PYL_Temp2.Items.Add("6.5");
		this.PYL_Temp2.Items.Add("6.4");
		this.PYL_Temp2.Items.Add("6.3");
		this.PYL_Temp2.Items.Add("6.2");
		this.PYL_Temp2.Items.Add("6.1");
		this.PYL_Temp2.Items.Add("6.0");
		this.PYL_Temp2.Items.Add("5.9");
		this.PYL_Temp2.Items.Add("5.8");
		this.PYL_Temp2.Items.Add("5.7");
		this.PYL_Temp2.Items.Add("5.6");
		this.PYL_Temp2.Items.Add("5.5");
		this.PYL_Temp2.Items.Add("5.4");
		this.PYL_Temp2.Items.Add("5.3");
		this.PYL_Temp2.Items.Add("5.2");
		this.PYL_Temp2.Items.Add("5.1");
		this.PYL_Temp2.Items.Add("5.0");
		this.PYL_Temp2.Items.Add("4.9");
		this.PYL_Temp2.Items.Add("4.8");
		this.PYL_Temp2.Items.Add("4.7");
		this.PYL_Temp2.Items.Add("4.6");
		this.PYL_Temp2.Items.Add("4.5");
		this.PYL_Temp2.Items.Add("4.4");
		this.PYL_Temp2.Items.Add("4.3");
		this.PYL_Temp2.Items.Add("4.2");
		this.PYL_Temp2.Items.Add("4.1");
		this.PYL_Temp2.Items.Add("4.0");
		this.PYL_Temp2.Items.Add("3.9");
		this.PYL_Temp2.Items.Add("3.8");
		this.PYL_Temp2.Items.Add("3.7");
		this.PYL_Temp2.Items.Add("3.6");
		this.PYL_Temp2.Items.Add("3.5");
		this.PYL_Temp2.Items.Add("3.4");
		this.PYL_Temp2.Items.Add("3.3");
		this.PYL_Temp2.Items.Add("3.2");
		this.PYL_Temp2.Items.Add("3.1");
		this.PYL_Temp2.Items.Add("3.0");
		this.PYL_Temp2.Items.Add("2.9");
		this.PYL_Temp2.Items.Add("2.8");
		this.PYL_Temp2.Items.Add("2.7");
		this.PYL_Temp2.Items.Add("2.6");
		this.PYL_Temp2.Items.Add("2.5");
		this.PYL_Temp2.Items.Add("2.4");
		this.PYL_Temp2.Items.Add("2.3");
		this.PYL_Temp2.Items.Add("2.2");
		this.PYL_Temp2.Items.Add("2.1");
		this.PYL_Temp2.Items.Add("2.0");
		this.PYL_Temp2.Items.Add("1.9");
		this.PYL_Temp2.Items.Add("1.8");
		this.PYL_Temp2.Items.Add("1.7");
		this.PYL_Temp2.Items.Add("1.6");
		this.PYL_Temp2.Items.Add("1.5");
		this.PYL_Temp2.Items.Add("1.4");
		this.PYL_Temp2.Items.Add("1.3");
		this.PYL_Temp2.Items.Add("1.2");
		this.PYL_Temp2.Items.Add("1.1");
		this.PYL_Temp2.Items.Add("1.0");
		this.PYL_Temp2.Items.Add("0.9");
		this.PYL_Temp2.Items.Add("0.8");
		this.PYL_Temp2.Items.Add("0.7");
		this.PYL_Temp2.Items.Add("0.6");
		this.PYL_Temp2.Items.Add("0.5");
		this.PYL_Temp2.Items.Add("0.4");
		this.PYL_Temp2.Items.Add("0.3");
		this.PYL_Temp2.Items.Add("0.2");
		this.PYL_Temp2.Items.Add("0.1");
		this.PYL_Temp2.Items.Add("0.0");
		this.PYL_Temp2.Items.Add("-0.1");
		this.PYL_Temp2.Items.Add("-0.2");
		this.PYL_Temp2.Items.Add("-0.3");
		this.PYL_Temp2.Items.Add("-0.4");
		this.PYL_Temp2.Items.Add("-0.5");
		this.PYL_Temp2.Items.Add("-0.6");
		this.PYL_Temp2.Items.Add("-0.7");
		this.PYL_Temp2.Items.Add("-0.8");
		this.PYL_Temp2.Items.Add("-0.9");
		this.PYL_Temp2.Items.Add("-1.0");
		this.PYL_Temp2.Items.Add("-1.1");
		this.PYL_Temp2.Items.Add("-1.2");
		this.PYL_Temp2.Items.Add("-1.3");
		this.PYL_Temp2.Items.Add("-1.4");
		this.PYL_Temp2.Items.Add("-1.5");
		this.PYL_Temp2.Items.Add("-1.6");
		this.PYL_Temp2.Items.Add("-1.7");
		this.PYL_Temp2.Items.Add("-1.8");
		this.PYL_Temp2.Items.Add("-1.9");
		this.PYL_Temp2.Items.Add("-2.0");
		this.PYL_Temp2.Items.Add("-2.1");
		this.PYL_Temp2.Items.Add("-2.2");
		this.PYL_Temp2.Items.Add("-2.3");
		this.PYL_Temp2.Items.Add("-2.4");
		this.PYL_Temp2.Items.Add("-2.5");
		this.PYL_Temp2.Items.Add("-2.6");
		this.PYL_Temp2.Items.Add("-2.7");
		this.PYL_Temp2.Items.Add("-2.8");
		this.PYL_Temp2.Items.Add("-2.9");
		this.PYL_Temp2.Items.Add("-3.0");
		this.PYL_Temp2.Items.Add("-3.1");
		this.PYL_Temp2.Items.Add("-3.2");
		this.PYL_Temp2.Items.Add("-3.3");
		this.PYL_Temp2.Items.Add("-3.4");
		this.PYL_Temp2.Items.Add("-3.5");
		this.PYL_Temp2.Items.Add("-3.6");
		this.PYL_Temp2.Items.Add("-3.7");
		this.PYL_Temp2.Items.Add("-3.8");
		this.PYL_Temp2.Items.Add("-3.9");
		this.PYL_Temp2.Items.Add("-4.0");
		this.PYL_Temp2.Items.Add("-4.1");
		this.PYL_Temp2.Items.Add("-4.2");
		this.PYL_Temp2.Items.Add("-4.3");
		this.PYL_Temp2.Items.Add("-4.4");
		this.PYL_Temp2.Items.Add("-4.5");
		this.PYL_Temp2.Items.Add("-4.6");
		this.PYL_Temp2.Items.Add("-4.7");
		this.PYL_Temp2.Items.Add("-4.8");
		this.PYL_Temp2.Items.Add("-4.9");
		this.PYL_Temp2.Items.Add("-5.0");
		this.PYL_Temp2.Items.Add("-5.1");
		this.PYL_Temp2.Items.Add("-5.2");
		this.PYL_Temp2.Items.Add("-5.3");
		this.PYL_Temp2.Items.Add("-5.4");
		this.PYL_Temp2.Items.Add("-5.5");
		this.PYL_Temp2.Items.Add("-5.6");
		this.PYL_Temp2.Items.Add("-5.7");
		this.PYL_Temp2.Items.Add("-5.8");
		this.PYL_Temp2.Items.Add("-5.9");
		this.PYL_Temp2.Items.Add("-6.0");
		this.PYL_Temp2.Items.Add("-6.1");
		this.PYL_Temp2.Items.Add("-6.2");
		this.PYL_Temp2.Items.Add("-6.3");
		this.PYL_Temp2.Items.Add("-6.4");
		this.PYL_Temp2.Items.Add("-6.5");
		this.PYL_Temp2.Items.Add("-6.6");
		this.PYL_Temp2.Items.Add("-6.7");
		this.PYL_Temp2.Items.Add("-6.8");
		this.PYL_Temp2.Items.Add("-6.9");
		this.PYL_Temp2.Items.Add("-7.0");
		this.PYL_Temp2.Items.Add("-7.1");
		this.PYL_Temp2.Items.Add("-7.2");
		this.PYL_Temp2.Items.Add("-7.3");
		this.PYL_Temp2.Items.Add("-7.4");
		this.PYL_Temp2.Items.Add("-7.5");
		this.PYL_Temp2.Items.Add("-7.6");
		this.PYL_Temp2.Items.Add("-7.7");
		this.PYL_Temp2.Items.Add("-7.8");
		this.PYL_Temp2.Items.Add("-7.9");
		this.PYL_Temp2.Items.Add("-8.0");
		this.PYL_Temp2.Items.Add("-8.1");
		this.PYL_Temp2.Items.Add("-8.2");
		this.PYL_Temp2.Items.Add("-8.3");
		this.PYL_Temp2.Items.Add("-8.4");
		this.PYL_Temp2.Items.Add("-8.5");
		this.PYL_Temp2.Items.Add("-8.6");
		this.PYL_Temp2.Items.Add("-8.7");
		this.PYL_Temp2.Items.Add("-8.8");
		this.PYL_Temp2.Items.Add("-8.9");
		this.PYL_Temp2.Items.Add("-9.0");
		this.PYL_Temp2.Items.Add("-9.1");
		this.PYL_Temp2.Items.Add("-9.2");
		this.PYL_Temp2.Items.Add("-9.3");
		this.PYL_Temp2.Items.Add("-9.4");
		this.PYL_Temp2.Items.Add("-9.5");
		this.PYL_Temp2.Items.Add("-9.6");
		this.PYL_Temp2.Items.Add("-9.7");
		this.PYL_Temp2.Items.Add("-9.8");
		this.PYL_Temp2.Items.Add("-9.9");
		this.PYL_Temp2.Items.Add("-10.0");
		this.PYL_Temp2.Items.Add("-10.1");
		this.PYL_Temp2.Items.Add("-10.2");
		this.PYL_Temp2.Items.Add("-10.3");
		this.PYL_Temp2.Items.Add("-10.4");
		this.PYL_Temp2.Items.Add("-10.5");
		this.PYL_Temp2.Items.Add("-10.6");
		this.PYL_Temp2.Items.Add("-10.7");
		this.PYL_Temp2.Items.Add("-10.8");
		this.PYL_Temp2.Items.Add("-10.9");
		this.PYL_Temp2.Items.Add("-11.0");
		this.PYL_Temp2.Items.Add("-11.1");
		this.PYL_Temp2.Items.Add("-11.2");
		this.PYL_Temp2.Items.Add("-11.3");
		this.PYL_Temp2.Items.Add("-11.4");
		this.PYL_Temp2.Items.Add("-11.5");
		this.PYL_Temp2.Items.Add("-11.6");
		this.PYL_Temp2.Items.Add("-11.7");
		this.PYL_Temp2.Items.Add("-11.8");
		this.PYL_Temp2.Items.Add("-1.9");
		this.PYL_Temp2.Items.Add("-12.0");
		this.PYL_Temp2.Items.Add("-12.1");
		this.PYL_Temp2.Items.Add("-12.2");
		this.PYL_Temp2.Items.Add("-12.3");
		this.PYL_Temp2.Items.Add("-12.4");
		this.PYL_Temp2.Items.Add("-12.5");
		this.PYL_Temp2.Items.Add("-12.6");
		this.PYL_Temp2.Items.Add("-12.7");
		this.PYL_Temp2.Items.Add("-12.8");
		this.PYL_Temp2.Items.Add("-12.9");
		this.PYL_Temp2.Items.Add("-13.0");
		this.PYL_Temp2.Items.Add("-13.1");
		this.PYL_Temp2.Items.Add("-13.2");
		this.PYL_Temp2.Items.Add("-13.3");
		this.PYL_Temp2.Items.Add("-13.4");
		this.PYL_Temp2.Items.Add("-13.5");
		this.PYL_Temp2.Items.Add("-13.6");
		this.PYL_Temp2.Items.Add("-13.7");
		this.PYL_Temp2.Items.Add("-13.8");
		this.PYL_Temp2.Items.Add("-13.9");
		this.PYL_Temp2.Items.Add("-14.0");
		this.PYL_Temp2.Items.Add("-14.1");
		this.PYL_Temp2.Items.Add("-14.2");
		this.PYL_Temp2.Items.Add("-14.3");
		this.PYL_Temp2.Items.Add("-14.4");
		this.PYL_Temp2.Items.Add("-14.5");
		this.PYL_Temp2.Items.Add("-14.6");
		this.PYL_Temp2.Items.Add("-14.7");
		this.PYL_Temp2.Items.Add("-14.8");
		this.PYL_Temp2.Items.Add("-14.9");
		this.PYL_Temp2.Items.Add("-15.0");
		this.PYL_Temp2.Items.Add("-15.1");
		this.PYL_Temp2.Items.Add("-15.2");
		this.PYL_Temp2.Items.Add("-15.3");
		this.PYL_Temp2.Items.Add("-15.4");
		this.PYL_Temp2.Items.Add("-15.5");
		this.PYL_Temp2.Items.Add("-15.6");
		this.PYL_Temp2.Items.Add("-15.7");
		this.PYL_Temp2.Items.Add("-15.8");
		this.PYL_Temp2.Items.Add("-15.9");
		this.PYL_Temp2.Items.Add("-16.0");
		this.PYL_Temp2.Items.Add("-16.1");
		this.PYL_Temp2.Items.Add("-16.2");
		this.PYL_Temp2.Items.Add("-16.3");
		this.PYL_Temp2.Items.Add("-16.4");
		this.PYL_Temp2.Items.Add("-16.5");
		this.PYL_Temp2.Items.Add("-16.6");
		this.PYL_Temp2.Items.Add("-16.7");
		this.PYL_Temp2.Items.Add("-16.8");
		this.PYL_Temp2.Items.Add("-16.9");
		this.PYL_Temp2.Items.Add("-17.0");
		this.PYL_Temp2.Items.Add("-17.1");
		this.PYL_Temp2.Items.Add("-17.2");
		this.PYL_Temp2.Items.Add("-17.3");
		this.PYL_Temp2.Items.Add("-17.4");
		this.PYL_Temp2.Items.Add("-17.5");
		this.PYL_Temp2.Items.Add("-17.6");
		this.PYL_Temp2.Items.Add("-17.7");
		this.PYL_Temp2.Items.Add("-17.8");
		this.PYL_Temp2.Items.Add("-17.9");
		this.PYL_Temp2.Items.Add("-18.0");
		this.PYL_Temp2.Items.Add("-18.1");
		this.PYL_Temp2.Items.Add("-18.2");
		this.PYL_Temp2.Items.Add("-18.3");
		this.PYL_Temp2.Items.Add("-18.4");
		this.PYL_Temp2.Items.Add("-18.5");
		this.PYL_Temp2.Items.Add("-18.6");
		this.PYL_Temp2.Items.Add("-18.7");
		this.PYL_Temp2.Items.Add("-18.8");
		this.PYL_Temp2.Items.Add("-18.9");
		this.PYL_Temp2.Items.Add("-19.0");
		this.PYL_Temp2.Items.Add("-19.1");
		this.PYL_Temp2.Items.Add("-19.2");
		this.PYL_Temp2.Items.Add("-19.3");
		this.PYL_Temp2.Items.Add("-19.4");
		this.PYL_Temp2.Items.Add("-19.5");
		this.PYL_Temp2.Items.Add("-19.6");
		this.PYL_Temp2.Items.Add("-19.7");
		this.PYL_Temp2.Items.Add("-19.8");
		this.PYL_Temp2.Items.Add("-19.9");
		this.PYL_Temp2.Items.Add("-20.0");
		this.PYL_Temp2.Location = new System.Drawing.Point(129, 538);
		this.PYL_Temp2.Name = "PYL_Temp2";
		this.PYL_Temp2.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp2.TabIndex = 74;
		this.PYL_Temp2.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label14.AutoSize = true;
		this.label14.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label14.Location = new System.Drawing.Point(17, 540);
		this.label14.Name = "label14";
		this.label14.Size = new System.Drawing.Size(115, 21);
		this.label14.TabIndex = 73;
		this.label14.Text = "第2路偏移量：";
		this.label15.AutoSize = true;
		this.label15.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label15.Location = new System.Drawing.Point(191, 581);
		this.label15.Name = "label15";
		this.label15.Size = new System.Drawing.Size(26, 22);
		this.label15.TabIndex = 81;
		this.label15.Text = "℃";
		this.SET_PYL3.Location = new System.Drawing.Point(316, 577);
		this.SET_PYL3.Name = "SET_PYL3";
		this.SET_PYL3.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL3.TabIndex = 80;
		this.SET_PYL3.Text = "设置";
		this.SET_PYL3.UseVisualStyleBackColor = true;
		this.SET_PYL3.Click += new System.EventHandler(SET_PYL3_Click);
		this.Read_PYL3.Location = new System.Drawing.Point(236, 577);
		this.Read_PYL3.Name = "Read_PYL3";
		this.Read_PYL3.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL3.TabIndex = 77;
		this.Read_PYL3.Text = "读取";
		this.Read_PYL3.UseVisualStyleBackColor = true;
		this.Read_PYL3.Click += new System.EventHandler(Read_PYL3_Click);
		this.PYL_Temp3.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp3.Items.Add("10.0");
		this.PYL_Temp3.Items.Add("9.9");
		this.PYL_Temp3.Items.Add("9.8");
		this.PYL_Temp3.Items.Add("9.7");
		this.PYL_Temp3.Items.Add("9.6");
		this.PYL_Temp3.Items.Add("9.5");
		this.PYL_Temp3.Items.Add("9.4");
		this.PYL_Temp3.Items.Add("9.3");
		this.PYL_Temp3.Items.Add("9.2");
		this.PYL_Temp3.Items.Add("9.1");
		this.PYL_Temp3.Items.Add("9.0");
		this.PYL_Temp3.Items.Add("8.9");
		this.PYL_Temp3.Items.Add("8.8");
		this.PYL_Temp3.Items.Add("8.7");
		this.PYL_Temp3.Items.Add("8.6");
		this.PYL_Temp3.Items.Add("8.5");
		this.PYL_Temp3.Items.Add("8.4");
		this.PYL_Temp3.Items.Add("8.3");
		this.PYL_Temp3.Items.Add("8.2");
		this.PYL_Temp3.Items.Add("8.1");
		this.PYL_Temp3.Items.Add("8.0");
		this.PYL_Temp3.Items.Add("7.9");
		this.PYL_Temp3.Items.Add("7.8");
		this.PYL_Temp3.Items.Add("7.7");
		this.PYL_Temp3.Items.Add("7.6");
		this.PYL_Temp3.Items.Add("7.5");
		this.PYL_Temp3.Items.Add("7.4");
		this.PYL_Temp3.Items.Add("7.3");
		this.PYL_Temp3.Items.Add("7.2");
		this.PYL_Temp3.Items.Add("7.1");
		this.PYL_Temp3.Items.Add("7.0");
		this.PYL_Temp3.Items.Add("6.9");
		this.PYL_Temp3.Items.Add("6.8");
		this.PYL_Temp3.Items.Add("6.7");
		this.PYL_Temp3.Items.Add("6.6");
		this.PYL_Temp3.Items.Add("6.5");
		this.PYL_Temp3.Items.Add("6.4");
		this.PYL_Temp3.Items.Add("6.3");
		this.PYL_Temp3.Items.Add("6.2");
		this.PYL_Temp3.Items.Add("6.1");
		this.PYL_Temp3.Items.Add("6.0");
		this.PYL_Temp3.Items.Add("5.9");
		this.PYL_Temp3.Items.Add("5.8");
		this.PYL_Temp3.Items.Add("5.7");
		this.PYL_Temp3.Items.Add("5.6");
		this.PYL_Temp3.Items.Add("5.5");
		this.PYL_Temp3.Items.Add("5.4");
		this.PYL_Temp3.Items.Add("5.3");
		this.PYL_Temp3.Items.Add("5.2");
		this.PYL_Temp3.Items.Add("5.1");
		this.PYL_Temp3.Items.Add("5.0");
		this.PYL_Temp3.Items.Add("4.9");
		this.PYL_Temp3.Items.Add("4.8");
		this.PYL_Temp3.Items.Add("4.7");
		this.PYL_Temp3.Items.Add("4.6");
		this.PYL_Temp3.Items.Add("4.5");
		this.PYL_Temp3.Items.Add("4.4");
		this.PYL_Temp3.Items.Add("4.3");
		this.PYL_Temp3.Items.Add("4.2");
		this.PYL_Temp3.Items.Add("4.1");
		this.PYL_Temp3.Items.Add("4.0");
		this.PYL_Temp3.Items.Add("3.9");
		this.PYL_Temp3.Items.Add("3.8");
		this.PYL_Temp3.Items.Add("3.7");
		this.PYL_Temp3.Items.Add("3.6");
		this.PYL_Temp3.Items.Add("3.5");
		this.PYL_Temp3.Items.Add("3.4");
		this.PYL_Temp3.Items.Add("3.3");
		this.PYL_Temp3.Items.Add("3.2");
		this.PYL_Temp3.Items.Add("3.1");
		this.PYL_Temp3.Items.Add("3.0");
		this.PYL_Temp3.Items.Add("2.9");
		this.PYL_Temp3.Items.Add("2.8");
		this.PYL_Temp3.Items.Add("2.7");
		this.PYL_Temp3.Items.Add("2.6");
		this.PYL_Temp3.Items.Add("2.5");
		this.PYL_Temp3.Items.Add("2.4");
		this.PYL_Temp3.Items.Add("2.3");
		this.PYL_Temp3.Items.Add("2.2");
		this.PYL_Temp3.Items.Add("2.1");
		this.PYL_Temp3.Items.Add("2.0");
		this.PYL_Temp3.Items.Add("1.9");
		this.PYL_Temp3.Items.Add("1.8");
		this.PYL_Temp3.Items.Add("1.7");
		this.PYL_Temp3.Items.Add("1.6");
		this.PYL_Temp3.Items.Add("1.5");
		this.PYL_Temp3.Items.Add("1.4");
		this.PYL_Temp3.Items.Add("1.3");
		this.PYL_Temp3.Items.Add("1.2");
		this.PYL_Temp3.Items.Add("1.1");
		this.PYL_Temp3.Items.Add("1.0");
		this.PYL_Temp3.Items.Add("0.9");
		this.PYL_Temp3.Items.Add("0.8");
		this.PYL_Temp3.Items.Add("0.7");
		this.PYL_Temp3.Items.Add("0.6");
		this.PYL_Temp3.Items.Add("0.5");
		this.PYL_Temp3.Items.Add("0.4");
		this.PYL_Temp3.Items.Add("0.3");
		this.PYL_Temp3.Items.Add("0.2");
		this.PYL_Temp3.Items.Add("0.1");
		this.PYL_Temp3.Items.Add("0.0");
		this.PYL_Temp3.Items.Add("-0.1");
		this.PYL_Temp3.Items.Add("-0.2");
		this.PYL_Temp3.Items.Add("-0.3");
		this.PYL_Temp3.Items.Add("-0.4");
		this.PYL_Temp3.Items.Add("-0.5");
		this.PYL_Temp3.Items.Add("-0.6");
		this.PYL_Temp3.Items.Add("-0.7");
		this.PYL_Temp3.Items.Add("-0.8");
		this.PYL_Temp3.Items.Add("-0.9");
		this.PYL_Temp3.Items.Add("-1.0");
		this.PYL_Temp3.Items.Add("-1.1");
		this.PYL_Temp3.Items.Add("-1.2");
		this.PYL_Temp3.Items.Add("-1.3");
		this.PYL_Temp3.Items.Add("-1.4");
		this.PYL_Temp3.Items.Add("-1.5");
		this.PYL_Temp3.Items.Add("-1.6");
		this.PYL_Temp3.Items.Add("-1.7");
		this.PYL_Temp3.Items.Add("-1.8");
		this.PYL_Temp3.Items.Add("-1.9");
		this.PYL_Temp3.Items.Add("-2.0");
		this.PYL_Temp3.Items.Add("-2.1");
		this.PYL_Temp3.Items.Add("-2.2");
		this.PYL_Temp3.Items.Add("-2.3");
		this.PYL_Temp3.Items.Add("-2.4");
		this.PYL_Temp3.Items.Add("-2.5");
		this.PYL_Temp3.Items.Add("-2.6");
		this.PYL_Temp3.Items.Add("-2.7");
		this.PYL_Temp3.Items.Add("-2.8");
		this.PYL_Temp3.Items.Add("-2.9");
		this.PYL_Temp3.Items.Add("-3.0");
		this.PYL_Temp3.Items.Add("-3.1");
		this.PYL_Temp3.Items.Add("-3.2");
		this.PYL_Temp3.Items.Add("-3.3");
		this.PYL_Temp3.Items.Add("-3.4");
		this.PYL_Temp3.Items.Add("-3.5");
		this.PYL_Temp3.Items.Add("-3.6");
		this.PYL_Temp3.Items.Add("-3.7");
		this.PYL_Temp3.Items.Add("-3.8");
		this.PYL_Temp3.Items.Add("-3.9");
		this.PYL_Temp3.Items.Add("-4.0");
		this.PYL_Temp3.Items.Add("-4.1");
		this.PYL_Temp3.Items.Add("-4.2");
		this.PYL_Temp3.Items.Add("-4.3");
		this.PYL_Temp3.Items.Add("-4.4");
		this.PYL_Temp3.Items.Add("-4.5");
		this.PYL_Temp3.Items.Add("-4.6");
		this.PYL_Temp3.Items.Add("-4.7");
		this.PYL_Temp3.Items.Add("-4.8");
		this.PYL_Temp3.Items.Add("-4.9");
		this.PYL_Temp3.Items.Add("-5.0");
		this.PYL_Temp3.Items.Add("-5.1");
		this.PYL_Temp3.Items.Add("-5.2");
		this.PYL_Temp3.Items.Add("-5.3");
		this.PYL_Temp3.Items.Add("-5.4");
		this.PYL_Temp3.Items.Add("-5.5");
		this.PYL_Temp3.Items.Add("-5.6");
		this.PYL_Temp3.Items.Add("-5.7");
		this.PYL_Temp3.Items.Add("-5.8");
		this.PYL_Temp3.Items.Add("-5.9");
		this.PYL_Temp3.Items.Add("-6.0");
		this.PYL_Temp3.Items.Add("-6.1");
		this.PYL_Temp3.Items.Add("-6.2");
		this.PYL_Temp3.Items.Add("-6.3");
		this.PYL_Temp3.Items.Add("-6.4");
		this.PYL_Temp3.Items.Add("-6.5");
		this.PYL_Temp3.Items.Add("-6.6");
		this.PYL_Temp3.Items.Add("-6.7");
		this.PYL_Temp3.Items.Add("-6.8");
		this.PYL_Temp3.Items.Add("-6.9");
		this.PYL_Temp3.Items.Add("-7.0");
		this.PYL_Temp3.Items.Add("-7.1");
		this.PYL_Temp3.Items.Add("-7.2");
		this.PYL_Temp3.Items.Add("-7.3");
		this.PYL_Temp3.Items.Add("-7.4");
		this.PYL_Temp3.Items.Add("-7.5");
		this.PYL_Temp3.Items.Add("-7.6");
		this.PYL_Temp3.Items.Add("-7.7");
		this.PYL_Temp3.Items.Add("-7.8");
		this.PYL_Temp3.Items.Add("-7.9");
		this.PYL_Temp3.Items.Add("-8.0");
		this.PYL_Temp3.Items.Add("-8.1");
		this.PYL_Temp3.Items.Add("-8.2");
		this.PYL_Temp3.Items.Add("-8.3");
		this.PYL_Temp3.Items.Add("-8.4");
		this.PYL_Temp3.Items.Add("-8.5");
		this.PYL_Temp3.Items.Add("-8.6");
		this.PYL_Temp3.Items.Add("-8.7");
		this.PYL_Temp3.Items.Add("-8.8");
		this.PYL_Temp3.Items.Add("-8.9");
		this.PYL_Temp3.Items.Add("-9.0");
		this.PYL_Temp3.Items.Add("-9.1");
		this.PYL_Temp3.Items.Add("-9.2");
		this.PYL_Temp3.Items.Add("-9.3");
		this.PYL_Temp3.Items.Add("-9.4");
		this.PYL_Temp3.Items.Add("-9.5");
		this.PYL_Temp3.Items.Add("-9.6");
		this.PYL_Temp3.Items.Add("-9.7");
		this.PYL_Temp3.Items.Add("-9.8");
		this.PYL_Temp3.Items.Add("-9.9");
		this.PYL_Temp3.Items.Add("-10.0");
		this.PYL_Temp3.Items.Add("-10.1");
		this.PYL_Temp3.Items.Add("-10.2");
		this.PYL_Temp3.Items.Add("-10.3");
		this.PYL_Temp3.Items.Add("-10.4");
		this.PYL_Temp3.Items.Add("-10.5");
		this.PYL_Temp3.Items.Add("-10.6");
		this.PYL_Temp3.Items.Add("-10.7");
		this.PYL_Temp3.Items.Add("-10.8");
		this.PYL_Temp3.Items.Add("-10.9");
		this.PYL_Temp3.Items.Add("-11.0");
		this.PYL_Temp3.Items.Add("-11.1");
		this.PYL_Temp3.Items.Add("-11.2");
		this.PYL_Temp3.Items.Add("-11.3");
		this.PYL_Temp3.Items.Add("-11.4");
		this.PYL_Temp3.Items.Add("-11.5");
		this.PYL_Temp3.Items.Add("-11.6");
		this.PYL_Temp3.Items.Add("-11.7");
		this.PYL_Temp3.Items.Add("-11.8");
		this.PYL_Temp3.Items.Add("-1.9");
		this.PYL_Temp3.Items.Add("-12.0");
		this.PYL_Temp3.Items.Add("-12.1");
		this.PYL_Temp3.Items.Add("-12.2");
		this.PYL_Temp3.Items.Add("-12.3");
		this.PYL_Temp3.Items.Add("-12.4");
		this.PYL_Temp3.Items.Add("-12.5");
		this.PYL_Temp3.Items.Add("-12.6");
		this.PYL_Temp3.Items.Add("-12.7");
		this.PYL_Temp3.Items.Add("-12.8");
		this.PYL_Temp3.Items.Add("-12.9");
		this.PYL_Temp3.Items.Add("-13.0");
		this.PYL_Temp3.Items.Add("-13.1");
		this.PYL_Temp3.Items.Add("-13.2");
		this.PYL_Temp3.Items.Add("-13.3");
		this.PYL_Temp3.Items.Add("-13.4");
		this.PYL_Temp3.Items.Add("-13.5");
		this.PYL_Temp3.Items.Add("-13.6");
		this.PYL_Temp3.Items.Add("-13.7");
		this.PYL_Temp3.Items.Add("-13.8");
		this.PYL_Temp3.Items.Add("-13.9");
		this.PYL_Temp3.Items.Add("-14.0");
		this.PYL_Temp3.Items.Add("-14.1");
		this.PYL_Temp3.Items.Add("-14.2");
		this.PYL_Temp3.Items.Add("-14.3");
		this.PYL_Temp3.Items.Add("-14.4");
		this.PYL_Temp3.Items.Add("-14.5");
		this.PYL_Temp3.Items.Add("-14.6");
		this.PYL_Temp3.Items.Add("-14.7");
		this.PYL_Temp3.Items.Add("-14.8");
		this.PYL_Temp3.Items.Add("-14.9");
		this.PYL_Temp3.Items.Add("-15.0");
		this.PYL_Temp3.Items.Add("-15.1");
		this.PYL_Temp3.Items.Add("-15.2");
		this.PYL_Temp3.Items.Add("-15.3");
		this.PYL_Temp3.Items.Add("-15.4");
		this.PYL_Temp3.Items.Add("-15.5");
		this.PYL_Temp3.Items.Add("-15.6");
		this.PYL_Temp3.Items.Add("-15.7");
		this.PYL_Temp3.Items.Add("-15.8");
		this.PYL_Temp3.Items.Add("-15.9");
		this.PYL_Temp3.Items.Add("-16.0");
		this.PYL_Temp3.Items.Add("-16.1");
		this.PYL_Temp3.Items.Add("-16.2");
		this.PYL_Temp3.Items.Add("-16.3");
		this.PYL_Temp3.Items.Add("-16.4");
		this.PYL_Temp3.Items.Add("-16.5");
		this.PYL_Temp3.Items.Add("-16.6");
		this.PYL_Temp3.Items.Add("-16.7");
		this.PYL_Temp3.Items.Add("-16.8");
		this.PYL_Temp3.Items.Add("-16.9");
		this.PYL_Temp3.Items.Add("-17.0");
		this.PYL_Temp3.Items.Add("-17.1");
		this.PYL_Temp3.Items.Add("-17.2");
		this.PYL_Temp3.Items.Add("-17.3");
		this.PYL_Temp3.Items.Add("-17.4");
		this.PYL_Temp3.Items.Add("-17.5");
		this.PYL_Temp3.Items.Add("-17.6");
		this.PYL_Temp3.Items.Add("-17.7");
		this.PYL_Temp3.Items.Add("-17.8");
		this.PYL_Temp3.Items.Add("-17.9");
		this.PYL_Temp3.Items.Add("-18.0");
		this.PYL_Temp3.Items.Add("-18.1");
		this.PYL_Temp3.Items.Add("-18.2");
		this.PYL_Temp3.Items.Add("-18.3");
		this.PYL_Temp3.Items.Add("-18.4");
		this.PYL_Temp3.Items.Add("-18.5");
		this.PYL_Temp3.Items.Add("-18.6");
		this.PYL_Temp3.Items.Add("-18.7");
		this.PYL_Temp3.Items.Add("-18.8");
		this.PYL_Temp3.Items.Add("-18.9");
		this.PYL_Temp3.Items.Add("-19.0");
		this.PYL_Temp3.Items.Add("-19.1");
		this.PYL_Temp3.Items.Add("-19.2");
		this.PYL_Temp3.Items.Add("-19.3");
		this.PYL_Temp3.Items.Add("-19.4");
		this.PYL_Temp3.Items.Add("-19.5");
		this.PYL_Temp3.Items.Add("-19.6");
		this.PYL_Temp3.Items.Add("-19.7");
		this.PYL_Temp3.Items.Add("-19.8");
		this.PYL_Temp3.Items.Add("-19.9");
		this.PYL_Temp3.Items.Add("-20.0");
		this.PYL_Temp3.Location = new System.Drawing.Point(129, 577);
		this.PYL_Temp3.Name = "PYL_Temp3";
		this.PYL_Temp3.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp3.TabIndex = 79;
		this.PYL_Temp3.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label48.AutoSize = true;
		this.label48.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label48.Location = new System.Drawing.Point(17, 579);
		this.label48.Name = "label48";
		this.label48.Size = new System.Drawing.Size(115, 21);
		this.label48.TabIndex = 78;
		this.label48.Text = "第3路偏移量：";
		this.label49.AutoSize = true;
		this.label49.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label49.Location = new System.Drawing.Point(191, 620);
		this.label49.Name = "label49";
		this.label49.Size = new System.Drawing.Size(26, 22);
		this.label49.TabIndex = 86;
		this.label49.Text = "℃";
		this.SET_PYL4.Location = new System.Drawing.Point(316, 616);
		this.SET_PYL4.Name = "SET_PYL4";
		this.SET_PYL4.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL4.TabIndex = 85;
		this.SET_PYL4.Text = "设置";
		this.SET_PYL4.UseVisualStyleBackColor = true;
		this.SET_PYL4.Click += new System.EventHandler(SET_PYL4_Click);
		this.Read_PYL4.Location = new System.Drawing.Point(236, 616);
		this.Read_PYL4.Name = "Read_PYL4";
		this.Read_PYL4.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL4.TabIndex = 82;
		this.Read_PYL4.Text = "读取";
		this.Read_PYL4.UseVisualStyleBackColor = true;
		this.Read_PYL4.Click += new System.EventHandler(Read_PYL4_Click);
		this.PYL_Temp4.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp4.Items.Add("10.0");
		this.PYL_Temp4.Items.Add("9.9");
		this.PYL_Temp4.Items.Add("9.8");
		this.PYL_Temp4.Items.Add("9.7");
		this.PYL_Temp4.Items.Add("9.6");
		this.PYL_Temp4.Items.Add("9.5");
		this.PYL_Temp4.Items.Add("9.4");
		this.PYL_Temp4.Items.Add("9.3");
		this.PYL_Temp4.Items.Add("9.2");
		this.PYL_Temp4.Items.Add("9.1");
		this.PYL_Temp4.Items.Add("9.0");
		this.PYL_Temp4.Items.Add("8.9");
		this.PYL_Temp4.Items.Add("8.8");
		this.PYL_Temp4.Items.Add("8.7");
		this.PYL_Temp4.Items.Add("8.6");
		this.PYL_Temp4.Items.Add("8.5");
		this.PYL_Temp4.Items.Add("8.4");
		this.PYL_Temp4.Items.Add("8.3");
		this.PYL_Temp4.Items.Add("8.2");
		this.PYL_Temp4.Items.Add("8.1");
		this.PYL_Temp4.Items.Add("8.0");
		this.PYL_Temp4.Items.Add("7.9");
		this.PYL_Temp4.Items.Add("7.8");
		this.PYL_Temp4.Items.Add("7.7");
		this.PYL_Temp4.Items.Add("7.6");
		this.PYL_Temp4.Items.Add("7.5");
		this.PYL_Temp4.Items.Add("7.4");
		this.PYL_Temp4.Items.Add("7.3");
		this.PYL_Temp4.Items.Add("7.2");
		this.PYL_Temp4.Items.Add("7.1");
		this.PYL_Temp4.Items.Add("7.0");
		this.PYL_Temp4.Items.Add("6.9");
		this.PYL_Temp4.Items.Add("6.8");
		this.PYL_Temp4.Items.Add("6.7");
		this.PYL_Temp4.Items.Add("6.6");
		this.PYL_Temp4.Items.Add("6.5");
		this.PYL_Temp4.Items.Add("6.4");
		this.PYL_Temp4.Items.Add("6.3");
		this.PYL_Temp4.Items.Add("6.2");
		this.PYL_Temp4.Items.Add("6.1");
		this.PYL_Temp4.Items.Add("6.0");
		this.PYL_Temp4.Items.Add("5.9");
		this.PYL_Temp4.Items.Add("5.8");
		this.PYL_Temp4.Items.Add("5.7");
		this.PYL_Temp4.Items.Add("5.6");
		this.PYL_Temp4.Items.Add("5.5");
		this.PYL_Temp4.Items.Add("5.4");
		this.PYL_Temp4.Items.Add("5.3");
		this.PYL_Temp4.Items.Add("5.2");
		this.PYL_Temp4.Items.Add("5.1");
		this.PYL_Temp4.Items.Add("5.0");
		this.PYL_Temp4.Items.Add("4.9");
		this.PYL_Temp4.Items.Add("4.8");
		this.PYL_Temp4.Items.Add("4.7");
		this.PYL_Temp4.Items.Add("4.6");
		this.PYL_Temp4.Items.Add("4.5");
		this.PYL_Temp4.Items.Add("4.4");
		this.PYL_Temp4.Items.Add("4.3");
		this.PYL_Temp4.Items.Add("4.2");
		this.PYL_Temp4.Items.Add("4.1");
		this.PYL_Temp4.Items.Add("4.0");
		this.PYL_Temp4.Items.Add("3.9");
		this.PYL_Temp4.Items.Add("3.8");
		this.PYL_Temp4.Items.Add("3.7");
		this.PYL_Temp4.Items.Add("3.6");
		this.PYL_Temp4.Items.Add("3.5");
		this.PYL_Temp4.Items.Add("3.4");
		this.PYL_Temp4.Items.Add("3.3");
		this.PYL_Temp4.Items.Add("3.2");
		this.PYL_Temp4.Items.Add("3.1");
		this.PYL_Temp4.Items.Add("3.0");
		this.PYL_Temp4.Items.Add("2.9");
		this.PYL_Temp4.Items.Add("2.8");
		this.PYL_Temp4.Items.Add("2.7");
		this.PYL_Temp4.Items.Add("2.6");
		this.PYL_Temp4.Items.Add("2.5");
		this.PYL_Temp4.Items.Add("2.4");
		this.PYL_Temp4.Items.Add("2.3");
		this.PYL_Temp4.Items.Add("2.2");
		this.PYL_Temp4.Items.Add("2.1");
		this.PYL_Temp4.Items.Add("2.0");
		this.PYL_Temp4.Items.Add("1.9");
		this.PYL_Temp4.Items.Add("1.8");
		this.PYL_Temp4.Items.Add("1.7");
		this.PYL_Temp4.Items.Add("1.6");
		this.PYL_Temp4.Items.Add("1.5");
		this.PYL_Temp4.Items.Add("1.4");
		this.PYL_Temp4.Items.Add("1.3");
		this.PYL_Temp4.Items.Add("1.2");
		this.PYL_Temp4.Items.Add("1.1");
		this.PYL_Temp4.Items.Add("1.0");
		this.PYL_Temp4.Items.Add("0.9");
		this.PYL_Temp4.Items.Add("0.8");
		this.PYL_Temp4.Items.Add("0.7");
		this.PYL_Temp4.Items.Add("0.6");
		this.PYL_Temp4.Items.Add("0.5");
		this.PYL_Temp4.Items.Add("0.4");
		this.PYL_Temp4.Items.Add("0.3");
		this.PYL_Temp4.Items.Add("0.2");
		this.PYL_Temp4.Items.Add("0.1");
		this.PYL_Temp4.Items.Add("0.0");
		this.PYL_Temp4.Items.Add("-0.1");
		this.PYL_Temp4.Items.Add("-0.2");
		this.PYL_Temp4.Items.Add("-0.3");
		this.PYL_Temp4.Items.Add("-0.4");
		this.PYL_Temp4.Items.Add("-0.5");
		this.PYL_Temp4.Items.Add("-0.6");
		this.PYL_Temp4.Items.Add("-0.7");
		this.PYL_Temp4.Items.Add("-0.8");
		this.PYL_Temp4.Items.Add("-0.9");
		this.PYL_Temp4.Items.Add("-1.0");
		this.PYL_Temp4.Items.Add("-1.1");
		this.PYL_Temp4.Items.Add("-1.2");
		this.PYL_Temp4.Items.Add("-1.3");
		this.PYL_Temp4.Items.Add("-1.4");
		this.PYL_Temp4.Items.Add("-1.5");
		this.PYL_Temp4.Items.Add("-1.6");
		this.PYL_Temp4.Items.Add("-1.7");
		this.PYL_Temp4.Items.Add("-1.8");
		this.PYL_Temp4.Items.Add("-1.9");
		this.PYL_Temp4.Items.Add("-2.0");
		this.PYL_Temp4.Items.Add("-2.1");
		this.PYL_Temp4.Items.Add("-2.2");
		this.PYL_Temp4.Items.Add("-2.3");
		this.PYL_Temp4.Items.Add("-2.4");
		this.PYL_Temp4.Items.Add("-2.5");
		this.PYL_Temp4.Items.Add("-2.6");
		this.PYL_Temp4.Items.Add("-2.7");
		this.PYL_Temp4.Items.Add("-2.8");
		this.PYL_Temp4.Items.Add("-2.9");
		this.PYL_Temp4.Items.Add("-3.0");
		this.PYL_Temp4.Items.Add("-3.1");
		this.PYL_Temp4.Items.Add("-3.2");
		this.PYL_Temp4.Items.Add("-3.3");
		this.PYL_Temp4.Items.Add("-3.4");
		this.PYL_Temp4.Items.Add("-3.5");
		this.PYL_Temp4.Items.Add("-3.6");
		this.PYL_Temp4.Items.Add("-3.7");
		this.PYL_Temp4.Items.Add("-3.8");
		this.PYL_Temp4.Items.Add("-3.9");
		this.PYL_Temp4.Items.Add("-4.0");
		this.PYL_Temp4.Items.Add("-4.1");
		this.PYL_Temp4.Items.Add("-4.2");
		this.PYL_Temp4.Items.Add("-4.3");
		this.PYL_Temp4.Items.Add("-4.4");
		this.PYL_Temp4.Items.Add("-4.5");
		this.PYL_Temp4.Items.Add("-4.6");
		this.PYL_Temp4.Items.Add("-4.7");
		this.PYL_Temp4.Items.Add("-4.8");
		this.PYL_Temp4.Items.Add("-4.9");
		this.PYL_Temp4.Items.Add("-5.0");
		this.PYL_Temp4.Items.Add("-5.1");
		this.PYL_Temp4.Items.Add("-5.2");
		this.PYL_Temp4.Items.Add("-5.3");
		this.PYL_Temp4.Items.Add("-5.4");
		this.PYL_Temp4.Items.Add("-5.5");
		this.PYL_Temp4.Items.Add("-5.6");
		this.PYL_Temp4.Items.Add("-5.7");
		this.PYL_Temp4.Items.Add("-5.8");
		this.PYL_Temp4.Items.Add("-5.9");
		this.PYL_Temp4.Items.Add("-6.0");
		this.PYL_Temp4.Items.Add("-6.1");
		this.PYL_Temp4.Items.Add("-6.2");
		this.PYL_Temp4.Items.Add("-6.3");
		this.PYL_Temp4.Items.Add("-6.4");
		this.PYL_Temp4.Items.Add("-6.5");
		this.PYL_Temp4.Items.Add("-6.6");
		this.PYL_Temp4.Items.Add("-6.7");
		this.PYL_Temp4.Items.Add("-6.8");
		this.PYL_Temp4.Items.Add("-6.9");
		this.PYL_Temp4.Items.Add("-7.0");
		this.PYL_Temp4.Items.Add("-7.1");
		this.PYL_Temp4.Items.Add("-7.2");
		this.PYL_Temp4.Items.Add("-7.3");
		this.PYL_Temp4.Items.Add("-7.4");
		this.PYL_Temp4.Items.Add("-7.5");
		this.PYL_Temp4.Items.Add("-7.6");
		this.PYL_Temp4.Items.Add("-7.7");
		this.PYL_Temp4.Items.Add("-7.8");
		this.PYL_Temp4.Items.Add("-7.9");
		this.PYL_Temp4.Items.Add("-8.0");
		this.PYL_Temp4.Items.Add("-8.1");
		this.PYL_Temp4.Items.Add("-8.2");
		this.PYL_Temp4.Items.Add("-8.3");
		this.PYL_Temp4.Items.Add("-8.4");
		this.PYL_Temp4.Items.Add("-8.5");
		this.PYL_Temp4.Items.Add("-8.6");
		this.PYL_Temp4.Items.Add("-8.7");
		this.PYL_Temp4.Items.Add("-8.8");
		this.PYL_Temp4.Items.Add("-8.9");
		this.PYL_Temp4.Items.Add("-9.0");
		this.PYL_Temp4.Items.Add("-9.1");
		this.PYL_Temp4.Items.Add("-9.2");
		this.PYL_Temp4.Items.Add("-9.3");
		this.PYL_Temp4.Items.Add("-9.4");
		this.PYL_Temp4.Items.Add("-9.5");
		this.PYL_Temp4.Items.Add("-9.6");
		this.PYL_Temp4.Items.Add("-9.7");
		this.PYL_Temp4.Items.Add("-9.8");
		this.PYL_Temp4.Items.Add("-9.9");
		this.PYL_Temp4.Items.Add("-10.0");
		this.PYL_Temp4.Items.Add("-10.1");
		this.PYL_Temp4.Items.Add("-10.2");
		this.PYL_Temp4.Items.Add("-10.3");
		this.PYL_Temp4.Items.Add("-10.4");
		this.PYL_Temp4.Items.Add("-10.5");
		this.PYL_Temp4.Items.Add("-10.6");
		this.PYL_Temp4.Items.Add("-10.7");
		this.PYL_Temp4.Items.Add("-10.8");
		this.PYL_Temp4.Items.Add("-10.9");
		this.PYL_Temp4.Items.Add("-11.0");
		this.PYL_Temp4.Items.Add("-11.1");
		this.PYL_Temp4.Items.Add("-11.2");
		this.PYL_Temp4.Items.Add("-11.3");
		this.PYL_Temp4.Items.Add("-11.4");
		this.PYL_Temp4.Items.Add("-11.5");
		this.PYL_Temp4.Items.Add("-11.6");
		this.PYL_Temp4.Items.Add("-11.7");
		this.PYL_Temp4.Items.Add("-11.8");
		this.PYL_Temp4.Items.Add("-1.9");
		this.PYL_Temp4.Items.Add("-12.0");
		this.PYL_Temp4.Items.Add("-12.1");
		this.PYL_Temp4.Items.Add("-12.2");
		this.PYL_Temp4.Items.Add("-12.3");
		this.PYL_Temp4.Items.Add("-12.4");
		this.PYL_Temp4.Items.Add("-12.5");
		this.PYL_Temp4.Items.Add("-12.6");
		this.PYL_Temp4.Items.Add("-12.7");
		this.PYL_Temp4.Items.Add("-12.8");
		this.PYL_Temp4.Items.Add("-12.9");
		this.PYL_Temp4.Items.Add("-13.0");
		this.PYL_Temp4.Items.Add("-13.1");
		this.PYL_Temp4.Items.Add("-13.2");
		this.PYL_Temp4.Items.Add("-13.3");
		this.PYL_Temp4.Items.Add("-13.4");
		this.PYL_Temp4.Items.Add("-13.5");
		this.PYL_Temp4.Items.Add("-13.6");
		this.PYL_Temp4.Items.Add("-13.7");
		this.PYL_Temp4.Items.Add("-13.8");
		this.PYL_Temp4.Items.Add("-13.9");
		this.PYL_Temp4.Items.Add("-14.0");
		this.PYL_Temp4.Items.Add("-14.1");
		this.PYL_Temp4.Items.Add("-14.2");
		this.PYL_Temp4.Items.Add("-14.3");
		this.PYL_Temp4.Items.Add("-14.4");
		this.PYL_Temp4.Items.Add("-14.5");
		this.PYL_Temp4.Items.Add("-14.6");
		this.PYL_Temp4.Items.Add("-14.7");
		this.PYL_Temp4.Items.Add("-14.8");
		this.PYL_Temp4.Items.Add("-14.9");
		this.PYL_Temp4.Items.Add("-15.0");
		this.PYL_Temp4.Items.Add("-15.1");
		this.PYL_Temp4.Items.Add("-15.2");
		this.PYL_Temp4.Items.Add("-15.3");
		this.PYL_Temp4.Items.Add("-15.4");
		this.PYL_Temp4.Items.Add("-15.5");
		this.PYL_Temp4.Items.Add("-15.6");
		this.PYL_Temp4.Items.Add("-15.7");
		this.PYL_Temp4.Items.Add("-15.8");
		this.PYL_Temp4.Items.Add("-15.9");
		this.PYL_Temp4.Items.Add("-16.0");
		this.PYL_Temp4.Items.Add("-16.1");
		this.PYL_Temp4.Items.Add("-16.2");
		this.PYL_Temp4.Items.Add("-16.3");
		this.PYL_Temp4.Items.Add("-16.4");
		this.PYL_Temp4.Items.Add("-16.5");
		this.PYL_Temp4.Items.Add("-16.6");
		this.PYL_Temp4.Items.Add("-16.7");
		this.PYL_Temp4.Items.Add("-16.8");
		this.PYL_Temp4.Items.Add("-16.9");
		this.PYL_Temp4.Items.Add("-17.0");
		this.PYL_Temp4.Items.Add("-17.1");
		this.PYL_Temp4.Items.Add("-17.2");
		this.PYL_Temp4.Items.Add("-17.3");
		this.PYL_Temp4.Items.Add("-17.4");
		this.PYL_Temp4.Items.Add("-17.5");
		this.PYL_Temp4.Items.Add("-17.6");
		this.PYL_Temp4.Items.Add("-17.7");
		this.PYL_Temp4.Items.Add("-17.8");
		this.PYL_Temp4.Items.Add("-17.9");
		this.PYL_Temp4.Items.Add("-18.0");
		this.PYL_Temp4.Items.Add("-18.1");
		this.PYL_Temp4.Items.Add("-18.2");
		this.PYL_Temp4.Items.Add("-18.3");
		this.PYL_Temp4.Items.Add("-18.4");
		this.PYL_Temp4.Items.Add("-18.5");
		this.PYL_Temp4.Items.Add("-18.6");
		this.PYL_Temp4.Items.Add("-18.7");
		this.PYL_Temp4.Items.Add("-18.8");
		this.PYL_Temp4.Items.Add("-18.9");
		this.PYL_Temp4.Items.Add("-19.0");
		this.PYL_Temp4.Items.Add("-19.1");
		this.PYL_Temp4.Items.Add("-19.2");
		this.PYL_Temp4.Items.Add("-19.3");
		this.PYL_Temp4.Items.Add("-19.4");
		this.PYL_Temp4.Items.Add("-19.5");
		this.PYL_Temp4.Items.Add("-19.6");
		this.PYL_Temp4.Items.Add("-19.7");
		this.PYL_Temp4.Items.Add("-19.8");
		this.PYL_Temp4.Items.Add("-19.9");
		this.PYL_Temp4.Items.Add("-20.0");
		this.PYL_Temp4.Location = new System.Drawing.Point(129, 616);
		this.PYL_Temp4.Name = "PYL_Temp4";
		this.PYL_Temp4.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp4.TabIndex = 84;
		this.PYL_Temp4.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label50.AutoSize = true;
		this.label50.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label50.Location = new System.Drawing.Point(17, 618);
		this.label50.Name = "label50";
		this.label50.Size = new System.Drawing.Size(115, 21);
		this.label50.TabIndex = 83;
		this.label50.Text = "第4路偏移量：";
		this.label51.AutoSize = true;
		this.label51.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label51.Location = new System.Drawing.Point(191, 661);
		this.label51.Name = "label51";
		this.label51.Size = new System.Drawing.Size(26, 22);
		this.label51.TabIndex = 91;
		this.label51.Text = "℃";
		this.SET_PYL5.Location = new System.Drawing.Point(316, 657);
		this.SET_PYL5.Name = "SET_PYL5";
		this.SET_PYL5.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL5.TabIndex = 90;
		this.SET_PYL5.Text = "设置";
		this.SET_PYL5.UseVisualStyleBackColor = true;
		this.SET_PYL5.Click += new System.EventHandler(SET_PYL5_Click);
		this.Read_PYL5.Location = new System.Drawing.Point(236, 657);
		this.Read_PYL5.Name = "Read_PYL5";
		this.Read_PYL5.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL5.TabIndex = 87;
		this.Read_PYL5.Text = "读取";
		this.Read_PYL5.UseVisualStyleBackColor = true;
		this.Read_PYL5.Click += new System.EventHandler(Read_PYL5_Click);
		this.PYL_Temp5.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp5.Items.Add("10.0");
		this.PYL_Temp5.Items.Add("9.9");
		this.PYL_Temp5.Items.Add("9.8");
		this.PYL_Temp5.Items.Add("9.7");
		this.PYL_Temp5.Items.Add("9.6");
		this.PYL_Temp5.Items.Add("9.5");
		this.PYL_Temp5.Items.Add("9.4");
		this.PYL_Temp5.Items.Add("9.3");
		this.PYL_Temp5.Items.Add("9.2");
		this.PYL_Temp5.Items.Add("9.1");
		this.PYL_Temp5.Items.Add("9.0");
		this.PYL_Temp5.Items.Add("8.9");
		this.PYL_Temp5.Items.Add("8.8");
		this.PYL_Temp5.Items.Add("8.7");
		this.PYL_Temp5.Items.Add("8.6");
		this.PYL_Temp5.Items.Add("8.5");
		this.PYL_Temp5.Items.Add("8.4");
		this.PYL_Temp5.Items.Add("8.3");
		this.PYL_Temp5.Items.Add("8.2");
		this.PYL_Temp5.Items.Add("8.1");
		this.PYL_Temp5.Items.Add("8.0");
		this.PYL_Temp5.Items.Add("7.9");
		this.PYL_Temp5.Items.Add("7.8");
		this.PYL_Temp5.Items.Add("7.7");
		this.PYL_Temp5.Items.Add("7.6");
		this.PYL_Temp5.Items.Add("7.5");
		this.PYL_Temp5.Items.Add("7.4");
		this.PYL_Temp5.Items.Add("7.3");
		this.PYL_Temp5.Items.Add("7.2");
		this.PYL_Temp5.Items.Add("7.1");
		this.PYL_Temp5.Items.Add("7.0");
		this.PYL_Temp5.Items.Add("6.9");
		this.PYL_Temp5.Items.Add("6.8");
		this.PYL_Temp5.Items.Add("6.7");
		this.PYL_Temp5.Items.Add("6.6");
		this.PYL_Temp5.Items.Add("6.5");
		this.PYL_Temp5.Items.Add("6.4");
		this.PYL_Temp5.Items.Add("6.3");
		this.PYL_Temp5.Items.Add("6.2");
		this.PYL_Temp5.Items.Add("6.1");
		this.PYL_Temp5.Items.Add("6.0");
		this.PYL_Temp5.Items.Add("5.9");
		this.PYL_Temp5.Items.Add("5.8");
		this.PYL_Temp5.Items.Add("5.7");
		this.PYL_Temp5.Items.Add("5.6");
		this.PYL_Temp5.Items.Add("5.5");
		this.PYL_Temp5.Items.Add("5.4");
		this.PYL_Temp5.Items.Add("5.3");
		this.PYL_Temp5.Items.Add("5.2");
		this.PYL_Temp5.Items.Add("5.1");
		this.PYL_Temp5.Items.Add("5.0");
		this.PYL_Temp5.Items.Add("4.9");
		this.PYL_Temp5.Items.Add("4.8");
		this.PYL_Temp5.Items.Add("4.7");
		this.PYL_Temp5.Items.Add("4.6");
		this.PYL_Temp5.Items.Add("4.5");
		this.PYL_Temp5.Items.Add("4.4");
		this.PYL_Temp5.Items.Add("4.3");
		this.PYL_Temp5.Items.Add("4.2");
		this.PYL_Temp5.Items.Add("4.1");
		this.PYL_Temp5.Items.Add("4.0");
		this.PYL_Temp5.Items.Add("3.9");
		this.PYL_Temp5.Items.Add("3.8");
		this.PYL_Temp5.Items.Add("3.7");
		this.PYL_Temp5.Items.Add("3.6");
		this.PYL_Temp5.Items.Add("3.5");
		this.PYL_Temp5.Items.Add("3.4");
		this.PYL_Temp5.Items.Add("3.3");
		this.PYL_Temp5.Items.Add("3.2");
		this.PYL_Temp5.Items.Add("3.1");
		this.PYL_Temp5.Items.Add("3.0");
		this.PYL_Temp5.Items.Add("2.9");
		this.PYL_Temp5.Items.Add("2.8");
		this.PYL_Temp5.Items.Add("2.7");
		this.PYL_Temp5.Items.Add("2.6");
		this.PYL_Temp5.Items.Add("2.5");
		this.PYL_Temp5.Items.Add("2.4");
		this.PYL_Temp5.Items.Add("2.3");
		this.PYL_Temp5.Items.Add("2.2");
		this.PYL_Temp5.Items.Add("2.1");
		this.PYL_Temp5.Items.Add("2.0");
		this.PYL_Temp5.Items.Add("1.9");
		this.PYL_Temp5.Items.Add("1.8");
		this.PYL_Temp5.Items.Add("1.7");
		this.PYL_Temp5.Items.Add("1.6");
		this.PYL_Temp5.Items.Add("1.5");
		this.PYL_Temp5.Items.Add("1.4");
		this.PYL_Temp5.Items.Add("1.3");
		this.PYL_Temp5.Items.Add("1.2");
		this.PYL_Temp5.Items.Add("1.1");
		this.PYL_Temp5.Items.Add("1.0");
		this.PYL_Temp5.Items.Add("0.9");
		this.PYL_Temp5.Items.Add("0.8");
		this.PYL_Temp5.Items.Add("0.7");
		this.PYL_Temp5.Items.Add("0.6");
		this.PYL_Temp5.Items.Add("0.5");
		this.PYL_Temp5.Items.Add("0.4");
		this.PYL_Temp5.Items.Add("0.3");
		this.PYL_Temp5.Items.Add("0.2");
		this.PYL_Temp5.Items.Add("0.1");
		this.PYL_Temp5.Items.Add("0.0");
		this.PYL_Temp5.Items.Add("-0.1");
		this.PYL_Temp5.Items.Add("-0.2");
		this.PYL_Temp5.Items.Add("-0.3");
		this.PYL_Temp5.Items.Add("-0.4");
		this.PYL_Temp5.Items.Add("-0.5");
		this.PYL_Temp5.Items.Add("-0.6");
		this.PYL_Temp5.Items.Add("-0.7");
		this.PYL_Temp5.Items.Add("-0.8");
		this.PYL_Temp5.Items.Add("-0.9");
		this.PYL_Temp5.Items.Add("-1.0");
		this.PYL_Temp5.Items.Add("-1.1");
		this.PYL_Temp5.Items.Add("-1.2");
		this.PYL_Temp5.Items.Add("-1.3");
		this.PYL_Temp5.Items.Add("-1.4");
		this.PYL_Temp5.Items.Add("-1.5");
		this.PYL_Temp5.Items.Add("-1.6");
		this.PYL_Temp5.Items.Add("-1.7");
		this.PYL_Temp5.Items.Add("-1.8");
		this.PYL_Temp5.Items.Add("-1.9");
		this.PYL_Temp5.Items.Add("-2.0");
		this.PYL_Temp5.Items.Add("-2.1");
		this.PYL_Temp5.Items.Add("-2.2");
		this.PYL_Temp5.Items.Add("-2.3");
		this.PYL_Temp5.Items.Add("-2.4");
		this.PYL_Temp5.Items.Add("-2.5");
		this.PYL_Temp5.Items.Add("-2.6");
		this.PYL_Temp5.Items.Add("-2.7");
		this.PYL_Temp5.Items.Add("-2.8");
		this.PYL_Temp5.Items.Add("-2.9");
		this.PYL_Temp5.Items.Add("-3.0");
		this.PYL_Temp5.Items.Add("-3.1");
		this.PYL_Temp5.Items.Add("-3.2");
		this.PYL_Temp5.Items.Add("-3.3");
		this.PYL_Temp5.Items.Add("-3.4");
		this.PYL_Temp5.Items.Add("-3.5");
		this.PYL_Temp5.Items.Add("-3.6");
		this.PYL_Temp5.Items.Add("-3.7");
		this.PYL_Temp5.Items.Add("-3.8");
		this.PYL_Temp5.Items.Add("-3.9");
		this.PYL_Temp5.Items.Add("-4.0");
		this.PYL_Temp5.Items.Add("-4.1");
		this.PYL_Temp5.Items.Add("-4.2");
		this.PYL_Temp5.Items.Add("-4.3");
		this.PYL_Temp5.Items.Add("-4.4");
		this.PYL_Temp5.Items.Add("-4.5");
		this.PYL_Temp5.Items.Add("-4.6");
		this.PYL_Temp5.Items.Add("-4.7");
		this.PYL_Temp5.Items.Add("-4.8");
		this.PYL_Temp5.Items.Add("-4.9");
		this.PYL_Temp5.Items.Add("-5.0");
		this.PYL_Temp5.Items.Add("-5.1");
		this.PYL_Temp5.Items.Add("-5.2");
		this.PYL_Temp5.Items.Add("-5.3");
		this.PYL_Temp5.Items.Add("-5.4");
		this.PYL_Temp5.Items.Add("-5.5");
		this.PYL_Temp5.Items.Add("-5.6");
		this.PYL_Temp5.Items.Add("-5.7");
		this.PYL_Temp5.Items.Add("-5.8");
		this.PYL_Temp5.Items.Add("-5.9");
		this.PYL_Temp5.Items.Add("-6.0");
		this.PYL_Temp5.Items.Add("-6.1");
		this.PYL_Temp5.Items.Add("-6.2");
		this.PYL_Temp5.Items.Add("-6.3");
		this.PYL_Temp5.Items.Add("-6.4");
		this.PYL_Temp5.Items.Add("-6.5");
		this.PYL_Temp5.Items.Add("-6.6");
		this.PYL_Temp5.Items.Add("-6.7");
		this.PYL_Temp5.Items.Add("-6.8");
		this.PYL_Temp5.Items.Add("-6.9");
		this.PYL_Temp5.Items.Add("-7.0");
		this.PYL_Temp5.Items.Add("-7.1");
		this.PYL_Temp5.Items.Add("-7.2");
		this.PYL_Temp5.Items.Add("-7.3");
		this.PYL_Temp5.Items.Add("-7.4");
		this.PYL_Temp5.Items.Add("-7.5");
		this.PYL_Temp5.Items.Add("-7.6");
		this.PYL_Temp5.Items.Add("-7.7");
		this.PYL_Temp5.Items.Add("-7.8");
		this.PYL_Temp5.Items.Add("-7.9");
		this.PYL_Temp5.Items.Add("-8.0");
		this.PYL_Temp5.Items.Add("-8.1");
		this.PYL_Temp5.Items.Add("-8.2");
		this.PYL_Temp5.Items.Add("-8.3");
		this.PYL_Temp5.Items.Add("-8.4");
		this.PYL_Temp5.Items.Add("-8.5");
		this.PYL_Temp5.Items.Add("-8.6");
		this.PYL_Temp5.Items.Add("-8.7");
		this.PYL_Temp5.Items.Add("-8.8");
		this.PYL_Temp5.Items.Add("-8.9");
		this.PYL_Temp5.Items.Add("-9.0");
		this.PYL_Temp5.Items.Add("-9.1");
		this.PYL_Temp5.Items.Add("-9.2");
		this.PYL_Temp5.Items.Add("-9.3");
		this.PYL_Temp5.Items.Add("-9.4");
		this.PYL_Temp5.Items.Add("-9.5");
		this.PYL_Temp5.Items.Add("-9.6");
		this.PYL_Temp5.Items.Add("-9.7");
		this.PYL_Temp5.Items.Add("-9.8");
		this.PYL_Temp5.Items.Add("-9.9");
		this.PYL_Temp5.Items.Add("-10.0");
		this.PYL_Temp5.Items.Add("-10.1");
		this.PYL_Temp5.Items.Add("-10.2");
		this.PYL_Temp5.Items.Add("-10.3");
		this.PYL_Temp5.Items.Add("-10.4");
		this.PYL_Temp5.Items.Add("-10.5");
		this.PYL_Temp5.Items.Add("-10.6");
		this.PYL_Temp5.Items.Add("-10.7");
		this.PYL_Temp5.Items.Add("-10.8");
		this.PYL_Temp5.Items.Add("-10.9");
		this.PYL_Temp5.Items.Add("-11.0");
		this.PYL_Temp5.Items.Add("-11.1");
		this.PYL_Temp5.Items.Add("-11.2");
		this.PYL_Temp5.Items.Add("-11.3");
		this.PYL_Temp5.Items.Add("-11.4");
		this.PYL_Temp5.Items.Add("-11.5");
		this.PYL_Temp5.Items.Add("-11.6");
		this.PYL_Temp5.Items.Add("-11.7");
		this.PYL_Temp5.Items.Add("-11.8");
		this.PYL_Temp5.Items.Add("-1.9");
		this.PYL_Temp5.Items.Add("-12.0");
		this.PYL_Temp5.Items.Add("-12.1");
		this.PYL_Temp5.Items.Add("-12.2");
		this.PYL_Temp5.Items.Add("-12.3");
		this.PYL_Temp5.Items.Add("-12.4");
		this.PYL_Temp5.Items.Add("-12.5");
		this.PYL_Temp5.Items.Add("-12.6");
		this.PYL_Temp5.Items.Add("-12.7");
		this.PYL_Temp5.Items.Add("-12.8");
		this.PYL_Temp5.Items.Add("-12.9");
		this.PYL_Temp5.Items.Add("-13.0");
		this.PYL_Temp5.Items.Add("-13.1");
		this.PYL_Temp5.Items.Add("-13.2");
		this.PYL_Temp5.Items.Add("-13.3");
		this.PYL_Temp5.Items.Add("-13.4");
		this.PYL_Temp5.Items.Add("-13.5");
		this.PYL_Temp5.Items.Add("-13.6");
		this.PYL_Temp5.Items.Add("-13.7");
		this.PYL_Temp5.Items.Add("-13.8");
		this.PYL_Temp5.Items.Add("-13.9");
		this.PYL_Temp5.Items.Add("-14.0");
		this.PYL_Temp5.Items.Add("-14.1");
		this.PYL_Temp5.Items.Add("-14.2");
		this.PYL_Temp5.Items.Add("-14.3");
		this.PYL_Temp5.Items.Add("-14.4");
		this.PYL_Temp5.Items.Add("-14.5");
		this.PYL_Temp5.Items.Add("-14.6");
		this.PYL_Temp5.Items.Add("-14.7");
		this.PYL_Temp5.Items.Add("-14.8");
		this.PYL_Temp5.Items.Add("-14.9");
		this.PYL_Temp5.Items.Add("-15.0");
		this.PYL_Temp5.Items.Add("-15.1");
		this.PYL_Temp5.Items.Add("-15.2");
		this.PYL_Temp5.Items.Add("-15.3");
		this.PYL_Temp5.Items.Add("-15.4");
		this.PYL_Temp5.Items.Add("-15.5");
		this.PYL_Temp5.Items.Add("-15.6");
		this.PYL_Temp5.Items.Add("-15.7");
		this.PYL_Temp5.Items.Add("-15.8");
		this.PYL_Temp5.Items.Add("-15.9");
		this.PYL_Temp5.Items.Add("-16.0");
		this.PYL_Temp5.Items.Add("-16.1");
		this.PYL_Temp5.Items.Add("-16.2");
		this.PYL_Temp5.Items.Add("-16.3");
		this.PYL_Temp5.Items.Add("-16.4");
		this.PYL_Temp5.Items.Add("-16.5");
		this.PYL_Temp5.Items.Add("-16.6");
		this.PYL_Temp5.Items.Add("-16.7");
		this.PYL_Temp5.Items.Add("-16.8");
		this.PYL_Temp5.Items.Add("-16.9");
		this.PYL_Temp5.Items.Add("-17.0");
		this.PYL_Temp5.Items.Add("-17.1");
		this.PYL_Temp5.Items.Add("-17.2");
		this.PYL_Temp5.Items.Add("-17.3");
		this.PYL_Temp5.Items.Add("-17.4");
		this.PYL_Temp5.Items.Add("-17.5");
		this.PYL_Temp5.Items.Add("-17.6");
		this.PYL_Temp5.Items.Add("-17.7");
		this.PYL_Temp5.Items.Add("-17.8");
		this.PYL_Temp5.Items.Add("-17.9");
		this.PYL_Temp5.Items.Add("-18.0");
		this.PYL_Temp5.Items.Add("-18.1");
		this.PYL_Temp5.Items.Add("-18.2");
		this.PYL_Temp5.Items.Add("-18.3");
		this.PYL_Temp5.Items.Add("-18.4");
		this.PYL_Temp5.Items.Add("-18.5");
		this.PYL_Temp5.Items.Add("-18.6");
		this.PYL_Temp5.Items.Add("-18.7");
		this.PYL_Temp5.Items.Add("-18.8");
		this.PYL_Temp5.Items.Add("-18.9");
		this.PYL_Temp5.Items.Add("-19.0");
		this.PYL_Temp5.Items.Add("-19.1");
		this.PYL_Temp5.Items.Add("-19.2");
		this.PYL_Temp5.Items.Add("-19.3");
		this.PYL_Temp5.Items.Add("-19.4");
		this.PYL_Temp5.Items.Add("-19.5");
		this.PYL_Temp5.Items.Add("-19.6");
		this.PYL_Temp5.Items.Add("-19.7");
		this.PYL_Temp5.Items.Add("-19.8");
		this.PYL_Temp5.Items.Add("-19.9");
		this.PYL_Temp5.Items.Add("-20.0");
		this.PYL_Temp5.Location = new System.Drawing.Point(129, 657);
		this.PYL_Temp5.Name = "PYL_Temp5";
		this.PYL_Temp5.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp5.TabIndex = 89;
		this.PYL_Temp5.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label52.AutoSize = true;
		this.label52.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label52.Location = new System.Drawing.Point(17, 659);
		this.label52.Name = "label52";
		this.label52.Size = new System.Drawing.Size(115, 21);
		this.label52.TabIndex = 88;
		this.label52.Text = "第5路偏移量：";
		this.label53.AutoSize = true;
		this.label53.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label53.Location = new System.Drawing.Point(191, 702);
		this.label53.Name = "label53";
		this.label53.Size = new System.Drawing.Size(26, 22);
		this.label53.TabIndex = 96;
		this.label53.Text = "℃";
		this.SET_PYL6.Location = new System.Drawing.Point(316, 698);
		this.SET_PYL6.Name = "SET_PYL6";
		this.SET_PYL6.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL6.TabIndex = 95;
		this.SET_PYL6.Text = "设置";
		this.SET_PYL6.UseVisualStyleBackColor = true;
		this.SET_PYL6.Click += new System.EventHandler(SET_PYL6_Click);
		this.Read_PYL6.Location = new System.Drawing.Point(236, 698);
		this.Read_PYL6.Name = "Read_PYL6";
		this.Read_PYL6.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL6.TabIndex = 92;
		this.Read_PYL6.Text = "读取";
		this.Read_PYL6.UseVisualStyleBackColor = true;
		this.Read_PYL6.Click += new System.EventHandler(Read_PYL6_Click);
		this.PYL_Temp6.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp6.Items.Add("10.0");
		this.PYL_Temp6.Items.Add("9.9");
		this.PYL_Temp6.Items.Add("9.8");
		this.PYL_Temp6.Items.Add("9.7");
		this.PYL_Temp6.Items.Add("9.6");
		this.PYL_Temp6.Items.Add("9.5");
		this.PYL_Temp6.Items.Add("9.4");
		this.PYL_Temp6.Items.Add("9.3");
		this.PYL_Temp6.Items.Add("9.2");
		this.PYL_Temp6.Items.Add("9.1");
		this.PYL_Temp6.Items.Add("9.0");
		this.PYL_Temp6.Items.Add("8.9");
		this.PYL_Temp6.Items.Add("8.8");
		this.PYL_Temp6.Items.Add("8.7");
		this.PYL_Temp6.Items.Add("8.6");
		this.PYL_Temp6.Items.Add("8.5");
		this.PYL_Temp6.Items.Add("8.4");
		this.PYL_Temp6.Items.Add("8.3");
		this.PYL_Temp6.Items.Add("8.2");
		this.PYL_Temp6.Items.Add("8.1");
		this.PYL_Temp6.Items.Add("8.0");
		this.PYL_Temp6.Items.Add("7.9");
		this.PYL_Temp6.Items.Add("7.8");
		this.PYL_Temp6.Items.Add("7.7");
		this.PYL_Temp6.Items.Add("7.6");
		this.PYL_Temp6.Items.Add("7.5");
		this.PYL_Temp6.Items.Add("7.4");
		this.PYL_Temp6.Items.Add("7.3");
		this.PYL_Temp6.Items.Add("7.2");
		this.PYL_Temp6.Items.Add("7.1");
		this.PYL_Temp6.Items.Add("7.0");
		this.PYL_Temp6.Items.Add("6.9");
		this.PYL_Temp6.Items.Add("6.8");
		this.PYL_Temp6.Items.Add("6.7");
		this.PYL_Temp6.Items.Add("6.6");
		this.PYL_Temp6.Items.Add("6.5");
		this.PYL_Temp6.Items.Add("6.4");
		this.PYL_Temp6.Items.Add("6.3");
		this.PYL_Temp6.Items.Add("6.2");
		this.PYL_Temp6.Items.Add("6.1");
		this.PYL_Temp6.Items.Add("6.0");
		this.PYL_Temp6.Items.Add("5.9");
		this.PYL_Temp6.Items.Add("5.8");
		this.PYL_Temp6.Items.Add("5.7");
		this.PYL_Temp6.Items.Add("5.6");
		this.PYL_Temp6.Items.Add("5.5");
		this.PYL_Temp6.Items.Add("5.4");
		this.PYL_Temp6.Items.Add("5.3");
		this.PYL_Temp6.Items.Add("5.2");
		this.PYL_Temp6.Items.Add("5.1");
		this.PYL_Temp6.Items.Add("5.0");
		this.PYL_Temp6.Items.Add("4.9");
		this.PYL_Temp6.Items.Add("4.8");
		this.PYL_Temp6.Items.Add("4.7");
		this.PYL_Temp6.Items.Add("4.6");
		this.PYL_Temp6.Items.Add("4.5");
		this.PYL_Temp6.Items.Add("4.4");
		this.PYL_Temp6.Items.Add("4.3");
		this.PYL_Temp6.Items.Add("4.2");
		this.PYL_Temp6.Items.Add("4.1");
		this.PYL_Temp6.Items.Add("4.0");
		this.PYL_Temp6.Items.Add("3.9");
		this.PYL_Temp6.Items.Add("3.8");
		this.PYL_Temp6.Items.Add("3.7");
		this.PYL_Temp6.Items.Add("3.6");
		this.PYL_Temp6.Items.Add("3.5");
		this.PYL_Temp6.Items.Add("3.4");
		this.PYL_Temp6.Items.Add("3.3");
		this.PYL_Temp6.Items.Add("3.2");
		this.PYL_Temp6.Items.Add("3.1");
		this.PYL_Temp6.Items.Add("3.0");
		this.PYL_Temp6.Items.Add("2.9");
		this.PYL_Temp6.Items.Add("2.8");
		this.PYL_Temp6.Items.Add("2.7");
		this.PYL_Temp6.Items.Add("2.6");
		this.PYL_Temp6.Items.Add("2.5");
		this.PYL_Temp6.Items.Add("2.4");
		this.PYL_Temp6.Items.Add("2.3");
		this.PYL_Temp6.Items.Add("2.2");
		this.PYL_Temp6.Items.Add("2.1");
		this.PYL_Temp6.Items.Add("2.0");
		this.PYL_Temp6.Items.Add("1.9");
		this.PYL_Temp6.Items.Add("1.8");
		this.PYL_Temp6.Items.Add("1.7");
		this.PYL_Temp6.Items.Add("1.6");
		this.PYL_Temp6.Items.Add("1.5");
		this.PYL_Temp6.Items.Add("1.4");
		this.PYL_Temp6.Items.Add("1.3");
		this.PYL_Temp6.Items.Add("1.2");
		this.PYL_Temp6.Items.Add("1.1");
		this.PYL_Temp6.Items.Add("1.0");
		this.PYL_Temp6.Items.Add("0.9");
		this.PYL_Temp6.Items.Add("0.8");
		this.PYL_Temp6.Items.Add("0.7");
		this.PYL_Temp6.Items.Add("0.6");
		this.PYL_Temp6.Items.Add("0.5");
		this.PYL_Temp6.Items.Add("0.4");
		this.PYL_Temp6.Items.Add("0.3");
		this.PYL_Temp6.Items.Add("0.2");
		this.PYL_Temp6.Items.Add("0.1");
		this.PYL_Temp6.Items.Add("0.0");
		this.PYL_Temp6.Items.Add("-0.1");
		this.PYL_Temp6.Items.Add("-0.2");
		this.PYL_Temp6.Items.Add("-0.3");
		this.PYL_Temp6.Items.Add("-0.4");
		this.PYL_Temp6.Items.Add("-0.5");
		this.PYL_Temp6.Items.Add("-0.6");
		this.PYL_Temp6.Items.Add("-0.7");
		this.PYL_Temp6.Items.Add("-0.8");
		this.PYL_Temp6.Items.Add("-0.9");
		this.PYL_Temp6.Items.Add("-1.0");
		this.PYL_Temp6.Items.Add("-1.1");
		this.PYL_Temp6.Items.Add("-1.2");
		this.PYL_Temp6.Items.Add("-1.3");
		this.PYL_Temp6.Items.Add("-1.4");
		this.PYL_Temp6.Items.Add("-1.5");
		this.PYL_Temp6.Items.Add("-1.6");
		this.PYL_Temp6.Items.Add("-1.7");
		this.PYL_Temp6.Items.Add("-1.8");
		this.PYL_Temp6.Items.Add("-1.9");
		this.PYL_Temp6.Items.Add("-2.0");
		this.PYL_Temp6.Items.Add("-2.1");
		this.PYL_Temp6.Items.Add("-2.2");
		this.PYL_Temp6.Items.Add("-2.3");
		this.PYL_Temp6.Items.Add("-2.4");
		this.PYL_Temp6.Items.Add("-2.5");
		this.PYL_Temp6.Items.Add("-2.6");
		this.PYL_Temp6.Items.Add("-2.7");
		this.PYL_Temp6.Items.Add("-2.8");
		this.PYL_Temp6.Items.Add("-2.9");
		this.PYL_Temp6.Items.Add("-3.0");
		this.PYL_Temp6.Items.Add("-3.1");
		this.PYL_Temp6.Items.Add("-3.2");
		this.PYL_Temp6.Items.Add("-3.3");
		this.PYL_Temp6.Items.Add("-3.4");
		this.PYL_Temp6.Items.Add("-3.5");
		this.PYL_Temp6.Items.Add("-3.6");
		this.PYL_Temp6.Items.Add("-3.7");
		this.PYL_Temp6.Items.Add("-3.8");
		this.PYL_Temp6.Items.Add("-3.9");
		this.PYL_Temp6.Items.Add("-4.0");
		this.PYL_Temp6.Items.Add("-4.1");
		this.PYL_Temp6.Items.Add("-4.2");
		this.PYL_Temp6.Items.Add("-4.3");
		this.PYL_Temp6.Items.Add("-4.4");
		this.PYL_Temp6.Items.Add("-4.5");
		this.PYL_Temp6.Items.Add("-4.6");
		this.PYL_Temp6.Items.Add("-4.7");
		this.PYL_Temp6.Items.Add("-4.8");
		this.PYL_Temp6.Items.Add("-4.9");
		this.PYL_Temp6.Items.Add("-5.0");
		this.PYL_Temp6.Items.Add("-5.1");
		this.PYL_Temp6.Items.Add("-5.2");
		this.PYL_Temp6.Items.Add("-5.3");
		this.PYL_Temp6.Items.Add("-5.4");
		this.PYL_Temp6.Items.Add("-5.5");
		this.PYL_Temp6.Items.Add("-5.6");
		this.PYL_Temp6.Items.Add("-5.7");
		this.PYL_Temp6.Items.Add("-5.8");
		this.PYL_Temp6.Items.Add("-5.9");
		this.PYL_Temp6.Items.Add("-6.0");
		this.PYL_Temp6.Items.Add("-6.1");
		this.PYL_Temp6.Items.Add("-6.2");
		this.PYL_Temp6.Items.Add("-6.3");
		this.PYL_Temp6.Items.Add("-6.4");
		this.PYL_Temp6.Items.Add("-6.5");
		this.PYL_Temp6.Items.Add("-6.6");
		this.PYL_Temp6.Items.Add("-6.7");
		this.PYL_Temp6.Items.Add("-6.8");
		this.PYL_Temp6.Items.Add("-6.9");
		this.PYL_Temp6.Items.Add("-7.0");
		this.PYL_Temp6.Items.Add("-7.1");
		this.PYL_Temp6.Items.Add("-7.2");
		this.PYL_Temp6.Items.Add("-7.3");
		this.PYL_Temp6.Items.Add("-7.4");
		this.PYL_Temp6.Items.Add("-7.5");
		this.PYL_Temp6.Items.Add("-7.6");
		this.PYL_Temp6.Items.Add("-7.7");
		this.PYL_Temp6.Items.Add("-7.8");
		this.PYL_Temp6.Items.Add("-7.9");
		this.PYL_Temp6.Items.Add("-8.0");
		this.PYL_Temp6.Items.Add("-8.1");
		this.PYL_Temp6.Items.Add("-8.2");
		this.PYL_Temp6.Items.Add("-8.3");
		this.PYL_Temp6.Items.Add("-8.4");
		this.PYL_Temp6.Items.Add("-8.5");
		this.PYL_Temp6.Items.Add("-8.6");
		this.PYL_Temp6.Items.Add("-8.7");
		this.PYL_Temp6.Items.Add("-8.8");
		this.PYL_Temp6.Items.Add("-8.9");
		this.PYL_Temp6.Items.Add("-9.0");
		this.PYL_Temp6.Items.Add("-9.1");
		this.PYL_Temp6.Items.Add("-9.2");
		this.PYL_Temp6.Items.Add("-9.3");
		this.PYL_Temp6.Items.Add("-9.4");
		this.PYL_Temp6.Items.Add("-9.5");
		this.PYL_Temp6.Items.Add("-9.6");
		this.PYL_Temp6.Items.Add("-9.7");
		this.PYL_Temp6.Items.Add("-9.8");
		this.PYL_Temp6.Items.Add("-9.9");
		this.PYL_Temp6.Items.Add("-10.0");
		this.PYL_Temp6.Items.Add("-10.1");
		this.PYL_Temp6.Items.Add("-10.2");
		this.PYL_Temp6.Items.Add("-10.3");
		this.PYL_Temp6.Items.Add("-10.4");
		this.PYL_Temp6.Items.Add("-10.5");
		this.PYL_Temp6.Items.Add("-10.6");
		this.PYL_Temp6.Items.Add("-10.7");
		this.PYL_Temp6.Items.Add("-10.8");
		this.PYL_Temp6.Items.Add("-10.9");
		this.PYL_Temp6.Items.Add("-11.0");
		this.PYL_Temp6.Items.Add("-11.1");
		this.PYL_Temp6.Items.Add("-11.2");
		this.PYL_Temp6.Items.Add("-11.3");
		this.PYL_Temp6.Items.Add("-11.4");
		this.PYL_Temp6.Items.Add("-11.5");
		this.PYL_Temp6.Items.Add("-11.6");
		this.PYL_Temp6.Items.Add("-11.7");
		this.PYL_Temp6.Items.Add("-11.8");
		this.PYL_Temp6.Items.Add("-1.9");
		this.PYL_Temp6.Items.Add("-12.0");
		this.PYL_Temp6.Items.Add("-12.1");
		this.PYL_Temp6.Items.Add("-12.2");
		this.PYL_Temp6.Items.Add("-12.3");
		this.PYL_Temp6.Items.Add("-12.4");
		this.PYL_Temp6.Items.Add("-12.5");
		this.PYL_Temp6.Items.Add("-12.6");
		this.PYL_Temp6.Items.Add("-12.7");
		this.PYL_Temp6.Items.Add("-12.8");
		this.PYL_Temp6.Items.Add("-12.9");
		this.PYL_Temp6.Items.Add("-13.0");
		this.PYL_Temp6.Items.Add("-13.1");
		this.PYL_Temp6.Items.Add("-13.2");
		this.PYL_Temp6.Items.Add("-13.3");
		this.PYL_Temp6.Items.Add("-13.4");
		this.PYL_Temp6.Items.Add("-13.5");
		this.PYL_Temp6.Items.Add("-13.6");
		this.PYL_Temp6.Items.Add("-13.7");
		this.PYL_Temp6.Items.Add("-13.8");
		this.PYL_Temp6.Items.Add("-13.9");
		this.PYL_Temp6.Items.Add("-14.0");
		this.PYL_Temp6.Items.Add("-14.1");
		this.PYL_Temp6.Items.Add("-14.2");
		this.PYL_Temp6.Items.Add("-14.3");
		this.PYL_Temp6.Items.Add("-14.4");
		this.PYL_Temp6.Items.Add("-14.5");
		this.PYL_Temp6.Items.Add("-14.6");
		this.PYL_Temp6.Items.Add("-14.7");
		this.PYL_Temp6.Items.Add("-14.8");
		this.PYL_Temp6.Items.Add("-14.9");
		this.PYL_Temp6.Items.Add("-15.0");
		this.PYL_Temp6.Items.Add("-15.1");
		this.PYL_Temp6.Items.Add("-15.2");
		this.PYL_Temp6.Items.Add("-15.3");
		this.PYL_Temp6.Items.Add("-15.4");
		this.PYL_Temp6.Items.Add("-15.5");
		this.PYL_Temp6.Items.Add("-15.6");
		this.PYL_Temp6.Items.Add("-15.7");
		this.PYL_Temp6.Items.Add("-15.8");
		this.PYL_Temp6.Items.Add("-15.9");
		this.PYL_Temp6.Items.Add("-16.0");
		this.PYL_Temp6.Items.Add("-16.1");
		this.PYL_Temp6.Items.Add("-16.2");
		this.PYL_Temp6.Items.Add("-16.3");
		this.PYL_Temp6.Items.Add("-16.4");
		this.PYL_Temp6.Items.Add("-16.5");
		this.PYL_Temp6.Items.Add("-16.6");
		this.PYL_Temp6.Items.Add("-16.7");
		this.PYL_Temp6.Items.Add("-16.8");
		this.PYL_Temp6.Items.Add("-16.9");
		this.PYL_Temp6.Items.Add("-17.0");
		this.PYL_Temp6.Items.Add("-17.1");
		this.PYL_Temp6.Items.Add("-17.2");
		this.PYL_Temp6.Items.Add("-17.3");
		this.PYL_Temp6.Items.Add("-17.4");
		this.PYL_Temp6.Items.Add("-17.5");
		this.PYL_Temp6.Items.Add("-17.6");
		this.PYL_Temp6.Items.Add("-17.7");
		this.PYL_Temp6.Items.Add("-17.8");
		this.PYL_Temp6.Items.Add("-17.9");
		this.PYL_Temp6.Items.Add("-18.0");
		this.PYL_Temp6.Items.Add("-18.1");
		this.PYL_Temp6.Items.Add("-18.2");
		this.PYL_Temp6.Items.Add("-18.3");
		this.PYL_Temp6.Items.Add("-18.4");
		this.PYL_Temp6.Items.Add("-18.5");
		this.PYL_Temp6.Items.Add("-18.6");
		this.PYL_Temp6.Items.Add("-18.7");
		this.PYL_Temp6.Items.Add("-18.8");
		this.PYL_Temp6.Items.Add("-18.9");
		this.PYL_Temp6.Items.Add("-19.0");
		this.PYL_Temp6.Items.Add("-19.1");
		this.PYL_Temp6.Items.Add("-19.2");
		this.PYL_Temp6.Items.Add("-19.3");
		this.PYL_Temp6.Items.Add("-19.4");
		this.PYL_Temp6.Items.Add("-19.5");
		this.PYL_Temp6.Items.Add("-19.6");
		this.PYL_Temp6.Items.Add("-19.7");
		this.PYL_Temp6.Items.Add("-19.8");
		this.PYL_Temp6.Items.Add("-19.9");
		this.PYL_Temp6.Items.Add("-20.0");
		this.PYL_Temp6.Location = new System.Drawing.Point(129, 698);
		this.PYL_Temp6.Name = "PYL_Temp6";
		this.PYL_Temp6.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp6.TabIndex = 94;
		this.PYL_Temp6.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label54.AutoSize = true;
		this.label54.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label54.Location = new System.Drawing.Point(17, 700);
		this.label54.Name = "label54";
		this.label54.Size = new System.Drawing.Size(115, 21);
		this.label54.TabIndex = 93;
		this.label54.Text = "第6路偏移量：";
		this.label55.AutoSize = true;
		this.label55.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label55.Location = new System.Drawing.Point(191, 741);
		this.label55.Name = "label55";
		this.label55.Size = new System.Drawing.Size(26, 22);
		this.label55.TabIndex = 101;
		this.label55.Text = "℃";
		this.SET_PYL7.Location = new System.Drawing.Point(316, 737);
		this.SET_PYL7.Name = "SET_PYL7";
		this.SET_PYL7.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL7.TabIndex = 100;
		this.SET_PYL7.Text = "设置";
		this.SET_PYL7.UseVisualStyleBackColor = true;
		this.SET_PYL7.Click += new System.EventHandler(SET_PYL7_Click);
		this.Read_PYL7.Location = new System.Drawing.Point(236, 737);
		this.Read_PYL7.Name = "Read_PYL7";
		this.Read_PYL7.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL7.TabIndex = 97;
		this.Read_PYL7.Text = "读取";
		this.Read_PYL7.UseVisualStyleBackColor = true;
		this.Read_PYL7.Click += new System.EventHandler(Read_PYL7_Click);
		this.PYL_Temp7.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp7.Items.Add("10.0");
		this.PYL_Temp7.Items.Add("9.9");
		this.PYL_Temp7.Items.Add("9.8");
		this.PYL_Temp7.Items.Add("9.7");
		this.PYL_Temp7.Items.Add("9.6");
		this.PYL_Temp7.Items.Add("9.5");
		this.PYL_Temp7.Items.Add("9.4");
		this.PYL_Temp7.Items.Add("9.3");
		this.PYL_Temp7.Items.Add("9.2");
		this.PYL_Temp7.Items.Add("9.1");
		this.PYL_Temp7.Items.Add("9.0");
		this.PYL_Temp7.Items.Add("8.9");
		this.PYL_Temp7.Items.Add("8.8");
		this.PYL_Temp7.Items.Add("8.7");
		this.PYL_Temp7.Items.Add("8.6");
		this.PYL_Temp7.Items.Add("8.5");
		this.PYL_Temp7.Items.Add("8.4");
		this.PYL_Temp7.Items.Add("8.3");
		this.PYL_Temp7.Items.Add("8.2");
		this.PYL_Temp7.Items.Add("8.1");
		this.PYL_Temp7.Items.Add("8.0");
		this.PYL_Temp7.Items.Add("7.9");
		this.PYL_Temp7.Items.Add("7.8");
		this.PYL_Temp7.Items.Add("7.7");
		this.PYL_Temp7.Items.Add("7.6");
		this.PYL_Temp7.Items.Add("7.5");
		this.PYL_Temp7.Items.Add("7.4");
		this.PYL_Temp7.Items.Add("7.3");
		this.PYL_Temp7.Items.Add("7.2");
		this.PYL_Temp7.Items.Add("7.1");
		this.PYL_Temp7.Items.Add("7.0");
		this.PYL_Temp7.Items.Add("6.9");
		this.PYL_Temp7.Items.Add("6.8");
		this.PYL_Temp7.Items.Add("6.7");
		this.PYL_Temp7.Items.Add("6.6");
		this.PYL_Temp7.Items.Add("6.5");
		this.PYL_Temp7.Items.Add("6.4");
		this.PYL_Temp7.Items.Add("6.3");
		this.PYL_Temp7.Items.Add("6.2");
		this.PYL_Temp7.Items.Add("6.1");
		this.PYL_Temp7.Items.Add("6.0");
		this.PYL_Temp7.Items.Add("5.9");
		this.PYL_Temp7.Items.Add("5.8");
		this.PYL_Temp7.Items.Add("5.7");
		this.PYL_Temp7.Items.Add("5.6");
		this.PYL_Temp7.Items.Add("5.5");
		this.PYL_Temp7.Items.Add("5.4");
		this.PYL_Temp7.Items.Add("5.3");
		this.PYL_Temp7.Items.Add("5.2");
		this.PYL_Temp7.Items.Add("5.1");
		this.PYL_Temp7.Items.Add("5.0");
		this.PYL_Temp7.Items.Add("4.9");
		this.PYL_Temp7.Items.Add("4.8");
		this.PYL_Temp7.Items.Add("4.7");
		this.PYL_Temp7.Items.Add("4.6");
		this.PYL_Temp7.Items.Add("4.5");
		this.PYL_Temp7.Items.Add("4.4");
		this.PYL_Temp7.Items.Add("4.3");
		this.PYL_Temp7.Items.Add("4.2");
		this.PYL_Temp7.Items.Add("4.1");
		this.PYL_Temp7.Items.Add("4.0");
		this.PYL_Temp7.Items.Add("3.9");
		this.PYL_Temp7.Items.Add("3.8");
		this.PYL_Temp7.Items.Add("3.7");
		this.PYL_Temp7.Items.Add("3.6");
		this.PYL_Temp7.Items.Add("3.5");
		this.PYL_Temp7.Items.Add("3.4");
		this.PYL_Temp7.Items.Add("3.3");
		this.PYL_Temp7.Items.Add("3.2");
		this.PYL_Temp7.Items.Add("3.1");
		this.PYL_Temp7.Items.Add("3.0");
		this.PYL_Temp7.Items.Add("2.9");
		this.PYL_Temp7.Items.Add("2.8");
		this.PYL_Temp7.Items.Add("2.7");
		this.PYL_Temp7.Items.Add("2.6");
		this.PYL_Temp7.Items.Add("2.5");
		this.PYL_Temp7.Items.Add("2.4");
		this.PYL_Temp7.Items.Add("2.3");
		this.PYL_Temp7.Items.Add("2.2");
		this.PYL_Temp7.Items.Add("2.1");
		this.PYL_Temp7.Items.Add("2.0");
		this.PYL_Temp7.Items.Add("1.9");
		this.PYL_Temp7.Items.Add("1.8");
		this.PYL_Temp7.Items.Add("1.7");
		this.PYL_Temp7.Items.Add("1.6");
		this.PYL_Temp7.Items.Add("1.5");
		this.PYL_Temp7.Items.Add("1.4");
		this.PYL_Temp7.Items.Add("1.3");
		this.PYL_Temp7.Items.Add("1.2");
		this.PYL_Temp7.Items.Add("1.1");
		this.PYL_Temp7.Items.Add("1.0");
		this.PYL_Temp7.Items.Add("0.9");
		this.PYL_Temp7.Items.Add("0.8");
		this.PYL_Temp7.Items.Add("0.7");
		this.PYL_Temp7.Items.Add("0.6");
		this.PYL_Temp7.Items.Add("0.5");
		this.PYL_Temp7.Items.Add("0.4");
		this.PYL_Temp7.Items.Add("0.3");
		this.PYL_Temp7.Items.Add("0.2");
		this.PYL_Temp7.Items.Add("0.1");
		this.PYL_Temp7.Items.Add("0.0");
		this.PYL_Temp7.Items.Add("-0.1");
		this.PYL_Temp7.Items.Add("-0.2");
		this.PYL_Temp7.Items.Add("-0.3");
		this.PYL_Temp7.Items.Add("-0.4");
		this.PYL_Temp7.Items.Add("-0.5");
		this.PYL_Temp7.Items.Add("-0.6");
		this.PYL_Temp7.Items.Add("-0.7");
		this.PYL_Temp7.Items.Add("-0.8");
		this.PYL_Temp7.Items.Add("-0.9");
		this.PYL_Temp7.Items.Add("-1.0");
		this.PYL_Temp7.Items.Add("-1.1");
		this.PYL_Temp7.Items.Add("-1.2");
		this.PYL_Temp7.Items.Add("-1.3");
		this.PYL_Temp7.Items.Add("-1.4");
		this.PYL_Temp7.Items.Add("-1.5");
		this.PYL_Temp7.Items.Add("-1.6");
		this.PYL_Temp7.Items.Add("-1.7");
		this.PYL_Temp7.Items.Add("-1.8");
		this.PYL_Temp7.Items.Add("-1.9");
		this.PYL_Temp7.Items.Add("-2.0");
		this.PYL_Temp7.Items.Add("-2.1");
		this.PYL_Temp7.Items.Add("-2.2");
		this.PYL_Temp7.Items.Add("-2.3");
		this.PYL_Temp7.Items.Add("-2.4");
		this.PYL_Temp7.Items.Add("-2.5");
		this.PYL_Temp7.Items.Add("-2.6");
		this.PYL_Temp7.Items.Add("-2.7");
		this.PYL_Temp7.Items.Add("-2.8");
		this.PYL_Temp7.Items.Add("-2.9");
		this.PYL_Temp7.Items.Add("-3.0");
		this.PYL_Temp7.Items.Add("-3.1");
		this.PYL_Temp7.Items.Add("-3.2");
		this.PYL_Temp7.Items.Add("-3.3");
		this.PYL_Temp7.Items.Add("-3.4");
		this.PYL_Temp7.Items.Add("-3.5");
		this.PYL_Temp7.Items.Add("-3.6");
		this.PYL_Temp7.Items.Add("-3.7");
		this.PYL_Temp7.Items.Add("-3.8");
		this.PYL_Temp7.Items.Add("-3.9");
		this.PYL_Temp7.Items.Add("-4.0");
		this.PYL_Temp7.Items.Add("-4.1");
		this.PYL_Temp7.Items.Add("-4.2");
		this.PYL_Temp7.Items.Add("-4.3");
		this.PYL_Temp7.Items.Add("-4.4");
		this.PYL_Temp7.Items.Add("-4.5");
		this.PYL_Temp7.Items.Add("-4.6");
		this.PYL_Temp7.Items.Add("-4.7");
		this.PYL_Temp7.Items.Add("-4.8");
		this.PYL_Temp7.Items.Add("-4.9");
		this.PYL_Temp7.Items.Add("-5.0");
		this.PYL_Temp7.Items.Add("-5.1");
		this.PYL_Temp7.Items.Add("-5.2");
		this.PYL_Temp7.Items.Add("-5.3");
		this.PYL_Temp7.Items.Add("-5.4");
		this.PYL_Temp7.Items.Add("-5.5");
		this.PYL_Temp7.Items.Add("-5.6");
		this.PYL_Temp7.Items.Add("-5.7");
		this.PYL_Temp7.Items.Add("-5.8");
		this.PYL_Temp7.Items.Add("-5.9");
		this.PYL_Temp7.Items.Add("-6.0");
		this.PYL_Temp7.Items.Add("-6.1");
		this.PYL_Temp7.Items.Add("-6.2");
		this.PYL_Temp7.Items.Add("-6.3");
		this.PYL_Temp7.Items.Add("-6.4");
		this.PYL_Temp7.Items.Add("-6.5");
		this.PYL_Temp7.Items.Add("-6.6");
		this.PYL_Temp7.Items.Add("-6.7");
		this.PYL_Temp7.Items.Add("-6.8");
		this.PYL_Temp7.Items.Add("-6.9");
		this.PYL_Temp7.Items.Add("-7.0");
		this.PYL_Temp7.Items.Add("-7.1");
		this.PYL_Temp7.Items.Add("-7.2");
		this.PYL_Temp7.Items.Add("-7.3");
		this.PYL_Temp7.Items.Add("-7.4");
		this.PYL_Temp7.Items.Add("-7.5");
		this.PYL_Temp7.Items.Add("-7.6");
		this.PYL_Temp7.Items.Add("-7.7");
		this.PYL_Temp7.Items.Add("-7.8");
		this.PYL_Temp7.Items.Add("-7.9");
		this.PYL_Temp7.Items.Add("-8.0");
		this.PYL_Temp7.Items.Add("-8.1");
		this.PYL_Temp7.Items.Add("-8.2");
		this.PYL_Temp7.Items.Add("-8.3");
		this.PYL_Temp7.Items.Add("-8.4");
		this.PYL_Temp7.Items.Add("-8.5");
		this.PYL_Temp7.Items.Add("-8.6");
		this.PYL_Temp7.Items.Add("-8.7");
		this.PYL_Temp7.Items.Add("-8.8");
		this.PYL_Temp7.Items.Add("-8.9");
		this.PYL_Temp7.Items.Add("-9.0");
		this.PYL_Temp7.Items.Add("-9.1");
		this.PYL_Temp7.Items.Add("-9.2");
		this.PYL_Temp7.Items.Add("-9.3");
		this.PYL_Temp7.Items.Add("-9.4");
		this.PYL_Temp7.Items.Add("-9.5");
		this.PYL_Temp7.Items.Add("-9.6");
		this.PYL_Temp7.Items.Add("-9.7");
		this.PYL_Temp7.Items.Add("-9.8");
		this.PYL_Temp7.Items.Add("-9.9");
		this.PYL_Temp7.Items.Add("-10.0");
		this.PYL_Temp7.Items.Add("-10.1");
		this.PYL_Temp7.Items.Add("-10.2");
		this.PYL_Temp7.Items.Add("-10.3");
		this.PYL_Temp7.Items.Add("-10.4");
		this.PYL_Temp7.Items.Add("-10.5");
		this.PYL_Temp7.Items.Add("-10.6");
		this.PYL_Temp7.Items.Add("-10.7");
		this.PYL_Temp7.Items.Add("-10.8");
		this.PYL_Temp7.Items.Add("-10.9");
		this.PYL_Temp7.Items.Add("-11.0");
		this.PYL_Temp7.Items.Add("-11.1");
		this.PYL_Temp7.Items.Add("-11.2");
		this.PYL_Temp7.Items.Add("-11.3");
		this.PYL_Temp7.Items.Add("-11.4");
		this.PYL_Temp7.Items.Add("-11.5");
		this.PYL_Temp7.Items.Add("-11.6");
		this.PYL_Temp7.Items.Add("-11.7");
		this.PYL_Temp7.Items.Add("-11.8");
		this.PYL_Temp7.Items.Add("-1.9");
		this.PYL_Temp7.Items.Add("-12.0");
		this.PYL_Temp7.Items.Add("-12.1");
		this.PYL_Temp7.Items.Add("-12.2");
		this.PYL_Temp7.Items.Add("-12.3");
		this.PYL_Temp7.Items.Add("-12.4");
		this.PYL_Temp7.Items.Add("-12.5");
		this.PYL_Temp7.Items.Add("-12.6");
		this.PYL_Temp7.Items.Add("-12.7");
		this.PYL_Temp7.Items.Add("-12.8");
		this.PYL_Temp7.Items.Add("-12.9");
		this.PYL_Temp7.Items.Add("-13.0");
		this.PYL_Temp7.Items.Add("-13.1");
		this.PYL_Temp7.Items.Add("-13.2");
		this.PYL_Temp7.Items.Add("-13.3");
		this.PYL_Temp7.Items.Add("-13.4");
		this.PYL_Temp7.Items.Add("-13.5");
		this.PYL_Temp7.Items.Add("-13.6");
		this.PYL_Temp7.Items.Add("-13.7");
		this.PYL_Temp7.Items.Add("-13.8");
		this.PYL_Temp7.Items.Add("-13.9");
		this.PYL_Temp7.Items.Add("-14.0");
		this.PYL_Temp7.Items.Add("-14.1");
		this.PYL_Temp7.Items.Add("-14.2");
		this.PYL_Temp7.Items.Add("-14.3");
		this.PYL_Temp7.Items.Add("-14.4");
		this.PYL_Temp7.Items.Add("-14.5");
		this.PYL_Temp7.Items.Add("-14.6");
		this.PYL_Temp7.Items.Add("-14.7");
		this.PYL_Temp7.Items.Add("-14.8");
		this.PYL_Temp7.Items.Add("-14.9");
		this.PYL_Temp7.Items.Add("-15.0");
		this.PYL_Temp7.Items.Add("-15.1");
		this.PYL_Temp7.Items.Add("-15.2");
		this.PYL_Temp7.Items.Add("-15.3");
		this.PYL_Temp7.Items.Add("-15.4");
		this.PYL_Temp7.Items.Add("-15.5");
		this.PYL_Temp7.Items.Add("-15.6");
		this.PYL_Temp7.Items.Add("-15.7");
		this.PYL_Temp7.Items.Add("-15.8");
		this.PYL_Temp7.Items.Add("-15.9");
		this.PYL_Temp7.Items.Add("-16.0");
		this.PYL_Temp7.Items.Add("-16.1");
		this.PYL_Temp7.Items.Add("-16.2");
		this.PYL_Temp7.Items.Add("-16.3");
		this.PYL_Temp7.Items.Add("-16.4");
		this.PYL_Temp7.Items.Add("-16.5");
		this.PYL_Temp7.Items.Add("-16.6");
		this.PYL_Temp7.Items.Add("-16.7");
		this.PYL_Temp7.Items.Add("-16.8");
		this.PYL_Temp7.Items.Add("-16.9");
		this.PYL_Temp7.Items.Add("-17.0");
		this.PYL_Temp7.Items.Add("-17.1");
		this.PYL_Temp7.Items.Add("-17.2");
		this.PYL_Temp7.Items.Add("-17.3");
		this.PYL_Temp7.Items.Add("-17.4");
		this.PYL_Temp7.Items.Add("-17.5");
		this.PYL_Temp7.Items.Add("-17.6");
		this.PYL_Temp7.Items.Add("-17.7");
		this.PYL_Temp7.Items.Add("-17.8");
		this.PYL_Temp7.Items.Add("-17.9");
		this.PYL_Temp7.Items.Add("-18.0");
		this.PYL_Temp7.Items.Add("-18.1");
		this.PYL_Temp7.Items.Add("-18.2");
		this.PYL_Temp7.Items.Add("-18.3");
		this.PYL_Temp7.Items.Add("-18.4");
		this.PYL_Temp7.Items.Add("-18.5");
		this.PYL_Temp7.Items.Add("-18.6");
		this.PYL_Temp7.Items.Add("-18.7");
		this.PYL_Temp7.Items.Add("-18.8");
		this.PYL_Temp7.Items.Add("-18.9");
		this.PYL_Temp7.Items.Add("-19.0");
		this.PYL_Temp7.Items.Add("-19.1");
		this.PYL_Temp7.Items.Add("-19.2");
		this.PYL_Temp7.Items.Add("-19.3");
		this.PYL_Temp7.Items.Add("-19.4");
		this.PYL_Temp7.Items.Add("-19.5");
		this.PYL_Temp7.Items.Add("-19.6");
		this.PYL_Temp7.Items.Add("-19.7");
		this.PYL_Temp7.Items.Add("-19.8");
		this.PYL_Temp7.Items.Add("-19.9");
		this.PYL_Temp7.Items.Add("-20.0");
		this.PYL_Temp7.Location = new System.Drawing.Point(129, 737);
		this.PYL_Temp7.Name = "PYL_Temp7";
		this.PYL_Temp7.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp7.TabIndex = 99;
		this.PYL_Temp7.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label56.AutoSize = true;
		this.label56.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label56.Location = new System.Drawing.Point(17, 739);
		this.label56.Name = "label56";
		this.label56.Size = new System.Drawing.Size(115, 21);
		this.label56.TabIndex = 98;
		this.label56.Text = "第7路偏移量：";
		this.label57.AutoSize = true;
		this.label57.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label57.Location = new System.Drawing.Point(190, 780);
		this.label57.Name = "label57";
		this.label57.Size = new System.Drawing.Size(26, 22);
		this.label57.TabIndex = 106;
		this.label57.Text = "℃";
		this.SET_PYL8.Location = new System.Drawing.Point(316, 778);
		this.SET_PYL8.Name = "SET_PYL8";
		this.SET_PYL8.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL8.TabIndex = 105;
		this.SET_PYL8.Text = "设置";
		this.SET_PYL8.UseVisualStyleBackColor = true;
		this.SET_PYL8.Click += new System.EventHandler(SET_PYL8_Click);
		this.Read_PYL8.Location = new System.Drawing.Point(235, 776);
		this.Read_PYL8.Name = "Read_PYL8";
		this.Read_PYL8.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL8.TabIndex = 102;
		this.Read_PYL8.Text = "读取";
		this.Read_PYL8.UseVisualStyleBackColor = true;
		this.Read_PYL8.Click += new System.EventHandler(Read_PYL8_Click);
		this.PYL_Temp8.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp8.Items.Add("10.0");
		this.PYL_Temp8.Items.Add("9.9");
		this.PYL_Temp8.Items.Add("9.8");
		this.PYL_Temp8.Items.Add("9.7");
		this.PYL_Temp8.Items.Add("9.6");
		this.PYL_Temp8.Items.Add("9.5");
		this.PYL_Temp8.Items.Add("9.4");
		this.PYL_Temp8.Items.Add("9.3");
		this.PYL_Temp8.Items.Add("9.2");
		this.PYL_Temp8.Items.Add("9.1");
		this.PYL_Temp8.Items.Add("9.0");
		this.PYL_Temp8.Items.Add("8.9");
		this.PYL_Temp8.Items.Add("8.8");
		this.PYL_Temp8.Items.Add("8.7");
		this.PYL_Temp8.Items.Add("8.6");
		this.PYL_Temp8.Items.Add("8.5");
		this.PYL_Temp8.Items.Add("8.4");
		this.PYL_Temp8.Items.Add("8.3");
		this.PYL_Temp8.Items.Add("8.2");
		this.PYL_Temp8.Items.Add("8.1");
		this.PYL_Temp8.Items.Add("8.0");
		this.PYL_Temp8.Items.Add("7.9");
		this.PYL_Temp8.Items.Add("7.8");
		this.PYL_Temp8.Items.Add("7.7");
		this.PYL_Temp8.Items.Add("7.6");
		this.PYL_Temp8.Items.Add("7.5");
		this.PYL_Temp8.Items.Add("7.4");
		this.PYL_Temp8.Items.Add("7.3");
		this.PYL_Temp8.Items.Add("7.2");
		this.PYL_Temp8.Items.Add("7.1");
		this.PYL_Temp8.Items.Add("7.0");
		this.PYL_Temp8.Items.Add("6.9");
		this.PYL_Temp8.Items.Add("6.8");
		this.PYL_Temp8.Items.Add("6.7");
		this.PYL_Temp8.Items.Add("6.6");
		this.PYL_Temp8.Items.Add("6.5");
		this.PYL_Temp8.Items.Add("6.4");
		this.PYL_Temp8.Items.Add("6.3");
		this.PYL_Temp8.Items.Add("6.2");
		this.PYL_Temp8.Items.Add("6.1");
		this.PYL_Temp8.Items.Add("6.0");
		this.PYL_Temp8.Items.Add("5.9");
		this.PYL_Temp8.Items.Add("5.8");
		this.PYL_Temp8.Items.Add("5.7");
		this.PYL_Temp8.Items.Add("5.6");
		this.PYL_Temp8.Items.Add("5.5");
		this.PYL_Temp8.Items.Add("5.4");
		this.PYL_Temp8.Items.Add("5.3");
		this.PYL_Temp8.Items.Add("5.2");
		this.PYL_Temp8.Items.Add("5.1");
		this.PYL_Temp8.Items.Add("5.0");
		this.PYL_Temp8.Items.Add("4.9");
		this.PYL_Temp8.Items.Add("4.8");
		this.PYL_Temp8.Items.Add("4.7");
		this.PYL_Temp8.Items.Add("4.6");
		this.PYL_Temp8.Items.Add("4.5");
		this.PYL_Temp8.Items.Add("4.4");
		this.PYL_Temp8.Items.Add("4.3");
		this.PYL_Temp8.Items.Add("4.2");
		this.PYL_Temp8.Items.Add("4.1");
		this.PYL_Temp8.Items.Add("4.0");
		this.PYL_Temp8.Items.Add("3.9");
		this.PYL_Temp8.Items.Add("3.8");
		this.PYL_Temp8.Items.Add("3.7");
		this.PYL_Temp8.Items.Add("3.6");
		this.PYL_Temp8.Items.Add("3.5");
		this.PYL_Temp8.Items.Add("3.4");
		this.PYL_Temp8.Items.Add("3.3");
		this.PYL_Temp8.Items.Add("3.2");
		this.PYL_Temp8.Items.Add("3.1");
		this.PYL_Temp8.Items.Add("3.0");
		this.PYL_Temp8.Items.Add("2.9");
		this.PYL_Temp8.Items.Add("2.8");
		this.PYL_Temp8.Items.Add("2.7");
		this.PYL_Temp8.Items.Add("2.6");
		this.PYL_Temp8.Items.Add("2.5");
		this.PYL_Temp8.Items.Add("2.4");
		this.PYL_Temp8.Items.Add("2.3");
		this.PYL_Temp8.Items.Add("2.2");
		this.PYL_Temp8.Items.Add("2.1");
		this.PYL_Temp8.Items.Add("2.0");
		this.PYL_Temp8.Items.Add("1.9");
		this.PYL_Temp8.Items.Add("1.8");
		this.PYL_Temp8.Items.Add("1.7");
		this.PYL_Temp8.Items.Add("1.6");
		this.PYL_Temp8.Items.Add("1.5");
		this.PYL_Temp8.Items.Add("1.4");
		this.PYL_Temp8.Items.Add("1.3");
		this.PYL_Temp8.Items.Add("1.2");
		this.PYL_Temp8.Items.Add("1.1");
		this.PYL_Temp8.Items.Add("1.0");
		this.PYL_Temp8.Items.Add("0.9");
		this.PYL_Temp8.Items.Add("0.8");
		this.PYL_Temp8.Items.Add("0.7");
		this.PYL_Temp8.Items.Add("0.6");
		this.PYL_Temp8.Items.Add("0.5");
		this.PYL_Temp8.Items.Add("0.4");
		this.PYL_Temp8.Items.Add("0.3");
		this.PYL_Temp8.Items.Add("0.2");
		this.PYL_Temp8.Items.Add("0.1");
		this.PYL_Temp8.Items.Add("0.0");
		this.PYL_Temp8.Items.Add("-0.1");
		this.PYL_Temp8.Items.Add("-0.2");
		this.PYL_Temp8.Items.Add("-0.3");
		this.PYL_Temp8.Items.Add("-0.4");
		this.PYL_Temp8.Items.Add("-0.5");
		this.PYL_Temp8.Items.Add("-0.6");
		this.PYL_Temp8.Items.Add("-0.7");
		this.PYL_Temp8.Items.Add("-0.8");
		this.PYL_Temp8.Items.Add("-0.9");
		this.PYL_Temp8.Items.Add("-1.0");
		this.PYL_Temp8.Items.Add("-1.1");
		this.PYL_Temp8.Items.Add("-1.2");
		this.PYL_Temp8.Items.Add("-1.3");
		this.PYL_Temp8.Items.Add("-1.4");
		this.PYL_Temp8.Items.Add("-1.5");
		this.PYL_Temp8.Items.Add("-1.6");
		this.PYL_Temp8.Items.Add("-1.7");
		this.PYL_Temp8.Items.Add("-1.8");
		this.PYL_Temp8.Items.Add("-1.9");
		this.PYL_Temp8.Items.Add("-2.0");
		this.PYL_Temp8.Items.Add("-2.1");
		this.PYL_Temp8.Items.Add("-2.2");
		this.PYL_Temp8.Items.Add("-2.3");
		this.PYL_Temp8.Items.Add("-2.4");
		this.PYL_Temp8.Items.Add("-2.5");
		this.PYL_Temp8.Items.Add("-2.6");
		this.PYL_Temp8.Items.Add("-2.7");
		this.PYL_Temp8.Items.Add("-2.8");
		this.PYL_Temp8.Items.Add("-2.9");
		this.PYL_Temp8.Items.Add("-3.0");
		this.PYL_Temp8.Items.Add("-3.1");
		this.PYL_Temp8.Items.Add("-3.2");
		this.PYL_Temp8.Items.Add("-3.3");
		this.PYL_Temp8.Items.Add("-3.4");
		this.PYL_Temp8.Items.Add("-3.5");
		this.PYL_Temp8.Items.Add("-3.6");
		this.PYL_Temp8.Items.Add("-3.7");
		this.PYL_Temp8.Items.Add("-3.8");
		this.PYL_Temp8.Items.Add("-3.9");
		this.PYL_Temp8.Items.Add("-4.0");
		this.PYL_Temp8.Items.Add("-4.1");
		this.PYL_Temp8.Items.Add("-4.2");
		this.PYL_Temp8.Items.Add("-4.3");
		this.PYL_Temp8.Items.Add("-4.4");
		this.PYL_Temp8.Items.Add("-4.5");
		this.PYL_Temp8.Items.Add("-4.6");
		this.PYL_Temp8.Items.Add("-4.7");
		this.PYL_Temp8.Items.Add("-4.8");
		this.PYL_Temp8.Items.Add("-4.9");
		this.PYL_Temp8.Items.Add("-5.0");
		this.PYL_Temp8.Items.Add("-5.1");
		this.PYL_Temp8.Items.Add("-5.2");
		this.PYL_Temp8.Items.Add("-5.3");
		this.PYL_Temp8.Items.Add("-5.4");
		this.PYL_Temp8.Items.Add("-5.5");
		this.PYL_Temp8.Items.Add("-5.6");
		this.PYL_Temp8.Items.Add("-5.7");
		this.PYL_Temp8.Items.Add("-5.8");
		this.PYL_Temp8.Items.Add("-5.9");
		this.PYL_Temp8.Items.Add("-6.0");
		this.PYL_Temp8.Items.Add("-6.1");
		this.PYL_Temp8.Items.Add("-6.2");
		this.PYL_Temp8.Items.Add("-6.3");
		this.PYL_Temp8.Items.Add("-6.4");
		this.PYL_Temp8.Items.Add("-6.5");
		this.PYL_Temp8.Items.Add("-6.6");
		this.PYL_Temp8.Items.Add("-6.7");
		this.PYL_Temp8.Items.Add("-6.8");
		this.PYL_Temp8.Items.Add("-6.9");
		this.PYL_Temp8.Items.Add("-7.0");
		this.PYL_Temp8.Items.Add("-7.1");
		this.PYL_Temp8.Items.Add("-7.2");
		this.PYL_Temp8.Items.Add("-7.3");
		this.PYL_Temp8.Items.Add("-7.4");
		this.PYL_Temp8.Items.Add("-7.5");
		this.PYL_Temp8.Items.Add("-7.6");
		this.PYL_Temp8.Items.Add("-7.7");
		this.PYL_Temp8.Items.Add("-7.8");
		this.PYL_Temp8.Items.Add("-7.9");
		this.PYL_Temp8.Items.Add("-8.0");
		this.PYL_Temp8.Items.Add("-8.1");
		this.PYL_Temp8.Items.Add("-8.2");
		this.PYL_Temp8.Items.Add("-8.3");
		this.PYL_Temp8.Items.Add("-8.4");
		this.PYL_Temp8.Items.Add("-8.5");
		this.PYL_Temp8.Items.Add("-8.6");
		this.PYL_Temp8.Items.Add("-8.7");
		this.PYL_Temp8.Items.Add("-8.8");
		this.PYL_Temp8.Items.Add("-8.9");
		this.PYL_Temp8.Items.Add("-9.0");
		this.PYL_Temp8.Items.Add("-9.1");
		this.PYL_Temp8.Items.Add("-9.2");
		this.PYL_Temp8.Items.Add("-9.3");
		this.PYL_Temp8.Items.Add("-9.4");
		this.PYL_Temp8.Items.Add("-9.5");
		this.PYL_Temp8.Items.Add("-9.6");
		this.PYL_Temp8.Items.Add("-9.7");
		this.PYL_Temp8.Items.Add("-9.8");
		this.PYL_Temp8.Items.Add("-9.9");
		this.PYL_Temp8.Items.Add("-10.0");
		this.PYL_Temp8.Items.Add("-10.1");
		this.PYL_Temp8.Items.Add("-10.2");
		this.PYL_Temp8.Items.Add("-10.3");
		this.PYL_Temp8.Items.Add("-10.4");
		this.PYL_Temp8.Items.Add("-10.5");
		this.PYL_Temp8.Items.Add("-10.6");
		this.PYL_Temp8.Items.Add("-10.7");
		this.PYL_Temp8.Items.Add("-10.8");
		this.PYL_Temp8.Items.Add("-10.9");
		this.PYL_Temp8.Items.Add("-11.0");
		this.PYL_Temp8.Items.Add("-11.1");
		this.PYL_Temp8.Items.Add("-11.2");
		this.PYL_Temp8.Items.Add("-11.3");
		this.PYL_Temp8.Items.Add("-11.4");
		this.PYL_Temp8.Items.Add("-11.5");
		this.PYL_Temp8.Items.Add("-11.6");
		this.PYL_Temp8.Items.Add("-11.7");
		this.PYL_Temp8.Items.Add("-11.8");
		this.PYL_Temp8.Items.Add("-1.9");
		this.PYL_Temp8.Items.Add("-12.0");
		this.PYL_Temp8.Items.Add("-12.1");
		this.PYL_Temp8.Items.Add("-12.2");
		this.PYL_Temp8.Items.Add("-12.3");
		this.PYL_Temp8.Items.Add("-12.4");
		this.PYL_Temp8.Items.Add("-12.5");
		this.PYL_Temp8.Items.Add("-12.6");
		this.PYL_Temp8.Items.Add("-12.7");
		this.PYL_Temp8.Items.Add("-12.8");
		this.PYL_Temp8.Items.Add("-12.9");
		this.PYL_Temp8.Items.Add("-13.0");
		this.PYL_Temp8.Items.Add("-13.1");
		this.PYL_Temp8.Items.Add("-13.2");
		this.PYL_Temp8.Items.Add("-13.3");
		this.PYL_Temp8.Items.Add("-13.4");
		this.PYL_Temp8.Items.Add("-13.5");
		this.PYL_Temp8.Items.Add("-13.6");
		this.PYL_Temp8.Items.Add("-13.7");
		this.PYL_Temp8.Items.Add("-13.8");
		this.PYL_Temp8.Items.Add("-13.9");
		this.PYL_Temp8.Items.Add("-14.0");
		this.PYL_Temp8.Items.Add("-14.1");
		this.PYL_Temp8.Items.Add("-14.2");
		this.PYL_Temp8.Items.Add("-14.3");
		this.PYL_Temp8.Items.Add("-14.4");
		this.PYL_Temp8.Items.Add("-14.5");
		this.PYL_Temp8.Items.Add("-14.6");
		this.PYL_Temp8.Items.Add("-14.7");
		this.PYL_Temp8.Items.Add("-14.8");
		this.PYL_Temp8.Items.Add("-14.9");
		this.PYL_Temp8.Items.Add("-15.0");
		this.PYL_Temp8.Items.Add("-15.1");
		this.PYL_Temp8.Items.Add("-15.2");
		this.PYL_Temp8.Items.Add("-15.3");
		this.PYL_Temp8.Items.Add("-15.4");
		this.PYL_Temp8.Items.Add("-15.5");
		this.PYL_Temp8.Items.Add("-15.6");
		this.PYL_Temp8.Items.Add("-15.7");
		this.PYL_Temp8.Items.Add("-15.8");
		this.PYL_Temp8.Items.Add("-15.9");
		this.PYL_Temp8.Items.Add("-16.0");
		this.PYL_Temp8.Items.Add("-16.1");
		this.PYL_Temp8.Items.Add("-16.2");
		this.PYL_Temp8.Items.Add("-16.3");
		this.PYL_Temp8.Items.Add("-16.4");
		this.PYL_Temp8.Items.Add("-16.5");
		this.PYL_Temp8.Items.Add("-16.6");
		this.PYL_Temp8.Items.Add("-16.7");
		this.PYL_Temp8.Items.Add("-16.8");
		this.PYL_Temp8.Items.Add("-16.9");
		this.PYL_Temp8.Items.Add("-17.0");
		this.PYL_Temp8.Items.Add("-17.1");
		this.PYL_Temp8.Items.Add("-17.2");
		this.PYL_Temp8.Items.Add("-17.3");
		this.PYL_Temp8.Items.Add("-17.4");
		this.PYL_Temp8.Items.Add("-17.5");
		this.PYL_Temp8.Items.Add("-17.6");
		this.PYL_Temp8.Items.Add("-17.7");
		this.PYL_Temp8.Items.Add("-17.8");
		this.PYL_Temp8.Items.Add("-17.9");
		this.PYL_Temp8.Items.Add("-18.0");
		this.PYL_Temp8.Items.Add("-18.1");
		this.PYL_Temp8.Items.Add("-18.2");
		this.PYL_Temp8.Items.Add("-18.3");
		this.PYL_Temp8.Items.Add("-18.4");
		this.PYL_Temp8.Items.Add("-18.5");
		this.PYL_Temp8.Items.Add("-18.6");
		this.PYL_Temp8.Items.Add("-18.7");
		this.PYL_Temp8.Items.Add("-18.8");
		this.PYL_Temp8.Items.Add("-18.9");
		this.PYL_Temp8.Items.Add("-19.0");
		this.PYL_Temp8.Items.Add("-19.1");
		this.PYL_Temp8.Items.Add("-19.2");
		this.PYL_Temp8.Items.Add("-19.3");
		this.PYL_Temp8.Items.Add("-19.4");
		this.PYL_Temp8.Items.Add("-19.5");
		this.PYL_Temp8.Items.Add("-19.6");
		this.PYL_Temp8.Items.Add("-19.7");
		this.PYL_Temp8.Items.Add("-19.8");
		this.PYL_Temp8.Items.Add("-19.9");
		this.PYL_Temp8.Items.Add("-20.0");
		this.PYL_Temp8.Location = new System.Drawing.Point(128, 776);
		this.PYL_Temp8.Name = "PYL_Temp8";
		this.PYL_Temp8.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp8.TabIndex = 104;
		this.PYL_Temp8.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label58.AutoSize = true;
		this.label58.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label58.Location = new System.Drawing.Point(16, 778);
		this.label58.Name = "label58";
		this.label58.Size = new System.Drawing.Size(115, 21);
		this.label58.TabIndex = 103;
		this.label58.Text = "第8路偏移量：";
		this.label59.AutoSize = true;
		this.label59.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label59.Location = new System.Drawing.Point(604, 782);
		this.label59.Name = "label59";
		this.label59.Size = new System.Drawing.Size(26, 22);
		this.label59.TabIndex = 146;
		this.label59.Text = "℃";
		this.SET_PYL16.Location = new System.Drawing.Point(729, 778);
		this.SET_PYL16.Name = "SET_PYL16";
		this.SET_PYL16.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL16.TabIndex = 145;
		this.SET_PYL16.Text = "设置";
		this.SET_PYL16.UseVisualStyleBackColor = true;
		this.SET_PYL16.Click += new System.EventHandler(SET_PYL16_Click);
		this.Read_PYL16.Location = new System.Drawing.Point(650, 778);
		this.Read_PYL16.Name = "Read_PYL16";
		this.Read_PYL16.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL16.TabIndex = 142;
		this.Read_PYL16.Text = "读取";
		this.Read_PYL16.UseVisualStyleBackColor = true;
		this.Read_PYL16.Click += new System.EventHandler(Read_PYL16_Click);
		this.PYL_Temp16.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp16.Items.Add("10.0");
		this.PYL_Temp16.Items.Add("9.9");
		this.PYL_Temp16.Items.Add("9.8");
		this.PYL_Temp16.Items.Add("9.7");
		this.PYL_Temp16.Items.Add("9.6");
		this.PYL_Temp16.Items.Add("9.5");
		this.PYL_Temp16.Items.Add("9.4");
		this.PYL_Temp16.Items.Add("9.3");
		this.PYL_Temp16.Items.Add("9.2");
		this.PYL_Temp16.Items.Add("9.1");
		this.PYL_Temp16.Items.Add("9.0");
		this.PYL_Temp16.Items.Add("8.9");
		this.PYL_Temp16.Items.Add("8.8");
		this.PYL_Temp16.Items.Add("8.7");
		this.PYL_Temp16.Items.Add("8.6");
		this.PYL_Temp16.Items.Add("8.5");
		this.PYL_Temp16.Items.Add("8.4");
		this.PYL_Temp16.Items.Add("8.3");
		this.PYL_Temp16.Items.Add("8.2");
		this.PYL_Temp16.Items.Add("8.1");
		this.PYL_Temp16.Items.Add("8.0");
		this.PYL_Temp16.Items.Add("7.9");
		this.PYL_Temp16.Items.Add("7.8");
		this.PYL_Temp16.Items.Add("7.7");
		this.PYL_Temp16.Items.Add("7.6");
		this.PYL_Temp16.Items.Add("7.5");
		this.PYL_Temp16.Items.Add("7.4");
		this.PYL_Temp16.Items.Add("7.3");
		this.PYL_Temp16.Items.Add("7.2");
		this.PYL_Temp16.Items.Add("7.1");
		this.PYL_Temp16.Items.Add("7.0");
		this.PYL_Temp16.Items.Add("6.9");
		this.PYL_Temp16.Items.Add("6.8");
		this.PYL_Temp16.Items.Add("6.7");
		this.PYL_Temp16.Items.Add("6.6");
		this.PYL_Temp16.Items.Add("6.5");
		this.PYL_Temp16.Items.Add("6.4");
		this.PYL_Temp16.Items.Add("6.3");
		this.PYL_Temp16.Items.Add("6.2");
		this.PYL_Temp16.Items.Add("6.1");
		this.PYL_Temp16.Items.Add("6.0");
		this.PYL_Temp16.Items.Add("5.9");
		this.PYL_Temp16.Items.Add("5.8");
		this.PYL_Temp16.Items.Add("5.7");
		this.PYL_Temp16.Items.Add("5.6");
		this.PYL_Temp16.Items.Add("5.5");
		this.PYL_Temp16.Items.Add("5.4");
		this.PYL_Temp16.Items.Add("5.3");
		this.PYL_Temp16.Items.Add("5.2");
		this.PYL_Temp16.Items.Add("5.1");
		this.PYL_Temp16.Items.Add("5.0");
		this.PYL_Temp16.Items.Add("4.9");
		this.PYL_Temp16.Items.Add("4.8");
		this.PYL_Temp16.Items.Add("4.7");
		this.PYL_Temp16.Items.Add("4.6");
		this.PYL_Temp16.Items.Add("4.5");
		this.PYL_Temp16.Items.Add("4.4");
		this.PYL_Temp16.Items.Add("4.3");
		this.PYL_Temp16.Items.Add("4.2");
		this.PYL_Temp16.Items.Add("4.1");
		this.PYL_Temp16.Items.Add("4.0");
		this.PYL_Temp16.Items.Add("3.9");
		this.PYL_Temp16.Items.Add("3.8");
		this.PYL_Temp16.Items.Add("3.7");
		this.PYL_Temp16.Items.Add("3.6");
		this.PYL_Temp16.Items.Add("3.5");
		this.PYL_Temp16.Items.Add("3.4");
		this.PYL_Temp16.Items.Add("3.3");
		this.PYL_Temp16.Items.Add("3.2");
		this.PYL_Temp16.Items.Add("3.1");
		this.PYL_Temp16.Items.Add("3.0");
		this.PYL_Temp16.Items.Add("2.9");
		this.PYL_Temp16.Items.Add("2.8");
		this.PYL_Temp16.Items.Add("2.7");
		this.PYL_Temp16.Items.Add("2.6");
		this.PYL_Temp16.Items.Add("2.5");
		this.PYL_Temp16.Items.Add("2.4");
		this.PYL_Temp16.Items.Add("2.3");
		this.PYL_Temp16.Items.Add("2.2");
		this.PYL_Temp16.Items.Add("2.1");
		this.PYL_Temp16.Items.Add("2.0");
		this.PYL_Temp16.Items.Add("1.9");
		this.PYL_Temp16.Items.Add("1.8");
		this.PYL_Temp16.Items.Add("1.7");
		this.PYL_Temp16.Items.Add("1.6");
		this.PYL_Temp16.Items.Add("1.5");
		this.PYL_Temp16.Items.Add("1.4");
		this.PYL_Temp16.Items.Add("1.3");
		this.PYL_Temp16.Items.Add("1.2");
		this.PYL_Temp16.Items.Add("1.1");
		this.PYL_Temp16.Items.Add("1.0");
		this.PYL_Temp16.Items.Add("0.9");
		this.PYL_Temp16.Items.Add("0.8");
		this.PYL_Temp16.Items.Add("0.7");
		this.PYL_Temp16.Items.Add("0.6");
		this.PYL_Temp16.Items.Add("0.5");
		this.PYL_Temp16.Items.Add("0.4");
		this.PYL_Temp16.Items.Add("0.3");
		this.PYL_Temp16.Items.Add("0.2");
		this.PYL_Temp16.Items.Add("0.1");
		this.PYL_Temp16.Items.Add("0.0");
		this.PYL_Temp16.Items.Add("-0.1");
		this.PYL_Temp16.Items.Add("-0.2");
		this.PYL_Temp16.Items.Add("-0.3");
		this.PYL_Temp16.Items.Add("-0.4");
		this.PYL_Temp16.Items.Add("-0.5");
		this.PYL_Temp16.Items.Add("-0.6");
		this.PYL_Temp16.Items.Add("-0.7");
		this.PYL_Temp16.Items.Add("-0.8");
		this.PYL_Temp16.Items.Add("-0.9");
		this.PYL_Temp16.Items.Add("-1.0");
		this.PYL_Temp16.Items.Add("-1.1");
		this.PYL_Temp16.Items.Add("-1.2");
		this.PYL_Temp16.Items.Add("-1.3");
		this.PYL_Temp16.Items.Add("-1.4");
		this.PYL_Temp16.Items.Add("-1.5");
		this.PYL_Temp16.Items.Add("-1.6");
		this.PYL_Temp16.Items.Add("-1.7");
		this.PYL_Temp16.Items.Add("-1.8");
		this.PYL_Temp16.Items.Add("-1.9");
		this.PYL_Temp16.Items.Add("-2.0");
		this.PYL_Temp16.Items.Add("-2.1");
		this.PYL_Temp16.Items.Add("-2.2");
		this.PYL_Temp16.Items.Add("-2.3");
		this.PYL_Temp16.Items.Add("-2.4");
		this.PYL_Temp16.Items.Add("-2.5");
		this.PYL_Temp16.Items.Add("-2.6");
		this.PYL_Temp16.Items.Add("-2.7");
		this.PYL_Temp16.Items.Add("-2.8");
		this.PYL_Temp16.Items.Add("-2.9");
		this.PYL_Temp16.Items.Add("-3.0");
		this.PYL_Temp16.Items.Add("-3.1");
		this.PYL_Temp16.Items.Add("-3.2");
		this.PYL_Temp16.Items.Add("-3.3");
		this.PYL_Temp16.Items.Add("-3.4");
		this.PYL_Temp16.Items.Add("-3.5");
		this.PYL_Temp16.Items.Add("-3.6");
		this.PYL_Temp16.Items.Add("-3.7");
		this.PYL_Temp16.Items.Add("-3.8");
		this.PYL_Temp16.Items.Add("-3.9");
		this.PYL_Temp16.Items.Add("-4.0");
		this.PYL_Temp16.Items.Add("-4.1");
		this.PYL_Temp16.Items.Add("-4.2");
		this.PYL_Temp16.Items.Add("-4.3");
		this.PYL_Temp16.Items.Add("-4.4");
		this.PYL_Temp16.Items.Add("-4.5");
		this.PYL_Temp16.Items.Add("-4.6");
		this.PYL_Temp16.Items.Add("-4.7");
		this.PYL_Temp16.Items.Add("-4.8");
		this.PYL_Temp16.Items.Add("-4.9");
		this.PYL_Temp16.Items.Add("-5.0");
		this.PYL_Temp16.Items.Add("-5.1");
		this.PYL_Temp16.Items.Add("-5.2");
		this.PYL_Temp16.Items.Add("-5.3");
		this.PYL_Temp16.Items.Add("-5.4");
		this.PYL_Temp16.Items.Add("-5.5");
		this.PYL_Temp16.Items.Add("-5.6");
		this.PYL_Temp16.Items.Add("-5.7");
		this.PYL_Temp16.Items.Add("-5.8");
		this.PYL_Temp16.Items.Add("-5.9");
		this.PYL_Temp16.Items.Add("-6.0");
		this.PYL_Temp16.Items.Add("-6.1");
		this.PYL_Temp16.Items.Add("-6.2");
		this.PYL_Temp16.Items.Add("-6.3");
		this.PYL_Temp16.Items.Add("-6.4");
		this.PYL_Temp16.Items.Add("-6.5");
		this.PYL_Temp16.Items.Add("-6.6");
		this.PYL_Temp16.Items.Add("-6.7");
		this.PYL_Temp16.Items.Add("-6.8");
		this.PYL_Temp16.Items.Add("-6.9");
		this.PYL_Temp16.Items.Add("-7.0");
		this.PYL_Temp16.Items.Add("-7.1");
		this.PYL_Temp16.Items.Add("-7.2");
		this.PYL_Temp16.Items.Add("-7.3");
		this.PYL_Temp16.Items.Add("-7.4");
		this.PYL_Temp16.Items.Add("-7.5");
		this.PYL_Temp16.Items.Add("-7.6");
		this.PYL_Temp16.Items.Add("-7.7");
		this.PYL_Temp16.Items.Add("-7.8");
		this.PYL_Temp16.Items.Add("-7.9");
		this.PYL_Temp16.Items.Add("-8.0");
		this.PYL_Temp16.Items.Add("-8.1");
		this.PYL_Temp16.Items.Add("-8.2");
		this.PYL_Temp16.Items.Add("-8.3");
		this.PYL_Temp16.Items.Add("-8.4");
		this.PYL_Temp16.Items.Add("-8.5");
		this.PYL_Temp16.Items.Add("-8.6");
		this.PYL_Temp16.Items.Add("-8.7");
		this.PYL_Temp16.Items.Add("-8.8");
		this.PYL_Temp16.Items.Add("-8.9");
		this.PYL_Temp16.Items.Add("-9.0");
		this.PYL_Temp16.Items.Add("-9.1");
		this.PYL_Temp16.Items.Add("-9.2");
		this.PYL_Temp16.Items.Add("-9.3");
		this.PYL_Temp16.Items.Add("-9.4");
		this.PYL_Temp16.Items.Add("-9.5");
		this.PYL_Temp16.Items.Add("-9.6");
		this.PYL_Temp16.Items.Add("-9.7");
		this.PYL_Temp16.Items.Add("-9.8");
		this.PYL_Temp16.Items.Add("-9.9");
		this.PYL_Temp16.Items.Add("-10.0");
		this.PYL_Temp16.Items.Add("-10.1");
		this.PYL_Temp16.Items.Add("-10.2");
		this.PYL_Temp16.Items.Add("-10.3");
		this.PYL_Temp16.Items.Add("-10.4");
		this.PYL_Temp16.Items.Add("-10.5");
		this.PYL_Temp16.Items.Add("-10.6");
		this.PYL_Temp16.Items.Add("-10.7");
		this.PYL_Temp16.Items.Add("-10.8");
		this.PYL_Temp16.Items.Add("-10.9");
		this.PYL_Temp16.Items.Add("-11.0");
		this.PYL_Temp16.Items.Add("-11.1");
		this.PYL_Temp16.Items.Add("-11.2");
		this.PYL_Temp16.Items.Add("-11.3");
		this.PYL_Temp16.Items.Add("-11.4");
		this.PYL_Temp16.Items.Add("-11.5");
		this.PYL_Temp16.Items.Add("-11.6");
		this.PYL_Temp16.Items.Add("-11.7");
		this.PYL_Temp16.Items.Add("-11.8");
		this.PYL_Temp16.Items.Add("-1.9");
		this.PYL_Temp16.Items.Add("-12.0");
		this.PYL_Temp16.Items.Add("-12.1");
		this.PYL_Temp16.Items.Add("-12.2");
		this.PYL_Temp16.Items.Add("-12.3");
		this.PYL_Temp16.Items.Add("-12.4");
		this.PYL_Temp16.Items.Add("-12.5");
		this.PYL_Temp16.Items.Add("-12.6");
		this.PYL_Temp16.Items.Add("-12.7");
		this.PYL_Temp16.Items.Add("-12.8");
		this.PYL_Temp16.Items.Add("-12.9");
		this.PYL_Temp16.Items.Add("-13.0");
		this.PYL_Temp16.Items.Add("-13.1");
		this.PYL_Temp16.Items.Add("-13.2");
		this.PYL_Temp16.Items.Add("-13.3");
		this.PYL_Temp16.Items.Add("-13.4");
		this.PYL_Temp16.Items.Add("-13.5");
		this.PYL_Temp16.Items.Add("-13.6");
		this.PYL_Temp16.Items.Add("-13.7");
		this.PYL_Temp16.Items.Add("-13.8");
		this.PYL_Temp16.Items.Add("-13.9");
		this.PYL_Temp16.Items.Add("-14.0");
		this.PYL_Temp16.Items.Add("-14.1");
		this.PYL_Temp16.Items.Add("-14.2");
		this.PYL_Temp16.Items.Add("-14.3");
		this.PYL_Temp16.Items.Add("-14.4");
		this.PYL_Temp16.Items.Add("-14.5");
		this.PYL_Temp16.Items.Add("-14.6");
		this.PYL_Temp16.Items.Add("-14.7");
		this.PYL_Temp16.Items.Add("-14.8");
		this.PYL_Temp16.Items.Add("-14.9");
		this.PYL_Temp16.Items.Add("-15.0");
		this.PYL_Temp16.Items.Add("-15.1");
		this.PYL_Temp16.Items.Add("-15.2");
		this.PYL_Temp16.Items.Add("-15.3");
		this.PYL_Temp16.Items.Add("-15.4");
		this.PYL_Temp16.Items.Add("-15.5");
		this.PYL_Temp16.Items.Add("-15.6");
		this.PYL_Temp16.Items.Add("-15.7");
		this.PYL_Temp16.Items.Add("-15.8");
		this.PYL_Temp16.Items.Add("-15.9");
		this.PYL_Temp16.Items.Add("-16.0");
		this.PYL_Temp16.Items.Add("-16.1");
		this.PYL_Temp16.Items.Add("-16.2");
		this.PYL_Temp16.Items.Add("-16.3");
		this.PYL_Temp16.Items.Add("-16.4");
		this.PYL_Temp16.Items.Add("-16.5");
		this.PYL_Temp16.Items.Add("-16.6");
		this.PYL_Temp16.Items.Add("-16.7");
		this.PYL_Temp16.Items.Add("-16.8");
		this.PYL_Temp16.Items.Add("-16.9");
		this.PYL_Temp16.Items.Add("-17.0");
		this.PYL_Temp16.Items.Add("-17.1");
		this.PYL_Temp16.Items.Add("-17.2");
		this.PYL_Temp16.Items.Add("-17.3");
		this.PYL_Temp16.Items.Add("-17.4");
		this.PYL_Temp16.Items.Add("-17.5");
		this.PYL_Temp16.Items.Add("-17.6");
		this.PYL_Temp16.Items.Add("-17.7");
		this.PYL_Temp16.Items.Add("-17.8");
		this.PYL_Temp16.Items.Add("-17.9");
		this.PYL_Temp16.Items.Add("-18.0");
		this.PYL_Temp16.Items.Add("-18.1");
		this.PYL_Temp16.Items.Add("-18.2");
		this.PYL_Temp16.Items.Add("-18.3");
		this.PYL_Temp16.Items.Add("-18.4");
		this.PYL_Temp16.Items.Add("-18.5");
		this.PYL_Temp16.Items.Add("-18.6");
		this.PYL_Temp16.Items.Add("-18.7");
		this.PYL_Temp16.Items.Add("-18.8");
		this.PYL_Temp16.Items.Add("-18.9");
		this.PYL_Temp16.Items.Add("-19.0");
		this.PYL_Temp16.Items.Add("-19.1");
		this.PYL_Temp16.Items.Add("-19.2");
		this.PYL_Temp16.Items.Add("-19.3");
		this.PYL_Temp16.Items.Add("-19.4");
		this.PYL_Temp16.Items.Add("-19.5");
		this.PYL_Temp16.Items.Add("-19.6");
		this.PYL_Temp16.Items.Add("-19.7");
		this.PYL_Temp16.Items.Add("-19.8");
		this.PYL_Temp16.Items.Add("-19.9");
		this.PYL_Temp16.Items.Add("-20.0");
		this.PYL_Temp16.Location = new System.Drawing.Point(542, 778);
		this.PYL_Temp16.Name = "PYL_Temp16";
		this.PYL_Temp16.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp16.TabIndex = 144;
		this.PYL_Temp16.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label60.AutoSize = true;
		this.label60.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label60.Location = new System.Drawing.Point(428, 780);
		this.label60.Name = "label60";
		this.label60.Size = new System.Drawing.Size(124, 21);
		this.label60.TabIndex = 143;
		this.label60.Text = "第16路偏移量：";
		this.label61.AutoSize = true;
		this.label61.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label61.Location = new System.Drawing.Point(605, 743);
		this.label61.Name = "label61";
		this.label61.Size = new System.Drawing.Size(26, 22);
		this.label61.TabIndex = 141;
		this.label61.Text = "℃";
		this.SET_PYL15.Location = new System.Drawing.Point(730, 739);
		this.SET_PYL15.Name = "SET_PYL15";
		this.SET_PYL15.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL15.TabIndex = 140;
		this.SET_PYL15.Text = "设置";
		this.SET_PYL15.UseVisualStyleBackColor = true;
		this.SET_PYL15.Click += new System.EventHandler(SET_PYL15_Click);
		this.Read_PYL15.Location = new System.Drawing.Point(650, 739);
		this.Read_PYL15.Name = "Read_PYL15";
		this.Read_PYL15.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL15.TabIndex = 137;
		this.Read_PYL15.Text = "读取";
		this.Read_PYL15.UseVisualStyleBackColor = true;
		this.Read_PYL15.Click += new System.EventHandler(Read_PYL15_Click);
		this.PYL_Temp15.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp15.Items.Add("10.0");
		this.PYL_Temp15.Items.Add("9.9");
		this.PYL_Temp15.Items.Add("9.8");
		this.PYL_Temp15.Items.Add("9.7");
		this.PYL_Temp15.Items.Add("9.6");
		this.PYL_Temp15.Items.Add("9.5");
		this.PYL_Temp15.Items.Add("9.4");
		this.PYL_Temp15.Items.Add("9.3");
		this.PYL_Temp15.Items.Add("9.2");
		this.PYL_Temp15.Items.Add("9.1");
		this.PYL_Temp15.Items.Add("9.0");
		this.PYL_Temp15.Items.Add("8.9");
		this.PYL_Temp15.Items.Add("8.8");
		this.PYL_Temp15.Items.Add("8.7");
		this.PYL_Temp15.Items.Add("8.6");
		this.PYL_Temp15.Items.Add("8.5");
		this.PYL_Temp15.Items.Add("8.4");
		this.PYL_Temp15.Items.Add("8.3");
		this.PYL_Temp15.Items.Add("8.2");
		this.PYL_Temp15.Items.Add("8.1");
		this.PYL_Temp15.Items.Add("8.0");
		this.PYL_Temp15.Items.Add("7.9");
		this.PYL_Temp15.Items.Add("7.8");
		this.PYL_Temp15.Items.Add("7.7");
		this.PYL_Temp15.Items.Add("7.6");
		this.PYL_Temp15.Items.Add("7.5");
		this.PYL_Temp15.Items.Add("7.4");
		this.PYL_Temp15.Items.Add("7.3");
		this.PYL_Temp15.Items.Add("7.2");
		this.PYL_Temp15.Items.Add("7.1");
		this.PYL_Temp15.Items.Add("7.0");
		this.PYL_Temp15.Items.Add("6.9");
		this.PYL_Temp15.Items.Add("6.8");
		this.PYL_Temp15.Items.Add("6.7");
		this.PYL_Temp15.Items.Add("6.6");
		this.PYL_Temp15.Items.Add("6.5");
		this.PYL_Temp15.Items.Add("6.4");
		this.PYL_Temp15.Items.Add("6.3");
		this.PYL_Temp15.Items.Add("6.2");
		this.PYL_Temp15.Items.Add("6.1");
		this.PYL_Temp15.Items.Add("6.0");
		this.PYL_Temp15.Items.Add("5.9");
		this.PYL_Temp15.Items.Add("5.8");
		this.PYL_Temp15.Items.Add("5.7");
		this.PYL_Temp15.Items.Add("5.6");
		this.PYL_Temp15.Items.Add("5.5");
		this.PYL_Temp15.Items.Add("5.4");
		this.PYL_Temp15.Items.Add("5.3");
		this.PYL_Temp15.Items.Add("5.2");
		this.PYL_Temp15.Items.Add("5.1");
		this.PYL_Temp15.Items.Add("5.0");
		this.PYL_Temp15.Items.Add("4.9");
		this.PYL_Temp15.Items.Add("4.8");
		this.PYL_Temp15.Items.Add("4.7");
		this.PYL_Temp15.Items.Add("4.6");
		this.PYL_Temp15.Items.Add("4.5");
		this.PYL_Temp15.Items.Add("4.4");
		this.PYL_Temp15.Items.Add("4.3");
		this.PYL_Temp15.Items.Add("4.2");
		this.PYL_Temp15.Items.Add("4.1");
		this.PYL_Temp15.Items.Add("4.0");
		this.PYL_Temp15.Items.Add("3.9");
		this.PYL_Temp15.Items.Add("3.8");
		this.PYL_Temp15.Items.Add("3.7");
		this.PYL_Temp15.Items.Add("3.6");
		this.PYL_Temp15.Items.Add("3.5");
		this.PYL_Temp15.Items.Add("3.4");
		this.PYL_Temp15.Items.Add("3.3");
		this.PYL_Temp15.Items.Add("3.2");
		this.PYL_Temp15.Items.Add("3.1");
		this.PYL_Temp15.Items.Add("3.0");
		this.PYL_Temp15.Items.Add("2.9");
		this.PYL_Temp15.Items.Add("2.8");
		this.PYL_Temp15.Items.Add("2.7");
		this.PYL_Temp15.Items.Add("2.6");
		this.PYL_Temp15.Items.Add("2.5");
		this.PYL_Temp15.Items.Add("2.4");
		this.PYL_Temp15.Items.Add("2.3");
		this.PYL_Temp15.Items.Add("2.2");
		this.PYL_Temp15.Items.Add("2.1");
		this.PYL_Temp15.Items.Add("2.0");
		this.PYL_Temp15.Items.Add("1.9");
		this.PYL_Temp15.Items.Add("1.8");
		this.PYL_Temp15.Items.Add("1.7");
		this.PYL_Temp15.Items.Add("1.6");
		this.PYL_Temp15.Items.Add("1.5");
		this.PYL_Temp15.Items.Add("1.4");
		this.PYL_Temp15.Items.Add("1.3");
		this.PYL_Temp15.Items.Add("1.2");
		this.PYL_Temp15.Items.Add("1.1");
		this.PYL_Temp15.Items.Add("1.0");
		this.PYL_Temp15.Items.Add("0.9");
		this.PYL_Temp15.Items.Add("0.8");
		this.PYL_Temp15.Items.Add("0.7");
		this.PYL_Temp15.Items.Add("0.6");
		this.PYL_Temp15.Items.Add("0.5");
		this.PYL_Temp15.Items.Add("0.4");
		this.PYL_Temp15.Items.Add("0.3");
		this.PYL_Temp15.Items.Add("0.2");
		this.PYL_Temp15.Items.Add("0.1");
		this.PYL_Temp15.Items.Add("0.0");
		this.PYL_Temp15.Items.Add("-0.1");
		this.PYL_Temp15.Items.Add("-0.2");
		this.PYL_Temp15.Items.Add("-0.3");
		this.PYL_Temp15.Items.Add("-0.4");
		this.PYL_Temp15.Items.Add("-0.5");
		this.PYL_Temp15.Items.Add("-0.6");
		this.PYL_Temp15.Items.Add("-0.7");
		this.PYL_Temp15.Items.Add("-0.8");
		this.PYL_Temp15.Items.Add("-0.9");
		this.PYL_Temp15.Items.Add("-1.0");
		this.PYL_Temp15.Items.Add("-1.1");
		this.PYL_Temp15.Items.Add("-1.2");
		this.PYL_Temp15.Items.Add("-1.3");
		this.PYL_Temp15.Items.Add("-1.4");
		this.PYL_Temp15.Items.Add("-1.5");
		this.PYL_Temp15.Items.Add("-1.6");
		this.PYL_Temp15.Items.Add("-1.7");
		this.PYL_Temp15.Items.Add("-1.8");
		this.PYL_Temp15.Items.Add("-1.9");
		this.PYL_Temp15.Items.Add("-2.0");
		this.PYL_Temp15.Items.Add("-2.1");
		this.PYL_Temp15.Items.Add("-2.2");
		this.PYL_Temp15.Items.Add("-2.3");
		this.PYL_Temp15.Items.Add("-2.4");
		this.PYL_Temp15.Items.Add("-2.5");
		this.PYL_Temp15.Items.Add("-2.6");
		this.PYL_Temp15.Items.Add("-2.7");
		this.PYL_Temp15.Items.Add("-2.8");
		this.PYL_Temp15.Items.Add("-2.9");
		this.PYL_Temp15.Items.Add("-3.0");
		this.PYL_Temp15.Items.Add("-3.1");
		this.PYL_Temp15.Items.Add("-3.2");
		this.PYL_Temp15.Items.Add("-3.3");
		this.PYL_Temp15.Items.Add("-3.4");
		this.PYL_Temp15.Items.Add("-3.5");
		this.PYL_Temp15.Items.Add("-3.6");
		this.PYL_Temp15.Items.Add("-3.7");
		this.PYL_Temp15.Items.Add("-3.8");
		this.PYL_Temp15.Items.Add("-3.9");
		this.PYL_Temp15.Items.Add("-4.0");
		this.PYL_Temp15.Items.Add("-4.1");
		this.PYL_Temp15.Items.Add("-4.2");
		this.PYL_Temp15.Items.Add("-4.3");
		this.PYL_Temp15.Items.Add("-4.4");
		this.PYL_Temp15.Items.Add("-4.5");
		this.PYL_Temp15.Items.Add("-4.6");
		this.PYL_Temp15.Items.Add("-4.7");
		this.PYL_Temp15.Items.Add("-4.8");
		this.PYL_Temp15.Items.Add("-4.9");
		this.PYL_Temp15.Items.Add("-5.0");
		this.PYL_Temp15.Items.Add("-5.1");
		this.PYL_Temp15.Items.Add("-5.2");
		this.PYL_Temp15.Items.Add("-5.3");
		this.PYL_Temp15.Items.Add("-5.4");
		this.PYL_Temp15.Items.Add("-5.5");
		this.PYL_Temp15.Items.Add("-5.6");
		this.PYL_Temp15.Items.Add("-5.7");
		this.PYL_Temp15.Items.Add("-5.8");
		this.PYL_Temp15.Items.Add("-5.9");
		this.PYL_Temp15.Items.Add("-6.0");
		this.PYL_Temp15.Items.Add("-6.1");
		this.PYL_Temp15.Items.Add("-6.2");
		this.PYL_Temp15.Items.Add("-6.3");
		this.PYL_Temp15.Items.Add("-6.4");
		this.PYL_Temp15.Items.Add("-6.5");
		this.PYL_Temp15.Items.Add("-6.6");
		this.PYL_Temp15.Items.Add("-6.7");
		this.PYL_Temp15.Items.Add("-6.8");
		this.PYL_Temp15.Items.Add("-6.9");
		this.PYL_Temp15.Items.Add("-7.0");
		this.PYL_Temp15.Items.Add("-7.1");
		this.PYL_Temp15.Items.Add("-7.2");
		this.PYL_Temp15.Items.Add("-7.3");
		this.PYL_Temp15.Items.Add("-7.4");
		this.PYL_Temp15.Items.Add("-7.5");
		this.PYL_Temp15.Items.Add("-7.6");
		this.PYL_Temp15.Items.Add("-7.7");
		this.PYL_Temp15.Items.Add("-7.8");
		this.PYL_Temp15.Items.Add("-7.9");
		this.PYL_Temp15.Items.Add("-8.0");
		this.PYL_Temp15.Items.Add("-8.1");
		this.PYL_Temp15.Items.Add("-8.2");
		this.PYL_Temp15.Items.Add("-8.3");
		this.PYL_Temp15.Items.Add("-8.4");
		this.PYL_Temp15.Items.Add("-8.5");
		this.PYL_Temp15.Items.Add("-8.6");
		this.PYL_Temp15.Items.Add("-8.7");
		this.PYL_Temp15.Items.Add("-8.8");
		this.PYL_Temp15.Items.Add("-8.9");
		this.PYL_Temp15.Items.Add("-9.0");
		this.PYL_Temp15.Items.Add("-9.1");
		this.PYL_Temp15.Items.Add("-9.2");
		this.PYL_Temp15.Items.Add("-9.3");
		this.PYL_Temp15.Items.Add("-9.4");
		this.PYL_Temp15.Items.Add("-9.5");
		this.PYL_Temp15.Items.Add("-9.6");
		this.PYL_Temp15.Items.Add("-9.7");
		this.PYL_Temp15.Items.Add("-9.8");
		this.PYL_Temp15.Items.Add("-9.9");
		this.PYL_Temp15.Items.Add("-10.0");
		this.PYL_Temp15.Items.Add("-10.1");
		this.PYL_Temp15.Items.Add("-10.2");
		this.PYL_Temp15.Items.Add("-10.3");
		this.PYL_Temp15.Items.Add("-10.4");
		this.PYL_Temp15.Items.Add("-10.5");
		this.PYL_Temp15.Items.Add("-10.6");
		this.PYL_Temp15.Items.Add("-10.7");
		this.PYL_Temp15.Items.Add("-10.8");
		this.PYL_Temp15.Items.Add("-10.9");
		this.PYL_Temp15.Items.Add("-11.0");
		this.PYL_Temp15.Items.Add("-11.1");
		this.PYL_Temp15.Items.Add("-11.2");
		this.PYL_Temp15.Items.Add("-11.3");
		this.PYL_Temp15.Items.Add("-11.4");
		this.PYL_Temp15.Items.Add("-11.5");
		this.PYL_Temp15.Items.Add("-11.6");
		this.PYL_Temp15.Items.Add("-11.7");
		this.PYL_Temp15.Items.Add("-11.8");
		this.PYL_Temp15.Items.Add("-1.9");
		this.PYL_Temp15.Items.Add("-12.0");
		this.PYL_Temp15.Items.Add("-12.1");
		this.PYL_Temp15.Items.Add("-12.2");
		this.PYL_Temp15.Items.Add("-12.3");
		this.PYL_Temp15.Items.Add("-12.4");
		this.PYL_Temp15.Items.Add("-12.5");
		this.PYL_Temp15.Items.Add("-12.6");
		this.PYL_Temp15.Items.Add("-12.7");
		this.PYL_Temp15.Items.Add("-12.8");
		this.PYL_Temp15.Items.Add("-12.9");
		this.PYL_Temp15.Items.Add("-13.0");
		this.PYL_Temp15.Items.Add("-13.1");
		this.PYL_Temp15.Items.Add("-13.2");
		this.PYL_Temp15.Items.Add("-13.3");
		this.PYL_Temp15.Items.Add("-13.4");
		this.PYL_Temp15.Items.Add("-13.5");
		this.PYL_Temp15.Items.Add("-13.6");
		this.PYL_Temp15.Items.Add("-13.7");
		this.PYL_Temp15.Items.Add("-13.8");
		this.PYL_Temp15.Items.Add("-13.9");
		this.PYL_Temp15.Items.Add("-14.0");
		this.PYL_Temp15.Items.Add("-14.1");
		this.PYL_Temp15.Items.Add("-14.2");
		this.PYL_Temp15.Items.Add("-14.3");
		this.PYL_Temp15.Items.Add("-14.4");
		this.PYL_Temp15.Items.Add("-14.5");
		this.PYL_Temp15.Items.Add("-14.6");
		this.PYL_Temp15.Items.Add("-14.7");
		this.PYL_Temp15.Items.Add("-14.8");
		this.PYL_Temp15.Items.Add("-14.9");
		this.PYL_Temp15.Items.Add("-15.0");
		this.PYL_Temp15.Items.Add("-15.1");
		this.PYL_Temp15.Items.Add("-15.2");
		this.PYL_Temp15.Items.Add("-15.3");
		this.PYL_Temp15.Items.Add("-15.4");
		this.PYL_Temp15.Items.Add("-15.5");
		this.PYL_Temp15.Items.Add("-15.6");
		this.PYL_Temp15.Items.Add("-15.7");
		this.PYL_Temp15.Items.Add("-15.8");
		this.PYL_Temp15.Items.Add("-15.9");
		this.PYL_Temp15.Items.Add("-16.0");
		this.PYL_Temp15.Items.Add("-16.1");
		this.PYL_Temp15.Items.Add("-16.2");
		this.PYL_Temp15.Items.Add("-16.3");
		this.PYL_Temp15.Items.Add("-16.4");
		this.PYL_Temp15.Items.Add("-16.5");
		this.PYL_Temp15.Items.Add("-16.6");
		this.PYL_Temp15.Items.Add("-16.7");
		this.PYL_Temp15.Items.Add("-16.8");
		this.PYL_Temp15.Items.Add("-16.9");
		this.PYL_Temp15.Items.Add("-17.0");
		this.PYL_Temp15.Items.Add("-17.1");
		this.PYL_Temp15.Items.Add("-17.2");
		this.PYL_Temp15.Items.Add("-17.3");
		this.PYL_Temp15.Items.Add("-17.4");
		this.PYL_Temp15.Items.Add("-17.5");
		this.PYL_Temp15.Items.Add("-17.6");
		this.PYL_Temp15.Items.Add("-17.7");
		this.PYL_Temp15.Items.Add("-17.8");
		this.PYL_Temp15.Items.Add("-17.9");
		this.PYL_Temp15.Items.Add("-18.0");
		this.PYL_Temp15.Items.Add("-18.1");
		this.PYL_Temp15.Items.Add("-18.2");
		this.PYL_Temp15.Items.Add("-18.3");
		this.PYL_Temp15.Items.Add("-18.4");
		this.PYL_Temp15.Items.Add("-18.5");
		this.PYL_Temp15.Items.Add("-18.6");
		this.PYL_Temp15.Items.Add("-18.7");
		this.PYL_Temp15.Items.Add("-18.8");
		this.PYL_Temp15.Items.Add("-18.9");
		this.PYL_Temp15.Items.Add("-19.0");
		this.PYL_Temp15.Items.Add("-19.1");
		this.PYL_Temp15.Items.Add("-19.2");
		this.PYL_Temp15.Items.Add("-19.3");
		this.PYL_Temp15.Items.Add("-19.4");
		this.PYL_Temp15.Items.Add("-19.5");
		this.PYL_Temp15.Items.Add("-19.6");
		this.PYL_Temp15.Items.Add("-19.7");
		this.PYL_Temp15.Items.Add("-19.8");
		this.PYL_Temp15.Items.Add("-19.9");
		this.PYL_Temp15.Items.Add("-20.0");
		this.PYL_Temp15.Location = new System.Drawing.Point(543, 739);
		this.PYL_Temp15.Name = "PYL_Temp15";
		this.PYL_Temp15.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp15.TabIndex = 139;
		this.PYL_Temp15.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label62.AutoSize = true;
		this.label62.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label62.Location = new System.Drawing.Point(429, 741);
		this.label62.Name = "label62";
		this.label62.Size = new System.Drawing.Size(124, 21);
		this.label62.TabIndex = 138;
		this.label62.Text = "第15路偏移量：";
		this.label63.AutoSize = true;
		this.label63.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label63.Location = new System.Drawing.Point(605, 704);
		this.label63.Name = "label63";
		this.label63.Size = new System.Drawing.Size(26, 22);
		this.label63.TabIndex = 136;
		this.label63.Text = "℃";
		this.SET_PYL14.Location = new System.Drawing.Point(730, 700);
		this.SET_PYL14.Name = "SET_PYL14";
		this.SET_PYL14.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL14.TabIndex = 135;
		this.SET_PYL14.Text = "设置";
		this.SET_PYL14.UseVisualStyleBackColor = true;
		this.SET_PYL14.Click += new System.EventHandler(SET_PYL14_Click);
		this.Read_PYL14.Location = new System.Drawing.Point(650, 700);
		this.Read_PYL14.Name = "Read_PYL14";
		this.Read_PYL14.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL14.TabIndex = 132;
		this.Read_PYL14.Text = "读取";
		this.Read_PYL14.UseVisualStyleBackColor = true;
		this.Read_PYL14.Click += new System.EventHandler(Read_PYL14_Click);
		this.PYL_Temp14.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp14.Items.Add("10.0");
		this.PYL_Temp14.Items.Add("9.9");
		this.PYL_Temp14.Items.Add("9.8");
		this.PYL_Temp14.Items.Add("9.7");
		this.PYL_Temp14.Items.Add("9.6");
		this.PYL_Temp14.Items.Add("9.5");
		this.PYL_Temp14.Items.Add("9.4");
		this.PYL_Temp14.Items.Add("9.3");
		this.PYL_Temp14.Items.Add("9.2");
		this.PYL_Temp14.Items.Add("9.1");
		this.PYL_Temp14.Items.Add("9.0");
		this.PYL_Temp14.Items.Add("8.9");
		this.PYL_Temp14.Items.Add("8.8");
		this.PYL_Temp14.Items.Add("8.7");
		this.PYL_Temp14.Items.Add("8.6");
		this.PYL_Temp14.Items.Add("8.5");
		this.PYL_Temp14.Items.Add("8.4");
		this.PYL_Temp14.Items.Add("8.3");
		this.PYL_Temp14.Items.Add("8.2");
		this.PYL_Temp14.Items.Add("8.1");
		this.PYL_Temp14.Items.Add("8.0");
		this.PYL_Temp14.Items.Add("7.9");
		this.PYL_Temp14.Items.Add("7.8");
		this.PYL_Temp14.Items.Add("7.7");
		this.PYL_Temp14.Items.Add("7.6");
		this.PYL_Temp14.Items.Add("7.5");
		this.PYL_Temp14.Items.Add("7.4");
		this.PYL_Temp14.Items.Add("7.3");
		this.PYL_Temp14.Items.Add("7.2");
		this.PYL_Temp14.Items.Add("7.1");
		this.PYL_Temp14.Items.Add("7.0");
		this.PYL_Temp14.Items.Add("6.9");
		this.PYL_Temp14.Items.Add("6.8");
		this.PYL_Temp14.Items.Add("6.7");
		this.PYL_Temp14.Items.Add("6.6");
		this.PYL_Temp14.Items.Add("6.5");
		this.PYL_Temp14.Items.Add("6.4");
		this.PYL_Temp14.Items.Add("6.3");
		this.PYL_Temp14.Items.Add("6.2");
		this.PYL_Temp14.Items.Add("6.1");
		this.PYL_Temp14.Items.Add("6.0");
		this.PYL_Temp14.Items.Add("5.9");
		this.PYL_Temp14.Items.Add("5.8");
		this.PYL_Temp14.Items.Add("5.7");
		this.PYL_Temp14.Items.Add("5.6");
		this.PYL_Temp14.Items.Add("5.5");
		this.PYL_Temp14.Items.Add("5.4");
		this.PYL_Temp14.Items.Add("5.3");
		this.PYL_Temp14.Items.Add("5.2");
		this.PYL_Temp14.Items.Add("5.1");
		this.PYL_Temp14.Items.Add("5.0");
		this.PYL_Temp14.Items.Add("4.9");
		this.PYL_Temp14.Items.Add("4.8");
		this.PYL_Temp14.Items.Add("4.7");
		this.PYL_Temp14.Items.Add("4.6");
		this.PYL_Temp14.Items.Add("4.5");
		this.PYL_Temp14.Items.Add("4.4");
		this.PYL_Temp14.Items.Add("4.3");
		this.PYL_Temp14.Items.Add("4.2");
		this.PYL_Temp14.Items.Add("4.1");
		this.PYL_Temp14.Items.Add("4.0");
		this.PYL_Temp14.Items.Add("3.9");
		this.PYL_Temp14.Items.Add("3.8");
		this.PYL_Temp14.Items.Add("3.7");
		this.PYL_Temp14.Items.Add("3.6");
		this.PYL_Temp14.Items.Add("3.5");
		this.PYL_Temp14.Items.Add("3.4");
		this.PYL_Temp14.Items.Add("3.3");
		this.PYL_Temp14.Items.Add("3.2");
		this.PYL_Temp14.Items.Add("3.1");
		this.PYL_Temp14.Items.Add("3.0");
		this.PYL_Temp14.Items.Add("2.9");
		this.PYL_Temp14.Items.Add("2.8");
		this.PYL_Temp14.Items.Add("2.7");
		this.PYL_Temp14.Items.Add("2.6");
		this.PYL_Temp14.Items.Add("2.5");
		this.PYL_Temp14.Items.Add("2.4");
		this.PYL_Temp14.Items.Add("2.3");
		this.PYL_Temp14.Items.Add("2.2");
		this.PYL_Temp14.Items.Add("2.1");
		this.PYL_Temp14.Items.Add("2.0");
		this.PYL_Temp14.Items.Add("1.9");
		this.PYL_Temp14.Items.Add("1.8");
		this.PYL_Temp14.Items.Add("1.7");
		this.PYL_Temp14.Items.Add("1.6");
		this.PYL_Temp14.Items.Add("1.5");
		this.PYL_Temp14.Items.Add("1.4");
		this.PYL_Temp14.Items.Add("1.3");
		this.PYL_Temp14.Items.Add("1.2");
		this.PYL_Temp14.Items.Add("1.1");
		this.PYL_Temp14.Items.Add("1.0");
		this.PYL_Temp14.Items.Add("0.9");
		this.PYL_Temp14.Items.Add("0.8");
		this.PYL_Temp14.Items.Add("0.7");
		this.PYL_Temp14.Items.Add("0.6");
		this.PYL_Temp14.Items.Add("0.5");
		this.PYL_Temp14.Items.Add("0.4");
		this.PYL_Temp14.Items.Add("0.3");
		this.PYL_Temp14.Items.Add("0.2");
		this.PYL_Temp14.Items.Add("0.1");
		this.PYL_Temp14.Items.Add("0.0");
		this.PYL_Temp14.Items.Add("-0.1");
		this.PYL_Temp14.Items.Add("-0.2");
		this.PYL_Temp14.Items.Add("-0.3");
		this.PYL_Temp14.Items.Add("-0.4");
		this.PYL_Temp14.Items.Add("-0.5");
		this.PYL_Temp14.Items.Add("-0.6");
		this.PYL_Temp14.Items.Add("-0.7");
		this.PYL_Temp14.Items.Add("-0.8");
		this.PYL_Temp14.Items.Add("-0.9");
		this.PYL_Temp14.Items.Add("-1.0");
		this.PYL_Temp14.Items.Add("-1.1");
		this.PYL_Temp14.Items.Add("-1.2");
		this.PYL_Temp14.Items.Add("-1.3");
		this.PYL_Temp14.Items.Add("-1.4");
		this.PYL_Temp14.Items.Add("-1.5");
		this.PYL_Temp14.Items.Add("-1.6");
		this.PYL_Temp14.Items.Add("-1.7");
		this.PYL_Temp14.Items.Add("-1.8");
		this.PYL_Temp14.Items.Add("-1.9");
		this.PYL_Temp14.Items.Add("-2.0");
		this.PYL_Temp14.Items.Add("-2.1");
		this.PYL_Temp14.Items.Add("-2.2");
		this.PYL_Temp14.Items.Add("-2.3");
		this.PYL_Temp14.Items.Add("-2.4");
		this.PYL_Temp14.Items.Add("-2.5");
		this.PYL_Temp14.Items.Add("-2.6");
		this.PYL_Temp14.Items.Add("-2.7");
		this.PYL_Temp14.Items.Add("-2.8");
		this.PYL_Temp14.Items.Add("-2.9");
		this.PYL_Temp14.Items.Add("-3.0");
		this.PYL_Temp14.Items.Add("-3.1");
		this.PYL_Temp14.Items.Add("-3.2");
		this.PYL_Temp14.Items.Add("-3.3");
		this.PYL_Temp14.Items.Add("-3.4");
		this.PYL_Temp14.Items.Add("-3.5");
		this.PYL_Temp14.Items.Add("-3.6");
		this.PYL_Temp14.Items.Add("-3.7");
		this.PYL_Temp14.Items.Add("-3.8");
		this.PYL_Temp14.Items.Add("-3.9");
		this.PYL_Temp14.Items.Add("-4.0");
		this.PYL_Temp14.Items.Add("-4.1");
		this.PYL_Temp14.Items.Add("-4.2");
		this.PYL_Temp14.Items.Add("-4.3");
		this.PYL_Temp14.Items.Add("-4.4");
		this.PYL_Temp14.Items.Add("-4.5");
		this.PYL_Temp14.Items.Add("-4.6");
		this.PYL_Temp14.Items.Add("-4.7");
		this.PYL_Temp14.Items.Add("-4.8");
		this.PYL_Temp14.Items.Add("-4.9");
		this.PYL_Temp14.Items.Add("-5.0");
		this.PYL_Temp14.Items.Add("-5.1");
		this.PYL_Temp14.Items.Add("-5.2");
		this.PYL_Temp14.Items.Add("-5.3");
		this.PYL_Temp14.Items.Add("-5.4");
		this.PYL_Temp14.Items.Add("-5.5");
		this.PYL_Temp14.Items.Add("-5.6");
		this.PYL_Temp14.Items.Add("-5.7");
		this.PYL_Temp14.Items.Add("-5.8");
		this.PYL_Temp14.Items.Add("-5.9");
		this.PYL_Temp14.Items.Add("-6.0");
		this.PYL_Temp14.Items.Add("-6.1");
		this.PYL_Temp14.Items.Add("-6.2");
		this.PYL_Temp14.Items.Add("-6.3");
		this.PYL_Temp14.Items.Add("-6.4");
		this.PYL_Temp14.Items.Add("-6.5");
		this.PYL_Temp14.Items.Add("-6.6");
		this.PYL_Temp14.Items.Add("-6.7");
		this.PYL_Temp14.Items.Add("-6.8");
		this.PYL_Temp14.Items.Add("-6.9");
		this.PYL_Temp14.Items.Add("-7.0");
		this.PYL_Temp14.Items.Add("-7.1");
		this.PYL_Temp14.Items.Add("-7.2");
		this.PYL_Temp14.Items.Add("-7.3");
		this.PYL_Temp14.Items.Add("-7.4");
		this.PYL_Temp14.Items.Add("-7.5");
		this.PYL_Temp14.Items.Add("-7.6");
		this.PYL_Temp14.Items.Add("-7.7");
		this.PYL_Temp14.Items.Add("-7.8");
		this.PYL_Temp14.Items.Add("-7.9");
		this.PYL_Temp14.Items.Add("-8.0");
		this.PYL_Temp14.Items.Add("-8.1");
		this.PYL_Temp14.Items.Add("-8.2");
		this.PYL_Temp14.Items.Add("-8.3");
		this.PYL_Temp14.Items.Add("-8.4");
		this.PYL_Temp14.Items.Add("-8.5");
		this.PYL_Temp14.Items.Add("-8.6");
		this.PYL_Temp14.Items.Add("-8.7");
		this.PYL_Temp14.Items.Add("-8.8");
		this.PYL_Temp14.Items.Add("-8.9");
		this.PYL_Temp14.Items.Add("-9.0");
		this.PYL_Temp14.Items.Add("-9.1");
		this.PYL_Temp14.Items.Add("-9.2");
		this.PYL_Temp14.Items.Add("-9.3");
		this.PYL_Temp14.Items.Add("-9.4");
		this.PYL_Temp14.Items.Add("-9.5");
		this.PYL_Temp14.Items.Add("-9.6");
		this.PYL_Temp14.Items.Add("-9.7");
		this.PYL_Temp14.Items.Add("-9.8");
		this.PYL_Temp14.Items.Add("-9.9");
		this.PYL_Temp14.Items.Add("-10.0");
		this.PYL_Temp14.Items.Add("-10.1");
		this.PYL_Temp14.Items.Add("-10.2");
		this.PYL_Temp14.Items.Add("-10.3");
		this.PYL_Temp14.Items.Add("-10.4");
		this.PYL_Temp14.Items.Add("-10.5");
		this.PYL_Temp14.Items.Add("-10.6");
		this.PYL_Temp14.Items.Add("-10.7");
		this.PYL_Temp14.Items.Add("-10.8");
		this.PYL_Temp14.Items.Add("-10.9");
		this.PYL_Temp14.Items.Add("-11.0");
		this.PYL_Temp14.Items.Add("-11.1");
		this.PYL_Temp14.Items.Add("-11.2");
		this.PYL_Temp14.Items.Add("-11.3");
		this.PYL_Temp14.Items.Add("-11.4");
		this.PYL_Temp14.Items.Add("-11.5");
		this.PYL_Temp14.Items.Add("-11.6");
		this.PYL_Temp14.Items.Add("-11.7");
		this.PYL_Temp14.Items.Add("-11.8");
		this.PYL_Temp14.Items.Add("-1.9");
		this.PYL_Temp14.Items.Add("-12.0");
		this.PYL_Temp14.Items.Add("-12.1");
		this.PYL_Temp14.Items.Add("-12.2");
		this.PYL_Temp14.Items.Add("-12.3");
		this.PYL_Temp14.Items.Add("-12.4");
		this.PYL_Temp14.Items.Add("-12.5");
		this.PYL_Temp14.Items.Add("-12.6");
		this.PYL_Temp14.Items.Add("-12.7");
		this.PYL_Temp14.Items.Add("-12.8");
		this.PYL_Temp14.Items.Add("-12.9");
		this.PYL_Temp14.Items.Add("-13.0");
		this.PYL_Temp14.Items.Add("-13.1");
		this.PYL_Temp14.Items.Add("-13.2");
		this.PYL_Temp14.Items.Add("-13.3");
		this.PYL_Temp14.Items.Add("-13.4");
		this.PYL_Temp14.Items.Add("-13.5");
		this.PYL_Temp14.Items.Add("-13.6");
		this.PYL_Temp14.Items.Add("-13.7");
		this.PYL_Temp14.Items.Add("-13.8");
		this.PYL_Temp14.Items.Add("-13.9");
		this.PYL_Temp14.Items.Add("-14.0");
		this.PYL_Temp14.Items.Add("-14.1");
		this.PYL_Temp14.Items.Add("-14.2");
		this.PYL_Temp14.Items.Add("-14.3");
		this.PYL_Temp14.Items.Add("-14.4");
		this.PYL_Temp14.Items.Add("-14.5");
		this.PYL_Temp14.Items.Add("-14.6");
		this.PYL_Temp14.Items.Add("-14.7");
		this.PYL_Temp14.Items.Add("-14.8");
		this.PYL_Temp14.Items.Add("-14.9");
		this.PYL_Temp14.Items.Add("-15.0");
		this.PYL_Temp14.Items.Add("-15.1");
		this.PYL_Temp14.Items.Add("-15.2");
		this.PYL_Temp14.Items.Add("-15.3");
		this.PYL_Temp14.Items.Add("-15.4");
		this.PYL_Temp14.Items.Add("-15.5");
		this.PYL_Temp14.Items.Add("-15.6");
		this.PYL_Temp14.Items.Add("-15.7");
		this.PYL_Temp14.Items.Add("-15.8");
		this.PYL_Temp14.Items.Add("-15.9");
		this.PYL_Temp14.Items.Add("-16.0");
		this.PYL_Temp14.Items.Add("-16.1");
		this.PYL_Temp14.Items.Add("-16.2");
		this.PYL_Temp14.Items.Add("-16.3");
		this.PYL_Temp14.Items.Add("-16.4");
		this.PYL_Temp14.Items.Add("-16.5");
		this.PYL_Temp14.Items.Add("-16.6");
		this.PYL_Temp14.Items.Add("-16.7");
		this.PYL_Temp14.Items.Add("-16.8");
		this.PYL_Temp14.Items.Add("-16.9");
		this.PYL_Temp14.Items.Add("-17.0");
		this.PYL_Temp14.Items.Add("-17.1");
		this.PYL_Temp14.Items.Add("-17.2");
		this.PYL_Temp14.Items.Add("-17.3");
		this.PYL_Temp14.Items.Add("-17.4");
		this.PYL_Temp14.Items.Add("-17.5");
		this.PYL_Temp14.Items.Add("-17.6");
		this.PYL_Temp14.Items.Add("-17.7");
		this.PYL_Temp14.Items.Add("-17.8");
		this.PYL_Temp14.Items.Add("-17.9");
		this.PYL_Temp14.Items.Add("-18.0");
		this.PYL_Temp14.Items.Add("-18.1");
		this.PYL_Temp14.Items.Add("-18.2");
		this.PYL_Temp14.Items.Add("-18.3");
		this.PYL_Temp14.Items.Add("-18.4");
		this.PYL_Temp14.Items.Add("-18.5");
		this.PYL_Temp14.Items.Add("-18.6");
		this.PYL_Temp14.Items.Add("-18.7");
		this.PYL_Temp14.Items.Add("-18.8");
		this.PYL_Temp14.Items.Add("-18.9");
		this.PYL_Temp14.Items.Add("-19.0");
		this.PYL_Temp14.Items.Add("-19.1");
		this.PYL_Temp14.Items.Add("-19.2");
		this.PYL_Temp14.Items.Add("-19.3");
		this.PYL_Temp14.Items.Add("-19.4");
		this.PYL_Temp14.Items.Add("-19.5");
		this.PYL_Temp14.Items.Add("-19.6");
		this.PYL_Temp14.Items.Add("-19.7");
		this.PYL_Temp14.Items.Add("-19.8");
		this.PYL_Temp14.Items.Add("-19.9");
		this.PYL_Temp14.Items.Add("-20.0");
		this.PYL_Temp14.Location = new System.Drawing.Point(543, 700);
		this.PYL_Temp14.Name = "PYL_Temp14";
		this.PYL_Temp14.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp14.TabIndex = 134;
		this.PYL_Temp14.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label64.AutoSize = true;
		this.label64.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label64.Location = new System.Drawing.Point(429, 702);
		this.label64.Name = "label64";
		this.label64.Size = new System.Drawing.Size(124, 21);
		this.label64.TabIndex = 133;
		this.label64.Text = "第14路偏移量：";
		this.label65.AutoSize = true;
		this.label65.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label65.Location = new System.Drawing.Point(605, 663);
		this.label65.Name = "label65";
		this.label65.Size = new System.Drawing.Size(26, 22);
		this.label65.TabIndex = 131;
		this.label65.Text = "℃";
		this.SET_PYL13.Location = new System.Drawing.Point(730, 659);
		this.SET_PYL13.Name = "SET_PYL13";
		this.SET_PYL13.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL13.TabIndex = 130;
		this.SET_PYL13.Text = "设置";
		this.SET_PYL13.UseVisualStyleBackColor = true;
		this.SET_PYL13.Click += new System.EventHandler(SET_PYL13_Click);
		this.Read_PYL13.Location = new System.Drawing.Point(650, 659);
		this.Read_PYL13.Name = "Read_PYL13";
		this.Read_PYL13.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL13.TabIndex = 127;
		this.Read_PYL13.Text = "读取";
		this.Read_PYL13.UseVisualStyleBackColor = true;
		this.Read_PYL13.Click += new System.EventHandler(Read_PYL13_Click);
		this.PYL_Temp13.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp13.Items.Add("10.0");
		this.PYL_Temp13.Items.Add("9.9");
		this.PYL_Temp13.Items.Add("9.8");
		this.PYL_Temp13.Items.Add("9.7");
		this.PYL_Temp13.Items.Add("9.6");
		this.PYL_Temp13.Items.Add("9.5");
		this.PYL_Temp13.Items.Add("9.4");
		this.PYL_Temp13.Items.Add("9.3");
		this.PYL_Temp13.Items.Add("9.2");
		this.PYL_Temp13.Items.Add("9.1");
		this.PYL_Temp13.Items.Add("9.0");
		this.PYL_Temp13.Items.Add("8.9");
		this.PYL_Temp13.Items.Add("8.8");
		this.PYL_Temp13.Items.Add("8.7");
		this.PYL_Temp13.Items.Add("8.6");
		this.PYL_Temp13.Items.Add("8.5");
		this.PYL_Temp13.Items.Add("8.4");
		this.PYL_Temp13.Items.Add("8.3");
		this.PYL_Temp13.Items.Add("8.2");
		this.PYL_Temp13.Items.Add("8.1");
		this.PYL_Temp13.Items.Add("8.0");
		this.PYL_Temp13.Items.Add("7.9");
		this.PYL_Temp13.Items.Add("7.8");
		this.PYL_Temp13.Items.Add("7.7");
		this.PYL_Temp13.Items.Add("7.6");
		this.PYL_Temp13.Items.Add("7.5");
		this.PYL_Temp13.Items.Add("7.4");
		this.PYL_Temp13.Items.Add("7.3");
		this.PYL_Temp13.Items.Add("7.2");
		this.PYL_Temp13.Items.Add("7.1");
		this.PYL_Temp13.Items.Add("7.0");
		this.PYL_Temp13.Items.Add("6.9");
		this.PYL_Temp13.Items.Add("6.8");
		this.PYL_Temp13.Items.Add("6.7");
		this.PYL_Temp13.Items.Add("6.6");
		this.PYL_Temp13.Items.Add("6.5");
		this.PYL_Temp13.Items.Add("6.4");
		this.PYL_Temp13.Items.Add("6.3");
		this.PYL_Temp13.Items.Add("6.2");
		this.PYL_Temp13.Items.Add("6.1");
		this.PYL_Temp13.Items.Add("6.0");
		this.PYL_Temp13.Items.Add("5.9");
		this.PYL_Temp13.Items.Add("5.8");
		this.PYL_Temp13.Items.Add("5.7");
		this.PYL_Temp13.Items.Add("5.6");
		this.PYL_Temp13.Items.Add("5.5");
		this.PYL_Temp13.Items.Add("5.4");
		this.PYL_Temp13.Items.Add("5.3");
		this.PYL_Temp13.Items.Add("5.2");
		this.PYL_Temp13.Items.Add("5.1");
		this.PYL_Temp13.Items.Add("5.0");
		this.PYL_Temp13.Items.Add("4.9");
		this.PYL_Temp13.Items.Add("4.8");
		this.PYL_Temp13.Items.Add("4.7");
		this.PYL_Temp13.Items.Add("4.6");
		this.PYL_Temp13.Items.Add("4.5");
		this.PYL_Temp13.Items.Add("4.4");
		this.PYL_Temp13.Items.Add("4.3");
		this.PYL_Temp13.Items.Add("4.2");
		this.PYL_Temp13.Items.Add("4.1");
		this.PYL_Temp13.Items.Add("4.0");
		this.PYL_Temp13.Items.Add("3.9");
		this.PYL_Temp13.Items.Add("3.8");
		this.PYL_Temp13.Items.Add("3.7");
		this.PYL_Temp13.Items.Add("3.6");
		this.PYL_Temp13.Items.Add("3.5");
		this.PYL_Temp13.Items.Add("3.4");
		this.PYL_Temp13.Items.Add("3.3");
		this.PYL_Temp13.Items.Add("3.2");
		this.PYL_Temp13.Items.Add("3.1");
		this.PYL_Temp13.Items.Add("3.0");
		this.PYL_Temp13.Items.Add("2.9");
		this.PYL_Temp13.Items.Add("2.8");
		this.PYL_Temp13.Items.Add("2.7");
		this.PYL_Temp13.Items.Add("2.6");
		this.PYL_Temp13.Items.Add("2.5");
		this.PYL_Temp13.Items.Add("2.4");
		this.PYL_Temp13.Items.Add("2.3");
		this.PYL_Temp13.Items.Add("2.2");
		this.PYL_Temp13.Items.Add("2.1");
		this.PYL_Temp13.Items.Add("2.0");
		this.PYL_Temp13.Items.Add("1.9");
		this.PYL_Temp13.Items.Add("1.8");
		this.PYL_Temp13.Items.Add("1.7");
		this.PYL_Temp13.Items.Add("1.6");
		this.PYL_Temp13.Items.Add("1.5");
		this.PYL_Temp13.Items.Add("1.4");
		this.PYL_Temp13.Items.Add("1.3");
		this.PYL_Temp13.Items.Add("1.2");
		this.PYL_Temp13.Items.Add("1.1");
		this.PYL_Temp13.Items.Add("1.0");
		this.PYL_Temp13.Items.Add("0.9");
		this.PYL_Temp13.Items.Add("0.8");
		this.PYL_Temp13.Items.Add("0.7");
		this.PYL_Temp13.Items.Add("0.6");
		this.PYL_Temp13.Items.Add("0.5");
		this.PYL_Temp13.Items.Add("0.4");
		this.PYL_Temp13.Items.Add("0.3");
		this.PYL_Temp13.Items.Add("0.2");
		this.PYL_Temp13.Items.Add("0.1");
		this.PYL_Temp13.Items.Add("0.0");
		this.PYL_Temp13.Items.Add("-0.1");
		this.PYL_Temp13.Items.Add("-0.2");
		this.PYL_Temp13.Items.Add("-0.3");
		this.PYL_Temp13.Items.Add("-0.4");
		this.PYL_Temp13.Items.Add("-0.5");
		this.PYL_Temp13.Items.Add("-0.6");
		this.PYL_Temp13.Items.Add("-0.7");
		this.PYL_Temp13.Items.Add("-0.8");
		this.PYL_Temp13.Items.Add("-0.9");
		this.PYL_Temp13.Items.Add("-1.0");
		this.PYL_Temp13.Items.Add("-1.1");
		this.PYL_Temp13.Items.Add("-1.2");
		this.PYL_Temp13.Items.Add("-1.3");
		this.PYL_Temp13.Items.Add("-1.4");
		this.PYL_Temp13.Items.Add("-1.5");
		this.PYL_Temp13.Items.Add("-1.6");
		this.PYL_Temp13.Items.Add("-1.7");
		this.PYL_Temp13.Items.Add("-1.8");
		this.PYL_Temp13.Items.Add("-1.9");
		this.PYL_Temp13.Items.Add("-2.0");
		this.PYL_Temp13.Items.Add("-2.1");
		this.PYL_Temp13.Items.Add("-2.2");
		this.PYL_Temp13.Items.Add("-2.3");
		this.PYL_Temp13.Items.Add("-2.4");
		this.PYL_Temp13.Items.Add("-2.5");
		this.PYL_Temp13.Items.Add("-2.6");
		this.PYL_Temp13.Items.Add("-2.7");
		this.PYL_Temp13.Items.Add("-2.8");
		this.PYL_Temp13.Items.Add("-2.9");
		this.PYL_Temp13.Items.Add("-3.0");
		this.PYL_Temp13.Items.Add("-3.1");
		this.PYL_Temp13.Items.Add("-3.2");
		this.PYL_Temp13.Items.Add("-3.3");
		this.PYL_Temp13.Items.Add("-3.4");
		this.PYL_Temp13.Items.Add("-3.5");
		this.PYL_Temp13.Items.Add("-3.6");
		this.PYL_Temp13.Items.Add("-3.7");
		this.PYL_Temp13.Items.Add("-3.8");
		this.PYL_Temp13.Items.Add("-3.9");
		this.PYL_Temp13.Items.Add("-4.0");
		this.PYL_Temp13.Items.Add("-4.1");
		this.PYL_Temp13.Items.Add("-4.2");
		this.PYL_Temp13.Items.Add("-4.3");
		this.PYL_Temp13.Items.Add("-4.4");
		this.PYL_Temp13.Items.Add("-4.5");
		this.PYL_Temp13.Items.Add("-4.6");
		this.PYL_Temp13.Items.Add("-4.7");
		this.PYL_Temp13.Items.Add("-4.8");
		this.PYL_Temp13.Items.Add("-4.9");
		this.PYL_Temp13.Items.Add("-5.0");
		this.PYL_Temp13.Items.Add("-5.1");
		this.PYL_Temp13.Items.Add("-5.2");
		this.PYL_Temp13.Items.Add("-5.3");
		this.PYL_Temp13.Items.Add("-5.4");
		this.PYL_Temp13.Items.Add("-5.5");
		this.PYL_Temp13.Items.Add("-5.6");
		this.PYL_Temp13.Items.Add("-5.7");
		this.PYL_Temp13.Items.Add("-5.8");
		this.PYL_Temp13.Items.Add("-5.9");
		this.PYL_Temp13.Items.Add("-6.0");
		this.PYL_Temp13.Items.Add("-6.1");
		this.PYL_Temp13.Items.Add("-6.2");
		this.PYL_Temp13.Items.Add("-6.3");
		this.PYL_Temp13.Items.Add("-6.4");
		this.PYL_Temp13.Items.Add("-6.5");
		this.PYL_Temp13.Items.Add("-6.6");
		this.PYL_Temp13.Items.Add("-6.7");
		this.PYL_Temp13.Items.Add("-6.8");
		this.PYL_Temp13.Items.Add("-6.9");
		this.PYL_Temp13.Items.Add("-7.0");
		this.PYL_Temp13.Items.Add("-7.1");
		this.PYL_Temp13.Items.Add("-7.2");
		this.PYL_Temp13.Items.Add("-7.3");
		this.PYL_Temp13.Items.Add("-7.4");
		this.PYL_Temp13.Items.Add("-7.5");
		this.PYL_Temp13.Items.Add("-7.6");
		this.PYL_Temp13.Items.Add("-7.7");
		this.PYL_Temp13.Items.Add("-7.8");
		this.PYL_Temp13.Items.Add("-7.9");
		this.PYL_Temp13.Items.Add("-8.0");
		this.PYL_Temp13.Items.Add("-8.1");
		this.PYL_Temp13.Items.Add("-8.2");
		this.PYL_Temp13.Items.Add("-8.3");
		this.PYL_Temp13.Items.Add("-8.4");
		this.PYL_Temp13.Items.Add("-8.5");
		this.PYL_Temp13.Items.Add("-8.6");
		this.PYL_Temp13.Items.Add("-8.7");
		this.PYL_Temp13.Items.Add("-8.8");
		this.PYL_Temp13.Items.Add("-8.9");
		this.PYL_Temp13.Items.Add("-9.0");
		this.PYL_Temp13.Items.Add("-9.1");
		this.PYL_Temp13.Items.Add("-9.2");
		this.PYL_Temp13.Items.Add("-9.3");
		this.PYL_Temp13.Items.Add("-9.4");
		this.PYL_Temp13.Items.Add("-9.5");
		this.PYL_Temp13.Items.Add("-9.6");
		this.PYL_Temp13.Items.Add("-9.7");
		this.PYL_Temp13.Items.Add("-9.8");
		this.PYL_Temp13.Items.Add("-9.9");
		this.PYL_Temp13.Items.Add("-10.0");
		this.PYL_Temp13.Items.Add("-10.1");
		this.PYL_Temp13.Items.Add("-10.2");
		this.PYL_Temp13.Items.Add("-10.3");
		this.PYL_Temp13.Items.Add("-10.4");
		this.PYL_Temp13.Items.Add("-10.5");
		this.PYL_Temp13.Items.Add("-10.6");
		this.PYL_Temp13.Items.Add("-10.7");
		this.PYL_Temp13.Items.Add("-10.8");
		this.PYL_Temp13.Items.Add("-10.9");
		this.PYL_Temp13.Items.Add("-11.0");
		this.PYL_Temp13.Items.Add("-11.1");
		this.PYL_Temp13.Items.Add("-11.2");
		this.PYL_Temp13.Items.Add("-11.3");
		this.PYL_Temp13.Items.Add("-11.4");
		this.PYL_Temp13.Items.Add("-11.5");
		this.PYL_Temp13.Items.Add("-11.6");
		this.PYL_Temp13.Items.Add("-11.7");
		this.PYL_Temp13.Items.Add("-11.8");
		this.PYL_Temp13.Items.Add("-1.9");
		this.PYL_Temp13.Items.Add("-12.0");
		this.PYL_Temp13.Items.Add("-12.1");
		this.PYL_Temp13.Items.Add("-12.2");
		this.PYL_Temp13.Items.Add("-12.3");
		this.PYL_Temp13.Items.Add("-12.4");
		this.PYL_Temp13.Items.Add("-12.5");
		this.PYL_Temp13.Items.Add("-12.6");
		this.PYL_Temp13.Items.Add("-12.7");
		this.PYL_Temp13.Items.Add("-12.8");
		this.PYL_Temp13.Items.Add("-12.9");
		this.PYL_Temp13.Items.Add("-13.0");
		this.PYL_Temp13.Items.Add("-13.1");
		this.PYL_Temp13.Items.Add("-13.2");
		this.PYL_Temp13.Items.Add("-13.3");
		this.PYL_Temp13.Items.Add("-13.4");
		this.PYL_Temp13.Items.Add("-13.5");
		this.PYL_Temp13.Items.Add("-13.6");
		this.PYL_Temp13.Items.Add("-13.7");
		this.PYL_Temp13.Items.Add("-13.8");
		this.PYL_Temp13.Items.Add("-13.9");
		this.PYL_Temp13.Items.Add("-14.0");
		this.PYL_Temp13.Items.Add("-14.1");
		this.PYL_Temp13.Items.Add("-14.2");
		this.PYL_Temp13.Items.Add("-14.3");
		this.PYL_Temp13.Items.Add("-14.4");
		this.PYL_Temp13.Items.Add("-14.5");
		this.PYL_Temp13.Items.Add("-14.6");
		this.PYL_Temp13.Items.Add("-14.7");
		this.PYL_Temp13.Items.Add("-14.8");
		this.PYL_Temp13.Items.Add("-14.9");
		this.PYL_Temp13.Items.Add("-15.0");
		this.PYL_Temp13.Items.Add("-15.1");
		this.PYL_Temp13.Items.Add("-15.2");
		this.PYL_Temp13.Items.Add("-15.3");
		this.PYL_Temp13.Items.Add("-15.4");
		this.PYL_Temp13.Items.Add("-15.5");
		this.PYL_Temp13.Items.Add("-15.6");
		this.PYL_Temp13.Items.Add("-15.7");
		this.PYL_Temp13.Items.Add("-15.8");
		this.PYL_Temp13.Items.Add("-15.9");
		this.PYL_Temp13.Items.Add("-16.0");
		this.PYL_Temp13.Items.Add("-16.1");
		this.PYL_Temp13.Items.Add("-16.2");
		this.PYL_Temp13.Items.Add("-16.3");
		this.PYL_Temp13.Items.Add("-16.4");
		this.PYL_Temp13.Items.Add("-16.5");
		this.PYL_Temp13.Items.Add("-16.6");
		this.PYL_Temp13.Items.Add("-16.7");
		this.PYL_Temp13.Items.Add("-16.8");
		this.PYL_Temp13.Items.Add("-16.9");
		this.PYL_Temp13.Items.Add("-17.0");
		this.PYL_Temp13.Items.Add("-17.1");
		this.PYL_Temp13.Items.Add("-17.2");
		this.PYL_Temp13.Items.Add("-17.3");
		this.PYL_Temp13.Items.Add("-17.4");
		this.PYL_Temp13.Items.Add("-17.5");
		this.PYL_Temp13.Items.Add("-17.6");
		this.PYL_Temp13.Items.Add("-17.7");
		this.PYL_Temp13.Items.Add("-17.8");
		this.PYL_Temp13.Items.Add("-17.9");
		this.PYL_Temp13.Items.Add("-18.0");
		this.PYL_Temp13.Items.Add("-18.1");
		this.PYL_Temp13.Items.Add("-18.2");
		this.PYL_Temp13.Items.Add("-18.3");
		this.PYL_Temp13.Items.Add("-18.4");
		this.PYL_Temp13.Items.Add("-18.5");
		this.PYL_Temp13.Items.Add("-18.6");
		this.PYL_Temp13.Items.Add("-18.7");
		this.PYL_Temp13.Items.Add("-18.8");
		this.PYL_Temp13.Items.Add("-18.9");
		this.PYL_Temp13.Items.Add("-19.0");
		this.PYL_Temp13.Items.Add("-19.1");
		this.PYL_Temp13.Items.Add("-19.2");
		this.PYL_Temp13.Items.Add("-19.3");
		this.PYL_Temp13.Items.Add("-19.4");
		this.PYL_Temp13.Items.Add("-19.5");
		this.PYL_Temp13.Items.Add("-19.6");
		this.PYL_Temp13.Items.Add("-19.7");
		this.PYL_Temp13.Items.Add("-19.8");
		this.PYL_Temp13.Items.Add("-19.9");
		this.PYL_Temp13.Items.Add("-20.0");
		this.PYL_Temp13.Location = new System.Drawing.Point(543, 659);
		this.PYL_Temp13.Name = "PYL_Temp13";
		this.PYL_Temp13.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp13.TabIndex = 129;
		this.PYL_Temp13.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label66.AutoSize = true;
		this.label66.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label66.Location = new System.Drawing.Point(429, 661);
		this.label66.Name = "label66";
		this.label66.Size = new System.Drawing.Size(124, 21);
		this.label66.TabIndex = 128;
		this.label66.Text = "第13路偏移量：";
		this.label67.AutoSize = true;
		this.label67.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label67.Location = new System.Drawing.Point(605, 622);
		this.label67.Name = "label67";
		this.label67.Size = new System.Drawing.Size(26, 22);
		this.label67.TabIndex = 126;
		this.label67.Text = "℃";
		this.SET_PYL12.Location = new System.Drawing.Point(730, 618);
		this.SET_PYL12.Name = "SET_PYL12";
		this.SET_PYL12.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL12.TabIndex = 125;
		this.SET_PYL12.Text = "设置";
		this.SET_PYL12.UseVisualStyleBackColor = true;
		this.SET_PYL12.Click += new System.EventHandler(SET_PYL12_Click);
		this.Read_PYL12.Location = new System.Drawing.Point(650, 618);
		this.Read_PYL12.Name = "Read_PYL12";
		this.Read_PYL12.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL12.TabIndex = 122;
		this.Read_PYL12.Text = "读取";
		this.Read_PYL12.UseVisualStyleBackColor = true;
		this.Read_PYL12.Click += new System.EventHandler(Read_PYL12_Click);
		this.PYL_Temp12.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp12.Items.Add("10.0");
		this.PYL_Temp12.Items.Add("9.9");
		this.PYL_Temp12.Items.Add("9.8");
		this.PYL_Temp12.Items.Add("9.7");
		this.PYL_Temp12.Items.Add("9.6");
		this.PYL_Temp12.Items.Add("9.5");
		this.PYL_Temp12.Items.Add("9.4");
		this.PYL_Temp12.Items.Add("9.3");
		this.PYL_Temp12.Items.Add("9.2");
		this.PYL_Temp12.Items.Add("9.1");
		this.PYL_Temp12.Items.Add("9.0");
		this.PYL_Temp12.Items.Add("8.9");
		this.PYL_Temp12.Items.Add("8.8");
		this.PYL_Temp12.Items.Add("8.7");
		this.PYL_Temp12.Items.Add("8.6");
		this.PYL_Temp12.Items.Add("8.5");
		this.PYL_Temp12.Items.Add("8.4");
		this.PYL_Temp12.Items.Add("8.3");
		this.PYL_Temp12.Items.Add("8.2");
		this.PYL_Temp12.Items.Add("8.1");
		this.PYL_Temp12.Items.Add("8.0");
		this.PYL_Temp12.Items.Add("7.9");
		this.PYL_Temp12.Items.Add("7.8");
		this.PYL_Temp12.Items.Add("7.7");
		this.PYL_Temp12.Items.Add("7.6");
		this.PYL_Temp12.Items.Add("7.5");
		this.PYL_Temp12.Items.Add("7.4");
		this.PYL_Temp12.Items.Add("7.3");
		this.PYL_Temp12.Items.Add("7.2");
		this.PYL_Temp12.Items.Add("7.1");
		this.PYL_Temp12.Items.Add("7.0");
		this.PYL_Temp12.Items.Add("6.9");
		this.PYL_Temp12.Items.Add("6.8");
		this.PYL_Temp12.Items.Add("6.7");
		this.PYL_Temp12.Items.Add("6.6");
		this.PYL_Temp12.Items.Add("6.5");
		this.PYL_Temp12.Items.Add("6.4");
		this.PYL_Temp12.Items.Add("6.3");
		this.PYL_Temp12.Items.Add("6.2");
		this.PYL_Temp12.Items.Add("6.1");
		this.PYL_Temp12.Items.Add("6.0");
		this.PYL_Temp12.Items.Add("5.9");
		this.PYL_Temp12.Items.Add("5.8");
		this.PYL_Temp12.Items.Add("5.7");
		this.PYL_Temp12.Items.Add("5.6");
		this.PYL_Temp12.Items.Add("5.5");
		this.PYL_Temp12.Items.Add("5.4");
		this.PYL_Temp12.Items.Add("5.3");
		this.PYL_Temp12.Items.Add("5.2");
		this.PYL_Temp12.Items.Add("5.1");
		this.PYL_Temp12.Items.Add("5.0");
		this.PYL_Temp12.Items.Add("4.9");
		this.PYL_Temp12.Items.Add("4.8");
		this.PYL_Temp12.Items.Add("4.7");
		this.PYL_Temp12.Items.Add("4.6");
		this.PYL_Temp12.Items.Add("4.5");
		this.PYL_Temp12.Items.Add("4.4");
		this.PYL_Temp12.Items.Add("4.3");
		this.PYL_Temp12.Items.Add("4.2");
		this.PYL_Temp12.Items.Add("4.1");
		this.PYL_Temp12.Items.Add("4.0");
		this.PYL_Temp12.Items.Add("3.9");
		this.PYL_Temp12.Items.Add("3.8");
		this.PYL_Temp12.Items.Add("3.7");
		this.PYL_Temp12.Items.Add("3.6");
		this.PYL_Temp12.Items.Add("3.5");
		this.PYL_Temp12.Items.Add("3.4");
		this.PYL_Temp12.Items.Add("3.3");
		this.PYL_Temp12.Items.Add("3.2");
		this.PYL_Temp12.Items.Add("3.1");
		this.PYL_Temp12.Items.Add("3.0");
		this.PYL_Temp12.Items.Add("2.9");
		this.PYL_Temp12.Items.Add("2.8");
		this.PYL_Temp12.Items.Add("2.7");
		this.PYL_Temp12.Items.Add("2.6");
		this.PYL_Temp12.Items.Add("2.5");
		this.PYL_Temp12.Items.Add("2.4");
		this.PYL_Temp12.Items.Add("2.3");
		this.PYL_Temp12.Items.Add("2.2");
		this.PYL_Temp12.Items.Add("2.1");
		this.PYL_Temp12.Items.Add("2.0");
		this.PYL_Temp12.Items.Add("1.9");
		this.PYL_Temp12.Items.Add("1.8");
		this.PYL_Temp12.Items.Add("1.7");
		this.PYL_Temp12.Items.Add("1.6");
		this.PYL_Temp12.Items.Add("1.5");
		this.PYL_Temp12.Items.Add("1.4");
		this.PYL_Temp12.Items.Add("1.3");
		this.PYL_Temp12.Items.Add("1.2");
		this.PYL_Temp12.Items.Add("1.1");
		this.PYL_Temp12.Items.Add("1.0");
		this.PYL_Temp12.Items.Add("0.9");
		this.PYL_Temp12.Items.Add("0.8");
		this.PYL_Temp12.Items.Add("0.7");
		this.PYL_Temp12.Items.Add("0.6");
		this.PYL_Temp12.Items.Add("0.5");
		this.PYL_Temp12.Items.Add("0.4");
		this.PYL_Temp12.Items.Add("0.3");
		this.PYL_Temp12.Items.Add("0.2");
		this.PYL_Temp12.Items.Add("0.1");
		this.PYL_Temp12.Items.Add("0.0");
		this.PYL_Temp12.Items.Add("-0.1");
		this.PYL_Temp12.Items.Add("-0.2");
		this.PYL_Temp12.Items.Add("-0.3");
		this.PYL_Temp12.Items.Add("-0.4");
		this.PYL_Temp12.Items.Add("-0.5");
		this.PYL_Temp12.Items.Add("-0.6");
		this.PYL_Temp12.Items.Add("-0.7");
		this.PYL_Temp12.Items.Add("-0.8");
		this.PYL_Temp12.Items.Add("-0.9");
		this.PYL_Temp12.Items.Add("-1.0");
		this.PYL_Temp12.Items.Add("-1.1");
		this.PYL_Temp12.Items.Add("-1.2");
		this.PYL_Temp12.Items.Add("-1.3");
		this.PYL_Temp12.Items.Add("-1.4");
		this.PYL_Temp12.Items.Add("-1.5");
		this.PYL_Temp12.Items.Add("-1.6");
		this.PYL_Temp12.Items.Add("-1.7");
		this.PYL_Temp12.Items.Add("-1.8");
		this.PYL_Temp12.Items.Add("-1.9");
		this.PYL_Temp12.Items.Add("-2.0");
		this.PYL_Temp12.Items.Add("-2.1");
		this.PYL_Temp12.Items.Add("-2.2");
		this.PYL_Temp12.Items.Add("-2.3");
		this.PYL_Temp12.Items.Add("-2.4");
		this.PYL_Temp12.Items.Add("-2.5");
		this.PYL_Temp12.Items.Add("-2.6");
		this.PYL_Temp12.Items.Add("-2.7");
		this.PYL_Temp12.Items.Add("-2.8");
		this.PYL_Temp12.Items.Add("-2.9");
		this.PYL_Temp12.Items.Add("-3.0");
		this.PYL_Temp12.Items.Add("-3.1");
		this.PYL_Temp12.Items.Add("-3.2");
		this.PYL_Temp12.Items.Add("-3.3");
		this.PYL_Temp12.Items.Add("-3.4");
		this.PYL_Temp12.Items.Add("-3.5");
		this.PYL_Temp12.Items.Add("-3.6");
		this.PYL_Temp12.Items.Add("-3.7");
		this.PYL_Temp12.Items.Add("-3.8");
		this.PYL_Temp12.Items.Add("-3.9");
		this.PYL_Temp12.Items.Add("-4.0");
		this.PYL_Temp12.Items.Add("-4.1");
		this.PYL_Temp12.Items.Add("-4.2");
		this.PYL_Temp12.Items.Add("-4.3");
		this.PYL_Temp12.Items.Add("-4.4");
		this.PYL_Temp12.Items.Add("-4.5");
		this.PYL_Temp12.Items.Add("-4.6");
		this.PYL_Temp12.Items.Add("-4.7");
		this.PYL_Temp12.Items.Add("-4.8");
		this.PYL_Temp12.Items.Add("-4.9");
		this.PYL_Temp12.Items.Add("-5.0");
		this.PYL_Temp12.Items.Add("-5.1");
		this.PYL_Temp12.Items.Add("-5.2");
		this.PYL_Temp12.Items.Add("-5.3");
		this.PYL_Temp12.Items.Add("-5.4");
		this.PYL_Temp12.Items.Add("-5.5");
		this.PYL_Temp12.Items.Add("-5.6");
		this.PYL_Temp12.Items.Add("-5.7");
		this.PYL_Temp12.Items.Add("-5.8");
		this.PYL_Temp12.Items.Add("-5.9");
		this.PYL_Temp12.Items.Add("-6.0");
		this.PYL_Temp12.Items.Add("-6.1");
		this.PYL_Temp12.Items.Add("-6.2");
		this.PYL_Temp12.Items.Add("-6.3");
		this.PYL_Temp12.Items.Add("-6.4");
		this.PYL_Temp12.Items.Add("-6.5");
		this.PYL_Temp12.Items.Add("-6.6");
		this.PYL_Temp12.Items.Add("-6.7");
		this.PYL_Temp12.Items.Add("-6.8");
		this.PYL_Temp12.Items.Add("-6.9");
		this.PYL_Temp12.Items.Add("-7.0");
		this.PYL_Temp12.Items.Add("-7.1");
		this.PYL_Temp12.Items.Add("-7.2");
		this.PYL_Temp12.Items.Add("-7.3");
		this.PYL_Temp12.Items.Add("-7.4");
		this.PYL_Temp12.Items.Add("-7.5");
		this.PYL_Temp12.Items.Add("-7.6");
		this.PYL_Temp12.Items.Add("-7.7");
		this.PYL_Temp12.Items.Add("-7.8");
		this.PYL_Temp12.Items.Add("-7.9");
		this.PYL_Temp12.Items.Add("-8.0");
		this.PYL_Temp12.Items.Add("-8.1");
		this.PYL_Temp12.Items.Add("-8.2");
		this.PYL_Temp12.Items.Add("-8.3");
		this.PYL_Temp12.Items.Add("-8.4");
		this.PYL_Temp12.Items.Add("-8.5");
		this.PYL_Temp12.Items.Add("-8.6");
		this.PYL_Temp12.Items.Add("-8.7");
		this.PYL_Temp12.Items.Add("-8.8");
		this.PYL_Temp12.Items.Add("-8.9");
		this.PYL_Temp12.Items.Add("-9.0");
		this.PYL_Temp12.Items.Add("-9.1");
		this.PYL_Temp12.Items.Add("-9.2");
		this.PYL_Temp12.Items.Add("-9.3");
		this.PYL_Temp12.Items.Add("-9.4");
		this.PYL_Temp12.Items.Add("-9.5");
		this.PYL_Temp12.Items.Add("-9.6");
		this.PYL_Temp12.Items.Add("-9.7");
		this.PYL_Temp12.Items.Add("-9.8");
		this.PYL_Temp12.Items.Add("-9.9");
		this.PYL_Temp12.Items.Add("-10.0");
		this.PYL_Temp12.Items.Add("-10.1");
		this.PYL_Temp12.Items.Add("-10.2");
		this.PYL_Temp12.Items.Add("-10.3");
		this.PYL_Temp12.Items.Add("-10.4");
		this.PYL_Temp12.Items.Add("-10.5");
		this.PYL_Temp12.Items.Add("-10.6");
		this.PYL_Temp12.Items.Add("-10.7");
		this.PYL_Temp12.Items.Add("-10.8");
		this.PYL_Temp12.Items.Add("-10.9");
		this.PYL_Temp12.Items.Add("-11.0");
		this.PYL_Temp12.Items.Add("-11.1");
		this.PYL_Temp12.Items.Add("-11.2");
		this.PYL_Temp12.Items.Add("-11.3");
		this.PYL_Temp12.Items.Add("-11.4");
		this.PYL_Temp12.Items.Add("-11.5");
		this.PYL_Temp12.Items.Add("-11.6");
		this.PYL_Temp12.Items.Add("-11.7");
		this.PYL_Temp12.Items.Add("-11.8");
		this.PYL_Temp12.Items.Add("-1.9");
		this.PYL_Temp12.Items.Add("-12.0");
		this.PYL_Temp12.Items.Add("-12.1");
		this.PYL_Temp12.Items.Add("-12.2");
		this.PYL_Temp12.Items.Add("-12.3");
		this.PYL_Temp12.Items.Add("-12.4");
		this.PYL_Temp12.Items.Add("-12.5");
		this.PYL_Temp12.Items.Add("-12.6");
		this.PYL_Temp12.Items.Add("-12.7");
		this.PYL_Temp12.Items.Add("-12.8");
		this.PYL_Temp12.Items.Add("-12.9");
		this.PYL_Temp12.Items.Add("-13.0");
		this.PYL_Temp12.Items.Add("-13.1");
		this.PYL_Temp12.Items.Add("-13.2");
		this.PYL_Temp12.Items.Add("-13.3");
		this.PYL_Temp12.Items.Add("-13.4");
		this.PYL_Temp12.Items.Add("-13.5");
		this.PYL_Temp12.Items.Add("-13.6");
		this.PYL_Temp12.Items.Add("-13.7");
		this.PYL_Temp12.Items.Add("-13.8");
		this.PYL_Temp12.Items.Add("-13.9");
		this.PYL_Temp12.Items.Add("-14.0");
		this.PYL_Temp12.Items.Add("-14.1");
		this.PYL_Temp12.Items.Add("-14.2");
		this.PYL_Temp12.Items.Add("-14.3");
		this.PYL_Temp12.Items.Add("-14.4");
		this.PYL_Temp12.Items.Add("-14.5");
		this.PYL_Temp12.Items.Add("-14.6");
		this.PYL_Temp12.Items.Add("-14.7");
		this.PYL_Temp12.Items.Add("-14.8");
		this.PYL_Temp12.Items.Add("-14.9");
		this.PYL_Temp12.Items.Add("-15.0");
		this.PYL_Temp12.Items.Add("-15.1");
		this.PYL_Temp12.Items.Add("-15.2");
		this.PYL_Temp12.Items.Add("-15.3");
		this.PYL_Temp12.Items.Add("-15.4");
		this.PYL_Temp12.Items.Add("-15.5");
		this.PYL_Temp12.Items.Add("-15.6");
		this.PYL_Temp12.Items.Add("-15.7");
		this.PYL_Temp12.Items.Add("-15.8");
		this.PYL_Temp12.Items.Add("-15.9");
		this.PYL_Temp12.Items.Add("-16.0");
		this.PYL_Temp12.Items.Add("-16.1");
		this.PYL_Temp12.Items.Add("-16.2");
		this.PYL_Temp12.Items.Add("-16.3");
		this.PYL_Temp12.Items.Add("-16.4");
		this.PYL_Temp12.Items.Add("-16.5");
		this.PYL_Temp12.Items.Add("-16.6");
		this.PYL_Temp12.Items.Add("-16.7");
		this.PYL_Temp12.Items.Add("-16.8");
		this.PYL_Temp12.Items.Add("-16.9");
		this.PYL_Temp12.Items.Add("-17.0");
		this.PYL_Temp12.Items.Add("-17.1");
		this.PYL_Temp12.Items.Add("-17.2");
		this.PYL_Temp12.Items.Add("-17.3");
		this.PYL_Temp12.Items.Add("-17.4");
		this.PYL_Temp12.Items.Add("-17.5");
		this.PYL_Temp12.Items.Add("-17.6");
		this.PYL_Temp12.Items.Add("-17.7");
		this.PYL_Temp12.Items.Add("-17.8");
		this.PYL_Temp12.Items.Add("-17.9");
		this.PYL_Temp12.Items.Add("-18.0");
		this.PYL_Temp12.Items.Add("-18.1");
		this.PYL_Temp12.Items.Add("-18.2");
		this.PYL_Temp12.Items.Add("-18.3");
		this.PYL_Temp12.Items.Add("-18.4");
		this.PYL_Temp12.Items.Add("-18.5");
		this.PYL_Temp12.Items.Add("-18.6");
		this.PYL_Temp12.Items.Add("-18.7");
		this.PYL_Temp12.Items.Add("-18.8");
		this.PYL_Temp12.Items.Add("-18.9");
		this.PYL_Temp12.Items.Add("-19.0");
		this.PYL_Temp12.Items.Add("-19.1");
		this.PYL_Temp12.Items.Add("-19.2");
		this.PYL_Temp12.Items.Add("-19.3");
		this.PYL_Temp12.Items.Add("-19.4");
		this.PYL_Temp12.Items.Add("-19.5");
		this.PYL_Temp12.Items.Add("-19.6");
		this.PYL_Temp12.Items.Add("-19.7");
		this.PYL_Temp12.Items.Add("-19.8");
		this.PYL_Temp12.Items.Add("-19.9");
		this.PYL_Temp12.Items.Add("-20.0");
		this.PYL_Temp12.Location = new System.Drawing.Point(543, 618);
		this.PYL_Temp12.Name = "PYL_Temp12";
		this.PYL_Temp12.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp12.TabIndex = 124;
		this.PYL_Temp12.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label68.AutoSize = true;
		this.label68.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label68.Location = new System.Drawing.Point(429, 620);
		this.label68.Name = "label68";
		this.label68.Size = new System.Drawing.Size(124, 21);
		this.label68.TabIndex = 123;
		this.label68.Text = "第12路偏移量：";
		this.label69.AutoSize = true;
		this.label69.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label69.Location = new System.Drawing.Point(605, 583);
		this.label69.Name = "label69";
		this.label69.Size = new System.Drawing.Size(26, 22);
		this.label69.TabIndex = 121;
		this.label69.Text = "℃";
		this.SET_PYL11.Location = new System.Drawing.Point(730, 579);
		this.SET_PYL11.Name = "SET_PYL11";
		this.SET_PYL11.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL11.TabIndex = 120;
		this.SET_PYL11.Text = "设置";
		this.SET_PYL11.UseVisualStyleBackColor = true;
		this.SET_PYL11.Click += new System.EventHandler(SET_PYL11_Click);
		this.Read_PYL11.Location = new System.Drawing.Point(650, 579);
		this.Read_PYL11.Name = "Read_PYL11";
		this.Read_PYL11.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL11.TabIndex = 117;
		this.Read_PYL11.Text = "读取";
		this.Read_PYL11.UseVisualStyleBackColor = true;
		this.Read_PYL11.Click += new System.EventHandler(Read_PYL11_Click);
		this.PYL_Temp11.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp11.Items.Add("10.0");
		this.PYL_Temp11.Items.Add("9.9");
		this.PYL_Temp11.Items.Add("9.8");
		this.PYL_Temp11.Items.Add("9.7");
		this.PYL_Temp11.Items.Add("9.6");
		this.PYL_Temp11.Items.Add("9.5");
		this.PYL_Temp11.Items.Add("9.4");
		this.PYL_Temp11.Items.Add("9.3");
		this.PYL_Temp11.Items.Add("9.2");
		this.PYL_Temp11.Items.Add("9.1");
		this.PYL_Temp11.Items.Add("9.0");
		this.PYL_Temp11.Items.Add("8.9");
		this.PYL_Temp11.Items.Add("8.8");
		this.PYL_Temp11.Items.Add("8.7");
		this.PYL_Temp11.Items.Add("8.6");
		this.PYL_Temp11.Items.Add("8.5");
		this.PYL_Temp11.Items.Add("8.4");
		this.PYL_Temp11.Items.Add("8.3");
		this.PYL_Temp11.Items.Add("8.2");
		this.PYL_Temp11.Items.Add("8.1");
		this.PYL_Temp11.Items.Add("8.0");
		this.PYL_Temp11.Items.Add("7.9");
		this.PYL_Temp11.Items.Add("7.8");
		this.PYL_Temp11.Items.Add("7.7");
		this.PYL_Temp11.Items.Add("7.6");
		this.PYL_Temp11.Items.Add("7.5");
		this.PYL_Temp11.Items.Add("7.4");
		this.PYL_Temp11.Items.Add("7.3");
		this.PYL_Temp11.Items.Add("7.2");
		this.PYL_Temp11.Items.Add("7.1");
		this.PYL_Temp11.Items.Add("7.0");
		this.PYL_Temp11.Items.Add("6.9");
		this.PYL_Temp11.Items.Add("6.8");
		this.PYL_Temp11.Items.Add("6.7");
		this.PYL_Temp11.Items.Add("6.6");
		this.PYL_Temp11.Items.Add("6.5");
		this.PYL_Temp11.Items.Add("6.4");
		this.PYL_Temp11.Items.Add("6.3");
		this.PYL_Temp11.Items.Add("6.2");
		this.PYL_Temp11.Items.Add("6.1");
		this.PYL_Temp11.Items.Add("6.0");
		this.PYL_Temp11.Items.Add("5.9");
		this.PYL_Temp11.Items.Add("5.8");
		this.PYL_Temp11.Items.Add("5.7");
		this.PYL_Temp11.Items.Add("5.6");
		this.PYL_Temp11.Items.Add("5.5");
		this.PYL_Temp11.Items.Add("5.4");
		this.PYL_Temp11.Items.Add("5.3");
		this.PYL_Temp11.Items.Add("5.2");
		this.PYL_Temp11.Items.Add("5.1");
		this.PYL_Temp11.Items.Add("5.0");
		this.PYL_Temp11.Items.Add("4.9");
		this.PYL_Temp11.Items.Add("4.8");
		this.PYL_Temp11.Items.Add("4.7");
		this.PYL_Temp11.Items.Add("4.6");
		this.PYL_Temp11.Items.Add("4.5");
		this.PYL_Temp11.Items.Add("4.4");
		this.PYL_Temp11.Items.Add("4.3");
		this.PYL_Temp11.Items.Add("4.2");
		this.PYL_Temp11.Items.Add("4.1");
		this.PYL_Temp11.Items.Add("4.0");
		this.PYL_Temp11.Items.Add("3.9");
		this.PYL_Temp11.Items.Add("3.8");
		this.PYL_Temp11.Items.Add("3.7");
		this.PYL_Temp11.Items.Add("3.6");
		this.PYL_Temp11.Items.Add("3.5");
		this.PYL_Temp11.Items.Add("3.4");
		this.PYL_Temp11.Items.Add("3.3");
		this.PYL_Temp11.Items.Add("3.2");
		this.PYL_Temp11.Items.Add("3.1");
		this.PYL_Temp11.Items.Add("3.0");
		this.PYL_Temp11.Items.Add("2.9");
		this.PYL_Temp11.Items.Add("2.8");
		this.PYL_Temp11.Items.Add("2.7");
		this.PYL_Temp11.Items.Add("2.6");
		this.PYL_Temp11.Items.Add("2.5");
		this.PYL_Temp11.Items.Add("2.4");
		this.PYL_Temp11.Items.Add("2.3");
		this.PYL_Temp11.Items.Add("2.2");
		this.PYL_Temp11.Items.Add("2.1");
		this.PYL_Temp11.Items.Add("2.0");
		this.PYL_Temp11.Items.Add("1.9");
		this.PYL_Temp11.Items.Add("1.8");
		this.PYL_Temp11.Items.Add("1.7");
		this.PYL_Temp11.Items.Add("1.6");
		this.PYL_Temp11.Items.Add("1.5");
		this.PYL_Temp11.Items.Add("1.4");
		this.PYL_Temp11.Items.Add("1.3");
		this.PYL_Temp11.Items.Add("1.2");
		this.PYL_Temp11.Items.Add("1.1");
		this.PYL_Temp11.Items.Add("1.0");
		this.PYL_Temp11.Items.Add("0.9");
		this.PYL_Temp11.Items.Add("0.8");
		this.PYL_Temp11.Items.Add("0.7");
		this.PYL_Temp11.Items.Add("0.6");
		this.PYL_Temp11.Items.Add("0.5");
		this.PYL_Temp11.Items.Add("0.4");
		this.PYL_Temp11.Items.Add("0.3");
		this.PYL_Temp11.Items.Add("0.2");
		this.PYL_Temp11.Items.Add("0.1");
		this.PYL_Temp11.Items.Add("0.0");
		this.PYL_Temp11.Items.Add("-0.1");
		this.PYL_Temp11.Items.Add("-0.2");
		this.PYL_Temp11.Items.Add("-0.3");
		this.PYL_Temp11.Items.Add("-0.4");
		this.PYL_Temp11.Items.Add("-0.5");
		this.PYL_Temp11.Items.Add("-0.6");
		this.PYL_Temp11.Items.Add("-0.7");
		this.PYL_Temp11.Items.Add("-0.8");
		this.PYL_Temp11.Items.Add("-0.9");
		this.PYL_Temp11.Items.Add("-1.0");
		this.PYL_Temp11.Items.Add("-1.1");
		this.PYL_Temp11.Items.Add("-1.2");
		this.PYL_Temp11.Items.Add("-1.3");
		this.PYL_Temp11.Items.Add("-1.4");
		this.PYL_Temp11.Items.Add("-1.5");
		this.PYL_Temp11.Items.Add("-1.6");
		this.PYL_Temp11.Items.Add("-1.7");
		this.PYL_Temp11.Items.Add("-1.8");
		this.PYL_Temp11.Items.Add("-1.9");
		this.PYL_Temp11.Items.Add("-2.0");
		this.PYL_Temp11.Items.Add("-2.1");
		this.PYL_Temp11.Items.Add("-2.2");
		this.PYL_Temp11.Items.Add("-2.3");
		this.PYL_Temp11.Items.Add("-2.4");
		this.PYL_Temp11.Items.Add("-2.5");
		this.PYL_Temp11.Items.Add("-2.6");
		this.PYL_Temp11.Items.Add("-2.7");
		this.PYL_Temp11.Items.Add("-2.8");
		this.PYL_Temp11.Items.Add("-2.9");
		this.PYL_Temp11.Items.Add("-3.0");
		this.PYL_Temp11.Items.Add("-3.1");
		this.PYL_Temp11.Items.Add("-3.2");
		this.PYL_Temp11.Items.Add("-3.3");
		this.PYL_Temp11.Items.Add("-3.4");
		this.PYL_Temp11.Items.Add("-3.5");
		this.PYL_Temp11.Items.Add("-3.6");
		this.PYL_Temp11.Items.Add("-3.7");
		this.PYL_Temp11.Items.Add("-3.8");
		this.PYL_Temp11.Items.Add("-3.9");
		this.PYL_Temp11.Items.Add("-4.0");
		this.PYL_Temp11.Items.Add("-4.1");
		this.PYL_Temp11.Items.Add("-4.2");
		this.PYL_Temp11.Items.Add("-4.3");
		this.PYL_Temp11.Items.Add("-4.4");
		this.PYL_Temp11.Items.Add("-4.5");
		this.PYL_Temp11.Items.Add("-4.6");
		this.PYL_Temp11.Items.Add("-4.7");
		this.PYL_Temp11.Items.Add("-4.8");
		this.PYL_Temp11.Items.Add("-4.9");
		this.PYL_Temp11.Items.Add("-5.0");
		this.PYL_Temp11.Items.Add("-5.1");
		this.PYL_Temp11.Items.Add("-5.2");
		this.PYL_Temp11.Items.Add("-5.3");
		this.PYL_Temp11.Items.Add("-5.4");
		this.PYL_Temp11.Items.Add("-5.5");
		this.PYL_Temp11.Items.Add("-5.6");
		this.PYL_Temp11.Items.Add("-5.7");
		this.PYL_Temp11.Items.Add("-5.8");
		this.PYL_Temp11.Items.Add("-5.9");
		this.PYL_Temp11.Items.Add("-6.0");
		this.PYL_Temp11.Items.Add("-6.1");
		this.PYL_Temp11.Items.Add("-6.2");
		this.PYL_Temp11.Items.Add("-6.3");
		this.PYL_Temp11.Items.Add("-6.4");
		this.PYL_Temp11.Items.Add("-6.5");
		this.PYL_Temp11.Items.Add("-6.6");
		this.PYL_Temp11.Items.Add("-6.7");
		this.PYL_Temp11.Items.Add("-6.8");
		this.PYL_Temp11.Items.Add("-6.9");
		this.PYL_Temp11.Items.Add("-7.0");
		this.PYL_Temp11.Items.Add("-7.1");
		this.PYL_Temp11.Items.Add("-7.2");
		this.PYL_Temp11.Items.Add("-7.3");
		this.PYL_Temp11.Items.Add("-7.4");
		this.PYL_Temp11.Items.Add("-7.5");
		this.PYL_Temp11.Items.Add("-7.6");
		this.PYL_Temp11.Items.Add("-7.7");
		this.PYL_Temp11.Items.Add("-7.8");
		this.PYL_Temp11.Items.Add("-7.9");
		this.PYL_Temp11.Items.Add("-8.0");
		this.PYL_Temp11.Items.Add("-8.1");
		this.PYL_Temp11.Items.Add("-8.2");
		this.PYL_Temp11.Items.Add("-8.3");
		this.PYL_Temp11.Items.Add("-8.4");
		this.PYL_Temp11.Items.Add("-8.5");
		this.PYL_Temp11.Items.Add("-8.6");
		this.PYL_Temp11.Items.Add("-8.7");
		this.PYL_Temp11.Items.Add("-8.8");
		this.PYL_Temp11.Items.Add("-8.9");
		this.PYL_Temp11.Items.Add("-9.0");
		this.PYL_Temp11.Items.Add("-9.1");
		this.PYL_Temp11.Items.Add("-9.2");
		this.PYL_Temp11.Items.Add("-9.3");
		this.PYL_Temp11.Items.Add("-9.4");
		this.PYL_Temp11.Items.Add("-9.5");
		this.PYL_Temp11.Items.Add("-9.6");
		this.PYL_Temp11.Items.Add("-9.7");
		this.PYL_Temp11.Items.Add("-9.8");
		this.PYL_Temp11.Items.Add("-9.9");
		this.PYL_Temp11.Items.Add("-10.0");
		this.PYL_Temp11.Items.Add("-10.1");
		this.PYL_Temp11.Items.Add("-10.2");
		this.PYL_Temp11.Items.Add("-10.3");
		this.PYL_Temp11.Items.Add("-10.4");
		this.PYL_Temp11.Items.Add("-10.5");
		this.PYL_Temp11.Items.Add("-10.6");
		this.PYL_Temp11.Items.Add("-10.7");
		this.PYL_Temp11.Items.Add("-10.8");
		this.PYL_Temp11.Items.Add("-10.9");
		this.PYL_Temp11.Items.Add("-11.0");
		this.PYL_Temp11.Items.Add("-11.1");
		this.PYL_Temp11.Items.Add("-11.2");
		this.PYL_Temp11.Items.Add("-11.3");
		this.PYL_Temp11.Items.Add("-11.4");
		this.PYL_Temp11.Items.Add("-11.5");
		this.PYL_Temp11.Items.Add("-11.6");
		this.PYL_Temp11.Items.Add("-11.7");
		this.PYL_Temp11.Items.Add("-11.8");
		this.PYL_Temp11.Items.Add("-1.9");
		this.PYL_Temp11.Items.Add("-12.0");
		this.PYL_Temp11.Items.Add("-12.1");
		this.PYL_Temp11.Items.Add("-12.2");
		this.PYL_Temp11.Items.Add("-12.3");
		this.PYL_Temp11.Items.Add("-12.4");
		this.PYL_Temp11.Items.Add("-12.5");
		this.PYL_Temp11.Items.Add("-12.6");
		this.PYL_Temp11.Items.Add("-12.7");
		this.PYL_Temp11.Items.Add("-12.8");
		this.PYL_Temp11.Items.Add("-12.9");
		this.PYL_Temp11.Items.Add("-13.0");
		this.PYL_Temp11.Items.Add("-13.1");
		this.PYL_Temp11.Items.Add("-13.2");
		this.PYL_Temp11.Items.Add("-13.3");
		this.PYL_Temp11.Items.Add("-13.4");
		this.PYL_Temp11.Items.Add("-13.5");
		this.PYL_Temp11.Items.Add("-13.6");
		this.PYL_Temp11.Items.Add("-13.7");
		this.PYL_Temp11.Items.Add("-13.8");
		this.PYL_Temp11.Items.Add("-13.9");
		this.PYL_Temp11.Items.Add("-14.0");
		this.PYL_Temp11.Items.Add("-14.1");
		this.PYL_Temp11.Items.Add("-14.2");
		this.PYL_Temp11.Items.Add("-14.3");
		this.PYL_Temp11.Items.Add("-14.4");
		this.PYL_Temp11.Items.Add("-14.5");
		this.PYL_Temp11.Items.Add("-14.6");
		this.PYL_Temp11.Items.Add("-14.7");
		this.PYL_Temp11.Items.Add("-14.8");
		this.PYL_Temp11.Items.Add("-14.9");
		this.PYL_Temp11.Items.Add("-15.0");
		this.PYL_Temp11.Items.Add("-15.1");
		this.PYL_Temp11.Items.Add("-15.2");
		this.PYL_Temp11.Items.Add("-15.3");
		this.PYL_Temp11.Items.Add("-15.4");
		this.PYL_Temp11.Items.Add("-15.5");
		this.PYL_Temp11.Items.Add("-15.6");
		this.PYL_Temp11.Items.Add("-15.7");
		this.PYL_Temp11.Items.Add("-15.8");
		this.PYL_Temp11.Items.Add("-15.9");
		this.PYL_Temp11.Items.Add("-16.0");
		this.PYL_Temp11.Items.Add("-16.1");
		this.PYL_Temp11.Items.Add("-16.2");
		this.PYL_Temp11.Items.Add("-16.3");
		this.PYL_Temp11.Items.Add("-16.4");
		this.PYL_Temp11.Items.Add("-16.5");
		this.PYL_Temp11.Items.Add("-16.6");
		this.PYL_Temp11.Items.Add("-16.7");
		this.PYL_Temp11.Items.Add("-16.8");
		this.PYL_Temp11.Items.Add("-16.9");
		this.PYL_Temp11.Items.Add("-17.0");
		this.PYL_Temp11.Items.Add("-17.1");
		this.PYL_Temp11.Items.Add("-17.2");
		this.PYL_Temp11.Items.Add("-17.3");
		this.PYL_Temp11.Items.Add("-17.4");
		this.PYL_Temp11.Items.Add("-17.5");
		this.PYL_Temp11.Items.Add("-17.6");
		this.PYL_Temp11.Items.Add("-17.7");
		this.PYL_Temp11.Items.Add("-17.8");
		this.PYL_Temp11.Items.Add("-17.9");
		this.PYL_Temp11.Items.Add("-18.0");
		this.PYL_Temp11.Items.Add("-18.1");
		this.PYL_Temp11.Items.Add("-18.2");
		this.PYL_Temp11.Items.Add("-18.3");
		this.PYL_Temp11.Items.Add("-18.4");
		this.PYL_Temp11.Items.Add("-18.5");
		this.PYL_Temp11.Items.Add("-18.6");
		this.PYL_Temp11.Items.Add("-18.7");
		this.PYL_Temp11.Items.Add("-18.8");
		this.PYL_Temp11.Items.Add("-18.9");
		this.PYL_Temp11.Items.Add("-19.0");
		this.PYL_Temp11.Items.Add("-19.1");
		this.PYL_Temp11.Items.Add("-19.2");
		this.PYL_Temp11.Items.Add("-19.3");
		this.PYL_Temp11.Items.Add("-19.4");
		this.PYL_Temp11.Items.Add("-19.5");
		this.PYL_Temp11.Items.Add("-19.6");
		this.PYL_Temp11.Items.Add("-19.7");
		this.PYL_Temp11.Items.Add("-19.8");
		this.PYL_Temp11.Items.Add("-19.9");
		this.PYL_Temp11.Items.Add("-20.0");
		this.PYL_Temp11.Location = new System.Drawing.Point(543, 579);
		this.PYL_Temp11.Name = "PYL_Temp11";
		this.PYL_Temp11.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp11.TabIndex = 119;
		this.PYL_Temp11.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label70.AutoSize = true;
		this.label70.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label70.Location = new System.Drawing.Point(429, 581);
		this.label70.Name = "label70";
		this.label70.Size = new System.Drawing.Size(124, 21);
		this.label70.TabIndex = 118;
		this.label70.Text = "第11路偏移量：";
		this.label71.AutoSize = true;
		this.label71.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label71.Location = new System.Drawing.Point(605, 544);
		this.label71.Name = "label71";
		this.label71.Size = new System.Drawing.Size(26, 22);
		this.label71.TabIndex = 116;
		this.label71.Text = "℃";
		this.SET_PYL10.Location = new System.Drawing.Point(730, 540);
		this.SET_PYL10.Name = "SET_PYL10";
		this.SET_PYL10.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL10.TabIndex = 115;
		this.SET_PYL10.Text = "设置";
		this.SET_PYL10.UseVisualStyleBackColor = true;
		this.SET_PYL10.Click += new System.EventHandler(SET_PYL10_Click);
		this.Read_PYL10.Location = new System.Drawing.Point(650, 540);
		this.Read_PYL10.Name = "Read_PYL10";
		this.Read_PYL10.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL10.TabIndex = 112;
		this.Read_PYL10.Text = "读取";
		this.Read_PYL10.UseVisualStyleBackColor = true;
		this.Read_PYL10.Click += new System.EventHandler(Read_PYL10_Click);
		this.PYL_Temp10.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp10.Items.Add("10.0");
		this.PYL_Temp10.Items.Add("9.9");
		this.PYL_Temp10.Items.Add("9.8");
		this.PYL_Temp10.Items.Add("9.7");
		this.PYL_Temp10.Items.Add("9.6");
		this.PYL_Temp10.Items.Add("9.5");
		this.PYL_Temp10.Items.Add("9.4");
		this.PYL_Temp10.Items.Add("9.3");
		this.PYL_Temp10.Items.Add("9.2");
		this.PYL_Temp10.Items.Add("9.1");
		this.PYL_Temp10.Items.Add("9.0");
		this.PYL_Temp10.Items.Add("8.9");
		this.PYL_Temp10.Items.Add("8.8");
		this.PYL_Temp10.Items.Add("8.7");
		this.PYL_Temp10.Items.Add("8.6");
		this.PYL_Temp10.Items.Add("8.5");
		this.PYL_Temp10.Items.Add("8.4");
		this.PYL_Temp10.Items.Add("8.3");
		this.PYL_Temp10.Items.Add("8.2");
		this.PYL_Temp10.Items.Add("8.1");
		this.PYL_Temp10.Items.Add("8.0");
		this.PYL_Temp10.Items.Add("7.9");
		this.PYL_Temp10.Items.Add("7.8");
		this.PYL_Temp10.Items.Add("7.7");
		this.PYL_Temp10.Items.Add("7.6");
		this.PYL_Temp10.Items.Add("7.5");
		this.PYL_Temp10.Items.Add("7.4");
		this.PYL_Temp10.Items.Add("7.3");
		this.PYL_Temp10.Items.Add("7.2");
		this.PYL_Temp10.Items.Add("7.1");
		this.PYL_Temp10.Items.Add("7.0");
		this.PYL_Temp10.Items.Add("6.9");
		this.PYL_Temp10.Items.Add("6.8");
		this.PYL_Temp10.Items.Add("6.7");
		this.PYL_Temp10.Items.Add("6.6");
		this.PYL_Temp10.Items.Add("6.5");
		this.PYL_Temp10.Items.Add("6.4");
		this.PYL_Temp10.Items.Add("6.3");
		this.PYL_Temp10.Items.Add("6.2");
		this.PYL_Temp10.Items.Add("6.1");
		this.PYL_Temp10.Items.Add("6.0");
		this.PYL_Temp10.Items.Add("5.9");
		this.PYL_Temp10.Items.Add("5.8");
		this.PYL_Temp10.Items.Add("5.7");
		this.PYL_Temp10.Items.Add("5.6");
		this.PYL_Temp10.Items.Add("5.5");
		this.PYL_Temp10.Items.Add("5.4");
		this.PYL_Temp10.Items.Add("5.3");
		this.PYL_Temp10.Items.Add("5.2");
		this.PYL_Temp10.Items.Add("5.1");
		this.PYL_Temp10.Items.Add("5.0");
		this.PYL_Temp10.Items.Add("4.9");
		this.PYL_Temp10.Items.Add("4.8");
		this.PYL_Temp10.Items.Add("4.7");
		this.PYL_Temp10.Items.Add("4.6");
		this.PYL_Temp10.Items.Add("4.5");
		this.PYL_Temp10.Items.Add("4.4");
		this.PYL_Temp10.Items.Add("4.3");
		this.PYL_Temp10.Items.Add("4.2");
		this.PYL_Temp10.Items.Add("4.1");
		this.PYL_Temp10.Items.Add("4.0");
		this.PYL_Temp10.Items.Add("3.9");
		this.PYL_Temp10.Items.Add("3.8");
		this.PYL_Temp10.Items.Add("3.7");
		this.PYL_Temp10.Items.Add("3.6");
		this.PYL_Temp10.Items.Add("3.5");
		this.PYL_Temp10.Items.Add("3.4");
		this.PYL_Temp10.Items.Add("3.3");
		this.PYL_Temp10.Items.Add("3.2");
		this.PYL_Temp10.Items.Add("3.1");
		this.PYL_Temp10.Items.Add("3.0");
		this.PYL_Temp10.Items.Add("2.9");
		this.PYL_Temp10.Items.Add("2.8");
		this.PYL_Temp10.Items.Add("2.7");
		this.PYL_Temp10.Items.Add("2.6");
		this.PYL_Temp10.Items.Add("2.5");
		this.PYL_Temp10.Items.Add("2.4");
		this.PYL_Temp10.Items.Add("2.3");
		this.PYL_Temp10.Items.Add("2.2");
		this.PYL_Temp10.Items.Add("2.1");
		this.PYL_Temp10.Items.Add("2.0");
		this.PYL_Temp10.Items.Add("1.9");
		this.PYL_Temp10.Items.Add("1.8");
		this.PYL_Temp10.Items.Add("1.7");
		this.PYL_Temp10.Items.Add("1.6");
		this.PYL_Temp10.Items.Add("1.5");
		this.PYL_Temp10.Items.Add("1.4");
		this.PYL_Temp10.Items.Add("1.3");
		this.PYL_Temp10.Items.Add("1.2");
		this.PYL_Temp10.Items.Add("1.1");
		this.PYL_Temp10.Items.Add("1.0");
		this.PYL_Temp10.Items.Add("0.9");
		this.PYL_Temp10.Items.Add("0.8");
		this.PYL_Temp10.Items.Add("0.7");
		this.PYL_Temp10.Items.Add("0.6");
		this.PYL_Temp10.Items.Add("0.5");
		this.PYL_Temp10.Items.Add("0.4");
		this.PYL_Temp10.Items.Add("0.3");
		this.PYL_Temp10.Items.Add("0.2");
		this.PYL_Temp10.Items.Add("0.1");
		this.PYL_Temp10.Items.Add("0.0");
		this.PYL_Temp10.Items.Add("-0.1");
		this.PYL_Temp10.Items.Add("-0.2");
		this.PYL_Temp10.Items.Add("-0.3");
		this.PYL_Temp10.Items.Add("-0.4");
		this.PYL_Temp10.Items.Add("-0.5");
		this.PYL_Temp10.Items.Add("-0.6");
		this.PYL_Temp10.Items.Add("-0.7");
		this.PYL_Temp10.Items.Add("-0.8");
		this.PYL_Temp10.Items.Add("-0.9");
		this.PYL_Temp10.Items.Add("-1.0");
		this.PYL_Temp10.Items.Add("-1.1");
		this.PYL_Temp10.Items.Add("-1.2");
		this.PYL_Temp10.Items.Add("-1.3");
		this.PYL_Temp10.Items.Add("-1.4");
		this.PYL_Temp10.Items.Add("-1.5");
		this.PYL_Temp10.Items.Add("-1.6");
		this.PYL_Temp10.Items.Add("-1.7");
		this.PYL_Temp10.Items.Add("-1.8");
		this.PYL_Temp10.Items.Add("-1.9");
		this.PYL_Temp10.Items.Add("-2.0");
		this.PYL_Temp10.Items.Add("-2.1");
		this.PYL_Temp10.Items.Add("-2.2");
		this.PYL_Temp10.Items.Add("-2.3");
		this.PYL_Temp10.Items.Add("-2.4");
		this.PYL_Temp10.Items.Add("-2.5");
		this.PYL_Temp10.Items.Add("-2.6");
		this.PYL_Temp10.Items.Add("-2.7");
		this.PYL_Temp10.Items.Add("-2.8");
		this.PYL_Temp10.Items.Add("-2.9");
		this.PYL_Temp10.Items.Add("-3.0");
		this.PYL_Temp10.Items.Add("-3.1");
		this.PYL_Temp10.Items.Add("-3.2");
		this.PYL_Temp10.Items.Add("-3.3");
		this.PYL_Temp10.Items.Add("-3.4");
		this.PYL_Temp10.Items.Add("-3.5");
		this.PYL_Temp10.Items.Add("-3.6");
		this.PYL_Temp10.Items.Add("-3.7");
		this.PYL_Temp10.Items.Add("-3.8");
		this.PYL_Temp10.Items.Add("-3.9");
		this.PYL_Temp10.Items.Add("-4.0");
		this.PYL_Temp10.Items.Add("-4.1");
		this.PYL_Temp10.Items.Add("-4.2");
		this.PYL_Temp10.Items.Add("-4.3");
		this.PYL_Temp10.Items.Add("-4.4");
		this.PYL_Temp10.Items.Add("-4.5");
		this.PYL_Temp10.Items.Add("-4.6");
		this.PYL_Temp10.Items.Add("-4.7");
		this.PYL_Temp10.Items.Add("-4.8");
		this.PYL_Temp10.Items.Add("-4.9");
		this.PYL_Temp10.Items.Add("-5.0");
		this.PYL_Temp10.Items.Add("-5.1");
		this.PYL_Temp10.Items.Add("-5.2");
		this.PYL_Temp10.Items.Add("-5.3");
		this.PYL_Temp10.Items.Add("-5.4");
		this.PYL_Temp10.Items.Add("-5.5");
		this.PYL_Temp10.Items.Add("-5.6");
		this.PYL_Temp10.Items.Add("-5.7");
		this.PYL_Temp10.Items.Add("-5.8");
		this.PYL_Temp10.Items.Add("-5.9");
		this.PYL_Temp10.Items.Add("-6.0");
		this.PYL_Temp10.Items.Add("-6.1");
		this.PYL_Temp10.Items.Add("-6.2");
		this.PYL_Temp10.Items.Add("-6.3");
		this.PYL_Temp10.Items.Add("-6.4");
		this.PYL_Temp10.Items.Add("-6.5");
		this.PYL_Temp10.Items.Add("-6.6");
		this.PYL_Temp10.Items.Add("-6.7");
		this.PYL_Temp10.Items.Add("-6.8");
		this.PYL_Temp10.Items.Add("-6.9");
		this.PYL_Temp10.Items.Add("-7.0");
		this.PYL_Temp10.Items.Add("-7.1");
		this.PYL_Temp10.Items.Add("-7.2");
		this.PYL_Temp10.Items.Add("-7.3");
		this.PYL_Temp10.Items.Add("-7.4");
		this.PYL_Temp10.Items.Add("-7.5");
		this.PYL_Temp10.Items.Add("-7.6");
		this.PYL_Temp10.Items.Add("-7.7");
		this.PYL_Temp10.Items.Add("-7.8");
		this.PYL_Temp10.Items.Add("-7.9");
		this.PYL_Temp10.Items.Add("-8.0");
		this.PYL_Temp10.Items.Add("-8.1");
		this.PYL_Temp10.Items.Add("-8.2");
		this.PYL_Temp10.Items.Add("-8.3");
		this.PYL_Temp10.Items.Add("-8.4");
		this.PYL_Temp10.Items.Add("-8.5");
		this.PYL_Temp10.Items.Add("-8.6");
		this.PYL_Temp10.Items.Add("-8.7");
		this.PYL_Temp10.Items.Add("-8.8");
		this.PYL_Temp10.Items.Add("-8.9");
		this.PYL_Temp10.Items.Add("-9.0");
		this.PYL_Temp10.Items.Add("-9.1");
		this.PYL_Temp10.Items.Add("-9.2");
		this.PYL_Temp10.Items.Add("-9.3");
		this.PYL_Temp10.Items.Add("-9.4");
		this.PYL_Temp10.Items.Add("-9.5");
		this.PYL_Temp10.Items.Add("-9.6");
		this.PYL_Temp10.Items.Add("-9.7");
		this.PYL_Temp10.Items.Add("-9.8");
		this.PYL_Temp10.Items.Add("-9.9");
		this.PYL_Temp10.Items.Add("-10.0");
		this.PYL_Temp10.Items.Add("-10.1");
		this.PYL_Temp10.Items.Add("-10.2");
		this.PYL_Temp10.Items.Add("-10.3");
		this.PYL_Temp10.Items.Add("-10.4");
		this.PYL_Temp10.Items.Add("-10.5");
		this.PYL_Temp10.Items.Add("-10.6");
		this.PYL_Temp10.Items.Add("-10.7");
		this.PYL_Temp10.Items.Add("-10.8");
		this.PYL_Temp10.Items.Add("-10.9");
		this.PYL_Temp10.Items.Add("-11.0");
		this.PYL_Temp10.Items.Add("-11.1");
		this.PYL_Temp10.Items.Add("-11.2");
		this.PYL_Temp10.Items.Add("-11.3");
		this.PYL_Temp10.Items.Add("-11.4");
		this.PYL_Temp10.Items.Add("-11.5");
		this.PYL_Temp10.Items.Add("-11.6");
		this.PYL_Temp10.Items.Add("-11.7");
		this.PYL_Temp10.Items.Add("-11.8");
		this.PYL_Temp10.Items.Add("-1.9");
		this.PYL_Temp10.Items.Add("-12.0");
		this.PYL_Temp10.Items.Add("-12.1");
		this.PYL_Temp10.Items.Add("-12.2");
		this.PYL_Temp10.Items.Add("-12.3");
		this.PYL_Temp10.Items.Add("-12.4");
		this.PYL_Temp10.Items.Add("-12.5");
		this.PYL_Temp10.Items.Add("-12.6");
		this.PYL_Temp10.Items.Add("-12.7");
		this.PYL_Temp10.Items.Add("-12.8");
		this.PYL_Temp10.Items.Add("-12.9");
		this.PYL_Temp10.Items.Add("-13.0");
		this.PYL_Temp10.Items.Add("-13.1");
		this.PYL_Temp10.Items.Add("-13.2");
		this.PYL_Temp10.Items.Add("-13.3");
		this.PYL_Temp10.Items.Add("-13.4");
		this.PYL_Temp10.Items.Add("-13.5");
		this.PYL_Temp10.Items.Add("-13.6");
		this.PYL_Temp10.Items.Add("-13.7");
		this.PYL_Temp10.Items.Add("-13.8");
		this.PYL_Temp10.Items.Add("-13.9");
		this.PYL_Temp10.Items.Add("-14.0");
		this.PYL_Temp10.Items.Add("-14.1");
		this.PYL_Temp10.Items.Add("-14.2");
		this.PYL_Temp10.Items.Add("-14.3");
		this.PYL_Temp10.Items.Add("-14.4");
		this.PYL_Temp10.Items.Add("-14.5");
		this.PYL_Temp10.Items.Add("-14.6");
		this.PYL_Temp10.Items.Add("-14.7");
		this.PYL_Temp10.Items.Add("-14.8");
		this.PYL_Temp10.Items.Add("-14.9");
		this.PYL_Temp10.Items.Add("-15.0");
		this.PYL_Temp10.Items.Add("-15.1");
		this.PYL_Temp10.Items.Add("-15.2");
		this.PYL_Temp10.Items.Add("-15.3");
		this.PYL_Temp10.Items.Add("-15.4");
		this.PYL_Temp10.Items.Add("-15.5");
		this.PYL_Temp10.Items.Add("-15.6");
		this.PYL_Temp10.Items.Add("-15.7");
		this.PYL_Temp10.Items.Add("-15.8");
		this.PYL_Temp10.Items.Add("-15.9");
		this.PYL_Temp10.Items.Add("-16.0");
		this.PYL_Temp10.Items.Add("-16.1");
		this.PYL_Temp10.Items.Add("-16.2");
		this.PYL_Temp10.Items.Add("-16.3");
		this.PYL_Temp10.Items.Add("-16.4");
		this.PYL_Temp10.Items.Add("-16.5");
		this.PYL_Temp10.Items.Add("-16.6");
		this.PYL_Temp10.Items.Add("-16.7");
		this.PYL_Temp10.Items.Add("-16.8");
		this.PYL_Temp10.Items.Add("-16.9");
		this.PYL_Temp10.Items.Add("-17.0");
		this.PYL_Temp10.Items.Add("-17.1");
		this.PYL_Temp10.Items.Add("-17.2");
		this.PYL_Temp10.Items.Add("-17.3");
		this.PYL_Temp10.Items.Add("-17.4");
		this.PYL_Temp10.Items.Add("-17.5");
		this.PYL_Temp10.Items.Add("-17.6");
		this.PYL_Temp10.Items.Add("-17.7");
		this.PYL_Temp10.Items.Add("-17.8");
		this.PYL_Temp10.Items.Add("-17.9");
		this.PYL_Temp10.Items.Add("-18.0");
		this.PYL_Temp10.Items.Add("-18.1");
		this.PYL_Temp10.Items.Add("-18.2");
		this.PYL_Temp10.Items.Add("-18.3");
		this.PYL_Temp10.Items.Add("-18.4");
		this.PYL_Temp10.Items.Add("-18.5");
		this.PYL_Temp10.Items.Add("-18.6");
		this.PYL_Temp10.Items.Add("-18.7");
		this.PYL_Temp10.Items.Add("-18.8");
		this.PYL_Temp10.Items.Add("-18.9");
		this.PYL_Temp10.Items.Add("-19.0");
		this.PYL_Temp10.Items.Add("-19.1");
		this.PYL_Temp10.Items.Add("-19.2");
		this.PYL_Temp10.Items.Add("-19.3");
		this.PYL_Temp10.Items.Add("-19.4");
		this.PYL_Temp10.Items.Add("-19.5");
		this.PYL_Temp10.Items.Add("-19.6");
		this.PYL_Temp10.Items.Add("-19.7");
		this.PYL_Temp10.Items.Add("-19.8");
		this.PYL_Temp10.Items.Add("-19.9");
		this.PYL_Temp10.Items.Add("-20.0");
		this.PYL_Temp10.Location = new System.Drawing.Point(543, 540);
		this.PYL_Temp10.Name = "PYL_Temp10";
		this.PYL_Temp10.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp10.TabIndex = 114;
		this.PYL_Temp10.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label72.AutoSize = true;
		this.label72.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label72.Location = new System.Drawing.Point(429, 542);
		this.label72.Name = "label72";
		this.label72.Size = new System.Drawing.Size(124, 21);
		this.label72.TabIndex = 113;
		this.label72.Text = "第10路偏移量：";
		this.label73.AutoSize = true;
		this.label73.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label73.Location = new System.Drawing.Point(605, 504);
		this.label73.Name = "label73";
		this.label73.Size = new System.Drawing.Size(26, 22);
		this.label73.TabIndex = 111;
		this.label73.Text = "℃";
		this.SET_PYL9.Location = new System.Drawing.Point(730, 500);
		this.SET_PYL9.Name = "SET_PYL9";
		this.SET_PYL9.Size = new System.Drawing.Size(57, 29);
		this.SET_PYL9.TabIndex = 110;
		this.SET_PYL9.Text = "设置";
		this.SET_PYL9.UseVisualStyleBackColor = true;
		this.SET_PYL9.Click += new System.EventHandler(SET_PYL9_Click);
		this.Read_PYL9.Location = new System.Drawing.Point(650, 500);
		this.Read_PYL9.Name = "Read_PYL9";
		this.Read_PYL9.Size = new System.Drawing.Size(57, 29);
		this.Read_PYL9.TabIndex = 107;
		this.Read_PYL9.Text = "读取";
		this.Read_PYL9.UseVisualStyleBackColor = true;
		this.Read_PYL9.Click += new System.EventHandler(Read_PYL9_Click);
		this.PYL_Temp9.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp9.Items.Add("10.0");
		this.PYL_Temp9.Items.Add("9.9");
		this.PYL_Temp9.Items.Add("9.8");
		this.PYL_Temp9.Items.Add("9.7");
		this.PYL_Temp9.Items.Add("9.6");
		this.PYL_Temp9.Items.Add("9.5");
		this.PYL_Temp9.Items.Add("9.4");
		this.PYL_Temp9.Items.Add("9.3");
		this.PYL_Temp9.Items.Add("9.2");
		this.PYL_Temp9.Items.Add("9.1");
		this.PYL_Temp9.Items.Add("9.0");
		this.PYL_Temp9.Items.Add("8.9");
		this.PYL_Temp9.Items.Add("8.8");
		this.PYL_Temp9.Items.Add("8.7");
		this.PYL_Temp9.Items.Add("8.6");
		this.PYL_Temp9.Items.Add("8.5");
		this.PYL_Temp9.Items.Add("8.4");
		this.PYL_Temp9.Items.Add("8.3");
		this.PYL_Temp9.Items.Add("8.2");
		this.PYL_Temp9.Items.Add("8.1");
		this.PYL_Temp9.Items.Add("8.0");
		this.PYL_Temp9.Items.Add("7.9");
		this.PYL_Temp9.Items.Add("7.8");
		this.PYL_Temp9.Items.Add("7.7");
		this.PYL_Temp9.Items.Add("7.6");
		this.PYL_Temp9.Items.Add("7.5");
		this.PYL_Temp9.Items.Add("7.4");
		this.PYL_Temp9.Items.Add("7.3");
		this.PYL_Temp9.Items.Add("7.2");
		this.PYL_Temp9.Items.Add("7.1");
		this.PYL_Temp9.Items.Add("7.0");
		this.PYL_Temp9.Items.Add("6.9");
		this.PYL_Temp9.Items.Add("6.8");
		this.PYL_Temp9.Items.Add("6.7");
		this.PYL_Temp9.Items.Add("6.6");
		this.PYL_Temp9.Items.Add("6.5");
		this.PYL_Temp9.Items.Add("6.4");
		this.PYL_Temp9.Items.Add("6.3");
		this.PYL_Temp9.Items.Add("6.2");
		this.PYL_Temp9.Items.Add("6.1");
		this.PYL_Temp9.Items.Add("6.0");
		this.PYL_Temp9.Items.Add("5.9");
		this.PYL_Temp9.Items.Add("5.8");
		this.PYL_Temp9.Items.Add("5.7");
		this.PYL_Temp9.Items.Add("5.6");
		this.PYL_Temp9.Items.Add("5.5");
		this.PYL_Temp9.Items.Add("5.4");
		this.PYL_Temp9.Items.Add("5.3");
		this.PYL_Temp9.Items.Add("5.2");
		this.PYL_Temp9.Items.Add("5.1");
		this.PYL_Temp9.Items.Add("5.0");
		this.PYL_Temp9.Items.Add("4.9");
		this.PYL_Temp9.Items.Add("4.8");
		this.PYL_Temp9.Items.Add("4.7");
		this.PYL_Temp9.Items.Add("4.6");
		this.PYL_Temp9.Items.Add("4.5");
		this.PYL_Temp9.Items.Add("4.4");
		this.PYL_Temp9.Items.Add("4.3");
		this.PYL_Temp9.Items.Add("4.2");
		this.PYL_Temp9.Items.Add("4.1");
		this.PYL_Temp9.Items.Add("4.0");
		this.PYL_Temp9.Items.Add("3.9");
		this.PYL_Temp9.Items.Add("3.8");
		this.PYL_Temp9.Items.Add("3.7");
		this.PYL_Temp9.Items.Add("3.6");
		this.PYL_Temp9.Items.Add("3.5");
		this.PYL_Temp9.Items.Add("3.4");
		this.PYL_Temp9.Items.Add("3.3");
		this.PYL_Temp9.Items.Add("3.2");
		this.PYL_Temp9.Items.Add("3.1");
		this.PYL_Temp9.Items.Add("3.0");
		this.PYL_Temp9.Items.Add("2.9");
		this.PYL_Temp9.Items.Add("2.8");
		this.PYL_Temp9.Items.Add("2.7");
		this.PYL_Temp9.Items.Add("2.6");
		this.PYL_Temp9.Items.Add("2.5");
		this.PYL_Temp9.Items.Add("2.4");
		this.PYL_Temp9.Items.Add("2.3");
		this.PYL_Temp9.Items.Add("2.2");
		this.PYL_Temp9.Items.Add("2.1");
		this.PYL_Temp9.Items.Add("2.0");
		this.PYL_Temp9.Items.Add("1.9");
		this.PYL_Temp9.Items.Add("1.8");
		this.PYL_Temp9.Items.Add("1.7");
		this.PYL_Temp9.Items.Add("1.6");
		this.PYL_Temp9.Items.Add("1.5");
		this.PYL_Temp9.Items.Add("1.4");
		this.PYL_Temp9.Items.Add("1.3");
		this.PYL_Temp9.Items.Add("1.2");
		this.PYL_Temp9.Items.Add("1.1");
		this.PYL_Temp9.Items.Add("1.0");
		this.PYL_Temp9.Items.Add("0.9");
		this.PYL_Temp9.Items.Add("0.8");
		this.PYL_Temp9.Items.Add("0.7");
		this.PYL_Temp9.Items.Add("0.6");
		this.PYL_Temp9.Items.Add("0.5");
		this.PYL_Temp9.Items.Add("0.4");
		this.PYL_Temp9.Items.Add("0.3");
		this.PYL_Temp9.Items.Add("0.2");
		this.PYL_Temp9.Items.Add("0.1");
		this.PYL_Temp9.Items.Add("0.0");
		this.PYL_Temp9.Items.Add("-0.1");
		this.PYL_Temp9.Items.Add("-0.2");
		this.PYL_Temp9.Items.Add("-0.3");
		this.PYL_Temp9.Items.Add("-0.4");
		this.PYL_Temp9.Items.Add("-0.5");
		this.PYL_Temp9.Items.Add("-0.6");
		this.PYL_Temp9.Items.Add("-0.7");
		this.PYL_Temp9.Items.Add("-0.8");
		this.PYL_Temp9.Items.Add("-0.9");
		this.PYL_Temp9.Items.Add("-1.0");
		this.PYL_Temp9.Items.Add("-1.1");
		this.PYL_Temp9.Items.Add("-1.2");
		this.PYL_Temp9.Items.Add("-1.3");
		this.PYL_Temp9.Items.Add("-1.4");
		this.PYL_Temp9.Items.Add("-1.5");
		this.PYL_Temp9.Items.Add("-1.6");
		this.PYL_Temp9.Items.Add("-1.7");
		this.PYL_Temp9.Items.Add("-1.8");
		this.PYL_Temp9.Items.Add("-1.9");
		this.PYL_Temp9.Items.Add("-2.0");
		this.PYL_Temp9.Items.Add("-2.1");
		this.PYL_Temp9.Items.Add("-2.2");
		this.PYL_Temp9.Items.Add("-2.3");
		this.PYL_Temp9.Items.Add("-2.4");
		this.PYL_Temp9.Items.Add("-2.5");
		this.PYL_Temp9.Items.Add("-2.6");
		this.PYL_Temp9.Items.Add("-2.7");
		this.PYL_Temp9.Items.Add("-2.8");
		this.PYL_Temp9.Items.Add("-2.9");
		this.PYL_Temp9.Items.Add("-3.0");
		this.PYL_Temp9.Items.Add("-3.1");
		this.PYL_Temp9.Items.Add("-3.2");
		this.PYL_Temp9.Items.Add("-3.3");
		this.PYL_Temp9.Items.Add("-3.4");
		this.PYL_Temp9.Items.Add("-3.5");
		this.PYL_Temp9.Items.Add("-3.6");
		this.PYL_Temp9.Items.Add("-3.7");
		this.PYL_Temp9.Items.Add("-3.8");
		this.PYL_Temp9.Items.Add("-3.9");
		this.PYL_Temp9.Items.Add("-4.0");
		this.PYL_Temp9.Items.Add("-4.1");
		this.PYL_Temp9.Items.Add("-4.2");
		this.PYL_Temp9.Items.Add("-4.3");
		this.PYL_Temp9.Items.Add("-4.4");
		this.PYL_Temp9.Items.Add("-4.5");
		this.PYL_Temp9.Items.Add("-4.6");
		this.PYL_Temp9.Items.Add("-4.7");
		this.PYL_Temp9.Items.Add("-4.8");
		this.PYL_Temp9.Items.Add("-4.9");
		this.PYL_Temp9.Items.Add("-5.0");
		this.PYL_Temp9.Items.Add("-5.1");
		this.PYL_Temp9.Items.Add("-5.2");
		this.PYL_Temp9.Items.Add("-5.3");
		this.PYL_Temp9.Items.Add("-5.4");
		this.PYL_Temp9.Items.Add("-5.5");
		this.PYL_Temp9.Items.Add("-5.6");
		this.PYL_Temp9.Items.Add("-5.7");
		this.PYL_Temp9.Items.Add("-5.8");
		this.PYL_Temp9.Items.Add("-5.9");
		this.PYL_Temp9.Items.Add("-6.0");
		this.PYL_Temp9.Items.Add("-6.1");
		this.PYL_Temp9.Items.Add("-6.2");
		this.PYL_Temp9.Items.Add("-6.3");
		this.PYL_Temp9.Items.Add("-6.4");
		this.PYL_Temp9.Items.Add("-6.5");
		this.PYL_Temp9.Items.Add("-6.6");
		this.PYL_Temp9.Items.Add("-6.7");
		this.PYL_Temp9.Items.Add("-6.8");
		this.PYL_Temp9.Items.Add("-6.9");
		this.PYL_Temp9.Items.Add("-7.0");
		this.PYL_Temp9.Items.Add("-7.1");
		this.PYL_Temp9.Items.Add("-7.2");
		this.PYL_Temp9.Items.Add("-7.3");
		this.PYL_Temp9.Items.Add("-7.4");
		this.PYL_Temp9.Items.Add("-7.5");
		this.PYL_Temp9.Items.Add("-7.6");
		this.PYL_Temp9.Items.Add("-7.7");
		this.PYL_Temp9.Items.Add("-7.8");
		this.PYL_Temp9.Items.Add("-7.9");
		this.PYL_Temp9.Items.Add("-8.0");
		this.PYL_Temp9.Items.Add("-8.1");
		this.PYL_Temp9.Items.Add("-8.2");
		this.PYL_Temp9.Items.Add("-8.3");
		this.PYL_Temp9.Items.Add("-8.4");
		this.PYL_Temp9.Items.Add("-8.5");
		this.PYL_Temp9.Items.Add("-8.6");
		this.PYL_Temp9.Items.Add("-8.7");
		this.PYL_Temp9.Items.Add("-8.8");
		this.PYL_Temp9.Items.Add("-8.9");
		this.PYL_Temp9.Items.Add("-9.0");
		this.PYL_Temp9.Items.Add("-9.1");
		this.PYL_Temp9.Items.Add("-9.2");
		this.PYL_Temp9.Items.Add("-9.3");
		this.PYL_Temp9.Items.Add("-9.4");
		this.PYL_Temp9.Items.Add("-9.5");
		this.PYL_Temp9.Items.Add("-9.6");
		this.PYL_Temp9.Items.Add("-9.7");
		this.PYL_Temp9.Items.Add("-9.8");
		this.PYL_Temp9.Items.Add("-9.9");
		this.PYL_Temp9.Items.Add("-10.0");
		this.PYL_Temp9.Items.Add("-10.1");
		this.PYL_Temp9.Items.Add("-10.2");
		this.PYL_Temp9.Items.Add("-10.3");
		this.PYL_Temp9.Items.Add("-10.4");
		this.PYL_Temp9.Items.Add("-10.5");
		this.PYL_Temp9.Items.Add("-10.6");
		this.PYL_Temp9.Items.Add("-10.7");
		this.PYL_Temp9.Items.Add("-10.8");
		this.PYL_Temp9.Items.Add("-10.9");
		this.PYL_Temp9.Items.Add("-11.0");
		this.PYL_Temp9.Items.Add("-11.1");
		this.PYL_Temp9.Items.Add("-11.2");
		this.PYL_Temp9.Items.Add("-11.3");
		this.PYL_Temp9.Items.Add("-11.4");
		this.PYL_Temp9.Items.Add("-11.5");
		this.PYL_Temp9.Items.Add("-11.6");
		this.PYL_Temp9.Items.Add("-11.7");
		this.PYL_Temp9.Items.Add("-11.8");
		this.PYL_Temp9.Items.Add("-1.9");
		this.PYL_Temp9.Items.Add("-12.0");
		this.PYL_Temp9.Items.Add("-12.1");
		this.PYL_Temp9.Items.Add("-12.2");
		this.PYL_Temp9.Items.Add("-12.3");
		this.PYL_Temp9.Items.Add("-12.4");
		this.PYL_Temp9.Items.Add("-12.5");
		this.PYL_Temp9.Items.Add("-12.6");
		this.PYL_Temp9.Items.Add("-12.7");
		this.PYL_Temp9.Items.Add("-12.8");
		this.PYL_Temp9.Items.Add("-12.9");
		this.PYL_Temp9.Items.Add("-13.0");
		this.PYL_Temp9.Items.Add("-13.1");
		this.PYL_Temp9.Items.Add("-13.2");
		this.PYL_Temp9.Items.Add("-13.3");
		this.PYL_Temp9.Items.Add("-13.4");
		this.PYL_Temp9.Items.Add("-13.5");
		this.PYL_Temp9.Items.Add("-13.6");
		this.PYL_Temp9.Items.Add("-13.7");
		this.PYL_Temp9.Items.Add("-13.8");
		this.PYL_Temp9.Items.Add("-13.9");
		this.PYL_Temp9.Items.Add("-14.0");
		this.PYL_Temp9.Items.Add("-14.1");
		this.PYL_Temp9.Items.Add("-14.2");
		this.PYL_Temp9.Items.Add("-14.3");
		this.PYL_Temp9.Items.Add("-14.4");
		this.PYL_Temp9.Items.Add("-14.5");
		this.PYL_Temp9.Items.Add("-14.6");
		this.PYL_Temp9.Items.Add("-14.7");
		this.PYL_Temp9.Items.Add("-14.8");
		this.PYL_Temp9.Items.Add("-14.9");
		this.PYL_Temp9.Items.Add("-15.0");
		this.PYL_Temp9.Items.Add("-15.1");
		this.PYL_Temp9.Items.Add("-15.2");
		this.PYL_Temp9.Items.Add("-15.3");
		this.PYL_Temp9.Items.Add("-15.4");
		this.PYL_Temp9.Items.Add("-15.5");
		this.PYL_Temp9.Items.Add("-15.6");
		this.PYL_Temp9.Items.Add("-15.7");
		this.PYL_Temp9.Items.Add("-15.8");
		this.PYL_Temp9.Items.Add("-15.9");
		this.PYL_Temp9.Items.Add("-16.0");
		this.PYL_Temp9.Items.Add("-16.1");
		this.PYL_Temp9.Items.Add("-16.2");
		this.PYL_Temp9.Items.Add("-16.3");
		this.PYL_Temp9.Items.Add("-16.4");
		this.PYL_Temp9.Items.Add("-16.5");
		this.PYL_Temp9.Items.Add("-16.6");
		this.PYL_Temp9.Items.Add("-16.7");
		this.PYL_Temp9.Items.Add("-16.8");
		this.PYL_Temp9.Items.Add("-16.9");
		this.PYL_Temp9.Items.Add("-17.0");
		this.PYL_Temp9.Items.Add("-17.1");
		this.PYL_Temp9.Items.Add("-17.2");
		this.PYL_Temp9.Items.Add("-17.3");
		this.PYL_Temp9.Items.Add("-17.4");
		this.PYL_Temp9.Items.Add("-17.5");
		this.PYL_Temp9.Items.Add("-17.6");
		this.PYL_Temp9.Items.Add("-17.7");
		this.PYL_Temp9.Items.Add("-17.8");
		this.PYL_Temp9.Items.Add("-17.9");
		this.PYL_Temp9.Items.Add("-18.0");
		this.PYL_Temp9.Items.Add("-18.1");
		this.PYL_Temp9.Items.Add("-18.2");
		this.PYL_Temp9.Items.Add("-18.3");
		this.PYL_Temp9.Items.Add("-18.4");
		this.PYL_Temp9.Items.Add("-18.5");
		this.PYL_Temp9.Items.Add("-18.6");
		this.PYL_Temp9.Items.Add("-18.7");
		this.PYL_Temp9.Items.Add("-18.8");
		this.PYL_Temp9.Items.Add("-18.9");
		this.PYL_Temp9.Items.Add("-19.0");
		this.PYL_Temp9.Items.Add("-19.1");
		this.PYL_Temp9.Items.Add("-19.2");
		this.PYL_Temp9.Items.Add("-19.3");
		this.PYL_Temp9.Items.Add("-19.4");
		this.PYL_Temp9.Items.Add("-19.5");
		this.PYL_Temp9.Items.Add("-19.6");
		this.PYL_Temp9.Items.Add("-19.7");
		this.PYL_Temp9.Items.Add("-19.8");
		this.PYL_Temp9.Items.Add("-19.9");
		this.PYL_Temp9.Items.Add("-20.0");
		this.PYL_Temp9.Location = new System.Drawing.Point(543, 500);
		this.PYL_Temp9.Name = "PYL_Temp9";
		this.PYL_Temp9.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp9.TabIndex = 109;
		this.PYL_Temp9.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label74.AutoSize = true;
		this.label74.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label74.Location = new System.Drawing.Point(429, 502);
		this.label74.Name = "label74";
		this.label74.Size = new System.Drawing.Size(115, 21);
		this.label74.TabIndex = 108;
		this.label74.Text = "第9路偏移量：";
		this.timer3.Tick += new System.EventHandler(timer3_Tick);
		this.button1.Location = new System.Drawing.Point(324, 5);
		this.button1.Margin = new System.Windows.Forms.Padding(4);
		this.button1.Name = "button1";
		this.button1.Size = new System.Drawing.Size(49, 32);
		this.button1.TabIndex = 147;
		this.button1.Text = "读取";
		this.button1.UseVisualStyleBackColor = true;
		this.button1.Click += new System.EventHandler(button1_Click_1);
		this.button5.Location = new System.Drawing.Point(361, 254);
		this.button5.Margin = new System.Windows.Forms.Padding(4);
		this.button5.Name = "button5";
		this.button5.Size = new System.Drawing.Size(83, 30);
		this.button5.TabIndex = 157;
		this.button5.Text = "选择路径.....";
		this.button5.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
		this.button5.UseVisualStyleBackColor = true;
		this.button5.Click += new System.EventHandler(button5_Click);
		this.domainUpDown1.Items.Add("40");
		this.domainUpDown1.Items.Add("39");
		this.domainUpDown1.Items.Add("38");
		this.domainUpDown1.Items.Add("37");
		this.domainUpDown1.Items.Add("36");
		this.domainUpDown1.Items.Add("35");
		this.domainUpDown1.Items.Add("34");
		this.domainUpDown1.Items.Add("33");
		this.domainUpDown1.Items.Add("32");
		this.domainUpDown1.Items.Add("31");
		this.domainUpDown1.Items.Add("30");
		this.domainUpDown1.Items.Add("29");
		this.domainUpDown1.Items.Add("28");
		this.domainUpDown1.Items.Add("27");
		this.domainUpDown1.Items.Add("26");
		this.domainUpDown1.Items.Add("25");
		this.domainUpDown1.Items.Add("24");
		this.domainUpDown1.Items.Add("23");
		this.domainUpDown1.Items.Add("22");
		this.domainUpDown1.Items.Add("21");
		this.domainUpDown1.Items.Add("20");
		this.domainUpDown1.Items.Add("19");
		this.domainUpDown1.Items.Add("18");
		this.domainUpDown1.Items.Add("17");
		this.domainUpDown1.Items.Add("16");
		this.domainUpDown1.Items.Add("15");
		this.domainUpDown1.Items.Add("14");
		this.domainUpDown1.Items.Add("13");
		this.domainUpDown1.Items.Add("12");
		this.domainUpDown1.Items.Add("11");
		this.domainUpDown1.Items.Add("10");
		this.domainUpDown1.Items.Add("9");
		this.domainUpDown1.Items.Add("8");
		this.domainUpDown1.Items.Add("7");
		this.domainUpDown1.Items.Add("6");
		this.domainUpDown1.Items.Add("5");
		this.domainUpDown1.Items.Add("4");
		this.domainUpDown1.Items.Add("3");
		this.domainUpDown1.Items.Add("2");
		this.domainUpDown1.Items.Add("1");
		this.domainUpDown1.Location = new System.Drawing.Point(281, 257);
		this.domainUpDown1.Name = "domainUpDown1";
		this.domainUpDown1.Size = new System.Drawing.Size(58, 25);
		this.domainUpDown1.TabIndex = 158;
		this.domainUpDown1.Text = "1";
		this.domainUpDown1.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.domainUpDown1.SelectedItemChanged += new System.EventHandler(domainUpDown1_SelectedItemChanged_1);
		this.label77.AutoSize = true;
		this.label77.Location = new System.Drawing.Point(185, 262);
		this.label77.Name = "label77";
		this.label77.Size = new System.Drawing.Size(91, 15);
		this.label77.TabIndex = 159;
		this.label77.Text = "存储间隔(S)";
		this.textBox2.Location = new System.Drawing.Point(456, 257);
		this.textBox2.Name = "textBox2";
		this.textBox2.Size = new System.Drawing.Size(230, 25);
		this.textBox2.TabIndex = 160;
		this.textBox2.Text = "    ";
		this.textBox2.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox2.TextChanged += new System.EventHandler(textBox2_TextChanged_1);
		this.button6.Location = new System.Drawing.Point(716, 254);
		this.button6.Margin = new System.Windows.Forms.Padding(4);
		this.button6.Name = "button6";
		this.button6.Size = new System.Drawing.Size(81, 30);
		this.button6.TabIndex = 161;
		this.button6.Text = "启动存储";
		this.button6.TextAlign = System.Drawing.ContentAlignment.MiddleLeft;
		this.button6.UseVisualStyleBackColor = true;
		this.button6.Click += new System.EventHandler(button6_Click);
		this.timer4.Tick += new System.EventHandler(timer4_Tick);
		this.temp_save_dat.Location = new System.Drawing.Point(819, 257);
		this.temp_save_dat.Name = "temp_save_dat";
		this.temp_save_dat.Size = new System.Drawing.Size(20, 25);
		this.temp_save_dat.TabIndex = 162;
		this.temp_save_dat.Text = "      ";
		this.temp_save_dat.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.button2.BackColor = System.Drawing.Color.Cyan;
		this.button2.Cursor = System.Windows.Forms.Cursors.Default;
		this.button2.Font = new System.Drawing.Font("微软雅黑", 14.25f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.button2.ForeColor = System.Drawing.Color.Red;
		this.button2.Location = new System.Drawing.Point(433, 49);
		this.button2.Name = "button2";
		this.button2.Size = new System.Drawing.Size(101, 33);
		this.button2.TabIndex = 164;
		this.button2.Text = "恢复出厂";
		this.button2.UseVisualStyleBackColor = false;
		this.button2.Click += new System.EventHandler(button2_Click_2);
		this.button13.Font = new System.Drawing.Font("宋体", 11.25f);
		this.button13.Location = new System.Drawing.Point(330, 81);
		this.button13.Margin = new System.Windows.Forms.Padding(4);
		this.button13.Name = "button13";
		this.button13.Size = new System.Drawing.Size(94, 32);
		this.button13.TabIndex = 171;
		this.button13.Text = "设置校验位";
		this.button13.UseVisualStyleBackColor = true;
		this.button13.Click += new System.EventHandler(button13_Click);
		this.label75.AutoSize = true;
		this.label75.Font = new System.Drawing.Font("宋体", 11.25f);
		this.label75.Location = new System.Drawing.Point(191, 89);
		this.label75.Name = "label75";
		this.label75.Size = new System.Drawing.Size(52, 15);
		this.label75.TabIndex = 169;
		this.label75.Text = "校验位";
		this.comboBox2.Font = new System.Drawing.Font("宋体", 11.25f);
		this.comboBox2.FormattingEnabled = true;
		this.comboBox2.Items.AddRange(new object[3] { "None", "Odd", "Even" });
		this.comboBox2.Location = new System.Drawing.Point(253, 85);
		this.comboBox2.Margin = new System.Windows.Forms.Padding(4);
		this.comboBox2.Name = "comboBox2";
		this.comboBox2.Size = new System.Drawing.Size(65, 23);
		this.comboBox2.TabIndex = 170;
		this.comboBox2.Text = "None";
		this.comboBox2.SelectedIndexChanged += new System.EventHandler(comboBox2_SelectedIndexChanged_1);
		this.button7.Location = new System.Drawing.Point(327, 121);
		this.button7.Margin = new System.Windows.Forms.Padding(4);
		this.button7.Name = "button7";
		this.button7.Size = new System.Drawing.Size(49, 32);
		this.button7.TabIndex = 175;
		this.button7.Text = "读取";
		this.button7.UseVisualStyleBackColor = true;
		this.button7.Click += new System.EventHandler(button7_Click);
		this.button9.Location = new System.Drawing.Point(380, 121);
		this.button9.Margin = new System.Windows.Forms.Padding(4);
		this.button9.Name = "button9";
		this.button9.Size = new System.Drawing.Size(49, 32);
		this.button9.TabIndex = 174;
		this.button9.Text = "设置";
		this.button9.UseVisualStyleBackColor = true;
		this.button9.Click += new System.EventHandler(button9_Click);
		this.label76.AutoSize = true;
		this.label76.Location = new System.Drawing.Point(192, 132);
		this.label76.Name = "label76";
		this.label76.Size = new System.Drawing.Size(52, 15);
		this.label76.TabIndex = 173;
		this.label76.Text = "电阻值";
		this.comboBox3.FormattingEnabled = true;
		this.comboBox3.Items.AddRange(new object[7] { "1K", "5K", "10K", "15K", "20K", "50K", "100K" });
		this.comboBox3.Location = new System.Drawing.Point(253, 127);
		this.comboBox3.Margin = new System.Windows.Forms.Padding(4);
		this.comboBox3.Name = "comboBox3";
		this.comboBox3.Size = new System.Drawing.Size(70, 23);
		this.comboBox3.TabIndex = 176;
		this.comboBox3.Text = "10K";
		this.comboBox3.SelectedIndexChanged += new System.EventHandler(comboBox3_SelectedIndexChanged);
		this.comboBox4.FormattingEnabled = true;
		this.comboBox4.Items.AddRange(new object[6] { "3950", "3435", "3375", "3910", "3470", "3380" });
		this.comboBox4.Location = new System.Drawing.Point(253, 162);
		this.comboBox4.Margin = new System.Windows.Forms.Padding(4);
		this.comboBox4.Name = "comboBox4";
		this.comboBox4.Size = new System.Drawing.Size(70, 23);
		this.comboBox4.TabIndex = 180;
		this.comboBox4.Text = "3950";
		this.comboBox4.SelectedIndexChanged += new System.EventHandler(comboBox4_SelectedIndexChanged);
		this.button10.Location = new System.Drawing.Point(327, 156);
		this.button10.Margin = new System.Windows.Forms.Padding(4);
		this.button10.Name = "button10";
		this.button10.Size = new System.Drawing.Size(49, 32);
		this.button10.TabIndex = 179;
		this.button10.Text = "读取";
		this.button10.UseVisualStyleBackColor = true;
		this.button10.Click += new System.EventHandler(button10_Click);
		this.button11.Location = new System.Drawing.Point(380, 156);
		this.button11.Margin = new System.Windows.Forms.Padding(4);
		this.button11.Name = "button11";
		this.button11.Size = new System.Drawing.Size(49, 32);
		this.button11.TabIndex = 178;
		this.button11.Text = "设置";
		this.button11.UseVisualStyleBackColor = true;
		this.button11.Click += new System.EventHandler(button11_Click);
		this.label78.AutoSize = true;
		this.label78.Location = new System.Drawing.Point(204, 165);
		this.label78.Name = "label78";
		this.label78.Size = new System.Drawing.Size(30, 15);
		this.label78.TabIndex = 177;
		this.label78.Text = "B值";
		this.button15.Location = new System.Drawing.Point(757, 213);
		this.button15.Margin = new System.Windows.Forms.Padding(4);
		this.button15.Name = "button15";
		this.button15.Size = new System.Drawing.Size(49, 32);
		this.button15.TabIndex = 189;
		this.button15.Text = "读取";
		this.button15.UseVisualStyleBackColor = true;
		this.button15.Click += new System.EventHandler(button15_Click);
		this.button16.Location = new System.Drawing.Point(812, 213);
		this.button16.Margin = new System.Windows.Forms.Padding(4);
		this.button16.Name = "button16";
		this.button16.Size = new System.Drawing.Size(49, 32);
		this.button16.TabIndex = 188;
		this.button16.Text = "设置";
		this.button16.UseVisualStyleBackColor = true;
		this.button16.Click += new System.EventHandler(button16_Click);
		this.label79.AutoSize = true;
		this.label79.Location = new System.Drawing.Point(557, 219);
		this.label79.Name = "label79";
		this.label79.Size = new System.Drawing.Size(75, 15);
		this.label79.TabIndex = 187;
		this.label79.Text = "任意的B值";
		this.button17.Location = new System.Drawing.Point(757, 178);
		this.button17.Margin = new System.Windows.Forms.Padding(4);
		this.button17.Name = "button17";
		this.button17.Size = new System.Drawing.Size(49, 32);
		this.button17.TabIndex = 185;
		this.button17.Text = "读取";
		this.button17.UseVisualStyleBackColor = true;
		this.button17.Click += new System.EventHandler(button17_Click);
		this.button18.Location = new System.Drawing.Point(812, 178);
		this.button18.Margin = new System.Windows.Forms.Padding(4);
		this.button18.Name = "button18";
		this.button18.Size = new System.Drawing.Size(49, 32);
		this.button18.TabIndex = 184;
		this.button18.Text = "设置";
		this.button18.UseVisualStyleBackColor = true;
		this.button18.Click += new System.EventHandler(button18_Click);
		this.label80.AutoSize = true;
		this.label80.Location = new System.Drawing.Point(547, 187);
		this.label80.Name = "label80";
		this.label80.Size = new System.Drawing.Size(97, 15);
		this.label80.TabIndex = 183;
		this.label80.Text = "任意的电阻值";
		this.textBox4.Location = new System.Drawing.Point(650, 184);
		this.textBox4.Name = "textBox4";
		this.textBox4.Size = new System.Drawing.Size(68, 25);
		this.textBox4.TabIndex = 190;
		this.textBox4.Text = "2000";
		this.textBox4.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.textBox21.Location = new System.Drawing.Point(650, 219);
		this.textBox21.Name = "textBox21";
		this.textBox21.Size = new System.Drawing.Size(68, 25);
		this.textBox21.TabIndex = 191;
		this.textBox21.Text = "3950";
		this.textBox21.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.label81.AutoSize = true;
		this.label81.Location = new System.Drawing.Point(724, 187);
		this.label81.Name = "label81";
		this.label81.Size = new System.Drawing.Size(22, 15);
		this.label81.TabIndex = 192;
		this.label81.Text = "Ω";
		this.checkBox6.AutoSize = true;
		this.checkBox6.Location = new System.Drawing.Point(484, 198);
		this.checkBox6.Name = "checkBox6";
		this.checkBox6.Size = new System.Drawing.Size(57, 19);
		this.checkBox6.TabIndex = 193;
		this.checkBox6.Text = "24路";
		this.checkBox6.UseVisualStyleBackColor = true;
		this.checkBox6.CheckedChanged += new System.EventHandler(checkBox6_CheckedChanged_1);
		this.label98.AutoSize = true;
		this.label98.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label98.Location = new System.Drawing.Point(1006, 780);
		this.label98.Name = "label98";
		this.label98.Size = new System.Drawing.Size(26, 22);
		this.label98.TabIndex = 233;
		this.label98.Text = "℃";
		this.button19.Location = new System.Drawing.Point(1131, 776);
		this.button19.Name = "button19";
		this.button19.Size = new System.Drawing.Size(57, 29);
		this.button19.TabIndex = 232;
		this.button19.Text = "设置";
		this.button19.UseVisualStyleBackColor = true;
		this.button19.Click += new System.EventHandler(button19_Click);
		this.button20.Location = new System.Drawing.Point(1052, 776);
		this.button20.Name = "button20";
		this.button20.Size = new System.Drawing.Size(57, 29);
		this.button20.TabIndex = 229;
		this.button20.Text = "读取";
		this.button20.UseVisualStyleBackColor = true;
		this.button20.Click += new System.EventHandler(button20_Click);
		this.PYL_Temp24.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp24.Items.Add("10.0");
		this.PYL_Temp24.Items.Add("9.9");
		this.PYL_Temp24.Items.Add("9.8");
		this.PYL_Temp24.Items.Add("9.7");
		this.PYL_Temp24.Items.Add("9.6");
		this.PYL_Temp24.Items.Add("9.5");
		this.PYL_Temp24.Items.Add("9.4");
		this.PYL_Temp24.Items.Add("9.3");
		this.PYL_Temp24.Items.Add("9.2");
		this.PYL_Temp24.Items.Add("9.1");
		this.PYL_Temp24.Items.Add("9.0");
		this.PYL_Temp24.Items.Add("8.9");
		this.PYL_Temp24.Items.Add("8.8");
		this.PYL_Temp24.Items.Add("8.7");
		this.PYL_Temp24.Items.Add("8.6");
		this.PYL_Temp24.Items.Add("8.5");
		this.PYL_Temp24.Items.Add("8.4");
		this.PYL_Temp24.Items.Add("8.3");
		this.PYL_Temp24.Items.Add("8.2");
		this.PYL_Temp24.Items.Add("8.1");
		this.PYL_Temp24.Items.Add("8.0");
		this.PYL_Temp24.Items.Add("7.9");
		this.PYL_Temp24.Items.Add("7.8");
		this.PYL_Temp24.Items.Add("7.7");
		this.PYL_Temp24.Items.Add("7.6");
		this.PYL_Temp24.Items.Add("7.5");
		this.PYL_Temp24.Items.Add("7.4");
		this.PYL_Temp24.Items.Add("7.3");
		this.PYL_Temp24.Items.Add("7.2");
		this.PYL_Temp24.Items.Add("7.1");
		this.PYL_Temp24.Items.Add("7.0");
		this.PYL_Temp24.Items.Add("6.9");
		this.PYL_Temp24.Items.Add("6.8");
		this.PYL_Temp24.Items.Add("6.7");
		this.PYL_Temp24.Items.Add("6.6");
		this.PYL_Temp24.Items.Add("6.5");
		this.PYL_Temp24.Items.Add("6.4");
		this.PYL_Temp24.Items.Add("6.3");
		this.PYL_Temp24.Items.Add("6.2");
		this.PYL_Temp24.Items.Add("6.1");
		this.PYL_Temp24.Items.Add("6.0");
		this.PYL_Temp24.Items.Add("5.9");
		this.PYL_Temp24.Items.Add("5.8");
		this.PYL_Temp24.Items.Add("5.7");
		this.PYL_Temp24.Items.Add("5.6");
		this.PYL_Temp24.Items.Add("5.5");
		this.PYL_Temp24.Items.Add("5.4");
		this.PYL_Temp24.Items.Add("5.3");
		this.PYL_Temp24.Items.Add("5.2");
		this.PYL_Temp24.Items.Add("5.1");
		this.PYL_Temp24.Items.Add("5.0");
		this.PYL_Temp24.Items.Add("4.9");
		this.PYL_Temp24.Items.Add("4.8");
		this.PYL_Temp24.Items.Add("4.7");
		this.PYL_Temp24.Items.Add("4.6");
		this.PYL_Temp24.Items.Add("4.5");
		this.PYL_Temp24.Items.Add("4.4");
		this.PYL_Temp24.Items.Add("4.3");
		this.PYL_Temp24.Items.Add("4.2");
		this.PYL_Temp24.Items.Add("4.1");
		this.PYL_Temp24.Items.Add("4.0");
		this.PYL_Temp24.Items.Add("3.9");
		this.PYL_Temp24.Items.Add("3.8");
		this.PYL_Temp24.Items.Add("3.7");
		this.PYL_Temp24.Items.Add("3.6");
		this.PYL_Temp24.Items.Add("3.5");
		this.PYL_Temp24.Items.Add("3.4");
		this.PYL_Temp24.Items.Add("3.3");
		this.PYL_Temp24.Items.Add("3.2");
		this.PYL_Temp24.Items.Add("3.1");
		this.PYL_Temp24.Items.Add("3.0");
		this.PYL_Temp24.Items.Add("2.9");
		this.PYL_Temp24.Items.Add("2.8");
		this.PYL_Temp24.Items.Add("2.7");
		this.PYL_Temp24.Items.Add("2.6");
		this.PYL_Temp24.Items.Add("2.5");
		this.PYL_Temp24.Items.Add("2.4");
		this.PYL_Temp24.Items.Add("2.3");
		this.PYL_Temp24.Items.Add("2.2");
		this.PYL_Temp24.Items.Add("2.1");
		this.PYL_Temp24.Items.Add("2.0");
		this.PYL_Temp24.Items.Add("1.9");
		this.PYL_Temp24.Items.Add("1.8");
		this.PYL_Temp24.Items.Add("1.7");
		this.PYL_Temp24.Items.Add("1.6");
		this.PYL_Temp24.Items.Add("1.5");
		this.PYL_Temp24.Items.Add("1.4");
		this.PYL_Temp24.Items.Add("1.3");
		this.PYL_Temp24.Items.Add("1.2");
		this.PYL_Temp24.Items.Add("1.1");
		this.PYL_Temp24.Items.Add("1.0");
		this.PYL_Temp24.Items.Add("0.9");
		this.PYL_Temp24.Items.Add("0.8");
		this.PYL_Temp24.Items.Add("0.7");
		this.PYL_Temp24.Items.Add("0.6");
		this.PYL_Temp24.Items.Add("0.5");
		this.PYL_Temp24.Items.Add("0.4");
		this.PYL_Temp24.Items.Add("0.3");
		this.PYL_Temp24.Items.Add("0.2");
		this.PYL_Temp24.Items.Add("0.1");
		this.PYL_Temp24.Items.Add("0.0");
		this.PYL_Temp24.Items.Add("-0.1");
		this.PYL_Temp24.Items.Add("-0.2");
		this.PYL_Temp24.Items.Add("-0.3");
		this.PYL_Temp24.Items.Add("-0.4");
		this.PYL_Temp24.Items.Add("-0.5");
		this.PYL_Temp24.Items.Add("-0.6");
		this.PYL_Temp24.Items.Add("-0.7");
		this.PYL_Temp24.Items.Add("-0.8");
		this.PYL_Temp24.Items.Add("-0.9");
		this.PYL_Temp24.Items.Add("-1.0");
		this.PYL_Temp24.Items.Add("-1.1");
		this.PYL_Temp24.Items.Add("-1.2");
		this.PYL_Temp24.Items.Add("-1.3");
		this.PYL_Temp24.Items.Add("-1.4");
		this.PYL_Temp24.Items.Add("-1.5");
		this.PYL_Temp24.Items.Add("-1.6");
		this.PYL_Temp24.Items.Add("-1.7");
		this.PYL_Temp24.Items.Add("-1.8");
		this.PYL_Temp24.Items.Add("-1.9");
		this.PYL_Temp24.Items.Add("-2.0");
		this.PYL_Temp24.Items.Add("-2.1");
		this.PYL_Temp24.Items.Add("-2.2");
		this.PYL_Temp24.Items.Add("-2.3");
		this.PYL_Temp24.Items.Add("-2.4");
		this.PYL_Temp24.Items.Add("-2.5");
		this.PYL_Temp24.Items.Add("-2.6");
		this.PYL_Temp24.Items.Add("-2.7");
		this.PYL_Temp24.Items.Add("-2.8");
		this.PYL_Temp24.Items.Add("-2.9");
		this.PYL_Temp24.Items.Add("-3.0");
		this.PYL_Temp24.Items.Add("-3.1");
		this.PYL_Temp24.Items.Add("-3.2");
		this.PYL_Temp24.Items.Add("-3.3");
		this.PYL_Temp24.Items.Add("-3.4");
		this.PYL_Temp24.Items.Add("-3.5");
		this.PYL_Temp24.Items.Add("-3.6");
		this.PYL_Temp24.Items.Add("-3.7");
		this.PYL_Temp24.Items.Add("-3.8");
		this.PYL_Temp24.Items.Add("-3.9");
		this.PYL_Temp24.Items.Add("-4.0");
		this.PYL_Temp24.Items.Add("-4.1");
		this.PYL_Temp24.Items.Add("-4.2");
		this.PYL_Temp24.Items.Add("-4.3");
		this.PYL_Temp24.Items.Add("-4.4");
		this.PYL_Temp24.Items.Add("-4.5");
		this.PYL_Temp24.Items.Add("-4.6");
		this.PYL_Temp24.Items.Add("-4.7");
		this.PYL_Temp24.Items.Add("-4.8");
		this.PYL_Temp24.Items.Add("-4.9");
		this.PYL_Temp24.Items.Add("-5.0");
		this.PYL_Temp24.Items.Add("-5.1");
		this.PYL_Temp24.Items.Add("-5.2");
		this.PYL_Temp24.Items.Add("-5.3");
		this.PYL_Temp24.Items.Add("-5.4");
		this.PYL_Temp24.Items.Add("-5.5");
		this.PYL_Temp24.Items.Add("-5.6");
		this.PYL_Temp24.Items.Add("-5.7");
		this.PYL_Temp24.Items.Add("-5.8");
		this.PYL_Temp24.Items.Add("-5.9");
		this.PYL_Temp24.Items.Add("-6.0");
		this.PYL_Temp24.Items.Add("-6.1");
		this.PYL_Temp24.Items.Add("-6.2");
		this.PYL_Temp24.Items.Add("-6.3");
		this.PYL_Temp24.Items.Add("-6.4");
		this.PYL_Temp24.Items.Add("-6.5");
		this.PYL_Temp24.Items.Add("-6.6");
		this.PYL_Temp24.Items.Add("-6.7");
		this.PYL_Temp24.Items.Add("-6.8");
		this.PYL_Temp24.Items.Add("-6.9");
		this.PYL_Temp24.Items.Add("-7.0");
		this.PYL_Temp24.Items.Add("-7.1");
		this.PYL_Temp24.Items.Add("-7.2");
		this.PYL_Temp24.Items.Add("-7.3");
		this.PYL_Temp24.Items.Add("-7.4");
		this.PYL_Temp24.Items.Add("-7.5");
		this.PYL_Temp24.Items.Add("-7.6");
		this.PYL_Temp24.Items.Add("-7.7");
		this.PYL_Temp24.Items.Add("-7.8");
		this.PYL_Temp24.Items.Add("-7.9");
		this.PYL_Temp24.Items.Add("-8.0");
		this.PYL_Temp24.Items.Add("-8.1");
		this.PYL_Temp24.Items.Add("-8.2");
		this.PYL_Temp24.Items.Add("-8.3");
		this.PYL_Temp24.Items.Add("-8.4");
		this.PYL_Temp24.Items.Add("-8.5");
		this.PYL_Temp24.Items.Add("-8.6");
		this.PYL_Temp24.Items.Add("-8.7");
		this.PYL_Temp24.Items.Add("-8.8");
		this.PYL_Temp24.Items.Add("-8.9");
		this.PYL_Temp24.Items.Add("-9.0");
		this.PYL_Temp24.Items.Add("-9.1");
		this.PYL_Temp24.Items.Add("-9.2");
		this.PYL_Temp24.Items.Add("-9.3");
		this.PYL_Temp24.Items.Add("-9.4");
		this.PYL_Temp24.Items.Add("-9.5");
		this.PYL_Temp24.Items.Add("-9.6");
		this.PYL_Temp24.Items.Add("-9.7");
		this.PYL_Temp24.Items.Add("-9.8");
		this.PYL_Temp24.Items.Add("-9.9");
		this.PYL_Temp24.Items.Add("-10.0");
		this.PYL_Temp24.Items.Add("-10.1");
		this.PYL_Temp24.Items.Add("-10.2");
		this.PYL_Temp24.Items.Add("-10.3");
		this.PYL_Temp24.Items.Add("-10.4");
		this.PYL_Temp24.Items.Add("-10.5");
		this.PYL_Temp24.Items.Add("-10.6");
		this.PYL_Temp24.Items.Add("-10.7");
		this.PYL_Temp24.Items.Add("-10.8");
		this.PYL_Temp24.Items.Add("-10.9");
		this.PYL_Temp24.Items.Add("-11.0");
		this.PYL_Temp24.Items.Add("-11.1");
		this.PYL_Temp24.Items.Add("-11.2");
		this.PYL_Temp24.Items.Add("-11.3");
		this.PYL_Temp24.Items.Add("-11.4");
		this.PYL_Temp24.Items.Add("-11.5");
		this.PYL_Temp24.Items.Add("-11.6");
		this.PYL_Temp24.Items.Add("-11.7");
		this.PYL_Temp24.Items.Add("-11.8");
		this.PYL_Temp24.Items.Add("-1.9");
		this.PYL_Temp24.Items.Add("-12.0");
		this.PYL_Temp24.Items.Add("-12.1");
		this.PYL_Temp24.Items.Add("-12.2");
		this.PYL_Temp24.Items.Add("-12.3");
		this.PYL_Temp24.Items.Add("-12.4");
		this.PYL_Temp24.Items.Add("-12.5");
		this.PYL_Temp24.Items.Add("-12.6");
		this.PYL_Temp24.Items.Add("-12.7");
		this.PYL_Temp24.Items.Add("-12.8");
		this.PYL_Temp24.Items.Add("-12.9");
		this.PYL_Temp24.Items.Add("-13.0");
		this.PYL_Temp24.Items.Add("-13.1");
		this.PYL_Temp24.Items.Add("-13.2");
		this.PYL_Temp24.Items.Add("-13.3");
		this.PYL_Temp24.Items.Add("-13.4");
		this.PYL_Temp24.Items.Add("-13.5");
		this.PYL_Temp24.Items.Add("-13.6");
		this.PYL_Temp24.Items.Add("-13.7");
		this.PYL_Temp24.Items.Add("-13.8");
		this.PYL_Temp24.Items.Add("-13.9");
		this.PYL_Temp24.Items.Add("-14.0");
		this.PYL_Temp24.Items.Add("-14.1");
		this.PYL_Temp24.Items.Add("-14.2");
		this.PYL_Temp24.Items.Add("-14.3");
		this.PYL_Temp24.Items.Add("-14.4");
		this.PYL_Temp24.Items.Add("-14.5");
		this.PYL_Temp24.Items.Add("-14.6");
		this.PYL_Temp24.Items.Add("-14.7");
		this.PYL_Temp24.Items.Add("-14.8");
		this.PYL_Temp24.Items.Add("-14.9");
		this.PYL_Temp24.Items.Add("-15.0");
		this.PYL_Temp24.Items.Add("-15.1");
		this.PYL_Temp24.Items.Add("-15.2");
		this.PYL_Temp24.Items.Add("-15.3");
		this.PYL_Temp24.Items.Add("-15.4");
		this.PYL_Temp24.Items.Add("-15.5");
		this.PYL_Temp24.Items.Add("-15.6");
		this.PYL_Temp24.Items.Add("-15.7");
		this.PYL_Temp24.Items.Add("-15.8");
		this.PYL_Temp24.Items.Add("-15.9");
		this.PYL_Temp24.Items.Add("-16.0");
		this.PYL_Temp24.Items.Add("-16.1");
		this.PYL_Temp24.Items.Add("-16.2");
		this.PYL_Temp24.Items.Add("-16.3");
		this.PYL_Temp24.Items.Add("-16.4");
		this.PYL_Temp24.Items.Add("-16.5");
		this.PYL_Temp24.Items.Add("-16.6");
		this.PYL_Temp24.Items.Add("-16.7");
		this.PYL_Temp24.Items.Add("-16.8");
		this.PYL_Temp24.Items.Add("-16.9");
		this.PYL_Temp24.Items.Add("-17.0");
		this.PYL_Temp24.Items.Add("-17.1");
		this.PYL_Temp24.Items.Add("-17.2");
		this.PYL_Temp24.Items.Add("-17.3");
		this.PYL_Temp24.Items.Add("-17.4");
		this.PYL_Temp24.Items.Add("-17.5");
		this.PYL_Temp24.Items.Add("-17.6");
		this.PYL_Temp24.Items.Add("-17.7");
		this.PYL_Temp24.Items.Add("-17.8");
		this.PYL_Temp24.Items.Add("-17.9");
		this.PYL_Temp24.Items.Add("-18.0");
		this.PYL_Temp24.Items.Add("-18.1");
		this.PYL_Temp24.Items.Add("-18.2");
		this.PYL_Temp24.Items.Add("-18.3");
		this.PYL_Temp24.Items.Add("-18.4");
		this.PYL_Temp24.Items.Add("-18.5");
		this.PYL_Temp24.Items.Add("-18.6");
		this.PYL_Temp24.Items.Add("-18.7");
		this.PYL_Temp24.Items.Add("-18.8");
		this.PYL_Temp24.Items.Add("-18.9");
		this.PYL_Temp24.Items.Add("-19.0");
		this.PYL_Temp24.Items.Add("-19.1");
		this.PYL_Temp24.Items.Add("-19.2");
		this.PYL_Temp24.Items.Add("-19.3");
		this.PYL_Temp24.Items.Add("-19.4");
		this.PYL_Temp24.Items.Add("-19.5");
		this.PYL_Temp24.Items.Add("-19.6");
		this.PYL_Temp24.Items.Add("-19.7");
		this.PYL_Temp24.Items.Add("-19.8");
		this.PYL_Temp24.Items.Add("-19.9");
		this.PYL_Temp24.Items.Add("-20.0");
		this.PYL_Temp24.Location = new System.Drawing.Point(944, 776);
		this.PYL_Temp24.Name = "PYL_Temp24";
		this.PYL_Temp24.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp24.TabIndex = 231;
		this.PYL_Temp24.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.PYL_Temp24.SelectedItemChanged += new System.EventHandler(PYL_Temp24_SelectedItemChanged);
		this.label99.AutoSize = true;
		this.label99.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label99.Location = new System.Drawing.Point(830, 778);
		this.label99.Name = "label99";
		this.label99.Size = new System.Drawing.Size(124, 21);
		this.label99.TabIndex = 230;
		this.label99.Text = "第24路偏移量：";
		this.label100.AutoSize = true;
		this.label100.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label100.Location = new System.Drawing.Point(1007, 741);
		this.label100.Name = "label100";
		this.label100.Size = new System.Drawing.Size(26, 22);
		this.label100.TabIndex = 228;
		this.label100.Text = "℃";
		this.button21.Location = new System.Drawing.Point(1132, 737);
		this.button21.Name = "button21";
		this.button21.Size = new System.Drawing.Size(57, 29);
		this.button21.TabIndex = 227;
		this.button21.Text = "设置";
		this.button21.UseVisualStyleBackColor = true;
		this.button21.Click += new System.EventHandler(button21_Click);
		this.button22.Location = new System.Drawing.Point(1052, 737);
		this.button22.Name = "button22";
		this.button22.Size = new System.Drawing.Size(57, 29);
		this.button22.TabIndex = 224;
		this.button22.Text = "读取";
		this.button22.UseVisualStyleBackColor = true;
		this.button22.Click += new System.EventHandler(button22_Click);
		this.PYL_Temp23.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp23.Items.Add("10.0");
		this.PYL_Temp23.Items.Add("9.9");
		this.PYL_Temp23.Items.Add("9.8");
		this.PYL_Temp23.Items.Add("9.7");
		this.PYL_Temp23.Items.Add("9.6");
		this.PYL_Temp23.Items.Add("9.5");
		this.PYL_Temp23.Items.Add("9.4");
		this.PYL_Temp23.Items.Add("9.3");
		this.PYL_Temp23.Items.Add("9.2");
		this.PYL_Temp23.Items.Add("9.1");
		this.PYL_Temp23.Items.Add("9.0");
		this.PYL_Temp23.Items.Add("8.9");
		this.PYL_Temp23.Items.Add("8.8");
		this.PYL_Temp23.Items.Add("8.7");
		this.PYL_Temp23.Items.Add("8.6");
		this.PYL_Temp23.Items.Add("8.5");
		this.PYL_Temp23.Items.Add("8.4");
		this.PYL_Temp23.Items.Add("8.3");
		this.PYL_Temp23.Items.Add("8.2");
		this.PYL_Temp23.Items.Add("8.1");
		this.PYL_Temp23.Items.Add("8.0");
		this.PYL_Temp23.Items.Add("7.9");
		this.PYL_Temp23.Items.Add("7.8");
		this.PYL_Temp23.Items.Add("7.7");
		this.PYL_Temp23.Items.Add("7.6");
		this.PYL_Temp23.Items.Add("7.5");
		this.PYL_Temp23.Items.Add("7.4");
		this.PYL_Temp23.Items.Add("7.3");
		this.PYL_Temp23.Items.Add("7.2");
		this.PYL_Temp23.Items.Add("7.1");
		this.PYL_Temp23.Items.Add("7.0");
		this.PYL_Temp23.Items.Add("6.9");
		this.PYL_Temp23.Items.Add("6.8");
		this.PYL_Temp23.Items.Add("6.7");
		this.PYL_Temp23.Items.Add("6.6");
		this.PYL_Temp23.Items.Add("6.5");
		this.PYL_Temp23.Items.Add("6.4");
		this.PYL_Temp23.Items.Add("6.3");
		this.PYL_Temp23.Items.Add("6.2");
		this.PYL_Temp23.Items.Add("6.1");
		this.PYL_Temp23.Items.Add("6.0");
		this.PYL_Temp23.Items.Add("5.9");
		this.PYL_Temp23.Items.Add("5.8");
		this.PYL_Temp23.Items.Add("5.7");
		this.PYL_Temp23.Items.Add("5.6");
		this.PYL_Temp23.Items.Add("5.5");
		this.PYL_Temp23.Items.Add("5.4");
		this.PYL_Temp23.Items.Add("5.3");
		this.PYL_Temp23.Items.Add("5.2");
		this.PYL_Temp23.Items.Add("5.1");
		this.PYL_Temp23.Items.Add("5.0");
		this.PYL_Temp23.Items.Add("4.9");
		this.PYL_Temp23.Items.Add("4.8");
		this.PYL_Temp23.Items.Add("4.7");
		this.PYL_Temp23.Items.Add("4.6");
		this.PYL_Temp23.Items.Add("4.5");
		this.PYL_Temp23.Items.Add("4.4");
		this.PYL_Temp23.Items.Add("4.3");
		this.PYL_Temp23.Items.Add("4.2");
		this.PYL_Temp23.Items.Add("4.1");
		this.PYL_Temp23.Items.Add("4.0");
		this.PYL_Temp23.Items.Add("3.9");
		this.PYL_Temp23.Items.Add("3.8");
		this.PYL_Temp23.Items.Add("3.7");
		this.PYL_Temp23.Items.Add("3.6");
		this.PYL_Temp23.Items.Add("3.5");
		this.PYL_Temp23.Items.Add("3.4");
		this.PYL_Temp23.Items.Add("3.3");
		this.PYL_Temp23.Items.Add("3.2");
		this.PYL_Temp23.Items.Add("3.1");
		this.PYL_Temp23.Items.Add("3.0");
		this.PYL_Temp23.Items.Add("2.9");
		this.PYL_Temp23.Items.Add("2.8");
		this.PYL_Temp23.Items.Add("2.7");
		this.PYL_Temp23.Items.Add("2.6");
		this.PYL_Temp23.Items.Add("2.5");
		this.PYL_Temp23.Items.Add("2.4");
		this.PYL_Temp23.Items.Add("2.3");
		this.PYL_Temp23.Items.Add("2.2");
		this.PYL_Temp23.Items.Add("2.1");
		this.PYL_Temp23.Items.Add("2.0");
		this.PYL_Temp23.Items.Add("1.9");
		this.PYL_Temp23.Items.Add("1.8");
		this.PYL_Temp23.Items.Add("1.7");
		this.PYL_Temp23.Items.Add("1.6");
		this.PYL_Temp23.Items.Add("1.5");
		this.PYL_Temp23.Items.Add("1.4");
		this.PYL_Temp23.Items.Add("1.3");
		this.PYL_Temp23.Items.Add("1.2");
		this.PYL_Temp23.Items.Add("1.1");
		this.PYL_Temp23.Items.Add("1.0");
		this.PYL_Temp23.Items.Add("0.9");
		this.PYL_Temp23.Items.Add("0.8");
		this.PYL_Temp23.Items.Add("0.7");
		this.PYL_Temp23.Items.Add("0.6");
		this.PYL_Temp23.Items.Add("0.5");
		this.PYL_Temp23.Items.Add("0.4");
		this.PYL_Temp23.Items.Add("0.3");
		this.PYL_Temp23.Items.Add("0.2");
		this.PYL_Temp23.Items.Add("0.1");
		this.PYL_Temp23.Items.Add("0.0");
		this.PYL_Temp23.Items.Add("-0.1");
		this.PYL_Temp23.Items.Add("-0.2");
		this.PYL_Temp23.Items.Add("-0.3");
		this.PYL_Temp23.Items.Add("-0.4");
		this.PYL_Temp23.Items.Add("-0.5");
		this.PYL_Temp23.Items.Add("-0.6");
		this.PYL_Temp23.Items.Add("-0.7");
		this.PYL_Temp23.Items.Add("-0.8");
		this.PYL_Temp23.Items.Add("-0.9");
		this.PYL_Temp23.Items.Add("-1.0");
		this.PYL_Temp23.Items.Add("-1.1");
		this.PYL_Temp23.Items.Add("-1.2");
		this.PYL_Temp23.Items.Add("-1.3");
		this.PYL_Temp23.Items.Add("-1.4");
		this.PYL_Temp23.Items.Add("-1.5");
		this.PYL_Temp23.Items.Add("-1.6");
		this.PYL_Temp23.Items.Add("-1.7");
		this.PYL_Temp23.Items.Add("-1.8");
		this.PYL_Temp23.Items.Add("-1.9");
		this.PYL_Temp23.Items.Add("-2.0");
		this.PYL_Temp23.Items.Add("-2.1");
		this.PYL_Temp23.Items.Add("-2.2");
		this.PYL_Temp23.Items.Add("-2.3");
		this.PYL_Temp23.Items.Add("-2.4");
		this.PYL_Temp23.Items.Add("-2.5");
		this.PYL_Temp23.Items.Add("-2.6");
		this.PYL_Temp23.Items.Add("-2.7");
		this.PYL_Temp23.Items.Add("-2.8");
		this.PYL_Temp23.Items.Add("-2.9");
		this.PYL_Temp23.Items.Add("-3.0");
		this.PYL_Temp23.Items.Add("-3.1");
		this.PYL_Temp23.Items.Add("-3.2");
		this.PYL_Temp23.Items.Add("-3.3");
		this.PYL_Temp23.Items.Add("-3.4");
		this.PYL_Temp23.Items.Add("-3.5");
		this.PYL_Temp23.Items.Add("-3.6");
		this.PYL_Temp23.Items.Add("-3.7");
		this.PYL_Temp23.Items.Add("-3.8");
		this.PYL_Temp23.Items.Add("-3.9");
		this.PYL_Temp23.Items.Add("-4.0");
		this.PYL_Temp23.Items.Add("-4.1");
		this.PYL_Temp23.Items.Add("-4.2");
		this.PYL_Temp23.Items.Add("-4.3");
		this.PYL_Temp23.Items.Add("-4.4");
		this.PYL_Temp23.Items.Add("-4.5");
		this.PYL_Temp23.Items.Add("-4.6");
		this.PYL_Temp23.Items.Add("-4.7");
		this.PYL_Temp23.Items.Add("-4.8");
		this.PYL_Temp23.Items.Add("-4.9");
		this.PYL_Temp23.Items.Add("-5.0");
		this.PYL_Temp23.Items.Add("-5.1");
		this.PYL_Temp23.Items.Add("-5.2");
		this.PYL_Temp23.Items.Add("-5.3");
		this.PYL_Temp23.Items.Add("-5.4");
		this.PYL_Temp23.Items.Add("-5.5");
		this.PYL_Temp23.Items.Add("-5.6");
		this.PYL_Temp23.Items.Add("-5.7");
		this.PYL_Temp23.Items.Add("-5.8");
		this.PYL_Temp23.Items.Add("-5.9");
		this.PYL_Temp23.Items.Add("-6.0");
		this.PYL_Temp23.Items.Add("-6.1");
		this.PYL_Temp23.Items.Add("-6.2");
		this.PYL_Temp23.Items.Add("-6.3");
		this.PYL_Temp23.Items.Add("-6.4");
		this.PYL_Temp23.Items.Add("-6.5");
		this.PYL_Temp23.Items.Add("-6.6");
		this.PYL_Temp23.Items.Add("-6.7");
		this.PYL_Temp23.Items.Add("-6.8");
		this.PYL_Temp23.Items.Add("-6.9");
		this.PYL_Temp23.Items.Add("-7.0");
		this.PYL_Temp23.Items.Add("-7.1");
		this.PYL_Temp23.Items.Add("-7.2");
		this.PYL_Temp23.Items.Add("-7.3");
		this.PYL_Temp23.Items.Add("-7.4");
		this.PYL_Temp23.Items.Add("-7.5");
		this.PYL_Temp23.Items.Add("-7.6");
		this.PYL_Temp23.Items.Add("-7.7");
		this.PYL_Temp23.Items.Add("-7.8");
		this.PYL_Temp23.Items.Add("-7.9");
		this.PYL_Temp23.Items.Add("-8.0");
		this.PYL_Temp23.Items.Add("-8.1");
		this.PYL_Temp23.Items.Add("-8.2");
		this.PYL_Temp23.Items.Add("-8.3");
		this.PYL_Temp23.Items.Add("-8.4");
		this.PYL_Temp23.Items.Add("-8.5");
		this.PYL_Temp23.Items.Add("-8.6");
		this.PYL_Temp23.Items.Add("-8.7");
		this.PYL_Temp23.Items.Add("-8.8");
		this.PYL_Temp23.Items.Add("-8.9");
		this.PYL_Temp23.Items.Add("-9.0");
		this.PYL_Temp23.Items.Add("-9.1");
		this.PYL_Temp23.Items.Add("-9.2");
		this.PYL_Temp23.Items.Add("-9.3");
		this.PYL_Temp23.Items.Add("-9.4");
		this.PYL_Temp23.Items.Add("-9.5");
		this.PYL_Temp23.Items.Add("-9.6");
		this.PYL_Temp23.Items.Add("-9.7");
		this.PYL_Temp23.Items.Add("-9.8");
		this.PYL_Temp23.Items.Add("-9.9");
		this.PYL_Temp23.Items.Add("-10.0");
		this.PYL_Temp23.Items.Add("-10.1");
		this.PYL_Temp23.Items.Add("-10.2");
		this.PYL_Temp23.Items.Add("-10.3");
		this.PYL_Temp23.Items.Add("-10.4");
		this.PYL_Temp23.Items.Add("-10.5");
		this.PYL_Temp23.Items.Add("-10.6");
		this.PYL_Temp23.Items.Add("-10.7");
		this.PYL_Temp23.Items.Add("-10.8");
		this.PYL_Temp23.Items.Add("-10.9");
		this.PYL_Temp23.Items.Add("-11.0");
		this.PYL_Temp23.Items.Add("-11.1");
		this.PYL_Temp23.Items.Add("-11.2");
		this.PYL_Temp23.Items.Add("-11.3");
		this.PYL_Temp23.Items.Add("-11.4");
		this.PYL_Temp23.Items.Add("-11.5");
		this.PYL_Temp23.Items.Add("-11.6");
		this.PYL_Temp23.Items.Add("-11.7");
		this.PYL_Temp23.Items.Add("-11.8");
		this.PYL_Temp23.Items.Add("-1.9");
		this.PYL_Temp23.Items.Add("-12.0");
		this.PYL_Temp23.Items.Add("-12.1");
		this.PYL_Temp23.Items.Add("-12.2");
		this.PYL_Temp23.Items.Add("-12.3");
		this.PYL_Temp23.Items.Add("-12.4");
		this.PYL_Temp23.Items.Add("-12.5");
		this.PYL_Temp23.Items.Add("-12.6");
		this.PYL_Temp23.Items.Add("-12.7");
		this.PYL_Temp23.Items.Add("-12.8");
		this.PYL_Temp23.Items.Add("-12.9");
		this.PYL_Temp23.Items.Add("-13.0");
		this.PYL_Temp23.Items.Add("-13.1");
		this.PYL_Temp23.Items.Add("-13.2");
		this.PYL_Temp23.Items.Add("-13.3");
		this.PYL_Temp23.Items.Add("-13.4");
		this.PYL_Temp23.Items.Add("-13.5");
		this.PYL_Temp23.Items.Add("-13.6");
		this.PYL_Temp23.Items.Add("-13.7");
		this.PYL_Temp23.Items.Add("-13.8");
		this.PYL_Temp23.Items.Add("-13.9");
		this.PYL_Temp23.Items.Add("-14.0");
		this.PYL_Temp23.Items.Add("-14.1");
		this.PYL_Temp23.Items.Add("-14.2");
		this.PYL_Temp23.Items.Add("-14.3");
		this.PYL_Temp23.Items.Add("-14.4");
		this.PYL_Temp23.Items.Add("-14.5");
		this.PYL_Temp23.Items.Add("-14.6");
		this.PYL_Temp23.Items.Add("-14.7");
		this.PYL_Temp23.Items.Add("-14.8");
		this.PYL_Temp23.Items.Add("-14.9");
		this.PYL_Temp23.Items.Add("-15.0");
		this.PYL_Temp23.Items.Add("-15.1");
		this.PYL_Temp23.Items.Add("-15.2");
		this.PYL_Temp23.Items.Add("-15.3");
		this.PYL_Temp23.Items.Add("-15.4");
		this.PYL_Temp23.Items.Add("-15.5");
		this.PYL_Temp23.Items.Add("-15.6");
		this.PYL_Temp23.Items.Add("-15.7");
		this.PYL_Temp23.Items.Add("-15.8");
		this.PYL_Temp23.Items.Add("-15.9");
		this.PYL_Temp23.Items.Add("-16.0");
		this.PYL_Temp23.Items.Add("-16.1");
		this.PYL_Temp23.Items.Add("-16.2");
		this.PYL_Temp23.Items.Add("-16.3");
		this.PYL_Temp23.Items.Add("-16.4");
		this.PYL_Temp23.Items.Add("-16.5");
		this.PYL_Temp23.Items.Add("-16.6");
		this.PYL_Temp23.Items.Add("-16.7");
		this.PYL_Temp23.Items.Add("-16.8");
		this.PYL_Temp23.Items.Add("-16.9");
		this.PYL_Temp23.Items.Add("-17.0");
		this.PYL_Temp23.Items.Add("-17.1");
		this.PYL_Temp23.Items.Add("-17.2");
		this.PYL_Temp23.Items.Add("-17.3");
		this.PYL_Temp23.Items.Add("-17.4");
		this.PYL_Temp23.Items.Add("-17.5");
		this.PYL_Temp23.Items.Add("-17.6");
		this.PYL_Temp23.Items.Add("-17.7");
		this.PYL_Temp23.Items.Add("-17.8");
		this.PYL_Temp23.Items.Add("-17.9");
		this.PYL_Temp23.Items.Add("-18.0");
		this.PYL_Temp23.Items.Add("-18.1");
		this.PYL_Temp23.Items.Add("-18.2");
		this.PYL_Temp23.Items.Add("-18.3");
		this.PYL_Temp23.Items.Add("-18.4");
		this.PYL_Temp23.Items.Add("-18.5");
		this.PYL_Temp23.Items.Add("-18.6");
		this.PYL_Temp23.Items.Add("-18.7");
		this.PYL_Temp23.Items.Add("-18.8");
		this.PYL_Temp23.Items.Add("-18.9");
		this.PYL_Temp23.Items.Add("-19.0");
		this.PYL_Temp23.Items.Add("-19.1");
		this.PYL_Temp23.Items.Add("-19.2");
		this.PYL_Temp23.Items.Add("-19.3");
		this.PYL_Temp23.Items.Add("-19.4");
		this.PYL_Temp23.Items.Add("-19.5");
		this.PYL_Temp23.Items.Add("-19.6");
		this.PYL_Temp23.Items.Add("-19.7");
		this.PYL_Temp23.Items.Add("-19.8");
		this.PYL_Temp23.Items.Add("-19.9");
		this.PYL_Temp23.Items.Add("-20.0");
		this.PYL_Temp23.Location = new System.Drawing.Point(945, 737);
		this.PYL_Temp23.Name = "PYL_Temp23";
		this.PYL_Temp23.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp23.TabIndex = 226;
		this.PYL_Temp23.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.PYL_Temp23.SelectedItemChanged += new System.EventHandler(domainUpDown3_SelectedItemChanged);
		this.label101.AutoSize = true;
		this.label101.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label101.Location = new System.Drawing.Point(831, 739);
		this.label101.Name = "label101";
		this.label101.Size = new System.Drawing.Size(124, 21);
		this.label101.TabIndex = 225;
		this.label101.Text = "第23路偏移量：";
		this.label102.AutoSize = true;
		this.label102.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label102.Location = new System.Drawing.Point(1007, 702);
		this.label102.Name = "label102";
		this.label102.Size = new System.Drawing.Size(26, 22);
		this.label102.TabIndex = 223;
		this.label102.Text = "℃";
		this.button23.Location = new System.Drawing.Point(1132, 698);
		this.button23.Name = "button23";
		this.button23.Size = new System.Drawing.Size(57, 29);
		this.button23.TabIndex = 222;
		this.button23.Text = "设置";
		this.button23.UseVisualStyleBackColor = true;
		this.button23.Click += new System.EventHandler(button23_Click);
		this.button24.Location = new System.Drawing.Point(1052, 698);
		this.button24.Name = "button24";
		this.button24.Size = new System.Drawing.Size(57, 29);
		this.button24.TabIndex = 219;
		this.button24.Text = "读取";
		this.button24.UseVisualStyleBackColor = true;
		this.button24.Click += new System.EventHandler(button24_Click);
		this.PYL_Temp22.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp22.Items.Add("10.0");
		this.PYL_Temp22.Items.Add("9.9");
		this.PYL_Temp22.Items.Add("9.8");
		this.PYL_Temp22.Items.Add("9.7");
		this.PYL_Temp22.Items.Add("9.6");
		this.PYL_Temp22.Items.Add("9.5");
		this.PYL_Temp22.Items.Add("9.4");
		this.PYL_Temp22.Items.Add("9.3");
		this.PYL_Temp22.Items.Add("9.2");
		this.PYL_Temp22.Items.Add("9.1");
		this.PYL_Temp22.Items.Add("9.0");
		this.PYL_Temp22.Items.Add("8.9");
		this.PYL_Temp22.Items.Add("8.8");
		this.PYL_Temp22.Items.Add("8.7");
		this.PYL_Temp22.Items.Add("8.6");
		this.PYL_Temp22.Items.Add("8.5");
		this.PYL_Temp22.Items.Add("8.4");
		this.PYL_Temp22.Items.Add("8.3");
		this.PYL_Temp22.Items.Add("8.2");
		this.PYL_Temp22.Items.Add("8.1");
		this.PYL_Temp22.Items.Add("8.0");
		this.PYL_Temp22.Items.Add("7.9");
		this.PYL_Temp22.Items.Add("7.8");
		this.PYL_Temp22.Items.Add("7.7");
		this.PYL_Temp22.Items.Add("7.6");
		this.PYL_Temp22.Items.Add("7.5");
		this.PYL_Temp22.Items.Add("7.4");
		this.PYL_Temp22.Items.Add("7.3");
		this.PYL_Temp22.Items.Add("7.2");
		this.PYL_Temp22.Items.Add("7.1");
		this.PYL_Temp22.Items.Add("7.0");
		this.PYL_Temp22.Items.Add("6.9");
		this.PYL_Temp22.Items.Add("6.8");
		this.PYL_Temp22.Items.Add("6.7");
		this.PYL_Temp22.Items.Add("6.6");
		this.PYL_Temp22.Items.Add("6.5");
		this.PYL_Temp22.Items.Add("6.4");
		this.PYL_Temp22.Items.Add("6.3");
		this.PYL_Temp22.Items.Add("6.2");
		this.PYL_Temp22.Items.Add("6.1");
		this.PYL_Temp22.Items.Add("6.0");
		this.PYL_Temp22.Items.Add("5.9");
		this.PYL_Temp22.Items.Add("5.8");
		this.PYL_Temp22.Items.Add("5.7");
		this.PYL_Temp22.Items.Add("5.6");
		this.PYL_Temp22.Items.Add("5.5");
		this.PYL_Temp22.Items.Add("5.4");
		this.PYL_Temp22.Items.Add("5.3");
		this.PYL_Temp22.Items.Add("5.2");
		this.PYL_Temp22.Items.Add("5.1");
		this.PYL_Temp22.Items.Add("5.0");
		this.PYL_Temp22.Items.Add("4.9");
		this.PYL_Temp22.Items.Add("4.8");
		this.PYL_Temp22.Items.Add("4.7");
		this.PYL_Temp22.Items.Add("4.6");
		this.PYL_Temp22.Items.Add("4.5");
		this.PYL_Temp22.Items.Add("4.4");
		this.PYL_Temp22.Items.Add("4.3");
		this.PYL_Temp22.Items.Add("4.2");
		this.PYL_Temp22.Items.Add("4.1");
		this.PYL_Temp22.Items.Add("4.0");
		this.PYL_Temp22.Items.Add("3.9");
		this.PYL_Temp22.Items.Add("3.8");
		this.PYL_Temp22.Items.Add("3.7");
		this.PYL_Temp22.Items.Add("3.6");
		this.PYL_Temp22.Items.Add("3.5");
		this.PYL_Temp22.Items.Add("3.4");
		this.PYL_Temp22.Items.Add("3.3");
		this.PYL_Temp22.Items.Add("3.2");
		this.PYL_Temp22.Items.Add("3.1");
		this.PYL_Temp22.Items.Add("3.0");
		this.PYL_Temp22.Items.Add("2.9");
		this.PYL_Temp22.Items.Add("2.8");
		this.PYL_Temp22.Items.Add("2.7");
		this.PYL_Temp22.Items.Add("2.6");
		this.PYL_Temp22.Items.Add("2.5");
		this.PYL_Temp22.Items.Add("2.4");
		this.PYL_Temp22.Items.Add("2.3");
		this.PYL_Temp22.Items.Add("2.2");
		this.PYL_Temp22.Items.Add("2.1");
		this.PYL_Temp22.Items.Add("2.0");
		this.PYL_Temp22.Items.Add("1.9");
		this.PYL_Temp22.Items.Add("1.8");
		this.PYL_Temp22.Items.Add("1.7");
		this.PYL_Temp22.Items.Add("1.6");
		this.PYL_Temp22.Items.Add("1.5");
		this.PYL_Temp22.Items.Add("1.4");
		this.PYL_Temp22.Items.Add("1.3");
		this.PYL_Temp22.Items.Add("1.2");
		this.PYL_Temp22.Items.Add("1.1");
		this.PYL_Temp22.Items.Add("1.0");
		this.PYL_Temp22.Items.Add("0.9");
		this.PYL_Temp22.Items.Add("0.8");
		this.PYL_Temp22.Items.Add("0.7");
		this.PYL_Temp22.Items.Add("0.6");
		this.PYL_Temp22.Items.Add("0.5");
		this.PYL_Temp22.Items.Add("0.4");
		this.PYL_Temp22.Items.Add("0.3");
		this.PYL_Temp22.Items.Add("0.2");
		this.PYL_Temp22.Items.Add("0.1");
		this.PYL_Temp22.Items.Add("0.0");
		this.PYL_Temp22.Items.Add("-0.1");
		this.PYL_Temp22.Items.Add("-0.2");
		this.PYL_Temp22.Items.Add("-0.3");
		this.PYL_Temp22.Items.Add("-0.4");
		this.PYL_Temp22.Items.Add("-0.5");
		this.PYL_Temp22.Items.Add("-0.6");
		this.PYL_Temp22.Items.Add("-0.7");
		this.PYL_Temp22.Items.Add("-0.8");
		this.PYL_Temp22.Items.Add("-0.9");
		this.PYL_Temp22.Items.Add("-1.0");
		this.PYL_Temp22.Items.Add("-1.1");
		this.PYL_Temp22.Items.Add("-1.2");
		this.PYL_Temp22.Items.Add("-1.3");
		this.PYL_Temp22.Items.Add("-1.4");
		this.PYL_Temp22.Items.Add("-1.5");
		this.PYL_Temp22.Items.Add("-1.6");
		this.PYL_Temp22.Items.Add("-1.7");
		this.PYL_Temp22.Items.Add("-1.8");
		this.PYL_Temp22.Items.Add("-1.9");
		this.PYL_Temp22.Items.Add("-2.0");
		this.PYL_Temp22.Items.Add("-2.1");
		this.PYL_Temp22.Items.Add("-2.2");
		this.PYL_Temp22.Items.Add("-2.3");
		this.PYL_Temp22.Items.Add("-2.4");
		this.PYL_Temp22.Items.Add("-2.5");
		this.PYL_Temp22.Items.Add("-2.6");
		this.PYL_Temp22.Items.Add("-2.7");
		this.PYL_Temp22.Items.Add("-2.8");
		this.PYL_Temp22.Items.Add("-2.9");
		this.PYL_Temp22.Items.Add("-3.0");
		this.PYL_Temp22.Items.Add("-3.1");
		this.PYL_Temp22.Items.Add("-3.2");
		this.PYL_Temp22.Items.Add("-3.3");
		this.PYL_Temp22.Items.Add("-3.4");
		this.PYL_Temp22.Items.Add("-3.5");
		this.PYL_Temp22.Items.Add("-3.6");
		this.PYL_Temp22.Items.Add("-3.7");
		this.PYL_Temp22.Items.Add("-3.8");
		this.PYL_Temp22.Items.Add("-3.9");
		this.PYL_Temp22.Items.Add("-4.0");
		this.PYL_Temp22.Items.Add("-4.1");
		this.PYL_Temp22.Items.Add("-4.2");
		this.PYL_Temp22.Items.Add("-4.3");
		this.PYL_Temp22.Items.Add("-4.4");
		this.PYL_Temp22.Items.Add("-4.5");
		this.PYL_Temp22.Items.Add("-4.6");
		this.PYL_Temp22.Items.Add("-4.7");
		this.PYL_Temp22.Items.Add("-4.8");
		this.PYL_Temp22.Items.Add("-4.9");
		this.PYL_Temp22.Items.Add("-5.0");
		this.PYL_Temp22.Items.Add("-5.1");
		this.PYL_Temp22.Items.Add("-5.2");
		this.PYL_Temp22.Items.Add("-5.3");
		this.PYL_Temp22.Items.Add("-5.4");
		this.PYL_Temp22.Items.Add("-5.5");
		this.PYL_Temp22.Items.Add("-5.6");
		this.PYL_Temp22.Items.Add("-5.7");
		this.PYL_Temp22.Items.Add("-5.8");
		this.PYL_Temp22.Items.Add("-5.9");
		this.PYL_Temp22.Items.Add("-6.0");
		this.PYL_Temp22.Items.Add("-6.1");
		this.PYL_Temp22.Items.Add("-6.2");
		this.PYL_Temp22.Items.Add("-6.3");
		this.PYL_Temp22.Items.Add("-6.4");
		this.PYL_Temp22.Items.Add("-6.5");
		this.PYL_Temp22.Items.Add("-6.6");
		this.PYL_Temp22.Items.Add("-6.7");
		this.PYL_Temp22.Items.Add("-6.8");
		this.PYL_Temp22.Items.Add("-6.9");
		this.PYL_Temp22.Items.Add("-7.0");
		this.PYL_Temp22.Items.Add("-7.1");
		this.PYL_Temp22.Items.Add("-7.2");
		this.PYL_Temp22.Items.Add("-7.3");
		this.PYL_Temp22.Items.Add("-7.4");
		this.PYL_Temp22.Items.Add("-7.5");
		this.PYL_Temp22.Items.Add("-7.6");
		this.PYL_Temp22.Items.Add("-7.7");
		this.PYL_Temp22.Items.Add("-7.8");
		this.PYL_Temp22.Items.Add("-7.9");
		this.PYL_Temp22.Items.Add("-8.0");
		this.PYL_Temp22.Items.Add("-8.1");
		this.PYL_Temp22.Items.Add("-8.2");
		this.PYL_Temp22.Items.Add("-8.3");
		this.PYL_Temp22.Items.Add("-8.4");
		this.PYL_Temp22.Items.Add("-8.5");
		this.PYL_Temp22.Items.Add("-8.6");
		this.PYL_Temp22.Items.Add("-8.7");
		this.PYL_Temp22.Items.Add("-8.8");
		this.PYL_Temp22.Items.Add("-8.9");
		this.PYL_Temp22.Items.Add("-9.0");
		this.PYL_Temp22.Items.Add("-9.1");
		this.PYL_Temp22.Items.Add("-9.2");
		this.PYL_Temp22.Items.Add("-9.3");
		this.PYL_Temp22.Items.Add("-9.4");
		this.PYL_Temp22.Items.Add("-9.5");
		this.PYL_Temp22.Items.Add("-9.6");
		this.PYL_Temp22.Items.Add("-9.7");
		this.PYL_Temp22.Items.Add("-9.8");
		this.PYL_Temp22.Items.Add("-9.9");
		this.PYL_Temp22.Items.Add("-10.0");
		this.PYL_Temp22.Items.Add("-10.1");
		this.PYL_Temp22.Items.Add("-10.2");
		this.PYL_Temp22.Items.Add("-10.3");
		this.PYL_Temp22.Items.Add("-10.4");
		this.PYL_Temp22.Items.Add("-10.5");
		this.PYL_Temp22.Items.Add("-10.6");
		this.PYL_Temp22.Items.Add("-10.7");
		this.PYL_Temp22.Items.Add("-10.8");
		this.PYL_Temp22.Items.Add("-10.9");
		this.PYL_Temp22.Items.Add("-11.0");
		this.PYL_Temp22.Items.Add("-11.1");
		this.PYL_Temp22.Items.Add("-11.2");
		this.PYL_Temp22.Items.Add("-11.3");
		this.PYL_Temp22.Items.Add("-11.4");
		this.PYL_Temp22.Items.Add("-11.5");
		this.PYL_Temp22.Items.Add("-11.6");
		this.PYL_Temp22.Items.Add("-11.7");
		this.PYL_Temp22.Items.Add("-11.8");
		this.PYL_Temp22.Items.Add("-1.9");
		this.PYL_Temp22.Items.Add("-12.0");
		this.PYL_Temp22.Items.Add("-12.1");
		this.PYL_Temp22.Items.Add("-12.2");
		this.PYL_Temp22.Items.Add("-12.3");
		this.PYL_Temp22.Items.Add("-12.4");
		this.PYL_Temp22.Items.Add("-12.5");
		this.PYL_Temp22.Items.Add("-12.6");
		this.PYL_Temp22.Items.Add("-12.7");
		this.PYL_Temp22.Items.Add("-12.8");
		this.PYL_Temp22.Items.Add("-12.9");
		this.PYL_Temp22.Items.Add("-13.0");
		this.PYL_Temp22.Items.Add("-13.1");
		this.PYL_Temp22.Items.Add("-13.2");
		this.PYL_Temp22.Items.Add("-13.3");
		this.PYL_Temp22.Items.Add("-13.4");
		this.PYL_Temp22.Items.Add("-13.5");
		this.PYL_Temp22.Items.Add("-13.6");
		this.PYL_Temp22.Items.Add("-13.7");
		this.PYL_Temp22.Items.Add("-13.8");
		this.PYL_Temp22.Items.Add("-13.9");
		this.PYL_Temp22.Items.Add("-14.0");
		this.PYL_Temp22.Items.Add("-14.1");
		this.PYL_Temp22.Items.Add("-14.2");
		this.PYL_Temp22.Items.Add("-14.3");
		this.PYL_Temp22.Items.Add("-14.4");
		this.PYL_Temp22.Items.Add("-14.5");
		this.PYL_Temp22.Items.Add("-14.6");
		this.PYL_Temp22.Items.Add("-14.7");
		this.PYL_Temp22.Items.Add("-14.8");
		this.PYL_Temp22.Items.Add("-14.9");
		this.PYL_Temp22.Items.Add("-15.0");
		this.PYL_Temp22.Items.Add("-15.1");
		this.PYL_Temp22.Items.Add("-15.2");
		this.PYL_Temp22.Items.Add("-15.3");
		this.PYL_Temp22.Items.Add("-15.4");
		this.PYL_Temp22.Items.Add("-15.5");
		this.PYL_Temp22.Items.Add("-15.6");
		this.PYL_Temp22.Items.Add("-15.7");
		this.PYL_Temp22.Items.Add("-15.8");
		this.PYL_Temp22.Items.Add("-15.9");
		this.PYL_Temp22.Items.Add("-16.0");
		this.PYL_Temp22.Items.Add("-16.1");
		this.PYL_Temp22.Items.Add("-16.2");
		this.PYL_Temp22.Items.Add("-16.3");
		this.PYL_Temp22.Items.Add("-16.4");
		this.PYL_Temp22.Items.Add("-16.5");
		this.PYL_Temp22.Items.Add("-16.6");
		this.PYL_Temp22.Items.Add("-16.7");
		this.PYL_Temp22.Items.Add("-16.8");
		this.PYL_Temp22.Items.Add("-16.9");
		this.PYL_Temp22.Items.Add("-17.0");
		this.PYL_Temp22.Items.Add("-17.1");
		this.PYL_Temp22.Items.Add("-17.2");
		this.PYL_Temp22.Items.Add("-17.3");
		this.PYL_Temp22.Items.Add("-17.4");
		this.PYL_Temp22.Items.Add("-17.5");
		this.PYL_Temp22.Items.Add("-17.6");
		this.PYL_Temp22.Items.Add("-17.7");
		this.PYL_Temp22.Items.Add("-17.8");
		this.PYL_Temp22.Items.Add("-17.9");
		this.PYL_Temp22.Items.Add("-18.0");
		this.PYL_Temp22.Items.Add("-18.1");
		this.PYL_Temp22.Items.Add("-18.2");
		this.PYL_Temp22.Items.Add("-18.3");
		this.PYL_Temp22.Items.Add("-18.4");
		this.PYL_Temp22.Items.Add("-18.5");
		this.PYL_Temp22.Items.Add("-18.6");
		this.PYL_Temp22.Items.Add("-18.7");
		this.PYL_Temp22.Items.Add("-18.8");
		this.PYL_Temp22.Items.Add("-18.9");
		this.PYL_Temp22.Items.Add("-19.0");
		this.PYL_Temp22.Items.Add("-19.1");
		this.PYL_Temp22.Items.Add("-19.2");
		this.PYL_Temp22.Items.Add("-19.3");
		this.PYL_Temp22.Items.Add("-19.4");
		this.PYL_Temp22.Items.Add("-19.5");
		this.PYL_Temp22.Items.Add("-19.6");
		this.PYL_Temp22.Items.Add("-19.7");
		this.PYL_Temp22.Items.Add("-19.8");
		this.PYL_Temp22.Items.Add("-19.9");
		this.PYL_Temp22.Items.Add("-20.0");
		this.PYL_Temp22.Location = new System.Drawing.Point(945, 698);
		this.PYL_Temp22.Name = "PYL_Temp22";
		this.PYL_Temp22.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp22.TabIndex = 221;
		this.PYL_Temp22.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.PYL_Temp22.SelectedItemChanged += new System.EventHandler(PYL_Temp22_SelectedItemChanged);
		this.label103.AutoSize = true;
		this.label103.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label103.Location = new System.Drawing.Point(831, 700);
		this.label103.Name = "label103";
		this.label103.Size = new System.Drawing.Size(124, 21);
		this.label103.TabIndex = 220;
		this.label103.Text = "第22路偏移量：";
		this.label104.AutoSize = true;
		this.label104.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label104.Location = new System.Drawing.Point(1007, 661);
		this.label104.Name = "label104";
		this.label104.Size = new System.Drawing.Size(26, 22);
		this.label104.TabIndex = 218;
		this.label104.Text = "℃";
		this.button25.Location = new System.Drawing.Point(1132, 657);
		this.button25.Name = "button25";
		this.button25.Size = new System.Drawing.Size(57, 29);
		this.button25.TabIndex = 217;
		this.button25.Text = "设置";
		this.button25.UseVisualStyleBackColor = true;
		this.button25.Click += new System.EventHandler(button25_Click);
		this.button26.Location = new System.Drawing.Point(1052, 657);
		this.button26.Name = "button26";
		this.button26.Size = new System.Drawing.Size(57, 29);
		this.button26.TabIndex = 214;
		this.button26.Text = "读取";
		this.button26.UseVisualStyleBackColor = true;
		this.button26.Click += new System.EventHandler(button26_Click);
		this.PYL_Temp21.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp21.Items.Add("10.0");
		this.PYL_Temp21.Items.Add("9.9");
		this.PYL_Temp21.Items.Add("9.8");
		this.PYL_Temp21.Items.Add("9.7");
		this.PYL_Temp21.Items.Add("9.6");
		this.PYL_Temp21.Items.Add("9.5");
		this.PYL_Temp21.Items.Add("9.4");
		this.PYL_Temp21.Items.Add("9.3");
		this.PYL_Temp21.Items.Add("9.2");
		this.PYL_Temp21.Items.Add("9.1");
		this.PYL_Temp21.Items.Add("9.0");
		this.PYL_Temp21.Items.Add("8.9");
		this.PYL_Temp21.Items.Add("8.8");
		this.PYL_Temp21.Items.Add("8.7");
		this.PYL_Temp21.Items.Add("8.6");
		this.PYL_Temp21.Items.Add("8.5");
		this.PYL_Temp21.Items.Add("8.4");
		this.PYL_Temp21.Items.Add("8.3");
		this.PYL_Temp21.Items.Add("8.2");
		this.PYL_Temp21.Items.Add("8.1");
		this.PYL_Temp21.Items.Add("8.0");
		this.PYL_Temp21.Items.Add("7.9");
		this.PYL_Temp21.Items.Add("7.8");
		this.PYL_Temp21.Items.Add("7.7");
		this.PYL_Temp21.Items.Add("7.6");
		this.PYL_Temp21.Items.Add("7.5");
		this.PYL_Temp21.Items.Add("7.4");
		this.PYL_Temp21.Items.Add("7.3");
		this.PYL_Temp21.Items.Add("7.2");
		this.PYL_Temp21.Items.Add("7.1");
		this.PYL_Temp21.Items.Add("7.0");
		this.PYL_Temp21.Items.Add("6.9");
		this.PYL_Temp21.Items.Add("6.8");
		this.PYL_Temp21.Items.Add("6.7");
		this.PYL_Temp21.Items.Add("6.6");
		this.PYL_Temp21.Items.Add("6.5");
		this.PYL_Temp21.Items.Add("6.4");
		this.PYL_Temp21.Items.Add("6.3");
		this.PYL_Temp21.Items.Add("6.2");
		this.PYL_Temp21.Items.Add("6.1");
		this.PYL_Temp21.Items.Add("6.0");
		this.PYL_Temp21.Items.Add("5.9");
		this.PYL_Temp21.Items.Add("5.8");
		this.PYL_Temp21.Items.Add("5.7");
		this.PYL_Temp21.Items.Add("5.6");
		this.PYL_Temp21.Items.Add("5.5");
		this.PYL_Temp21.Items.Add("5.4");
		this.PYL_Temp21.Items.Add("5.3");
		this.PYL_Temp21.Items.Add("5.2");
		this.PYL_Temp21.Items.Add("5.1");
		this.PYL_Temp21.Items.Add("5.0");
		this.PYL_Temp21.Items.Add("4.9");
		this.PYL_Temp21.Items.Add("4.8");
		this.PYL_Temp21.Items.Add("4.7");
		this.PYL_Temp21.Items.Add("4.6");
		this.PYL_Temp21.Items.Add("4.5");
		this.PYL_Temp21.Items.Add("4.4");
		this.PYL_Temp21.Items.Add("4.3");
		this.PYL_Temp21.Items.Add("4.2");
		this.PYL_Temp21.Items.Add("4.1");
		this.PYL_Temp21.Items.Add("4.0");
		this.PYL_Temp21.Items.Add("3.9");
		this.PYL_Temp21.Items.Add("3.8");
		this.PYL_Temp21.Items.Add("3.7");
		this.PYL_Temp21.Items.Add("3.6");
		this.PYL_Temp21.Items.Add("3.5");
		this.PYL_Temp21.Items.Add("3.4");
		this.PYL_Temp21.Items.Add("3.3");
		this.PYL_Temp21.Items.Add("3.2");
		this.PYL_Temp21.Items.Add("3.1");
		this.PYL_Temp21.Items.Add("3.0");
		this.PYL_Temp21.Items.Add("2.9");
		this.PYL_Temp21.Items.Add("2.8");
		this.PYL_Temp21.Items.Add("2.7");
		this.PYL_Temp21.Items.Add("2.6");
		this.PYL_Temp21.Items.Add("2.5");
		this.PYL_Temp21.Items.Add("2.4");
		this.PYL_Temp21.Items.Add("2.3");
		this.PYL_Temp21.Items.Add("2.2");
		this.PYL_Temp21.Items.Add("2.1");
		this.PYL_Temp21.Items.Add("2.0");
		this.PYL_Temp21.Items.Add("1.9");
		this.PYL_Temp21.Items.Add("1.8");
		this.PYL_Temp21.Items.Add("1.7");
		this.PYL_Temp21.Items.Add("1.6");
		this.PYL_Temp21.Items.Add("1.5");
		this.PYL_Temp21.Items.Add("1.4");
		this.PYL_Temp21.Items.Add("1.3");
		this.PYL_Temp21.Items.Add("1.2");
		this.PYL_Temp21.Items.Add("1.1");
		this.PYL_Temp21.Items.Add("1.0");
		this.PYL_Temp21.Items.Add("0.9");
		this.PYL_Temp21.Items.Add("0.8");
		this.PYL_Temp21.Items.Add("0.7");
		this.PYL_Temp21.Items.Add("0.6");
		this.PYL_Temp21.Items.Add("0.5");
		this.PYL_Temp21.Items.Add("0.4");
		this.PYL_Temp21.Items.Add("0.3");
		this.PYL_Temp21.Items.Add("0.2");
		this.PYL_Temp21.Items.Add("0.1");
		this.PYL_Temp21.Items.Add("0.0");
		this.PYL_Temp21.Items.Add("-0.1");
		this.PYL_Temp21.Items.Add("-0.2");
		this.PYL_Temp21.Items.Add("-0.3");
		this.PYL_Temp21.Items.Add("-0.4");
		this.PYL_Temp21.Items.Add("-0.5");
		this.PYL_Temp21.Items.Add("-0.6");
		this.PYL_Temp21.Items.Add("-0.7");
		this.PYL_Temp21.Items.Add("-0.8");
		this.PYL_Temp21.Items.Add("-0.9");
		this.PYL_Temp21.Items.Add("-1.0");
		this.PYL_Temp21.Items.Add("-1.1");
		this.PYL_Temp21.Items.Add("-1.2");
		this.PYL_Temp21.Items.Add("-1.3");
		this.PYL_Temp21.Items.Add("-1.4");
		this.PYL_Temp21.Items.Add("-1.5");
		this.PYL_Temp21.Items.Add("-1.6");
		this.PYL_Temp21.Items.Add("-1.7");
		this.PYL_Temp21.Items.Add("-1.8");
		this.PYL_Temp21.Items.Add("-1.9");
		this.PYL_Temp21.Items.Add("-2.0");
		this.PYL_Temp21.Items.Add("-2.1");
		this.PYL_Temp21.Items.Add("-2.2");
		this.PYL_Temp21.Items.Add("-2.3");
		this.PYL_Temp21.Items.Add("-2.4");
		this.PYL_Temp21.Items.Add("-2.5");
		this.PYL_Temp21.Items.Add("-2.6");
		this.PYL_Temp21.Items.Add("-2.7");
		this.PYL_Temp21.Items.Add("-2.8");
		this.PYL_Temp21.Items.Add("-2.9");
		this.PYL_Temp21.Items.Add("-3.0");
		this.PYL_Temp21.Items.Add("-3.1");
		this.PYL_Temp21.Items.Add("-3.2");
		this.PYL_Temp21.Items.Add("-3.3");
		this.PYL_Temp21.Items.Add("-3.4");
		this.PYL_Temp21.Items.Add("-3.5");
		this.PYL_Temp21.Items.Add("-3.6");
		this.PYL_Temp21.Items.Add("-3.7");
		this.PYL_Temp21.Items.Add("-3.8");
		this.PYL_Temp21.Items.Add("-3.9");
		this.PYL_Temp21.Items.Add("-4.0");
		this.PYL_Temp21.Items.Add("-4.1");
		this.PYL_Temp21.Items.Add("-4.2");
		this.PYL_Temp21.Items.Add("-4.3");
		this.PYL_Temp21.Items.Add("-4.4");
		this.PYL_Temp21.Items.Add("-4.5");
		this.PYL_Temp21.Items.Add("-4.6");
		this.PYL_Temp21.Items.Add("-4.7");
		this.PYL_Temp21.Items.Add("-4.8");
		this.PYL_Temp21.Items.Add("-4.9");
		this.PYL_Temp21.Items.Add("-5.0");
		this.PYL_Temp21.Items.Add("-5.1");
		this.PYL_Temp21.Items.Add("-5.2");
		this.PYL_Temp21.Items.Add("-5.3");
		this.PYL_Temp21.Items.Add("-5.4");
		this.PYL_Temp21.Items.Add("-5.5");
		this.PYL_Temp21.Items.Add("-5.6");
		this.PYL_Temp21.Items.Add("-5.7");
		this.PYL_Temp21.Items.Add("-5.8");
		this.PYL_Temp21.Items.Add("-5.9");
		this.PYL_Temp21.Items.Add("-6.0");
		this.PYL_Temp21.Items.Add("-6.1");
		this.PYL_Temp21.Items.Add("-6.2");
		this.PYL_Temp21.Items.Add("-6.3");
		this.PYL_Temp21.Items.Add("-6.4");
		this.PYL_Temp21.Items.Add("-6.5");
		this.PYL_Temp21.Items.Add("-6.6");
		this.PYL_Temp21.Items.Add("-6.7");
		this.PYL_Temp21.Items.Add("-6.8");
		this.PYL_Temp21.Items.Add("-6.9");
		this.PYL_Temp21.Items.Add("-7.0");
		this.PYL_Temp21.Items.Add("-7.1");
		this.PYL_Temp21.Items.Add("-7.2");
		this.PYL_Temp21.Items.Add("-7.3");
		this.PYL_Temp21.Items.Add("-7.4");
		this.PYL_Temp21.Items.Add("-7.5");
		this.PYL_Temp21.Items.Add("-7.6");
		this.PYL_Temp21.Items.Add("-7.7");
		this.PYL_Temp21.Items.Add("-7.8");
		this.PYL_Temp21.Items.Add("-7.9");
		this.PYL_Temp21.Items.Add("-8.0");
		this.PYL_Temp21.Items.Add("-8.1");
		this.PYL_Temp21.Items.Add("-8.2");
		this.PYL_Temp21.Items.Add("-8.3");
		this.PYL_Temp21.Items.Add("-8.4");
		this.PYL_Temp21.Items.Add("-8.5");
		this.PYL_Temp21.Items.Add("-8.6");
		this.PYL_Temp21.Items.Add("-8.7");
		this.PYL_Temp21.Items.Add("-8.8");
		this.PYL_Temp21.Items.Add("-8.9");
		this.PYL_Temp21.Items.Add("-9.0");
		this.PYL_Temp21.Items.Add("-9.1");
		this.PYL_Temp21.Items.Add("-9.2");
		this.PYL_Temp21.Items.Add("-9.3");
		this.PYL_Temp21.Items.Add("-9.4");
		this.PYL_Temp21.Items.Add("-9.5");
		this.PYL_Temp21.Items.Add("-9.6");
		this.PYL_Temp21.Items.Add("-9.7");
		this.PYL_Temp21.Items.Add("-9.8");
		this.PYL_Temp21.Items.Add("-9.9");
		this.PYL_Temp21.Items.Add("-10.0");
		this.PYL_Temp21.Items.Add("-10.1");
		this.PYL_Temp21.Items.Add("-10.2");
		this.PYL_Temp21.Items.Add("-10.3");
		this.PYL_Temp21.Items.Add("-10.4");
		this.PYL_Temp21.Items.Add("-10.5");
		this.PYL_Temp21.Items.Add("-10.6");
		this.PYL_Temp21.Items.Add("-10.7");
		this.PYL_Temp21.Items.Add("-10.8");
		this.PYL_Temp21.Items.Add("-10.9");
		this.PYL_Temp21.Items.Add("-11.0");
		this.PYL_Temp21.Items.Add("-11.1");
		this.PYL_Temp21.Items.Add("-11.2");
		this.PYL_Temp21.Items.Add("-11.3");
		this.PYL_Temp21.Items.Add("-11.4");
		this.PYL_Temp21.Items.Add("-11.5");
		this.PYL_Temp21.Items.Add("-11.6");
		this.PYL_Temp21.Items.Add("-11.7");
		this.PYL_Temp21.Items.Add("-11.8");
		this.PYL_Temp21.Items.Add("-1.9");
		this.PYL_Temp21.Items.Add("-12.0");
		this.PYL_Temp21.Items.Add("-12.1");
		this.PYL_Temp21.Items.Add("-12.2");
		this.PYL_Temp21.Items.Add("-12.3");
		this.PYL_Temp21.Items.Add("-12.4");
		this.PYL_Temp21.Items.Add("-12.5");
		this.PYL_Temp21.Items.Add("-12.6");
		this.PYL_Temp21.Items.Add("-12.7");
		this.PYL_Temp21.Items.Add("-12.8");
		this.PYL_Temp21.Items.Add("-12.9");
		this.PYL_Temp21.Items.Add("-13.0");
		this.PYL_Temp21.Items.Add("-13.1");
		this.PYL_Temp21.Items.Add("-13.2");
		this.PYL_Temp21.Items.Add("-13.3");
		this.PYL_Temp21.Items.Add("-13.4");
		this.PYL_Temp21.Items.Add("-13.5");
		this.PYL_Temp21.Items.Add("-13.6");
		this.PYL_Temp21.Items.Add("-13.7");
		this.PYL_Temp21.Items.Add("-13.8");
		this.PYL_Temp21.Items.Add("-13.9");
		this.PYL_Temp21.Items.Add("-14.0");
		this.PYL_Temp21.Items.Add("-14.1");
		this.PYL_Temp21.Items.Add("-14.2");
		this.PYL_Temp21.Items.Add("-14.3");
		this.PYL_Temp21.Items.Add("-14.4");
		this.PYL_Temp21.Items.Add("-14.5");
		this.PYL_Temp21.Items.Add("-14.6");
		this.PYL_Temp21.Items.Add("-14.7");
		this.PYL_Temp21.Items.Add("-14.8");
		this.PYL_Temp21.Items.Add("-14.9");
		this.PYL_Temp21.Items.Add("-15.0");
		this.PYL_Temp21.Items.Add("-15.1");
		this.PYL_Temp21.Items.Add("-15.2");
		this.PYL_Temp21.Items.Add("-15.3");
		this.PYL_Temp21.Items.Add("-15.4");
		this.PYL_Temp21.Items.Add("-15.5");
		this.PYL_Temp21.Items.Add("-15.6");
		this.PYL_Temp21.Items.Add("-15.7");
		this.PYL_Temp21.Items.Add("-15.8");
		this.PYL_Temp21.Items.Add("-15.9");
		this.PYL_Temp21.Items.Add("-16.0");
		this.PYL_Temp21.Items.Add("-16.1");
		this.PYL_Temp21.Items.Add("-16.2");
		this.PYL_Temp21.Items.Add("-16.3");
		this.PYL_Temp21.Items.Add("-16.4");
		this.PYL_Temp21.Items.Add("-16.5");
		this.PYL_Temp21.Items.Add("-16.6");
		this.PYL_Temp21.Items.Add("-16.7");
		this.PYL_Temp21.Items.Add("-16.8");
		this.PYL_Temp21.Items.Add("-16.9");
		this.PYL_Temp21.Items.Add("-17.0");
		this.PYL_Temp21.Items.Add("-17.1");
		this.PYL_Temp21.Items.Add("-17.2");
		this.PYL_Temp21.Items.Add("-17.3");
		this.PYL_Temp21.Items.Add("-17.4");
		this.PYL_Temp21.Items.Add("-17.5");
		this.PYL_Temp21.Items.Add("-17.6");
		this.PYL_Temp21.Items.Add("-17.7");
		this.PYL_Temp21.Items.Add("-17.8");
		this.PYL_Temp21.Items.Add("-17.9");
		this.PYL_Temp21.Items.Add("-18.0");
		this.PYL_Temp21.Items.Add("-18.1");
		this.PYL_Temp21.Items.Add("-18.2");
		this.PYL_Temp21.Items.Add("-18.3");
		this.PYL_Temp21.Items.Add("-18.4");
		this.PYL_Temp21.Items.Add("-18.5");
		this.PYL_Temp21.Items.Add("-18.6");
		this.PYL_Temp21.Items.Add("-18.7");
		this.PYL_Temp21.Items.Add("-18.8");
		this.PYL_Temp21.Items.Add("-18.9");
		this.PYL_Temp21.Items.Add("-19.0");
		this.PYL_Temp21.Items.Add("-19.1");
		this.PYL_Temp21.Items.Add("-19.2");
		this.PYL_Temp21.Items.Add("-19.3");
		this.PYL_Temp21.Items.Add("-19.4");
		this.PYL_Temp21.Items.Add("-19.5");
		this.PYL_Temp21.Items.Add("-19.6");
		this.PYL_Temp21.Items.Add("-19.7");
		this.PYL_Temp21.Items.Add("-19.8");
		this.PYL_Temp21.Items.Add("-19.9");
		this.PYL_Temp21.Items.Add("-20.0");
		this.PYL_Temp21.Location = new System.Drawing.Point(945, 657);
		this.PYL_Temp21.Name = "PYL_Temp21";
		this.PYL_Temp21.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp21.TabIndex = 216;
		this.PYL_Temp21.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.PYL_Temp21.SelectedItemChanged += new System.EventHandler(PYL_Temp21_SelectedItemChanged);
		this.label105.AutoSize = true;
		this.label105.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label105.Location = new System.Drawing.Point(831, 659);
		this.label105.Name = "label105";
		this.label105.Size = new System.Drawing.Size(124, 21);
		this.label105.TabIndex = 215;
		this.label105.Text = "第21路偏移量：";
		this.label106.AutoSize = true;
		this.label106.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label106.Location = new System.Drawing.Point(1007, 620);
		this.label106.Name = "label106";
		this.label106.Size = new System.Drawing.Size(26, 22);
		this.label106.TabIndex = 213;
		this.label106.Text = "℃";
		this.button27.Location = new System.Drawing.Point(1132, 616);
		this.button27.Name = "button27";
		this.button27.Size = new System.Drawing.Size(57, 29);
		this.button27.TabIndex = 212;
		this.button27.Text = "设置";
		this.button27.UseVisualStyleBackColor = true;
		this.button27.Click += new System.EventHandler(button27_Click);
		this.button28.Location = new System.Drawing.Point(1052, 616);
		this.button28.Name = "button28";
		this.button28.Size = new System.Drawing.Size(57, 29);
		this.button28.TabIndex = 209;
		this.button28.Text = "读取";
		this.button28.UseVisualStyleBackColor = true;
		this.button28.Click += new System.EventHandler(button28_Click);
		this.PYL_Temp20.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp20.Items.Add("10.0");
		this.PYL_Temp20.Items.Add("9.9");
		this.PYL_Temp20.Items.Add("9.8");
		this.PYL_Temp20.Items.Add("9.7");
		this.PYL_Temp20.Items.Add("9.6");
		this.PYL_Temp20.Items.Add("9.5");
		this.PYL_Temp20.Items.Add("9.4");
		this.PYL_Temp20.Items.Add("9.3");
		this.PYL_Temp20.Items.Add("9.2");
		this.PYL_Temp20.Items.Add("9.1");
		this.PYL_Temp20.Items.Add("9.0");
		this.PYL_Temp20.Items.Add("8.9");
		this.PYL_Temp20.Items.Add("8.8");
		this.PYL_Temp20.Items.Add("8.7");
		this.PYL_Temp20.Items.Add("8.6");
		this.PYL_Temp20.Items.Add("8.5");
		this.PYL_Temp20.Items.Add("8.4");
		this.PYL_Temp20.Items.Add("8.3");
		this.PYL_Temp20.Items.Add("8.2");
		this.PYL_Temp20.Items.Add("8.1");
		this.PYL_Temp20.Items.Add("8.0");
		this.PYL_Temp20.Items.Add("7.9");
		this.PYL_Temp20.Items.Add("7.8");
		this.PYL_Temp20.Items.Add("7.7");
		this.PYL_Temp20.Items.Add("7.6");
		this.PYL_Temp20.Items.Add("7.5");
		this.PYL_Temp20.Items.Add("7.4");
		this.PYL_Temp20.Items.Add("7.3");
		this.PYL_Temp20.Items.Add("7.2");
		this.PYL_Temp20.Items.Add("7.1");
		this.PYL_Temp20.Items.Add("7.0");
		this.PYL_Temp20.Items.Add("6.9");
		this.PYL_Temp20.Items.Add("6.8");
		this.PYL_Temp20.Items.Add("6.7");
		this.PYL_Temp20.Items.Add("6.6");
		this.PYL_Temp20.Items.Add("6.5");
		this.PYL_Temp20.Items.Add("6.4");
		this.PYL_Temp20.Items.Add("6.3");
		this.PYL_Temp20.Items.Add("6.2");
		this.PYL_Temp20.Items.Add("6.1");
		this.PYL_Temp20.Items.Add("6.0");
		this.PYL_Temp20.Items.Add("5.9");
		this.PYL_Temp20.Items.Add("5.8");
		this.PYL_Temp20.Items.Add("5.7");
		this.PYL_Temp20.Items.Add("5.6");
		this.PYL_Temp20.Items.Add("5.5");
		this.PYL_Temp20.Items.Add("5.4");
		this.PYL_Temp20.Items.Add("5.3");
		this.PYL_Temp20.Items.Add("5.2");
		this.PYL_Temp20.Items.Add("5.1");
		this.PYL_Temp20.Items.Add("5.0");
		this.PYL_Temp20.Items.Add("4.9");
		this.PYL_Temp20.Items.Add("4.8");
		this.PYL_Temp20.Items.Add("4.7");
		this.PYL_Temp20.Items.Add("4.6");
		this.PYL_Temp20.Items.Add("4.5");
		this.PYL_Temp20.Items.Add("4.4");
		this.PYL_Temp20.Items.Add("4.3");
		this.PYL_Temp20.Items.Add("4.2");
		this.PYL_Temp20.Items.Add("4.1");
		this.PYL_Temp20.Items.Add("4.0");
		this.PYL_Temp20.Items.Add("3.9");
		this.PYL_Temp20.Items.Add("3.8");
		this.PYL_Temp20.Items.Add("3.7");
		this.PYL_Temp20.Items.Add("3.6");
		this.PYL_Temp20.Items.Add("3.5");
		this.PYL_Temp20.Items.Add("3.4");
		this.PYL_Temp20.Items.Add("3.3");
		this.PYL_Temp20.Items.Add("3.2");
		this.PYL_Temp20.Items.Add("3.1");
		this.PYL_Temp20.Items.Add("3.0");
		this.PYL_Temp20.Items.Add("2.9");
		this.PYL_Temp20.Items.Add("2.8");
		this.PYL_Temp20.Items.Add("2.7");
		this.PYL_Temp20.Items.Add("2.6");
		this.PYL_Temp20.Items.Add("2.5");
		this.PYL_Temp20.Items.Add("2.4");
		this.PYL_Temp20.Items.Add("2.3");
		this.PYL_Temp20.Items.Add("2.2");
		this.PYL_Temp20.Items.Add("2.1");
		this.PYL_Temp20.Items.Add("2.0");
		this.PYL_Temp20.Items.Add("1.9");
		this.PYL_Temp20.Items.Add("1.8");
		this.PYL_Temp20.Items.Add("1.7");
		this.PYL_Temp20.Items.Add("1.6");
		this.PYL_Temp20.Items.Add("1.5");
		this.PYL_Temp20.Items.Add("1.4");
		this.PYL_Temp20.Items.Add("1.3");
		this.PYL_Temp20.Items.Add("1.2");
		this.PYL_Temp20.Items.Add("1.1");
		this.PYL_Temp20.Items.Add("1.0");
		this.PYL_Temp20.Items.Add("0.9");
		this.PYL_Temp20.Items.Add("0.8");
		this.PYL_Temp20.Items.Add("0.7");
		this.PYL_Temp20.Items.Add("0.6");
		this.PYL_Temp20.Items.Add("0.5");
		this.PYL_Temp20.Items.Add("0.4");
		this.PYL_Temp20.Items.Add("0.3");
		this.PYL_Temp20.Items.Add("0.2");
		this.PYL_Temp20.Items.Add("0.1");
		this.PYL_Temp20.Items.Add("0.0");
		this.PYL_Temp20.Items.Add("-0.1");
		this.PYL_Temp20.Items.Add("-0.2");
		this.PYL_Temp20.Items.Add("-0.3");
		this.PYL_Temp20.Items.Add("-0.4");
		this.PYL_Temp20.Items.Add("-0.5");
		this.PYL_Temp20.Items.Add("-0.6");
		this.PYL_Temp20.Items.Add("-0.7");
		this.PYL_Temp20.Items.Add("-0.8");
		this.PYL_Temp20.Items.Add("-0.9");
		this.PYL_Temp20.Items.Add("-1.0");
		this.PYL_Temp20.Items.Add("-1.1");
		this.PYL_Temp20.Items.Add("-1.2");
		this.PYL_Temp20.Items.Add("-1.3");
		this.PYL_Temp20.Items.Add("-1.4");
		this.PYL_Temp20.Items.Add("-1.5");
		this.PYL_Temp20.Items.Add("-1.6");
		this.PYL_Temp20.Items.Add("-1.7");
		this.PYL_Temp20.Items.Add("-1.8");
		this.PYL_Temp20.Items.Add("-1.9");
		this.PYL_Temp20.Items.Add("-2.0");
		this.PYL_Temp20.Items.Add("-2.1");
		this.PYL_Temp20.Items.Add("-2.2");
		this.PYL_Temp20.Items.Add("-2.3");
		this.PYL_Temp20.Items.Add("-2.4");
		this.PYL_Temp20.Items.Add("-2.5");
		this.PYL_Temp20.Items.Add("-2.6");
		this.PYL_Temp20.Items.Add("-2.7");
		this.PYL_Temp20.Items.Add("-2.8");
		this.PYL_Temp20.Items.Add("-2.9");
		this.PYL_Temp20.Items.Add("-3.0");
		this.PYL_Temp20.Items.Add("-3.1");
		this.PYL_Temp20.Items.Add("-3.2");
		this.PYL_Temp20.Items.Add("-3.3");
		this.PYL_Temp20.Items.Add("-3.4");
		this.PYL_Temp20.Items.Add("-3.5");
		this.PYL_Temp20.Items.Add("-3.6");
		this.PYL_Temp20.Items.Add("-3.7");
		this.PYL_Temp20.Items.Add("-3.8");
		this.PYL_Temp20.Items.Add("-3.9");
		this.PYL_Temp20.Items.Add("-4.0");
		this.PYL_Temp20.Items.Add("-4.1");
		this.PYL_Temp20.Items.Add("-4.2");
		this.PYL_Temp20.Items.Add("-4.3");
		this.PYL_Temp20.Items.Add("-4.4");
		this.PYL_Temp20.Items.Add("-4.5");
		this.PYL_Temp20.Items.Add("-4.6");
		this.PYL_Temp20.Items.Add("-4.7");
		this.PYL_Temp20.Items.Add("-4.8");
		this.PYL_Temp20.Items.Add("-4.9");
		this.PYL_Temp20.Items.Add("-5.0");
		this.PYL_Temp20.Items.Add("-5.1");
		this.PYL_Temp20.Items.Add("-5.2");
		this.PYL_Temp20.Items.Add("-5.3");
		this.PYL_Temp20.Items.Add("-5.4");
		this.PYL_Temp20.Items.Add("-5.5");
		this.PYL_Temp20.Items.Add("-5.6");
		this.PYL_Temp20.Items.Add("-5.7");
		this.PYL_Temp20.Items.Add("-5.8");
		this.PYL_Temp20.Items.Add("-5.9");
		this.PYL_Temp20.Items.Add("-6.0");
		this.PYL_Temp20.Items.Add("-6.1");
		this.PYL_Temp20.Items.Add("-6.2");
		this.PYL_Temp20.Items.Add("-6.3");
		this.PYL_Temp20.Items.Add("-6.4");
		this.PYL_Temp20.Items.Add("-6.5");
		this.PYL_Temp20.Items.Add("-6.6");
		this.PYL_Temp20.Items.Add("-6.7");
		this.PYL_Temp20.Items.Add("-6.8");
		this.PYL_Temp20.Items.Add("-6.9");
		this.PYL_Temp20.Items.Add("-7.0");
		this.PYL_Temp20.Items.Add("-7.1");
		this.PYL_Temp20.Items.Add("-7.2");
		this.PYL_Temp20.Items.Add("-7.3");
		this.PYL_Temp20.Items.Add("-7.4");
		this.PYL_Temp20.Items.Add("-7.5");
		this.PYL_Temp20.Items.Add("-7.6");
		this.PYL_Temp20.Items.Add("-7.7");
		this.PYL_Temp20.Items.Add("-7.8");
		this.PYL_Temp20.Items.Add("-7.9");
		this.PYL_Temp20.Items.Add("-8.0");
		this.PYL_Temp20.Items.Add("-8.1");
		this.PYL_Temp20.Items.Add("-8.2");
		this.PYL_Temp20.Items.Add("-8.3");
		this.PYL_Temp20.Items.Add("-8.4");
		this.PYL_Temp20.Items.Add("-8.5");
		this.PYL_Temp20.Items.Add("-8.6");
		this.PYL_Temp20.Items.Add("-8.7");
		this.PYL_Temp20.Items.Add("-8.8");
		this.PYL_Temp20.Items.Add("-8.9");
		this.PYL_Temp20.Items.Add("-9.0");
		this.PYL_Temp20.Items.Add("-9.1");
		this.PYL_Temp20.Items.Add("-9.2");
		this.PYL_Temp20.Items.Add("-9.3");
		this.PYL_Temp20.Items.Add("-9.4");
		this.PYL_Temp20.Items.Add("-9.5");
		this.PYL_Temp20.Items.Add("-9.6");
		this.PYL_Temp20.Items.Add("-9.7");
		this.PYL_Temp20.Items.Add("-9.8");
		this.PYL_Temp20.Items.Add("-9.9");
		this.PYL_Temp20.Items.Add("-10.0");
		this.PYL_Temp20.Items.Add("-10.1");
		this.PYL_Temp20.Items.Add("-10.2");
		this.PYL_Temp20.Items.Add("-10.3");
		this.PYL_Temp20.Items.Add("-10.4");
		this.PYL_Temp20.Items.Add("-10.5");
		this.PYL_Temp20.Items.Add("-10.6");
		this.PYL_Temp20.Items.Add("-10.7");
		this.PYL_Temp20.Items.Add("-10.8");
		this.PYL_Temp20.Items.Add("-10.9");
		this.PYL_Temp20.Items.Add("-11.0");
		this.PYL_Temp20.Items.Add("-11.1");
		this.PYL_Temp20.Items.Add("-11.2");
		this.PYL_Temp20.Items.Add("-11.3");
		this.PYL_Temp20.Items.Add("-11.4");
		this.PYL_Temp20.Items.Add("-11.5");
		this.PYL_Temp20.Items.Add("-11.6");
		this.PYL_Temp20.Items.Add("-11.7");
		this.PYL_Temp20.Items.Add("-11.8");
		this.PYL_Temp20.Items.Add("-1.9");
		this.PYL_Temp20.Items.Add("-12.0");
		this.PYL_Temp20.Items.Add("-12.1");
		this.PYL_Temp20.Items.Add("-12.2");
		this.PYL_Temp20.Items.Add("-12.3");
		this.PYL_Temp20.Items.Add("-12.4");
		this.PYL_Temp20.Items.Add("-12.5");
		this.PYL_Temp20.Items.Add("-12.6");
		this.PYL_Temp20.Items.Add("-12.7");
		this.PYL_Temp20.Items.Add("-12.8");
		this.PYL_Temp20.Items.Add("-12.9");
		this.PYL_Temp20.Items.Add("-13.0");
		this.PYL_Temp20.Items.Add("-13.1");
		this.PYL_Temp20.Items.Add("-13.2");
		this.PYL_Temp20.Items.Add("-13.3");
		this.PYL_Temp20.Items.Add("-13.4");
		this.PYL_Temp20.Items.Add("-13.5");
		this.PYL_Temp20.Items.Add("-13.6");
		this.PYL_Temp20.Items.Add("-13.7");
		this.PYL_Temp20.Items.Add("-13.8");
		this.PYL_Temp20.Items.Add("-13.9");
		this.PYL_Temp20.Items.Add("-14.0");
		this.PYL_Temp20.Items.Add("-14.1");
		this.PYL_Temp20.Items.Add("-14.2");
		this.PYL_Temp20.Items.Add("-14.3");
		this.PYL_Temp20.Items.Add("-14.4");
		this.PYL_Temp20.Items.Add("-14.5");
		this.PYL_Temp20.Items.Add("-14.6");
		this.PYL_Temp20.Items.Add("-14.7");
		this.PYL_Temp20.Items.Add("-14.8");
		this.PYL_Temp20.Items.Add("-14.9");
		this.PYL_Temp20.Items.Add("-15.0");
		this.PYL_Temp20.Items.Add("-15.1");
		this.PYL_Temp20.Items.Add("-15.2");
		this.PYL_Temp20.Items.Add("-15.3");
		this.PYL_Temp20.Items.Add("-15.4");
		this.PYL_Temp20.Items.Add("-15.5");
		this.PYL_Temp20.Items.Add("-15.6");
		this.PYL_Temp20.Items.Add("-15.7");
		this.PYL_Temp20.Items.Add("-15.8");
		this.PYL_Temp20.Items.Add("-15.9");
		this.PYL_Temp20.Items.Add("-16.0");
		this.PYL_Temp20.Items.Add("-16.1");
		this.PYL_Temp20.Items.Add("-16.2");
		this.PYL_Temp20.Items.Add("-16.3");
		this.PYL_Temp20.Items.Add("-16.4");
		this.PYL_Temp20.Items.Add("-16.5");
		this.PYL_Temp20.Items.Add("-16.6");
		this.PYL_Temp20.Items.Add("-16.7");
		this.PYL_Temp20.Items.Add("-16.8");
		this.PYL_Temp20.Items.Add("-16.9");
		this.PYL_Temp20.Items.Add("-17.0");
		this.PYL_Temp20.Items.Add("-17.1");
		this.PYL_Temp20.Items.Add("-17.2");
		this.PYL_Temp20.Items.Add("-17.3");
		this.PYL_Temp20.Items.Add("-17.4");
		this.PYL_Temp20.Items.Add("-17.5");
		this.PYL_Temp20.Items.Add("-17.6");
		this.PYL_Temp20.Items.Add("-17.7");
		this.PYL_Temp20.Items.Add("-17.8");
		this.PYL_Temp20.Items.Add("-17.9");
		this.PYL_Temp20.Items.Add("-18.0");
		this.PYL_Temp20.Items.Add("-18.1");
		this.PYL_Temp20.Items.Add("-18.2");
		this.PYL_Temp20.Items.Add("-18.3");
		this.PYL_Temp20.Items.Add("-18.4");
		this.PYL_Temp20.Items.Add("-18.5");
		this.PYL_Temp20.Items.Add("-18.6");
		this.PYL_Temp20.Items.Add("-18.7");
		this.PYL_Temp20.Items.Add("-18.8");
		this.PYL_Temp20.Items.Add("-18.9");
		this.PYL_Temp20.Items.Add("-19.0");
		this.PYL_Temp20.Items.Add("-19.1");
		this.PYL_Temp20.Items.Add("-19.2");
		this.PYL_Temp20.Items.Add("-19.3");
		this.PYL_Temp20.Items.Add("-19.4");
		this.PYL_Temp20.Items.Add("-19.5");
		this.PYL_Temp20.Items.Add("-19.6");
		this.PYL_Temp20.Items.Add("-19.7");
		this.PYL_Temp20.Items.Add("-19.8");
		this.PYL_Temp20.Items.Add("-19.9");
		this.PYL_Temp20.Items.Add("-20.0");
		this.PYL_Temp20.Location = new System.Drawing.Point(945, 616);
		this.PYL_Temp20.Name = "PYL_Temp20";
		this.PYL_Temp20.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp20.TabIndex = 211;
		this.PYL_Temp20.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.PYL_Temp20.SelectedItemChanged += new System.EventHandler(PYL_Temp20_SelectedItemChanged);
		this.label107.AutoSize = true;
		this.label107.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label107.Location = new System.Drawing.Point(831, 618);
		this.label107.Name = "label107";
		this.label107.Size = new System.Drawing.Size(124, 21);
		this.label107.TabIndex = 210;
		this.label107.Text = "第20路偏移量：";
		this.label108.AutoSize = true;
		this.label108.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label108.Location = new System.Drawing.Point(1007, 581);
		this.label108.Name = "label108";
		this.label108.Size = new System.Drawing.Size(26, 22);
		this.label108.TabIndex = 208;
		this.label108.Text = "℃";
		this.button29.Location = new System.Drawing.Point(1132, 577);
		this.button29.Name = "button29";
		this.button29.Size = new System.Drawing.Size(57, 29);
		this.button29.TabIndex = 207;
		this.button29.Text = "设置";
		this.button29.UseVisualStyleBackColor = true;
		this.button29.Click += new System.EventHandler(button29_Click);
		this.button30.Location = new System.Drawing.Point(1052, 577);
		this.button30.Name = "button30";
		this.button30.Size = new System.Drawing.Size(57, 29);
		this.button30.TabIndex = 204;
		this.button30.Text = "读取";
		this.button30.UseVisualStyleBackColor = true;
		this.button30.Click += new System.EventHandler(button30_Click);
		this.PYL_Temp19.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp19.Items.Add("10.0");
		this.PYL_Temp19.Items.Add("9.9");
		this.PYL_Temp19.Items.Add("9.8");
		this.PYL_Temp19.Items.Add("9.7");
		this.PYL_Temp19.Items.Add("9.6");
		this.PYL_Temp19.Items.Add("9.5");
		this.PYL_Temp19.Items.Add("9.4");
		this.PYL_Temp19.Items.Add("9.3");
		this.PYL_Temp19.Items.Add("9.2");
		this.PYL_Temp19.Items.Add("9.1");
		this.PYL_Temp19.Items.Add("9.0");
		this.PYL_Temp19.Items.Add("8.9");
		this.PYL_Temp19.Items.Add("8.8");
		this.PYL_Temp19.Items.Add("8.7");
		this.PYL_Temp19.Items.Add("8.6");
		this.PYL_Temp19.Items.Add("8.5");
		this.PYL_Temp19.Items.Add("8.4");
		this.PYL_Temp19.Items.Add("8.3");
		this.PYL_Temp19.Items.Add("8.2");
		this.PYL_Temp19.Items.Add("8.1");
		this.PYL_Temp19.Items.Add("8.0");
		this.PYL_Temp19.Items.Add("7.9");
		this.PYL_Temp19.Items.Add("7.8");
		this.PYL_Temp19.Items.Add("7.7");
		this.PYL_Temp19.Items.Add("7.6");
		this.PYL_Temp19.Items.Add("7.5");
		this.PYL_Temp19.Items.Add("7.4");
		this.PYL_Temp19.Items.Add("7.3");
		this.PYL_Temp19.Items.Add("7.2");
		this.PYL_Temp19.Items.Add("7.1");
		this.PYL_Temp19.Items.Add("7.0");
		this.PYL_Temp19.Items.Add("6.9");
		this.PYL_Temp19.Items.Add("6.8");
		this.PYL_Temp19.Items.Add("6.7");
		this.PYL_Temp19.Items.Add("6.6");
		this.PYL_Temp19.Items.Add("6.5");
		this.PYL_Temp19.Items.Add("6.4");
		this.PYL_Temp19.Items.Add("6.3");
		this.PYL_Temp19.Items.Add("6.2");
		this.PYL_Temp19.Items.Add("6.1");
		this.PYL_Temp19.Items.Add("6.0");
		this.PYL_Temp19.Items.Add("5.9");
		this.PYL_Temp19.Items.Add("5.8");
		this.PYL_Temp19.Items.Add("5.7");
		this.PYL_Temp19.Items.Add("5.6");
		this.PYL_Temp19.Items.Add("5.5");
		this.PYL_Temp19.Items.Add("5.4");
		this.PYL_Temp19.Items.Add("5.3");
		this.PYL_Temp19.Items.Add("5.2");
		this.PYL_Temp19.Items.Add("5.1");
		this.PYL_Temp19.Items.Add("5.0");
		this.PYL_Temp19.Items.Add("4.9");
		this.PYL_Temp19.Items.Add("4.8");
		this.PYL_Temp19.Items.Add("4.7");
		this.PYL_Temp19.Items.Add("4.6");
		this.PYL_Temp19.Items.Add("4.5");
		this.PYL_Temp19.Items.Add("4.4");
		this.PYL_Temp19.Items.Add("4.3");
		this.PYL_Temp19.Items.Add("4.2");
		this.PYL_Temp19.Items.Add("4.1");
		this.PYL_Temp19.Items.Add("4.0");
		this.PYL_Temp19.Items.Add("3.9");
		this.PYL_Temp19.Items.Add("3.8");
		this.PYL_Temp19.Items.Add("3.7");
		this.PYL_Temp19.Items.Add("3.6");
		this.PYL_Temp19.Items.Add("3.5");
		this.PYL_Temp19.Items.Add("3.4");
		this.PYL_Temp19.Items.Add("3.3");
		this.PYL_Temp19.Items.Add("3.2");
		this.PYL_Temp19.Items.Add("3.1");
		this.PYL_Temp19.Items.Add("3.0");
		this.PYL_Temp19.Items.Add("2.9");
		this.PYL_Temp19.Items.Add("2.8");
		this.PYL_Temp19.Items.Add("2.7");
		this.PYL_Temp19.Items.Add("2.6");
		this.PYL_Temp19.Items.Add("2.5");
		this.PYL_Temp19.Items.Add("2.4");
		this.PYL_Temp19.Items.Add("2.3");
		this.PYL_Temp19.Items.Add("2.2");
		this.PYL_Temp19.Items.Add("2.1");
		this.PYL_Temp19.Items.Add("2.0");
		this.PYL_Temp19.Items.Add("1.9");
		this.PYL_Temp19.Items.Add("1.8");
		this.PYL_Temp19.Items.Add("1.7");
		this.PYL_Temp19.Items.Add("1.6");
		this.PYL_Temp19.Items.Add("1.5");
		this.PYL_Temp19.Items.Add("1.4");
		this.PYL_Temp19.Items.Add("1.3");
		this.PYL_Temp19.Items.Add("1.2");
		this.PYL_Temp19.Items.Add("1.1");
		this.PYL_Temp19.Items.Add("1.0");
		this.PYL_Temp19.Items.Add("0.9");
		this.PYL_Temp19.Items.Add("0.8");
		this.PYL_Temp19.Items.Add("0.7");
		this.PYL_Temp19.Items.Add("0.6");
		this.PYL_Temp19.Items.Add("0.5");
		this.PYL_Temp19.Items.Add("0.4");
		this.PYL_Temp19.Items.Add("0.3");
		this.PYL_Temp19.Items.Add("0.2");
		this.PYL_Temp19.Items.Add("0.1");
		this.PYL_Temp19.Items.Add("0.0");
		this.PYL_Temp19.Items.Add("-0.1");
		this.PYL_Temp19.Items.Add("-0.2");
		this.PYL_Temp19.Items.Add("-0.3");
		this.PYL_Temp19.Items.Add("-0.4");
		this.PYL_Temp19.Items.Add("-0.5");
		this.PYL_Temp19.Items.Add("-0.6");
		this.PYL_Temp19.Items.Add("-0.7");
		this.PYL_Temp19.Items.Add("-0.8");
		this.PYL_Temp19.Items.Add("-0.9");
		this.PYL_Temp19.Items.Add("-1.0");
		this.PYL_Temp19.Items.Add("-1.1");
		this.PYL_Temp19.Items.Add("-1.2");
		this.PYL_Temp19.Items.Add("-1.3");
		this.PYL_Temp19.Items.Add("-1.4");
		this.PYL_Temp19.Items.Add("-1.5");
		this.PYL_Temp19.Items.Add("-1.6");
		this.PYL_Temp19.Items.Add("-1.7");
		this.PYL_Temp19.Items.Add("-1.8");
		this.PYL_Temp19.Items.Add("-1.9");
		this.PYL_Temp19.Items.Add("-2.0");
		this.PYL_Temp19.Items.Add("-2.1");
		this.PYL_Temp19.Items.Add("-2.2");
		this.PYL_Temp19.Items.Add("-2.3");
		this.PYL_Temp19.Items.Add("-2.4");
		this.PYL_Temp19.Items.Add("-2.5");
		this.PYL_Temp19.Items.Add("-2.6");
		this.PYL_Temp19.Items.Add("-2.7");
		this.PYL_Temp19.Items.Add("-2.8");
		this.PYL_Temp19.Items.Add("-2.9");
		this.PYL_Temp19.Items.Add("-3.0");
		this.PYL_Temp19.Items.Add("-3.1");
		this.PYL_Temp19.Items.Add("-3.2");
		this.PYL_Temp19.Items.Add("-3.3");
		this.PYL_Temp19.Items.Add("-3.4");
		this.PYL_Temp19.Items.Add("-3.5");
		this.PYL_Temp19.Items.Add("-3.6");
		this.PYL_Temp19.Items.Add("-3.7");
		this.PYL_Temp19.Items.Add("-3.8");
		this.PYL_Temp19.Items.Add("-3.9");
		this.PYL_Temp19.Items.Add("-4.0");
		this.PYL_Temp19.Items.Add("-4.1");
		this.PYL_Temp19.Items.Add("-4.2");
		this.PYL_Temp19.Items.Add("-4.3");
		this.PYL_Temp19.Items.Add("-4.4");
		this.PYL_Temp19.Items.Add("-4.5");
		this.PYL_Temp19.Items.Add("-4.6");
		this.PYL_Temp19.Items.Add("-4.7");
		this.PYL_Temp19.Items.Add("-4.8");
		this.PYL_Temp19.Items.Add("-4.9");
		this.PYL_Temp19.Items.Add("-5.0");
		this.PYL_Temp19.Items.Add("-5.1");
		this.PYL_Temp19.Items.Add("-5.2");
		this.PYL_Temp19.Items.Add("-5.3");
		this.PYL_Temp19.Items.Add("-5.4");
		this.PYL_Temp19.Items.Add("-5.5");
		this.PYL_Temp19.Items.Add("-5.6");
		this.PYL_Temp19.Items.Add("-5.7");
		this.PYL_Temp19.Items.Add("-5.8");
		this.PYL_Temp19.Items.Add("-5.9");
		this.PYL_Temp19.Items.Add("-6.0");
		this.PYL_Temp19.Items.Add("-6.1");
		this.PYL_Temp19.Items.Add("-6.2");
		this.PYL_Temp19.Items.Add("-6.3");
		this.PYL_Temp19.Items.Add("-6.4");
		this.PYL_Temp19.Items.Add("-6.5");
		this.PYL_Temp19.Items.Add("-6.6");
		this.PYL_Temp19.Items.Add("-6.7");
		this.PYL_Temp19.Items.Add("-6.8");
		this.PYL_Temp19.Items.Add("-6.9");
		this.PYL_Temp19.Items.Add("-7.0");
		this.PYL_Temp19.Items.Add("-7.1");
		this.PYL_Temp19.Items.Add("-7.2");
		this.PYL_Temp19.Items.Add("-7.3");
		this.PYL_Temp19.Items.Add("-7.4");
		this.PYL_Temp19.Items.Add("-7.5");
		this.PYL_Temp19.Items.Add("-7.6");
		this.PYL_Temp19.Items.Add("-7.7");
		this.PYL_Temp19.Items.Add("-7.8");
		this.PYL_Temp19.Items.Add("-7.9");
		this.PYL_Temp19.Items.Add("-8.0");
		this.PYL_Temp19.Items.Add("-8.1");
		this.PYL_Temp19.Items.Add("-8.2");
		this.PYL_Temp19.Items.Add("-8.3");
		this.PYL_Temp19.Items.Add("-8.4");
		this.PYL_Temp19.Items.Add("-8.5");
		this.PYL_Temp19.Items.Add("-8.6");
		this.PYL_Temp19.Items.Add("-8.7");
		this.PYL_Temp19.Items.Add("-8.8");
		this.PYL_Temp19.Items.Add("-8.9");
		this.PYL_Temp19.Items.Add("-9.0");
		this.PYL_Temp19.Items.Add("-9.1");
		this.PYL_Temp19.Items.Add("-9.2");
		this.PYL_Temp19.Items.Add("-9.3");
		this.PYL_Temp19.Items.Add("-9.4");
		this.PYL_Temp19.Items.Add("-9.5");
		this.PYL_Temp19.Items.Add("-9.6");
		this.PYL_Temp19.Items.Add("-9.7");
		this.PYL_Temp19.Items.Add("-9.8");
		this.PYL_Temp19.Items.Add("-9.9");
		this.PYL_Temp19.Items.Add("-10.0");
		this.PYL_Temp19.Items.Add("-10.1");
		this.PYL_Temp19.Items.Add("-10.2");
		this.PYL_Temp19.Items.Add("-10.3");
		this.PYL_Temp19.Items.Add("-10.4");
		this.PYL_Temp19.Items.Add("-10.5");
		this.PYL_Temp19.Items.Add("-10.6");
		this.PYL_Temp19.Items.Add("-10.7");
		this.PYL_Temp19.Items.Add("-10.8");
		this.PYL_Temp19.Items.Add("-10.9");
		this.PYL_Temp19.Items.Add("-11.0");
		this.PYL_Temp19.Items.Add("-11.1");
		this.PYL_Temp19.Items.Add("-11.2");
		this.PYL_Temp19.Items.Add("-11.3");
		this.PYL_Temp19.Items.Add("-11.4");
		this.PYL_Temp19.Items.Add("-11.5");
		this.PYL_Temp19.Items.Add("-11.6");
		this.PYL_Temp19.Items.Add("-11.7");
		this.PYL_Temp19.Items.Add("-11.8");
		this.PYL_Temp19.Items.Add("-1.9");
		this.PYL_Temp19.Items.Add("-12.0");
		this.PYL_Temp19.Items.Add("-12.1");
		this.PYL_Temp19.Items.Add("-12.2");
		this.PYL_Temp19.Items.Add("-12.3");
		this.PYL_Temp19.Items.Add("-12.4");
		this.PYL_Temp19.Items.Add("-12.5");
		this.PYL_Temp19.Items.Add("-12.6");
		this.PYL_Temp19.Items.Add("-12.7");
		this.PYL_Temp19.Items.Add("-12.8");
		this.PYL_Temp19.Items.Add("-12.9");
		this.PYL_Temp19.Items.Add("-13.0");
		this.PYL_Temp19.Items.Add("-13.1");
		this.PYL_Temp19.Items.Add("-13.2");
		this.PYL_Temp19.Items.Add("-13.3");
		this.PYL_Temp19.Items.Add("-13.4");
		this.PYL_Temp19.Items.Add("-13.5");
		this.PYL_Temp19.Items.Add("-13.6");
		this.PYL_Temp19.Items.Add("-13.7");
		this.PYL_Temp19.Items.Add("-13.8");
		this.PYL_Temp19.Items.Add("-13.9");
		this.PYL_Temp19.Items.Add("-14.0");
		this.PYL_Temp19.Items.Add("-14.1");
		this.PYL_Temp19.Items.Add("-14.2");
		this.PYL_Temp19.Items.Add("-14.3");
		this.PYL_Temp19.Items.Add("-14.4");
		this.PYL_Temp19.Items.Add("-14.5");
		this.PYL_Temp19.Items.Add("-14.6");
		this.PYL_Temp19.Items.Add("-14.7");
		this.PYL_Temp19.Items.Add("-14.8");
		this.PYL_Temp19.Items.Add("-14.9");
		this.PYL_Temp19.Items.Add("-15.0");
		this.PYL_Temp19.Items.Add("-15.1");
		this.PYL_Temp19.Items.Add("-15.2");
		this.PYL_Temp19.Items.Add("-15.3");
		this.PYL_Temp19.Items.Add("-15.4");
		this.PYL_Temp19.Items.Add("-15.5");
		this.PYL_Temp19.Items.Add("-15.6");
		this.PYL_Temp19.Items.Add("-15.7");
		this.PYL_Temp19.Items.Add("-15.8");
		this.PYL_Temp19.Items.Add("-15.9");
		this.PYL_Temp19.Items.Add("-16.0");
		this.PYL_Temp19.Items.Add("-16.1");
		this.PYL_Temp19.Items.Add("-16.2");
		this.PYL_Temp19.Items.Add("-16.3");
		this.PYL_Temp19.Items.Add("-16.4");
		this.PYL_Temp19.Items.Add("-16.5");
		this.PYL_Temp19.Items.Add("-16.6");
		this.PYL_Temp19.Items.Add("-16.7");
		this.PYL_Temp19.Items.Add("-16.8");
		this.PYL_Temp19.Items.Add("-16.9");
		this.PYL_Temp19.Items.Add("-17.0");
		this.PYL_Temp19.Items.Add("-17.1");
		this.PYL_Temp19.Items.Add("-17.2");
		this.PYL_Temp19.Items.Add("-17.3");
		this.PYL_Temp19.Items.Add("-17.4");
		this.PYL_Temp19.Items.Add("-17.5");
		this.PYL_Temp19.Items.Add("-17.6");
		this.PYL_Temp19.Items.Add("-17.7");
		this.PYL_Temp19.Items.Add("-17.8");
		this.PYL_Temp19.Items.Add("-17.9");
		this.PYL_Temp19.Items.Add("-18.0");
		this.PYL_Temp19.Items.Add("-18.1");
		this.PYL_Temp19.Items.Add("-18.2");
		this.PYL_Temp19.Items.Add("-18.3");
		this.PYL_Temp19.Items.Add("-18.4");
		this.PYL_Temp19.Items.Add("-18.5");
		this.PYL_Temp19.Items.Add("-18.6");
		this.PYL_Temp19.Items.Add("-18.7");
		this.PYL_Temp19.Items.Add("-18.8");
		this.PYL_Temp19.Items.Add("-18.9");
		this.PYL_Temp19.Items.Add("-19.0");
		this.PYL_Temp19.Items.Add("-19.1");
		this.PYL_Temp19.Items.Add("-19.2");
		this.PYL_Temp19.Items.Add("-19.3");
		this.PYL_Temp19.Items.Add("-19.4");
		this.PYL_Temp19.Items.Add("-19.5");
		this.PYL_Temp19.Items.Add("-19.6");
		this.PYL_Temp19.Items.Add("-19.7");
		this.PYL_Temp19.Items.Add("-19.8");
		this.PYL_Temp19.Items.Add("-19.9");
		this.PYL_Temp19.Items.Add("-20.0");
		this.PYL_Temp19.Location = new System.Drawing.Point(945, 577);
		this.PYL_Temp19.Name = "PYL_Temp19";
		this.PYL_Temp19.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp19.TabIndex = 206;
		this.PYL_Temp19.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.PYL_Temp19.SelectedItemChanged += new System.EventHandler(PYL_Temp19_SelectedItemChanged);
		this.label109.AutoSize = true;
		this.label109.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label109.Location = new System.Drawing.Point(831, 579);
		this.label109.Name = "label109";
		this.label109.Size = new System.Drawing.Size(124, 21);
		this.label109.TabIndex = 205;
		this.label109.Text = "第19路偏移量：";
		this.label110.AutoSize = true;
		this.label110.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label110.Location = new System.Drawing.Point(1007, 542);
		this.label110.Name = "label110";
		this.label110.Size = new System.Drawing.Size(26, 22);
		this.label110.TabIndex = 203;
		this.label110.Text = "℃";
		this.button31.Location = new System.Drawing.Point(1132, 538);
		this.button31.Name = "button31";
		this.button31.Size = new System.Drawing.Size(57, 29);
		this.button31.TabIndex = 202;
		this.button31.Text = "设置";
		this.button31.UseVisualStyleBackColor = true;
		this.button31.Click += new System.EventHandler(button31_Click);
		this.button32.Location = new System.Drawing.Point(1052, 538);
		this.button32.Name = "button32";
		this.button32.Size = new System.Drawing.Size(57, 29);
		this.button32.TabIndex = 199;
		this.button32.Text = "读取";
		this.button32.UseVisualStyleBackColor = true;
		this.button32.Click += new System.EventHandler(button32_Click);
		this.PYL_Temp18.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp18.Items.Add("10.0");
		this.PYL_Temp18.Items.Add("9.9");
		this.PYL_Temp18.Items.Add("9.8");
		this.PYL_Temp18.Items.Add("9.7");
		this.PYL_Temp18.Items.Add("9.6");
		this.PYL_Temp18.Items.Add("9.5");
		this.PYL_Temp18.Items.Add("9.4");
		this.PYL_Temp18.Items.Add("9.3");
		this.PYL_Temp18.Items.Add("9.2");
		this.PYL_Temp18.Items.Add("9.1");
		this.PYL_Temp18.Items.Add("9.0");
		this.PYL_Temp18.Items.Add("8.9");
		this.PYL_Temp18.Items.Add("8.8");
		this.PYL_Temp18.Items.Add("8.7");
		this.PYL_Temp18.Items.Add("8.6");
		this.PYL_Temp18.Items.Add("8.5");
		this.PYL_Temp18.Items.Add("8.4");
		this.PYL_Temp18.Items.Add("8.3");
		this.PYL_Temp18.Items.Add("8.2");
		this.PYL_Temp18.Items.Add("8.1");
		this.PYL_Temp18.Items.Add("8.0");
		this.PYL_Temp18.Items.Add("7.9");
		this.PYL_Temp18.Items.Add("7.8");
		this.PYL_Temp18.Items.Add("7.7");
		this.PYL_Temp18.Items.Add("7.6");
		this.PYL_Temp18.Items.Add("7.5");
		this.PYL_Temp18.Items.Add("7.4");
		this.PYL_Temp18.Items.Add("7.3");
		this.PYL_Temp18.Items.Add("7.2");
		this.PYL_Temp18.Items.Add("7.1");
		this.PYL_Temp18.Items.Add("7.0");
		this.PYL_Temp18.Items.Add("6.9");
		this.PYL_Temp18.Items.Add("6.8");
		this.PYL_Temp18.Items.Add("6.7");
		this.PYL_Temp18.Items.Add("6.6");
		this.PYL_Temp18.Items.Add("6.5");
		this.PYL_Temp18.Items.Add("6.4");
		this.PYL_Temp18.Items.Add("6.3");
		this.PYL_Temp18.Items.Add("6.2");
		this.PYL_Temp18.Items.Add("6.1");
		this.PYL_Temp18.Items.Add("6.0");
		this.PYL_Temp18.Items.Add("5.9");
		this.PYL_Temp18.Items.Add("5.8");
		this.PYL_Temp18.Items.Add("5.7");
		this.PYL_Temp18.Items.Add("5.6");
		this.PYL_Temp18.Items.Add("5.5");
		this.PYL_Temp18.Items.Add("5.4");
		this.PYL_Temp18.Items.Add("5.3");
		this.PYL_Temp18.Items.Add("5.2");
		this.PYL_Temp18.Items.Add("5.1");
		this.PYL_Temp18.Items.Add("5.0");
		this.PYL_Temp18.Items.Add("4.9");
		this.PYL_Temp18.Items.Add("4.8");
		this.PYL_Temp18.Items.Add("4.7");
		this.PYL_Temp18.Items.Add("4.6");
		this.PYL_Temp18.Items.Add("4.5");
		this.PYL_Temp18.Items.Add("4.4");
		this.PYL_Temp18.Items.Add("4.3");
		this.PYL_Temp18.Items.Add("4.2");
		this.PYL_Temp18.Items.Add("4.1");
		this.PYL_Temp18.Items.Add("4.0");
		this.PYL_Temp18.Items.Add("3.9");
		this.PYL_Temp18.Items.Add("3.8");
		this.PYL_Temp18.Items.Add("3.7");
		this.PYL_Temp18.Items.Add("3.6");
		this.PYL_Temp18.Items.Add("3.5");
		this.PYL_Temp18.Items.Add("3.4");
		this.PYL_Temp18.Items.Add("3.3");
		this.PYL_Temp18.Items.Add("3.2");
		this.PYL_Temp18.Items.Add("3.1");
		this.PYL_Temp18.Items.Add("3.0");
		this.PYL_Temp18.Items.Add("2.9");
		this.PYL_Temp18.Items.Add("2.8");
		this.PYL_Temp18.Items.Add("2.7");
		this.PYL_Temp18.Items.Add("2.6");
		this.PYL_Temp18.Items.Add("2.5");
		this.PYL_Temp18.Items.Add("2.4");
		this.PYL_Temp18.Items.Add("2.3");
		this.PYL_Temp18.Items.Add("2.2");
		this.PYL_Temp18.Items.Add("2.1");
		this.PYL_Temp18.Items.Add("2.0");
		this.PYL_Temp18.Items.Add("1.9");
		this.PYL_Temp18.Items.Add("1.8");
		this.PYL_Temp18.Items.Add("1.7");
		this.PYL_Temp18.Items.Add("1.6");
		this.PYL_Temp18.Items.Add("1.5");
		this.PYL_Temp18.Items.Add("1.4");
		this.PYL_Temp18.Items.Add("1.3");
		this.PYL_Temp18.Items.Add("1.2");
		this.PYL_Temp18.Items.Add("1.1");
		this.PYL_Temp18.Items.Add("1.0");
		this.PYL_Temp18.Items.Add("0.9");
		this.PYL_Temp18.Items.Add("0.8");
		this.PYL_Temp18.Items.Add("0.7");
		this.PYL_Temp18.Items.Add("0.6");
		this.PYL_Temp18.Items.Add("0.5");
		this.PYL_Temp18.Items.Add("0.4");
		this.PYL_Temp18.Items.Add("0.3");
		this.PYL_Temp18.Items.Add("0.2");
		this.PYL_Temp18.Items.Add("0.1");
		this.PYL_Temp18.Items.Add("0.0");
		this.PYL_Temp18.Items.Add("-0.1");
		this.PYL_Temp18.Items.Add("-0.2");
		this.PYL_Temp18.Items.Add("-0.3");
		this.PYL_Temp18.Items.Add("-0.4");
		this.PYL_Temp18.Items.Add("-0.5");
		this.PYL_Temp18.Items.Add("-0.6");
		this.PYL_Temp18.Items.Add("-0.7");
		this.PYL_Temp18.Items.Add("-0.8");
		this.PYL_Temp18.Items.Add("-0.9");
		this.PYL_Temp18.Items.Add("-1.0");
		this.PYL_Temp18.Items.Add("-1.1");
		this.PYL_Temp18.Items.Add("-1.2");
		this.PYL_Temp18.Items.Add("-1.3");
		this.PYL_Temp18.Items.Add("-1.4");
		this.PYL_Temp18.Items.Add("-1.5");
		this.PYL_Temp18.Items.Add("-1.6");
		this.PYL_Temp18.Items.Add("-1.7");
		this.PYL_Temp18.Items.Add("-1.8");
		this.PYL_Temp18.Items.Add("-1.9");
		this.PYL_Temp18.Items.Add("-2.0");
		this.PYL_Temp18.Items.Add("-2.1");
		this.PYL_Temp18.Items.Add("-2.2");
		this.PYL_Temp18.Items.Add("-2.3");
		this.PYL_Temp18.Items.Add("-2.4");
		this.PYL_Temp18.Items.Add("-2.5");
		this.PYL_Temp18.Items.Add("-2.6");
		this.PYL_Temp18.Items.Add("-2.7");
		this.PYL_Temp18.Items.Add("-2.8");
		this.PYL_Temp18.Items.Add("-2.9");
		this.PYL_Temp18.Items.Add("-3.0");
		this.PYL_Temp18.Items.Add("-3.1");
		this.PYL_Temp18.Items.Add("-3.2");
		this.PYL_Temp18.Items.Add("-3.3");
		this.PYL_Temp18.Items.Add("-3.4");
		this.PYL_Temp18.Items.Add("-3.5");
		this.PYL_Temp18.Items.Add("-3.6");
		this.PYL_Temp18.Items.Add("-3.7");
		this.PYL_Temp18.Items.Add("-3.8");
		this.PYL_Temp18.Items.Add("-3.9");
		this.PYL_Temp18.Items.Add("-4.0");
		this.PYL_Temp18.Items.Add("-4.1");
		this.PYL_Temp18.Items.Add("-4.2");
		this.PYL_Temp18.Items.Add("-4.3");
		this.PYL_Temp18.Items.Add("-4.4");
		this.PYL_Temp18.Items.Add("-4.5");
		this.PYL_Temp18.Items.Add("-4.6");
		this.PYL_Temp18.Items.Add("-4.7");
		this.PYL_Temp18.Items.Add("-4.8");
		this.PYL_Temp18.Items.Add("-4.9");
		this.PYL_Temp18.Items.Add("-5.0");
		this.PYL_Temp18.Items.Add("-5.1");
		this.PYL_Temp18.Items.Add("-5.2");
		this.PYL_Temp18.Items.Add("-5.3");
		this.PYL_Temp18.Items.Add("-5.4");
		this.PYL_Temp18.Items.Add("-5.5");
		this.PYL_Temp18.Items.Add("-5.6");
		this.PYL_Temp18.Items.Add("-5.7");
		this.PYL_Temp18.Items.Add("-5.8");
		this.PYL_Temp18.Items.Add("-5.9");
		this.PYL_Temp18.Items.Add("-6.0");
		this.PYL_Temp18.Items.Add("-6.1");
		this.PYL_Temp18.Items.Add("-6.2");
		this.PYL_Temp18.Items.Add("-6.3");
		this.PYL_Temp18.Items.Add("-6.4");
		this.PYL_Temp18.Items.Add("-6.5");
		this.PYL_Temp18.Items.Add("-6.6");
		this.PYL_Temp18.Items.Add("-6.7");
		this.PYL_Temp18.Items.Add("-6.8");
		this.PYL_Temp18.Items.Add("-6.9");
		this.PYL_Temp18.Items.Add("-7.0");
		this.PYL_Temp18.Items.Add("-7.1");
		this.PYL_Temp18.Items.Add("-7.2");
		this.PYL_Temp18.Items.Add("-7.3");
		this.PYL_Temp18.Items.Add("-7.4");
		this.PYL_Temp18.Items.Add("-7.5");
		this.PYL_Temp18.Items.Add("-7.6");
		this.PYL_Temp18.Items.Add("-7.7");
		this.PYL_Temp18.Items.Add("-7.8");
		this.PYL_Temp18.Items.Add("-7.9");
		this.PYL_Temp18.Items.Add("-8.0");
		this.PYL_Temp18.Items.Add("-8.1");
		this.PYL_Temp18.Items.Add("-8.2");
		this.PYL_Temp18.Items.Add("-8.3");
		this.PYL_Temp18.Items.Add("-8.4");
		this.PYL_Temp18.Items.Add("-8.5");
		this.PYL_Temp18.Items.Add("-8.6");
		this.PYL_Temp18.Items.Add("-8.7");
		this.PYL_Temp18.Items.Add("-8.8");
		this.PYL_Temp18.Items.Add("-8.9");
		this.PYL_Temp18.Items.Add("-9.0");
		this.PYL_Temp18.Items.Add("-9.1");
		this.PYL_Temp18.Items.Add("-9.2");
		this.PYL_Temp18.Items.Add("-9.3");
		this.PYL_Temp18.Items.Add("-9.4");
		this.PYL_Temp18.Items.Add("-9.5");
		this.PYL_Temp18.Items.Add("-9.6");
		this.PYL_Temp18.Items.Add("-9.7");
		this.PYL_Temp18.Items.Add("-9.8");
		this.PYL_Temp18.Items.Add("-9.9");
		this.PYL_Temp18.Items.Add("-10.0");
		this.PYL_Temp18.Items.Add("-10.1");
		this.PYL_Temp18.Items.Add("-10.2");
		this.PYL_Temp18.Items.Add("-10.3");
		this.PYL_Temp18.Items.Add("-10.4");
		this.PYL_Temp18.Items.Add("-10.5");
		this.PYL_Temp18.Items.Add("-10.6");
		this.PYL_Temp18.Items.Add("-10.7");
		this.PYL_Temp18.Items.Add("-10.8");
		this.PYL_Temp18.Items.Add("-10.9");
		this.PYL_Temp18.Items.Add("-11.0");
		this.PYL_Temp18.Items.Add("-11.1");
		this.PYL_Temp18.Items.Add("-11.2");
		this.PYL_Temp18.Items.Add("-11.3");
		this.PYL_Temp18.Items.Add("-11.4");
		this.PYL_Temp18.Items.Add("-11.5");
		this.PYL_Temp18.Items.Add("-11.6");
		this.PYL_Temp18.Items.Add("-11.7");
		this.PYL_Temp18.Items.Add("-11.8");
		this.PYL_Temp18.Items.Add("-1.9");
		this.PYL_Temp18.Items.Add("-12.0");
		this.PYL_Temp18.Items.Add("-12.1");
		this.PYL_Temp18.Items.Add("-12.2");
		this.PYL_Temp18.Items.Add("-12.3");
		this.PYL_Temp18.Items.Add("-12.4");
		this.PYL_Temp18.Items.Add("-12.5");
		this.PYL_Temp18.Items.Add("-12.6");
		this.PYL_Temp18.Items.Add("-12.7");
		this.PYL_Temp18.Items.Add("-12.8");
		this.PYL_Temp18.Items.Add("-12.9");
		this.PYL_Temp18.Items.Add("-13.0");
		this.PYL_Temp18.Items.Add("-13.1");
		this.PYL_Temp18.Items.Add("-13.2");
		this.PYL_Temp18.Items.Add("-13.3");
		this.PYL_Temp18.Items.Add("-13.4");
		this.PYL_Temp18.Items.Add("-13.5");
		this.PYL_Temp18.Items.Add("-13.6");
		this.PYL_Temp18.Items.Add("-13.7");
		this.PYL_Temp18.Items.Add("-13.8");
		this.PYL_Temp18.Items.Add("-13.9");
		this.PYL_Temp18.Items.Add("-14.0");
		this.PYL_Temp18.Items.Add("-14.1");
		this.PYL_Temp18.Items.Add("-14.2");
		this.PYL_Temp18.Items.Add("-14.3");
		this.PYL_Temp18.Items.Add("-14.4");
		this.PYL_Temp18.Items.Add("-14.5");
		this.PYL_Temp18.Items.Add("-14.6");
		this.PYL_Temp18.Items.Add("-14.7");
		this.PYL_Temp18.Items.Add("-14.8");
		this.PYL_Temp18.Items.Add("-14.9");
		this.PYL_Temp18.Items.Add("-15.0");
		this.PYL_Temp18.Items.Add("-15.1");
		this.PYL_Temp18.Items.Add("-15.2");
		this.PYL_Temp18.Items.Add("-15.3");
		this.PYL_Temp18.Items.Add("-15.4");
		this.PYL_Temp18.Items.Add("-15.5");
		this.PYL_Temp18.Items.Add("-15.6");
		this.PYL_Temp18.Items.Add("-15.7");
		this.PYL_Temp18.Items.Add("-15.8");
		this.PYL_Temp18.Items.Add("-15.9");
		this.PYL_Temp18.Items.Add("-16.0");
		this.PYL_Temp18.Items.Add("-16.1");
		this.PYL_Temp18.Items.Add("-16.2");
		this.PYL_Temp18.Items.Add("-16.3");
		this.PYL_Temp18.Items.Add("-16.4");
		this.PYL_Temp18.Items.Add("-16.5");
		this.PYL_Temp18.Items.Add("-16.6");
		this.PYL_Temp18.Items.Add("-16.7");
		this.PYL_Temp18.Items.Add("-16.8");
		this.PYL_Temp18.Items.Add("-16.9");
		this.PYL_Temp18.Items.Add("-17.0");
		this.PYL_Temp18.Items.Add("-17.1");
		this.PYL_Temp18.Items.Add("-17.2");
		this.PYL_Temp18.Items.Add("-17.3");
		this.PYL_Temp18.Items.Add("-17.4");
		this.PYL_Temp18.Items.Add("-17.5");
		this.PYL_Temp18.Items.Add("-17.6");
		this.PYL_Temp18.Items.Add("-17.7");
		this.PYL_Temp18.Items.Add("-17.8");
		this.PYL_Temp18.Items.Add("-17.9");
		this.PYL_Temp18.Items.Add("-18.0");
		this.PYL_Temp18.Items.Add("-18.1");
		this.PYL_Temp18.Items.Add("-18.2");
		this.PYL_Temp18.Items.Add("-18.3");
		this.PYL_Temp18.Items.Add("-18.4");
		this.PYL_Temp18.Items.Add("-18.5");
		this.PYL_Temp18.Items.Add("-18.6");
		this.PYL_Temp18.Items.Add("-18.7");
		this.PYL_Temp18.Items.Add("-18.8");
		this.PYL_Temp18.Items.Add("-18.9");
		this.PYL_Temp18.Items.Add("-19.0");
		this.PYL_Temp18.Items.Add("-19.1");
		this.PYL_Temp18.Items.Add("-19.2");
		this.PYL_Temp18.Items.Add("-19.3");
		this.PYL_Temp18.Items.Add("-19.4");
		this.PYL_Temp18.Items.Add("-19.5");
		this.PYL_Temp18.Items.Add("-19.6");
		this.PYL_Temp18.Items.Add("-19.7");
		this.PYL_Temp18.Items.Add("-19.8");
		this.PYL_Temp18.Items.Add("-19.9");
		this.PYL_Temp18.Items.Add("-20.0");
		this.PYL_Temp18.Location = new System.Drawing.Point(945, 538);
		this.PYL_Temp18.Name = "PYL_Temp18";
		this.PYL_Temp18.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp18.TabIndex = 201;
		this.PYL_Temp18.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.PYL_Temp18.SelectedItemChanged += new System.EventHandler(PYL_Temp18_SelectedItemChanged);
		this.label111.AutoSize = true;
		this.label111.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label111.Location = new System.Drawing.Point(831, 540);
		this.label111.Name = "label111";
		this.label111.Size = new System.Drawing.Size(124, 21);
		this.label111.TabIndex = 200;
		this.label111.Text = "第18路偏移量：";
		this.label112.AutoSize = true;
		this.label112.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label112.Location = new System.Drawing.Point(1007, 502);
		this.label112.Name = "label112";
		this.label112.Size = new System.Drawing.Size(26, 22);
		this.label112.TabIndex = 198;
		this.label112.Text = "℃";
		this.button33.Location = new System.Drawing.Point(1132, 498);
		this.button33.Name = "button33";
		this.button33.Size = new System.Drawing.Size(57, 29);
		this.button33.TabIndex = 197;
		this.button33.Text = "设置";
		this.button33.UseVisualStyleBackColor = true;
		this.button33.Click += new System.EventHandler(button33_Click);
		this.button34.Location = new System.Drawing.Point(1052, 498);
		this.button34.Name = "button34";
		this.button34.Size = new System.Drawing.Size(57, 29);
		this.button34.TabIndex = 194;
		this.button34.Text = "读取";
		this.button34.UseVisualStyleBackColor = true;
		this.button34.Click += new System.EventHandler(button34_Click);
		this.PYL_Temp17.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.PYL_Temp17.Items.Add("10.0");
		this.PYL_Temp17.Items.Add("9.9");
		this.PYL_Temp17.Items.Add("9.8");
		this.PYL_Temp17.Items.Add("9.7");
		this.PYL_Temp17.Items.Add("9.6");
		this.PYL_Temp17.Items.Add("9.5");
		this.PYL_Temp17.Items.Add("9.4");
		this.PYL_Temp17.Items.Add("9.3");
		this.PYL_Temp17.Items.Add("9.2");
		this.PYL_Temp17.Items.Add("9.1");
		this.PYL_Temp17.Items.Add("9.0");
		this.PYL_Temp17.Items.Add("8.9");
		this.PYL_Temp17.Items.Add("8.8");
		this.PYL_Temp17.Items.Add("8.7");
		this.PYL_Temp17.Items.Add("8.6");
		this.PYL_Temp17.Items.Add("8.5");
		this.PYL_Temp17.Items.Add("8.4");
		this.PYL_Temp17.Items.Add("8.3");
		this.PYL_Temp17.Items.Add("8.2");
		this.PYL_Temp17.Items.Add("8.1");
		this.PYL_Temp17.Items.Add("8.0");
		this.PYL_Temp17.Items.Add("7.9");
		this.PYL_Temp17.Items.Add("7.8");
		this.PYL_Temp17.Items.Add("7.7");
		this.PYL_Temp17.Items.Add("7.6");
		this.PYL_Temp17.Items.Add("7.5");
		this.PYL_Temp17.Items.Add("7.4");
		this.PYL_Temp17.Items.Add("7.3");
		this.PYL_Temp17.Items.Add("7.2");
		this.PYL_Temp17.Items.Add("7.1");
		this.PYL_Temp17.Items.Add("7.0");
		this.PYL_Temp17.Items.Add("6.9");
		this.PYL_Temp17.Items.Add("6.8");
		this.PYL_Temp17.Items.Add("6.7");
		this.PYL_Temp17.Items.Add("6.6");
		this.PYL_Temp17.Items.Add("6.5");
		this.PYL_Temp17.Items.Add("6.4");
		this.PYL_Temp17.Items.Add("6.3");
		this.PYL_Temp17.Items.Add("6.2");
		this.PYL_Temp17.Items.Add("6.1");
		this.PYL_Temp17.Items.Add("6.0");
		this.PYL_Temp17.Items.Add("5.9");
		this.PYL_Temp17.Items.Add("5.8");
		this.PYL_Temp17.Items.Add("5.7");
		this.PYL_Temp17.Items.Add("5.6");
		this.PYL_Temp17.Items.Add("5.5");
		this.PYL_Temp17.Items.Add("5.4");
		this.PYL_Temp17.Items.Add("5.3");
		this.PYL_Temp17.Items.Add("5.2");
		this.PYL_Temp17.Items.Add("5.1");
		this.PYL_Temp17.Items.Add("5.0");
		this.PYL_Temp17.Items.Add("4.9");
		this.PYL_Temp17.Items.Add("4.8");
		this.PYL_Temp17.Items.Add("4.7");
		this.PYL_Temp17.Items.Add("4.6");
		this.PYL_Temp17.Items.Add("4.5");
		this.PYL_Temp17.Items.Add("4.4");
		this.PYL_Temp17.Items.Add("4.3");
		this.PYL_Temp17.Items.Add("4.2");
		this.PYL_Temp17.Items.Add("4.1");
		this.PYL_Temp17.Items.Add("4.0");
		this.PYL_Temp17.Items.Add("3.9");
		this.PYL_Temp17.Items.Add("3.8");
		this.PYL_Temp17.Items.Add("3.7");
		this.PYL_Temp17.Items.Add("3.6");
		this.PYL_Temp17.Items.Add("3.5");
		this.PYL_Temp17.Items.Add("3.4");
		this.PYL_Temp17.Items.Add("3.3");
		this.PYL_Temp17.Items.Add("3.2");
		this.PYL_Temp17.Items.Add("3.1");
		this.PYL_Temp17.Items.Add("3.0");
		this.PYL_Temp17.Items.Add("2.9");
		this.PYL_Temp17.Items.Add("2.8");
		this.PYL_Temp17.Items.Add("2.7");
		this.PYL_Temp17.Items.Add("2.6");
		this.PYL_Temp17.Items.Add("2.5");
		this.PYL_Temp17.Items.Add("2.4");
		this.PYL_Temp17.Items.Add("2.3");
		this.PYL_Temp17.Items.Add("2.2");
		this.PYL_Temp17.Items.Add("2.1");
		this.PYL_Temp17.Items.Add("2.0");
		this.PYL_Temp17.Items.Add("1.9");
		this.PYL_Temp17.Items.Add("1.8");
		this.PYL_Temp17.Items.Add("1.7");
		this.PYL_Temp17.Items.Add("1.6");
		this.PYL_Temp17.Items.Add("1.5");
		this.PYL_Temp17.Items.Add("1.4");
		this.PYL_Temp17.Items.Add("1.3");
		this.PYL_Temp17.Items.Add("1.2");
		this.PYL_Temp17.Items.Add("1.1");
		this.PYL_Temp17.Items.Add("1.0");
		this.PYL_Temp17.Items.Add("0.9");
		this.PYL_Temp17.Items.Add("0.8");
		this.PYL_Temp17.Items.Add("0.7");
		this.PYL_Temp17.Items.Add("0.6");
		this.PYL_Temp17.Items.Add("0.5");
		this.PYL_Temp17.Items.Add("0.4");
		this.PYL_Temp17.Items.Add("0.3");
		this.PYL_Temp17.Items.Add("0.2");
		this.PYL_Temp17.Items.Add("0.1");
		this.PYL_Temp17.Items.Add("0.0");
		this.PYL_Temp17.Items.Add("-0.1");
		this.PYL_Temp17.Items.Add("-0.2");
		this.PYL_Temp17.Items.Add("-0.3");
		this.PYL_Temp17.Items.Add("-0.4");
		this.PYL_Temp17.Items.Add("-0.5");
		this.PYL_Temp17.Items.Add("-0.6");
		this.PYL_Temp17.Items.Add("-0.7");
		this.PYL_Temp17.Items.Add("-0.8");
		this.PYL_Temp17.Items.Add("-0.9");
		this.PYL_Temp17.Items.Add("-1.0");
		this.PYL_Temp17.Items.Add("-1.1");
		this.PYL_Temp17.Items.Add("-1.2");
		this.PYL_Temp17.Items.Add("-1.3");
		this.PYL_Temp17.Items.Add("-1.4");
		this.PYL_Temp17.Items.Add("-1.5");
		this.PYL_Temp17.Items.Add("-1.6");
		this.PYL_Temp17.Items.Add("-1.7");
		this.PYL_Temp17.Items.Add("-1.8");
		this.PYL_Temp17.Items.Add("-1.9");
		this.PYL_Temp17.Items.Add("-2.0");
		this.PYL_Temp17.Items.Add("-2.1");
		this.PYL_Temp17.Items.Add("-2.2");
		this.PYL_Temp17.Items.Add("-2.3");
		this.PYL_Temp17.Items.Add("-2.4");
		this.PYL_Temp17.Items.Add("-2.5");
		this.PYL_Temp17.Items.Add("-2.6");
		this.PYL_Temp17.Items.Add("-2.7");
		this.PYL_Temp17.Items.Add("-2.8");
		this.PYL_Temp17.Items.Add("-2.9");
		this.PYL_Temp17.Items.Add("-3.0");
		this.PYL_Temp17.Items.Add("-3.1");
		this.PYL_Temp17.Items.Add("-3.2");
		this.PYL_Temp17.Items.Add("-3.3");
		this.PYL_Temp17.Items.Add("-3.4");
		this.PYL_Temp17.Items.Add("-3.5");
		this.PYL_Temp17.Items.Add("-3.6");
		this.PYL_Temp17.Items.Add("-3.7");
		this.PYL_Temp17.Items.Add("-3.8");
		this.PYL_Temp17.Items.Add("-3.9");
		this.PYL_Temp17.Items.Add("-4.0");
		this.PYL_Temp17.Items.Add("-4.1");
		this.PYL_Temp17.Items.Add("-4.2");
		this.PYL_Temp17.Items.Add("-4.3");
		this.PYL_Temp17.Items.Add("-4.4");
		this.PYL_Temp17.Items.Add("-4.5");
		this.PYL_Temp17.Items.Add("-4.6");
		this.PYL_Temp17.Items.Add("-4.7");
		this.PYL_Temp17.Items.Add("-4.8");
		this.PYL_Temp17.Items.Add("-4.9");
		this.PYL_Temp17.Items.Add("-5.0");
		this.PYL_Temp17.Items.Add("-5.1");
		this.PYL_Temp17.Items.Add("-5.2");
		this.PYL_Temp17.Items.Add("-5.3");
		this.PYL_Temp17.Items.Add("-5.4");
		this.PYL_Temp17.Items.Add("-5.5");
		this.PYL_Temp17.Items.Add("-5.6");
		this.PYL_Temp17.Items.Add("-5.7");
		this.PYL_Temp17.Items.Add("-5.8");
		this.PYL_Temp17.Items.Add("-5.9");
		this.PYL_Temp17.Items.Add("-6.0");
		this.PYL_Temp17.Items.Add("-6.1");
		this.PYL_Temp17.Items.Add("-6.2");
		this.PYL_Temp17.Items.Add("-6.3");
		this.PYL_Temp17.Items.Add("-6.4");
		this.PYL_Temp17.Items.Add("-6.5");
		this.PYL_Temp17.Items.Add("-6.6");
		this.PYL_Temp17.Items.Add("-6.7");
		this.PYL_Temp17.Items.Add("-6.8");
		this.PYL_Temp17.Items.Add("-6.9");
		this.PYL_Temp17.Items.Add("-7.0");
		this.PYL_Temp17.Items.Add("-7.1");
		this.PYL_Temp17.Items.Add("-7.2");
		this.PYL_Temp17.Items.Add("-7.3");
		this.PYL_Temp17.Items.Add("-7.4");
		this.PYL_Temp17.Items.Add("-7.5");
		this.PYL_Temp17.Items.Add("-7.6");
		this.PYL_Temp17.Items.Add("-7.7");
		this.PYL_Temp17.Items.Add("-7.8");
		this.PYL_Temp17.Items.Add("-7.9");
		this.PYL_Temp17.Items.Add("-8.0");
		this.PYL_Temp17.Items.Add("-8.1");
		this.PYL_Temp17.Items.Add("-8.2");
		this.PYL_Temp17.Items.Add("-8.3");
		this.PYL_Temp17.Items.Add("-8.4");
		this.PYL_Temp17.Items.Add("-8.5");
		this.PYL_Temp17.Items.Add("-8.6");
		this.PYL_Temp17.Items.Add("-8.7");
		this.PYL_Temp17.Items.Add("-8.8");
		this.PYL_Temp17.Items.Add("-8.9");
		this.PYL_Temp17.Items.Add("-9.0");
		this.PYL_Temp17.Items.Add("-9.1");
		this.PYL_Temp17.Items.Add("-9.2");
		this.PYL_Temp17.Items.Add("-9.3");
		this.PYL_Temp17.Items.Add("-9.4");
		this.PYL_Temp17.Items.Add("-9.5");
		this.PYL_Temp17.Items.Add("-9.6");
		this.PYL_Temp17.Items.Add("-9.7");
		this.PYL_Temp17.Items.Add("-9.8");
		this.PYL_Temp17.Items.Add("-9.9");
		this.PYL_Temp17.Items.Add("-10.0");
		this.PYL_Temp17.Items.Add("-10.1");
		this.PYL_Temp17.Items.Add("-10.2");
		this.PYL_Temp17.Items.Add("-10.3");
		this.PYL_Temp17.Items.Add("-10.4");
		this.PYL_Temp17.Items.Add("-10.5");
		this.PYL_Temp17.Items.Add("-10.6");
		this.PYL_Temp17.Items.Add("-10.7");
		this.PYL_Temp17.Items.Add("-10.8");
		this.PYL_Temp17.Items.Add("-10.9");
		this.PYL_Temp17.Items.Add("-11.0");
		this.PYL_Temp17.Items.Add("-11.1");
		this.PYL_Temp17.Items.Add("-11.2");
		this.PYL_Temp17.Items.Add("-11.3");
		this.PYL_Temp17.Items.Add("-11.4");
		this.PYL_Temp17.Items.Add("-11.5");
		this.PYL_Temp17.Items.Add("-11.6");
		this.PYL_Temp17.Items.Add("-11.7");
		this.PYL_Temp17.Items.Add("-11.8");
		this.PYL_Temp17.Items.Add("-1.9");
		this.PYL_Temp17.Items.Add("-12.0");
		this.PYL_Temp17.Items.Add("-12.1");
		this.PYL_Temp17.Items.Add("-12.2");
		this.PYL_Temp17.Items.Add("-12.3");
		this.PYL_Temp17.Items.Add("-12.4");
		this.PYL_Temp17.Items.Add("-12.5");
		this.PYL_Temp17.Items.Add("-12.6");
		this.PYL_Temp17.Items.Add("-12.7");
		this.PYL_Temp17.Items.Add("-12.8");
		this.PYL_Temp17.Items.Add("-12.9");
		this.PYL_Temp17.Items.Add("-13.0");
		this.PYL_Temp17.Items.Add("-13.1");
		this.PYL_Temp17.Items.Add("-13.2");
		this.PYL_Temp17.Items.Add("-13.3");
		this.PYL_Temp17.Items.Add("-13.4");
		this.PYL_Temp17.Items.Add("-13.5");
		this.PYL_Temp17.Items.Add("-13.6");
		this.PYL_Temp17.Items.Add("-13.7");
		this.PYL_Temp17.Items.Add("-13.8");
		this.PYL_Temp17.Items.Add("-13.9");
		this.PYL_Temp17.Items.Add("-14.0");
		this.PYL_Temp17.Items.Add("-14.1");
		this.PYL_Temp17.Items.Add("-14.2");
		this.PYL_Temp17.Items.Add("-14.3");
		this.PYL_Temp17.Items.Add("-14.4");
		this.PYL_Temp17.Items.Add("-14.5");
		this.PYL_Temp17.Items.Add("-14.6");
		this.PYL_Temp17.Items.Add("-14.7");
		this.PYL_Temp17.Items.Add("-14.8");
		this.PYL_Temp17.Items.Add("-14.9");
		this.PYL_Temp17.Items.Add("-15.0");
		this.PYL_Temp17.Items.Add("-15.1");
		this.PYL_Temp17.Items.Add("-15.2");
		this.PYL_Temp17.Items.Add("-15.3");
		this.PYL_Temp17.Items.Add("-15.4");
		this.PYL_Temp17.Items.Add("-15.5");
		this.PYL_Temp17.Items.Add("-15.6");
		this.PYL_Temp17.Items.Add("-15.7");
		this.PYL_Temp17.Items.Add("-15.8");
		this.PYL_Temp17.Items.Add("-15.9");
		this.PYL_Temp17.Items.Add("-16.0");
		this.PYL_Temp17.Items.Add("-16.1");
		this.PYL_Temp17.Items.Add("-16.2");
		this.PYL_Temp17.Items.Add("-16.3");
		this.PYL_Temp17.Items.Add("-16.4");
		this.PYL_Temp17.Items.Add("-16.5");
		this.PYL_Temp17.Items.Add("-16.6");
		this.PYL_Temp17.Items.Add("-16.7");
		this.PYL_Temp17.Items.Add("-16.8");
		this.PYL_Temp17.Items.Add("-16.9");
		this.PYL_Temp17.Items.Add("-17.0");
		this.PYL_Temp17.Items.Add("-17.1");
		this.PYL_Temp17.Items.Add("-17.2");
		this.PYL_Temp17.Items.Add("-17.3");
		this.PYL_Temp17.Items.Add("-17.4");
		this.PYL_Temp17.Items.Add("-17.5");
		this.PYL_Temp17.Items.Add("-17.6");
		this.PYL_Temp17.Items.Add("-17.7");
		this.PYL_Temp17.Items.Add("-17.8");
		this.PYL_Temp17.Items.Add("-17.9");
		this.PYL_Temp17.Items.Add("-18.0");
		this.PYL_Temp17.Items.Add("-18.1");
		this.PYL_Temp17.Items.Add("-18.2");
		this.PYL_Temp17.Items.Add("-18.3");
		this.PYL_Temp17.Items.Add("-18.4");
		this.PYL_Temp17.Items.Add("-18.5");
		this.PYL_Temp17.Items.Add("-18.6");
		this.PYL_Temp17.Items.Add("-18.7");
		this.PYL_Temp17.Items.Add("-18.8");
		this.PYL_Temp17.Items.Add("-18.9");
		this.PYL_Temp17.Items.Add("-19.0");
		this.PYL_Temp17.Items.Add("-19.1");
		this.PYL_Temp17.Items.Add("-19.2");
		this.PYL_Temp17.Items.Add("-19.3");
		this.PYL_Temp17.Items.Add("-19.4");
		this.PYL_Temp17.Items.Add("-19.5");
		this.PYL_Temp17.Items.Add("-19.6");
		this.PYL_Temp17.Items.Add("-19.7");
		this.PYL_Temp17.Items.Add("-19.8");
		this.PYL_Temp17.Items.Add("-19.9");
		this.PYL_Temp17.Items.Add("-20.0");
		this.PYL_Temp17.Location = new System.Drawing.Point(945, 498);
		this.PYL_Temp17.Name = "PYL_Temp17";
		this.PYL_Temp17.Size = new System.Drawing.Size(62, 29);
		this.PYL_Temp17.TabIndex = 196;
		this.PYL_Temp17.TextAlign = System.Windows.Forms.HorizontalAlignment.Center;
		this.PYL_Temp17.SelectedItemChanged += new System.EventHandler(PYL_Temp17_SelectedItemChanged);
		this.label113.AutoSize = true;
		this.label113.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		this.label113.Location = new System.Drawing.Point(831, 500);
		this.label113.Name = "label113";
		this.label113.Size = new System.Drawing.Size(124, 21);
		this.label113.TabIndex = 195;
		this.label113.Text = "第17路偏移量：";
		this.scan_port.Location = new System.Drawing.Point(11, 254);
		this.scan_port.Margin = new System.Windows.Forms.Padding(4);
		this.scan_port.Name = "scan_port";
		this.scan_port.Size = new System.Drawing.Size(77, 30);
		this.scan_port.TabIndex = 234;
		this.scan_port.Text = "扫描串口";
		this.scan_port.UseVisualStyleBackColor = true;
		this.scan_port.Click += new System.EventHandler(scan_port_Click);
		this.button_clear_txt.BackColor = System.Drawing.Color.Cyan;
		this.button_clear_txt.Cursor = System.Windows.Forms.Cursors.Default;
		this.button_clear_txt.Font = new System.Drawing.Font("微软雅黑", 12f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.button_clear_txt.ForeColor = System.Drawing.Color.Red;
		this.button_clear_txt.Location = new System.Drawing.Point(1086, 178);
		this.button_clear_txt.Name = "button_clear_txt";
		this.button_clear_txt.Size = new System.Drawing.Size(101, 34);
		this.button_clear_txt.TabIndex = 235;
		this.button_clear_txt.Text = "清空接收区";
		this.button_clear_txt.UseVisualStyleBackColor = false;
		this.button_clear_txt.Click += new System.EventHandler(button_clear_txt_Click);
		this.checkBox7.AutoSize = true;
		this.checkBox7.Location = new System.Drawing.Point(356, 198);
		this.checkBox7.Name = "checkBox7";
		this.checkBox7.Size = new System.Drawing.Size(57, 19);
		this.checkBox7.TabIndex = 240;
		this.checkBox7.Text = "12路";
		this.checkBox7.UseVisualStyleBackColor = true;
		this.checkBox7.CheckedChanged += new System.EventHandler(checkBox7_CheckedChanged);
		this.label10.AutoSize = true;
		this.label10.ForeColor = System.Drawing.Color.Red;
		this.label10.Location = new System.Drawing.Point(8, 6);
		this.label10.Name = "label10";
		this.label10.Size = new System.Drawing.Size(0, 15);
		this.label10.TabIndex = 241;
		this.label10.Click += new System.EventHandler(label10_Click);
		this.txtReceive.Location = new System.Drawing.Point(546, 6);
		this.txtReceive.Name = "txtReceive";
		this.txtReceive.Size = new System.Drawing.Size(641, 165);
		this.txtReceive.TabIndex = 156;
		this.txtReceive.Text = "";
		this.txtReceive.TextChanged += new System.EventHandler(txtReceive_TextChanged);
		this.label6.AutoSize = true;
		this.label6.BackColor = System.Drawing.Color.FromArgb(128, 255, 255);
		this.label6.Font = new System.Drawing.Font("宋体", 15f, System.Drawing.FontStyle.Bold, System.Drawing.GraphicsUnit.Point, 134);
		this.label6.ForeColor = System.Drawing.Color.Red;
		this.label6.Location = new System.Drawing.Point(999, 187);
		this.label6.Name = "label6";
		this.label6.Size = new System.Drawing.Size(72, 20);
		this.label6.TabIndex = 16;
		this.label6.Text = "接受区";
		this.label6.Click += new System.EventHandler(label6_Click);
		base.AutoScaleDimensions = new System.Drawing.SizeF(8f, 15f);
		base.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
		base.ClientSize = new System.Drawing.Size(1199, 826);
		base.Controls.Add(this.label10);
		base.Controls.Add(this.checkBox7);
		base.Controls.Add(this.button_clear_txt);
		base.Controls.Add(this.scan_port);
		base.Controls.Add(this.label98);
		base.Controls.Add(this.button19);
		base.Controls.Add(this.button20);
		base.Controls.Add(this.PYL_Temp24);
		base.Controls.Add(this.label99);
		base.Controls.Add(this.label100);
		base.Controls.Add(this.button21);
		base.Controls.Add(this.button22);
		base.Controls.Add(this.PYL_Temp23);
		base.Controls.Add(this.label101);
		base.Controls.Add(this.label102);
		base.Controls.Add(this.button23);
		base.Controls.Add(this.button24);
		base.Controls.Add(this.PYL_Temp22);
		base.Controls.Add(this.label103);
		base.Controls.Add(this.label104);
		base.Controls.Add(this.button25);
		base.Controls.Add(this.button26);
		base.Controls.Add(this.PYL_Temp21);
		base.Controls.Add(this.label105);
		base.Controls.Add(this.label106);
		base.Controls.Add(this.button27);
		base.Controls.Add(this.button28);
		base.Controls.Add(this.PYL_Temp20);
		base.Controls.Add(this.label107);
		base.Controls.Add(this.label108);
		base.Controls.Add(this.button29);
		base.Controls.Add(this.button30);
		base.Controls.Add(this.PYL_Temp19);
		base.Controls.Add(this.label109);
		base.Controls.Add(this.label110);
		base.Controls.Add(this.button31);
		base.Controls.Add(this.button32);
		base.Controls.Add(this.PYL_Temp18);
		base.Controls.Add(this.label111);
		base.Controls.Add(this.label112);
		base.Controls.Add(this.button33);
		base.Controls.Add(this.button34);
		base.Controls.Add(this.PYL_Temp17);
		base.Controls.Add(this.label113);
		base.Controls.Add(this.checkBox6);
		base.Controls.Add(this.panel4);
		base.Controls.Add(this.label81);
		base.Controls.Add(this.textBox21);
		base.Controls.Add(this.textBox4);
		base.Controls.Add(this.button15);
		base.Controls.Add(this.button16);
		base.Controls.Add(this.label79);
		base.Controls.Add(this.button17);
		base.Controls.Add(this.button18);
		base.Controls.Add(this.label80);
		base.Controls.Add(this.comboBox4);
		base.Controls.Add(this.button10);
		base.Controls.Add(this.button11);
		base.Controls.Add(this.label78);
		base.Controls.Add(this.comboBox3);
		base.Controls.Add(this.button7);
		base.Controls.Add(this.button9);
		base.Controls.Add(this.label76);
		base.Controls.Add(this.button13);
		base.Controls.Add(this.label75);
		base.Controls.Add(this.comboBox2);
		base.Controls.Add(this.button2);
		base.Controls.Add(this.temp_save_dat);
		base.Controls.Add(this.button6);
		base.Controls.Add(this.textBox2);
		base.Controls.Add(this.label77);
		base.Controls.Add(this.domainUpDown1);
		base.Controls.Add(this.button5);
		base.Controls.Add(this.txtReceive);
		base.Controls.Add(this.button1);
		base.Controls.Add(this.label59);
		base.Controls.Add(this.SET_PYL16);
		base.Controls.Add(this.Read_PYL16);
		base.Controls.Add(this.PYL_Temp16);
		base.Controls.Add(this.label60);
		base.Controls.Add(this.label61);
		base.Controls.Add(this.SET_PYL15);
		base.Controls.Add(this.Read_PYL15);
		base.Controls.Add(this.PYL_Temp15);
		base.Controls.Add(this.label62);
		base.Controls.Add(this.label63);
		base.Controls.Add(this.SET_PYL14);
		base.Controls.Add(this.Read_PYL14);
		base.Controls.Add(this.PYL_Temp14);
		base.Controls.Add(this.label64);
		base.Controls.Add(this.label65);
		base.Controls.Add(this.SET_PYL13);
		base.Controls.Add(this.Read_PYL13);
		base.Controls.Add(this.PYL_Temp13);
		base.Controls.Add(this.label66);
		base.Controls.Add(this.label67);
		base.Controls.Add(this.SET_PYL12);
		base.Controls.Add(this.Read_PYL12);
		base.Controls.Add(this.PYL_Temp12);
		base.Controls.Add(this.label68);
		base.Controls.Add(this.label69);
		base.Controls.Add(this.SET_PYL11);
		base.Controls.Add(this.Read_PYL11);
		base.Controls.Add(this.PYL_Temp11);
		base.Controls.Add(this.label70);
		base.Controls.Add(this.label71);
		base.Controls.Add(this.SET_PYL10);
		base.Controls.Add(this.Read_PYL10);
		base.Controls.Add(this.PYL_Temp10);
		base.Controls.Add(this.label72);
		base.Controls.Add(this.label73);
		base.Controls.Add(this.SET_PYL9);
		base.Controls.Add(this.Read_PYL9);
		base.Controls.Add(this.PYL_Temp9);
		base.Controls.Add(this.label74);
		base.Controls.Add(this.label57);
		base.Controls.Add(this.SET_PYL8);
		base.Controls.Add(this.Read_PYL8);
		base.Controls.Add(this.PYL_Temp8);
		base.Controls.Add(this.label58);
		base.Controls.Add(this.label55);
		base.Controls.Add(this.SET_PYL7);
		base.Controls.Add(this.Read_PYL7);
		base.Controls.Add(this.PYL_Temp7);
		base.Controls.Add(this.label56);
		base.Controls.Add(this.label53);
		base.Controls.Add(this.SET_PYL6);
		base.Controls.Add(this.Read_PYL6);
		base.Controls.Add(this.PYL_Temp6);
		base.Controls.Add(this.label54);
		base.Controls.Add(this.label51);
		base.Controls.Add(this.SET_PYL5);
		base.Controls.Add(this.Read_PYL5);
		base.Controls.Add(this.PYL_Temp5);
		base.Controls.Add(this.label52);
		base.Controls.Add(this.label49);
		base.Controls.Add(this.SET_PYL4);
		base.Controls.Add(this.Read_PYL4);
		base.Controls.Add(this.PYL_Temp4);
		base.Controls.Add(this.label50);
		base.Controls.Add(this.label15);
		base.Controls.Add(this.SET_PYL3);
		base.Controls.Add(this.Read_PYL3);
		base.Controls.Add(this.PYL_Temp3);
		base.Controls.Add(this.label48);
		base.Controls.Add(this.label13);
		base.Controls.Add(this.SET_PYL2);
		base.Controls.Add(this.Read_PYL2);
		base.Controls.Add(this.PYL_Temp2);
		base.Controls.Add(this.label14);
		base.Controls.Add(this.label8);
		base.Controls.Add(this.SET_PYL1);
		base.Controls.Add(this.Read_PYL1);
		base.Controls.Add(this.PYL_Temp1);
		base.Controls.Add(this.label7);
		base.Controls.Add(this.checkBox5);
		base.Controls.Add(this.checkBox4);
		base.Controls.Add(this.checkBox2);
		base.Controls.Add(this.checkBox1);
		base.Controls.Add(this.comboBox1);
		base.Controls.Add(this.cal_button);
		base.Controls.Add(this.label12);
		base.Controls.Add(this.set_addr_button);
		base.Controls.Add(this.label11);
		base.Controls.Add(this.new_addr_textBox);
		base.Controls.Add(this.label9);
		base.Controls.Add(this.textBox3);
		base.Controls.Add(this.checkBox3);
		base.Controls.Add(this.panel1);
		base.Controls.Add(this.label6);
		base.Controls.Add(this.btnOpenPort);
		this.Font = new System.Drawing.Font("宋体", 11.25f, System.Drawing.FontStyle.Regular, System.Drawing.GraphicsUnit.Point, 134);
		base.Margin = new System.Windows.Forms.Padding(4);
		base.Name = "Form1";
		this.Text = "NTC变送器软件  技术支持：18838116641    使用说明: 1、电脑插上USB转485、接好模块  2、扫描串口  3、端口号-选择CoM   4、打开串口   5、打开自动读取";
		base.Load += new System.EventHandler(Form1_Load);
		this.panel1.ResumeLayout(false);
		this.panel1.PerformLayout();
		this.panel4.ResumeLayout(false);
		this.panel4.PerformLayout();
		base.ResumeLayout(false);
		base.PerformLayout();
	}
}
