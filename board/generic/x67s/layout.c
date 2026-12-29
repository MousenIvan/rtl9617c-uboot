// SPDX-License-Identifier: GPL-2.0+
/*
 * Generic X67S flash layout (128 MiB ESMT F50L1G41LB SPI-NAND).
 *
 * Stock mtdparts:
 *   2816K(boot),256K@0x340000(env),256K@0x380000(env2),
 *   256K@0x3c0000(static_conf),125696K@0x400000(ubi_device)
 */
#include <config.h>
#include <linux/kernel.h>
#include <rtk_board.h>
#ifdef CONFIG_RTK_WEB_FAILSAFE
#include <failsafe/recovery.h>
#endif

static const struct rtk_boot_layout x67s_boot = {
	.ubi_part = "ubi_device",
	.firmware_volume = "fit",
	.overlay_volume = "rootfs_data",
};

const struct rtk_boot_layout *rtk_boot_layout(void)
{
	return &x67s_boot;
}

#ifdef CONFIG_RTK_WEB_FAILSAFE
static const struct rtk_ubi_volume x67s_volumes[] = {
	{ "factory", RTK_VOL_DATA, CONFIG_RTK_FACTORY_SIZE, false },
	{ "fit", RTK_VOL_FIRMWARE, 0, true },
};

const struct rtk_recovery_layout *rtk_recovery_layout(void)
{
	static const struct rtk_recovery_layout layout = {
		.boot_mtd = "boot",
		.nand_dev = "nand0",
		.boot = &x67s_boot,
		.ubi_mtd = 4,
		/* 256 MiB Winbond W25N02KV (stock flash was 128 MiB ESMT F50L1G41LB). */
		.flash_size = 0x10000000,

		.volumes = x67s_volumes,
		.nr_volumes = ARRAY_SIZE(x67s_volumes),
	};

	return &layout;
}
#endif
