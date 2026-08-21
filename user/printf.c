#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#include <stdarg.h>

static constexpr char digits[] = "0123456789ABCDEF";

static void
putc(int fd, char c)
{
  write(fd, &c, 1);
}

static void
printint(int fd, long long xx, int base, bool sgn)
{
  char buf[20];
  bool neg = sgn && xx < 0;
  unsigned long long x = neg ? -xx : xx;
  int i = 0;

  do {
    buf[i++] = digits[x % base];
  } while ((x /= base) != 0);
  if (neg)
    buf[i++] = '-';

  while (--i >= 0)
    putc(fd, buf[i]);
}

static void
printptr(int fd, uint64 x)
{
  int i;
  putc(fd, '0');
  putc(fd, 'x');
  for (i = 0; i < (sizeof(uint64) * 2); i++, x <<= 4)
    putc(fd, digits[x >> (sizeof(uint64) * 8 - 4)]);
}

// Print to the given fd. Only understands %d, %x, %p, %c, %s.
void
vprintf(int fd, const char *fmt, va_list ap)
{
  char *s;

  for (int i = 0; fmt[i]; i++) {
    if (fmt[i] != '%') {
      putc(fd, fmt[i]);
      continue;
    }

    // Count the "l" length modifiers, then dispatch on the conversion.
    int nl = 0;
    while (fmt[i + 1 + nl] == 'l')
      nl++;
    int c = fmt[i + 1 + nl] & 0xff;
    i += nl;

    switch (c) {
    case 'd':
      printint(fd, nl ? va_arg(ap, long) : va_arg(ap, int), 10, true);
      break;
    case 'u':
      printint(fd, nl ? va_arg(ap, uint64) : va_arg(ap, uint32), 10, false);
      break;
    case 'x':
      printint(fd, nl ? va_arg(ap, uint64) : va_arg(ap, uint32), 16, false);
      break;
    case 'p':
      printptr(fd, va_arg(ap, uint64));
      break;
    case 'c':
      putc(fd, va_arg(ap, uint32));
      break;
    case 's':
      if (!(s = va_arg(ap, char *)))
        s = "(null)";
      for (; *s; s++)
        putc(fd, *s);
      break;
    case '%':
      putc(fd, '%');
      break;
    default:
      // Unknown % sequence.  Print it to draw attention.
      putc(fd, '%');
      putc(fd, c);
      break;
    }
    i++;
  }
}

void
fprintf(int fd, const char *fmt, ...)
{
  va_list ap;

  va_start(ap);
  vprintf(fd, fmt, ap);
}

void
printf(const char *fmt, ...)
{
  va_list ap;

  va_start(ap);
  vprintf(1, fmt, ap);
}
