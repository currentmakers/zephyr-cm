/*
 * Copyright (c) 2026 CurrentMakers
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Comm slot bring-up for Colibri Comm Ethernet rev A on Colibri 8 rev B,
 * before the W5500 driver initialises (CONFIG_ETH_INIT_PRIORITY):
 *
 *  1. ~SPICS1 and ~SPICS2 low: the module's ~SCS is OR(~SPICS0, ~SPICS1,
 *     ~SPICS2), so CS_EN0 then selects the W5500 on its own. These lines are
 *     also the I/O slots' CS1/CS2 sub-select bits; only the slot whose CS_ENn
 *     is low listens to them.
 *  2. Comm slot power on (TCA6424A P00), without ever switching it off. On
 *     rev B the P00 pull-up has had the slot powered since the carrier powered
 *     up, and the TCA6424A driver writes the output register before making the
 *     pin an output, so this is glitch-free. Switching the slot off and on with
 *     the carrier powered left the W5500 stuck until a full power-off (T4.3),
 *     which is why the slot power node is not "gpio-leds" any more.
 *  3. Wait for POWER_3V3 on the module to settle (rev C has a pull-down, so the
 *     slot really is switched on here). The W5500 driver then pulses ~RST
 *     (TCA6424A P10) itself.
 */

#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#define COMM_SLOT_POWER_SETTLE_MS 10

#ifdef CONFIG_ETH_INIT_PRIORITY
BUILD_ASSERT(CONFIG_ETH_INIT_PRIORITY > 91,
	     "the W5500 must initialise after the comm slot is powered");
#endif
#ifdef CONFIG_NET_INIT_PRIO
BUILD_ASSERT(CONFIG_NET_INIT_PRIO > CONFIG_ETH_INIT_PRIORITY,
	     "the net stack must set up the interface after the W5500 driver");
#endif
BUILD_ASSERT(!DT_NODE_HAS_COMPAT(DT_PARENT(DT_NODELABEL(pwr0)), gpio_leds),
	     "the gpio-leds driver would switch the comm slot off at boot (T4.3)");

static const struct gpio_dt_spec spics1 = GPIO_DT_SPEC_GET(DT_NODELABEL(slot_spi_sel0), gpios);
static const struct gpio_dt_spec spics2 = GPIO_DT_SPEC_GET(DT_NODELABEL(slot_spi_sel1), gpios);
static const struct gpio_dt_spec comm_power = GPIO_DT_SPEC_GET(DT_NODELABEL(pwr0), gpios);

static int comm_ethernet_power_up(void)
{
	int ret;

	if (!gpio_is_ready_dt(&spics1) || !gpio_is_ready_dt(&spics2) ||
	    !gpio_is_ready_dt(&comm_power)) {
		return -ENODEV;
	}

	/* Active low in DT, so 1 = pin low. */
	ret = gpio_pin_configure_dt(&spics1, GPIO_OUTPUT_ACTIVE);
	if (ret == 0) {
		ret = gpio_pin_configure_dt(&spics2, GPIO_OUTPUT_ACTIVE);
	}
	if (ret == 0) {
		ret = gpio_pin_configure_dt(&comm_power, GPIO_OUTPUT_ACTIVE);
	}
	if (ret < 0) {
		printk("Comm Ethernet: power-up failed: %d\n", ret);
		return ret;
	}

	k_msleep(COMM_SLOT_POWER_SETTLE_MS);

	printk("Comm Ethernet: slot powered, ~SPICS1/2 low\n");
	return 0;
}

SYS_INIT(comm_ethernet_power_up, POST_KERNEL, 91);
