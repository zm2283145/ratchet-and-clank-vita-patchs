#include <psp2/ctrl.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/threadmgr.h>
#include <stdint.h>
#include <string.h>
#include <taihen.h>

/* Offsets are relative to executable segment 0 of PCSA00133 rc1.self.  EU
 * RC1 (PCSF00484 eboot.bin) has the same layout up to 0x99980; the code after
 * it, including the functions in Rc1AudioLayout, sits 4 bytes later. */
#define STREAM_PLAY_OFFSET  0x00023F72u
#define MUSIC_PATH_OFFSET   0x005EB7A8u
#define STREAM_PREFLIGHT 0x00023FD4u
/* The stream wrapper's start-parameter builder and its call site there. */
#define STREAM_PARAMS_OFFSET 0x00023DCEu
#define STREAM_PARAMS_CALL   0x00024036u
#define STREAM_PARAMS_RETURN 0x0002403Au
/* Wrapper frame: file params at sp+8, start sub-params at sp+0x104. */
#define FILE_PARAMS_FROM_SUB 0xFCu
#define FILE_LOOP_COUNT      0x0Cu
#define STREAM_FLAG_LOOP     0x10u
/* Relative to segment 0 like SOUND_BASE: byte set on half-rate skip ticks. */
#define SOUND_SKIP_FLAG     0x008CB6D4u
#define RC1_TEXT_FILESZ 0x00604DA4u
#define RC1_TEXT_MEMSZ  0x00604DACu
/* Offsets are relative to data segment 1 (vaddr 0x81605000). */
#define MUSIC_STATE_DATA 0x002CB188u
#define LEVEL_DATA       0x002D1530u
#define SOUND_BASE      0x008D0220u
#define SOUND_STRIDE    0x70u
#define SOUND_VOICE     0x70u
#define SOUND_STATE     0x74u
#define SOUND_FLAGS     0x75u
#define SOUND_ID        0x7Eu
#define SOUND_OWNER     0x88u
#define SLOT_COUNT      30
#define RELEASE_DELAY_TICKS 4

/* Music state record (PS2 cd_read_state plus 0xC). */
#define MUS_SUSPENDED        0x0B
#define MUS_CROSSFADE        0x20
#define MUS_REQUESTED        0x22
#define MUS_PRIMARY          0x40
#define MUS_TRANSITION       0x78
#define CH_HANDLE            0x00
#define CH_TRACK             0x04
#define CH_VOLUME            0x06
#define CH_STATE             0x0A
#define CH_FADE              0x0C
#define CH_CROSSFADE_ENABLED 0x10
#define CH_POLL              0x14
#define CH_REMAINING         0x18
#define STREAM_FLAGS_PAUSED  0x0Cu

typedef struct Rc1AudioLayout {
    uint32_t music_update;
    uint32_t preseek_cb;
    uint32_t active_check;
    uint32_t sound_update;
    uint32_t sound_update_skip;
} Rc1AudioLayout;

static const Rc1AudioLayout rc1_audio_layouts[] = {
    {0x00123FB8u, 0x00124642u, 0x00151DC4u, 0x00151330u, 0x0015134Cu}, /* USA */
    {0x00123FBCu, 0x00124646u, 0x00151DC8u, 0x00151334u, 0x00151350u}, /* EU */
};

static const uint8_t old_music_update[] = {0x2d, 0xe9, 0xf0, 0x41};
static const uint8_t old_stream_preflight[] = {0xff, 0xf7, 0x7a, 0xfb};
static const uint8_t old_stream_params[] = {0x2d, 0xe9, 0xf0, 0x47};
/* add r0, sp, #0x104; mov r1, r6; mov r2, r8; movs r3, #0; bl 0x81023dce */
static const uint8_t old_stream_params_call[] = {
    0x41, 0xa8, 0x31, 0x1c, 0x42, 0x46, 0x00, 0x23, 0xff, 0xf7, 0xca, 0xfe};
static const uint8_t old_active_check[] = {0x10, 0xB5, 0x00, 0x29};
static const uint8_t old_sound_update[] = {0x2d, 0xe9, 0xf0, 0x4f,
                                           0x2d, 0xed, 0x02, 0x8a};
/* cbz r0; movw/movt r0, 0x818CB6D4; ldrb r0, [r0]; cbz r0 */
static const uint8_t old_sound_update_skip[] = {
    0x40, 0xb1, 0x4b, 0xf2, 0xd4, 0x60, 0xc8, 0xf2,
    0x8c, 0x10, 0x00, 0x78, 0x10, 0xb1};
static const uint8_t old_preseek_cb[] = {0x39, 0xb1, 0x08, 0x60};
static const char music_path_format[] = "rc1/psp2data/level%d/music[%d].xvag";
/* The real asynchronous open still runs; skip its preceding open/stat/close. */
static const uint8_t skip_stream_preflight[] = {0x01, 0x20, 0x00, 0x21};

typedef void (*stream_play_fn)(const char *path, int unused1, int unused2,
                               int unused3, int volume, int zero, int one,
                               int chain, unsigned int flags,
                               void (*callback)(int, void *), void *userdata);

typedef struct TrackedLoop {
    int32_t voice;
    int16_t sound_id;
    uintptr_t owner;
    uint8_t armed;
} TrackedLoop;

static SceUID preflight_injection = -1;
static tai_hook_ref_t stream_params_ref;
static SceUID stream_params_hook_uid = -1;
static tai_hook_ref_t music_update_ref;
static SceUID music_update_hook_uid = -1;
static volatile uint8_t *music_state;
static const volatile int32_t *current_level;
static stream_play_fn stream_play;
static void (*preseek_callback)(int, void *);
static tai_hook_ref_t active_check_ref;
static SceUID active_check_hook_uid = -1;
static tai_hook_ref_t sound_update_ref;
static SceUID sound_update_hook_uid = -1;
static volatile int forcing_sound_update;
static volatile int fix_running;
static SceUID fix_thread = -1;
static uintptr_t rc1_base;

/* RC1 considers states 1 and 2 active but overlooks state 7 (starting).
 * A second start then replaces the owner's remembered slot, leaving the
 * first looping voice without a matching stop. Preserve all other behavior. */
static int active_check_hook(const void *owner, int index) {
    if (index >= 0 && index < SLOT_COUNT && owner != NULL) {
        const volatile uint8_t *slot =
            (const volatile uint8_t *)(rc1_base + SOUND_BASE +
                                       (uintptr_t)index * SOUND_STRIDE);
        if (slot[SOUND_STATE] == 7u &&
            *(const volatile uintptr_t *)(slot + SOUND_OWNER) ==
                (uintptr_t)owner)
            return 1;
    }
    return TAI_CONTINUE(int, active_check_ref, owner, index);
}

static int voice_request_pending(void) {
    int i;
    for (i = 0; i < SLOT_COUNT; ++i) {
        const uint8_t state =
            *(const volatile uint8_t *)(rc1_base + SOUND_BASE +
                                        (uintptr_t)i * SOUND_STRIDE +
                                        SOUND_STATE);
        if (state == 7u || state == 4u)
            return 1;
    }
    return 0;
}

/* The Vita port added a skip argument to sound_update. In half-rate mode it
 * returns early every other 60 Hz tick while mobys still update every tick.
 * PS2/PS3 run it every tick, so a start (state 7) or stop (state 4) request
 * is resolved before its owner checks the voice again. On a skipped tick,
 * run the update only when such a request is pending; the nested
 * music_Update is suppressed so music keeps its existing cadence. */
static int sound_update_hook(int skip_allowed) {
    if ((skip_allowed & 0xFF) != 0 &&
        *(const volatile uint8_t *)(rc1_base + SOUND_SKIP_FLAG) != 0u &&
        voice_request_pending()) {
        int result;
        forcing_sound_update = 1;
        result = TAI_CONTINUE(int, sound_update_ref, 0);
        forcing_sound_update = 0;
        return result;
    }
    return TAI_CONTINUE(int, sound_update_ref, skip_allowed);
}

static void release_active_check_hook(void) {
    if (sound_update_hook_uid >= 0) {
        taiHookRelease(sound_update_hook_uid, sound_update_ref);
        sound_update_hook_uid = -1;
    }
    if (active_check_hook_uid >= 0) {
        taiHookRelease(active_check_hook_uid, active_check_ref);
        active_check_hook_uid = -1;
    }
}

/* music_StartTrackBody asks for a looping body with flag 0x10 (PS2 0x04),
 * but the Vita stream wrapper never stores a loop count, so the body ends
 * after one pass and music_Update restarts the intro. When the builder is
 * called from that wrapper with the loop flag, set the wrapper's file-param
 * loop count to -1 (loop forever), as PS2 does for the body stream. */
static int stream_params_hook(uint8_t *sub_params, unsigned int flags, int a2,
                              int a3, int a4, int a5) {
    if ((flags & STREAM_FLAG_LOOP) != 0u &&
        ((uintptr_t)__builtin_return_address(0) & ~(uintptr_t)1) ==
            rc1_base + STREAM_PARAMS_RETURN)
        *(int32_t *)(sub_params - FILE_PARAMS_FROM_SUB + FILE_LOOP_COUNT) = -1;
    return TAI_CONTINUE(int, stream_params_ref, sub_params, flags, a2, a3, a4,
                        a5);
}

static void release_injections(void) {
    if (stream_params_hook_uid >= 0) {
        taiHookRelease(stream_params_hook_uid, stream_params_ref);
        stream_params_hook_uid = -1;
    }
    if (music_update_hook_uid >= 0) {
        taiHookRelease(music_update_hook_uid, music_update_ref);
        music_update_hook_uid = -1;
    }
    if (preflight_injection >= 0) {
        taiInjectRelease(preflight_injection);
        preflight_injection = -1;
    }
}

#define M16(off) (*(volatile int16_t *)(music_state + (off)))
#define M32(off) (*(volatile int32_t *)(music_state + (off)))

static char *append_text(char *out, const char *text) {
    while (*text)
        *out++ = *text++;
    return out;
}

static char *append_int(char *out, int value) {
    char digits[12];
    unsigned int magnitude = (unsigned int)value;
    int count = 0;
    if (value < 0) {
        *out++ = '-';
        magnitude = 0u - magnitude;
    }
    do {
        digits[count++] = (char)('0' + magnitude % 10u);
        magnitude /= 10u;
    } while (magnitude != 0u);
    while (count > 0)
        *out++ = digits[--count];
    return out;
}

/* PS2 music_PreseekTrack / PS3 inlined equivalent: open the next area's track
 * paused so crossfade state 4 can resume it as the transition sting ends. */
static void preseek_track(int track) {
    char path[64];
    char *out;
    const int16_t volume = M16(MUS_PRIMARY + CH_VOLUME);

    M32(MUS_PRIMARY + CH_HANDLE) = -1;
    M16(MUS_PRIMARY + CH_STATE) = 1;
    M16(MUS_PRIMARY + CH_TRACK) = (int16_t)track;
    M32(MUS_PRIMARY + CH_POLL) = 10;
    M32(MUS_PRIMARY + CH_REMAINING) = 0xBB80;
    M16(MUS_PRIMARY + CH_CROSSFADE_ENABLED) = 0;

    out = append_text(path, "rc1/psp2data/level");
    out = append_int(out, *current_level);
    out = append_text(out, "/music[");
    out = append_int(out, track);
    out = append_text(out, "].xvag");
    *out = '\0';

    stream_play(path, 0, 0, 0, volume, 0, 1, 0, STREAM_FLAGS_PAUSED,
                preseek_callback, (void *)(music_state + MUS_PRIMARY));
}

/* Vita music_Update dropped crossfade case 3's preseek, leaving case 4 waiting
 * for a stream that was never opened. Run the PS2/PS3 case 3 first; the
 * original update then continues with case 4 unchanged. */
static void restore_transition_preseek(void) {
    const int32_t primary_handle = M32(MUS_PRIMARY + CH_HANDLE);
    const int16_t primary_state = M16(MUS_PRIMARY + CH_STATE);
    const int32_t transition_handle = M32(MUS_TRANSITION + CH_HANDLE);
    const int16_t transition_state = M16(MUS_TRANSITION + CH_STATE);
    const int16_t transition_cfe = M16(MUS_TRANSITION + CH_CROSSFADE_ENABLED);
    const int16_t crossfade = M16(MUS_CROSSFADE);

    if (music_state[MUS_SUSPENDED] != 0)
        return;
    if (primary_state == 9 || primary_handle == -1 ||
        (M16(MUS_PRIMARY + CH_FADE) & 0x8000) || (primary_state & 0x8000) ||
        (M16(MUS_TRANSITION + CH_FADE) & 0x8000) ||
        (transition_state & 0x8000))
        return;

    if (crossfade == 3) {
        if (primary_state == 0 &&
            (transition_cfe != 0 || transition_handle == 0)) {
            const int8_t requested = (int8_t)music_state[MUS_REQUESTED];
            if (primary_handle == 0 && requested >= 0)
                preseek_track(requested);
            music_state[MUS_REQUESTED] = 0xFF;
            M16(MUS_CROSSFADE) = 4;
        }
    } else if (crossfade == 4 && primary_state == 0 && primary_handle == 0 &&
               (transition_state != 4 || transition_handle == 0)) {
        /* The preseek open failed. Release the crossfade once the sting ends
         * so music_Update's idle path starts the already-selected track. */
        M16(MUS_CROSSFADE) = 0;
    }
}

static void music_update_hook(void) {
    if (forcing_sound_update)
        return;
    restore_transition_preseek();
    TAI_CONTINUE(void, music_update_ref);
}

static volatile uint8_t *slot_address(int index) {
    return (volatile uint8_t *)(rc1_base + SOUND_BASE +
                                (uintptr_t)index * SOUND_STRIDE);
}

static void clear_tracking(TrackedLoop tracked[SLOT_COUNT]) {
    memset(tracked, 0, sizeof(TrackedLoop) * SLOT_COUNT);
}

static void remember_weapon_loops(TrackedLoop tracked[SLOT_COUNT]) {
    int i;
    for (i = 0; i < SLOT_COUNT; ++i) {
        volatile uint8_t *slot = slot_address(i);
        const uint8_t state = slot[SOUND_STATE];
        const uint8_t flags = slot[SOUND_FLAGS];
        const int16_t sound_id =
            *(const volatile int16_t *)(slot + SOUND_ID);
        const uintptr_t owner =
            *(const volatile uintptr_t *)(slot + SOUND_OWNER);

        if ((state == 1u || state == 2u) && flags == 4u && owner != 0u &&
            (sound_id == 0 || sound_id == 4)) {
            tracked[i].voice =
                *(const volatile int32_t *)(slot + SOUND_VOICE);
            tracked[i].sound_id = sound_id;
            tracked[i].owner = owner;
            tracked[i].armed = 1u;
        }
    }
}

static void stop_stale_weapon_loops(TrackedLoop tracked[SLOT_COUNT]) {
    int i;
    for (i = 0; i < SLOT_COUNT; ++i) {
        volatile uint8_t *slot;
        uint8_t state;
        int32_t voice;
        int16_t sound_id;
        uintptr_t owner;

        if (!tracked[i].armed)
            continue;

        slot = slot_address(i);
        state = slot[SOUND_STATE];
        voice = *(const volatile int32_t *)(slot + SOUND_VOICE);
        sound_id = *(const volatile int16_t *)(slot + SOUND_ID);
        owner = *(const volatile uintptr_t *)(slot + SOUND_OWNER);

        /* Match the complete identity before requesting RC1's native stop. */
        if ((state == 1u || state == 2u) &&
            voice == tracked[i].voice && sound_id == tracked[i].sound_id &&
            owner == tracked[i].owner && slot[SOUND_FLAGS] == 4u)
            slot[SOUND_STATE] = 4u;
    }
    clear_tracking(tracked);
}

static int fix_main(SceSize argc, void *args) {
    TrackedLoop tracked[SLOT_COUNT];
    SceCtrlData pad;
    uint32_t previous_buttons = 0;
    unsigned int release_delay = 0;
    (void)argc;
    (void)args;

    clear_tracking(tracked);
    memset(&pad, 0, sizeof(pad));
    while (fix_running) {
        const int was_firing =
            (previous_buttons & SCE_CTRL_CIRCLE) != 0;
        int is_firing;

        sceCtrlPeekBufferPositive(0, &pad, 1);
        is_firing = (pad.buttons & SCE_CTRL_CIRCLE) != 0;

        if (is_firing && !was_firing) {
            if (release_delay != 0)
                stop_stale_weapon_loops(tracked);
            clear_tracking(tracked);
            release_delay = 0;
        }
        if (is_firing) {
            remember_weapon_loops(tracked);
        } else if (was_firing) {
            release_delay = RELEASE_DELAY_TICKS;
        } else if (release_delay != 0) {
            --release_delay;
            if (release_delay == 0)
                stop_stale_weapon_loops(tracked);
        }

        previous_buttons = pad.buttons;
        sceKernelDelayThread(10000);
    }
    return 0;
}

static void stop_fix_thread(void) {
    fix_running = 0;
    if (fix_thread >= 0) {
        sceKernelWaitThreadEnd(fix_thread, NULL, NULL);
        sceKernelDeleteThread(fix_thread);
        fix_thread = -1;
    }
}

int module_start(SceSize argc, const void *args) {
    tai_module_info_t tai_info;
    SceKernelModuleInfo kernel_info;
    const uint8_t *base;
    uint8_t *data;
    const Rc1AudioLayout *layout = NULL;
    unsigned int i;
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

    /* Fail closed on the launcher, RC2, RC3, and different RC1 revisions. */
    if (!kernel_info.segments[0].vaddr ||
        kernel_info.segments[0].filesz != RC1_TEXT_FILESZ ||
        kernel_info.segments[0].memsz != RC1_TEXT_MEMSZ)
        return SCE_KERNEL_START_SUCCESS;

    base = (const uint8_t *)kernel_info.segments[0].vaddr;
    data = (uint8_t *)kernel_info.segments[1].vaddr;
    for (i = 0; i < sizeof(rc1_audio_layouts) / sizeof(rc1_audio_layouts[0]);
         ++i) {
        const Rc1AudioLayout *candidate = &rc1_audio_layouts[i];
        if (memcmp(base + candidate->music_update, old_music_update,
                   sizeof(old_music_update)) == 0 &&
            memcmp(base + candidate->preseek_cb, old_preseek_cb,
                   sizeof(old_preseek_cb)) == 0 &&
            memcmp(base + candidate->active_check, old_active_check,
                   sizeof(old_active_check)) == 0 &&
            memcmp(base + candidate->sound_update, old_sound_update,
                   sizeof(old_sound_update)) == 0 &&
            memcmp(base + candidate->sound_update_skip, old_sound_update_skip,
                   sizeof(old_sound_update_skip)) == 0) {
            layout = candidate;
            break;
        }
    }
    if (data == NULL || layout == NULL ||
        memcmp(base + MUSIC_PATH_OFFSET, music_path_format,
               sizeof(music_path_format)) != 0 ||
        memcmp(base + STREAM_PREFLIGHT, old_stream_preflight,
               sizeof(old_stream_preflight)) != 0 ||
        memcmp(base + STREAM_PARAMS_OFFSET, old_stream_params,
               sizeof(old_stream_params)) != 0 ||
        memcmp(base + STREAM_PARAMS_CALL - 8, old_stream_params_call,
               sizeof(old_stream_params_call)) != 0)
        return SCE_KERNEL_START_SUCCESS;

    music_state = data + MUSIC_STATE_DATA;
    current_level = (const volatile int32_t *)(data + LEVEL_DATA);
    stream_play = (stream_play_fn)(uintptr_t)(base + STREAM_PLAY_OFFSET + 1);
    preseek_callback =
        (void (*)(int, void *))(uintptr_t)(base + layout->preseek_cb + 1);

    preflight_injection = taiInjectData(modid, 0, STREAM_PREFLIGHT,
                                        skip_stream_preflight,
                                        sizeof(skip_stream_preflight));
    if (preflight_injection < 0) goto fail;
    music_update_hook_uid = taiHookFunctionOffset(
        &music_update_ref, modid, 0, layout->music_update, 1,
        music_update_hook);
    if (music_update_hook_uid < 0) goto fail;

    rc1_base = (uintptr_t)base;
    stream_params_hook_uid = taiHookFunctionOffset(
        &stream_params_ref, modid, 0, STREAM_PARAMS_OFFSET, 1,
        stream_params_hook);
    if (stream_params_hook_uid < 0) goto fail;
    active_check_hook_uid = taiHookFunctionOffset(
        &active_check_ref, modid, 0, layout->active_check, 1,
        active_check_hook);
    if (active_check_hook_uid < 0) goto fail;
    sound_update_hook_uid = taiHookFunctionOffset(
        &sound_update_ref, modid, 0, layout->sound_update, 1,
        sound_update_hook);
    if (sound_update_hook_uid < 0) goto fail;
    fix_running = 1;
    fix_thread = sceKernelCreateThread("rc1_audio_fixes", fix_main,
                                       0x10000100, 0x4000, 0, 0, NULL);
    if (fix_thread < 0) goto fail;
    if (sceKernelStartThread(fix_thread, 0, NULL) < 0) {
        sceKernelDeleteThread(fix_thread);
        fix_thread = -1;
        goto fail;
    }
    return SCE_KERNEL_START_SUCCESS;

fail:
    fix_running = 0;
    release_active_check_hook();
    release_injections();
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    stop_fix_thread();
    release_active_check_hook();
    release_injections();
    return SCE_KERNEL_STOP_SUCCESS;
}
