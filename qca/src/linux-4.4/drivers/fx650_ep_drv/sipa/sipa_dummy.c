/*
 * Copyright (C) 2020 Spreadtrum Communications Inc.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#define pr_fmt(fmt) "sipa_dummy: " fmt

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/init.h>
#include <linux/netdevice.h>
#include <linux/device.h>
#include <linux/etherdevice.h>
#include <linux/skbuff.h>
#include <linux/ip.h>
#include <linux/ipv6.h>
#include <linux/udp.h>
#include <linux/if_arp.h>
#include <linux/platform_device.h>
#include <linux/sched.h>
#include <linux/kthread.h>
#include <linux/debugfs.h>
#include <linux/seq_file.h>
#include <linux/of_device.h>
#include <linux/interrupt.h>
#include <linux/netdev_features.h>
#include <linux/mutex.h>
#include <linux/if_vlan.h>
#include "sipa_eth.h"
#include "../include/sipa.h"

/* Device status */
#define DEV_ON 1
#define DEV_OFF 0

#define SIPA_DUMMY_NAPI_WEIGHT 64

extern struct sipa_eth_netid_device * dev_list[];
static struct net_device *dummy_dev;
static struct dentry *dummy_root;
static int sipa_dummy_debugfs_mknod(void *data);

static void sipa_dummy_prepare_skb(struct sk_buff *skb)
{
	struct iphdr *iph;
	struct ipv6hdr *ipv6h;
	struct net_device *dev;
	unsigned int real_len = 0, payload_len = 0;
	bool ip_arp = true;
	struct vlan_ethhdr *vethdr;

//	pr_info("non-direct skb %p %42ph\n", skb, skb->data);
	dev = skb->dev;

	skb->protocol = eth_type_trans(skb, dev);
	skb_reset_network_header(skb);

	switch (ntohs(skb->protocol)) {
	case ETH_P_IP:
		iph = ip_hdr(skb);
		real_len = ntohs(iph->tot_len);
		break;
	case ETH_P_IPV6:
		ipv6h = ipv6_hdr(skb);
		payload_len = ntohs(ipv6h->payload_len);
		real_len = payload_len + sizeof(struct ipv6hdr);
		break;
	case ETH_P_ARP:
		real_len = arp_hdr_len(dev);
		break;
	case ETH_P_8021Q:
		vethdr = (struct vlan_ethhdr *)(skb->head + skb->mac_header);
		switch (ntohs(vethdr->h_vlan_encapsulated_proto)) {
		case ETH_P_IP:
			iph = (struct iphdr *)(skb->data +
					       sizeof(struct vlan_hdr));
			real_len = ntohs(iph->tot_len) +
					sizeof(struct vlan_hdr);
			break;
		case ETH_P_IPV6:
			ipv6h = (struct ipv6hdr *)(skb->data +
						   sizeof(struct vlan_hdr));
			payload_len = ntohs(ipv6h->payload_len);
			real_len = payload_len + sizeof(struct ipv6hdr) +
					sizeof(struct vlan_hdr);
			break;
		case ETH_P_ARP:
			real_len = arp_hdr_len(dev) + sizeof(struct vlan_hdr);
			break;
		default:
			ip_arp = false;
			pr_info_ratelimited("skb %p has vlan, vpcie suppt v4/v6/arp only\n",
					    skb);
			break;
		}
		break;
	default:
		ip_arp = false;
		break;
	}

	if (ip_arp)
		skb_trim(skb, real_len);

	/* TODO chechsum ... */
	skb->ip_summed = CHECKSUM_NONE;
}

/* Term type 0x6 means we are in direct mode, currently.
 * we will recv pkt with a dummy mac header, which will
 * cause us fail to get skb->pkt_type and skb->protocol.
 */
static void sipa_dummy_direct_mode_prepare_skb(struct sk_buff *skb)
{
	struct iphdr *iph;
	struct ipv6hdr *ipv6h;
	unsigned int real_len = 0, payload_len = 0;

	skb_pull_inline(skb, ETH_HLEN);
	skb_reset_network_header(skb);
	iph = ip_hdr(skb);

//	pr_info("direct skb %p %42ph\n", skb, skb->data);

	if (iph->version == 4) {
		skb->protocol = htons(ETH_P_IP);
		iph = ip_hdr(skb);
		real_len = ntohs(iph->tot_len);
//		pr_info("trim1: skb %p v4 real_len %d\n", skb, real_len);
		skb_trim(skb, real_len);
//		pr_info("trim2: skb %p v4 real_len %d\n", skb, real_len);
	} else if (iph->version == 6) {
		skb->protocol = htons(ETH_P_IPV6);
		ipv6h = ipv6_hdr(skb);
		payload_len = ntohs(ipv6h->payload_len);
		real_len = payload_len + sizeof(struct ipv6hdr);
// 		pr_info("skb %p v6 real_len %d\n", skb, real_len);
		skb_trim(skb, real_len);
//		pr_info("skb %p v6 real_len %d\n", skb, real_len);
	} else {
		pr_err("unrecognized ip version %d\n", iph->version);
	}

	skb->ip_summed = CHECKSUM_NONE;
	skb->pkt_type = PACKET_HOST;
}

static int sipa_dummy_rx(struct SIPA_DUMMY *sipa_dummy, int budget)
{
	struct sk_buff *skb;
	struct sipa_eth_netid_device *netid_dev_info;
	struct SIPA_ETH *sipa_eth;
	int real_netid = 0;
	int skb_cnt = 0;
	int ret;

	if (!sipa_dummy) {
		pr_err("no sipa_dummy device\n");
		return -EINVAL;
	}

	atomic_set(&sipa_dummy->rx_evt, 0);
	while (skb_cnt < budget) {
		ret = sipa_nic_rx(&real_netid, &skb, skb_cnt);

		if (ret) {
			switch (ret) {
			case -ENODEV:
				pr_err("sipa fail to find dev\n");
				sipa_dummy->stats.rx_errors++;
				break;
			case -ENODATA:
				pr_err("sipa no data\n");
				atomic_set(&sipa_dummy->rx_busy, 0);
				break;
			}
			break;
		}

		skb_cnt++;
		if (real_netid < 0) {
		    pr_err("sipa invaild netid");
		    break;
		}
		/*
		 * We should determine the real device before we do eth_types_tran,
		 */
		if (real_netid < 0 || real_netid >= SIPA_DUMMY_IFACE_NUM) {
			pr_err("illegal real_netid %d\n", real_netid);
			dev_kfree_skb_any(skb);
			break;
		}
		netid_dev_info = dev_list[real_netid];
		if (!netid_dev_info || netid_dev_info->state == DEV_OFF) {
			pr_debug("%s is not DEV_ON\n", netid_dev_info->ndev->name);
			dev_kfree_skb_any(skb);
			break;
		}

		skb->dev = netid_dev_info->ndev;
		sipa_eth = netdev_priv(skb->dev);

		//pr_info("skb %p dev %s term_type %x\n", skb, skb->dev->name, sipa_eth->pdata->term_type);

		if (sipa_eth->pdata->term_type == 0x6)
			sipa_dummy_direct_mode_prepare_skb(skb);
		else
			sipa_dummy_prepare_skb(skb);

		//sipa_dummy->stats.rx_packets++;
		//sipa_dummy->stats.rx_bytes += skb->len;
		sipa_eth->stats.rx_packets++;
		sipa_eth->stats.rx_bytes += skb->len;
		//async rx_errors
		sipa_eth->stats.rx_errors = sipa_dummy->stats.rx_errors;

		napi_gro_receive(&sipa_dummy->napi, skb);
	}

	return skb_cnt;
}

static int sipa_dummy_rx_poll_handler(struct napi_struct *napi, int budget)
{
	int pkts = 0, num, tmp = 0;
	struct SIPA_DUMMY *sipa_dummy = container_of(napi,
						     struct SIPA_DUMMY, napi);

READ_AGAIN:
	num = sipa_nic_get_filled_num();
	if (!num)
		goto check;
	if (num > budget)
		num = budget;

	pkts = sipa_dummy_rx(sipa_dummy, num);
	if (pkts > 0)
		sipa_nic_set_tx_fifo_rp(pkts);
	tmp += pkts;

	budget -= pkts;
	if (!budget)
		goto out;

check:
	if (!sipa_check_recv_tx_fifo_empty() ||
	    atomic_read(&sipa_dummy->rx_evt)) {
		atomic_set(&sipa_dummy->rx_evt, 0);
		goto READ_AGAIN;
	}

	atomic_set(&sipa_dummy->rx_busy, 0);
	napi_complete(napi);
	sipa_nic_restore_irq();
	if (atomic_read(&sipa_dummy->rx_evt) ||
	    atomic_read(&sipa_dummy->rx_busy) ||
	    !sipa_check_recv_tx_fifo_empty()) {
		atomic_set(&sipa_dummy->rx_evt, 0);
		napi_schedule(&sipa_dummy->napi);
	}

out:
	return tmp;
}

static void sipa_dummy_rx_handler (void *priv)
{
	struct SIPA_DUMMY *sipa_dummy = (struct SIPA_DUMMY *)priv;

	if (!sipa_dummy) {
		pr_err("data is NULL\n");
		return;
	}

	if (!atomic_cmpxchg(&sipa_dummy->rx_busy, 0, 1)) {
		atomic_set(&sipa_dummy->rx_evt, 0);
		napi_schedule(&sipa_dummy->napi);
	}
}

/* for sipa to invoke */
void sipa_dummy_recv_trigger(void)
{
	struct SIPA_DUMMY *sipa_dummy;

	if (!dummy_dev)
		return;

	sipa_dummy = netdev_priv(dummy_dev);

	atomic_set(&sipa_dummy->rx_evt, 1);
	sipa_dummy_rx_handler(sipa_dummy);
}

static int sipa_dummy_start_xmit(struct sk_buff *skb, struct net_device *dev)
{
	struct SIPA_DUMMY *sipa_dummy = netdev_priv(dev);

        /* update netdev statistics */
        sipa_dummy->stats.tx_packets++;
        sipa_dummy->stats.tx_bytes += skb->len;

	dev_kfree_skb(skb);
	return NETDEV_TX_OK;
}

/* Open interface */
static int sipa_dummy_open(struct net_device *dev)
{
	struct SIPA_DUMMY *sipa_dummy = netdev_priv(dev);

	pr_info("dummy open\n");
	if (!netif_carrier_ok(sipa_dummy->netdev)) {
		netif_carrier_on(sipa_dummy->netdev);
	}

	netif_start_queue(dev);
	napi_enable(&sipa_dummy->napi);

	napi_schedule(&sipa_dummy->napi);
	return 0;
}

/* Close interface */
static int sipa_dummy_close(struct net_device *dev)
{
	struct SIPA_DUMMY *sipa_dummy = netdev_priv(dev);
	pr_info("close dummy!\n");

	napi_disable(&sipa_dummy->napi);
	netif_stop_queue(dev);
	return 0;
}

static struct net_device_stats *sipa_dummy_get_stats(struct net_device *dev)
{
	struct SIPA_DUMMY *sipa_dummy = netdev_priv(dev);

	return &sipa_dummy->stats;
}

static const struct net_device_ops sipa_dummy_ops = {
	.ndo_open = sipa_dummy_open,
	.ndo_stop = sipa_dummy_close,
	.ndo_start_xmit = sipa_dummy_start_xmit,
	.ndo_get_stats = sipa_dummy_get_stats,
};

static void s_setup(struct net_device *dev)
{
	ether_setup(dev);
}

static int sipa_dummy_probe(struct platform_device *pdev)
{
	struct SIPA_DUMMY *sipa_dummy;
	struct net_device *netdev;
	int ret;

	netdev = alloc_netdev(
		sizeof(struct SIPA_DUMMY),
		"sipa_dummy0",
		NET_NAME_UNKNOWN,
		s_setup);

	if (!netdev) {
		pr_err("alloc_netdev() failed.\n");
		return -ENOMEM;
	}

	dummy_dev = netdev;
	netdev->type = ARPHRD_ETHER;
	sipa_dummy = netdev_priv(netdev);
	sipa_dummy->netdev = netdev;
	netdev->netdev_ops = &sipa_dummy_ops;
	netdev->watchdog_timeo = 1 * HZ;
	netdev->irq = 0;
	netdev->dma = 0;
	netdev->features &= ~(NETIF_F_IP_CSUM | NETIF_F_IPV6_CSUM | NETIF_F_HW_CSUM);
	random_ether_addr(netdev->dev_addr);

	netif_napi_add(netdev,
		       &sipa_dummy->napi,
		       sipa_dummy_rx_poll_handler,
		       SIPA_DUMMY_NAPI_WEIGHT);

	/* Register new Ethernet interface */
	ret = register_netdev(netdev);
	if (ret) {
		pr_err("register_netdev() failed (%d)\n", ret);
		netif_napi_del(&sipa_dummy->napi);
		free_netdev(netdev);
		return ret;
	}

	/* Set link as disconnected */
	netif_carrier_off(netdev);
	platform_set_drvdata(pdev, sipa_dummy);
	sipa_dummy_debugfs_mknod((void *)sipa_dummy);
	return 0;
}

/* Cleanup Ethernet device driver. */
static int sipa_dummy_remove(struct platform_device *pdev)
{
	struct SIPA_DUMMY *sipa_dummy= platform_get_drvdata(pdev);

	netif_napi_del(&sipa_dummy->napi);
	unregister_netdev(sipa_dummy->netdev);
	free_netdev(sipa_dummy->netdev);
	platform_set_drvdata(pdev, NULL);

	return 0;
}
#if 0
static const struct of_device_id sipa_dummy_match_table[] = {
	{ .compatible = "sprd,sipa_dummy"},
	{ }
};
#endif
static struct platform_device sipa_dummy_device = {
	.name			= "sipa_dummy",
	.id				= 0,
	.num_resources	= 0,
	.resource		= NULL,
};
static struct platform_driver sipa_dummy_driver = {
	.probe = sipa_dummy_probe,
	.remove = sipa_dummy_remove,
	.driver = {
		.owner = THIS_MODULE,
		.name = "sipa_dummy",
		//.of_match_table = sipa_dummy_match_table
	}
};

static int sipa_dummy_debug_show(struct seq_file *m, void *v)
{
	struct SIPA_DUMMY *sipa_dummy = (struct SIPA_DUMMY *)(m->private);

	if (!sipa_dummy) {
		pr_err("invalid data, sipa_dummy is NULL\n");
		return -EINVAL;
	}

	seq_puts(m, "*************************************************\n");
	seq_printf(m, "DEVICE: %s rx_busy=%d rx_evt=%d napi_state = %d\n",
		   sipa_dummy->netdev->name, atomic_read(&sipa_dummy->rx_busy),
		   atomic_read(&sipa_dummy->rx_evt),
		   (int)sipa_dummy->napi.state);
	seq_puts(m, "*************************************************\n");

	return 0;
}

static int sipa_dummy_debug_open(struct inode *inode, struct file *file)
{
	return single_open(file, sipa_dummy_debug_show, inode->i_private);
}

static const struct file_operations sipa_dummy_debug_fops = {
	.open = sipa_dummy_debug_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = single_release,
};

static int sipa_dummy_debugfs_mknod(void *data)
{
	if (!dummy_root) {
		pr_err("dummy dir is NULL\n");
		return -ENXIO;
	}
	debugfs_create_file("stats",
			    0444,
			    dummy_root,
			    data,
			    &sipa_dummy_debug_fops);

	return 0;
}

static void __init sipa_dummy_debugfs_init(void)
{
	dummy_root = debugfs_create_dir("sipa_dummy", NULL);
	if (!dummy_root)
		pr_err("failed to create sipa_dummy debugfs dir\n");
}

int sipa_dummy_init(void)
{
	sipa_dummy_debugfs_init();
	return platform_driver_register(&sipa_dummy_driver);
}

void sipa_dummy_exit(void)
{
	platform_driver_unregister(&sipa_dummy_driver);
}
int sipa_dummy_setup(void)
{
	int ret = 0;
	ret = platform_device_register(&sipa_dummy_device);
	pr_err("device, return value = %d\n", ret);
	if (ret) {
		platform_device_unregister(&sipa_dummy_device);
		pr_err("could not initialize spipe device structures.\n");
	}
	return ret;
}

EXPORT_SYMBOL(sipa_dummy_init);
EXPORT_SYMBOL(sipa_dummy_exit);

//module_init(sipa_dummy_init);
//module_exit(sipa_dummy_exit);

//subsys_initcall(sipa_dummy_setup);


MODULE_AUTHOR("Wade.Shu");
MODULE_DESCRIPTION("Unisoc dummy device for IPA RX");
MODULE_LICENSE("GPL v2");
