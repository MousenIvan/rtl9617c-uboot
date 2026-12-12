// SPDX-License-Identifier: GPL-2.0-only
/*
 * Generic X67S (RTL9615C / RTL9617C, 1x 10G RTL8261N + 1x 1G internal GPHY).
 *
 * The 1GE jack hangs off the internal GPHY (Port 0, MDIO 1), so bring up the
 * internal GPHY wrappers just like TYFCA1/TYFZA1. The 10G jack (RTL8261N on
 * Port 6 / MDIO 8) is driven by Linux; U-Boot web failsafe uses the 1GE jack.
 */
#include <config.h>
#include <init.h>
#include <asm/global_data.h>
#include <asm/arch/soc.h>
#include <rtk_board.h>
#ifdef CONFIG_RTK_WEB_FAILSAFE
#include <failsafe/failsafe.h>
#endif
#include <rtl9617c_ni.h>
#include <linux/errno.h>

DECLARE_GLOBAL_DATA_PTR;

int board_init(void)
{
	rtl9617c_early_init();
#ifdef CONFIG_RTK_WEB_FAILSAFE
	rtk_board_reset_latch();
#endif
	rtl9617c_ni_gphy_setup();

	return 0;
}

void board_preboot_os(void)
{
	rtk_board_preboot();
}

int board_late_init(void)
{
	rtk_board_late_env();
#ifdef CONFIG_RTK_WEB_FAILSAFE
	rtk_board_failsafe_spy();
#endif

	return 0;
}
