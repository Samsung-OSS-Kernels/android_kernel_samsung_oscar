
#include <sound/soc.h>

#include "./twl4030.h"
#include "./sec_gain.h"

#define SEC_AUDIO_DEBUG 1

#if SEC_AUDIO_DEBUG
#define P(format,...)\
		printk("audio:%s() " format "\n", __func__, ## __VA_ARGS__);
#else
#define P(format,...)
#endif



void set_codec_gain(struct snd_soc_codec *codec, int mode, int device)
{
	P("mode : %d, device : %d for oscar", mode, device);	
	if(mode == PLAY_BACK)
	{
		switch(device)
		{
			case OFF:
				break;
			case RCV: 
				//Comon
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2F); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2F); // ARXL2PGA (fine[0:5], Corse[6:7])
				twl4030_modify(codec, 0x1b, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				twl4030_modify(codec, 0x21, (0x2 << 4), EAR_CTL_GAIN_MASK); //EAR_CTL [4:5]		
				break;
			case SPK: 
			case SPK_HP: 
				//Comon
				twl4030_write(codec, 0x12, (0x0 << 6) | 0x3f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x0 << 6) | 0x3f); // ARXL2PGA (fine[0:5], Corse[6:7])
				twl4030_modify(codec, 0x1b, (0x5 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x5 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				twl4030_modify(codec, 0x25, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDL_CTL [4:5]
				twl4030_modify(codec, 0x26, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDR_CTL[4:5]
				if(device == SPK_HP)
					twl4030_write(codec, 0x23, (0x3 << 2)|0x3); //HS_GAIN(L[0:1], R[2:3])
				break;
			case HP3P: 
			case HP4P: 
				//Comon
				twl4030_write(codec, 0x12, (0x0 << 6) | 0x3f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x0 << 6) | 0x3f); // ARXL2PGA (fine[0:5], Corse[6:7])
				twl4030_modify(codec, 0x1b, (0x7 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x7 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				twl4030_write(codec, 0x23, (0x1 << 2)|0x1); //HS_GAIN(L[0:1], R[2:3])
				break;	
			case BT: 
				//Comon
				printk("TWL4030 doese NOT Support BT Play");
				break;
			default:
				break;
		}
	}
	else if (mode == VOICE_MEMO)
	{
		switch(device)
		{
			case OFF:
				break;
			case MAIN_MIC: 
				if(twl4030_is_rec_8k_enable())
				{
					printk("set voicememo 8k gain\n");
					twl4030_write(codec, 0x48, 0x12); // ANAMIC_GAIN (L[0:2], R[3:5])
					twl4030_write(codec, 0x0A, 0x1d); //AVTXL1PGA [0:7]
					twl4030_write(codec, 0x0B, 0x1d); //AVTXR1PGA [0:7]
				}
				else
				{
					printk("set voicememo 16k gain\n");
					twl4030_write(codec, 0x48, 0x1b); // ANAMIC_GAIN (L[0:2], R[3:5])
					twl4030_write(codec, 0x0A, 0x1b); //AVTXL1PGA [0:7]
					twl4030_write(codec, 0x0B, 0x1b); //AVTXR1PGA [0:7]
				}
				break;
			case SUB_MIC: 
				if(twl4030_is_rec_8k_enable())
				{
					printk("set voicememo 8k gain\n");
					twl4030_write(codec, 0x48, 0x12); // ANAMIC_GAIN (L[0:2], R[3:5])
					twl4030_write(codec, 0x0A, 0x1d); //AVTXL1PGA [0:7]
					twl4030_write(codec, 0x0B, 0x1d); //AVTXR1PGA [0:7]
				}
				else
				{
					printk("set voicememo 16k gain\n");
					twl4030_write(codec, 0x48, 0x1b); // ANAMIC_GAIN (L[0:2], R[3:5])
					twl4030_write(codec, 0x0A, 0x1b); //AVTXL1PGA [0:7]
					twl4030_write(codec, 0x0B, 0x1b); //AVTXR1PGA [0:7]
				}
				break;
			case HP_MIC: 
				if(twl4030_is_rec_8k_enable())
				{
					printk("set voicememo 8k gain\n");
					twl4030_write(codec, 0x48, 0x12); // ANAMIC_GAIN (L[0:2], R[3:5])
					twl4030_write(codec, 0x0A, 0x1b); //AVTXL1PGA [0:7]
					twl4030_write(codec, 0x0B, 0x1b); //AVTXR1PGA [0:7]
				}
				else
				{
					printk("set voicememo 16k gain\n");
					twl4030_write(codec, 0x48, 0x1b); // ANAMIC_GAIN (L[0:2], R[3:5])
					twl4030_write(codec, 0x0A, 0x1b); //AVTXL1PGA [0:7]
					twl4030_write(codec, 0x0B, 0x1b); //AVTXR1PGA [0:7]
				}
				break;
			case BT_MIC: 
				printk("TWL4030 doese NOT support BT Mic Recording");
				break;
			default:
				break;
		}
	}
	else if (mode == VOICE_CALL)
	{
		switch(device)
		{
			case OFF:
				break;
			case RCV: 
				//play when voice
				twl4030_write(codec, 0x12, (0x2 << 6) | 0x39); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x2 << 6) | 0x39); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				//twl4030_write(codec, 0x48, (0x3 << 3) | 0x3); // ANAMIC_GAIN (L[0:2], R[3:5]) 18dB
				twl4030_write(codec, 0x48, 0x09); // ANAMIC_GAIN (L[0:2], R[3:5]) 6db
				twl4030_write(codec, 0x0C, 0x0e); //AVTXL2PGA [0:7] 12dB
				twl4030_write(codec, 0x0D, 0x0e); //AVTXR2PGA [0:7] 12dB

				//RX Common
				twl4030_write(codec, 0x14, 0x28); //VRXPGA [0:7] 1dB
				twl4030_write(codec, 0x16, 0x19); //VRX2ARXPGA [0:7]  0dB
				twl4030_modify(codec, 0x1b, (0x4 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7] 4dB
				twl4030_modify(codec, 0x1C, (0x4 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7] 4dB

				//rx depend output
				twl4030_modify(codec, 0x21, (0x2 << 4), EAR_CTL_GAIN_MASK); //EAR_CTL [4:5] 6dB					
				break;
			case SPK: 
				//play when voice
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2f); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x03); //AVTXL2PGA [0:7] 3db
				twl4030_write(codec, 0x0D, 0x03); //AVTXR2PGA [0:7] 3db

				//RX Common
				twl4030_write(codec, 0x14, 0x28); //VRXPGA [0:7] 
				twl4030_write(codec, 0x16, 0x19); //VRX2ARXPGA [0:7]
				twl4030_modify(codec, 0x1b, (0x4 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x4 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_modify(codec, 0x25, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDL_CTL [4:5]
				twl4030_modify(codec, 0x26, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDR_CTL[4:5]
				break;
			case HP3P: 
				//play when voice
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2f); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common must be match with rev tx gain
				twl4030_write(codec, 0x48, 0x02); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0xF); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0xF); //AVTXR2PGA [0:7]								

				//RX Common must be match with hp4p rx gain
				twl4030_write(codec, 0x14, 0x26); //VRXPGA [0:7]
				twl4030_write(codec, 0x16, 0x14); //VRX2ARXPGA [0:7] -5db
				twl4030_modify(codec, 0x1b, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_write(codec, 0x23, (0x1 << 2)|0x1); //HS_GAIN(L[0:1], R[2:3])
				break;
			case HP4P: 
				//play when voice
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2f); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				//twl4030_write(codec, 0x48, (0x0 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x48, 0x02); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0xF); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0xF); //AVTXR2PGA [0:7]				

				//RX Common
				twl4030_write(codec, 0x14, 0x26); //VRXPGA [0:7]
				twl4030_write(codec, 0x16, 0x14); //VRX2ARXPGA [0:7] -5db
				twl4030_modify(codec, 0x1b, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_write(codec, 0x23, (0x1 << 2)|0x1); //HS_GAIN(L[0:1], R[2:3])
				break;
			case BT: 
				twl4030_write(codec, 0x1F, (0x5 << 4)| 0x8); //BTPGA(RX[0:3], Tx[4:7])
				break;
			default:
				break;
		}		
	}
	else if (mode == VT_CALL)
	{
		switch(device)
		{
			case OFF:
				break;
			case RCV: 
				//play when voice
				twl4030_write(codec, 0x12, (0x2 << 6) | 0x39); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x2 << 6) | 0x39); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				//twl4030_write(codec, 0x48, (0x3 << 3) | 0x3); // ANAMIC_GAIN (L[0:2], R[3:5]) 18dB
				twl4030_write(codec, 0x48, 0x09); // ANAMIC_GAIN (L[0:2], R[3:5]) 6db
				twl4030_write(codec, 0x0C, 0x0e); //AVTXL2PGA [0:7] 12dB
				twl4030_write(codec, 0x0D, 0x0e); //AVTXR2PGA [0:7] 12dB

				//RX Common
				twl4030_write(codec, 0x14, 0x28); //VRXPGA [0:7] 1dB
				twl4030_write(codec, 0x16, 0x19); //VRX2ARXPGA [0:7]  0dB
				twl4030_modify(codec, 0x1b, (0x4 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7] 4dB
				twl4030_modify(codec, 0x1C, (0x4 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7] 4dB

				//rx depend output
				twl4030_modify(codec, 0x21, (0x2 << 4), EAR_CTL_GAIN_MASK); //EAR_CTL [4:5] 6dB					
				break;
			case SPK: 
				//play when voice
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2f); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x03); //AVTXL2PGA [0:7] 3db
				twl4030_write(codec, 0x0D, 0x03); //AVTXR2PGA [0:7] 3db

				//RX Common
				twl4030_write(codec, 0x14, 0x28); //VRXPGA [0:7] 
				twl4030_write(codec, 0x16, 0x19); //VRX2ARXPGA [0:7]
				twl4030_modify(codec, 0x1b, (0x4 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x4 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_modify(codec, 0x25, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDL_CTL [4:5]
				twl4030_modify(codec, 0x26, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDR_CTL[4:5]
				break;
			case HP3P: 
				//play when voice
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2f); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common must be match with rev tx gain
				twl4030_write(codec, 0x48, 0x02); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0xF); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0xF); //AVTXR2PGA [0:7]					

				//RX Common must be match with hp4p rx gain
				twl4030_write(codec, 0x14, 0x26); //VRXPGA [0:7]
				twl4030_write(codec, 0x16, 0x14); //VRX2ARXPGA [0:7] -5db
				twl4030_modify(codec, 0x1b, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_write(codec, 0x23, (0x1 << 2)|0x1); //HS_GAIN(L[0:1], R[2:3])
				break;
			case HP4P: 
				//play when voice
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2f); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				twl4030_write(codec, 0x48, 0x02); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0xF); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0xF); //AVTXR2PGA [0:7]	

				//RX Common
				twl4030_write(codec, 0x14, 0x26); //VRXPGA [0:7]
				twl4030_write(codec, 0x16, 0x14); //VRX2ARXPGA [0:7] -5db
				twl4030_modify(codec, 0x1b, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_write(codec, 0x23, (0x1 << 2)|0x1); //HS_GAIN(L[0:1], R[2:3])
				break;
			case BT: 
				twl4030_write(codec, 0x1F, (0x5 << 4)| 0x8); //BTPGA(RX[0:3], Tx[4:7])
				break;
			default:
				break;
		}		
	}
	else if (mode == VOIP_CALL)
	{
		switch(device)
		{
			case OFF:
				break;
			case RCV: 
				//TX Common
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x08); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0x08); //AVTXR2PGA [0:7]

				//RX Common
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2F); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2F); // ARXL2PGA (fine[0:5], Corse[6:7])
				twl4030_modify(codec, 0x1b, (0xd << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0xd << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend
				twl4030_modify(codec, 0x21, (0x3 << 4), EAR_CTL_GAIN_MASK); //EAR_CTL [4:5]				
				break;
			case SPK: 
				//TX Common
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x08); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0x08); //AVTXR2PGA [0:7]

				//RX Common
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2F); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2F); // ARXL2PGA (fine[0:5], Corse[6:7])
				twl4030_modify(codec, 0x1b, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_modify(codec, 0x25, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDL_CTL [4:5]
				twl4030_modify(codec, 0x26, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDR_CTL[4:5]
				break;
			case HP3P: 
				//TX Common
				twl4030_write(codec, 0x48, 0x02); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0xD); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0xD); //AVTXR2PGA [0:7]	

				//RX Common
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2F); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2F); // ARXL2PGA (fine[0:5], Corse[6:7])
				twl4030_modify(codec, 0x1b, (0x7 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x7 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_write(codec, 0x23, (0x1 << 2)|0x1); //HS_GAIN(L[0:1], R[2:3])
			case HP4P: 
				//TX Common
				twl4030_write(codec, 0x48, 0x02); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0xD); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0xD); //AVTXR2PGA [0:7]	

				//RX Common
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2F); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2F); // ARXL2PGA (fine[0:5], Corse[6:7])
				twl4030_modify(codec, 0x1b, (0x7 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x7 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_write(codec, 0x23, (0x1 << 2)|0x1); //HS_GAIN(L[0:1], R[2:3])
				break;
			case BT: 
				twl4030_write(codec, 0x1F, (0x1 << 4)| 0x5); //BTPGA(RX[0:3], Tx[4:7]
				break;
			case GAIN_TEST:
				break;
			default:
				break;
		}		
	}

	

}
