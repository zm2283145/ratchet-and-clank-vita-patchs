/* Keep the original PS3 second-press jump (native state14). The Vita-only
 * state8 fallback is campaign pack movement, not the multiplayer double jump.
 * These exact overrides live only in the owned running arena and are restored
 * before native scene teardown; inventory/save data is untouched. */
static int arena_no_pack_owned;
static SceUID arena_no_pack_air_patch=-1;
static SceUID arena_no_pack_fall_patch=-1;
static int arena_no_pack_attempted;
static uintptr_t arena_no_pack_hero;
static unsigned int arena_no_pack_reports;
static int arena_no_pack_last_state=-1;

static void arena_no_pack_release(void) {
    if(arena_no_pack_air_patch>=0) taiInjectRelease(arena_no_pack_air_patch);
    if(arena_no_pack_fall_patch>=0) taiInjectRelease(arena_no_pack_fall_patch);
    arena_no_pack_air_patch=-1;
    arena_no_pack_fall_patch=-1;
    arena_no_pack_attempted=0;
    arena_no_pack_owned=0;
    arena_no_pack_hero=0;
    arena_no_pack_reports=0;
    arena_no_pack_last_state=-1;
}

static void arena_no_pack_service(void) {
    uintptr_t hero,main_context;
    volatile int *mode,*type;
    int state;
    if(arena_match_phase!=ARENA_PHASE_RUNNING || arena_target_level<40 ||
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=arena_target_level ||
       *(volatile int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)!=1) {
        if(arena_no_pack_owned || arena_no_pack_air_patch>=0 || arena_no_pack_fall_patch>=0) arena_no_pack_release();
        return;
    }
    main_context=*(volatile uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET);
    hero=*(volatile uintptr_t *)(rc3_base+0x00A0F470u);
    if(!hero || !main_context || !*(volatile uint8_t *)(main_context+0xC8u)) {
        if(arena_no_pack_owned || arena_no_pack_air_patch>=0 || arena_no_pack_fall_patch>=0) arena_no_pack_release();
        return;
    }
    mode=(volatile int *)(rc3_base+0x00A0E1C4u);
    type=(volatile int *)(rc3_base+0x00A0E1C8u);
    if(!arena_no_pack_owned || arena_no_pack_hero!=hero) {
        char line[160];
        if(arena_no_pack_owned) arena_no_pack_release();
        arena_no_pack_hero=hero;
        arena_no_pack_owned=1;
        snprintf(line,sizeof(line),"Arena no-pack: runtime mode=%d type=%d; companion=%08X clank=%08X.\n",
            *mode,*type,(unsigned)*(volatile uintptr_t *)(rc3_base+0x00A0E1A0u),
            (unsigned)*(volatile uintptr_t *)(rc3_base+0x00A0E1A4u));
        append_log(line);
    }
    /* PS3 377988..377AEC uses buffered new presses and enters state14;
     * its constructor 370A2C selects animation16/blend3/scaled7, exactly
     * retained at 8114623C. Do NOT bypass 8114DFEE: that removed the real
     * double jump. PS3 has no state8 constructor (36E57C..36E58C), nor the
     * extra Vita held-button path 8114E05A..E0EC. Skip only the Vita pack
     * fallback here and its equivalent entry while falling (CD8C..CDD8).
     * Four-byte replacements cover the entire original MOVW instruction. */
    if(!arena_no_pack_attempted) {
        static const uint8_t original_gate[2]={0x34,0xD0};
        static const uint8_t original_pack[4]={0x4F,0xF6,0xAC,0x50};
        static const uint8_t skip_air[4]={0x49,0xE0,0x00,0xBF};
        static const uint8_t skip_fall[4]={0x26,0xE0,0x00,0xBF};
        arena_no_pack_attempted=1;
        if(memcmp((const void *)(rc3_base+0x0014DFEEu),original_gate,2)==0 &&
           memcmp((const void *)(rc3_base+0x0014E05Au),original_pack,4)==0 &&
           memcmp((const void *)(rc3_base+0x0014CD8Cu),original_pack,4)==0) {
            arena_no_pack_air_patch=taiInjectData(rc3_modid,0,0x0014E05Au,skip_air,4);
            if(arena_no_pack_air_patch>=0)
                arena_no_pack_fall_patch=taiInjectData(rc3_modid,0,0x0014CD8Cu,skip_fall,4);
        }
        if(arena_no_pack_air_patch<0 || arena_no_pack_fall_patch<0) {
            if(arena_no_pack_air_patch>=0) taiInjectRelease(arena_no_pack_air_patch);
            if(arena_no_pack_fall_patch>=0) taiInjectRelease(arena_no_pack_fall_patch);
            arena_no_pack_air_patch=-1;
            arena_no_pack_fall_patch=-1;
            append_log("Arena no-pack: pack-entry validation/injection failed; code unchanged.\n");
        } else {
            append_log("Arena no-pack: PS3 state14 double-jump retained; campaign state8 held-jump entries disabled.\n");
        }
    }
    state=*(volatile int *)(rc3_base+0x00A0F474u);
    if(state!=arena_no_pack_last_state && arena_no_pack_reports<40u) {
        char line[144];
        snprintf(line,sizeof(line),"Arena no-pack: native movement state=%d anim=%02X z=%08X.\n",state,
            (unsigned)*(volatile uint8_t *)(hero+0x43u),
            (unsigned)*(volatile uint32_t *)(hero+0x18u));
        append_log(line);
        ++arena_no_pack_reports;
        arena_no_pack_last_state=state;
    }
}
