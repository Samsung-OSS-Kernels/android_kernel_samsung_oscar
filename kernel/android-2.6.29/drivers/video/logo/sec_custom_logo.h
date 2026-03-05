/**
 * Project Name : Samsung Android
 *
 * Copyright 2010 by Samsung Electronics, Inc.
 * All rights reserverd.
 *
 * Project Description :
 */

/**
 * File Name : sec_custom_logo.h
 *
 * File Description :
 *
 * Author : Joo, Young Jin (#4349, youngjin79.joo@samsung.com)
 * Dept : GA Group (Open OS S/W)
 * Created Date : 15/Jan./2010
 * Version : Baby-Raccoon
 */

#ifndef __SEC_CUSTOM_LOGO_H__
#define __SEC_CUSTOM_LOGO_H__

#ifdef  CONFIG_SEC_CUSTOM_LOGO
/* TODO: add samsung specific bootup-logo in here */
#ifdef  CONFIG_SEC_LOGO_OPHONE_REV00_800X480
extern const struct linux_logo logo_ophone_rev00_800x480_clut224;
#define SEC_CUSTOM_LOGO logo_ophone_rev00_800x480_clut224
#endif  /* CONFIG_SEC_LOGO_OPHONE_REV00_800X480 */

#endif  /* CONFIG_SEC_CUSTOM_LOGO */

#endif  /* __SEC_CUSTOM_LOGO_H__ */

