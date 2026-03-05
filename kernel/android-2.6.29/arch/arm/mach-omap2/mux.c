/*
 * linux/arch/arm/mach-omap2/mux.c
 *
 * OMAP2 and OMAP3 pin multiplexing configurations
 *
 * Copyright (C) 2004 - 2008 Texas Instruments Inc.
 * Copyright (C) 2003 - 2008 Nokia Corporation
 *
 * Written by Tony Lindgren
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 *
 */
#include <linux/module.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/spinlock.h>
#include <linux/interrupt.h>
#include <asm/system.h>

#include <mach/control.h>
#include <mach/mux.h>
#include <mach/gpio.h>

#include <linux/autoconf.h>


int omap_padconf_init( void );
int omap_gpio_out_init( void );

#ifdef CONFIG_OMAP_MUX

#include "mux_24xx.c"

#if TI_DEFAULT_MUX_CONFIG
#include "mux_ti_default.c"
#else
#if defined( CONFIG_MACH_OMAP_ZOOM2 )
#include "mux_zoom2.c"
#elif ( defined( CONFIG_MACH_ARCHER ) && ( CONFIG_ARCHER_HW_REV == 0 ) )
#include "mux_archer_rev_00.c"
#elif ( defined( CONFIG_MACH_ARCHER ) && ( CONFIG_ARCHER_HW_REV == 5 ) )
#include "mux_archer_rev_n05.c"
#elif ( defined( CONFIG_MACH_ARCHER ) && ( CONFIG_ARCHER_HW_REV == 10 ) )
#include "mux_archer_rev_r00.c"
#elif ( defined( CONFIG_MACH_ARCHER ) && ( CONFIG_ARCHER_HW_REV == 11 ) )
#include "mux_archer_rev_r01.c"
#elif ( defined( CONFIG_MACH_ARCHER ) && ( CONFIG_ARCHER_HW_REV == 12 ) )
#include "mux_archer_rev_r02.c"
#elif ( defined( CONFIG_MACH_ARCHER ) && ( CONFIG_ARCHER_HW_REV == 13 ) )
#include "mux_archer_rev_r03.c"
#elif ( defined( CONFIG_MACH_ARCHER ) && ( CONFIG_ARCHER_HW_REV == 20 ) )
#include "mux_archer_rev_r03.c"
#elif ( defined( CONFIG_MACH_OSCAR ) && ( CONFIG_OSCAR_HW_REV == 10 ) )
#include "mux_oscar_rev_e01.c"
#elif ( defined( CONFIG_MACH_OSCAR ) && ( CONFIG_OSCAR_HW_REV == 11 ) )
#include "mux_oscar_rev_e01.c"
#elif ( defined( CONFIG_MACH_OSCAR ) && ( CONFIG_OSCAR_HW_REV == 12 ) )
#include "mux_oscar_rev_e02.c"
#elif ( defined( CONFIG_MACH_OSCAR ) && ( CONFIG_OSCAR_HW_REV == 20 ) ) // rev0.0
#include "mux_oscar_rev_r00.c"
#elif ( defined( CONFIG_MACH_OSCAR ) && ( CONFIG_OSCAR_HW_REV == 25 ) )
#include "mux_oscar_rev_r00.c"
#elif ( defined( CONFIG_MACH_OSCAR ) && ( CONFIG_OSCAR_HW_REV == 40 ) ) // rev0.2
#include "mux_oscar_rev_r02.c"
#elif ( defined( CONFIG_MACH_OSCAR ) && ( CONFIG_OSCAR_HW_REV == 60 ) ) // rev0.4
#include "mux_oscar_rev_r04.c"
#elif ( defined( CONFIG_MACH_OSCAR ) && ( CONFIG_OSCAR_HW_REV == 70 ) ) // rev0.5
#include "mux_oscar_rev_r05.c"
#elif ( defined( CONFIG_MACH_TICKERTAPE ) && ( CONFIG_TICKERTAPE_HW_REV == 0 ) )
#include "mux_tickertape_rev_00.c"
#elif ( defined( CONFIG_MACH_TICKERTAPE ) && ( CONFIG_TICKERTAPE_HW_REV == 5 ) )
#include "mux_garnett_rev_00.c"
#elif ( defined( CONFIG_MACH_TICKERTAPE ) && ( CONFIG_TICKERTAPE_HW_REV == 10 ) )
#include "mux_garnett_rev_10.c"
#elif ( defined( CONFIG_MACH_HALO ) && ( CONFIG_HALO_HW_REV == 0 ) )
#include "mux_halo_rev_00.c"
#elif ( defined( CONFIG_MACH_HALO ) && ( CONFIG_HALO_HW_REV == 1 ) )
#include "mux_halo_rev_01.c"
#elif ( defined( CONFIG_MACH_HALO ) && ( CONFIG_HALO_HW_REV == 2 ) )
#include "mux_halo_rev_02.c"
#elif ( defined( CONFIG_MACH_HALO ) && ( CONFIG_HALO_HW_REV == 3 ) )
#include "mux_halo_rev_03.c"
#elif ( defined( CONFIG_MACH_HALO ) && ( CONFIG_HALO_HW_REV == 4 ) )
#include "mux_halo_rev_04.c"
#elif ( defined( CONFIG_MACH_HALO ) && ( CONFIG_HALO_HW_REV == 5 ) )
#include "mux_halo_rev_05.c"
#else
#include "mux_zeus.c"
#endif
#endif

static struct omap_mux_cfg arch_mux_cfg;

#if defined(CONFIG_OMAP_MUX_DEBUG) || defined(CONFIG_OMAP_MUX_WARNINGS)
static void __init_or_module omap2_cfg_debug(const struct pin_config *cfg, u16 reg)
{
	u16 orig;
	u8 warn = 0, debug = 0;

	if (cpu_is_omap24xx())
		orig = omap_ctrl_readb(cfg->mux_reg);
	else
		orig = omap_ctrl_readw(cfg->mux_reg);

#ifdef	CONFIG_OMAP_MUX_DEBUG
	debug = cfg->debug;
#endif
	warn = (orig != reg);
	if (debug || warn)
		printk(KERN_WARNING
			"MUX: setup %s (0x%p): 0x%04x -> 0x%04x\n",
			cfg->name, omap_ctrl_base_get() + cfg->mux_reg,
			orig, reg);
}
#else
#define omap2_cfg_debug(x, y)	do {} while (0)
#endif

#ifdef CONFIG_ARCH_OMAP24XX
static int __init_or_module omap24xx_cfg_reg(const struct pin_config *cfg)
{
	static DEFINE_SPINLOCK(mux_spin_lock);
	unsigned long flags;
	u8 reg = 0;

	spin_lock_irqsave(&mux_spin_lock, flags);
	reg |= cfg->mask & 0x7;
	if (cfg->pull_val)
		reg |= OMAP2_PULL_ENA;
	if (cfg->pu_pd_val)
		reg |= OMAP2_PULL_UP;
	omap2_cfg_debug(cfg, reg);
	omap_ctrl_writeb(reg, cfg->mux_reg);
	spin_unlock_irqrestore(&mux_spin_lock, flags);

	return 0;
}
#else
#define omap24xx_cfg_reg	NULL
#endif

#ifdef CONFIG_ARCH_OMAP34XX
static int __init_or_module omap34xx_cfg_reg(const struct pin_config *cfg)
{
	static DEFINE_SPINLOCK(mux_spin_lock);
	unsigned long flags;
	u16 reg = 0;

	spin_lock_irqsave(&mux_spin_lock, flags);
	reg |= cfg->mux_val;
	omap2_cfg_debug(cfg, reg);
	omap_ctrl_writew(reg, cfg->mux_reg);
	spin_unlock_irqrestore(&mux_spin_lock, flags);

	return 0;
}
#else
#define omap34xx_cfg_reg	NULL
#endif

int __init omap2_mux_register(struct omap_mux_cfg *mux_cfg)
{
	if (cpu_is_omap24xx()) {
		mux_cfg->cfg_reg	= omap24xx_cfg_reg;
	} else if (cpu_is_omap34xx()) {
		mux_cfg->cfg_reg	= omap34xx_cfg_reg;
	}

	return omap_mux_register(mux_cfg);
}

int __init omap2_mux_init(void)
{
	if (cpu_is_omap24xx()) {
		arch_mux_cfg.pins	= omap24xx_pins;
		arch_mux_cfg.size	= OMAP24XX_PINS_SZ;
		arch_mux_cfg.cfg_reg	= omap24xx_cfg_reg;
	} else if (cpu_is_omap34xx()) {
		arch_mux_cfg.pins	= omap34xx_pins;
		arch_mux_cfg.size	= OMAP34XX_PINS_SZ;
		arch_mux_cfg.cfg_reg	= omap34xx_cfg_reg;
	}

	arch_mux_cfg.legacy = 1;

	return omap_mux_register(&arch_mux_cfg);
}

int omap_padconf_init( void )
{
	int ret = 0;
	int i;

	for( i = 0 ; i  < OMAP34XX_PINS_SZ ; i++ ) 
    {
		ret = omap_cfg_reg( i );
		if( ret ){
			printk(" omap pad conf. fail : %d, %d\n", ret, i );
		}
	}

	return ret;
}

int omap_gpio_out_init( void )
{
	int ret = 0;
	int i;

	for( i = 0 ; i < ARRAY_SIZE( output_gpio ) ; i++ ) 
	{
		omap_set_gpio_dataout( output_gpio[i][0], output_gpio[i][1] );
		omap_set_gpio_direction( output_gpio[i][0], 0 );
	}

	return ret;
}

int set_wakeup_gpio( void )
{
	int ret = 0;
	int i;

	for( i = 0 ; i < ARRAY_SIZE( wakeup_gpio ) ; i++ ) 
    {
		enable_irq_wake( OMAP_GPIO_IRQ( wakeup_gpio[i] ) );
	}

	return ret;
}

#endif
