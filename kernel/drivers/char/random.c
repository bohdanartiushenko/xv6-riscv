#include "types.h"
#include "param.h"
#include "riscv.h"
#include "defs.h"
#include "memlayout.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"
#include "proc.h"
#include "virtio.h"

#define R(r) ((volatile uint32 *)(VIRTIO_RNG + (r)))
#define RNG_NUM 8

static struct {
  struct virtq_desc *desc;
  struct virtq_avail *avail;
  struct virtq_used *used;
  uint16 used_idx;
  int ready;
} rng;

static char *rng_buf;

static void
rng_fill(char *dst, int n)
{
  if (!rng.ready)
    return;

  int toget = n < 64 ? n : 64;

  rng.desc[0].addr = (uint64)rng_buf;
  rng.desc[0].len = toget;
  rng.desc[0].flags = VRING_DESC_F_WRITE;
  rng.desc[0].next = 0;

  rng.avail->ring[rng.avail->idx % RNG_NUM] = 0;
  __sync_synchronize();
  rng.avail->idx += 1;
  __sync_synchronize();

  *R(VIRTIO_MMIO_QUEUE_NOTIFY) = 0;

  while (*(volatile uint16 *)&rng.used->idx == rng.used_idx)
    ;
  rng.used_idx += 1;
  __sync_synchronize();

  memmove(dst, rng_buf, toget);
}

static int
randomread(int user_dst, uint64 dst, int n)
{
  char buf[64];
  for (int i = 0; i < n; i += sizeof(buf)) {
    int chunk = n - i < (int)sizeof(buf) ? n - i : (int)sizeof(buf);
    if (rng.ready)
      rng_fill(buf, chunk);
    else
      for (int j = 0; j < chunk; j++)
        buf[j] = (char)(r_time() >> j);
    if (either_copyout(user_dst, dst + i, buf, chunk) == -1)
      return -1;
  }
  return n;
}

static int
randomwrite(int user_src, uint64 src, int n)
{
  return n;
}

void
randominit(void)
{
  uint32 status = 0;

  if (*R(VIRTIO_MMIO_MAGIC_VALUE) != 0x74726976 ||
      *R(VIRTIO_MMIO_VERSION) != 2 || *R(VIRTIO_MMIO_DEVICE_ID) != 4 ||
      *R(VIRTIO_MMIO_VENDOR_ID) != 0x554d4551) {
    rng.ready = 0;
    goto reg;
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
  if (!(*R(VIRTIO_MMIO_STATUS) & VIRTIO_CONFIG_S_FEATURES_OK))
    panic("virtio_rng FEATURES_OK");

  *R(VIRTIO_MMIO_QUEUE_SEL) = 0;
  if (*R(VIRTIO_MMIO_QUEUE_READY))
    panic("virtio_rng queue ready");
  uint32 max = *R(VIRTIO_MMIO_QUEUE_NUM_MAX);
  if (max == 0 || max < RNG_NUM)
    panic("virtio_rng queue");

  rng.desc = kalloc();
  rng.avail = kalloc();
  rng.used = kalloc();
  if (!rng.desc || !rng.avail || !rng.used)
    panic("virtio_rng kalloc");
  memset(rng.desc, 0, PGSIZE);
  memset(rng.avail, 0, PGSIZE);
  memset(rng.used, 0, PGSIZE);

  *R(VIRTIO_MMIO_QUEUE_NUM) = RNG_NUM;
  *R(VIRTIO_MMIO_QUEUE_DESC_LOW) = (uint64)rng.desc;
  *R(VIRTIO_MMIO_QUEUE_DESC_HIGH) = (uint64)rng.desc >> 32;
  *R(VIRTIO_MMIO_DRIVER_DESC_LOW) = (uint64)rng.avail;
  *R(VIRTIO_MMIO_DRIVER_DESC_HIGH) = (uint64)rng.avail >> 32;
  *R(VIRTIO_MMIO_DEVICE_DESC_LOW) = (uint64)rng.used;
  *R(VIRTIO_MMIO_DEVICE_DESC_HIGH) = (uint64)rng.used >> 32;
  *R(VIRTIO_MMIO_QUEUE_READY) = 0x1;

  status |= VIRTIO_CONFIG_S_DRIVER_OK;
  *R(VIRTIO_MMIO_STATUS) = status;

  rng_buf = kalloc();
  if (!rng_buf)
    panic("virtio_rng buf");
  memset(rng_buf, 0, PGSIZE);

  rng.ready = 1;

reg:
  devsw[RANDOM].read = randomread;
  devsw[RANDOM].write = randomwrite;
}
