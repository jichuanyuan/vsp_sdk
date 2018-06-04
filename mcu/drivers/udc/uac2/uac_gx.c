
/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 */



#include <stdio.h>
#include <common.h>

#include "../include/ch9.h"
#include "../include/gadget.h"
#include "../include/usb.h"
#include "../include/composite.h"
#include <driver/delay.h>
#include "../include/audio.h"
#include "../include/audio-v2.h"

#include "../include/u_uac2.h"
#include <driver/udc_uac2.h>

#include <driver/vsp_uac_fifo_manager.h>

#if 0
#define DBG(fmt, ...) printf (fmt, ##__VA_ARGS__)
#else
#define DBG(fmt, ...)
#endif


/* Keep everyone on toes */
#define USB_XFERS	1
#define DMA_TIMES_EACH_TRANSFER 8

#define CUR_HS_EPOUT_MAXPACKET_SIZE 192
#define CUR_HS_EPIN_MAXPACKET_SIZE 12

#define MAX_CHANNEL_NUM 8

static struct audio_dev g_agdev;
static struct f_uac2_opts g_opts;
static u8 g_hs_epout_rbuf[USB_XFERS*CUR_HS_EPOUT_MAXPACKET_SIZE];
static u8 g_hs_epin_rbuf[USB_XFERS*DMA_TIMES_EACH_TRANSFER*CUR_HS_EPIN_MAXPACKET_SIZE*MAX_CHANNEL_NUM];


/*
 * The driver implements a simple UAC_2 topology.
 * USB-OUT -> IT_1 -> OT_3 -> ALSA_Capture
 * ALSA_Playback -> IT_2 -> OT_4 -> USB-IN
 * Capture and Playback sampling rates are independently
 *  controlled by two clock sources :
 *    CLK_5 := c_srate, and CLK_6 := p_srate
 */
#define USB_OUT_IT_ID	1
#define IO_IN_IT_ID	2
#define IO_OUT_OT_ID	3
#define USB_IN_OT_ID	4
#define USB_OUT_CLK_ID	5
#define USB_IN_CLK_ID	6
#define FEATURE_UNIT_ID 7

#define CONTROL_ABSENT	0
#define CONTROL_RDONLY	1
#define CONTROL_RDWR	3

#define CLK_FREQ_CTRL	0
#define CLK_VLD_CTRL	2

#define COPY_CTRL	0
#define CONN_CTRL	2
#define OVRLD_CTRL	4
#define CLSTR_CTRL	6
#define UNFLW_CTRL	8
#define OVFLW_CTRL	10

#define DRIVER_DESC		"GX USB Audio Gadget"
#define DRIVER_VERSION		"AUG 28, 2017"

static struct usb_function_instance *fi_uac2;
static struct usb_function *f_uac2;

/* Playback(USB-IN) Default Stereo - Fl/Fr */
static int p_chmask = UAC2_DEF_PCHMASK;
/* Playback Default 48 KHz */
static int p_srate = UAC2_DEF_PSRATE;
/* Playback Default 16bits/sample */
static int p_ssize = UAC2_DEF_PSSIZE;
/* Capture(USB-OUT) Default Stereo - Fl/Fr */
static int c_chmask = UAC2_DEF_CCHMASK;
/* Capture Default 48 KHz */
static int c_srate = UAC2_DEF_CSRATE;
/* Capture Default 16bits/sample */
static int c_ssize = UAC2_DEF_CSSIZE;

struct uac2_req {
	struct uac2_rtd_params *pp; /* parent param */
	struct usb_request *req;
};

struct uac2_rtd_params {
	struct snd_uac2_chip *uac2; /* parent chip */
	bool ep_enabled; /* if the ep is enabled */
	/* Size of the ring buffer */
	size_t dma_bytes;
	unsigned char *dma_area;

	/* Ring buffer */
	ssize_t hw_ptr;
	ssize_t appl_ptr;

	void *rbuf;

	size_t period_size;

	unsigned max_psize;
	struct uac2_req ureq[USB_XFERS];

};

struct snd_uac2_chip {
	struct uac2_rtd_params p_prm;
	struct uac2_rtd_params c_prm;

	/* timekeeping for the playback endpoint */
	unsigned int p_interval;
	unsigned int p_residue;

	/* pre-calculated values for playback iso completion */
	unsigned int p_pktsize;
	unsigned int p_pktsize_residue;
	unsigned int p_framesize;
};

struct uac_internal_callbacks our_callback_ops = {{0,0,NULL,NULL,NULL,NULL},NULL,0};

struct audio_dev {
	u8 ac_intf, ac_alt;
	u8 as_out_intf, as_out_alt;
	u8 as_in_intf, as_in_alt;

	struct usb_ep *in_ep, *out_ep;
	struct usb_function func;

	/* The ALSA Sound Card it represents on the USB-Client side */
	struct snd_uac2_chip uac2;
};

#define UAC2_DT_FEATURE_UNIT_SIZE(ch) (6 + (ch + 1) * 4)
#define DECLARE_UAC2_FEATURE_UNIT_DESCRIPTOR(ch)         \
struct uac2_feature_unit_descriptor_##ch {           \
	__u8   bLength;                      \
	__u8   bDescriptorType;                  \
	__u8   bDescriptorSubtype;               \
	__u8   bUnitID;                      \
	__u8   bSourceID;                    \
	__le32 bmaControls[ch + 1];             \
	__u8   iFeature;                         \
} __attribute__ ((packed))

static inline
struct audio_dev *func_to_agdev(struct usb_function *f)
{
	return container_of(f, struct audio_dev, func);
}

static inline
struct audio_dev *uac2_to_agdev(struct snd_uac2_chip *u)
{
	return container_of(u, struct audio_dev, uac2);
}

static inline
struct f_uac2_opts *agdev_to_uac2_opts(struct audio_dev *agdev)
{
	return container_of(agdev->func.fi, struct f_uac2_opts, func_inst);
}

static inline
uint num_channels(uint chanmask)
{
	uint num = 0;

	while (chanmask) {
		num += (chanmask & 1);
		chanmask >>= 1;
	}

	return num;
}

static unsigned int cur_volume = 0x1c00;
static bool cur_mute = false;
static void
agout_ep_complete(struct usb_ep *ep, struct usb_request *req)
{

    if (req->stream_id== UAC_FU_VOLUME) {
        cur_volume = *(__u16 *)req->buf;
		if (our_callback_ops.callback_ops.audio_out_volume_callback)
			our_callback_ops.callback_ops.audio_out_volume_callback(cur_volume,NULL);
    } else if (req->stream_id== UAC_FU_MUTE) {
		if (*(__u16 *)req->buf == 1)
			cur_mute = true;
		else
			cur_mute = false;
		if (our_callback_ops.callback_ops.audio_out_mute_callback)
			our_callback_ops.callback_ops.audio_out_mute_callback(cur_mute,NULL);
        DBG ("mute, req len : %d value %d cur_mute %d\n", req->length,*(__u16 *)req->buf,cur_mute);
    }

	return ;
}

/*-------------------------------------------------------------------------*/
static volatile bool play_start=false;
static void
agdev_iso_complete(struct usb_ep *ep, struct usb_request *req)
{
	//volatile unsigned long long cur2;
	struct uac2_req *ur = req->context;

	struct uac2_rtd_params *prm = ur->pp;
	struct snd_uac2_chip *uac2 = prm->uac2;
	void * ret_buf = NULL;

	/* i/f shutting down */
	if (!prm->ep_enabled || req->status == -ESHUTDOWN)
		return;

	if (prm == &uac2->p_prm)
		req->length = uac2->p_pktsize*DMA_TIMES_EACH_TRANSFER;

	req->buf = req->orig_buf;
	if (play_start && (prm == &uac2->c_prm)) {
		if (our_callback_ops.callback_ops.aout_buff_handle)
		{
			req->buf = AudioBuffProduce(our_callback_ops.callback_ops.aout_buff_handle,NULL,req->actual);
			if (!req->buf)
			{
				printf("AudioBuffProduce return NULL!!!\n");
				req->buf = req->orig_buf;
			}
		}
	}

	if (prm == &uac2->p_prm)
	{
        if (our_callback_ops.callback_ops.ain_buff_handle)
        {
           ret_buf = AudioBuffConsume(our_callback_ops.callback_ops.ain_buff_handle,req->length); 
           if (ret_buf)
               req->buf = ret_buf;
        }
	}

	if (usb_ep_queue(ep, req))
		DBG("%d Error!\n", __LINE__);

	return;
}

/* --------- USB Function Interface ------------- */
enum {
	STR_ASSOC,
	STR_IF_CTRL,
	STR_CLKSRC_IN,
	STR_CLKSRC_OUT,
	STR_USB_IT,
	STR_IO_IT,
	STR_USB_OT,
	STR_IO_OT,
	STR_AS_OUT_ALT0,
	STR_AS_OUT_ALT1,
	STR_AS_IN_ALT0,
	STR_AS_IN_ALT1,
	STR_FEATURE_UNIT,
};

static char clksrc_in[8];
static char clksrc_out[8];

static struct usb_string strings_fn[] = {
	[STR_ASSOC].s = "Source/Sink",
	[STR_IF_CTRL].s = "Topology Control",
	[STR_CLKSRC_IN].s = clksrc_in,
	[STR_CLKSRC_OUT].s = clksrc_out,
	[STR_USB_IT].s = "USBH Out",
	[STR_IO_IT].s = "USBD Out",
	[STR_USB_OT].s = "USBH In",
	[STR_IO_OT].s = "USBD In",
	[STR_AS_OUT_ALT0].s = "Playback Inactive",
	[STR_AS_OUT_ALT1].s = "Playback Active",
	[STR_AS_IN_ALT0].s = "Capture Inactive",
	[STR_AS_IN_ALT1].s = "Capture Active",
	[STR_FEATURE_UNIT].s = "Feature Unit",
	{ },
};

static struct usb_gadget_strings str_fn = {
	.language = 0x0409,	/* en-us */
	.strings = strings_fn,
};

static struct usb_gadget_strings *fn_strings[] = {
	&str_fn,
	NULL,
};

static struct usb_qualifier_descriptor devqual_desc = {
	.bLength = sizeof devqual_desc,
	.bDescriptorType = USB_DT_DEVICE_QUALIFIER,

	.bcdUSB = cpu_to_le16(0x200),
	.bDeviceClass = USB_CLASS_MISC,
	.bDeviceSubClass = 0x02,
	.bDeviceProtocol = 0x01,
	.bNumConfigurations = 1,
	.bRESERVED = 0,
};

static struct usb_interface_assoc_descriptor iad_desc = {
	.bLength = sizeof iad_desc,
	.bDescriptorType = USB_DT_INTERFACE_ASSOCIATION,

	.bFirstInterface = 0,
	.bInterfaceCount = 3,
	.bFunctionClass = USB_CLASS_AUDIO,
	.bFunctionSubClass = UAC2_FUNCTION_SUBCLASS_UNDEFINED,
	.bFunctionProtocol = UAC_VERSION_2,
};

/* Audio Control Interface */
static struct usb_interface_descriptor std_ac_if_desc = {
	.bLength = sizeof std_ac_if_desc,
	.bDescriptorType = USB_DT_INTERFACE,

	.bAlternateSetting = 0,
	.bNumEndpoints = 0,
	.bInterfaceClass = USB_CLASS_AUDIO,
	.bInterfaceSubClass = USB_SUBCLASS_AUDIOCONTROL,
	.bInterfaceProtocol = UAC_VERSION_2,
};

/* Clock source for IN traffic */
static struct uac_clock_source_descriptor in_clk_src_desc = {
	.bLength = sizeof in_clk_src_desc,
	.bDescriptorType = USB_DT_CS_INTERFACE,

	.bDescriptorSubtype = UAC2_CLOCK_SOURCE,
	.bClockID = USB_IN_CLK_ID,
	.bmAttributes = UAC_CLOCK_SOURCE_TYPE_INT_FIXED,
	.bmControls = (CONTROL_RDONLY << CLK_FREQ_CTRL),
	.bAssocTerminal = 0,
};

/* Clock source for OUT traffic */
static struct uac_clock_source_descriptor out_clk_src_desc = {
	.bLength = sizeof out_clk_src_desc,
	.bDescriptorType = USB_DT_CS_INTERFACE,

	.bDescriptorSubtype = UAC2_CLOCK_SOURCE,
	.bClockID = USB_OUT_CLK_ID,
	.bmAttributes = UAC_CLOCK_SOURCE_TYPE_INT_FIXED,
	.bmControls = (CONTROL_RDONLY << CLK_FREQ_CTRL),
	.bAssocTerminal = 0,
};

/* Input Terminal for USB_OUT */
static struct uac2_input_terminal_descriptor usb_out_it_desc = {
	.bLength = sizeof usb_out_it_desc,
	.bDescriptorType = USB_DT_CS_INTERFACE,

	.bDescriptorSubtype = UAC_INPUT_TERMINAL,
	.bTerminalID = USB_OUT_IT_ID,
	.wTerminalType = cpu_to_le16(UAC_TERMINAL_STREAMING),
	.bAssocTerminal = 0,
	.bCSourceID = USB_OUT_CLK_ID,
	.iChannelNames = 0,
	.bmControls = (CONTROL_RDWR << COPY_CTRL),
};

/* Input Terminal for I/O-In */
static struct uac2_input_terminal_descriptor io_in_it_desc = {
	.bLength = sizeof io_in_it_desc,
	.bDescriptorType = USB_DT_CS_INTERFACE,

	.bDescriptorSubtype = UAC_INPUT_TERMINAL,
	.bTerminalID = IO_IN_IT_ID,
	.wTerminalType = cpu_to_le16(UAC_INPUT_TERMINAL_UNDEFINED),
	.bAssocTerminal = 0,
	.bCSourceID = USB_IN_CLK_ID,
	.iChannelNames = 0,
	.bmControls = (CONTROL_RDWR << COPY_CTRL),
};

/* Ouput Terminal for USB_IN */
static struct uac2_output_terminal_descriptor usb_in_ot_desc = {
	.bLength = sizeof usb_in_ot_desc,
	.bDescriptorType = USB_DT_CS_INTERFACE,

	.bDescriptorSubtype = UAC_OUTPUT_TERMINAL,
	.bTerminalID = USB_IN_OT_ID,
	.wTerminalType = cpu_to_le16(UAC_TERMINAL_STREAMING),
	.bAssocTerminal = 0,
	.bSourceID = IO_IN_IT_ID,
	.bCSourceID = USB_IN_CLK_ID,
	.bmControls = (CONTROL_RDWR << COPY_CTRL),
};
#if 1
DECLARE_UAC2_FEATURE_UNIT_DESCRIPTOR(0);
struct uac2_feature_unit_descriptor_0 feature_unit_desc = {
	.bLength = UAC2_DT_FEATURE_UNIT_SIZE(0),
	.bDescriptorType = USB_DT_CS_INTERFACE,

	.bDescriptorSubtype = UAC_FEATURE_UNIT,
	.bUnitID = FEATURE_UNIT_ID,
	.bSourceID = USB_OUT_IT_ID,
#if 1
	.bmaControls[0] = cpu_to_le16((0x3 << 0) | (0x3 << 2)), // mute control && volume control
#else
	.bmaControls[0] = cpu_to_le16((0x3 << 2)),
#endif
};
#endif

/* Ouput Terminal for I/O-Out */
static struct uac2_output_terminal_descriptor io_out_ot_desc = {
	.bLength = sizeof io_out_ot_desc,
	.bDescriptorType = USB_DT_CS_INTERFACE,

	.bDescriptorSubtype = UAC_OUTPUT_TERMINAL,
	.bTerminalID = IO_OUT_OT_ID,
	.wTerminalType = cpu_to_le16(UAC_OUTPUT_TERMINAL_UNDEFINED),
	.bAssocTerminal = 0,
	.bSourceID = FEATURE_UNIT_ID,
	.bCSourceID = USB_OUT_CLK_ID,
	.bmControls = (CONTROL_RDWR << COPY_CTRL),
};

static struct uac2_ac_header_descriptor ac_hdr_desc = {
	.bLength = sizeof ac_hdr_desc,
	.bDescriptorType = USB_DT_CS_INTERFACE,

	.bDescriptorSubtype = UAC_MS_HEADER,
	.bcdADC = cpu_to_le16(0x200),
	.bCategory = UAC2_FUNCTION_IO_BOX,
	.wTotalLength = sizeof in_clk_src_desc + sizeof out_clk_src_desc
			 + sizeof usb_out_it_desc + sizeof io_in_it_desc
			+ sizeof usb_in_ot_desc + sizeof io_out_ot_desc
			+ sizeof feature_unit_desc,
	.bmControls = 0,
};

/* Audio Streaming OUT Interface - Alt0 */
static struct usb_interface_descriptor std_as_out_if0_desc = {
	.bLength = sizeof std_as_out_if0_desc,
	.bDescriptorType = USB_DT_INTERFACE,

	.bAlternateSetting = 0,
	.bNumEndpoints = 0,
	.bInterfaceClass = USB_CLASS_AUDIO,
	.bInterfaceSubClass = USB_SUBCLASS_AUDIOSTREAMING,
	.bInterfaceProtocol = UAC_VERSION_2,
};

/* Audio Streaming OUT Interface - Alt1 */
static struct usb_interface_descriptor std_as_out_if1_desc = {
	.bLength = sizeof std_as_out_if1_desc,
	.bDescriptorType = USB_DT_INTERFACE,

	.bAlternateSetting = 1,
	.bNumEndpoints = 1,
	.bInterfaceClass = USB_CLASS_AUDIO,
	.bInterfaceSubClass = USB_SUBCLASS_AUDIOSTREAMING,
	.bInterfaceProtocol = UAC_VERSION_2,
};

/* Audio Stream OUT Intface Desc */
static struct uac2_as_header_descriptor as_out_hdr_desc = {
	.bLength = sizeof as_out_hdr_desc,
	.bDescriptorType = USB_DT_CS_INTERFACE,

	.bDescriptorSubtype = UAC_AS_GENERAL,
	.bTerminalLink = USB_OUT_IT_ID,
	.bmControls = 0,
	.bFormatType = UAC_FORMAT_TYPE_I,
	.bmFormats = cpu_to_le32(UAC_FORMAT_TYPE_I_PCM),
	.iChannelNames = 0,
};

/* Audio USB_OUT Format */
static struct uac2_format_type_i_descriptor as_out_fmt1_desc = {
	.bLength = sizeof as_out_fmt1_desc,
	.bDescriptorType = USB_DT_CS_INTERFACE,
	.bDescriptorSubtype = UAC_FORMAT_TYPE,
	.bFormatType = UAC_FORMAT_TYPE_I,
};

/* STD AS ISO OUT Endpoint */
static struct usb_endpoint_descriptor fs_epout_desc = {
	.bLength = USB_DT_ENDPOINT_SIZE,
	.bDescriptorType = USB_DT_ENDPOINT,

	.bEndpointAddress = USB_DIR_OUT,
	.bmAttributes = USB_ENDPOINT_XFER_ISOC | USB_ENDPOINT_SYNC_ASYNC,
	.wMaxPacketSize = cpu_to_le16(1023),
	.bInterval = 1,
};

static struct usb_endpoint_descriptor hs_epout_desc = {
	.bLength = USB_DT_ENDPOINT_SIZE,
	.bDescriptorType = USB_DT_ENDPOINT,

	.bmAttributes = USB_ENDPOINT_XFER_ISOC | USB_ENDPOINT_SYNC_ASYNC,
	.wMaxPacketSize = cpu_to_le16(1024),
	.bInterval = 4,
};

/* CS AS ISO OUT Endpoint */
static struct uac2_iso_endpoint_descriptor as_iso_out_desc = {
	.bLength = sizeof as_iso_out_desc,
	.bDescriptorType = USB_DT_CS_ENDPOINT,

	.bDescriptorSubtype = UAC_EP_GENERAL,
	.bmAttributes = 0,
	.bmControls = 0,
	.bLockDelayUnits = 0,
	.wLockDelay = 0,
};

/* Audio Streaming IN Interface - Alt0 */
static struct usb_interface_descriptor std_as_in_if0_desc = {
	.bLength = sizeof std_as_in_if0_desc,
	.bDescriptorType = USB_DT_INTERFACE,

	.bAlternateSetting = 0,
	.bNumEndpoints = 0,
	.bInterfaceClass = USB_CLASS_AUDIO,
	.bInterfaceSubClass = USB_SUBCLASS_AUDIOSTREAMING,
	.bInterfaceProtocol = UAC_VERSION_2,
};

/* Audio Streaming IN Interface - Alt1 */
static struct usb_interface_descriptor std_as_in_if1_desc = {
	.bLength = sizeof std_as_in_if1_desc,
	.bDescriptorType = USB_DT_INTERFACE,

	.bAlternateSetting = 1,
	.bNumEndpoints = 1,
	.bInterfaceClass = USB_CLASS_AUDIO,
	.bInterfaceSubClass = USB_SUBCLASS_AUDIOSTREAMING,
	.bInterfaceProtocol = UAC_VERSION_2,
};

/* Audio Stream IN Intface Desc */
static struct uac2_as_header_descriptor as_in_hdr_desc = {
	.bLength = sizeof as_in_hdr_desc,
	.bDescriptorType = USB_DT_CS_INTERFACE,

	.bDescriptorSubtype = UAC_AS_GENERAL,
	.bTerminalLink = USB_IN_OT_ID,
	.bmControls = 0,
	.bFormatType = UAC_FORMAT_TYPE_I,
	.bmFormats = cpu_to_le32(UAC_FORMAT_TYPE_I_PCM),
	.iChannelNames = 0,
};

/* Audio USB_IN Format */
static struct uac2_format_type_i_descriptor as_in_fmt1_desc = {
	.bLength = sizeof as_in_fmt1_desc,
	.bDescriptorType = USB_DT_CS_INTERFACE,
	.bDescriptorSubtype = UAC_FORMAT_TYPE,
	.bFormatType = UAC_FORMAT_TYPE_I,
};

/* STD AS ISO IN Endpoint */
static struct usb_endpoint_descriptor fs_epin_desc = {
	.bLength = USB_DT_ENDPOINT_SIZE,
	.bDescriptorType = USB_DT_ENDPOINT,

	.bEndpointAddress = USB_DIR_IN,
	.bmAttributes = USB_ENDPOINT_XFER_ISOC | USB_ENDPOINT_SYNC_ASYNC,
	.wMaxPacketSize = cpu_to_le16(1023),
	.bInterval = 1,
};

static struct usb_endpoint_descriptor hs_epin_desc = {
	.bLength = USB_DT_ENDPOINT_SIZE,
	.bDescriptorType = USB_DT_ENDPOINT,

	.bmAttributes = USB_ENDPOINT_XFER_ISOC | USB_ENDPOINT_SYNC_ASYNC,
	.wMaxPacketSize = cpu_to_le16(1024),
	.bInterval = 1,
};

/* CS AS ISO IN Endpoint */
static struct uac2_iso_endpoint_descriptor as_iso_in_desc = {
	.bLength = sizeof as_iso_in_desc,
	.bDescriptorType = USB_DT_CS_ENDPOINT,

	.bDescriptorSubtype = UAC_EP_GENERAL,
	.bmAttributes = 0,
	.bmControls = 0,
	.bLockDelayUnits = 0,
	.wLockDelay = 0,
};

static struct usb_descriptor_header *fs_audio_desc[] = {
	(struct usb_descriptor_header *)&iad_desc,
	(struct usb_descriptor_header *)&std_ac_if_desc,

	(struct usb_descriptor_header *)&ac_hdr_desc,
	(struct usb_descriptor_header *)&in_clk_src_desc,
	(struct usb_descriptor_header *)&out_clk_src_desc,
	(struct usb_descriptor_header *)&usb_out_it_desc,
	(struct usb_descriptor_header *)&io_in_it_desc,
	(struct usb_descriptor_header *)&usb_in_ot_desc,
	(struct usb_descriptor_header *)&io_out_ot_desc,
	(struct usb_descriptor_header *)&feature_unit_desc,

	(struct usb_descriptor_header *)&std_as_out_if0_desc,
	(struct usb_descriptor_header *)&std_as_out_if1_desc,

	(struct usb_descriptor_header *)&as_out_hdr_desc,
	(struct usb_descriptor_header *)&as_out_fmt1_desc,
	(struct usb_descriptor_header *)&fs_epout_desc,
	(struct usb_descriptor_header *)&as_iso_out_desc,

	(struct usb_descriptor_header *)&std_as_in_if0_desc,
	(struct usb_descriptor_header *)&std_as_in_if1_desc,

	(struct usb_descriptor_header *)&as_in_hdr_desc,
	(struct usb_descriptor_header *)&as_in_fmt1_desc,
	(struct usb_descriptor_header *)&fs_epin_desc,
	(struct usb_descriptor_header *)&as_iso_in_desc,
	NULL,
};

static struct usb_descriptor_header *hs_audio_desc[] = {
	(struct usb_descriptor_header *)&iad_desc,
	(struct usb_descriptor_header *)&std_ac_if_desc,

	(struct usb_descriptor_header *)&ac_hdr_desc,
	(struct usb_descriptor_header *)&in_clk_src_desc,
	(struct usb_descriptor_header *)&out_clk_src_desc,
	(struct usb_descriptor_header *)&usb_out_it_desc,
	(struct usb_descriptor_header *)&io_in_it_desc,
	(struct usb_descriptor_header *)&usb_in_ot_desc,
	(struct usb_descriptor_header *)&io_out_ot_desc,
	(struct usb_descriptor_header *)&feature_unit_desc,

	(struct usb_descriptor_header *)&std_as_out_if0_desc,
	(struct usb_descriptor_header *)&std_as_out_if1_desc,

	(struct usb_descriptor_header *)&as_out_hdr_desc,
	(struct usb_descriptor_header *)&as_out_fmt1_desc,
	(struct usb_descriptor_header *)&hs_epout_desc,
	(struct usb_descriptor_header *)&as_iso_out_desc,

	(struct usb_descriptor_header *)&std_as_in_if0_desc,
	(struct usb_descriptor_header *)&std_as_in_if1_desc,

	(struct usb_descriptor_header *)&as_in_hdr_desc,
	(struct usb_descriptor_header *)&as_in_fmt1_desc,
	(struct usb_descriptor_header *)&hs_epin_desc,
	(struct usb_descriptor_header *)&as_iso_in_desc,
	NULL,
};

struct cntrl_cur_lay1 {
	__u8    bCUR;
};

struct cntrl_range_lay1 {
	__u16   wNumSubRanges;
	__u8    bMIN;
	__u8    bMAX;
	__u8    bRES;
} 
__attribute__((packed));


struct cntrl_cur_lay2 {
	__u16   wCUR;
};

struct cntrl_range_lay2 {
	__u16   wNumSubRanges;
	__u16   wMIN;
	__u16   wMAX;
	__u16   wRES;
} 
__attribute__((packed));


struct cntrl_cur_lay3 {
	__u32	dCUR;
};

struct cntrl_range_lay3 {
	__u16	wNumSubRanges;
	__u32	dMIN;
	__u32	dMAX;
	__u32	dRES;
}  __attribute__((packed));

static inline void
free_ep(struct uac2_rtd_params *prm, struct usb_ep *ep)
{
	int i;

	if (!prm->ep_enabled)
		return;

	prm->ep_enabled = false;

	for (i = 0; i < USB_XFERS; i++) {
		if (prm->ureq[i].req) {
			usb_ep_dequeue(ep, prm->ureq[i].req);
			usb_ep_free_request(ep, prm->ureq[i].req);
			prm->ureq[i].req = NULL;
		}
	}

	if (usb_ep_disable(ep))
		DBG("%s:%d Error!\n", __func__, __LINE__);
}

static void set_ep_max_packet_size(const struct f_uac2_opts *uac2_opts,
	struct usb_endpoint_descriptor *ep_desc,
	unsigned int factor, bool is_playback)
{
	int chmask, srate, ssize;
	u16 max_packet_size;

	if (is_playback) {
		chmask = uac2_opts->p_chmask;
		srate = uac2_opts->p_srate;
		ssize = uac2_opts->p_ssize;
	} else {
		chmask = uac2_opts->c_chmask;
		srate = uac2_opts->c_srate;
		ssize = uac2_opts->c_ssize;
	}

	max_packet_size = num_channels(chmask) * ssize *
		DIV_ROUND_UP(srate, factor / (1 << (ep_desc->bInterval - 1)));
	ep_desc->wMaxPacketSize = cpu_to_le16(min_t(u16, max_packet_size,
				le16_to_cpu(ep_desc->wMaxPacketSize)));
}

static int
afunc_bind(struct usb_configuration *cfg, struct usb_function *fn)
{
	struct audio_dev *agdev = func_to_agdev(fn);
	struct snd_uac2_chip *uac2 = &agdev->uac2;
	struct usb_composite_dev *cdev = cfg->cdev;
	struct usb_gadget *gadget = cdev->gadget;
	struct uac2_rtd_params *prm;
	struct f_uac2_opts *uac2_opts;
	struct usb_string *us;
	int ret;

	uac2_opts = container_of(fn->fi, struct f_uac2_opts, func_inst);

	us = usb_gstrings_attach(cdev, fn_strings, ARRAY_SIZE(strings_fn));
	if (!us)
		return -ENOMEM;
	
	iad_desc.iFunction = us[STR_ASSOC].id;
	std_ac_if_desc.iInterface = us[STR_IF_CTRL].id;
	in_clk_src_desc.iClockSource = us[STR_CLKSRC_IN].id;
	out_clk_src_desc.iClockSource = us[STR_CLKSRC_OUT].id;
	usb_out_it_desc.iTerminal = us[STR_USB_IT].id;
	io_in_it_desc.iTerminal = us[STR_IO_IT].id;
	usb_in_ot_desc.iTerminal = us[STR_USB_OT].id;
	io_out_ot_desc.iTerminal = us[STR_IO_OT].id;
	feature_unit_desc.iFeature = us[STR_FEATURE_UNIT].id;
	std_as_out_if0_desc.iInterface = us[STR_AS_OUT_ALT0].id;
	std_as_out_if1_desc.iInterface = us[STR_AS_OUT_ALT1].id;
	std_as_in_if0_desc.iInterface = us[STR_AS_IN_ALT0].id;
	std_as_in_if1_desc.iInterface = us[STR_AS_IN_ALT1].id;


	/* Initialize the configurable parameters */
	usb_out_it_desc.bNrChannels = num_channels(uac2_opts->c_chmask);
	usb_out_it_desc.bmChannelConfig = cpu_to_le32(uac2_opts->c_chmask);
	io_in_it_desc.bNrChannels = num_channels(uac2_opts->p_chmask);
	io_in_it_desc.bmChannelConfig = cpu_to_le32(uac2_opts->p_chmask);
	as_out_hdr_desc.bNrChannels = num_channels(uac2_opts->c_chmask);
	as_out_hdr_desc.bmChannelConfig = cpu_to_le32(uac2_opts->c_chmask);
	as_in_hdr_desc.bNrChannels = num_channels(uac2_opts->p_chmask);
	as_in_hdr_desc.bmChannelConfig = cpu_to_le32(uac2_opts->p_chmask);
	as_out_fmt1_desc.bSubslotSize = uac2_opts->c_ssize;
	as_out_fmt1_desc.bBitResolution = uac2_opts->c_ssize * 8;
	as_in_fmt1_desc.bSubslotSize = uac2_opts->p_ssize;
	as_in_fmt1_desc.bBitResolution = uac2_opts->p_ssize * 8;

	snprintf(clksrc_in, sizeof(clksrc_in), "%uHz", uac2_opts->p_srate);
	snprintf(clksrc_out, sizeof(clksrc_out), "%uHz", uac2_opts->c_srate);

	ret = usb_interface_id(cfg, fn);
	if (ret < 0) {
		DBG("%s:%d Error!\n", __func__, __LINE__);
		return ret;
	}
	std_ac_if_desc.bInterfaceNumber = ret;
	agdev->ac_intf = ret;
	agdev->ac_alt = 0;

	ret = usb_interface_id(cfg, fn);
	if (ret < 0) {
		DBG("%s:%d Error!\n", __func__, __LINE__);
		return ret;
	}
	std_as_out_if0_desc.bInterfaceNumber = ret;
	std_as_out_if1_desc.bInterfaceNumber = ret;
	agdev->as_out_intf = ret;
	agdev->as_out_alt = 0;

	ret = usb_interface_id(cfg, fn);
	if (ret < 0) {
		DBG("%s:%d Error!\n", __func__, __LINE__);
		return ret;
	}
	std_as_in_if0_desc.bInterfaceNumber = ret;
	std_as_in_if1_desc.bInterfaceNumber = ret;
	agdev->as_in_intf = ret;
	agdev->as_in_alt = 0;

	agdev->out_ep = usb_ep_autoconfig(gadget, &fs_epout_desc);
	if (!agdev->out_ep) {
		DBG("%s:%d Error!\n", __func__, __LINE__);
		goto err;
	}

	agdev->in_ep = usb_ep_autoconfig(gadget, &fs_epin_desc);
	if (!agdev->in_ep) {
		DBG("%s:%d Error!\n", __func__, __LINE__);
		goto err;
	}

	uac2->p_prm.uac2 = uac2;
	uac2->c_prm.uac2 = uac2;

	/* Calculate wMaxPacketSize according to audio bandwidth */
	set_ep_max_packet_size(uac2_opts, &fs_epin_desc, 1000, true);
	set_ep_max_packet_size(uac2_opts, &fs_epout_desc, 1000, false);
	set_ep_max_packet_size(uac2_opts, &hs_epin_desc, 8000, true);
	set_ep_max_packet_size(uac2_opts, &hs_epout_desc, 8000, false);

	hs_epout_desc.bEndpointAddress = fs_epout_desc.bEndpointAddress;
	hs_epin_desc.bEndpointAddress = fs_epin_desc.bEndpointAddress;

	ret = usb_assign_descriptors(fn, fs_audio_desc, hs_audio_desc, NULL);
	if (ret)
		goto err;

	prm = &agdev->uac2.c_prm;
	prm->max_psize = hs_epout_desc.wMaxPacketSize;
    memset(g_hs_epout_rbuf,0,USB_XFERS*CUR_HS_EPOUT_MAXPACKET_SIZE);
	prm->rbuf = g_hs_epout_rbuf;

	prm = &agdev->uac2.p_prm;
	prm->max_psize = hs_epin_desc.wMaxPacketSize;
    memset(g_hs_epin_rbuf,0,USB_XFERS*DMA_TIMES_EACH_TRANSFER*CUR_HS_EPIN_MAXPACKET_SIZE*MAX_CHANNEL_NUM);
	prm->rbuf = g_hs_epin_rbuf;

	return 0;

err:
	usb_free_all_descriptors(fn);
	return -EINVAL;
}

static void afunc_free_inst(struct usb_function_instance *f)
{
	struct f_uac2_opts *opts;

	opts = container_of(f, struct f_uac2_opts, func_inst);
	memset(opts, 0, sizeof(*opts));

}

static void afunc_free(struct usb_function *f)
{
	struct audio_dev *agdev;
	struct f_uac2_opts *opts;

	agdev = func_to_agdev(f);
	opts = container_of(f->fi, struct f_uac2_opts, func_inst);
	memset(agdev, 0, sizeof(*agdev));
	--opts->refcnt;
}

static void afunc_unbind(struct usb_configuration *c, struct usb_function *f)
{
	struct audio_dev *agdev = func_to_agdev(f);
	struct uac2_rtd_params *prm;

	prm = &agdev->uac2.p_prm;
	memset(prm->rbuf,0,USB_XFERS*DMA_TIMES_EACH_TRANSFER*CUR_HS_EPIN_MAXPACKET_SIZE*MAX_CHANNEL_NUM);

	prm = &agdev->uac2.c_prm;
	memset(prm->rbuf,0,USB_XFERS*CUR_HS_EPOUT_MAXPACKET_SIZE);
	usb_free_all_descriptors(f);
}

extern volatile bool using_sof;
static int
afunc_set_alt(struct usb_function *fn, unsigned intf, unsigned alt)
{
	struct usb_composite_dev *cdev = fn->config->cdev;
	struct audio_dev *agdev = func_to_agdev(fn);
	struct snd_uac2_chip *uac2 = &agdev->uac2;
	struct usb_gadget *gadget = cdev->gadget;
	struct usb_request *req;
	struct usb_ep *ep;
	struct uac2_rtd_params *prm;
	int req_len, i;

	/* No i/f has more than 2 alt settings */
	if (alt > 1) {
		DBG("%s:%d Error!\n", __func__, __LINE__);
		return -EINVAL;
	}

	if (intf == agdev->ac_intf) {
		/* Control I/f has only 1 AltSetting - 0 */
		if (alt) {
			DBG("%s:%d Error!\n", __func__, __LINE__);
			return -EINVAL;
		}
		return 0;
	}

    if (intf == agdev->as_in_intf)
    {
        if (1 == alt)
        {
            our_callback_ops.state |= (1<<UAC2_RECORD_STATE_BIT);
            if (our_callback_ops.callback_ops.notify_callback)
                our_callback_ops.callback_ops.notify_callback(our_callback_ops.state);
        }
        else if (0 == alt)
        {
            our_callback_ops.state &= ~(1<<UAC2_RECORD_STATE_BIT);
            if (our_callback_ops.callback_ops.notify_callback)
                our_callback_ops.callback_ops.notify_callback(our_callback_ops.state);
        }
    }
    else if (intf == agdev->as_out_intf)
    {
        if (1 == alt)
        {
            our_callback_ops.state |= (1<<UAC2_PLAYBACK_STATE_BIT);
            if (our_callback_ops.callback_ops.notify_callback)
                our_callback_ops.callback_ops.notify_callback(our_callback_ops.state);
        }
        else if (0 == alt)
        {
            our_callback_ops.state &= ~(1<<UAC2_PLAYBACK_STATE_BIT);
            if (our_callback_ops.callback_ops.notify_callback)
                our_callback_ops.callback_ops.notify_callback(our_callback_ops.state);
        }
    }

	if (intf == agdev->as_out_intf) {
		ep = agdev->out_ep;
		prm = &uac2->c_prm;
		config_ep_by_speed(gadget, fn, ep);
		agdev->as_out_alt = alt;
		req_len = prm->max_psize;
	} else if (intf == agdev->as_in_intf) {
		struct f_uac2_opts *opts = agdev_to_uac2_opts(agdev);
		unsigned int factor, rate;
		struct usb_endpoint_descriptor *ep_desc;

		ep = agdev->in_ep;
		prm = &uac2->p_prm;
		config_ep_by_speed(gadget, fn, ep);
		agdev->as_in_alt = alt;

		/* pre-calculate the playback endpoint's interval */
		if (gadget->speed == USB_SPEED_FULL) {
			ep_desc = &fs_epin_desc;
			factor = 1000;
		} else {
			ep_desc = &hs_epin_desc;
			factor = 8000;
		}

		/* pre-compute some values for iso_complete() */
		uac2->p_framesize = opts->p_ssize *
				    num_channels(opts->p_chmask);
		rate = opts->p_srate * uac2->p_framesize;
		uac2->p_interval = factor / (1 << (ep_desc->bInterval - 1));
		uac2->p_pktsize = min_t(unsigned int, rate / uac2->p_interval,
					prm->max_psize);

		if (uac2->p_pktsize < prm->max_psize)
			uac2->p_pktsize_residue = rate % uac2->p_interval;
		else
			uac2->p_pktsize_residue = 0;

		req_len = uac2->p_pktsize;
		uac2->p_residue = 0;
	} else {
		DBG( "%s:%d Error!\n", __func__, __LINE__);
		return -EINVAL;
	}

	if (alt == 0) {
		play_start = false;
		free_ep(prm, ep);
		return 0;
	}

	prm->ep_enabled = true;
	if (intf == agdev->as_in_intf && prm == &uac2->p_prm)
        AudioBuffConsumeStart(our_callback_ops.callback_ops.ain_buff_handle); 

	usb_ep_enable(ep);

	for (i = 0; i < USB_XFERS; i++) {
		if (!prm->ureq[i].req) {
			req = usb_ep_alloc_request(ep);
			if (req == NULL)
				return -ENOMEM;

			prm->ureq[i].req = req;
			prm->ureq[i].pp = prm;
			//printf("prm(%p)->ureq[i] %p \n",prm,&prm->ureq[i]);

			req->zero = 0;
			req->context = &prm->ureq[i];
			req->length = req_len;
			req->complete = agdev_iso_complete;
			req->orig_buf = (void *)((int)prm->rbuf + i * prm->max_psize);
			req->buf = AudioBuffProduce(our_callback_ops.callback_ops.aout_buff_handle,NULL,0);
			DBG("afunc_set_alt req->buf %p req->orig_buf %p\n",req->buf,req->orig_buf);
		}

		if (usb_ep_queue(ep, prm->ureq[i].req))
			DBG("%s:%d Error!\n", __func__, __LINE__);
	}

	if (intf == agdev->as_in_intf) {
		using_sof = true;
		DBG("afunc_set_alt using_sof %d\n",using_sof);
	}
	return 0;
}

static int
afunc_get_alt(struct usb_function *fn, unsigned intf)
{
	struct audio_dev *agdev = func_to_agdev(fn);

	if (intf == agdev->ac_intf)
		return agdev->ac_alt;
	else if (intf == agdev->as_out_intf)
		return agdev->as_out_alt;
	else if (intf == agdev->as_in_intf)
		return agdev->as_in_alt;
	else
		DBG(
			"%s:%d Invalid Interface %d!\n",
			__func__, __LINE__, intf);

	return -EINVAL;
}

static void
afunc_disable(struct usb_function *fn)
{
	struct audio_dev *agdev = func_to_agdev(fn);
	struct snd_uac2_chip *uac2 = &agdev->uac2;

	free_ep(&uac2->p_prm, agdev->in_ep);
	agdev->as_in_alt = 0;

	free_ep(&uac2->c_prm, agdev->out_ep);
	agdev->as_out_alt = 0;
}

static int
in_rq_cur(struct usb_function *fn, const struct usb_ctrlrequest *cr)
{
	struct usb_request *req = fn->config->cdev->req;
	struct audio_dev *agdev = func_to_agdev(fn);
	struct f_uac2_opts *opts;
	u16 w_length = le16_to_cpu(cr->wLength);
	u16 w_index = le16_to_cpu(cr->wIndex);
	u16 w_value = le16_to_cpu(cr->wValue);
	u8 channel_num = w_index & 0xff;
	u8 entity_id = (w_index >> 8) & 0xff;
	u8 control_selector = w_value >> 8;
	int value = -EOPNOTSUPP;
	int p_srate, c_srate;

	opts = agdev_to_uac2_opts(agdev);
	p_srate = opts->p_srate;
	c_srate = opts->c_srate;

	if (control_selector == UAC2_CS_CONTROL_SAM_FREQ) {
		struct cntrl_cur_lay3 c;
		memset(&c, 0, sizeof(struct cntrl_cur_lay3));

		if (entity_id == USB_IN_CLK_ID)
			c.dCUR = p_srate;
		else if (entity_id == USB_OUT_CLK_ID)
			c.dCUR = c_srate;

		value = min_t(unsigned, w_length, sizeof c);
		memcpy(req->buf, &c, value);
		DBG("host get sample freq c.dCUR(%d) hehe\n",c.dCUR);
	} else if (control_selector == UAC2_CS_CONTROL_CLOCK_VALID) {
		*(u8 *)req->buf = 1;
		value = min_t(unsigned, w_length, 1);
	} else {
		DBG(
			"%s:%d control_selector=%d TODO!\n",
			__func__, __LINE__, control_selector);
	}

    switch (entity_id) {
    case USB_OUT_CLK_ID:
    case USB_IN_CLK_ID:
        if (control_selector == UAC2_CS_CONTROL_SAM_FREQ) {
            struct cntrl_cur_lay3 c;
            memset(&c, 0, sizeof(struct cntrl_cur_lay3));

            if (entity_id == USB_IN_CLK_ID)
                c.dCUR = p_srate;
            else if (entity_id == USB_OUT_CLK_ID)
                c.dCUR = c_srate;

            value = min_t(unsigned, w_length, sizeof c);
            memcpy(req->buf, &c, value);
        } else if (control_selector == UAC2_CS_CONTROL_CLOCK_VALID) {
            *(u8 *)req->buf = 1;
            value = min_t(unsigned, w_length, 1);
        } else {
            DBG(
                    "%s:%d control_selector=%d TODO!\n",
                    __func__, __LINE__, control_selector);
        }
        break;
    case FEATURE_UNIT_ID:
        if (control_selector == UAC_FU_MUTE) {
            struct cntrl_cur_lay1 c;

            if (channel_num == 0) {
                c.bCUR = cur_mute;
            } else {
                c.bCUR = cur_mute;
                printk ("pc want know a sigle chanle's current mute control, CN : %d\n", channel_num);
            }

            value = min_t(unsigned, w_length, sizeof c);
            memcpy (req->buf, &c, value);
        } else if (control_selector == UAC_FU_VOLUME) {
            struct cntrl_cur_lay2 c;

            if (channel_num == 0) {
                c.wCUR = cur_volume;
            } else {
                c.wCUR = cur_volume;
                printk ("pc want know a sigle chanle's current volume control, CN : %d\n", channel_num);
            }

            value = min_t(unsigned, w_length, sizeof c);
            memcpy (req->buf, &c, value);
        } else {
            DBG(
                    "%s:%d control_selector=%d TODO!\n",
                    __func__, __LINE__, control_selector);
        }
        break;
    default :
            DBG(
                    "%s:%d entity id = %d TODO!\n",
                    __func__, __LINE__, entity_id);
        break;
    }

	return value;
}

static int
in_rq_range(struct usb_function *fn, const struct usb_ctrlrequest *cr)
{
	struct usb_request *req = fn->config->cdev->req;
	struct audio_dev *agdev = func_to_agdev(fn);
	struct f_uac2_opts *opts;
	u16 w_length = le16_to_cpu(cr->wLength);
	u16 w_index = le16_to_cpu(cr->wIndex);
	u16 w_value = le16_to_cpu(cr->wValue);
	u8 entity_id = (w_index >> 8) & 0xff;
	u8 channel_num = w_index & 0xff;
	u8 control_selector = w_value >> 8;
	struct cntrl_range_lay3 r;
	int value = -EOPNOTSUPP;
	int p_srate, c_srate;

	opts = agdev_to_uac2_opts(agdev);
	p_srate = opts->p_srate;
	c_srate = opts->c_srate;

    switch (entity_id) {
    case USB_OUT_CLK_ID:
    case USB_IN_CLK_ID:
        if (control_selector == UAC2_CS_CONTROL_SAM_FREQ) {
            if (entity_id == USB_IN_CLK_ID)
                r.dMIN = p_srate;
            else if (entity_id == USB_OUT_CLK_ID)
                r.dMIN = c_srate;
            else
                return -EOPNOTSUPP;

            r.dMAX = r.dMIN;
            r.dRES = 0;
            r.wNumSubRanges = 1;

            value = min_t(unsigned, w_length, sizeof r);
            memcpy(req->buf, &r, value);
        } else {
            DBG(
                    "%s:%d control_selector=%d TODO!\n",
                    __func__, __LINE__, control_selector);
        }
        break;
//static int vol_level[20] = {0,2,3,4,6,8,11,16,23,32,45,64,91,128,181,256,362,512,724,1023};
    case FEATURE_UNIT_ID:
        if (control_selector == UAC_FU_MUTE)
            return -EOPNOTSUPP;
        else if (control_selector == UAC_FU_VOLUME) {
            struct cntrl_range_lay2 c;

            if (channel_num == 0) {
                c.wNumSubRanges = 1;
                c.wMIN = 0x0000;
                c.wMAX = 0x2000;
                c.wRES = 0x100;
            } else {
                c.wNumSubRanges = 1;
                c.wMIN = 0x0000;
                c.wMAX = 0x2000;
                c.wRES = 0x100;
                printk ("pc want know a sigle chanle's range volume control, CN : %d\n", channel_num);
            }

            value = min_t(unsigned, w_length, sizeof c);
            memcpy (req->buf, &c, value);
        } else {
            DBG(
                    "%s:%d control_selector=%d TODO!\n",
                    __func__, __LINE__, control_selector);
        }
        break;
    default :
        break;
    }

	return value;
}

static int
ac_rq_in(struct usb_function *fn, const struct usb_ctrlrequest *cr)
{
	if (cr->bRequest == UAC2_CS_CUR)
		return in_rq_cur(fn, cr);
	else if (cr->bRequest == UAC2_CS_RANGE)
		return in_rq_range(fn, cr);
	else
		return -EOPNOTSUPP;
}

static int
out_rq_cur(struct usb_function *fn, const struct usb_ctrlrequest *cr)
{
    u16 w_length = le16_to_cpu(cr->wLength);
    u16 w_value = le16_to_cpu(cr->wValue);
    u16 w_index = le16_to_cpu(cr->wIndex);
    u8 control_selector = w_value >> 8;
    u8 entity_id = (w_index >> 8) & 0xff;
    int value = -EOPNOTSUPP;

    struct usb_composite_dev *cdev = fn->config->cdev;
    struct usb_request *req = cdev->req;

    DBG ("%s, host want [ Set ] Cur Param [ID : %d], req : %p\n", __func__, entity_id, req);

    req->complete = agout_ep_complete;

    switch (entity_id) {
    case USB_OUT_CLK_ID:
    case USB_IN_CLK_ID:
        if (control_selector == UAC2_CS_CONTROL_SAM_FREQ)
        {
            value = w_length;
			DBG("host support sample freq............\n");
        }
        break;
    case FEATURE_UNIT_ID:
        if (control_selector == UAC_FU_MUTE) {
            req->stream_id= UAC_FU_MUTE;
            value = w_length;
        } else if (control_selector == UAC_FU_VOLUME) {
            req->stream_id = UAC_FU_VOLUME;
            value = w_length;
        } else {
            DBG(
                    "%s:%d control_selector=%d TODO!\n",
                    __func__, __LINE__, control_selector);
        }
		break;
    default :
        break;
    }

    return value;
}

static int
out_rq_range(struct usb_function *fn, const struct usb_ctrlrequest *cr)
{
    DBG ("%s, host want Set Range Param\n", __func__);
    return -EOPNOTSUPP;
}

static int
ac_rq_out(struct usb_function *fn, const struct usb_ctrlrequest *cr)
{
    if (cr->bRequest == UAC2_CS_CUR)
        return out_rq_cur(fn, cr);
    else if (cr->bRequest == UAC2_CS_RANGE)
        return out_rq_range(fn, cr);
    else
        return -EOPNOTSUPP;
}

static int
setup_rq_inf(struct usb_function *fn, const struct usb_ctrlrequest *cr)
{
	struct audio_dev *agdev = func_to_agdev(fn);
	u16 w_index = le16_to_cpu(cr->wIndex);
	u8 intf = w_index & 0xff;

	if (intf != agdev->ac_intf) {
		DBG(
			"%s:%d Error!\n", __func__, __LINE__);
		return -EOPNOTSUPP;
	}

	if (cr->bRequestType & USB_DIR_IN)
		return ac_rq_in(fn, cr);
	else if (cr->bRequest == UAC2_CS_CUR)
		return ac_rq_out(fn, cr);

	return -EOPNOTSUPP;
}

static int
afunc_setup(struct usb_function *fn, const struct usb_ctrlrequest *cr)
{
	struct usb_composite_dev *cdev = fn->config->cdev;
	struct usb_request *req = cdev->req;
	u16 w_length = le16_to_cpu(cr->wLength);
	int value = -EOPNOTSUPP;

	/* Only Class specific requests are supposed to reach here */
	if ((cr->bRequestType & USB_TYPE_MASK) != USB_TYPE_CLASS)
		return -EOPNOTSUPP;

	if ((cr->bRequestType & USB_RECIP_MASK) == USB_RECIP_INTERFACE)
		value = setup_rq_inf(fn, cr);
	else
		DBG("%s:%d Error!\n", __func__, __LINE__);

	if (value >= 0) {
		req->length = value;
		req->zero = value < w_length;
		value = usb_ep_queue(cdev->gadget->ep0, req);
		if (value < 0) {
			DBG("%s:%d Error!\n", __func__, __LINE__);
			req->status = 0;
		}
	}
	play_start = true;

	return value;
}

static struct usb_function_instance *afunc_alloc_inst(void)
{
	struct f_uac2_opts *opts;

	opts = &g_opts;
	memset(opts, 0, sizeof(*opts));

	opts->func_inst.free_func_inst = afunc_free_inst;

	opts->p_chmask = UAC2_DEF_PCHMASK;
	opts->p_srate = UAC2_DEF_PSRATE;
	opts->p_ssize = UAC2_DEF_PSSIZE;
	opts->c_chmask = UAC2_DEF_CCHMASK;
	opts->c_srate = UAC2_DEF_CSRATE;
	opts->c_ssize = UAC2_DEF_CSSIZE;
	DBG("afunc_alloc_inst p_srate %d\n",opts->p_srate);
	return &opts->func_inst;
}

static struct usb_function *afunc_alloc(struct usb_function_instance *fi)
{
	struct audio_dev *agdev;
	struct f_uac2_opts *opts;

	agdev = &g_agdev;
	memset(agdev, 0, sizeof(*agdev));

	opts = container_of(fi, struct f_uac2_opts, func_inst);
	++opts->refcnt;


	agdev->func.name = "uac2_func";
	agdev->func.bind = afunc_bind;
	agdev->func.unbind = afunc_unbind;
	agdev->func.set_alt = afunc_set_alt;
	agdev->func.get_alt = afunc_get_alt;
	agdev->func.disable = afunc_disable;
	agdev->func.setup = afunc_setup;
	agdev->func.free_func = afunc_free;

	return &agdev->func;
}

static struct usb_function_driver uac2_func = {
	.name = "uac2",
	.alloc_inst = afunc_alloc_inst,
	.alloc_func = afunc_alloc,

};

static int  uac2_mod_init(void)
{
	return usb_function_register(&uac2_func);
}

static int  uac2_mod_uninit(void)
{
	usb_function_unregister(&uac2_func);
	return 0;
}

int audio_do_config(struct usb_configuration *c)
{
	int status;

	f_uac2 = usb_get_function(fi_uac2);

	status = usb_add_function(c, f_uac2);
	if (status < 0) {
		usb_put_function(f_uac2);
		return status;
	}

	return 0;
}

unsigned int Uac2GetState(void)
{
	if (our_callback_ops.callback_ops.notify_callback)
	{
		return our_callback_ops.state;
	}
	else
		return 0;
}

int audio_bind(struct usb_composite_dev *cdev)
{
	struct f_uac2_opts	*uac2_opts;
	fi_uac2 = usb_get_function_instance("uac2");

	uac2_opts = container_of(fi_uac2, struct f_uac2_opts, func_inst);
	uac2_opts->p_chmask = p_chmask;
	uac2_opts->p_srate = p_srate;
	uac2_opts->p_ssize = p_ssize;
	uac2_opts->c_chmask = c_chmask;
	uac2_opts->c_srate = c_srate;
	uac2_opts->c_ssize = c_ssize;

	DBG("%s, version: %s p_srate %d\n", DRIVER_DESC, DRIVER_VERSION,uac2_opts->p_srate);
	return 0;
}

int audio_unbind(struct usb_composite_dev *cdev)
{
	if (f_uac2)
		usb_put_function(f_uac2);
	
	if (fi_uac2)
		usb_put_function_instance(fi_uac2);

	return 0;
}

int Uac2Init_impl(const UAC2_CHANNEL_CONFIG *audio_in_config,
             const UAC2_CHANNEL_CONFIG *audio_out_config,
             const UAC2_DEVICE_DESCRIPTION *device_description,
             const UAC2_CALLBACKS *callbacks,
             void *private_data)
{
	int ret;
	ret = uac2_mod_init();
	if (ret < 0)
	{
		return ret;
	}

	c_chmask = audio_out_config->channel_mask;
	c_srate = audio_out_config->sample_rate;

	p_chmask = audio_in_config->channel_mask;
	p_srate = audio_in_config->sample_rate;

	our_callback_ops.callback_ops = *callbacks;
	our_callback_ops.private_data = private_data;

	return 0;
}

int Uac2Done_impl(void)
{
	uac2_mod_uninit();
	return 0;
}

