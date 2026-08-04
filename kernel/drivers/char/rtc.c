#include "types.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

// Goldfish RTC registers (same as Linux's drivers/rtc/rtc-goldfish.c)
#define RTC_TIME_LOW  0x00
#define RTC_TIME_HIGH 0x04

static volatile uint32 *rtc = (volatile uint32 *)RTC0;

// Returns current wall-clock time in seconds since epoch (POSIX time_t semantics).
uint64
rtc_time(void)
{
  uint32 lo = rtc[RTC_TIME_LOW / sizeof(uint32)];
  uint32 hi = rtc[RTC_TIME_HIGH / sizeof(uint32)];
  uint64 ns = ((uint64)hi << 32) | lo;
  return ns / 1000000000ULL;
}
