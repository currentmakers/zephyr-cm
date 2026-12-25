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
 *     slot really is switched on here).
 *  4. Release ~RST (TCA6424A P10) and wait until the W5500 answers with its
 *     version. The driver pulses ~RST itself, but then checks the chip once,
 *     a few milliseconds later, and gives up for good: seen on 2026-12-25
 *     after a power-on (init -ENODEV, no network), while an MCU reset with
 *     the carrier powered worked.
 */

#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/net/ethernet.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#define COMM_SLOT_POWER_SETTLE_MS 10

/* Without a comm module in the slot, the boot is delayed by the whole wait. */
#define W5500_READY_TIMEOUT_MS 2000
#define W5500_READY_POLL_MS    10
#define W5500_VERSIONR         0x0039
#define W5500_VERSION          0x04

#ifdef CONFIG_ETH_INIT_PRIORITY
BUILD_ASSERT(CONFIG_ETH_INIT_PRIORITY > 91,
	     "the W5500 must initialise after the comm slot is powered");
#endif
#ifdef CONFIG_NET_INIT_PRIO
BUILD_ASSERT(CONFIG_NET_INIT_PRIO > 93 && 93 > CONFIG_ETH_INIT_PRIORITY,
	     "the MAC is set after the W5500 driver and before the net stack");
#endif
BUILD_ASSERT(!DT_NODE_HAS_COMPAT(DT_PARENT(DT_NODELABEL(pwr0)), gpio_leds),
	     "the gpio-leds driver would switch the comm slot off at boot (T4.3)");

static const struct gpio_dt_spec spics1 = GPIO_DT_SPEC_GET(DT_NODELABEL(slot_spi_sel0), gpios);
static const struct gpio_dt_spec spics2 = GPIO_DT_SPEC_GET(DT_NODELABEL(slot_spi_sel1), gpios);
static const struct gpio_dt_spec comm_power = GPIO_DT_SPEC_GET(DT_NODELABEL(pwr0), gpios);
static const struct gpio_dt_spec w5500_reset = GPIO_DT_SPEC_GET(DT_NODELABEL(w5500), reset_gpios);
static const struct spi_dt_spec w5500_spi =
	SPI_DT_SPEC_GET(DT_NODELABEL(w5500), SPI_WORD_SET(8));

static int w5500_read_version(uint8_t *version)
{
	/* Address, then the control byte: common registers, read. */
	uint8_t tx[4] = {W5500_VERSIONR >> 8, W5500_VERSIONR & 0xff, 0x00, 0x00};
	uint8_t rx[4] = {0};
	const struct spi_buf tx_buf = {.buf = tx, .len = sizeof(tx)};
	const struct spi_buf rx_buf = {.buf = rx, .len = sizeof(rx)};
	const struct spi_buf_set tx_set = {.buffers = &tx_buf, .count = 1};
	const struct spi_buf_set rx_set = {.buffers = &rx_buf, .count = 1};
	int ret = spi_transceive_dt(&w5500_spi, &tx_set, &rx_set);

	*version = rx[3];
	return ret;
}

/* Never fails the boot: without an answer the driver tries, and reports. */
static void w5500_wait_ready(void)
{
	int64_t start = k_uptime_get();
	uint8_t version = 0;
	int ret;

	if (!spi_is_ready_dt(&w5500_spi)) {
		printk("Comm Ethernet: SPI not ready\n");
		return;
	}
	ret = gpio_pin_configure_dt(&w5500_reset, GPIO_OUTPUT_INACTIVE);
	if (ret < 0) {
		printk("Comm Ethernet: cannot release ~RST: %d\n", ret);
		return;
	}
	for (;;) {
		ret = w5500_read_version(&version);
		int waited = (int)(k_uptime_get() - start);

		if (ret == 0 && version == W5500_VERSION) {
			printk("Comm Ethernet: W5500 ready after %d ms\n", waited);
			return;
		}
		if (waited >= W5500_READY_TIMEOUT_MS) {
			printk("Comm Ethernet: no W5500 after %d ms (version 0x%02x, %d)\n",
			       waited, version, ret);
			return;
		}
		k_msleep(W5500_READY_POLL_MS);
	}
}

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
	w5500_wait_ready();
	return 0;
}

SYS_INIT(comm_ethernet_power_up, POST_KERNEL, 91);

/*
 * A stable MAC address (task T4.4), until one is read from the comm module
 * EEPROM (its offset in the EEPROM layout is not decided yet): locally
 * administered and unicast (02:xx:xx:xx:xx:xx), the other 5 bytes folded
 * from the MCU's unique device ID, so the same MCU module always has the same
 * address and keeps its DHCP lease across resets. Set after the W5500 driver
 * (ETH_INIT_PRIORITY) and before the net stack takes the address for the
 * interface (NET_INIT_PRIO). Without a device ID the DT's random address stays.
 */
static int comm_ethernet_mac(void)
{
	const struct device *eth = DEVICE_DT_GET_ONE(wiznet_w5500);
	const struct ethernet_api *api = eth->api;
	uint8_t id[16];
	ssize_t n = hwinfo_get_device_id(id, sizeof(id));

	if (!device_is_ready(eth)) {
		printk("Comm Ethernet: the W5500 did not start, no network\n");
		return 0;
	}
	if (api->set_config == NULL || n <= 0) {
		printk("Comm Ethernet: no device ID, keeping a random MAC address\n");
		return 0;
	}

	struct ethernet_config cfg = {0};
	uint8_t *mac = cfg.mac_address.addr;

	mac[0] = 0x02;
	for (ssize_t i = 0; i < n; i++) {
		mac[1 + i % 5] ^= id[i];
	}
	int ret = api->set_config(eth, ETHERNET_CONFIG_TYPE_MAC_ADDRESS, &cfg);

	if (ret < 0) {
		printk("Comm Ethernet: cannot set the MAC address: %d\n", ret);
		return 0;
	}
	printk("Comm Ethernet: MAC %02x:%02x:%02x:%02x:%02x:%02x\n", mac[0], mac[1], mac[2],
	       mac[3], mac[4], mac[5]);
	return 0;
}

SYS_INIT(comm_ethernet_mac, POST_KERNEL, 93);
