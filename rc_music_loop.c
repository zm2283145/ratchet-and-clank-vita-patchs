#include <psp2/kernel/modulemgr.h>
#include <stdint.h>
#include <string.h>
#include <taihen.h>

/*
 * RC2/RC3 music body loop fix.
 *
 * RC2 and RC3 share RC1's Vita stream wrapper and SndStream library (built
 * Sep 5 2013). Their music body start queues the body behind the intro with
 * loop flag 0x10 when the track asks to loop, but the wrapper zeroes the
 * file-param loop count and never sets it, so the body plays once. When the
 * wrapper's start-parameter builder is called with the loop flag, set that
 * loop count to -1 (loop forever). RC1 has the same fix in rc1_audio_fixes.c.
 */

/* Wrapper frame: file params at sp+8, start sub-params at sp+0x104. */
#define RCML_FILE_PARAMS_FROM_SUB 0xFCu
#define RCML_FILE_LOOP_COUNT      0x0Cu
#define RCML_STREAM_FLAG_LOOP     0x10u

typedef struct RcMusicLoopSpec {
    uint32_t text_filesz;
    uint32_t text_memsz;
    uint32_t params_builder; /* offsets relative to executable segment 0 */
    uint32_t params_return;
} RcMusicLoopSpec;

static const RcMusicLoopSpec rcml_games[] = {
    {0x00FD58A4u, 0x00FD58ACu, 0x00023098u, 0x00023304u}, /* RC2 */
    {0x007F93C4u, 0x007F93CCu, 0x0067689Cu, 0x00676B08u}, /* RC3 */
};

static const uint8_t rcml_old_builder[] = {0x2d, 0xe9, 0xf0, 0x47};
/* add r0, sp, #0x104; mov r1, r6; mov r2, r8; movs r3, #0; bl builder */
static const uint8_t rcml_old_call[] = {0x41, 0xa8, 0x31, 0x1c, 0x42, 0x46,
                                        0x00, 0x23, 0xff, 0xf7, 0xca, 0xfe};

static tai_hook_ref_t rcml_ref;
static SceUID rcml_hook_uid = -1;
static uintptr_t rcml_return;

static int rcml_params_hook(uint8_t *sub_params, unsigned int flags, int a2,
                            int a3, int a4, int a5) {
    if ((flags & RCML_STREAM_FLAG_LOOP) != 0u &&
        ((uintptr_t)__builtin_return_address(0) & ~(uintptr_t)1) ==
            rcml_return)
        *(int32_t *)(sub_params - RCML_FILE_PARAMS_FROM_SUB +
                     RCML_FILE_LOOP_COUNT) = -1;
    return TAI_CONTINUE(int, rcml_ref, sub_params, flags, a2, a3, a4, a5);
}

int module_start(SceSize argc, const void *args) {
    tai_module_info_t tai_info;
    SceKernelModuleInfo kernel_info;
    const RcMusicLoopSpec *spec = NULL;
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

    for (i = 0; i < sizeof(rcml_games) / sizeof(rcml_games[0]); ++i) {
        if (kernel_info.segments[0].filesz == rcml_games[i].text_filesz &&
            kernel_info.segments[0].memsz == rcml_games[i].text_memsz) {
            spec = &rcml_games[i];
            break;
        }
    }
    if (spec == NULL)
        return SCE_KERNEL_START_SUCCESS;

    base = (const uint8_t *)kernel_info.segments[0].vaddr;
    if (memcmp(base + spec->params_builder, rcml_old_builder,
               sizeof(rcml_old_builder)) != 0 ||
        memcmp(base + spec->params_return - sizeof(rcml_old_call),
               rcml_old_call, sizeof(rcml_old_call)) != 0)
        return SCE_KERNEL_START_SUCCESS;

    rcml_return = (uintptr_t)base + spec->params_return;
    rcml_hook_uid = taiHookFunctionOffset(&rcml_ref, tai_info.modid, 0,
                                          spec->params_builder, 1,
                                          rcml_params_hook);
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    if (rcml_hook_uid >= 0) {
        taiHookRelease(rcml_hook_uid, rcml_ref);
        rcml_hook_uid = -1;
    }
    return SCE_KERNEL_STOP_SUCCESS;
}
