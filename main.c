// main.c - PPM (P6) RGB -> grayscale: C reference vs Assembly, AArch64 bare-metal on QEMU.
// No libc: console and file output go through ARM semihosting (hlt #0xf000).
#include <stdint.h>

#define W 256
#define H 256
#define N (W * H)
#define HDR 15          // "P6\n256 256\n255\n" is 15 bytes
#define ITER 100        // repetitions for timing

void gray_asm(const uint8_t *rgb, uint8_t *gray, uint64_t n_pixels);

static uint8_t ppm[HDR + N * 3];   // P6 file image: header + RGB pixels
static uint8_t pgm[HDR + N];       // P5 file image: header + gray pixels (Assembly result)
static uint8_t gray_ref[N];        // C reference result

// ---- semihosting ----
static uint64_t semi(uint64_t op, const void *arg) {
    register uint64_t x0 __asm__("x0") = op;
    register const void *x1 __asm__("x1") = arg;
    __asm__ volatile("hlt #0xf000" : "+r"(x0) : "r"(x1) : "memory");
    return x0;
}

static void print(const char *s) { semi(0x04, s); }          // SYS_WRITE0

static void print_u64(uint64_t v) {
    char b[21];
    int i = 20;
    b[i] = 0;
    do { b[--i] = '0' + v % 10; v /= 10; } while (v);
    print(b + i);
}

// Write a buffer to a host file: SYS_OPEN (mode 5 = "wb"), SYS_WRITE, SYS_CLOSE.
static void save(const char *name, uint64_t name_len, const uint8_t *buf, uint64_t size) {
    uint64_t open_args[3] = {(uint64_t)name, 5, name_len};
    uint64_t fd = semi(0x01, open_args);
    if (fd == (uint64_t)-1) { print("Cannot open "); print(name); print("\n"); return; }
    uint64_t wr_args[3] = {fd, (uint64_t)buf, size};
    uint64_t not_written = semi(0x05, wr_args);
    uint64_t cl_args[1] = {fd};
    semi(0x02, cl_args);
    print(not_written == 0 ? "Wrote " : "Write failed: ");
    print(name); print("\n");
}

// ---- timing: generic counter ----
static uint64_t ticks(void) {
    uint64_t v;
    __asm__ volatile("isb\n mrs %0, cntvct_el0" : "=r"(v) :: "memory");
    return v;
}

static uint64_t freq(void) {
    uint64_t v;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v));
    return v;
}

// ---- image helpers ----
static void put_header(uint8_t *d, char kind) {
    static const char h[] = "P_\n256 256\n255\n";
    for (int i = 0; i < HDR; i++) d[i] = h[i];
    d[1] = kind;
}

// Plain C reference implementation (same formula as the Assembly).
__attribute__((noinline))
static void gray_c(const uint8_t *rgb, uint8_t *gray, uint64_t n) {
    for (uint64_t i = 0; i < n; i++) {
        uint32_t r = rgb[3 * i], g = rgb[3 * i + 1], b = rgb[3 * i + 2];
        gray[i] = (uint8_t)((77 * r + 150 * g + 29 * b) >> 8);
    }
}

int main(void) {
    uint8_t *rgb = ppm + HDR;
    uint8_t *gray_a = pgm + HDR;

    // deterministic test image: R = x, G = y, B = x ^ y
    put_header(ppm, '6');
    put_header(pgm, '5');
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            uint8_t *p = rgb + 3 * (y * W + x);
            p[0] = (uint8_t)x;
            p[1] = (uint8_t)y;
            p[2] = (uint8_t)(x ^ y);
        }

    // time C reference
    uint64_t t0 = ticks();
    for (int i = 0; i < ITER; i++) gray_c(rgb, gray_ref, N);
    uint64_t tc = ticks() - t0;

    // time Assembly
    t0 = ticks();
    for (int i = 0; i < ITER; i++) gray_asm(rgb, gray_a, N);
    uint64_t ta = ticks() - t0;

    // verify
    uint64_t bad = 0;
    for (int i = 0; i < N; i++)
        if (gray_ref[i] != gray_a[i]) bad++;

    print("Image: 256x256 RGB, iterations: "); print_u64(ITER);
    print("\nVerify: ");
    if (bad == 0) print("OK (C and Assembly outputs identical)\n");
    else { print("FAIL, mismatches: "); print_u64(bad); print("\n"); }
    print("Counter freq (Hz): "); print_u64(freq());
    print("\nC ticks:   "); print_u64(tc);
    print("\nASM ticks: "); print_u64(ta);
    if (ta) {
        uint64_t r = tc * 100 / ta;
        print("\nSpeedup (C/ASM): "); print_u64(r / 100); print(".");
        if (r % 100 < 10) print("0");
        print_u64(r % 100); print("x");
    }
    print("\n");

    // write original image (input.ppm) and Assembly result (out.pgm) to the host
    save("input.ppm", 9, ppm, sizeof(ppm));
    save("out.pgm", 7, pgm, sizeof(pgm));

    uint64_t exit_args[2] = {0x20026, 0};                     // ADP_Stopped_ApplicationExit
    semi(0x18, exit_args);                                    // SYS_EXIT
    return 0;
}
