#include <psp2/kernel/modulemgr.h>
#include <stdint.h>
#include <string.h>
#include <taihen.h>

/* All three games slide a hidden HUD element off its anchored edge by
 * ramp * (width + 20) units horizontally (PS2 apply_hud_slide_offset).  That
 * clears a 4:3 screen, but the Vita shows about 114 extra units on each side
 * of the 512-unit 2D space (see rc_fmv_widescreen.c), so elements such as the
 * RC1 O2 meter and Morph-o-Ray bar stop partly on screen.  Lengthen only the
 * outward horizontal slide; the shown position and the slide-in overshoot are
 * unchanged. */
#define HUD_WIDESCREEN_MARGIN 160
#define HUD_ELEM_WIDTH        0x58u
#define HUD_ELEM_FLAGS        0x60u
#define HUD_SLIDE_UP          1
#define HUD_SLIDE_DOWN        2
#define HUD_SLIDE_LEFT        4
#define HUD_SLIDE_RIGHT       8

typedef struct HudGameSpec {
    uint32_t text_filesz;
    uint32_t text_memsz;
    uint32_t slide_offset;
    const uint8_t *prologue;
} HudGameSpec;

/* push.w {r4-sl,lr}; ldr.w lr, [r0, #0x7c]; ldr.w sb, [r0, #0x60] */
static const uint8_t hud_rc1_prologue[] = {0x2d, 0xe9, 0xf0, 0x47, 0xd0, 0xf8,
                                           0x7c, 0xe0, 0xd0, 0xf8, 0x60, 0x90};
/* push.w {r4-fp,lr}; sub sp, #4; mov ip, r3; ldr r3, [r0, #0x7c]; ldr r4, [sp, #0x28] */
static const uint8_t hud_rc23_prologue[] = {0x2d, 0xe9, 0xf0, 0x4f, 0x81, 0xb0,
                                            0x9c, 0x46, 0xc3, 0x6f, 0x0a, 0x9c};

/* EU RC1 (PCSF00484) has the same segment sizes as USA RC1 but its code after
 * 0x99980 sits 4 bytes later, so the prologue check selects the entry. */
static const HudGameSpec hud_games[] = {
    {0x00604DA4u, 0x00604DACu, 0x000E6EEEu, hud_rc1_prologue}, /* RC1 USA */
    {0x00604DA4u, 0x00604DACu, 0x000E6EF2u, hud_rc1_prologue}, /* RC1 EU */
    {0x00FD58A4u, 0x00FD58ACu, 0x009B86B4u, hud_rc23_prologue}, /* RC2 */
    {0x007F93C4u, 0x007F93CCu, 0x0015253Au, hud_rc23_prologue}, /* RC3 */
};

static tai_hook_ref_t hud_slide_ref;
static SceUID hud_slide_hook_uid = -1;

static void hud_slide_hook(uint8_t *elem, int *x, int *y, int step,
                           int delta) {
    const int x_before = *x;
    int flags;
    int width;
    int dx;

    TAI_CONTINUE(void, hud_slide_ref, elem, x, y, step, delta);

    flags = *(const int32_t *)(elem + HUD_ELEM_FLAGS);
    if ((flags & (HUD_SLIDE_UP | HUD_SLIDE_DOWN)) != 0)
        return;
    width = *(const int32_t *)(elem + HUD_ELEM_WIDTH) + 20;
    dx = *x - x_before;
    if (width <= 0 || width > 1024)
        return;
    if (((flags & HUD_SLIDE_LEFT) != 0 && dx < 0) ||
        ((flags & HUD_SLIDE_LEFT) == 0 && (flags & HUD_SLIDE_RIGHT) != 0 &&
         dx > 0))
        *x = x_before + dx * (width + HUD_WIDESCREEN_MARGIN) / width;
}

int module_start(SceSize argc, const void *args) {
    tai_module_info_t tai_info;
    SceKernelModuleInfo kernel_info;
    const HudGameSpec *game = NULL;
    const uint8_t *base;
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
        !kernel_info.segments[0].vaddr)
        return SCE_KERNEL_START_SUCCESS;

    base = (const uint8_t *)kernel_info.segments[0].vaddr;
    for (i = 0; i < sizeof(hud_games) / sizeof(hud_games[0]); ++i) {
        if (kernel_info.segments[0].filesz == hud_games[i].text_filesz &&
            kernel_info.segments[0].memsz == hud_games[i].text_memsz &&
            memcmp(base + hud_games[i].slide_offset, hud_games[i].prologue,
                   sizeof(hud_rc1_prologue)) == 0) {
            game = &hud_games[i];
            break;
        }
    }
    if (game == NULL)
        return SCE_KERNEL_START_SUCCESS;

    hud_slide_hook_uid = taiHookFunctionOffset(
        &hud_slide_ref, tai_info.modid, 0, game->slide_offset, 1,
        hud_slide_hook);
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    if (hud_slide_hook_uid >= 0) {
        taiHookRelease(hud_slide_hook_uid, hud_slide_ref);
        hud_slide_hook_uid = -1;
    }
    return SCE_KERNEL_STOP_SUCCESS;
}
