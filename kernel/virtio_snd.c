#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "virtio.h"

#define R(r) ((volatile uint32 *)(VIRTIO1 + (r)))

#define VIRTIO_SND_D_OUTPUT         0
#define VIRTIO_SND_R_PCM_SET_PARAMS 0x0101
#define VIRTIO_SND_R_PCM_PREPARE    0x0102
#define VIRTIO_SND_R_PCM_START      0x0104
#define VIRTIO_SND_R_PCM_STOP       0x0105

#define VIRTIO_SND_PCM_FMT_S16    5
#define VIRTIO_SND_PCM_RATE_44100 6

#define CTL_Q 0
#define EVT_Q 1
#define TX_Q  2
#define RX_Q  3

#define SND_NUM 8

struct virtio_snd_hdr {
  uint32 code;
};

struct virtio_snd_query_info {
  struct virtio_snd_hdr hdr;
  uint32 start_id;
  uint32 count;
  uint32 size;
};

struct virtio_snd_pcm_set_params {
  struct virtio_snd_hdr hdr;
  uint32 stream_id;
  uint32 buffer_bytes;
  uint32 period_bytes;
  uint32 features;
  uint8 channels;
  uint8 format;
  uint8 rate;
  uint8 padding;
};

struct virtio_snd_pcm_hdr {
  struct virtio_snd_hdr hdr;
  uint32 stream_id;
};

struct virtio_snd_xfer {
  uint32 stream_id;
};

struct virtio_snd_status {
  uint32 status;
  uint32 latency_bytes;
};

static struct {
  struct virtq_desc *ctl_desc;
  struct virtq_avail *ctl_avail;
  struct virtq_used *ctl_used;

  struct virtq_desc *evt_desc;
  struct virtq_avail *evt_avail;
  struct virtq_used *evt_used;

  struct virtq_desc *tx_desc;
  struct virtq_avail *tx_avail;
  struct virtq_used *tx_used;

  struct virtq_desc *rx_desc;
  struct virtq_avail *rx_avail;
  struct virtq_used *rx_used;

  uint16 ctl_used_idx;
  uint16 tx_used_idx;

  struct spinlock lock;
  int ready;
} snd;

#define SAMPLE_RATE  44100
#define NUM_CHANNELS 2
#define BEEP_FRAMES  (SAMPLE_RATE / 2)
static short beep_buf[BEEP_FRAMES * NUM_CHANNELS];

static void
gen_sine(int freq)
{
  int samples_per_period = SAMPLE_RATE / freq;
  for (int i = 0; i < BEEP_FRAMES; i++) {
    int pos = i % samples_per_period;
    int half = samples_per_period / 2;
    short val = (pos < half) ? 16000 : -16000;
    beep_buf[i * NUM_CHANNELS] = val;
    beep_buf[i * NUM_CHANNELS + 1] = val;
  }
}

static void
init_queue(int qn, struct virtq_desc **desc, struct virtq_avail **avail,
           struct virtq_used **used)
{
  *R(VIRTIO_MMIO_QUEUE_SEL) = qn;
  if (*R(VIRTIO_MMIO_QUEUE_READY))
    panic("virtio_snd queue should not be ready");
  uint32 max = *R(VIRTIO_MMIO_QUEUE_NUM_MAX);
  if (max == 0)
    panic("virtio_snd has no queue");
  if (max < SND_NUM)
    panic("virtio_snd max queue too short");

  *desc = kalloc();
  *avail = kalloc();
  *used = kalloc();
  if (!*desc || !*avail || !*used)
    panic("virtio_snd kalloc");
  memset(*desc, 0, PGSIZE);
  memset(*avail, 0, PGSIZE);
  memset(*used, 0, PGSIZE);

  *R(VIRTIO_MMIO_QUEUE_NUM) = SND_NUM;
  *R(VIRTIO_MMIO_QUEUE_DESC_LOW) = (uint64)*desc;
  *R(VIRTIO_MMIO_QUEUE_DESC_HIGH) = (uint64)*desc >> 32;
  *R(VIRTIO_MMIO_DRIVER_DESC_LOW) = (uint64)*avail;
  *R(VIRTIO_MMIO_DRIVER_DESC_HIGH) = (uint64)*avail >> 32;
  *R(VIRTIO_MMIO_DEVICE_DESC_LOW) = (uint64)*used;
  *R(VIRTIO_MMIO_DEVICE_DESC_HIGH) = (uint64)*used >> 32;
  *R(VIRTIO_MMIO_QUEUE_READY) = 0x1;
}

static volatile struct virtio_snd_hdr ctl_resp;
static struct virtio_snd_pcm_set_params set_params_req;
static struct virtio_snd_pcm_hdr pcm_req;

static void
ctl_send(void *req, uint32 req_len)
{
  ctl_resp.code = 0xffffffff;

  snd.ctl_desc[0].addr = (uint64)req;
  snd.ctl_desc[0].len = req_len;
  snd.ctl_desc[0].flags = VRING_DESC_F_NEXT;
  snd.ctl_desc[0].next = 1;

  snd.ctl_desc[1].addr = (uint64)&ctl_resp;
  snd.ctl_desc[1].len = sizeof(ctl_resp);
  snd.ctl_desc[1].flags = VRING_DESC_F_WRITE;
  snd.ctl_desc[1].next = 0;

  snd.ctl_avail->ring[snd.ctl_avail->idx % SND_NUM] = 0;
  __sync_synchronize();
  snd.ctl_avail->idx += 1;
  __sync_synchronize();

  *R(VIRTIO_MMIO_QUEUE_NOTIFY) = CTL_Q;

  printk("virtio_snd: ctl_send notify done, polling (used=%d, expected=%d)\n",
         snd.ctl_used->idx, snd.ctl_used_idx);

  // poll for completion
  while (snd.ctl_used->idx == snd.ctl_used_idx)
    ;
  snd.ctl_used_idx += 1;
  __sync_synchronize();
}

static struct virtio_snd_xfer tx_hdr;
static struct virtio_snd_status tx_status;

void
virtio_snd_init(void)
{
  uint32 status = 0;

  initlock(&snd.lock, "virtio_snd");

  if (*R(VIRTIO_MMIO_MAGIC_VALUE) != 0x74726976 ||
      *R(VIRTIO_MMIO_VERSION) != 2 || *R(VIRTIO_MMIO_DEVICE_ID) != 25 ||
      *R(VIRTIO_MMIO_VENDOR_ID) != 0x554d4551) {
    // no sound device present
    snd.ready = 0;
    return;
  }

  *R(VIRTIO_MMIO_STATUS) = status;

  status |= VIRTIO_CONFIG_S_ACKNOWLEDGE;
  *R(VIRTIO_MMIO_STATUS) = status;

  status |= VIRTIO_CONFIG_S_DRIVER;
  *R(VIRTIO_MMIO_STATUS) = status;

  uint64 features = *R(VIRTIO_MMIO_DEVICE_FEATURES);
  features &= ~(1 << VIRTIO_RING_F_EVENT_IDX);
  features &= ~(1 << VIRTIO_RING_F_INDIRECT_DESC);
  *R(VIRTIO_MMIO_DRIVER_FEATURES) = features;

  status |= VIRTIO_CONFIG_S_FEATURES_OK;
  *R(VIRTIO_MMIO_STATUS) = status;

  status = *R(VIRTIO_MMIO_STATUS);
  if (!(status & VIRTIO_CONFIG_S_FEATURES_OK))
    panic("virtio_snd FEATURES_OK unset");

  init_queue(CTL_Q, &snd.ctl_desc, &snd.ctl_avail, &snd.ctl_used);
  init_queue(EVT_Q, &snd.evt_desc, &snd.evt_avail, &snd.evt_used);
  init_queue(TX_Q, &snd.tx_desc, &snd.tx_avail, &snd.tx_used);
  init_queue(RX_Q, &snd.rx_desc, &snd.rx_avail, &snd.rx_used);

  status |= VIRTIO_CONFIG_S_DRIVER_OK;
  *R(VIRTIO_MMIO_STATUS) = status;

  gen_sine(440);

  snd.ready = 1;
  printk("virtio_snd: ready (device_id=%d)\n", *R(VIRTIO_MMIO_DEVICE_ID));
}

void
virtio_snd_beep(void)
{
  if (!snd.ready)
    return;

  acquire(&snd.lock);

  printk("virtio_snd: beep called\n");

  // set params
  set_params_req.hdr.code = VIRTIO_SND_R_PCM_SET_PARAMS;
  set_params_req.stream_id = 0;
  set_params_req.buffer_bytes = sizeof(beep_buf);
  set_params_req.period_bytes = sizeof(beep_buf);
  set_params_req.features = 0;
  set_params_req.channels = (uint8)NUM_CHANNELS;
  set_params_req.format = (uint8)VIRTIO_SND_PCM_FMT_S16;
  set_params_req.rate = (uint8)VIRTIO_SND_PCM_RATE_44100;
  set_params_req.padding = 0;
  ctl_send(&set_params_req, sizeof(set_params_req));

  printk("virtio_snd: set_params done (resp=%d)\n", ctl_resp.code);

  // prepare
  pcm_req.hdr.code = VIRTIO_SND_R_PCM_PREPARE;
  pcm_req.stream_id = 0;
  ctl_send(&pcm_req, sizeof(pcm_req));

  printk("virtio_snd: prepare done (resp=%d)\n", ctl_resp.code);

  // start the stream
  pcm_req.hdr.code = VIRTIO_SND_R_PCM_START;
  pcm_req.stream_id = 0;
  ctl_send(&pcm_req, sizeof(pcm_req));

  // send PCM data on tx queue
  tx_hdr.stream_id = 0;

  snd.tx_desc[0].addr = (uint64)&tx_hdr;
  snd.tx_desc[0].len = sizeof(tx_hdr);
  snd.tx_desc[0].flags = VRING_DESC_F_NEXT;
  snd.tx_desc[0].next = 1;

  snd.tx_desc[1].addr = (uint64)beep_buf;
  snd.tx_desc[1].len = sizeof(beep_buf);
  snd.tx_desc[1].flags = VRING_DESC_F_NEXT;
  snd.tx_desc[1].next = 2;

  snd.tx_desc[2].addr = (uint64)&tx_status;
  snd.tx_desc[2].len = sizeof(tx_status);
  snd.tx_desc[2].flags = VRING_DESC_F_WRITE;
  snd.tx_desc[2].next = 0;

  snd.tx_avail->ring[snd.tx_avail->idx % SND_NUM] = 0;
  __sync_synchronize();
  snd.tx_avail->idx += 1;
  __sync_synchronize();

  *R(VIRTIO_MMIO_QUEUE_NOTIFY) = TX_Q;

  printk("virtio_snd: tx submitted, waiting...\n");

  // wait for playback to complete, check for kill
  while (snd.tx_used->idx == snd.tx_used_idx) {
    if (killed(myproc()))
      break;
  }
  snd.tx_used_idx += 1;

  // stop the stream
  pcm_req.hdr.code = VIRTIO_SND_R_PCM_STOP;
  pcm_req.stream_id = 0;
  ctl_send(&pcm_req, sizeof(pcm_req));

  release(&snd.lock);
}

void
virtio_snd_intr(void)
{
  *R(VIRTIO_MMIO_INTERRUPT_ACK) = *R(VIRTIO_MMIO_INTERRUPT_STATUS) & 0x3;
}
