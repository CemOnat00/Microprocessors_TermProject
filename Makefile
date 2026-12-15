CC     = aarch64-elf-gcc
CFLAGS = -O2 -Wall -ffreestanding -mgeneral-regs-only -mstrict-align -fno-tree-loop-distribute-patterns
LDFLAGS = -nostdlib -Wl,-Ttext=0x40000000

all: kernel.elf

kernel.elf: kernel.s main.c
	$(CC) $(CFLAGS) $(LDFLAGS) kernel.s main.c -o $@

run: all
	qemu-system-aarch64 -M virt -cpu cortex-a57 -nographic -semihosting -kernel kernel.elf

clean:
	rm -f kernel.elf input.ppm out.pgm
