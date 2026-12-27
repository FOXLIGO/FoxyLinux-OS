#include <fcntl.h>
#include <linux/fb.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

/* Minimal 5x7 uppercase bitmap font for crisp zero-dependency fb0 text */
typedef struct { char c; uint8_t r[7]; } glyph_t;
static const glyph_t FONT[] = {
    {'A', {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}},
    {'B', {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}},
    {'C', {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}},
    {'D', {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}},
    {'E', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}},
    {'F', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}},
    {'G', {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}},
    {'H', {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}},
    {'I', {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}},
    {'L', {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
    {'N', {0x11,0x19,0x15,0x13,0x11,0x11,0x11}},
    {'O', {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}},
    {'P', {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}},
    {'R', {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
    {'S', {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}},
    {'T', {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}},
    {'U', {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}},
    {'V', {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}},
    {'X', {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}},
    {'Y', {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}},
    {'0', {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}},
    {'1', {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}},
    {'2', {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}},
    {'3', {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}},
    {'.', {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}},
    {'-', {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}},
    {' ', {0x00,0x00,0x00,0x00,0x00,0x00,0x00}},
};

static const uint8_t *get_glyph(char c) {
    size_t i;
    for (i = 0; i < sizeof(FONT)/sizeof(FONT[0]); i++) {
        if (FONT[i].c == c) return FONT[i].r;
    }
    return FONT[sizeof(FONT)/sizeof(FONT[0]) - 1].r;
}

static uint32_t *fb = NULL;
static int w = 1024, h = 600, stride = 1024;

static inline void px(int x, int y, uint32_t col) {
    if (x >= 0 && x < w && y >= 0 && y < h) fb[y * stride + x] = col;
}

static void rect(int x0, int y0, int rw, int rh, uint32_t col) {
    int x, y;
    for (y = y0; y < y0 + rh; y++)
        for (x = x0; x < x0 + rw; x++)
            px(x, y, col);
}

static void draw_str_center(int y, const char *s, int scale, uint32_t col) {
    int len = (int)strlen(s);
    int total_w = len * 6 * scale - scale;
    int x = (w - total_w) / 2;
    int i, row, col_b, sy, sx;
    for (i = 0; i < len; i++) {
        const uint8_t *g = get_glyph(s[i]);
        for (row = 0; row < 7; row++) {
            for (col_b = 0; col_b < 5; col_b++) {
                if (g[row] & (1 << (4 - col_b))) {
                    for (sy = 0; sy < scale; sy++)
                        for (sx = 0; sx < scale; sx++)
                            px(x + col_b * scale + sx, y + row * scale + sy, col);
                }
            }
        }
        x += 6 * scale;
    }
}

int main(void) {
    int fd = open("/dev/graphics/fb0", O_RDWR);
    if (fd < 0) fd = open("/dev/fb0", O_RDWR);
    if (fd < 0) return 1;

    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;
    if (ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) || ioctl(fd, FBIOGET_FSCREENINFO, &finfo)) {
        close(fd);
        return 1;
    }
    w = (int)vinfo.xres;
    h = (int)vinfo.yres;
    stride = (int)(finfo.line_length / 4);
    size_t sz = finfo.smem_len;

    fb = (uint32_t *)mmap(0, sz, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (fb == MAP_FAILED) {
        close(fd);
        return 1;
    }

    /* OLED Dark #07090E */
    rect(0, 0, w, h, 0xFF07090E);
    /* Subtle cyan/indigo top & bottom glow bars */
    rect(0, 0, w, 4, 0xFF38BDF8);
    rect(0, h - 4, w, 4, 0xFF6366F1);

    /* Center branding */
    draw_str_center(h / 2 - 90, "FOXYLIGO", 10, 0xFFFFFFFF);
    draw_str_center(h / 2 + 10, "FOXYLINUX OS", 4, 0xFF38BDF8);
    draw_str_center(h / 2 + 70, "PHASE 1 - USB ADB LIVE", 2, 0xFF94A3B8);

    /* Pulse progress bar loop */
    int bx = (w - 360) / 2;
    int by = h / 2 + 120;
    rect(bx, by, 360, 6, 0xFF1E293B);
    int pos = 0, dir = 6;
    while (1) {
        rect(bx, by, 360, 6, 0xFF1E293B);
        rect(bx + pos, by, 90, 6, 0xFF38BDF8);
        pos += dir;
        if (pos <= 0 || pos >= 270) dir = -dir;
        usleep(40000);
    }
    return 0;
}
