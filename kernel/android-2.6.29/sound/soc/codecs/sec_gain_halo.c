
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
	P("mode : %d, device : %d for halo", mode, device);	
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
				twl4030_modify(codec, 0x1b, (0x4<< 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x4 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				twl4030_modify(codec, 0x25, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDL_CTL [4:5]
				twl4030_modify(codec, 0x26, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDR_CTL[4:5]
				if(device == SPK_HP)
					twl4030_write(codec, 0x23, (0x2 << 2)|0x2); //HS_GAIN(L[0:1], R[2:3])
				break;
			case HP3P: 
			case HP4P: 
				//Comon
				twl4030_write(codec, 0x12, (0x0 << 6) | 0x3f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x0 << 6) | 0x3f); // ARXL2PGA (fine[0:5], Corse[6:7])
				twl4030_modify(codec, 0x1b, (0x4 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x4 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				twl4030_write(codec, 0x23, (0x2 << 2)|0x2); //HS_GAIN(L[0:1], R[2:3])
				break;	
			case BT: 
				//Comon
				printk("TWL4030 doese NOT Support BT Play");
				break;

			case GAIN_TEST:
				//common
				twl4030_write(codec, 0x12, twl4030_gain_buffer[PLAY_12H]); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, twl4030_gain_buffer[PLAY_12H]); // ARXL2PGA (fine[0:5], Corse[6:7])
				twl4030_modify(codec, 0x1b, (twl4030_gain_buffer[PLAY_1bH] << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (twl4030_gain_buffer[PLAY_1bH] << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]
				//dependency
				twl4030_modify(codec, 0x21, (twl4030_gain_buffer[PLAY_21H] << 4), EAR_CTL_GAIN_MASK); //EAR_CTL [4:5]	
				twl4030_modify(codec, 0x25, (twl4030_gain_buffer[PLAY_25H] << 4), PREDL_CTL_GAIN_MASK); //PREDL_CTL [4:5]
				twl4030_modify(codec, 0x26, (twl4030_gain_buffer[PLAY_25H] << 4), PREDL_CTL_GAIN_MASK); //PREDR_CTL[4:5]
				twl4030_write(codec, 0x23, twl4030_gain_buffer[PLAY_23H]); //HS_GAIN(L[0:1], R[2:3])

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
				//twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x48, 0x2d); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0A, 0x0b); //AVTXL1PGA [0:7]
				twl4030_write(codec, 0x0B, 0x0b); //AVTXR1PGA [0:7]
				break;
			case SUB_MIC: 
				twl4030_write(codec, 0x48, 0x24); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0A, 0x0a); //AVTXL1PGA [0:7]
				twl4030_write(codec, 0x0B, 0x0a); //AVTXR1PGA [0:7]
				break;
			case HP_MIC: 
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0A, 0x08); //AVTXL1PGA [0:7]
				twl4030_write(codec, 0x0B, 0x08); //AVTXR1PGA [0:7]
				break;
			case BT_MIC: 
				printk("TWL4030 doese NOT support BT Mic Recording");
				break;
			case GAIN_TEST:
				twl4030_write(codec, 0x48, twl4030_gain_buffer[REC_48H]); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, twl4030_gain_buffer[REC_0CH]); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, twl4030_gain_buffer[REC_0CH]); //AVTXR2PGA [0:7]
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
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2f); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x2); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x08); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0x08); //AVTXR2PGA [0:7]

				//RX Common
				twl4030_write(codec, 0x14, 0x20); //VRXPGA [0:7]
				twl4030_write(codec, 0x16, 0x19); //VRX2ARXPGA [0:7]
				twl4030_modify(codec, 0x1b, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//rx depend output
				twl4030_modify(codec, 0x21, (0x1 << 4), EAR_CTL_GAIN_MASK); //EAR_CTL [4:5]					
				break;
			case SPK: 
				//play when voice
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x1f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x1f); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x08); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0x08); //AVTXR2PGA [0:7]

				//RX Common
				twl4030_write(codec, 0x14, 0x23); //VRXPGA [0:7]
				twl4030_write(codec, 0x16, 0x17); //VRX2ARXPGA [0:7]
				twl4030_modify(codec, 0x1b, (0x6 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x6 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_modify(codec, 0x25, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDL_CTL [4:5]
				twl4030_modify(codec, 0x26, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDR_CTL[4:5]
				break;
			case HP3P: 
				//play when voice
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2f); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x08); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0x08); //AVTXR2PGA [0:7]		

				//RX Common
				twl4030_write(codec, 0x14, 0x2b); //VRXPGA [0:7]
				twl4030_write(codec, 0x16, 0x17); //VRX2ARXPGA [0:7]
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
				twl4030_write(codec, 0x48, (0x0 << 3) | 0x1); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x08); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0x08); //AVTXR2PGA [0:7]		

				//RX Common
				twl4030_write(codec, 0x14, 0x2b); //VRXPGA [0:7]
				twl4030_write(codec, 0x16, 0x17); //VRX2ARXPGA [0:7]
				twl4030_modify(codec, 0x1b, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_write(codec, 0x23, (0x1 << 2)|0x1); //HS_GAIN(L[0:1], R[2:3])
				break;
			case BT: 
				twl4030_write(codec, 0x1F, (0x5 << 4)| 0xb); //BTPGA(RX[0:3], Tx[4:7])
				break;
			case GAIN_TEST:
				//play when voice
				twl4030_write(codec, 0x12, twl4030_gain_buffer[VC_12H]); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, twl4030_gain_buffer[VC_12H]); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				twl4030_write(codec,  0x48, twl4030_gain_buffer[VC_48H]); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec,  0x0c, twl4030_gain_buffer[VC_0CH]); //AVTXL2PGA [0:7]
				twl4030_write(codec,  0x0d, twl4030_gain_buffer[VC_0CH]); //AVTXR2PGA [0:7]

				//RX Common
				twl4030_write(codec,  0x14, twl4030_gain_buffer[VC_14H]); //VRXPGA [0:7]
				twl4030_write(codec,  0x16, twl4030_gain_buffer[VC_16H]); //VRX2ARXPGA [0:7]
				twl4030_modify(codec, 0x1b,  twl4030_gain_buffer[VC_1BH], ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C,  twl4030_gain_buffer[VC_1BH], ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//rx depend output
				twl4030_modify(codec, 0x21,  twl4030_gain_buffer[VC_21H], EAR_CTL_GAIN_MASK); //EAR_CTL [4:5]	
				twl4030_modify(codec, 0x25,  twl4030_gain_buffer[VC_25H], PREDL_CTL_GAIN_MASK); //PREDL_CTL [4:5]
				twl4030_modify(codec, 0x26,  twl4030_gain_buffer[VC_25H], PREDL_CTL_GAIN_MASK); //PREDR_CTL[4:5]
				twl4030_write(codec, 0x23, twl4030_gain_buffer[VC_23H]); //HS_GAIN(L[0:1], R[2:3])
				twl4030_write(codec, 0x1F, twl4030_gain_buffer[VT_1FH]); //BTPGA(RX[0:3], Tx[4:7])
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
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2f); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x2); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x08); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0x08); //AVTXR2PGA [0:7]

				//RX Common
				twl4030_write(codec, 0x14, 0x20); //VRXPGA [0:7]
				twl4030_write(codec, 0x16, 0x19); //VRX2ARXPGA [0:7]
				twl4030_modify(codec, 0x1b, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//rx depend output
				twl4030_modify(codec, 0x21, (0x1 << 4), EAR_CTL_GAIN_MASK); //EAR_CTL [4:5]					
				break;
			case SPK: 
				//play when voice
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x1f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x1f); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x08); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0x08); //AVTXR2PGA [0:7]

				//RX Common
				twl4030_write(codec, 0x14, 0x23); //VRXPGA [0:7]
				twl4030_write(codec, 0x16, 0x17); //VRX2ARXPGA [0:7]
				twl4030_modify(codec, 0x1b, (0x6 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x6 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_modify(codec, 0x25, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDL_CTL [4:5]
				twl4030_modify(codec, 0x26, (0x2 << 4), PREDL_CTL_GAIN_MASK); //PREDR_CTL[4:5]
				break;
			case HP3P: 
				//play when voice
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2f); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x08); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0x08); //AVTXR2PGA [0:7]		

				//RX Common
				twl4030_write(codec, 0x14, 0x2b); //VRXPGA [0:7]
				twl4030_write(codec, 0x16, 0x17); //VRX2ARXPGA [0:7]
				twl4030_modify(codec, 0x1b, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_write(codec, 0x23, (0x1 << 2)|0x1); //HS_GAIN(L[0:1], R[2:3])
				break;
			case HP4P: 
				//play when voice
				twl4030_write(codec, 0x12, (0x0 << 6) | 0x0); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x0 << 6) | 0x0); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				twl4030_write(codec, 0x48, (0x0 << 3) | 0x1); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x08); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0x08); //AVTXR2PGA [0:7]		

				//RX Common
				twl4030_write(codec, 0x14, 0x2b); //VRXPGA [0:7]
				twl4030_write(codec, 0x16, 0x17); //VRX2ARXPGA [0:7]
				twl4030_modify(codec, 0x1b, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x3 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_write(codec, 0x23, (0x1 << 2)|0x1); //HS_GAIN(L[0:1], R[2:3])
				break;
			case BT: 
				twl4030_write(codec, 0x1F, (0x5 << 4)| 0xb); //BTPGA(RX[0:3], Tx[4:7])
				break;
			case GAIN_TEST:
				//play when voice
				twl4030_write(codec, 0x12, twl4030_gain_buffer[VC_12H]); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, twl4030_gain_buffer[VC_12H]); // ARXL2PGA (fine[0:5], Corse[6:7])
				
				//TX Common
				twl4030_write(codec,  0x48, twl4030_gain_buffer[VC_48H]); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec,  0x0c, twl4030_gain_buffer[VC_0CH]); //AVTXL2PGA [0:7]
				twl4030_write(codec,  0x0d, twl4030_gain_buffer[VC_0CH]); //AVTXR2PGA [0:7]

				//RX Common
				twl4030_write(codec,  0x14, twl4030_gain_buffer[VC_14H]); //VRXPGA [0:7]
				twl4030_write(codec,  0x16, twl4030_gain_buffer[VC_16H]); //VRX2ARXPGA [0:7]
				twl4030_modify(codec, 0x1b,  twl4030_gain_buffer[VC_1BH], ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C,  twl4030_gain_buffer[VC_1BH], ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//rx depend output
				twl4030_modify(codec, 0x21,  twl4030_gain_buffer[VC_21H], EAR_CTL_GAIN_MASK); //EAR_CTL [4:5]	
				twl4030_modify(codec, 0x25,  twl4030_gain_buffer[VC_25H], PREDL_CTL_GAIN_MASK); //PREDL_CTL [4:5]
				twl4030_modify(codec, 0x26,  twl4030_gain_buffer[VC_25H], PREDL_CTL_GAIN_MASK); //PREDR_CTL[4:5]
				twl4030_write(codec, 0x23, twl4030_gain_buffer[VC_23H]); //HS_GAIN(L[0:1], R[2:3])
				twl4030_write(codec, 0x1F, twl4030_gain_buffer[VT_1FH]); //BTPGA(RX[0:3], Tx[4:7])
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
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x08); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0x08); //AVTXR2PGA [0:7]

				//RX Common
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2F); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2F); // ARXL2PGA (fine[0:5], Corse[6:7])
				twl4030_modify(codec, 0x1b, (0x7 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x7 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_write(codec, 0x23, (0x1 << 2)|0x1); //HS_GAIN(L[0:1], R[2:3])
			case HP4P: 
				//TX Common
				twl4030_write(codec, 0x48, (0x0 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])
				twl4030_write(codec, 0x0C, 0x08); //AVTXL2PGA [0:7]
				twl4030_write(codec, 0x0D, 0x08); //AVTXR2PGA [0:7]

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
	else if (mode == FM_RADIO)
	{
		switch(device)
		{
			case OFF:
				break;
			case SPK: 
				//play
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2f); // ARXL2PGA (fine[0:5], Corse[6:7])

				//tx common
				twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])				

				//RX common
				twl4030_modify(codec, 0x1b, (0x9 << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0x9 << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]

				//RX depend output
				twl4030_modify(codec, 0x25, (0x3 << 4), PREDL_CTL_GAIN_MASK); //PREDL_CTL [4:5]
				twl4030_modify(codec, 0x26, (0x3 << 4), PREDL_CTL_GAIN_MASK); //PREDR_CTL[4:5]
				break;
			case HP3P: 
			case HP4P: 
				//play
				twl4030_write(codec, 0x12, (0x1 << 6) | 0x2f); // ARXR2PGA (fine[0:5], Corse[6:7])
				twl4030_write(codec, 0x13, (0x1 << 6) | 0x2f); // ARXL2PGA (fine[0:5], Corse[6:7])

				//tx common
				//twl4030_write(codec, 0x48, (0x4 << 3) | 0x4); // ANAMIC_GAIN (L[0:2], R[3:5])				
				twl4030_write(codec, 0x48, 0x12); // ANAMIC_GAIN (L[0:2], R[3:5])				

				//RX common
				twl4030_modify(codec, 0x1b, (0xd << 3), ARX_APGA_GAIN_MASK); //ARXL2_APGA_CTL [3:7]
				twl4030_modify(codec, 0x1C, (0xd << 3), ARX_APGA_GAIN_MASK); //ARXR2_APGA_CTL [3:7]
				
				//RX depend output
				//twl4030_write(codec, 0x23, (0x1 << 2)|0x1); //HS_GAIN(L[0:1], R[2:3])
				twl4030_write(codec, 0x23, 0x5); //HS_GAIN(L[0:1], R[2:3])
				break;
			case GAIN_TEST:
				break;
			default:
				break;
		}		
	}
	

}
