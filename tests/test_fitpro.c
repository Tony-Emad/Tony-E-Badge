/* Host test for the BLE receiver and the A/B flash store in tony_fitpro.h, on a fake NOR flash.
 * Run from the repo root:
 *   cc -fsanitize=address,undefined -Itests/stubs tests/test_fitpro.c -o /tmp/test_fitpro && /tmp/test_fitpro
 */
#undef NDEBUG
#include <assert.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

#define LV_IMG_CF_TRUE_COLOR 4
typedef struct {
    struct { u32 cf, always_zero, w, h; } header;
    u32 data_size;
    const u8 *data;
} lv_img_dsc_t;
#define lv_mem_alloc malloc
#define lv_mem_free  free
#define ATT_OP_NOTIFY 0
#define ATT_OP_AUTO_READ_CCC 1
static void local_irq_disable(void) {}
static void local_irq_enable(void) {}

static u8  flash[0x200000];
static u32 now_ms, last_status;
static int power_cut;             /* 1 = writes stop landing, as when the battery dies */
static void (*during_erase)(void);
static char dbg_out[128];

static u32 timer_get_ms(void) { return now_ms; }
static int ble_op_att_send_data(u16 handle, u8 *d, u16 len, int op)
{
    (void)op;
    if (handle == 0x0042 && len == 12 && d[3] == 0x20 && d[5] == 1) {
        last_status = (u32)d[8] << 24 | d[9] << 16 | d[10] << 8 | d[11];
    } else if (handle == 0x0048) {
        snprintf(dbg_out, sizeof(dbg_out), "%.*s", len, d);
    }
    return 0;
}

#include "../firmware/bg02/tony_fitpro.h"

int tzflash_read(void *b, u32 n, u32 a) { memcpy(b, flash + a, n); return 0; }
int tzflash_write(const void *b, u32 n, u32 a)
{
    if (power_cut) { return -1; }
    for (u32 i = 0; i < n; i++) { flash[a + i] &= ((const u8 *)b)[i]; }  /* NOR: bits only clear */
    return 0;
}
int tzflash_ioctl(u32 cmd, u32 a)
{
    assert(cmd == TONY_IOCTL_ERASE && a >= TONY_DIR_ADDR_A && a < TONY_DATA_END);
    memset(flash + a, 0xFF, TONY_SECTOR);
    if (during_erase) { during_erase(); }
    return 0;
}
void wdt_clear(void) {}
u8 get_charge_online_flag(void) { return 0; }
u8 get_vbat_percent(void) { return 80; }
u16 get_vbat_value(void) { return 4000; }
u8 bt_rcsp_ble_conn_num(void) { return 1; }
void lcd_set_draw_area(u16 a, u16 b, u16 c, u16 d) { (void)a; (void)b; (void)c; (void)d; }
void lcd_draw_kistart(u8 *p, u16 a, u16 b, u16 c, u16 d) { (void)p; (void)a; (void)b; (void)c; (void)d; }
void lcd_wait_busy(void) {}
u8 g_rcsp_own_ble_addr[6];

static void put32(u8 *p, u32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

static u32 frame(u8 *f, u8 mod, u8 cmd, const u8 *p, u32 n)
{
    f[0] = 0xCD; f[1] = (n + 5) >> 8; f[2] = n + 5; f[3] = mod; f[4] = 1; f[5] = cmd;
    f[6] = n >> 8; f[7] = n;
    memcpy(f + 8, p, n);
    return n + 8;
}

static void send(u8 mod, u8 cmd, const u8 *p, u32 n)
{
    static u8 f[5120];
    u32 len = frame(f, mod, cmd, p, n);
    for (u32 o = 0; o < len; o += 480) { tony_fitpro_rx(f + o, len - o < 480 ? len - o : 480); }
}

static u8 blob[TONY_DATA_END - TONY_DATA_BASE + 8];

static u32 start(u32 media)
{
    u8 p[17] = {0};
    put32(p, 5538); p[4] = 2; p[5] = 8; put32(p + 9, media + 4);
    last_status = 0;
    send(0x1F, 2, p, 17);
    return last_status;
}

static void chunk(u32 seq, const u8 *d, u32 n, int corrupt)
{
    static u8 p[4100];
    p[0] = seq >> 8; p[1] = seq;
    memcpy(p + 2, d, n);
    put32(p + 2 + n, tf_sum(p, n + 2));
    p[2] ^= corrupt;
    send(0x1F, 1, p, n + 6);
}

static u32 upload(u32 media, int glitch)
{
    put32(blob, media);
    for (u32 i = 0; i < media; i++) { blob[4 + i] = (u8)(i * 7); }
    blob[4] = 0xFF; blob[5] = 0xD8; blob[media + 2] = 0xFF; blob[media + 3] = 0xD9;
    if (start(media) != 1000) { return last_status; }
    u32 seq = 1;
    for (u32 o = 0; o < media + 4; o += 4000, seq++) {
        u32 n = media + 4 - o < 4000 ? media + 4 - o : 4000;
        if (glitch && seq == 2) {
            chunk(seq, blob + o, n, 1);
            assert(last_status == 1001);            /* asks for the same chunk again */
        }
        chunk(seq, blob + o, n, 0);
        assert(last_status == 1000 + seq);
    }
    u8 sum[4];
    put32(sum, tf_sum(blob, media + 4));
    send(0x1F, 3, sum, 4);
    g_tony_media_dirty = 0;                          /* the UI task consumes it */
    return last_status;
}

static void reboot(void)
{
    memset(&g_tony_dir, 0, sizeof(g_tony_dir));
    media_ready = 0;
    media_slot = 1;
    tony_media_init();
}

static void blank(void)
{
    memset(flash, 0xFF, sizeof(flash));
    reboot();
    assert(media_ready && g_tony_dir.count == 0);
}

static void abort_mid_erase(void)
{
    now_ms += 7000;
    assert(!tony_fitpro_rx_abort());
}

int main(void)
{
    tony_fitpro_ccc_set(1);
    tony_dbg_ccc_set(1);

    /* A good upload, with one corrupted chunk, survives a restart byte for byte. */
    blank();
    assert(upload(9000, 1) == 2);
    reboot();
    assert(g_tony_dir.count == 1 && g_tony_dir.items[0].len == 9000);
    assert(!memcmp(flash + g_tony_dir.items[0].off, blob + 4, 9000));

    /* Power lost while the directory is being saved: the old one is still there. */
    power_cut = 1;
    assert(tony_media_delete(0, 0) < 0);
    power_cut = 0;
    reboot();
    assert(media_ready && g_tony_dir.count == 1);

    /* A flipped bit in the newest directory falls back to the previous one. */
    assert(upload(5000, 0) == 2 && g_tony_dir.count == 2);
    flash[(media_slot ? TONY_DIR_ADDR_B : TONY_DIR_ADDR_A) + 9] ^= 1;
    reboot();
    assert(media_ready && g_tony_dir.count == 1);

    /* Both copies bad: refuse uploads until formatted, never guess. */
    flash[TONY_DIR_ADDR_A] = flash[TONY_DIR_ADDR_B] = 0;
    reboot();
    assert(!media_ready && upload(5000, 0) == 5);
    assert(tony_media_reset() == 0 && media_ready && g_tony_dir.count == 0);

    /* Full by size, then a deleted hole is reused without touching its neighbours. */
    blank();
    assert(upload(60000, 0) == 2 && upload(60000, 0) == 2 && upload(60000, 0) == 2);
    assert(upload(60000, 0) == 5);
    u32 hole = g_tony_dir.items[1].off;
    assert(tony_media_delete(1, 0) == 0 && upload(60000, 0) == 2);
    assert(g_tony_dir.items[2].off == hole && tony_dir_valid(&g_tony_dir));

    /* Full by count. */
    blank();
    for (int i = 0; i < TONY_MAX_ITEMS; i++) { assert(upload(100, 0) == 2); }
    assert(upload(100, 0) == 5);

    /* The UI times out during a slow erase: the upload goes on and memory stays intact. */
    blank();
    during_erase = abort_mid_erase;
    assert(start(50000) == 1000);
    during_erase = NULL;
    assert(tf_buffered == 0 && g_tony_rx_active && now_ms - g_tony_rx_last_ms < 6000);
    assert(tony_fitpro_rx_abort() && !g_tony_rx_active);

    /* Two frames in one write are both handled. */
    u8 two[32];
    u8 on = 1, clk[4];
    put32(clk, 9u << 12 | 15u << 6);
    u32 n = frame(two, 0x12, 11, &on, 1);
    n += frame(two + n, 0x12, 1, clk, 4);
    tony_fitpro_rx(two, n);
    assert(g_tony_find_active && g_tony_clock_word == (9u << 12 | 15u << 6) && g_tony_clock_ms == now_ms);

    /* Destructive commands need Settings open on the badge, and it cannot be opened remotely. */
    const char *cmds[] = { "clear", "ota", "reboot", "page 9", "page 09" };
    g_tony_cur_page = 0;
    for (int i = 0; i < 5; i++) {
        dbg_out[0] = 0;
        tony_dbg_rx((const u8 *)cmds[i], (u16)strlen(cmds[i]));
        assert(g_tony_dbg_cmd == 0 && !strncmp(dbg_out, "DENIED", 6));
    }
    tony_dbg_rx((const u8 *)"stat", 4);
    assert(g_tony_dbg_cmd == 4);
    g_tony_cur_page = TONY_DBG_SETTINGS_PAGE;
    tony_dbg_rx((const u8 *)"clear\n", 6);
    assert(g_tony_dbg_cmd == 3);

    puts("fitpro: all checks passed");
    return 0;
}
