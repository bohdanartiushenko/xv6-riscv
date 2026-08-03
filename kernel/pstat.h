#define NPROC_MAX 64

struct pstat {
  int pid;
  int ppid;
  int state;
  uint64 sz;
  char name[16];
};
