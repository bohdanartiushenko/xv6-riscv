#include "types.h"
#include "param.h"
#include "riscv.h"
#include "defs.h"
#include "spinlock.h"
#include "proc.h"

#define NSEM         16
#define SEM_NAME_MAX 16

struct sem {
  struct spinlock lock;
  char name[SEM_NAME_MAX];
  int value;
  int used;
};

static struct sem sems[NSEM];

void
seminit(void)
{
  for (int i = 0; i < NSEM; i++)
    initlock(&sems[i].lock, "sem");
}

uint64
sys_sem_open(void)
{
  char name[SEM_NAME_MAX];
  int value;

  if (argstr(0, name, SEM_NAME_MAX) < 0)
    return -1;
  argint(1, &value);

  // Find existing or allocate new
  int free = -1;
  for (int i = 0; i < NSEM; i++) {
    acquire(&sems[i].lock);
    if (sems[i].used && strncmp(sems[i].name, name, SEM_NAME_MAX) == 0) {
      release(&sems[i].lock);
      return i;
    }
    if (!sems[i].used && free == -1)
      free = i;
    release(&sems[i].lock);
  }

  if (free == -1)
    return -1;

  acquire(&sems[free].lock);
  sems[free].used = 1;
  sems[free].value = value;
  strncpy(sems[free].name, name, SEM_NAME_MAX);
  release(&sems[free].lock);
  return free;
}

uint64
sys_sem_wait(void)
{
  int id;
  argint(0, &id);

  if (id < 0 || id >= NSEM)
    return -1;

  acquire(&sems[id].lock);
  if (!sems[id].used) {
    release(&sems[id].lock);
    return -1;
  }
  while (sems[id].value <= 0)
    sleep(&sems[id], &sems[id].lock);
  sems[id].value--;
  release(&sems[id].lock);
  return 0;
}

uint64
sys_sem_post(void)
{
  int id;
  argint(0, &id);

  if (id < 0 || id >= NSEM)
    return -1;

  acquire(&sems[id].lock);
  if (!sems[id].used) {
    release(&sems[id].lock);
    return -1;
  }
  sems[id].value++;
  wakeup(&sems[id]);
  release(&sems[id].lock);
  return 0;
}
