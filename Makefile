K=kernel
U=user

OBJS = $(patsubst $K/%.c,$K/%.o,$(wildcard $K/*.c)) \
       $(patsubst $K/%.c,$K/%.o,$(wildcard $K/drivers/char/*.c)) \
       $(patsubst $K/%.S,$K/%.o,$(wildcard $K/*.S))

# riscv64-unknown-elf- or riscv64-linux-gnu-
# perhaps in /opt/riscv/bin
#TOOLPREFIX = 

# Try to infer the correct TOOLPREFIX if not set
ifndef TOOLPREFIX
TOOLPREFIX := $(shell if riscv64-unknown-elf-objdump -i 2>&1 | grep 'elf64-big' >/dev/null 2>&1; \
	then echo 'riscv64-unknown-elf-'; \
	elif riscv64-elf-objdump -i 2>&1 | grep 'elf64-big' >/dev/null 2>&1; \
	then echo 'riscv64-elf-'; \
	elif riscv64-none-elf-objdump -i 2>&1 | grep 'elf64-big' >/dev/null 2>&1; \
	then echo 'riscv64-none-elf-'; \
	elif riscv64-linux-gnu-objdump -i 2>&1 | grep 'elf64-big' >/dev/null 2>&1; \
	then echo 'riscv64-linux-gnu-'; \
	elif riscv64-unknown-linux-gnu-objdump -i 2>&1 | grep 'elf64-big' >/dev/null 2>&1; \
	then echo 'riscv64-unknown-linux-gnu-'; \
	else echo "***" 1>&2; \
	echo "*** Error: Couldn't find a riscv64 version of GCC/binutils." 1>&2; \
	echo "*** To turn off this error, run 'gmake TOOLPREFIX= ...'." 1>&2; \
	echo "***" 1>&2; exit 1; fi)
endif

QEMU = qemu-system-riscv64
MIN_QEMU_VERSION = 7.2

CC = $(TOOLPREFIX)gcc
LD = $(TOOLPREFIX)ld
OBJCOPY = $(TOOLPREFIX)objcopy
OBJDUMP = $(TOOLPREFIX)objdump

CFLAGS = -Wall -Werror -Wno-unknown-attributes -O -fno-omit-frame-pointer -ggdb -gdwarf-2
CFLAGS += -march=rv64gc
CFLAGS += -std=gnu23
CFLAGS += -MD
CFLAGS += -mcmodel=medany
CFLAGS += -ffreestanding
CFLAGS += -fno-common -nostdlib
CFLAGS += -fno-builtin-strncpy -fno-builtin-strncmp -fno-builtin-strlen -fno-builtin-memset
CFLAGS += -fno-builtin-memmove -fno-builtin-memcmp -fno-builtin-log -fno-builtin-bzero
CFLAGS += -fno-builtin-strchr -fno-builtin-exit -fno-builtin-malloc -fno-builtin-putc
CFLAGS += -fno-builtin-free
CFLAGS += -fno-builtin-memcpy -Wno-main
CFLAGS += -fno-builtin-printf -fno-builtin-fprintf -fno-builtin-vprintf
CFLAGS += -I. -I$K
CFLAGS += $(shell $(CC) -fno-stack-protector -E -x c /dev/null >/dev/null 2>&1 && echo -fno-stack-protector)

# Scheduler policy: round-robin (default), random, or highest-pid-first.
# Use "make qemu RANDOM_RUNNER=1" to pick a runnable process at random.
ifdef RANDOM_RUNNER
CFLAGS += -DRANDOM_RUNNER
endif

# Use "make qemu PID_RUNNER=1" for the deterministic highest-pid-first policy.
ifdef PID_RUNNER
CFLAGS += -DPID_RUNNER
endif

# Disable PIE when possible (for Ubuntu 16.10 toolchain)
ifneq ($(shell $(CC) -dumpspecs 2>/dev/null | grep -e '[^f]no-pie'),)
CFLAGS += -fno-pie -no-pie
endif
ifneq ($(shell $(CC) -dumpspecs 2>/dev/null | grep -e '[^f]nopie'),)
CFLAGS += -fno-pie -nopie
endif

LDFLAGS = -z max-page-size=4096

$K/kernel: $(OBJS) $K/kernel.ld
	$(LD) $(LDFLAGS) -T $K/kernel.ld -o $K/kernel $(OBJS) 
	$(OBJDUMP) -S $K/kernel > $K/kernel.asm
	$(OBJDUMP) -t $K/kernel | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > $K/kernel.sym

$K/%.o: $K/%.S
	$(CC) -march=rv64gc -g -c -o $@ $<

tags: $(OBJS)
	etags kernel/*.S kernel/*.c

ULIB = $U/ulib.o $U/usys.o $U/printf.o $U/umalloc.o

_%: %.o $(ULIB) $U/user.ld
	$(LD) $(LDFLAGS) -T $U/user.ld -o $@ $< $(ULIB)
	$(OBJDUMP) -S $@ > $*.asm
	$(OBJDUMP) -t $@ | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > $*.sym

$U/usys.S : $U/usys.pl
	perl $U/usys.pl > $U/usys.S

$U/usys.o : $U/usys.S
	$(CC) $(CFLAGS) -c -o $U/usys.o $U/usys.S

$U/usr/local/bin/_forktest: $U/usr/local/bin/forktest.o $(ULIB)
	# forktest has less library code linked in - needs to be small
	# in order to be able to max out the proc table.
	$(LD) $(LDFLAGS) -N -e main -Ttext 0 -o $U/usr/local/bin/_forktest $U/usr/local/bin/forktest.o $U/ulib.o $U/usys.o
	$(OBJDUMP) -S $U/usr/local/bin/_forktest > $U/usr/local/bin/forktest.asm

mkfs/mkfs: mkfs/mkfs.c $K/fs.h $K/param.h
	gcc -Wno-unknown-attributes -I. -o mkfs/mkfs mkfs/mkfs.c

mkfs/mkfs-usrlocal: mkfs/mkfs-usrlocal.c $K/fs.h $K/param.h
	gcc -Wno-unknown-attributes -I. -o mkfs/mkfs-usrlocal mkfs/mkfs-usrlocal.c

# Prevent deletion of intermediate files, e.g. cat.o, after first build, so
# that disk image changes after first build are persistent until clean.  More
# details:
# http://www.gnu.org/software/make/manual/html_node/Chained-Rules.html
.PRECIOUS: %.o

ULIB_SRC = $U/ulib.c $U/usys.S $U/printf.c $U/umalloc.c
UPROGS = $(patsubst $U/%.c,$U/_%,$(filter-out $(ULIB_SRC),$(wildcard $U/*.c)))
USRLOCAL_C = $(wildcard $U/usr/local/bin/*.c)
USRLOCAL_CBIN = $(patsubst $U/usr/local/bin/%.c,$U/usr/local/bin/_%,$(USRLOCAL_C))
RUST_SRC = $(filter-out $U/usr/local/bin/xv6.rs,$(wildcard $U/usr/local/bin/*.rs))
RUST_BIN = $(patsubst $U/usr/local/bin/%.rs,$U/usr/local/bin/_%,$(RUST_SRC))

$U/usr/local/bin/_%: $U/usr/local/bin/%.c $(ULIB)
	$(CC) $(CFLAGS) -c -o $U/usr/local/bin/$*.o $<
	$(LD) $(LDFLAGS) -T $U/user.ld -o $@ $U/usr/local/bin/$*.o $(ULIB)

$U/usr/local/bin/_%: $U/usr/local/bin/%.rs $(ULIB)
	rustc --target riscv64gc-unknown-none-elf --edition 2021 \
		-C opt-level=s -C no-redzone=yes -C debuginfo=0 \
		-C linker=$(LD) \
		-C link-arg=--defsym -C link-arg=puts=printf \
		-C link-arg=-z -C link-arg=max-page-size=4096 \
		-C link-arg=-T -C link-arg=$U/user.ld \
		-C link-arg=$U/ulib.o -C link-arg=$U/usys.o -C link-arg=$U/printf.o -C link-arg=$U/umalloc.o \
		-o $@ $<
	$(OBJCOPY) --strip-all $@

fs.img: mkfs/mkfs mkfs/mkfs-usrlocal README $(UPROGS) $(USRLOCAL_CBIN) $(RUST_BIN)
	mkfs/mkfs fs.img README $(UPROGS)
	mkfs/mkfs-usrlocal fs.img $(USRLOCAL_CBIN) $(RUST_BIN)

-include kernel/*.d user/*.d

clean:
	rm -f *.tex *.dvi *.idx *.aux *.log *.ind *.ilg \
	*/*.o */*.d */*.asm */*.sym \
	$U/usr/local/bin/*.o $U/usr/local/bin/*.d $U/usr/local/bin/*.asm $U/usr/local/bin/*.sym \
	$K/kernel fs.img \
	mkfs/mkfs .gdbinit \
        $U/usys.S \
	$(UPROGS) $(USRLOCAL_CBIN) $(RUST_BIN)

# try to generate a unique GDB port
GDBPORT = $(shell expr `id -u` % 5000 + 25000)
# QEMU's gdb stub command line changed in 0.11
QEMUGDB = $(shell if $(QEMU) -help | grep -q '^-gdb'; \
	then echo "-gdb tcp::$(GDBPORT)"; \
	else echo "-s -p $(GDBPORT)"; fi)
ifndef CPUS
CPUS := 3
endif

QEMUOPTS = -machine virt -bios none -kernel $K/kernel -m 128M -smp $(CPUS) -nographic
QEMUOPTS += -global virtio-mmio.force-legacy=false
QEMUOPTS += -drive file=fs.img,if=none,format=raw,id=x0
QEMUOPTS += -device virtio-blk-device,drive=x0,bus=virtio-mmio-bus.0
ifeq ($(shell uname),Darwin)
QEMUOPTS += -audiodev coreaudio,id=audio0
else
QEMUOPTS += -audiodev none,id=audio0
endif
QEMUOPTS += -device virtio-sound-device,audiodev=audio0,bus=virtio-mmio-bus.1,streams=1
QEMUOPTS += -netdev user,id=net0 -device virtio-net-device,netdev=net0,bus=virtio-mmio-bus.2
QEMUOPTS += -device virtio-rng-device,bus=virtio-mmio-bus.3

qemu: check-qemu-version $K/kernel fs.img
	$(QEMU) $(QEMUOPTS)

.gdbinit: .gdbinit.tmpl-riscv
	sed "s/:1234/:$(GDBPORT)/" < $^ > $@

qemu-gdb: $K/kernel .gdbinit fs.img
	@echo "*** Now run 'gdb' in another window." 1>&2
	$(QEMU) $(QEMUOPTS) -S $(QEMUGDB)

print-gdbport:
	@echo $(GDBPORT)

QEMU_VERSION := $(shell $(QEMU) --version | head -n 1 | sed -E 's/^QEMU emulator version ([0-9]+\.[0-9]+)\..*/\1/')
check-qemu-version:
	@if [ "$(shell echo "$(QEMU_VERSION) >= $(MIN_QEMU_VERSION)" | bc)" -eq 0 ]; then \
		echo "ERROR: Need qemu version >= $(MIN_QEMU_VERSION)"; \
		exit 1; \
	fi

.PHONY: fmt
fmt:
	clang-format -i $(wildcard kernel/*.[ch] user/*.[ch] mkfs/*.c)
