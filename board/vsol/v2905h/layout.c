// SPDX-License-Identifier: GPL-2.0+
/*
 * VSOL V2905H (RTL9615C) flash layout.
 *
 * The physical partitioning is the platform one. The stock U-Boot environment
 * spells it out (mtd1-env), byte for byte:
 *
 *   mtdparts=ca_spinand_flash:2048K(boot),256K@0x280000(env),
 *             256K@0x2C0000(env2),256K@0x300000(static_conf),
 *             126976K@0x340000(ubi_device)
 *
 * Note 126976K, not TYFZA1/TYFCA1's 251648K: this unit ships a 128 MiB
 * SPI-NAND (128 KiB erase blocks - the raw ubi_device dump is 992 of them).
 * 0x340000 + 0x7C00000 = 0x7F40000, i.e. the vendor stopped 6 erase blocks
 * (768 KiB) short of the 128 MiB end. The same slack exists on the 256 MiB
 * boards (7 MiB there), so it is rounding rather than a reserved region, and
 * nothing in the vendor's own layout claims it.
 *
 * The ten volumes the stock UBI device actually carries, read out of its
 * volume table: ubi_Config, ubi_DTB0, ubi_k0, ubi_r0, ubi_DTB1, ubi_k1, ubi_r1,
 * ubi_framework1, ubi_framework2, ubi_apps - 852 of the 992 blocks. No FPGA
 * volume exists on this board.
 *
 * FLASH SIZE IS A RUN-TIME PROPERTY
 * ---------------------------------
 * This board is planned to be reworked to 1 GiB of DRAM and 256 MiB of flash,
 * and the same image has to serve both populations. Two things follow:
 *
 *   - The ubi_device partition in the device tree is declared as
 *     "0x340000, size 0" (MTDPART_SIZ_FULL), so add_mtd_partitions_of()
 *     resolves it to master->size - offset at probe time. Nothing about the
 *     geometry is baked in.
 *   - flash_size below is filled in from the probed NAND on first use instead
 *     of being a constant. It is only consumed by the web recovery to validate
 *     the length of a full-chip restore ("a full NAND image is exactly N
 *     bytes"), so deriving it is what makes one build accept a 128 MiB dump on
 *     a 128 MiB unit and a 256 MiB dump on a reworked one.
 *
 * DRAM needs nothing here: dram_init() already reads the population BL2
 * trained out of a scratch register (256..2048 MiB, power of two).
 *
 * The vendor keeps ten volumes in ubi_device with an A/B kernel and rootfs.
 * This U-Boot replaces that scheme with one FIT volume plus an overlay volume,
 * which is what the OpenWrt image expects. There is no ubi_fpga volume, so
 * CONFIG_RTK_FACTORY_SIZE is 64 KiB rather than TYFZA1's 8 MiB - see
 * configs/vsol-v2905h_defconfig.
 */
#include <config.h>
#include <linux/kernel.h>
#include <linux/err.h>
#include <mtd.h>
#include <rtk_board.h>
#ifdef CONFIG_RTK_WEB_FAILSAFE
#include <failsafe/recovery.h>
#endif

#define V2905H_NAND_DEV	"nand0"

static const struct rtk_boot_layout v2905h_boot = {
	.ubi_part = "ubi_device",
	.firmware_volume = "fit",
	.overlay_volume = "rootfs_data",
};

const struct rtk_boot_layout *rtk_boot_layout(void)
{
	return &v2905h_boot;
}

#ifdef CONFIG_RTK_WEB_FAILSAFE
static const struct rtk_ubi_volume v2905h_volumes[] = {
	{ "factory", RTK_VOL_DATA, CONFIG_RTK_FACTORY_SIZE, false },
	{ "fit", RTK_VOL_FIRMWARE, 0, true },
};

/*
 * Size of the whole SPI-NAND, as probed by the driver. 0 means "the device is
 * not up yet"; the caller retries on the next call rather than caching a zero.
 */
static size_t v2905h_flash_size(void)
{
	struct mtd_info *mtd;
	size_t size;

	mtd = get_mtd_device_nm(V2905H_NAND_DEV);
	if (IS_ERR_OR_NULL(mtd))
		return 0;

	size = mtd->size;
	put_mtd_device(mtd);

	return size;
}

const struct rtk_recovery_layout *rtk_recovery_layout(void)
{
	static struct rtk_recovery_layout layout;
	static int filled;

	if (!filled || !layout.flash_size) {
		layout.boot_mtd = "boot";
		layout.nand_dev = V2905H_NAND_DEV;
		layout.boot = &v2905h_boot;
		layout.ubi_mtd = 4;
		layout.flash_size = v2905h_flash_size();
		layout.volumes = v2905h_volumes;
		layout.nr_volumes = ARRAY_SIZE(v2905h_volumes);
		filled = 1;
	}

	return &layout;
}
#endif
