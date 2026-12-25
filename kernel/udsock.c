#include "types.h"
#include "param.h"
#include "riscv.h"
#include "defs.h"
#include "spinlock.h"
#include "proc.h"

#define NSOCK        8
#define SOCK_NAMELEN 32
#define SOCK_MSGMAX  512
#define SOCK_QLEN    4

struct msg {
  char data[SOCK_MSGMAX];
  int len;
};

struct udsock {
  struct spinlock lock;
  int used;
  char name[SOCK_NAMELEN];
  struct msg queue[SOCK_QLEN];
  int head;
  int tail;
  int count;
};

static struct udsock socks[NSOCK];

void
udsockinit(void)
{
  for (int i = 0; i < NSOCK; i++)
    initlock(&socks[i].lock, "udsock");
}

static struct udsock *
find_sock(char *name)
{
  for (int i = 0; i < NSOCK; i++) {
    if (socks[i].used && strncmp(socks[i].name, name, SOCK_NAMELEN) == 0)
      return &socks[i];
  }
  return 0;
}

uint64
sys_socket(void)
{
  // Returns a socket id. For simplicity, allocate an unbound slot.
  for (int i = 0; i < NSOCK; i++) {
    acquire(&socks[i].lock);
    if (!socks[i].used) {
      socks[i].used = 1;
      socks[i].name[0] = 0;
      socks[i].head = 0;
      socks[i].tail = 0;
      socks[i].count = 0;
      release(&socks[i].lock);
      return i;
    }
    release(&socks[i].lock);
  }
  return -1;
}

uint64
sys_bind(void)
{
  int id;
  char name[SOCK_NAMELEN];

  argint(0, &id);
  if (argstr(1, name, SOCK_NAMELEN) < 0)
    return -1;
  if (id < 0 || id >= NSOCK)
    return -1;

  acquire(&socks[id].lock);
  if (!socks[id].used) {
    release(&socks[id].lock);
    return -1;
  }
  strncpy(socks[id].name, name, SOCK_NAMELEN);
  release(&socks[id].lock);
  return 0;
}

uint64
sys_sendto(void)
{
  int id;
  uint64 buf;
  int len;
  char dest[SOCK_NAMELEN];

  argint(0, &id);
  argaddr(1, &buf);
  argint(2, &len);
  if (argstr(3, dest, SOCK_NAMELEN) < 0)
    return -1;

  if (len <= 0 || len > SOCK_MSGMAX)
    return -1;

  struct udsock *target = find_sock(dest);
  if (target == 0)
    return -1;

  acquire(&target->lock);
  while (target->count >= SOCK_QLEN)
    sleep(&target->count, &target->lock);

  struct msg *m = &target->queue[target->tail % SOCK_QLEN];
  if (either_copyin(m->data, 1, buf, len) == -1) {
    release(&target->lock);
    return -1;
  }
  m->len = len;
  target->tail++;
  target->count++;
  wakeup(&target->head);
  release(&target->lock);
  return len;
}

uint64
sys_recvfrom(void)
{
  int id;
  uint64 buf;
  int maxlen;

  argint(0, &id);
  argaddr(1, &buf);
  argint(2, &maxlen);

  if (id < 0 || id >= NSOCK)
    return -1;

  struct udsock *s = &socks[id];
  acquire(&s->lock);
  if (!s->used) {
    release(&s->lock);
    return -1;
  }

  while (s->count == 0)
    sleep(&s->head, &s->lock);

  struct msg *m = &s->queue[s->head % SOCK_QLEN];
  int len = m->len < maxlen ? m->len : maxlen;
  if (either_copyout(1, buf, m->data, len) == -1) {
    release(&s->lock);
    return -1;
  }
  s->head++;
  s->count--;
  wakeup(&s->count);
  release(&s->lock);
  return len;
}
