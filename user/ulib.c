#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "kernel/riscv.h"
#include "kernel/vm.h"
#include "user/user.h"

#define ENV_MAX 32
#define ENV_BUFSZ 1024
char *environ[ENV_MAX + 1];
static char env_buf[ENV_BUFSZ];
static int env_bufpos;

void
start(int argc, char **argv, char **envp)
{
  extern int main(int argc, char **argv);
  if (envp) {
    for (int i = 0; envp[i] && i < ENV_MAX; i++)
      environ[i] = envp[i];
  }
  int r = main(argc, argv);
  exit(r);
}

char *
strcpy(char *s, const char *t)
{
  char *os;

  os = s;
  while ((*s++ = *t++) != 0)
    ;
  return os;
}

int
strcmp(const char *p, const char *q)
{
  while (*p && *p == *q)
    p++, q++;
  return (uchar)*p - (uchar)*q;
}

uint
strlen(const char *s)
{
  int n;

  for (n = 0; s[n]; n++)
    ;
  return n;
}

void *
memset(void *dst, int c, uint n)
{
  char *cdst = (char *)dst;
  int i;
  for (i = 0; i < n; i++) {
    cdst[i] = c;
  }
  return dst;
}

char *
strchr(const char *s, char c)
{
  for (; *s; s++)
    if (*s == c)
      return (char *)s;
  return 0;
}

char *
gets(char *buf, int max)
{
  int i, cc;
  char c;

  for (i = 0; i + 1 < max;) {
    cc = read(0, &c, 1);
    if (cc < 1)
      break;
    buf[i++] = c;
    if (c == '\n' || c == '\r')
      break;
  }
  buf[i] = '\0';
  return buf;
}

int
stat(const char *n, struct stat *st)
{
  int fd;
  int r;

  fd = open(n, O_RDONLY);
  if (fd < 0)
    return -1;
  r = fstat(fd, st);
  close(fd);
  return r;
}

int
atoi(const char *s)
{
  int n;

  n = 0;
  while ('0' <= *s && *s <= '9')
    n = n * 10 + *s++ - '0';
  return n;
}

void *
memmove(void *vdst, const void *vsrc, int n)
{
  char *dst;
  const char *src;

  dst = vdst;
  src = vsrc;
  if (src > dst) {
    while (n-- > 0)
      *dst++ = *src++;
  } else {
    dst += n;
    src += n;
    while (n-- > 0)
      *--dst = *--src;
  }
  return vdst;
}

int
memcmp(const void *s1, const void *s2, uint n)
{
  const char *p1 = s1, *p2 = s2;
  while (n-- > 0) {
    if (*p1 != *p2) {
      return *p1 - *p2;
    }
    p1++;
    p2++;
  }
  return 0;
}

void *
memcpy(void *dst, const void *src, uint n)
{
  return memmove(dst, src, n);
}

char *
sbrk(int n)
{
  return sys_sbrk(n, SBRK_EAGER);
}

char *
sbrklazy(int n)
{
  return sys_sbrk(n, SBRK_LAZY);
}

#define THREAD_STACK_SIZE 4096

static void
thread_entry(void *arg)
{
  void (*fn)(void *) = ((void (**)(void *))arg)[0];
  void *actual_arg = ((void **)arg)[1];
  fn(actual_arg);
  exit(0);
}

int
thread_create(void (*fn)(void *), void *arg)
{
  char *stack = sbrk(THREAD_STACK_SIZE);
  if (stack == (char *)-1)
    return -1;
  void **info = (void **)(stack);
  info[0] = (void *)fn;
  info[1] = arg;
  char *sp = stack + THREAD_STACK_SIZE;
  return clone(thread_entry, sp, (void *)info);
}

int
thread_join(int tid)
{
  int pid;
  while ((pid = wait(0)) != tid) {
    if (pid < 0)
      return -1;
  }
  return 0;
}

static unsigned long rand_state;
static int rand_fd = -1;

void
srandom(unsigned int seed)
{
  rand_state = seed;
}

long
random(void)
{
  if (rand_fd < 0)
    rand_fd = open("dev/random", 0);
  if (rand_fd >= 0) {
    unsigned long val;
    read(rand_fd, &val, sizeof(val));
    return val & 0x7fffffff;
  }
  rand_state = rand_state * 6364136223846793005ULL + 1;
  return (rand_state >> 33) & 0x7fffffff;
}

static int
env_keylen(const char *entry)
{
  int i = 0;
  while (entry[i] && entry[i] != '=')
    i++;
  return i;
}

char *
getenv(const char *name)
{
  int nlen = strlen(name);
  for (int i = 0; environ[i]; i++) {
    int klen = env_keylen(environ[i]);
    if (klen == nlen && memcmp(environ[i], name, nlen) == 0)
      return environ[i] + klen + 1;
  }
  return 0;
}

int
setenv(const char *name, const char *value)
{
  int nlen = strlen(name);
  int vlen = strlen(value);
  int needed = nlen + 1 + vlen + 1;
  for (int i = 0; environ[i]; i++) {
    int klen = env_keylen(environ[i]);
    if (klen == nlen && memcmp(environ[i], name, nlen) == 0) {
      if (env_bufpos + needed > ENV_BUFSZ)
        return -1;
      char *buf = env_buf + env_bufpos;
      env_bufpos += needed;
      memmove(buf, name, nlen);
      buf[nlen] = '=';
      memmove(buf + nlen + 1, value, vlen);
      buf[nlen + 1 + vlen] = 0;
      environ[i] = buf;
      return 0;
    }
  }
  int count = 0;
  while (environ[count])
    count++;
  if (count >= ENV_MAX)
    return -1;
  if (env_bufpos + needed > ENV_BUFSZ)
    return -1;
  char *buf = env_buf + env_bufpos;
  env_bufpos += needed;
  memmove(buf, name, nlen);
  buf[nlen] = '=';
  memmove(buf + nlen + 1, value, vlen);
  buf[nlen + 1 + vlen] = 0;
  environ[count] = buf;
  environ[count + 1] = 0;
  return 0;
}
