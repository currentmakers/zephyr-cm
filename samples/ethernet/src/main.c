/*
 * Copyright (c) 2026 CurrentMakers
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Ethernet bring-up (T4.5): start DHCPv4 on the W5500 and report the lease.
 * Everything else (ping, fs, flash) is done from the shell on USB.
 */

#include <zephyr/kernel.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/dhcpv4.h>
#include <zephyr/net/net_mgmt.h>

static struct net_mgmt_event_callback mgmt_cb;

static void on_ipv4_event(struct net_mgmt_event_callback *cb, uint64_t event, struct net_if *iface)
{
	ARG_UNUSED(cb);

	if (event != NET_EVENT_IPV4_DHCP_BOUND) {
		return;
	}

	for (int i = 0; i < NET_IF_MAX_IPV4_ADDR; i++) {
		struct net_if_addr *a = &iface->config.ip.ipv4->unicast[i].ipv4;
		char buf[NET_IPV4_ADDR_LEN];

		if (a->addr_type == NET_ADDR_DHCP) {
			printk("DHCP: %s\n",
			       net_addr_ntop(AF_INET, &a->address.in_addr, buf, sizeof(buf)));
		}
	}
}

int main(void)
{
	struct net_if *iface = net_if_get_default();

	if (iface == NULL) {
		printk("No network interface\n");
		return 0;
	}

	net_mgmt_init_event_callback(&mgmt_cb, on_ipv4_event, NET_EVENT_IPV4_DHCP_BOUND);
	net_mgmt_add_event_callback(&mgmt_cb);
	net_dhcpv4_start(iface);
	printk("DHCPv4 started on %s\n", net_if_get_device(iface)->name);

	return 0;
}
