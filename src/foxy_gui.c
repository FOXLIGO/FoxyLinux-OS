#include <ctype.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

/* Full 5x7 uppercase + digit + symbol bitmap font */
typedef struct { char c; uint8_t r[7]; } glyph_t;
static const glyph_t FONT[] = {
    {'A',{0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}}, {'B',{0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}},
    {'C',{0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}}, {'D',{0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}},
    {'E',{0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}}, {'F',{0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}},
    {'G',{0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}}, {'H',{0x11,0x11,0x11,0x1F,0x11,0x11,0x11}},
    {'I',{0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}}, {'J',{0x07,0x02,0x02,0x02,0x12,0x12,0x0C}},
    {'K',{0x11,0x12,0x14,0x18,0x14,0x12,0x11}}, {'L',{0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
    {'M',{0x11,0x1B,0x15,0x15,0x11,0x11,0x11}}, {'N',{0x11,0x19,0x15,0x13,0x11,0x11,0x11}},
    {'O',{0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}}, {'P',{0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}},
    {'Q',{0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}}, {'R',{0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
    {'S',{0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}}, {'T',{0x1F,0x04,0x04,0x04,0x04,0x04,0x04}},
    {'U',{0x11,0x11,0x11,0x11,0x11,0x11,0x0E}}, {'V',{0x11,0x11,0x11,0x11,0x11,0x0A,0x04}},
    {'W',{0x11,0x11,0x11,0x15,0x15,0x1B,0x11}}, {'X',{0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}},
    {'Y',{0x11,0x11,0x0A,0x04,0x04,0x04,0x04}}, {'Z',{0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}},
    {'0',{0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}}, {'1',{0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}},
    {'2',{0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}}, {'3',{0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}},
    {'4',{0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}}, {'5',{0x1F,0x10,0x10,0x1E,0x01,0x01,0x1E}},
    {'6',{0x0E,0x10,0x10,0x1E,0x11,0x11,0x0E}}, {'7',{0x1F,0x01,0x02,0x04,0x08,0x08,0x08}},
    {'8',{0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}}, {'9',{0x0E,0x11,0x11,0x0F,0x01,0x01,0x0E}},
    {':',{0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00}}, {'.',{0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}},
    {'/',{0x01,0x02,0x02,0x04,0x08,0x08,0x10}}, {'-',{0x00,0x00,0x00,0x1F,0x00,0x00,0x00}},
    {'%',{0x18,0x19,0x02,0x04,0x08,0x13,0x03}}, {'(',{0x02,0x04,0x08,0x08,0x08,0x04,0x02}},
    {')',{0x08,0x04,0x02,0x02,0x02,0x04,0x08}}, {' ',{0x00,0x00,0x00,0x00,0x00,0x00,0x00}},
};

static const uint8_t *get_glyph(char ch) {
    char c = (char)toupper((unsigned char)ch);
    for (size_t i = 0; i < sizeof(FONT)/sizeof(FONT[0]); i++)
        if (FONT[i].c == c) return FONT[i].r;
    return FONT[sizeof(FONT)/sizeof(FONT[0]) - 1].r;
}

static uint32_t *fb_hw = NULL, *bb = NULL;
static int W = 1024, H = 600, STRIDE = 1024;
static size_t FB_SZ = 0;
static int ox = 0, oy = 0;

static inline void px(int x, int y, uint32_t col) {
    x += ox; y += oy;
    if (x >= 0 && x < W && y >= 0 && y < H) bb[y * W + x] = col;
}

static void rect(int x0, int y0, int rw, int rh, uint32_t col) {
    for (int y = y0; y < y0 + rh; y++)
        for (int x = x0; x < x0 + rw; x++)
            px(x, y, col);
}

static void rrect(int x0, int y0, int rw, int rh, int r, uint32_t fill, uint32_t border) {
    for (int y = y0; y < y0 + rh; y++) {
        for (int x = x0; x < x0 + rw; x++) {
            int dx = 0, dy = 0;
            if (x < x0 + r) dx = x0 + r - x;
            else if (x >= x0 + rw - r) dx = x - (x0 + rw - r - 1);
            if (y < y0 + r) dy = y0 + r - y;
            else if (y >= y0 + rh - r) dy = y - (y0 + rh - r - 1);
            int d2 = dx*dx + dy*dy;
            if (d2 <= r*r) {
                int is_b = (x == x0 || x == x0 + rw - 1 || y == y0 || y == y0 + rh - 1 || d2 >= (r-1)*(r-1));
                px(x, y, is_b ? border : fill);
            }
        }
    }
}

static void draw_str(int x, int y, const char *s, int sc, uint32_t col) {
    for (size_t i = 0; s[i]; i++) {
        const uint8_t *g = get_glyph(s[i]);
        for (int r = 0; r < 7; r++)
            for (int b = 0; b < 5; b++)
                if (g[r] & (1 << (4 - b)))
                    for (int sy = 0; sy < sc; sy++)
                        for (int sx = 0; sx < sc; sx++)
                            px(x + b*sc + sx, y + r*sc + sy, col);
        x += 6 * sc;
    }
}

static int str_w(const char *s, int sc) {
    int n = (int)strlen(s);
    return n > 0 ? n * 6 * sc - sc : 0;
}

static void draw_bar(int x, int y, int bw, int bh, int pct, uint32_t col) {
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    uint32_t c = pct > 90 ? 0xFFEF4444 : (pct > 80 ? 0xFFF59E0B : col);
    rrect(x, y, bw, bh, bh/2, 0xFF1E293B, 0xFF1E293B);
    int fw = (bw * pct) / 100;
    if (fw >= bh) rrect(x, y, fw, bh, bh/2, c, c);
}

typedef struct {
    char hhmm[8], sec[4], date[40], uptime[24], net[32], disk[32], topapp[28], note[64], music[48], ram_sub[28], gpu_sub[28];
    int cpu, ram, gpu, dsk, online, pomo_sec;
} stats_t;

typedef struct {
    int mode;      /* 0=dash, 1=clock, 2=pro, 3=diag, 4=pomo, 5=note */
    int theme;     /* 0=cyan, 1=emerald, 2=amber, 3=mono */
    int bright;
} cfg_t;

static int cpu_hist[32];
static int cpu_hist_i = 0;

static void read_kv(const char *path, stats_t *st, cfg_t *cf) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[160];
    while (fgets(line, sizeof(line), f)) {
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        char *k = line, *v = eq + 1;
        size_t vl = strlen(v);
        while (vl > 0 && (v[vl-1] == '\n' || v[vl-1] == '\r')) v[--vl] = 0;
        if (st) {
            if (!strcmp(k,"time")) strncpy(st->hhmm, v, 7);
            else if (!strcmp(k,"sec")) strncpy(st->sec, v, 3);
            else if (!strcmp(k,"date")) strncpy(st->date, v, 39);
            else if (!strcmp(k,"uptime")) strncpy(st->uptime, v, 23);
            else if (!strcmp(k,"net")) strncpy(st->net, v, 31);
            else if (!strcmp(k,"disk")) strncpy(st->disk, v, 31);
            else if (!strcmp(k,"topapp")) strncpy(st->topapp, v, 27);
            else if (!strcmp(k,"note")) strncpy(st->note, v, 63);
            else if (!strcmp(k,"music")) strncpy(st->music, v, 47);
            else if (!strcmp(k,"ram_sub")) strncpy(st->ram_sub, v, 27);
            else if (!strcmp(k,"gpu_sub")) strncpy(st->gpu_sub, v, 27);
            else if (!strcmp(k,"cpu")) st->cpu = atoi(v);
            else if (!strcmp(k,"ram")) st->ram = atoi(v);
            else if (!strcmp(k,"gpu")) st->gpu = atoi(v);
            else if (!strcmp(k,"dsk")) st->dsk = atoi(v);
            else if (!strcmp(k,"online")) st->online = atoi(v);
            else if (!strcmp(k,"pomo")) st->pomo_sec = atoi(v);
        }
        if (cf) {
            if (!strcmp(k,"mode")) cf->mode = atoi(v);
            else if (!strcmp(k,"theme")) cf->theme = atoi(v);
            else if (!strcmp(k,"bright")) cf->bright = atoi(v);
        }
    }
    fclose(f);
}

static int read_int_file(const char *path, int defv) {
    FILE *f = fopen(path, "r");
    if (!f) return defv;
    int v = defv;
    if (fscanf(f, "%d", &v) != 1) v = defv;
    fclose(f);
    return v;
}

static void draw_sparkline(int x, int y, int sw, int sh, uint32_t col) {
    int step = sw / 31;
    for (int i = 0; i < 32; i++) {
        int v = cpu_hist[(cpu_hist_i + i) % 32];
        int bh = (v * sh) / 100;
        if (bh < 2) bh = 2;
        rect(x + i * step, y + sh - bh, step > 2 ? step - 1 : 1, bh, col);
    }
}

int main(void) {
    int fd = open("/dev/graphics/fb0", O_RDWR);
    if (fd < 0) fd = open("/dev/fb0", O_RDWR);
    if (fd < 0) return 1;

    struct fb_var_screeninfo vi;
    struct fb_fix_screeninfo fi;
    if (ioctl(fd, FBIOGET_VSCREENINFO, &vi) || ioctl(fd, FBIOGET_FSCREENINFO, &fi)) return 1;
    W = (int)vi.xres; H = (int)vi.yres; STRIDE = (int)(fi.line_length / 4);
    FB_SZ = fi.smem_len;
    fb_hw = (uint32_t *)mmap(0, FB_SZ, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    bb = (uint32_t *)malloc((size_t)W * H * 4);
    if (fb_hw == MAP_FAILED || !bb) return 1;

    static const uint32_t ACC1[4] = {0xFF38BDF8, 0xFF34D399, 0xFFFBBF24, 0xFFE2E8F0};
    static const uint32_t ACC2[4] = {0xFF6366F1, 0xFF10B981, 0xFFF97316, 0xFF64748B};

    stats_t st; memset(&st, 0, sizeof(st));
    strcpy(st.hhmm, "00:00"); strcpy(st.sec, "00"); strcpy(st.date, "FOXYLINUX OS");
    strcpy(st.ram_sub, "WAITING USB"); strcpy(st.gpu_sub, "GPU"); strcpy(st.net, "0 KB/S");
    strcpy(st.disk, "ALL DRIVES"); strcpy(st.uptime, "0M"); strcpy(st.note, "READY");
    strcpy(st.music, "NO MEDIA");
    cfg_t cf = {0, 0, 70};

    int tick = 0;
    while (1) {
        read_kv("/tmp/foxy_stats.txt", &st, NULL);
        read_kv("/tmp/foxy_cfg.txt", NULL, &cf);
        int th = (cf.theme >= 0 && cf.theme < 4) ? cf.theme : 0;
        uint32_t A1 = ACC1[th], A2 = ACC2[th];

        /* Subtle burn-in pixel shift every 5 min */
        int ph = (tick / 300) % 4;
        ox = (ph == 1) ? 2 : (ph == 3 ? -2 : 0);
        oy = (ph == 2) ? 2 : 0;

        /* Update sparkline every ~1s */
        if (tick % 1 == 0) {
            cpu_hist[cpu_hist_i] = st.cpu;
            cpu_hist_i = (cpu_hist_i + 1) % 32;
        }

        /* Read live tablet battery & SoC temp */
        int bat = read_int_file("/sys/class/power_supply/battery/capacity", -1);
        int temp = read_int_file("/sys/class/thermal/thermal_zone0/temp", -1);

        /* Clear OLED dark background */
        for (int i = 0; i < W * H; i++) bb[i] = 0xFF07090E;
        rect(0, 0, W, 3, A1);
        rect(0, H - 3, W, 3, A2);

        /* Top minimal status bar */
        draw_str(24, 18, "FOXYLIGO OS", 2, A1);
        char top_r[64];
        snprintf(top_r, sizeof(top_r), "%s  BAT %d%%  %dC  UP %s",
                 st.online ? "USB LIVE" : "OFFLINE", bat >= 0 ? bat : 0, temp >= 0 ? temp : 0, st.uptime);
        draw_str(W - 24 - str_w(top_r, 2), 18, top_r, 2, st.online ? 0xFFCBD5E1 : 0xFF64748B);

        if (cf.mode == 1) {
            /* Mode 1: Minimal Focus Clock */
            int cw = str_w(st.hhmm, 18);
            int sx = (W - cw - 60) / 2;
            draw_str(sx, 180, st.hhmm, 18, 0xFFFFFFFF);
            draw_str(sx + cw + 14, 240, st.sec, 6, A1);
            draw_str((W - str_w(st.date, 4)) / 2, 350, st.date, 4, 0xFF94A3B8);
        } else if (cf.mode == 3) {
            /* Mode 3: Tablet Diagnostics */
            draw_str((W - str_w("TABLET DIAGNOSTICS", 3)) / 2, 90, "TABLET DIAGNOSTICS", 3, A1);
            int cfq = read_int_file("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", 0) / 1000;
            char b1[40], b2[40], b3[40];
            snprintf(b1, sizeof(b1), "A33 CPU: %d MHZ", cfq);
            snprintf(b2, sizeof(b2), "SOC TEMP: %d C", temp >= 0 ? temp : 0);
            snprintf(b3, sizeof(b3), "BATTERY: %d%%", bat >= 0 ? bat : 0);
            rrect(120, 170, W - 240, 260, 16, 0xFF101725, 0xFF1E293B);
            draw_str(180, 215, b1, 4, 0xFFFFFFFF);
            draw_str(180, 285, b2, 4, A1);
            draw_str(180, 355, b3, 4, 0xFF34D399);
        } else if (cf.mode == 4) {
            /* Mode 4: Pomodoro Timer */
            draw_str((W - str_w("POMODORO FOCUS", 3)) / 2, 110, "POMODORO FOCUS", 3, A1);
            int m = st.pomo_sec / 60, s = st.pomo_sec % 60;
            char tb[16]; snprintf(tb, sizeof(tb), "%02d:%02d", m, s);
            draw_str((W - str_w(tb, 18)) / 2, 210, tb, 18, 0xFFFFFFFF);
        } else if (cf.mode == 5) {
            /* Mode 5: Sticky Note */
            draw_str((W - str_w("MESSAGE FROM PC", 3)) / 2, 110, "MESSAGE FROM PC", 3, A1);
            rrect(80, 190, W - 160, 250, 16, 0xFF101725, A1);
            draw_str((W - str_w(st.note, 3)) / 2, 300, st.note, 3, 0xFFFFFFFF);
        } else {
            /* Mode 0 (Default Dashboard) & Mode 2 (Pro Stats) */
            int cw = str_w(st.hhmm, 14);
            int cx = (W - cw - 52) / 2;
            draw_str(cx, 108, st.hhmm, 14, 0xFFFFFFFF);
            draw_str(cx + cw + 12, 152, st.sec, 5, A1);
            draw_str((W - str_w(st.date, 3)) / 2, 232, st.date, 3, 0xFF94A3B8);

            /* 4 Frosted-Dark Rounded Cards */
            int pad = 22, gap = 14, cy = 340, ch = 220;
            int card_w = (W - pad * 2 - gap * 3) / 4;
            char vbuf[24];

            /* Card 1: PC CPU + Sparkline */
            int x1 = pad;
            rrect(x1, cy, card_w, ch, 16, 0xFF0F1624, 0xFF1E293B);
            draw_str(x1 + 16, cy + 16, "PC CPU", 2, 0xFF94A3B8);
            snprintf(vbuf, sizeof(vbuf), "%d%%", st.cpu);
            draw_str(x1 + 16, cy + 48, vbuf, 5, 0xFFFFFFFF);
            draw_bar(x1 + 16, cy + 100, card_w - 32, 10, st.cpu, A1);
            draw_sparkline(x1 + 16, cy + 126, card_w - 32, 48, A1);
            draw_str(x1 + 16, cy + 188, st.topapp[0] ? st.topapp : "IDLE", 2, 0xFF64748B);

            /* Card 2: PC RAM */
            int x2 = x1 + card_w + gap;
            rrect(x2, cy, card_w, ch, 16, 0xFF0F1624, 0xFF1E293B);
            draw_str(x2 + 16, cy + 16, "PC RAM", 2, 0xFF94A3B8);
            snprintf(vbuf, sizeof(vbuf), "%d%%", st.ram);
            draw_str(x2 + 16, cy + 48, vbuf, 5, 0xFFFFFFFF);
            draw_bar(x2 + 16, cy + 100, card_w - 32, 10, st.ram, 0xFF34D399);
            draw_str(x2 + 16, cy + 148, st.ram_sub, 2, 0xFFCBD5E1);

            /* Card 3: GPU (3D) */
            int x3 = x2 + card_w + gap;
            rrect(x3, cy, card_w, ch, 16, 0xFF0F1624, 0xFF1E293B);
            draw_str(x3 + 16, cy + 16, "GPU 3D", 2, 0xFF94A3B8);
            snprintf(vbuf, sizeof(vbuf), "%d%%", st.gpu);
            draw_str(x3 + 16, cy + 48, vbuf, 5, 0xFFFFFFFF);
            draw_bar(x3 + 16, cy + 100, card_w - 32, 10, st.gpu, A2);
            draw_str(x3 + 16, cy + 148, st.gpu_sub, 2, 0xFFCBD5E1);

            /* Card 4: DRIVES & NET */
            int x4 = x3 + card_w + gap;
            rrect(x4, cy, card_w, ch, 16, 0xFF0F1624, 0xFF1E293B);
            draw_str(x4 + 16, cy + 16, "DISK / NET", 2, 0xFF94A3B8);
            snprintf(vbuf, sizeof(vbuf), "%d%%", st.dsk);
            draw_str(x4 + 16, cy + 48, vbuf, 5, 0xFFFFFFFF);
            draw_bar(x4 + 16, cy + 100, card_w - 32, 10, st.dsk, 0xFFFBBF24);
            draw_str(x4 + 16, cy + 132, st.disk, 2, 0xFFCBD5E1);
            draw_str(x4 + 16, cy + 168, st.net, 2, A1);
        }

        /* Flip double buffer to fb0 (zero tearing!) */
        for (int y = 0; y < H; y++)
            memcpy(fb_hw + y * STRIDE, bb + y * W, (size_t)W * 4);

        tick++;
        usleep(500000);
    }
    return 0;
}
