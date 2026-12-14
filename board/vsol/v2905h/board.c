// SPDX-License-Identifier: GPL-2.0-only
/*
 * VSOL V2905H (RTL9615C "Taurus").
 *
 * Deliberately a small board file: the boot policy, the environment, the lamps
 * and the reset key all come from board/realtek, and the flash layout is in
 * layout.c.
 *
 * WHY THIS BOARD IS A SEPARATE TARGET AND NOT A TYFCA1 VARIANT
 * -----------------------------------------------------------
 * RTL9615C and RTL9617C are the same platform (same mach directory, same
 * ca77xx peripheral set, same BL1/BL2/BL31 chain, pin compatible packages) and
 * this unit's boot partition is structurally identical to the tracked
 * baselines: a TOC at 0x40000 and 0x100000, 40-byte entries, the same nine FIP
 * UUIDs. What is *not* shared is everything a board file describes - the lamp
 * map, the reset key, the panel and the stock environment - so it is a
 * standalone board.
 *
 * GPHY
 * ----
 * The four GE jacks sit on the four built-in GPHYs at MDIO 1..4, the same
 * arrangement as TYFZA1/TYFCA1, so the NI needs the same wrapper bring-up and
 * half-duplex workaround (rtl9617c_ni_gphy_setup() walks PHY addresses 4..1).
 * The vendor's own table says the same thing:
 *
 *   default_scfg.txt  CFG_ID_PHY_BASE_ADDR = {0x01,0x02,0x03,0x04,0x07,...}
 *   scfg.txt          CFG_ID_RTK_PHY_PORT_ENABLE = {1,1,1,1,0,1,1,0}
 *
 * Ports 0..3 -> PHY 1..4, enabled. Port 4 is disabled in both scfg copies.
 * Port 5 (interface 0x02) and port 6 (interface 0x08, the one the switch
 * counts in XGE_PORT_BIT_MAP) are enabled but are not GPHY ports: port 6 is
 * the 10G jack, which config_hs.xml names in HW_CWMP_PRODUCTCLASS
 * ("10G-EPON+10GE+4GE+USB"). U-Boot drives neither. The four GE jacks are the
 * four internal GPHYs, one for one.
 *
 * A third source agrees: the vendor DTB's ni_gphy_ictl node carries exactly
 * four interrupts (SPI 0x3d..0x40), i.e. four GPHY ports - not five, and not
 * four external PHYs. And the vendor enables ports 0..3 while disabling the
 * external one, which rules out the jacks hanging off port 4.
 *
 *   !!! BRING-UP CHECK !!!
 *   If the recovery page never gets a link, the first thing to re-check is
 *   whether the four GE jacks are really the internal GPHYs on this build. The
 *   vendor DTB also carries an ext_gphy node (gpio_mdc = bank 4 pin 2,
 *   gpio_reset = bank 4 pin 0, port_mapping_phyAddr = <4 7 6 8>), which is the
 *   bit-banged path used for the *external* PHYs. Both paths are present in
 *   the stock DTB, and only the PHY addresses in scfg.txt say which one the
 *   GE jacks are on.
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
	/* The four GE jacks use the built-in GPHYs, as on TYFZA1/TYFCA1. */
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
