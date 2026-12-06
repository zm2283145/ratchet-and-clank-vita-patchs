#include <psp2/gxm.h>
#include <psp2/kernel/modulemgr.h>
#include <stdint.h>
#include <string.h>
#include <taihen.h>

/*
 * RC1 moby glass translucency.
 *
 * The glass/chrome env-map pass (rc1.self 0x8149BAD4, PS2 GlassGsRegs) only
 * enables plain SRC_ALPHA blending and samples a DXT1 env map whose alpha is
 * always 1, so panes such as the Novalis Town Hall windows render opaque on
 * Vita. Draws that pair vp_tfrag with the plain fp_singlepass shader under
 * that blend are redrawn with the BlendFactor variant of the same shader, the
 * one the game itself uses to emulate GS FIX alpha, so the env map becomes a
 * faint sheen over a see-through pane.
 *
 * All vp_tfrag variants come from one shared game shader wrapper, so the draw
 * cannot be narrowed further by vertex program alone.
 */
#define RC1_GLASS_TEXT_FILESZ 0x00604DA4u
#define RC1_GLASS_TEXT_MEMSZ  0x00604DACu
#define RC1_GLASS_DATA_FILESZ 0x001E9558u
#define RC1_GLASS_DATA_MEMSZ  0x00A97B6Cu

#define GLASS_GXM_LIBRARY_NID   0xF76B66BDu
#define GLASS_NID_SET_VP        0x31FF8ABDu
#define GLASS_NID_SET_FP        0xAD2F48D9u
#define GLASS_NID_DRAW          0xBC059AFCu
#define GLASS_NID_CREATE_FP     0x4ED2E49Du
#define GLASS_NID_REGISTER_PROG 0x2B528462u

/* FNV-1a of the GXP programs in CommonVita/Shaders. */
#define GLASS_HASH_VP_TFRAG 0x1D9F7FDAu /* vp_tfrag.flux @0x120 */
#define GLASS_HASH_FP_PLAIN 0xF9D0BC67u /* fp_singlepass.flux @0x230 */
#define GLASS_HASH_FP_BF    0xB4593F5Fu /* fp_singlepass.flux @0x560 (BlendFactor) */

#define GLASS_MAX_FPS 16u
#define GLASS_MAX_VPS 64u
#define GLASS_ALPHA (72.0f / 255.0f)

typedef struct {
    const SceGxmFragmentProgram *plain;
    SceGxmFragmentProgram *volatile blend_factor;
    const SceGxmProgramParameter *param;
    SceGxmShaderPatcher *patcher;
    SceGxmOutputRegisterFormat outfmt;
    SceGxmMultisampleMode ms;
    SceGxmBlendInfo blend;
    const SceGxmProgram *vprog;
} GlassFp;

static tai_hook_ref_t glass_vp_ref, glass_fp_ref, glass_draw_ref;
static tai_hook_ref_t glass_cfp_ref, glass_reg_ref;
static SceUID glass_vp_uid = -1, glass_fp_uid = -1, glass_draw_uid = -1;
static SceUID glass_cfp_uid = -1, glass_reg_uid = -1;

static GlassFp glass_fps[GLASS_MAX_FPS];
static volatile uint32_t glass_fp_count;
static SceGxmShaderPatcher *glass_bf_patcher;
static SceGxmShaderPatcherId glass_bf_id;
static volatile uint32_t glass_bf_known;

static struct {
    const SceGxmVertexProgram *vp;
    uint32_t is_tfrag;
} glass_vps[GLASS_MAX_VPS];
static uint32_t glass_vp_count;

static const SceGxmVertexProgram *glass_cur_vp;
static GlassFp *glass_cur_fp;
static uint32_t glass_hash(const SceGxmProgram *prog) {
    uint32_t h = 0x811C9DC5u, size, i;
    const uint8_t *p = (const uint8_t *)prog;
    if (!prog)
        return 0u;
    size = sceGxmProgramGetSize(prog);
    if (size == 0u || size > 0x8000u)
        return 0u;
    for (i = 0; i < size; ++i)
        h = (h ^ p[i]) * 0x01000193u;
    return h;
}

static void glass_create_variant(GlassFp *g) {
    SceGxmFragmentProgram *variant = NULL;
    const SceGxmProgramParameter *param;
    if (g->blend_factor || !glass_bf_known || g->patcher != glass_bf_patcher)
        return;
    if (sceGxmShaderPatcherCreateFragmentProgram(g->patcher, glass_bf_id, g->outfmt, g->ms,
                                                 &g->blend, g->vprog, &variant) < 0 ||
        !variant)
        return;
    param = sceGxmProgramFindParameterByName(sceGxmFragmentProgramGetProgram(variant),
                                             "BlendFactor");
    if (!param)
        return;
    g->param = param;
    __sync_synchronize();
    g->blend_factor = variant;
}

static int glass_reg_hook(SceGxmShaderPatcher *patcher, const SceGxmProgram *prog,
                          SceGxmShaderPatcherId *id) {
    const int result = TAI_CONTINUE(int, glass_reg_ref, patcher, prog, id);
    if (result >= 0 && id && *id && !glass_bf_known &&
        glass_hash(prog) == GLASS_HASH_FP_BF) {
        uint32_t i;
        glass_bf_patcher = patcher;
        glass_bf_id = *id;
        glass_bf_known = 1u;
        for (i = 0; i < glass_fp_count; ++i)
            glass_create_variant(&glass_fps[i]);
    }
    return result;
}

static int glass_cfp_hook(SceGxmShaderPatcher *patcher, SceGxmShaderPatcherId id,
                          SceGxmOutputRegisterFormat outfmt, SceGxmMultisampleMode ms,
                          const SceGxmBlendInfo *blend, const SceGxmProgram *vprog,
                          SceGxmFragmentProgram **out) {
    const int result = TAI_CONTINUE(int, glass_cfp_ref, patcher, id, outfmt, ms, blend,
                                    vprog, out);
    if (result >= 0 && out && *out && blend &&
        blend->colorSrc == SCE_GXM_BLEND_FACTOR_SRC_ALPHA &&
        blend->colorDst == SCE_GXM_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA &&
        glass_fp_count < GLASS_MAX_FPS) {
        uint32_t i;
        const uint32_t n = glass_fp_count;
        for (i = 0; i < n; ++i)
            if (glass_fps[i].plain == *out)
                return result;
        if (glass_hash(sceGxmFragmentProgramGetProgram(*out)) == GLASS_HASH_FP_PLAIN) {
            GlassFp *g = &glass_fps[n];
            memset(g, 0, sizeof(*g));
            g->plain = *out;
            g->patcher = patcher;
            g->outfmt = outfmt;
            g->ms = ms;
            g->blend = *blend;
            g->vprog = vprog;
            glass_create_variant(g);
            __sync_synchronize();
            glass_fp_count = n + 1u;
        }
    }
    return result;
}

static void glass_vp_hook(SceGxmContext *context, const SceGxmVertexProgram *vp) {
    glass_cur_vp = vp;
    TAI_CONTINUE(void, glass_vp_ref, context, vp);
}

static void glass_fp_hook(SceGxmContext *context, const SceGxmFragmentProgram *fp) {
    GlassFp *match = NULL;
    uint32_t i;
    const uint32_t n = glass_fp_count;
    for (i = 0; i < n; ++i) {
        if (glass_fps[i].plain == fp) {
            match = &glass_fps[i];
            break;
        }
    }
    glass_cur_fp = match;
    TAI_CONTINUE(void, glass_fp_ref, context, fp);
}

static int glass_vp_is_tfrag(const SceGxmVertexProgram *vp) {
    uint32_t i, is_tfrag;
    if (!vp)
        return 0;
    for (i = 0; i < glass_vp_count; ++i)
        if (glass_vps[i].vp == vp)
            return (int)glass_vps[i].is_tfrag;
    is_tfrag = glass_hash(sceGxmVertexProgramGetProgram(vp)) == GLASS_HASH_VP_TFRAG;
    if (glass_vp_count < GLASS_MAX_VPS) {
        glass_vps[glass_vp_count].vp = vp;
        glass_vps[glass_vp_count].is_tfrag = is_tfrag;
        ++glass_vp_count;
    }
    return (int)is_tfrag;
}

static int glass_draw_hook(SceGxmContext *context, SceGxmPrimitiveType primitive,
                           SceGxmIndexFormat index_format, const void *indices,
                           unsigned int count) {
    GlassFp *g = glass_cur_fp;
    if (g && g->blend_factor && glass_cur_vp &&
        glass_vp_is_tfrag(glass_cur_vp)) {
        void *uniforms = NULL;
        const float alpha = GLASS_ALPHA;
        int result;
        sceGxmSetFragmentProgram(context, g->blend_factor);
        if (sceGxmReserveFragmentDefaultUniformBuffer(context, &uniforms) >= 0 && uniforms)
            sceGxmSetUniformDataF(uniforms, g->param, 0, 1, &alpha);
        result = TAI_CONTINUE(int, glass_draw_ref, context, primitive, index_format,
                              indices, count);
        sceGxmSetFragmentProgram(context, g->plain);
        return result;
    }
    return TAI_CONTINUE(int, glass_draw_ref, context, primitive, index_format, indices, count);
}

static SceUID glass_hook(tai_hook_ref_t *ref, uint32_t nid, const void *fn) {
    return taiHookFunctionImport(ref, TAI_MAIN_MODULE, GLASS_GXM_LIBRARY_NID, nid, fn);
}

#define GLASS_RELEASE(uid, ref) \
    do { if ((uid) >= 0) { taiHookRelease((uid), (ref)); (uid) = -1; } } while (0)

int module_stop(SceSize argc, const void *args);

int module_start(SceSize argc, const void *args) {
    tai_module_info_t tai_info;
    SceKernelModuleInfo info;
    (void)argc;
    (void)args;
    memset(&tai_info, 0, sizeof(tai_info));
    tai_info.size = sizeof(tai_info);
    if (taiGetModuleInfo(TAI_MAIN_MODULE, &tai_info) < 0)
        return SCE_KERNEL_START_SUCCESS;
    memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    if (sceKernelGetModuleInfo(tai_info.modid, &info) < 0 ||
        info.segments[0].filesz != RC1_GLASS_TEXT_FILESZ ||
        info.segments[0].memsz != RC1_GLASS_TEXT_MEMSZ ||
        !info.segments[1].vaddr || info.segments[1].filesz != RC1_GLASS_DATA_FILESZ ||
        info.segments[1].memsz != RC1_GLASS_DATA_MEMSZ)
        return SCE_KERNEL_START_SUCCESS;

    glass_reg_uid = glass_hook(&glass_reg_ref, GLASS_NID_REGISTER_PROG, glass_reg_hook);
    glass_cfp_uid = glass_hook(&glass_cfp_ref, GLASS_NID_CREATE_FP, glass_cfp_hook);
    glass_vp_uid = glass_hook(&glass_vp_ref, GLASS_NID_SET_VP, glass_vp_hook);
    glass_fp_uid = glass_hook(&glass_fp_ref, GLASS_NID_SET_FP, glass_fp_hook);
    glass_draw_uid = glass_hook(&glass_draw_ref, GLASS_NID_DRAW, glass_draw_hook);
    if (glass_reg_uid < 0 || glass_cfp_uid < 0 || glass_vp_uid < 0 || glass_fp_uid < 0 ||
        glass_draw_uid < 0)
        module_stop(0, NULL);
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
    GLASS_RELEASE(glass_draw_uid, glass_draw_ref);
    GLASS_RELEASE(glass_fp_uid, glass_fp_ref);
    GLASS_RELEASE(glass_vp_uid, glass_vp_ref);
    GLASS_RELEASE(glass_cfp_uid, glass_cfp_ref);
    GLASS_RELEASE(glass_reg_uid, glass_reg_ref);
    return SCE_KERNEL_STOP_SUCCESS;
}
