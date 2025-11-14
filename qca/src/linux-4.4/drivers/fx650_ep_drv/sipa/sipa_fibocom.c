
#include <linux/device.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/kthread.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/of_device.h>
#include <linux/mfd/syscon.h>
#include <linux/io.h>
#include <linux/cdev.h>
#include <linux/pm_wakeup.h>
#include <linux/pm_runtime.h>
#include <linux/io.h>

#include "../include/sipa.h"
#include "../include/sprd_pcie_ep_device.h"
#include "../include/sipc.h"
#include "../include/pcie-rc-sprd.h"
#include "sipa_core.h"

#ifdef CONFIG_SPRD_SIPA_RES
#include "pcie_sipa_res.h"
#endif
#include "../modem/include/sprd_pcie_resource.h"

struct sprd_pcie_res {
	u32	dst;
	u32	ep_dev;
	u32	state;
	u32	scan_cnt;
	u32	max_wait_time;
	bool	ep_power_on;
	bool	ep_dev_probe;
	bool	smem_send_to_ep;
	unsigned long	action_jiff;

	struct sprd_pms	*pms;
	char		pms_name[20];

	wait_queue_head_t	wait_pcie_ready;
	bool			ep_ready_for_rescan;
	wait_queue_head_t	wait_load_ready;
	wait_queue_head_t	wait_first_rescan;
	struct task_struct	*thread;

#ifdef CONFIG_SPRD_SIPA_RES
	void *sipa_res;
#endif

	struct wakeup_source	ws;
	struct work_struct	scan_work;
	struct work_struct	remove_work;
	struct workqueue_struct *wq;

	struct platform_device		*pcie_dev;
	struct sprd_pcie_register_event	reg_event;
};

static bool g_mdm_reset = false;
static bool g_last_ready = false;

int sipa_recv_free_node(void);
int sipa_send_free_node(void);
void sipa_prepare_free_node_init(struct sipa_skb_receiver *receiver,u32 cnt);

bool check_mdm_reset(int st)
{
	return g_mdm_reset;
}
int reset_sipa_skb_recv_node(void)
{
	int ret = -1;
	int i = 0;
	u32 depth=0;
	struct sipa_core *ctrl = sipa_get_ctrl_pointer();
	struct sipa_skb_receiver *receiver = ctrl->receiver;

	if(receiver == NULL)
		return -1;
	depth = receiver->ep->recv_fifo->rx_fifo.depth;
	do
	{		
 		ret = sipa_recv_free_node();
		if(ret==0)
			i++;
		else
			break;		
	}while(i <= depth);
	pr_err("<FIBOCOM> fibo_sipa_skb_recv_node =%d, dep=%d,%d\n",i,depth,atomic_read(&receiver->need_fill_cnt));

	if(ctrl->virt_reg_addr)
		devm_iounmap(ctrl->dev,ctrl->virt_reg_addr);
	atomic_set(&receiver->need_fill_cnt, 0);

	receiver->tx_danger_cnt = 0;
	receiver->rx_danger_cnt = 0;
	receiver->link_fatal_cnt = 0;
	receiver->recv_array.rp = 0;
	receiver->recv_array.wp = 0;
	//sipa_reinit_recv_array(receiver);
	sipa_prepare_free_node_init(receiver,depth);

	return 0;
}

int reset_sipa_skb_send_node(void)
{
	int i, success_cnt = 0,left_cnt = 0;
	struct sipa_skb_sender *sender = NULL;
	struct sipa_core *ctrl = sipa_get_ctrl_pointer();
	struct sipa_endpoint *ep = NULL;
	
	sender = ctrl->sender;
	ep = sender->ep;
	sender->free_notify_net = false;
	sender->send_notify_net = false;

	success_cnt = sipa_send_free_node();

	left_cnt = atomic_read(&sender->left_cnt);
	pr_err("<FIBOCOM> fibo_sipa_skb_send_node =%d, left=%d,nf=%d!!\n",success_cnt,left_cnt,sender->no_free_cnt);

	sender->init_flag = false;
	sender->no_mem_cnt = 0;
	sender->no_free_cnt = 0;
	sender->enter_flow_ctrl_cnt = 0;
	sender->exit_flow_ctrl_cnt = 0;
	sender->link_fatal_cnt = 0;
	
	INIT_LIST_HEAD(&sender->sending_list);
	INIT_LIST_HEAD(&sender->pair_free_list);

	for (i = 0; i < ep->send_fifo->rx_fifo.depth; i++)
		list_add_tail(&((sender->pair_cache + i)->list),
			      &sender->pair_free_list);

	atomic_set(&sender->left_cnt, ep->send_fifo->rx_fifo.depth);
	return 0;
}

void sprd_pcie_resource_fibo_callback(int event, void *data)
{
	struct sprd_pcie_res *res = (struct sprd_pcie_res *)data;
	struct sipa_cmn_fifo_cfg_tag *cmn_fifo;
	struct sipa_core *ipa = sipa_get_ctrl_pointer();
	struct sipa_skb_receiver *receiver = NULL;

	if(ipa == NULL) {
		pr_err("IPA null\n");
		return;
	}
	pr_err("<FIBOCOM> sprd_pcie_resource_fibo_callback evt = %d,%d,%d,%d,%d\n", event,g_mdm_reset,
														g_last_ready,ipa->remote_ready,ipa->last_link_st);

	switch (event) {
	case PCIE_EP_PROBE:
		if((g_mdm_reset == false) && (ipa->last_link_st != -1))
			return;
		if(g_last_ready == true) {
			cmn_fifo = &ipa->cmn_fifo_cfg[SIPA_FIFO_PCIE_DL];
			cmn_fifo->state = false;
			cmn_fifo->rx_fifo.rd = 0;
			cmn_fifo->rx_fifo.wr = 0;
			cmn_fifo->tx_fifo.rd = 0;
			cmn_fifo->tx_fifo.wr = 0;
			cmn_fifo = &ipa->cmn_fifo_cfg[SIPA_FIFO_PCIE_UL];
			cmn_fifo->state = false;
			cmn_fifo->rx_fifo.rd = 0;
			cmn_fifo->rx_fifo.wr = 0;
			cmn_fifo->tx_fifo.rd = 0;
			cmn_fifo->tx_fifo.wr = 0;

			receiver = ipa->receiver;
			reset_sipa_skb_recv_node();
			reset_sipa_skb_send_node();
		}
		g_last_ready = false;
		g_mdm_reset = false;
		sipa_create_smsg_channel(ipa);
		break;

	case PCIE_EP_REMOVE:
		res->scan_cnt = 0;
 		res->smem_send_to_ep = false;  

		if(g_mdm_reset == true)
			return;
		g_mdm_reset = true;
		g_last_ready = ipa->remote_ready;
		ipa->remote_ready = false;
		smsg_ch_close(SIPC_ID_MINIAP, SMSG_CH_COMM_SIPA, 0); //-1 == 5s timeout
		if(!IS_ERR_OR_NULL(ipa->smsg_thread)) {
			kthread_stop(ipa->smsg_thread);
			ipa->smsg_thread = NULL;
		}
		break;
	default:
		break;
	}
}


