// SPDX-License-Identifier: GPL-2.0+
/*
 * Generic X67S (10G + 1G SFU) board description.
 *
 * Status lamps and reset key extracted from stock ubi_DTB0 (rtk_gpio_led &
 * gpio-keys); all eight LEDs and the reset key live on GPIO bank 0.
 */
#include <config.h>
#include <linux/kernel.h>
#include <failsafe/desc.h>

static const struct rtk_led x67s_10g_lamps[] = {
	{ .pin = 11 },				/* LED_PWR_G (active high) */
	{ .pin = 9, .active_low = true },	/* LED_PON */
	{ .pin = 10, .active_low = true },	/* LED_LOS */
	{ .pin = 2, .active_low = true },	/* LED_PPP_G */
	{ .pin = 4, .active_low = true },	/* LED_EPHY0 */
	{ .pin = 3, .active_low = true },	/* LED_EPHY1 */
	{ .pin = 1, .active_low = true },	/* LED_EPHY2 */
	{ .pin = 0, .active_low = true },	/* LED_EPHY3 */
};

static const struct rtk_board_variant x67s_10g_variant = {
	.lamp = x67s_10g_lamps,
	.nr_lamps = ARRAY_SIZE(x67s_10g_lamps),
	.pwr = { .pin = 11 },
	.ports = "10GE + 1×GE",
};

static const struct rtk_board_desc x67s_10g_desc = {
	.name = "Generic X67S",
	.version = "2026.12",
	.variant = &x67s_10g_variant,
	.reset_pin = 8,
	.reset_active_low = true,
};

const struct rtk_board_desc *rtk_board_desc(void)
{
	return &x67s_10g_desc;
}
