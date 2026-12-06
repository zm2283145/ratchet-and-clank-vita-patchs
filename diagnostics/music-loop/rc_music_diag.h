/* ---- RC2/RC3 music stream diagnostic (hardware). Logging only: no game state is written. ---- */
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <stdio.h>

#define RCD_DIR "ux0:data/rc_collection_fixes"
#define RCD_LOG RCD_DIR "/music_trace.log"
#define RCD_MAX_OBJS 8
#define RCD_RING 64

typedef struct RcdSpec {
    uint32_t filesz;
    const char *name;
    uint32_t stream_update; /* SndStream per-stream state machine, r0 = stream object */
    uint32_t loop_seek;     /* SndStream seek(r0 = ctx+0x338, r1 = byte position) */
    uint32_t music_state;
} RcdSpec;

static const RcdSpec rcd_specs[] = {
    {0x00FD58A4u, "RC2", 0x00E10ABEu, 0x00E10458u, 0x011BD3C8u},
    {0x007F93C4u, "RC3", 0x00645ADAu, 0x00645474u, 0x00A01BBCu},
};
static const uint8_t rcd_update_prologue[] = {0x2d, 0xe9, 0xf0, 0x4f, 0x9f, 0xb0, 0x83, 0x46};
static const uint8_t rcd_seek_prologue[] = {0x70, 0xb5, 0x10, 0xf5, 0xe0, 0x54, 0x66, 0x6c};

typedef struct RcdEvent {
    uint32_t type, ms, a, b, c, d;
    char path[64];
} RcdEvent;

static const RcdSpec *rcd_spec;
static uintptr_t rcd_base;
static tai_hook_ref_t rcd_update_ref, rcd_seek_ref;
static SceUID rcd_update_uid = -1, rcd_seek_uid = -1, rcd_thread = -1;
static volatile int rcd_running;
static volatile uintptr_t rcd_objs[RCD_MAX_OBJS];
static RcdEvent rcd_ring[RCD_RING];
static volatile uint32_t rcd_head, rcd_tail;

static uint32_t rcd_ms(void) { return (uint32_t)(sceKernelGetSystemTimeWide() / 1000u); }
static int rcd_ok(uintptr_t p) { return p >= 0x81000000u && p < 0xA0000000u && (p & 3u) == 0; }
static int rcd_mapped(uintptr_t p) { return rcd_ok(p) && sceKernelFindMemBlockByAddr((const void *)p, 4) >= 0; }
static uint32_t rcd_u32(uintptr_t p) { return *(const volatile uint32_t *)p; }

static RcdEvent *rcd_alloc(uint32_t type) {
    const uint32_t slot = __sync_fetch_and_add(&rcd_head, 1u);
    RcdEvent *e = &rcd_ring[slot % RCD_RING];
    e->type = 0;
    e->ms = rcd_ms();
    e->path[0] = 0;
    (void)type;
    return e;
}
static void rcd_commit(RcdEvent *e, uint32_t type) {
    __sync_synchronize();
    e->type = type;
}

static void rcd_note_call(uint8_t *sub_params, unsigned int flags, uintptr_t ret) {
    const char *path;
    RcdEvent *e;
    if (!rcml_return || (ret & ~(uintptr_t)1) != rcml_return)
        return;
    e = rcd_alloc(1);
    path = *(const char **)(sub_params - RCML_FILE_PARAMS_FROM_SUB);
    e->a = flags;
    e->b = *(const uint32_t *)(sub_params - RCML_FILE_PARAMS_FROM_SUB + RCML_FILE_LOOP_COUNT);
    if (path) strncpy(e->path, path, sizeof(e->path) - 1);
    e->path[sizeof(e->path) - 1] = 0;
    rcd_commit(e, 1);
}

static int rcd_update_hook(uintptr_t obj, int a1, int a2, int a3) {
    int i;
    for (i = 0; i < RCD_MAX_OBJS; ++i) {
        const uintptr_t cur = rcd_objs[i];
        if (cur == obj) break;
        if (cur == 0 && __sync_bool_compare_and_swap(&rcd_objs[i], 0, obj)) break;
    }
    return TAI_CONTINUE(int, rcd_update_ref, obj, a1, a2, a3);
}

static int rcd_seek_hook(uintptr_t sub, uint32_t pos, int a2, int a3) {
    RcdEvent *e = rcd_alloc(2);
    int r;
    e->a = sub;
    e->b = pos;
    e->c = (uint32_t)((uintptr_t)__builtin_return_address(0) & ~(uintptr_t)1) - (uint32_t)rcd_base;
    e->d = rcd_ok(sub + 0x1C44u) ? rcd_u32(sub + 0x1C44u) : 0;
    r = TAI_CONTINUE(int, rcd_seek_ref, sub, pos, a2, a3);
    rcd_commit(e, 2);
    return r;
}

static void rcd_write(const char *s, int n) {
    SceUID fd = sceIoOpen(RCD_LOG, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
    if (fd >= 0) { sceIoWrite(fd, s, n); sceIoClose(fd); }
}

typedef struct RcdSeen {
    uintptr_t ctx, tok;
    uint32_t st, sub_count, t1c, lc, lp, beat;
} RcdSeen;

static int rcd_main(SceSize args, void *argp) {
    char line[320];
    RcdSeen seen[RCD_MAX_OBJS];
    int32_t mh = 0x7fffffff;
    int16_t mt = 0x7fff, ms = 0x7fff;
    int i, n;
    (void)args; (void)argp;
    memset(seen, 0xff, sizeof(seen));
    while (rcd_running) {
        const uint32_t now = rcd_ms();
        while (rcd_tail != rcd_head) {
            RcdEvent *e = &rcd_ring[rcd_tail % RCD_RING];
            if (rcd_head - rcd_tail > RCD_RING) { rcd_tail = rcd_head - RCD_RING; continue; }
            if (e->type == 0) break;
            if (e->type == 1)
                n = snprintf(line, sizeof(line), "%u START flags=%X loopcount=%d path=%s\n",
                             (unsigned)e->ms, (unsigned)e->a, (int)e->b, e->path);
            else {
                const uintptr_t tok = e->d;
                n = snprintf(line, sizeof(line), "%u SEEK sub=%08X pos=%u from=+%X tok=%08X",
                             (unsigned)e->ms, (unsigned)e->a, (unsigned)e->b, (unsigned)e->c, (unsigned)tok);
                if (rcd_mapped(e->a))
                    n += snprintf(line + n, sizeof(line) - n, " blk=%u rem=%u",
                                  (unsigned)rcd_u32(e->a + 0x1C64u), (unsigned)rcd_u32(e->a + 0x1C68u));
                if (rcd_mapped(tok))
                    n += snprintf(line + n, sizeof(line) - n, " lc=%d lp=%d",
                                  (int)rcd_u32(tok + 0x32Cu), (int)rcd_u32(tok + 0x330u));
                n += snprintf(line + n, sizeof(line) - n, "\n");
            }
            e->type = 0;
            ++rcd_tail;
            rcd_write(line, n);
        }
        for (i = 0; i < RCD_MAX_OBJS; ++i) {
            const uintptr_t obj = rcd_objs[i];
            uintptr_t ctx, tok;
            uint32_t st, subc, t1c = 0xffffffffu, lc = 0, lp = 0;
            RcdSeen *s = &seen[i];
            if (!rcd_mapped(obj)) continue;
            ctx = rcd_u32(obj + 0x49Cu);
            if (!rcd_mapped(ctx)) {
                if (ctx != s->ctx) {
                    n = snprintf(line, sizeof(line), "%u OBJ%d %08X ctx=%08X (skipped)\n", (unsigned)now, i, (unsigned)obj, (unsigned)ctx);
                    rcd_write(line, n);
                    s->ctx = ctx;
                }
                continue;
            }
            st = rcd_u32(ctx + 0x1F90u);
            tok = rcd_u32(ctx + 0x1F7Cu);
            subc = *(const volatile uint8_t *)(ctx + 0x1FA9u);
            if (rcd_mapped(tok)) {
                t1c = *(const volatile uint8_t *)(tok + 0x1Cu);
                lc = rcd_u32(tok + 0x32Cu);
                lp = rcd_u32(tok + 0x330u);
            }
            if (ctx != s->ctx || tok != s->tok || st != s->st || subc != s->sub_count || t1c != s->t1c ||
                lc != s->lc || lp != s->lp || (st != s->st) || now - s->beat >= 2000u) {
                const int beat = ctx == s->ctx && tok == s->tok && st == s->st && subc == s->sub_count &&
                                 t1c == s->t1c && lc == s->lc && lp == s->lp;
                if (!beat || (st >= 0xA && st <= 0x10)) {
                    n = snprintf(line, sizeof(line),
                                 "%u OBJ%d %08X ctx=%08X st=%u sub=%u tok=%08X kind=%d lc=%d lp=%d blk=%u rem=%u",
                                 (unsigned)now, i, (unsigned)obj, (unsigned)ctx, (unsigned)st, (unsigned)subc,
                                 (unsigned)tok, (int)t1c, (int)lc, (int)lp, (unsigned)rcd_u32(ctx + 0x1F9Cu),
                                 (unsigned)rcd_u32(ctx + 0x1FA0u));
                    if (rcd_mapped(tok) && tok != s->tok)
                        n += snprintf(line + n, sizeof(line) - n,
                                      " | a0=%u a8=%u b0=%u b4=%u b8=%u c8=%u cc=%u",
                                      (unsigned)rcd_u32(tok + 0xA0u), (unsigned)rcd_u32(tok + 0xA8u),
                                      (unsigned)rcd_u32(tok + 0xB0u), (unsigned)rcd_u32(tok + 0xB4u),
                                      (unsigned)rcd_u32(tok + 0xB8u), (unsigned)rcd_u32(tok + 0xC8u),
                                      (unsigned)rcd_u32(tok + 0xCCu));
                    n += snprintf(line + n, sizeof(line) - n, "%s\n", beat ? " (beat)" : "");
                    rcd_write(line, n);
                }
                s->ctx = ctx; s->tok = tok; s->st = st; s->sub_count = subc; s->t1c = t1c;
                s->lc = lc; s->lp = lp; s->beat = now;
            }
        }
        {
            const volatile uint8_t *m = (const volatile uint8_t *)(rcd_base + rcd_spec->music_state);
            const int32_t h = *(const volatile int32_t *)(m + 0x60);
            const int16_t t = *(const volatile int16_t *)(m + 0x64);
            const int16_t s = *(const volatile int16_t *)(m + 0x6A);
            if (h != mh || t != mt || s != ms) {
                n = snprintf(line, sizeof(line), "%u MUSIC h=%08X trk=%d st=%d\n", (unsigned)now, (unsigned)h, t, s);
                rcd_write(line, n);
                mh = h; mt = t; ms = s;
            }
        }
        sceKernelDelayThread(20000);
    }
    return sceKernelExitDeleteThread(0);
}

static void rcd_start(void) {
    tai_module_info_t ti;
    SceKernelModuleInfo ki;
    char line[200];
    unsigned int i;
    int n;
    const uint8_t *base;
    memset(&ti, 0, sizeof(ti)); ti.size = sizeof(ti);
    memset(&ki, 0, sizeof(ki)); ki.size = sizeof(ki);
    if (taiGetModuleInfo(TAI_MAIN_MODULE, &ti) < 0 || sceKernelGetModuleInfo(ti.modid, &ki) < 0)
        return;
    for (i = 0; i < sizeof(rcd_specs) / sizeof(rcd_specs[0]); ++i)
        if (ki.segments[0].filesz == rcd_specs[i].filesz) rcd_spec = &rcd_specs[i];
    if (!rcd_spec) return;
    rcd_base = (uintptr_t)ki.segments[0].vaddr;
    base = (const uint8_t *)rcd_base;
    sceIoMkdir(RCD_DIR, 0777);
    if (memcmp(base + rcd_spec->stream_update, rcd_update_prologue, sizeof(rcd_update_prologue)) == 0)
        rcd_update_uid = taiHookFunctionOffset(&rcd_update_ref, ti.modid, 0, rcd_spec->stream_update, 1, rcd_update_hook);
    if (memcmp(base + rcd_spec->loop_seek, rcd_seek_prologue, sizeof(rcd_seek_prologue)) == 0)
        rcd_seek_uid = taiHookFunctionOffset(&rcd_seek_ref, ti.modid, 0, rcd_spec->loop_seek, 1, rcd_seek_hook);
    n = snprintf(line, sizeof(line), "%u DIAG %s base=%08X loophook=%08X update=%08X seek=%08X\n",
                 (unsigned)rcd_ms(), rcd_spec->name, (unsigned)rcd_base, (unsigned)rcml_hook_uid,
                 (unsigned)rcd_update_uid, (unsigned)rcd_seek_uid);
    rcd_write(line, n);
    rcd_running = 1;
    rcd_thread = sceKernelCreateThread("rc_music_diag", rcd_main, 0x10000100, 0x4000, 0, 0, NULL);
    if (rcd_thread >= 0) sceKernelStartThread(rcd_thread, 0, NULL);
}

static void rcd_stop(void) {
    rcd_running = 0;
    if (rcd_seek_uid >= 0) { taiHookRelease(rcd_seek_uid, rcd_seek_ref); rcd_seek_uid = -1; }
    if (rcd_update_uid >= 0) { taiHookRelease(rcd_update_uid, rcd_update_ref); rcd_update_uid = -1; }
}
/* ---- end diagnostic ---- */
