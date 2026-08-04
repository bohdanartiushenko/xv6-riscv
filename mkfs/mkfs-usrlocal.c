// mkfs-usrlocal: append files into /usr/local/bin/ on an existing fs.img
// Usage: mkfs-usrlocal fs.img file1 file2 ...
// Files are stripped of leading _ in their basename.
// Analogous to mounting a second tape/volume at /usr/local/bin.

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <assert.h>
#include <libgen.h>

#define stat xv6_stat
#include "kernel/types.h"
#include "kernel/fs.h"
#include "kernel/stat.h"
#include "kernel/param.h"

#define NINODES 200

int fsfd;
struct superblock sb;
uint freeinode;
uint freeblock;

void wsect(uint sec, void *buf);
void rsect(uint sec, void *buf);
void winode(uint inum, struct dinode *ip);
void rinode(uint inum, struct dinode *ip);
uint ialloc(ushort type);
void iappend(uint inum, void *p, int n);
void balloc(int used);
void die(const char *s);

ushort
xshort(ushort x)
{
  ushort y;
  uchar *a = (uchar *)&y;
  a[0] = x;
  a[1] = x >> 8;
  return y;
}

uint
xint(uint x)
{
  uint y;
  uchar *a = (uchar *)&y;
  a[0] = x;
  a[1] = x >> 8;
  a[2] = x >> 16;
  a[3] = x >> 24;
  return y;
}

// Find a directory entry by name in a directory inode. Returns inum or 0.
static uint
dir_lookup(uint dirino, const char *name)
{
  struct dinode din;
  struct dirent de;
  rinode(dirino, &din);
  uint sz = xint(din.size);
  for (uint off = 0; off < sz; off += sizeof(de)) {
    char buf[BSIZE];
    uint fbn = off / BSIZE;
    uint addr;
    if (fbn < NDIRECT) {
      addr = xint(din.addrs[fbn]);
    } else {
      uint indirect[NINDIRECT];
      rsect(xint(din.addrs[NDIRECT]), (char *)indirect);
      addr = xint(indirect[fbn - NDIRECT]);
    }
    rsect(addr, buf);
    memmove(&de, buf + off % BSIZE, sizeof(de));
    if (de.inum != 0 && strncmp(de.name, name, DIRSIZ) == 0)
      return xshort(de.inum);
  }
  return 0;
}

// Create a subdirectory in parent. Returns its inum.
static uint
dir_create(uint parent, const char *name)
{
  struct dirent de;
  uint inum = ialloc(T_DIR);

  bzero(&de, sizeof(de));
  de.inum = xshort(inum);
  strcpy(de.name, ".");
  iappend(inum, &de, sizeof(de));

  bzero(&de, sizeof(de));
  de.inum = xshort(parent);
  strcpy(de.name, "..");
  iappend(inum, &de, sizeof(de));

  bzero(&de, sizeof(de));
  de.inum = xshort(inum);
  strncpy(de.name, name, DIRSIZ);
  iappend(parent, &de, sizeof(de));

  return inum;
}

// Find or create a directory path from root. Returns final dir inum.
static uint
mkdirs(uint root, const char *path)
{
  char buf[256];
  strncpy(buf, path, sizeof(buf));
  uint parent = root;
  char *p = buf;
  char *slash;
  while ((slash = strchr(p, '/')) != 0) {
    *slash = 0;
    if (strlen(p) == 0) {
      p = slash + 1;
      continue;
    }
    uint found = dir_lookup(parent, p);
    if (found)
      parent = found;
    else
      parent = dir_create(parent, p);
    p = slash + 1;
  }
  return parent;
}

// Scan the fs to find the highest used inode and freeblock.
static void
scan_fs(void)
{
  freeinode = 0;
  for (uint i = 1; i < NINODES; i++) {
    struct dinode din;
    rinode(i, &din);
    if (xshort(din.type) != 0)
      freeinode = i + 1;
  }

  // Find freeblock from bitmap
  uchar bmap[BSIZE];
  rsect(xint(sb.bmapstart), bmap);
  freeblock = 0;
  for (int i = 0; i < BSIZE * 8 && i < (int)xint(sb.size); i++) {
    if (bmap[i / 8] & (1 << (i % 8)))
      freeblock = i + 1;
  }
}

int
main(int argc, char *argv[])
{
  if (argc < 3) {
    fprintf(stderr, "Usage: mkfs-usrlocal fs.img files...\n");
    exit(1);
  }

  fsfd = open(argv[1], O_RDWR);
  if (fsfd < 0)
    die(argv[1]);

  // Read superblock
  char sbuf[BSIZE];
  rsect(1, sbuf);
  memmove(&sb, sbuf, sizeof(sb));

  scan_fs();

  uint rootino = ROOTINO;
  uint bindir = mkdirs(rootino, "usr/local/bin/");

  for (int i = 2; i < argc; i++) {
    int fd = open(argv[i], 0);
    if (fd < 0)
      die(argv[i]);

    // Get basename, strip leading _
    char *name = basename(argv[i]);
    if (name[0] == '_')
      name++;

    assert(strlen(name) <= DIRSIZ);

    uint inum = ialloc(T_FILE);

    struct dirent de;
    bzero(&de, sizeof(de));
    de.inum = xshort(inum);
    strncpy(de.name, name, DIRSIZ);
    iappend(bindir, &de, sizeof(de));

    char buf[BSIZE];
    int cc;
    while ((cc = read(fd, buf, sizeof(buf))) > 0)
      iappend(inum, buf, cc);

    close(fd);
  }

  balloc(freeblock);

  close(fsfd);
  exit(0);
}

void
wsect(uint sec, void *buf)
{
  if (lseek(fsfd, sec * BSIZE, 0) != sec * BSIZE)
    die("lseek");
  if (write(fsfd, buf, BSIZE) != BSIZE)
    die("write");
}

void
rsect(uint sec, void *buf)
{
  if (lseek(fsfd, sec * BSIZE, 0) != sec * BSIZE)
    die("lseek");
  if (read(fsfd, buf, BSIZE) != BSIZE)
    die("read");
}

void
winode(uint inum, struct dinode *ip)
{
  char buf[BSIZE];
  uint bn = xint(sb.inodestart) + inum / IPB;
  rsect(bn, buf);
  struct dinode *dip = ((struct dinode *)buf) + (inum % IPB);
  *dip = *ip;
  wsect(bn, buf);
}

void
rinode(uint inum, struct dinode *ip)
{
  char buf[BSIZE];
  uint bn = xint(sb.inodestart) + inum / IPB;
  rsect(bn, buf);
  struct dinode *dip = ((struct dinode *)buf) + (inum % IPB);
  *ip = *dip;
}

uint
ialloc(ushort type)
{
  uint inum = freeinode++;
  struct dinode din;
  bzero(&din, sizeof(din));
  din.type = xshort(type);
  din.nlink = xshort(1);
  din.size = xint(0);
  winode(inum, &din);
  return inum;
}

void
balloc(int used)
{
  uchar buf[BSIZE];
  printf("balloc: first %d blocks have been allocated\n", used);
  assert(used < BSIZE * 8);
  bzero(buf, BSIZE);
  for (int i = 0; i < used; i++)
    buf[i / 8] |= (1 << (i % 8));
  wsect(xint(sb.bmapstart), buf);
}

#define min(a, b) ((a) < (b) ? (a) : (b))

void
iappend(uint inum, void *xp, int n)
{
  char *p = (char *)xp;
  uint fbn, off, n1;
  struct dinode din;
  char buf[BSIZE];
  uint indirect[NINDIRECT];
  uint x;

  rinode(inum, &din);
  off = xint(din.size);
  while (n > 0) {
    fbn = off / BSIZE;
    assert(fbn < MAXFILE);
    if (fbn < NDIRECT) {
      if (xint(din.addrs[fbn]) == 0)
        din.addrs[fbn] = xint(freeblock++);
      x = xint(din.addrs[fbn]);
    } else {
      if (xint(din.addrs[NDIRECT]) == 0)
        din.addrs[NDIRECT] = xint(freeblock++);
      rsect(xint(din.addrs[NDIRECT]), (char *)indirect);
      if (indirect[fbn - NDIRECT] == 0) {
        indirect[fbn - NDIRECT] = xint(freeblock++);
        wsect(xint(din.addrs[NDIRECT]), (char *)indirect);
      }
      x = xint(indirect[fbn - NDIRECT]);
    }
    n1 = min(n, (fbn + 1) * BSIZE - off);
    rsect(x, buf);
    bcopy(p, buf + off - (fbn * BSIZE), n1);
    wsect(x, buf);
    n -= n1;
    off += n1;
    p += n1;
  }
  din.size = xint(off);
  winode(inum, &din);
}

void
die(const char *s)
{
  perror(s);
  exit(1);
}
