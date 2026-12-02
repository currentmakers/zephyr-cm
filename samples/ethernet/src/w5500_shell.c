/*
 * Copyright (c) 2026 CurrentMakers
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Bring-up aid: "w5500 regs" dumps the W5500 common and socket 0 registers
 * through the same SPI spec as the driver (the bus lock serialises them).
 */

#include <zephyr/drivers/spi.h>
#include <zephyr/kernel.h>
#include <zephyr/shell/shell.h>
#include <zephyr/sys/byteorder.h>
#include <stdlib.h>
#include <string.h>

static const struct spi_dt_spec w5500 = SPI_DT_SPEC_GET(DT_NODELABEL(w5500), SPI_WORD_SET(8));

/* bsb: 0 = common registers, 1 = socket 0 registers */
static int w5500_read(uint8_t bsb, uint16_t addr, uint8_t *buf, size_t len)
{
	uint8_t cmd[3] = {addr >> 8, addr & 0xff, bsb << 3};
	uint8_t dummy[3];
	const struct spi_buf tx_bufs[] = {{.buf = cmd, .len = sizeof(cmd)}, {.buf = NULL, .len = len}};
	const struct spi_buf rx_bufs[] = {{.buf = dummy, .len = sizeof(dummy)}, {.buf = buf, .len = len}};
	const struct spi_buf_set tx = {.buffers = tx_bufs, .count = 2};
	const struct spi_buf_set rx = {.buffers = rx_bufs, .count = 2};

	return spi_transceive_dt(&w5500, &tx, &rx);
}

static uint8_t r8(uint8_t bsb, uint16_t addr)
{
	uint8_t v = 0xee;

	(void)w5500_read(bsb, addr, &v, 1);
	return v;
}

static uint16_t r16(uint8_t bsb, uint16_t addr)
{
	uint8_t v[2] = {0xee, 0xee};

	(void)w5500_read(bsb, addr, v, 2);
	return sys_get_be16(v);
}

static int cmd_regs(const struct shell *sh, size_t argc, char **argv)
{
	uint8_t mac[6];

	w5500_read(0, 0x0009, mac, sizeof(mac));
	shell_print(sh, "VERSIONR 0x%02x  MR 0x%02x  PHYCFGR 0x%02x", r8(0, 0x0039), r8(0, 0x0000),
		    r8(0, 0x002e));
	shell_print(sh, "SHAR %02x:%02x:%02x:%02x:%02x:%02x", mac[0], mac[1], mac[2], mac[3],
		    mac[4], mac[5]);
	shell_print(sh, "IR 0x%02x IMR 0x%02x SIR 0x%02x SIMR 0x%02x", r8(0, 0x0015), r8(0, 0x0016),
		    r8(0, 0x0017), r8(0, 0x0018));
	shell_print(sh, "S0: MR 0x%02x CR 0x%02x IR 0x%02x SR 0x%02x IMR 0x%02x", r8(1, 0x0000),
		    r8(1, 0x0001), r8(1, 0x0002), r8(1, 0x0003), r8(1, 0x002c));
	shell_print(sh, "S0: TX_FSR %u TX_RD 0x%04x TX_WR 0x%04x RX_RSR %u RX_RD 0x%04x",
		    r16(1, 0x0020), r16(1, 0x0022), r16(1, 0x0024), r16(1, 0x0026),
		    r16(1, 0x0028));
	shell_print(sh, "S0: RXBUF_SIZE %u TXBUF_SIZE %u", r8(1, 0x001e), r8(1, 0x001f));
	return 0;
}

static int w5500_write(uint8_t bsb, uint16_t addr, const uint8_t *buf, size_t len)
{
	uint8_t cmd[3] = {addr >> 8, addr & 0xff, (bsb << 3) | 0x04};
	const struct spi_buf tx_bufs[] = {{.buf = cmd, .len = sizeof(cmd)},
					  {.buf = (void *)buf, .len = len}};
	const struct spi_buf_set tx = {.buffers = tx_bufs, .count = 2};

	return spi_write_dt(&w5500, &tx);
}

/*
 * Write/read-back of 256-byte patterns into the socket 0 TX buffer at 0x3000
 * (BSB 2), well past where the driver writes during a short test.
 */
static int cmd_spitest(const struct shell *sh, size_t argc, char **argv)
{
	static uint8_t wr[256], rd[256];
	int rounds = argc > 1 ? atoi(argv[1]) : 50;
	int bad_rounds = 0, bad_bytes = 0;

	for (int r = 0; r < rounds; r++) {
		for (int i = 0; i < sizeof(wr); i++) {
			wr[i] = (uint8_t)(i * 7 + r * 13) ^ ((r & 1) ? 0xaa : 0x55);
		}
		memset(rd, 0, sizeof(rd));
		w5500_write(2, 0x3000, wr, sizeof(wr));
		w5500_read(2, 0x3000, rd, sizeof(rd));

		int bad = 0;

		for (int i = 0; i < sizeof(wr); i++) {
			if (rd[i] != wr[i]) {
				if (bad == 0) {
					shell_print(sh, "round %d: first error at %d: wrote %02x read %02x",
						    r, i, wr[i], rd[i]);
				}
				bad++;
			}
		}
		bad_bytes += bad;
		bad_rounds += bad ? 1 : 0;
	}
	shell_print(sh, "%d rounds x %u bytes: %d bad rounds, %d bad bytes", rounds,
		    (unsigned int)sizeof(wr), bad_rounds, bad_bytes);
	return 0;
}

/*
 * PHYCFGR: bit 7 RST (0 = reset), bit 6 OPMD (1 = use OPMDC), bits 5:3 OPMDC:
 * 0 10BT-HD, 1 10BT-FD, 2 100BT-HD, 3 100BT-FD (no auto-negotiation),
 * 4 100BT-HD with AN, 7 all capable with AN.
 */
static int cmd_phy(const struct shell *sh, size_t argc, char **argv)
{
	if (argc < 2) {
		shell_print(sh, "PHYCFGR 0x%02x", r8(0, 0x002e));
		return 0;
	}

	uint8_t mode = (uint8_t)atoi(argv[1]) & 0x7;
	uint8_t v = 0x40 | (mode << 3);

	w5500_write(0, 0x002e, &v, 1);	/* RST = 0: PHY reset with the new mode */
	k_msleep(1);
	v |= 0x80;
	w5500_write(0, 0x002e, &v, 1);
	shell_print(sh, "PHYCFGR set to 0x%02x", v);
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(w5500_cmds,
	SHELL_CMD(phy, NULL, "Show, or set the PHY mode 0-7 (see source)", cmd_phy),
	SHELL_CMD(spitest, NULL, "Write/read-back test of W5500 buffer memory [rounds]",
		  cmd_spitest),
	SHELL_CMD(regs, NULL, "Dump common and socket 0 registers", cmd_regs),
	SHELL_SUBCMD_SET_END);
SHELL_CMD_REGISTER(w5500, &w5500_cmds, "W5500 bring-up", NULL);
