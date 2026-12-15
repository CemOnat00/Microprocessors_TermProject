# RGB-to-Grayscale: C + AArch64 Assembly on QEMU

Term project for COM3025 - Microprocessors. A hybrid program: portable C for setup, a plain C reference implementation, timing and file output, and a small AArch64 Assembly kernel that converts RGB pixels to grayscale using the integer formula

```
gray = (77*R + 150*G + 29*B) >> 8
```

The program is bare-metal AArch64, cross-compiled on macOS (Apple Silicon) and run on QEMU's `virt` machine.

## Files

| File | Purpose |
|---|---|
| `main.c` | Generates a 256x256 P6 test image in memory, runs the C reference and the Assembly kernel (100 iterations each), compares the outputs, prints timing, writes `input.ppm` and `out.pgm` |
| `kernel.s` | Startup code (`_start`) and `gray_asm(const uint8_t *rgb, uint8_t *gray, uint64_t n_pixels)` |
| `Makefile` | Targets: `all`, `run`, `clean` |

## Requirements (macOS, Homebrew)

```
brew install aarch64-elf-gcc qemu
```

## Build and run

```
make          # cross-compile kernel.elf
make run      # run on QEMU; writes input.ppm and out.pgm to the current directory
make clean    # remove kernel.elf, input.ppm, out.pgm
```

Expected output (tick values vary from run to run):

```
Image: 256x256 RGB, iterations: 100
Verify: OK (C and Assembly outputs identical)
Counter freq (Hz): 62500000
C ticks:   ...
ASM ticks: ...
Speedup (C/ASM): ...
Wrote input.ppm
Wrote out.pgm
```

## Notes

- Homebrew QEMU on macOS has no Linux user-mode emulator, so the program is a bare-metal image loaded with `-kernel`. There is no libc: console output and file writing use ARM semihosting (`hlt #0xf000`, QEMU started with `-semihosting`). Only `stdint.h` is used.
- Timing uses the ARM generic counter (`cntvct_el0`) on QEMU's TCG emulation, so it shows relative emulated cost, not real-hardware speed. In five runs the C/ASM ratio was between 0.95x and 1.00x: for this simple scalar loop the `-O2` C code is on par with the hand-written Assembly. Both versions are scalar (`-mgeneral-regs-only`); a NEON version is the expected way to get a real speed-up but was not implemented or measured.
