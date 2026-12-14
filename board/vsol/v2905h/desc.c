// SPDX-License-Identifier: GPL-2.0+
/*
 * VSOL V2905H (RTL9615C) board description.
 *
 * GPIO NUMBERING
 * --------------
 * The vendor kernel DTB (mtd6/mtd9, and the copy lzma-compressed inside the
 * kernel FIT - all three are byte-identical) describes the GPIO controller as
 * cortina,ca77xx-gpio with five banks. Each bank declares
 * gpio-ranges = <&pinctrl 0 BASE 32>, so the flat number a pin has in this
 * U-Boot is 32 * bank + pin:
 *
 *   bank@0  phandle 0x25  gpio-ranges base 0x00  -> global   0..31
 *   bank@1  phandle --    gpio-ranges base 0x20  -> global  32..63
 *   bank@2  phandle --    gpio-ranges base 0x40  -> global  64..95
 *   bank@3  phandle 0x2e  gpio-ranges base 0x60  -> global  96..127
 *   bank@4  phandle 0x3e  gpio-ranges base 0x80  -> global 128..159
 *
 * That is the same flat numbering U-Boot uses (arch/arm/dts/rtl9617c.dtsi
 * declares one gpio0 with ngpios = <160>, and gpio.c maps pin / 32 onto
 * PER_GPIO0..4). Cross-check: the stock U-Boot environment carries
 * pwr_led_gpio=11,GPIO_ACTIVE_HIGH, and the vendor DTB puts LED_PWR_G on
 * <0x25 0x0b 0x00> = bank 0 pin 11 = global 11, active high. The two agree,
 * so the arithmetic is confirmed rather than assumed.
 *
 * LAMP TABLE (vendor DTB, rtk_gpio_led node, sorted by the node's reg index)
 * --------------------------------------------------------------------------
 *   reg  vendor label  led-gpio        bank  pin  global  polarity
 *    0   LED_PPP_G     <0x25 0x02 0x01>   0    2       2  low
 *    1   LED_LOS       <0x25 0x0a 0x01>   0   10      10  low
 *    2   LED_USB0      <0x25 0x07 0x00>   0    7       7  high
 *    3   LED_PON       <0x25 0x09 0x01>   0    9       9  low
 *    4   LED_PWR_G     <0x25 0x0b 0x00>   0   11      11  high
 *    5   LED_FXS       <0x25 0x0c 0x00>   0   12      12  high
 *    6   LED_EPHY0     <0x25 0x04 0x01>   0    4       4  low
 *    7   LED_EPHY1     <0x25 0x03 0x01>   0    3       3  low
 *    8   LED_EPHY2     <0x25 0x01 0x01>   0    1       1  low
 *    9   LED_EPHY3     <0x25 0x00 0x01>   0    0       0  low
 *   (2)  LED_USB1      <0x25 0x06 0x01>   0    6       6  low   <- reg clash
 *
 * ALL TEN DISTINCT LAMPS ARE IN BANK 0. That is the one structural difference
 * from TYFCA1, whose lamps straddle bank 0 and bank 3 and therefore could not
 * be swept as a single group. Here rtl9617c_gpio_group_select() accepts the
 * whole set, so every fitted lamp takes part in the boot beat, the idle runner
 * and the progress bar - nothing has to be left out for a bank reason.
 *
 * THE USB1 REG COLLISION IS A VENDOR BUG, NOT A LAMP. The node named
 * "gpio-led11" declares reg = <0x02>, which is the same index as the
 * "gpio-led2" node (LED_USB0), and the panel has exactly one USB jack. Both
 * pins are wired in the DTB (USB0 on pin 7 active high with a usbdev trigger,
 * USB1 on pin 6 active low), so one of them is a leftover from a two-port
 * reference design. The array below carries LED_USB0 and leaves LED_USB1 out:
 * driving a pin that has no lamp on the panel is the only outcome we can be
 * sure is wrong, and the reg collision means the vendor did not distinguish
 * them either. If a unit turns out to have the USB lamp on pin 6 instead,
 * swap the entry - it is one line and nothing else depends on it.
 *
 * PANEL ORDER
 * -----------
 * The array is ordered by the vendor's reg index, i.e. 0, 1, 2, 3, 5, 6, 7, 8,
 * 9 once LED_PWR_G (claimed separately as .pwr) and LED_USB1 are dropped. As on
 * TYFCA1 that is the only ordered evidence this board offers - no V2905H unit
 * has been probed with a logic analyser - so treat it as the vendor's ordering,
 * not as a verified left-to-right panel walk. What the order controls is only
 * the sweep direction: led.c builds a one-bit-per-lamp mask from this array and
 * writes it to the bank in a single access, so index i becomes bit i of the
 * group. Re-order it freely; nothing but the animation changes.
 *
 * RESET KEY
 * ---------
 * The vendor DTB puts the key on <0x25 0x08 0x01>: bank 0, pin 8, active low,
 * i.e. global 8. It is written twice in the same DTB (rtk_gpio/
 * board-reset-gpio and gpio-keys/btn_reset) and there is no second reset
 * definition anywhere in it. This is the ordinary pin 8 that most boards in
 * this tree use - unlike TYFCA1's global 136.
 *
 *   THE PIN IS WRITTEN IN TWO PLACES AND THEY MUST AGREE:
 *     1. here              .reset_pin = 8   (this file, below)
 *     2. arch/arm/dts/rtl9617c-vsol-v2905h.dtsi
 *                          gpios = <&gpio0 8 GPIO_ACTIVE_LOW>  (reset)
 *   Change both or neither. A mismatch does not fail the build - it shows up
 *   as the recovery page opening on a key that was never pressed, or the reset
 *   key doing nothing at all.
 */
#include <config.h>
#include <linux/kernel.h>
#include <failsafe/desc.h>

static const struct rtk_led v2905h_lamps[] = {
	{ .pin = 2,  .active_low = true },	/* reg 0  LED_PPP_G  上网  */
	{ .pin = 10, .active_low = true },	/* reg 1  LED_LOS    光信号 */
	{ .pin = 7 },				/* reg 2  LED_USB0   USB   */
	{ .pin = 9,  .active_low = true },	/* reg 3  LED_PON    注册  */
	{ .pin = 12 },				/* reg 5  LED_FXS    电话  */
	{ .pin = 4,  .active_low = true },	/* reg 6  LED_EPHY0  LAN0  */
	{ .pin = 3,  .active_low = true },	/* reg 7  LED_EPHY1  LAN1  */
	{ .pin = 1,  .active_low = true },	/* reg 8  LED_EPHY2  LAN2  */
	{ .pin = 0,  .active_low = true },	/* reg 9  LED_EPHY3  LAN3  */
};

static const struct rtk_board_variant v2905h_variant = {
	.lamp = v2905h_lamps,
	.nr_lamps = ARRAY_SIZE(v2905h_lamps),
	.pwr = { .pin = 11 },		/* LED_PWR_G, bank 0 pin 11, active high */
	/*
	 * The panel is stated by the unit itself: config_hs.xml carries
	 * HW_CWMP_PRODUCTCLASS = "10G-EPON+10GE+4GE+USB", and the switch
	 * agrees - GE_PORT_BIT_MAP 0x1F, XGE_PORT_BIT_MAP 0x40, PON on port 7
	 * (NE_INTF_PORTS0). The 10G jack has no GPIO lamp (the switch drives
	 * its LED from GLOBAL_LED_* instead), so it takes no part in the sweep,
	 * but it is on the box and belongs in the description.
	 */
	.ports = "10GE + 4×GE",
};

static const struct rtk_board_desc v2905h_desc = {
	.name = "VSOL V2905H",
	.version = "2026.12",
	.variant = &v2905h_variant,
	.reset_pin = 8,			/* bank 0 pin 8 - see RESET KEY above */
	.reset_active_low = true,
};

const struct rtk_board_desc *rtk_board_desc(void)
{
	return &v2905h_desc;
}
