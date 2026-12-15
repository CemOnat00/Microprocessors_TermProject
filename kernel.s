// kernel.s - AArch64 bare-metal startup + RGB -> grayscale kernel
// gray = (77*R + 150*G + 29*B) >> 8

        .section .text
        .global _start
        .global gray_asm

// Entry point (QEMU virt jumps here): set up stack, call C main().
_start:
        ldr     x0, =stack_top
        mov     sp, x0
        bl      main
0:      wfe                     // main() should never return
        b       0b

// void gray_asm(const uint8_t *rgb, uint8_t *gray, uint64_t n_pixels)
// AAPCS64 arguments:
//   x0 = rgb pointer  (R,G,B,R,G,B,...)  advances 3 bytes per pixel
//   x1 = gray pointer (1 byte per pixel)  advances 1 byte per pixel
//   x2 = remaining pixel count
// Scratch (caller-saved, no stack save needed):
//   w3,w4,w5 = R,G,B     w6,w7,w8 = weights 77,150,29     w9 = sum
gray_asm:
        cbz     x2, 2f          // n == 0: nothing to do
        mov     w6, #77         // weight for R
        mov     w7, #150        // weight for G
        mov     w8, #29         // weight for B
1:      ldrb    w3, [x0], #1    // R, then advance
        ldrb    w4, [x0], #1    // G
        ldrb    w5, [x0], #1    // B
        mul     w9, w3, w6      // sum  = 77*R
        madd    w9, w4, w7, w9  // sum += 150*G
        madd    w9, w5, w8, w9  // sum += 29*B
        lsr     w9, w9, #8      // sum >> 8  (max 255)
        strb    w9, [x1], #1    // store gray byte
        subs    x2, x2, #1      // --n
        b.ne    1b
2:      ret

        .section .bss
        .align  4
stack_bottom:
        .skip   65536
stack_top:
