#ifndef _SEC_GAIN_H
#define _SEC_GAIN_H

#define ARX_APGA_GAIN_MASK 0xf8 //0x19, 0x1a, 0x1b, 0x1c
#define EAR_CTL_GAIN_MASK 0x30 //0x21
#define PREDL_CTL_GAIN_MASK 0x30 //0x25, 0x26

#define PLAY_12H 	0
#define PLAY_1bH 	1
#define PLAY_21H 	2
#define PLAY_25H 	3
#define PLAY_23H 	4
#define REC_48H	 	5
#define REC_0CH	 	6
#define VC_12H		7
#define VC_48H		8
#define VC_0CH		9
#define VC_14H		10
#define VC_16H		11
#define VC_1BH		12
#define VC_21H		13
#define VC_25H		14
#define VC_23H		15
#define VC_1FH		16
#define VT_48H		17
#define VT_0CH		18
#define VT_12H		19
#define VT_1BH		20
#define VT_21H		21
#define VT_25H		22
#define VT_23H		23
#define VT_1FH		24
#define FM_12H		25
#define FM_48H		26
#define FM_1BH		27
#define FM_1CH		28
#define FM_25H		29
#define FM_23H		30

static u8 twl4030_gain_buffer[FM_23H + 1]; 

void set_codec_gain(struct snd_soc_codec *codec, int mode, int device);

#endif // _SEC_GAIN_H