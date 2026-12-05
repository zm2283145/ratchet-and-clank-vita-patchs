#include <psp2/ctrl.h>
#include <psp2/display.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/threadmgr.h>
#include <stdint.h>
#include <string.h>
#include <taihen.h>

/* Optional 60 fps mode for RC1, RC2 and RC3, toggled with L+R+SELECT.
 *
 * The Vita ports keep the PS2/PS3 60 Hz game tick. In gameplay they set a
 * half-rate byte: the per-tick function then skips drawing on every other
 * tick (and the skipped sound_update that rc1/rc2_audio_fixes.c address),
 * and the display submit presents each drawn frame for two vblanks
 * (mode 1). With the byte reported as clear and the submit using one vblank
 * (mode 0) every tick is drawn and presented, so the game runs at 60 fps at
 * the normal speed. Clearing only the byte gives slow motion; changing only
 * the display mode runs the game twice as fast.
 *
 * Game speed stays tied to presented frames, so if the GPU cannot finish a
 * frame within one vblank the game slows down, as PS2 games do. Hardware
 * testing found RC1 at about 45 fps on stock clocks; it needs the CPU at
 * 444 MHz and the GPU at 222 MHz, set with an overclocking plugin such as
 * PSVshell. The mode is on by default;
 * toggling it shows a short notice in the top-left corner and saves the
 * choice in RC60_SETTING. */
#define RC60_DIR       "ux0:data/rc_collection_fixes"
#define RC60_SETTING   RC60_DIR "/60fps.txt"
#define RC60_BUTTONS   (SCE_CTRL_LTRIGGER | SCE_CTRL_RTRIGGER | SCE_CTRL_SELECT)
#define RC60_OSD_US    3000000u
#define RC60_DISPLAY_LIBRARY_NID      0x5ED8F994u
#define RC60_DISPLAY_SET_FRAME_NID    0xF51523CBu
#define RC60_DISPLAY_USER_LIBRARY_NID 0x4FAACD11u
#define RC60_DISPLAY_USER_SET_FRAME_NID 0x7A410B64u

typedef struct Rc60GameSpec {
    uint32_t text_filesz;
    uint32_t text_memsz;
    uint32_t half_rate_getter;
    uint32_t display_submit;
    uint32_t half_rate_data; /* offset of the byte from the data segment */
} Rc60GameSpec;

static const Rc60GameSpec rc60_games[] = {
    {0x00604DA4u, 0x00604DACu, 0x00095B7Cu, 0x0001D31Eu, 0x00005630u}, /* RC1 */
    {0x00FD58A4u, 0x00FD58ACu, 0x0099D778u, 0x0001C34Eu, 0x0000D540u}, /* RC2 */
    {0x007F93C4u, 0x007F93CCu, 0x000DDBD4u, 0x0001D22Eu, 0x0000DE20u}, /* RC3 */
};

/* push {r4-r6,lr}; sub sp, #0x18; movs r1, #0x18; str r1, [sp];
 * adds r4, r0, #0; ldr r5, [r4] */
static const uint8_t rc60_submit_prologue[] = {0x70, 0xB5, 0x86, 0xB0,
                                               0x18, 0x21, 0x00, 0x91,
                                               0x04, 0x1C, 0x25, 0x68};
/* ldrb r0, [r0]; bx lr (after movw/movt r0, #flag) */
static const uint8_t rc60_getter_tail[] = {0x00, 0x78, 0x70, 0x47};

static tai_hook_ref_t rc60_getter_ref;
static tai_hook_ref_t rc60_submit_ref;
static tai_hook_ref_t rc60_setfb_ref;
static tai_hook_ref_t rc60_setfb_user_ref;
static SceUID rc60_getter_uid = -1;
static SceUID rc60_submit_uid = -1;
static SceUID rc60_setfb_uid = -1;
static SceUID rc60_setfb_user_uid = -1;
static SceUID rc60_thread_uid = -1;
static volatile int rc60_running;
static volatile int rc60_enabled;
static volatile uint64_t rc60_osd_until;
static const volatile uint8_t *rc60_half_rate;

static int rc60_getter_hook(void) {
    if (rc60_enabled)
        return 0;
    return TAI_CONTINUE(int, rc60_getter_ref);
}

static int rc60_submit_hook(uint32_t *state) {
    int result;
    uint32_t saved;
    if (!rc60_enabled || state == NULL || state[1] != 1u ||
        *rc60_half_rate == 0u)
        return TAI_CONTINUE(int, rc60_submit_ref, state);
    saved = state[1];
    state[1] = 0u;
    result = TAI_CONTINUE(int, rc60_submit_ref, state);
    state[1] = saved;
    return result;
}

/* 5x7 glyphs, bit 4 is the leftmost column. */
static uint8_t rc60_glyph_row(char c, int row) {
    static const char chars[] = "60FPSMODEN:";
    static const uint8_t glyphs[][7] = {
        {14, 16, 16, 30, 17, 17, 14}, /* 6 */
        {14, 17, 19, 21, 25, 17, 14}, /* 0 */
        {31, 16, 16, 30, 16, 16, 16}, /* F */
        {30, 17, 17, 30, 16, 16, 16}, /* P */
        {15, 16, 16, 14, 1, 1, 30},   /* S */
        {17, 27, 21, 21, 17, 17, 17}, /* M */
        {14, 17, 17, 17, 17, 17, 14}, /* O */
        {30, 17, 17, 17, 17, 17, 30}, /* D */
        {31, 16, 16, 30, 16, 16, 31}, /* E */
        {17, 25, 21, 19, 17, 17, 17}, /* N */
        {0, 12, 12, 0, 12, 12, 0},    /* : */
    };
    const char *p = strchr(chars, c);
    return (c != '\0' && p != NULL) ? glyphs[p - chars][row] : 0u;
}

static void rc60_fill(uint32_t *pixels, unsigned int pitch, int x, int y,
                      int w, int h, uint32_t color) {
    int px;
    int py;
    for (py = 0; py < h; ++py) {
        uint32_t *line = pixels + (unsigned int)(y + py) * pitch + x;
        for (px = 0; px < w; ++px)
            line[px] = color;
    }
}

static void rc60_draw_osd(const SceDisplayFrameBuf *fb) {
    const char *text = rc60_enabled ? "60 FPS MODE: ON" : "60 FPS MODE: OFF";
    uint32_t *pixels;
    int scale;
    int len;
    int x;
    int y;
    int row;
    int col;
    int i;

    if (rc60_osd_until == 0u || fb == NULL || fb->base == NULL ||
        fb->pixelformat != SCE_DISPLAY_PIXELFORMAT_A8B8G8R8 ||
        fb->width < 480u || fb->height < 272u || fb->pitch < fb->width)
        return;
    if ((uint64_t)sceKernelGetSystemTimeWide() >= rc60_osd_until) {
        rc60_osd_until = 0u;
        return;
    }
    pixels = (uint32_t *)fb->base;
    scale = fb->width >= 900u ? 3 : 2;
    len = (int)strlen(text);
    x = 12 * scale;
    y = 10 * scale;
    rc60_fill(pixels, fb->pitch, x - 4 * scale, y - 3 * scale,
              (len * 6 + 7) * scale, 13 * scale, 0xFF181818u);
    rc60_fill(pixels, fb->pitch, x - 4 * scale, y - 3 * scale,
              (len * 6 + 7) * scale, scale,
              rc60_enabled ? 0xFF20D040u : 0xFF4040E0u);
    for (i = 0; i < len; ++i, x += 6 * scale)
        for (row = 0; row < 7; ++row) {
            uint8_t bits = rc60_glyph_row(text[i], row);
            for (col = 0; col < 5; ++col)
                if (bits & (1u << (4 - col)))
                    rc60_fill(pixels, fb->pitch, x + col * scale,
                              y + row * scale, scale, scale, 0xFFFFFFFFu);
        }
}

static int rc60_setfb_hook(const SceDisplayFrameBuf *fb, int sync) {
    rc60_draw_osd(fb);
    return TAI_CONTINUE(int, rc60_setfb_ref, fb, sync);
}

static int rc60_setfb_user_hook(const SceDisplayFrameBuf *fb, int sync) {
    rc60_draw_osd(fb);
    return TAI_CONTINUE(int, rc60_setfb_user_ref, fb, sync);
}

static int rc60_load_setting(void) {
    char c = '1';
    SceUID fd = sceIoOpen(RC60_SETTING, SCE_O_RDONLY, 0);
    if (fd < 0)
        return 1;
    sceIoRead(fd, &c, 1);
    sceIoClose(fd);
    return c != '0';
}

static void rc60_save_setting(int enabled) {
    SceUID fd;
    sceIoMkdir(RC60_DIR, 0777);
    sceIoRemove(RC60_SETTING);
    fd = sceIoOpen(RC60_SETTING, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC,
                   0666);
    if (fd >= 0) {
        sceIoWrite(fd, enabled ? "1" : "0", 1);
        sceIoClose(fd);
    }
}

static int rc60_worker(SceSize argc, void *args) {
    int held = 0;
    (void)argc;
    (void)args;
    while (rc60_running) {
        SceCtrlData pad;
        memset(&pad, 0, sizeof(pad));
        if (sceCtrlPeekBufferPositive(0, &pad, 1) > 0) {
            int combo = (pad.buttons & RC60_BUTTONS) == RC60_BUTTONS;
            if (combo && !held) {
                rc60_enabled = !rc60_enabled;
                rc60_osd_until = (uint64_t)sceKernelGetSystemTimeWide() + RC60_OSD_US;
                rc60_save_setting(rc60_enabled);
            }
            held = combo;
        }
        sceKernelDelayThread(20000);
    }
    return 0;
}

static void rc60_release(void) {
    rc60_enabled = 0;
    if (rc60_setfb_user_uid >= 0)
        taiHookRelease(rc60_setfb_user_uid, rc60_setfb_user_ref);
    if (rc60_setfb_uid >= 0)
        taiHookRelease(rc60_setfb_uid, rc60_setfb_ref);
    if (rc60_submit_uid >= 0)
        taiHookRelease(rc60_submit_uid, rc60_submit_ref);
    if (rc60_getter_uid >= 0)
        taiHookRelease(rc60_getter_uid, rc60_getter_ref);
    rc60_setfb_user_uid = rc60_setfb_uid = -1;
    rc60_submit_uid = rc60_getter_uid = -1;
}

/* Decode the getter's movw/movt r0 pair so a relocated or different build
 * fails closed instead of hooking the wrong byte. */
static uint32_t rc60_thumb_imm16(const uint8_t *p) {
    uint16_t hw1 = (uint16_t)(p[0] | (p[1] << 8));
    uint16_t hw2 = (uint16_t)(p[2] | (p[3] << 8));
    return ((hw1 & 0xFu) << 12) | ((hw1 & 0x400u) << 1) |
           ((hw2 & 0x7000u) >> 4) | (hw2 & 0xFFu);
}

int module_start(SceSize argc, const void *args) {
    tai_module_info_t tai_info;
    SceKernelModuleInfo kernel_info;
    const Rc60GameSpec *game = NULL;
    const uint8_t *text;
    const uint8_t *getter;
    uintptr_t flag;
    unsigned int i;
    (void)argc;
    (void)args;

    memset(&tai_info, 0, sizeof(tai_info));
    tai_info.size = sizeof(tai_info);
    if (taiGetModuleInfo(TAI_MAIN_MODULE, &tai_info) < 0)
        return SCE_KERNEL_START_SUCCESS;
    memset(&kernel_info, 0, sizeof(kernel_info));
    kernel_info.size = sizeof(kernel_info);
    if (sceKernelGetModuleInfo(tai_info.modid, &kernel_info) < 0 ||
        !kernel_info.segments[0].vaddr || !kernel_info.segments[1].vaddr)
        return SCE_KERNEL_START_SUCCESS;
    for (i = 0; i < sizeof(rc60_games) / sizeof(rc60_games[0]); ++i)
        if (kernel_info.segments[0].filesz == rc60_games[i].text_filesz &&
            kernel_info.segments[0].memsz == rc60_games[i].text_memsz) {
            game = &rc60_games[i];
            break;
        }
    if (game == NULL)
        return SCE_KERNEL_START_SUCCESS;

    text = (const uint8_t *)kernel_info.segments[0].vaddr;
    getter = text + game->half_rate_getter;
    flag = (uintptr_t)kernel_info.segments[1].vaddr + game->half_rate_data;
    if (memcmp(text + game->display_submit, rc60_submit_prologue,
               sizeof(rc60_submit_prologue)) != 0 ||
        (getter[0] & 0xF0u) != 0x40u || (getter[4] & 0xF0u) != 0xC0u ||
        (getter[1] & 0xFBu) != 0xF2u || (getter[5] & 0xFBu) != 0xF2u ||
        (getter[3] & 0x0Fu) != 0u || (getter[7] & 0x0Fu) != 0u ||
        memcmp(getter + 8, rc60_getter_tail, sizeof(rc60_getter_tail)) != 0 ||
        (rc60_thumb_imm16(getter) | (rc60_thumb_imm16(getter + 4) << 16)) !=
            flag)
        return SCE_KERNEL_START_SUCCESS;
    rc60_half_rate = (const volatile uint8_t *)flag;

    rc60_getter_uid = taiHookFunctionOffset(&rc60_getter_ref, tai_info.modid,
                                            0, game->half_rate_getter, 1,
                                            rc60_getter_hook);
    rc60_submit_uid = taiHookFunctionOffset(&rc60_submit_ref, tai_info.modid,
                                            0, game->display_submit, 1,
                                            rc60_submit_hook);
    if (rc60_getter_uid < 0 || rc60_submit_uid < 0) {
        rc60_release();
        return SCE_KERNEL_START_SUCCESS;
    }
    rc60_setfb_uid = taiHookFunctionImport(
        &rc60_setfb_ref, TAI_MAIN_MODULE, RC60_DISPLAY_LIBRARY_NID,
        RC60_DISPLAY_SET_FRAME_NID, rc60_setfb_hook);
    rc60_setfb_user_uid = taiHookFunctionImport(
        &rc60_setfb_user_ref, TAI_MAIN_MODULE, RC60_DISPLAY_USER_LIBRARY_NID,
        RC60_DISPLAY_USER_SET_FRAME_NID, rc60_setfb_user_hook);

    rc60_enabled = rc60_load_setting();
    rc60_running = 1;
    rc60_thread_uid = sceKernelCreateThread("rc_60fps", rc60_worker,
                                            0x10000100, 0x1000, 0, 0, NULL);
    if (rc60_thread_uid < 0 ||
        sceKernelStartThread(rc60_thread_uid, 0, NULL) < 0) {
        rc60_running = 0;
        if (rc60_thread_uid >= 0)
            sceKernelDeleteThread(rc60_thread_uid);
        rc60_thread_uid = -1;
    }
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    rc60_running = 0;
    if (rc60_thread_uid >= 0) {
        sceKernelWaitThreadEnd(rc60_thread_uid, NULL, NULL);
        sceKernelDeleteThread(rc60_thread_uid);
        rc60_thread_uid = -1;
    }
    rc60_release();
    return SCE_KERNEL_STOP_SUCCESS;
}
