#include <psp2/kernel/modulemgr.h>
#include <stdint.h>
#include <string.h>
#include <taihen.h>

/* Offsets are relative to executable segment 0 of PCSA00133 rc2.self. */
#define RC2_SOUND_UPDATE_OFFSET 0x00A38918u
#define RC2_SOUND_UPDATE_SKIP   0x00A38934u
#define RC2_MUSIC_UPDATE_OFFSET 0x00A06640u
#define RC2_TEXT_FILESZ 0x00FD58A4u
#define RC2_TEXT_MEMSZ  0x00FD58ACu
/* Offsets are relative to data segment 1 (vaddr 0x81FD6000). */
#define RC2_SOUND_SKIP_FLAG 0x001E2814u
#define RC2_SOUND_BASE      0x001E74A0u
#define RC2_SOUND_STRIDE    0x70u
#define RC2_SOUND_STATE     0x74u
#define RC2_SLOT_COUNT      52

static const uint8_t rc2_old_sound_update[] = {0x2d, 0xe9, 0xf0, 0x4f,
                                               0x2d, 0xed, 0x04, 0x8a};
/* cbz r0; movw/movt r0, 0x821B8814; ldrb r0, [r0]; cbz r0 */
static const uint8_t rc2_old_sound_update_skip[] = {
    0x40, 0xb1, 0x48, 0xf6, 0x14, 0x00, 0xc8, 0xf2,
    0x1b, 0x20, 0x00, 0x78, 0x10, 0xb1};
static const uint8_t rc2_old_music_update[] = {0x2d, 0xe9, 0xf0, 0x41,
                                               0xf8, 0xb0};

static tai_hook_ref_t rc2_sound_update_ref;
static SceUID rc2_sound_update_hook_uid = -1;
static tai_hook_ref_t rc2_music_update_ref;
static SceUID rc2_music_update_hook_uid = -1;
static volatile int rc2_forcing_sound_update;
static uintptr_t rc2_data;

static int rc2_voice_request_pending(void) {
    int i;
    for (i = 0; i < RC2_SLOT_COUNT; ++i) {
        const uint8_t state =
            *(const volatile uint8_t *)(rc2_data + RC2_SOUND_BASE +
                                        (uintptr_t)i * RC2_SOUND_STRIDE +
                                        RC2_SOUND_STATE);
        if (state == 7u || state == 4u)
            return 1;
    }
    return 0;
}

/* Same Vita-only half-rate skip as RC1: resolve pending voice starts and
 * stops on skipped ticks, as PS2 does every tick; keep music cadence. */
static int rc2_sound_update_hook(int skip_allowed) {
    if ((skip_allowed & 0xFF) != 0 &&
        *(const volatile uint8_t *)(rc2_data + RC2_SOUND_SKIP_FLAG) != 0u &&
        rc2_voice_request_pending()) {
        int result;
        rc2_forcing_sound_update = 1;
        result = TAI_CONTINUE(int, rc2_sound_update_ref, 0);
        rc2_forcing_sound_update = 0;
        return result;
    }
    return TAI_CONTINUE(int, rc2_sound_update_ref, skip_allowed);
}

static void rc2_music_update_hook(void) {
    if (rc2_forcing_sound_update)
        return;
    TAI_CONTINUE(void, rc2_music_update_ref);
}

static void rc2_release_hooks(void) {
    if (rc2_sound_update_hook_uid >= 0) {
        taiHookRelease(rc2_sound_update_hook_uid, rc2_sound_update_ref);
        rc2_sound_update_hook_uid = -1;
    }
    if (rc2_music_update_hook_uid >= 0) {
        taiHookRelease(rc2_music_update_hook_uid, rc2_music_update_ref);
        rc2_music_update_hook_uid = -1;
    }
}

int module_start(SceSize argc, const void *args) {
    tai_module_info_t tai_info;
    SceKernelModuleInfo kernel_info;
    const uint8_t *base;
    SceUID modid;
    (void)argc;
    (void)args;

    memset(&tai_info, 0, sizeof(tai_info));
    tai_info.size = sizeof(tai_info);
    if (taiGetModuleInfo(TAI_MAIN_MODULE, &tai_info) < 0)
        return SCE_KERNEL_START_SUCCESS;

    modid = tai_info.modid;
    memset(&kernel_info, 0, sizeof(kernel_info));
    kernel_info.size = sizeof(kernel_info);
    if (sceKernelGetModuleInfo(modid, &kernel_info) < 0)
        return SCE_KERNEL_START_SUCCESS;

    /* Fail closed on the launcher, RC1, RC3, and different RC2 revisions. */
    if (!kernel_info.segments[0].vaddr || !kernel_info.segments[1].vaddr ||
        kernel_info.segments[0].filesz != RC2_TEXT_FILESZ ||
        kernel_info.segments[0].memsz != RC2_TEXT_MEMSZ)
        return SCE_KERNEL_START_SUCCESS;

    base = (const uint8_t *)kernel_info.segments[0].vaddr;
    if (memcmp(base + RC2_SOUND_UPDATE_OFFSET, rc2_old_sound_update,
               sizeof(rc2_old_sound_update)) != 0 ||
        memcmp(base + RC2_SOUND_UPDATE_SKIP, rc2_old_sound_update_skip,
               sizeof(rc2_old_sound_update_skip)) != 0 ||
        memcmp(base + RC2_MUSIC_UPDATE_OFFSET, rc2_old_music_update,
               sizeof(rc2_old_music_update)) != 0)
        return SCE_KERNEL_START_SUCCESS;

    rc2_data = (uintptr_t)kernel_info.segments[1].vaddr;
    rc2_music_update_hook_uid = taiHookFunctionOffset(
        &rc2_music_update_ref, modid, 0, RC2_MUSIC_UPDATE_OFFSET, 1,
        rc2_music_update_hook);
    if (rc2_music_update_hook_uid < 0) goto fail;
    rc2_sound_update_hook_uid = taiHookFunctionOffset(
        &rc2_sound_update_ref, modid, 0, RC2_SOUND_UPDATE_OFFSET, 1,
        rc2_sound_update_hook);
    if (rc2_sound_update_hook_uid < 0) goto fail;
    return SCE_KERNEL_START_SUCCESS;

fail:
    rc2_release_hooks();
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    rc2_release_hooks();
    return SCE_KERNEL_STOP_SUCCESS;
}
