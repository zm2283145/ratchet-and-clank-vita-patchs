#include "rc3_arena_hypershot_placement_clone.inc"

/* Restore the missing MP target bootstrap using the retained SP Hypershot
 * targeting/swing controller. PS3 MP caches class19C4; Vita8110897A only
 * caches campaign0323. No target selection, movement or rope is simulated. */
static uintptr_t arena_swing_targets[32];
static uintptr_t arena_swing_span,arena_swing_hero;
static unsigned int arena_swing_count;
static int arena_traversal_override;
static uint8_t arena_traversal_saved_hypershot;
static uint8_t arena_traversal_saved_boots;
static unsigned int arena_traversal_reported_assets,arena_traversal_target_logs;
static uintptr_t arena_traversal_last_target;
static unsigned int arena_swing_mp_reports;
static uintptr_t arena_swing_mp_last_target;
static int arena_swing_mp_last_valid=-1;
static unsigned int arena_swing_mp_guard;
static unsigned int arena_swing_weapon_reports,arena_swing_weapon_last_key;
static uintptr_t arena_swing_weapon_last_held;
static unsigned int arena_swing_place_selector,arena_swing_place_slots;
static unsigned int arena_swing_place_joints,arena_swing_place_finite,arena_swing_place_basis;
static unsigned int arena_swing_place_first_cell,arena_swing_place_first_joint;
static uintptr_t arena_swing_place_other,arena_swing_place_descriptor;
static uint32_t arena_swing_place_matrix[16];
static int arena_swing_placement_clone_validated;
/* Local manual selection is independent of target-driven F497 and inventory. */
static uintptr_t arena_swing_equipment_hero,arena_swing_equipment_span;
static unsigned int arena_swing_equipment_pending;
static int arena_traversal_equipment_pending(void) {
    return arena_swing_equipment_pending!=0u;
}
static void arena_traversal_equipment_cancel(void) {
    arena_swing_equipment_pending=0;
    arena_swing_equipment_hero=arena_swing_equipment_span=0;
}

/* PS3 owner379CBC..379D60 permits acquisition on ordinary MP ground.
 * Retained SP811241B2 instead requires a ledge/environment context; a plain
 * jump does not satisfy that test. Bridge only the MP policy, leaving the
 * native scanner responsible for ranking, range, cone and LOS publication. */
static void arena_traversal_mp_acquire(void) {
    uintptr_t fixed=rc3_base+0x00A0CEB0u,target;
    uintptr_t hit=rc3_base+0x00B53E80u;
    uint8_t saved_hit[0x68];
    float floor_z=*(volatile float *)(fixed+0x338u);
    float distance=*(volatile float *)(fixed+0x33Cu);
    int material=*(volatile int16_t *)(rc3_base+0x00A0E320u);
    int category=*(volatile int *)(rc3_base+0x00A0F47Cu);
    int valid=0,published=0;
    unsigned int i;
    /* Read-only reason bits are sampled by the existing bounded probe, even
     * when the bridge returns before reaching its successful-scan report. */
    arena_swing_mp_guard=0;
    if(!(arena_traversal_override&1))arena_swing_mp_guard|=0x001u;
    if(arena_vehicle_active())arena_swing_mp_guard|=0x002u;
    if(arena_turret_active())arena_swing_mp_guard|=0x004u;
    if(category!=0 && category!=1 && category!=2 && category!=4)arena_swing_mp_guard|=0x008u;
    if(*(volatile uint8_t *)(rc3_base+0x00A0F494u))arena_swing_mp_guard|=0x010u;
    if(*(volatile uint8_t *)(rc3_base+0x00A0F498u))arena_swing_mp_guard|=0x020u;
    if(*(volatile uint8_t *)(rc3_base+0x00A0F4A0u))arena_swing_mp_guard|=0x040u;
    if(*(volatile int16_t *)(fixed+0x212u))arena_swing_mp_guard|=0x080u;
    if(*(volatile unsigned int *)(rc3_base+0x00A0E0D8u)==11u)arena_swing_mp_guard|=0x100u;
    if(*(volatile unsigned int *)(rc3_base+0x00A0F4C4u)==11u)arena_swing_mp_guard|=0x200u;
    if(!__builtin_isfinite(floor_z) || !__builtin_isfinite(distance))arena_swing_mp_guard|=0x400u;
    /* PS3 floorZ2A8, material370 and signed distance2AC map to these
     * native fields through equivalent floor-ray producers. */
    if(floor_z!=0.0f && material==-1 && __builtin_fabsf(distance)<=10.0f)
        arena_swing_mp_guard|=0x800u;
    if(arena_swing_mp_guard)return;
    /* Native ray81087B0C..4C publishes only the hit payload at18..7B.
     * Preserve it for the surrounding owner frame. Do NOT rewind ray cache
     * counters at0C/10: ray traversal stamps world entries with that serial. */
    memcpy(saved_hit,(const void *)(hit+0x18u),sizeof(saved_hit));
    ((void (*)(void))(rc3_base+0x00123BB7u))();
    memcpy((void *)(hit+0x18u),saved_hit,sizeof(saved_hit));
    target=*(volatile uintptr_t *)(fixed+0xA50u);
    if(*(volatile int16_t *)(fixed+0xA5Eu)==1) {
        for(i=0;i<arena_swing_count;++i)if(target==arena_swing_targets[i]) {
            valid=(*(volatile uint16_t *)(target+0x34u)&0x1001u)==0x1000u;
            break;
        }
    }
    if(valid && !*(volatile uint8_t *)(rc3_base+0x00A0F497u)) {
        /* This is a handoff to the original owner, not a cross-frame owned
         * override. Native8111349C..E4 consumes it,81141E86/81113322 clear it.
         * Never withdraw another native producer's indistinguishable intent. */
        *(volatile uint8_t *)(rc3_base+0x00A0F497u)=1;
        published=1;
    }
    if(arena_swing_mp_reports<12u &&
       (target!=arena_swing_mp_last_target || valid!=arena_swing_mp_last_valid)) {
        char line[192];
        snprintf(line,sizeof(line),"MP Hypershot policy: floor=%.3f distance=%.3f material=%d "
            "nativeTarget=%08X valid=%d publish=%d.\n",(double)floor_z,(double)distance,
            material,(unsigned)target,valid,published);
        append_log(line);++arena_swing_mp_reports;
    }
    arena_swing_mp_last_target=target;arena_swing_mp_last_valid=valid;
}

/* Bounded read-only acquisition probe. The exact cone helper only writes its
 * caller-owned rejection integer; no extra world ray/target request is issued.
 * Thus the native LOS result is left intact for subsequent gameplay consumers. */
static unsigned int arena_swing_probe_clock,arena_swing_probe_count;
static unsigned int arena_swing_probe_previous_buttons;
static int arena_swing_probe_previous_state=-1,arena_swing_probe_pending;
static char arena_swing_probe_gate[512],arena_swing_probe_orb[384];

static void arena_traversal_probe_before(void) {
    typedef float (*ConeFn)(uintptr_t,int *,float,float,float,float);
    uintptr_t fixed=rc3_base+0x00A0CEB0u,orb=0,pvar,pad;
    unsigned int i,buttons=0,edges=0,nearest=0;
    float best=484.0f,dx=0.0f,dy=0.0f,dz=0.0f;
    float x=*(volatile float *)(fixed+0x80u);
    float y=*(volatile float *)(fixed+0x84u);
    float z=*(volatile float *)(fixed+0x88u);
    int state=*(volatile int *)(rc3_base+0x00A0F474u);
    arena_swing_probe_pending=0;
    ++arena_swing_probe_clock;
    if(arena_swing_probe_count>=32u || !(arena_traversal_override&1) ||
       !__builtin_isfinite(x) || !__builtin_isfinite(y) || !__builtin_isfinite(z))return;
    pad=*(volatile uintptr_t *)(rc3_base+0x00815590u);
    if(arena_siege_pointer(pad,0xA8u)) {
        buttons=*(volatile uint32_t *)(pad+0xA0u);
        edges=buttons&~arena_swing_probe_previous_buttons;
    }
    arena_swing_probe_previous_buttons=buttons;
    for(i=0;i<arena_swing_count;++i) {
        uintptr_t m=arena_swing_targets[i];
        float tx=x-*(volatile float *)(m+0x10u);
        float ty=y-*(volatile float *)(m+0x14u);
        float tz=z-*(volatile float *)(m+0x18u);
        float d=tx*tx+ty*ty+tz*tz;
        if(__builtin_isfinite(d) && d<best) {
            best=d;orb=m;nearest=i;dx=tx;dy=ty;dz=tz;
        }
    }
    if(!orb)return;
    /* Sample new Cross/Circle, nearby movement-state changes, and a sparse
     * held-input sequence. Cap at32 samples/96 lines per arena generation. */
    if(!(edges&0x60u) && state==arena_swing_probe_previous_state &&
       (!(buttons&0x60u) || arena_swing_probe_clock%15u))return;
    arena_swing_probe_previous_state=state;
    pvar=*(volatile uintptr_t *)(orb+0x68u);
    {
        uintptr_t desc=*(volatile uintptr_t *)(orb+0x24u);
        float range=*(volatile float *)(pvar+0x20u);
        float facing=*(volatile float *)(fixed+0x98u);
        float horizontal=state==44?1.57079637f:1.22173047f;
        float vertical=1.39626336f,rank=-1.0f;
        int reject=-1;
        if(state==1 || state==29)horizontal=vertical=0.08726646f;
        if(__builtin_isfinite(range) && range>=0.0f && range<=10000.0f &&
           __builtin_isfinite(facing) && (!desc || arena_siege_pointer(desc,0x50u)))
            rank=((ConeFn)(rc3_base+0x00122F85u))(orb,&reject,facing,
                range!=0.0f?range:16.0f,horizontal,vertical);
        snprintf(arena_swing_probe_orb,sizeof(arena_swing_probe_orb),
            "Swing probe orb%u=%08X delta=%.3f,%.3f,%.3f dist=%.3f max=%.3f heightOK=%d "
            "flags=%04X cuboid=%d coneReject=%d rank=%.3f heading=%.4f limits=%.4f/%.4f.\n",
            nearest,(unsigned)orb,(double)-dx,(double)-dy,(double)-dz,
            (double)__builtin_sqrtf(best),(double)range,dz<=3.0f,
            (unsigned)*(volatile uint16_t *)(orb+0x34u),
            *(volatile int *)(pvar+0x1Cu),reject,(double)rank,
            (double)facing,(double)horizontal,(double)vertical);
    }
    snprintf(arena_swing_probe_gate,sizeof(arena_swing_probe_gate),
        "Swing probe before%u state=%d cat=%d pad=%08X edge=%08X gadget=%u pending=%u "
        "F497/498/4A0=%u/%u/%u target=%08X valid=%d lock212=%d "
        "ground338/308=%.3f/%.3f env=%u%u%u%u%u FCA0=%08X "
        "MPguard=%03X F494=%u material=%d distance33C=%.3f.\n",
        arena_swing_probe_count,state,*(volatile int *)(rc3_base+0x00A0F47Cu),buttons,edges,
        (unsigned)*(volatile uint32_t *)(rc3_base+0x00A0E0D8u),
        (unsigned)*(volatile uint32_t *)(rc3_base+0x00A0F4C4u),
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F497u),
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F498u),
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F4A0u),
        (unsigned)*(volatile uintptr_t *)(fixed+0xA50u),
        *(volatile int16_t *)(fixed+0xA5Eu),*(volatile int16_t *)(fixed+0x212u),
        (double)*(volatile float *)(fixed+0x338u),(double)*(volatile float *)(fixed+0x308u),
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0E32Du),
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0E326u),
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0E32Eu),
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0E327u),
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0E328u),
        (unsigned)*(volatile uintptr_t *)(rc3_base+0x00B5FCA0u),arena_swing_mp_guard,
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F494u),
        *(volatile int16_t *)(rc3_base+0x00A0E320u),
        (double)*(volatile float *)(fixed+0x33Cu));
    arena_swing_probe_pending=1;
}

/* Read-only snapshot at the existing bounded post-Hero probe boundary.
 * Never call the input-history consumer or native action/target routines. */
static void arena_traversal_action_probe(void) {
    uintptr_t fixed=rc3_base+0x00A0CEB0u;
    uintptr_t pad=*(volatile uintptr_t *)(rc3_base+0x00815590u);
    uintptr_t held=*(volatile uintptr_t *)(rc3_base+0x00A0E0B0u),child=0,pvar=0;
    unsigned int built=*(volatile unsigned int *)(rc3_base+0x00A0E0D8u),i;
    uint32_t buttons=0,edges=0;
    char line[768];
    if(built!=11u && *(volatile unsigned int *)(rc3_base+0x00A0F4C4u)!=11u)return;
    if(arena_siege_pointer(pad,0xA8u)) {
        buttons=*(volatile uint32_t *)(pad+0xA0u);
        edges=*(volatile uint32_t *)(pad+0xA4u);
    }
    snprintf(line,sizeof(line),"Swing action%u frame=%u camera=%08X state=%d cat=%d timer=%u padA0/A4=%08X/%08X "
        "mask=%08X ready=%u F49D/F494/E0CA=%u/%u/%u cooldown=%d "
        "target=%08X valid=%d attached=%08X otherA28=%08X rankA58/A44=%08X/%08X "
        "ropeA5C/A7C/A7E=%d/%d/%d lengthA60/A64=%08X/%08X view=%d.\n",
        arena_swing_probe_count,*(volatile unsigned int *)(rc3_base+0x009644C0u),
        (unsigned)*(volatile uintptr_t *)(rc3_base+0x009D4BD0u),
        *(volatile int *)(rc3_base+0x00A0F474u),
        *(volatile int *)(rc3_base+0x00A0F47Cu),*(volatile unsigned int *)(fixed+0x1B8u),
        (unsigned)buttons,(unsigned)edges,*(volatile unsigned int *)(rc3_base+0x00A0E0C0u),
        *(volatile unsigned int *)(rc3_base+0x00A0E0D0u),
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F49Du),
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F494u),
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0E0CAu),
        *(volatile int16_t *)(fixed+0x206u),(unsigned)*(volatile uintptr_t *)(fixed+0xA50u),
        *(volatile int16_t *)(fixed+0xA5Eu),(unsigned)*(volatile uintptr_t *)(fixed+0xA54u),
        (unsigned)*(volatile uintptr_t *)(fixed+0xA28u),
        (unsigned)*(volatile uint32_t *)(fixed+0xA58u),(unsigned)*(volatile uint32_t *)(fixed+0xA44u),
        *(volatile int16_t *)(fixed+0xA5Cu),*(volatile int16_t *)(fixed+0xA7Cu),
        *(volatile int16_t *)(fixed+0xA7Eu),(unsigned)*(volatile uint32_t *)(fixed+0xA60u),
        (unsigned)*(volatile uint32_t *)(fixed+0xA64u),*(volatile int *)(rc3_base+0x00A0E560u));
    append_log(line);
    if(built==11u && arena_siege_pointer(held,0x100u) &&
       *(volatile uint16_t *)(held+0xAAu)==0xD0u) {
        pvar=*(volatile uintptr_t *)(held+0x68u);
        if(arena_siege_pointer(pvar,0x40u))child=*(volatile uintptr_t *)(pvar+0x14u);
    }
    for(i=0;i<2u;++i) {
        uintptr_t object=i?child:held,desc;
        unsigned int expected=i?0xD1u:0xD0u;
        if(!arena_siege_pointer(object,0x100u) ||
           *(volatile uint16_t *)(object+0xAAu)!=expected)continue;
        desc=*(volatile uintptr_t *)(object+0x24u);
        snprintf(line,sizeof(line),"Swing visual%u D%u=%08X desc=%08X callback=%08X pvar=%08X "
            "state=%u anim=%u flags34/38=%08X/%08X render98=%08X flags60=%08X "
            "XYZ=%08X,%08X,%08X basis=%08X,%08X,%08X/%08X,%08X,%08X/%08X,%08X,%08X child=%08X.\n",
            arena_swing_probe_count,i,(unsigned)object,(unsigned)desc,
            (unsigned)*(volatile uintptr_t *)(object+0x64u),(unsigned)*(volatile uintptr_t *)(object+0x68u),
            (unsigned)*(volatile uint8_t *)(object+0x20u),(unsigned)*(volatile uint8_t *)(object+0x43u),
            (unsigned)*(volatile uint32_t *)(object+0x34u),(unsigned)*(volatile uint32_t *)(object+0x38u),
            (unsigned)*(volatile uint32_t *)(object+0x98u),(unsigned)*(volatile uint32_t *)(object+0x60u),
            (unsigned)*(volatile uint32_t *)(object+0x10u),(unsigned)*(volatile uint32_t *)(object+0x14u),
            (unsigned)*(volatile uint32_t *)(object+0x18u),(unsigned)*(volatile uint32_t *)(object+0xC0u),
            (unsigned)*(volatile uint32_t *)(object+0xC4u),(unsigned)*(volatile uint32_t *)(object+0xC8u),
            (unsigned)*(volatile uint32_t *)(object+0xD0u),(unsigned)*(volatile uint32_t *)(object+0xD4u),
            (unsigned)*(volatile uint32_t *)(object+0xD8u),(unsigned)*(volatile uint32_t *)(object+0xE0u),
            (unsigned)*(volatile uint32_t *)(object+0xE4u),(unsigned)*(volatile uint32_t *)(object+0xE8u),
            (unsigned)child);
        append_log(line);
    }
}

static void arena_traversal_after(void) {
    if(arena_traversal_override && rc3_base) {
        if(arena_swing_probe_pending) {
            char line[256];
            append_log(arena_swing_probe_gate);
            append_log(arena_swing_probe_orb);
            snprintf(line,sizeof(line),"Swing probe after%u state=%d gadget=%u mode=%u pending=%u "
                "target=%08X valid=%d F497/498/4A0=%u/%u/%u held=%08X cooldown=%d.\n",
                arena_swing_probe_count,*(volatile int *)(rc3_base+0x00A0F474u),
                (unsigned)*(volatile uint32_t *)(rc3_base+0x00A0E0D8u),
                (unsigned)*(volatile uint32_t *)(rc3_base+0x00A0E0D4u),
                (unsigned)*(volatile uint32_t *)(rc3_base+0x00A0F4C4u),
                (unsigned)*(volatile uintptr_t *)(rc3_base+0x00A0D900u),
                *(volatile int16_t *)(rc3_base+0x00A0D90Eu),
                (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F497u),
                (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F498u),
                (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F4A0u),
                (unsigned)*(volatile uintptr_t *)(rc3_base+0x00A0E0B0u),
                *(volatile int16_t *)(rc3_base+0x00A0D0B6u));
            append_log(line);
            arena_traversal_action_probe();
            ++arena_swing_probe_count;
            arena_swing_probe_pending=0;
        }
        uintptr_t target=*(volatile uintptr_t *)(rc3_base+0x00A0D900u);
        if(target!=arena_traversal_last_target && arena_traversal_target_logs<16u) {
            char line[192];
            snprintf(line,sizeof(line),"MP Hypershot native target=%08X valid=%d gadget=%u state=%d.\n",
                (unsigned int)target,*(volatile int16_t *)(rc3_base+0x00A0D90Eu),
                (unsigned int)*(volatile uint32_t *)(rc3_base+0x00A0E0D8u),
                *(volatile int *)(rc3_base+0x00A0F474u));
            append_log(line);++arena_traversal_target_logs;
        }
        arena_traversal_last_target=target;
        if(arena_traversal_override&1)
            *(volatile uint8_t *)(rc3_base+0x00A0FDB7u)=arena_traversal_saved_hypershot;
        if(arena_traversal_override&2)
            *(volatile uint8_t *)(rc3_base+0x00A0FDB9u)=arena_traversal_saved_boots;
    }
    arena_traversal_override=0;
}

static void arena_traversal_release(void) {
    unsigned int i;
    arena_traversal_after();
    arena_traversal_equipment_cancel();
    if(rc3_base) for(i=0;i<32u;++i) {
        volatile uintptr_t *slot=(volatile uintptr_t *)(rc3_base+0x00B5FFC8u+i*4u);
        if(arena_swing_targets[i] && *slot==arena_swing_targets[i]) *slot=0;
    }
    memset(arena_swing_targets,0,sizeof(arena_swing_targets));
    arena_swing_span=arena_swing_hero=0; arena_swing_count=0;
    arena_traversal_reported_assets=arena_traversal_target_logs=0;
    arena_traversal_last_target=0;
    arena_swing_mp_reports=0;arena_swing_mp_last_target=0;arena_swing_mp_last_valid=-1;
    arena_swing_mp_guard=0;
    arena_swing_weapon_reports=0;arena_swing_weapon_last_key=~0u;
    arena_swing_weapon_last_held=0;
    arena_swing_placement_clone_validated=0;
    arena_swing_probe_clock=arena_swing_probe_count=arena_swing_probe_previous_buttons=0;
    arena_swing_probe_previous_state=-1;arena_swing_probe_pending=0;
}

static int arena_traversal_asset(unsigned int gadget,unsigned int cls) {
    unsigned int index=*(volatile uint8_t *)(rc3_base+0x00B8AF90u+cls);
    return index<239u &&
        *(volatile uint8_t *)(rc3_base+0x00816468u+gadget)==gadget &&
        *(volatile uint16_t *)(rc3_base+0x00809500u+gadget*0xF0u+0x10u)==cls &&
        *(volatile uint16_t *)(rc3_base+0x00B8ADB0u+index*2u)==cls &&
        arena_siege_pointer(*(volatile uintptr_t *)(rc3_base+0x00B8A540u+index*4u),0x40u);
}

/* Diagnostic Circle-to-N60 fallback must not tear down the native
 * Hypershot immediately before its own fire dispatcher81132E4C. Pending
 * gadget is F4C4 (native811134DA), not E0D4's construction mode. The wheel
 * remains an explicit selection and does not consult this predicate. */
static int arena_traversal_blocks_gun_fallback(void) {
    uintptr_t hero,start,end,target;
    unsigned int i;
    if(!rc3_base || arena_match_phase!=ARENA_PHASE_RUNNING ||
       arena_target_level!=44 || arena_respawn_phase!=ARENA_RESPAWN_ALIVE ||
       *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)!=0 ||
       *(volatile int *)(rc3_base+0x00A0F700u)<=0 ||
       arena_swing_count!=14u || !arena_owner_chain_valid(0,&hero) ||
       hero!=arena_swing_hero || arena_gstream_patch[0]<0 ||
       arena_gstream_patch[0]==0x7FFFFFFF || !arena_traversal_asset(11u,0xD0u))return 0;
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(start!=arena_swing_span || !arena_siege_pointer(start,0x100u) ||
       end<=start || end-start>0x400000u || ((end-start)&0xFFu))return 0;
    for(i=0;i<32u;++i) {
        uintptr_t m=arena_swing_targets[i];
        if(*(volatile uintptr_t *)(rc3_base+0x00B5FFC8u+i*4u)!=m ||
           (m && (m<start || m>=end || ((m-start)&0xFFu) ||
             *(volatile uint16_t *)(m+0xAAu)!=0x19C4u ||
             *(volatile uint8_t *)(m+0x20u)>=0x80u)))return 0;
    }
    if((arena_swing_equipment_pending && arena_swing_equipment_hero==hero &&
        arena_swing_equipment_span==start) ||
       *(volatile unsigned int *)(rc3_base+0x00A0E0D8u)==11u ||
       *(volatile unsigned int *)(rc3_base+0x00A0F4C4u)==11u)return 1;
    /* A nearby or merely cached orb is insufficient. Respect the original
     * airborne/context acquisition decision already made by811245CE..4602:
     * F497 is the native automatic request, A5E proves the LOS-valid target. */
    if(!*(volatile uint8_t *)(rc3_base+0x00A0F497u) ||
       (*(volatile uint8_t *)(rc3_base+0x00A0F498u) &&
        *(volatile unsigned int *)(rc3_base+0x00A0E0D8u)!=9u) ||
       *(volatile uint8_t *)(rc3_base+0x00A0F4A0u) ||
       *(volatile int16_t *)(rc3_base+0x00A0D90Eu)!=1)return 0;
    target=*(volatile uintptr_t *)(rc3_base+0x00A0D900u);
    for(i=0;i<arena_swing_count;++i)if(target==arena_swing_targets[i]) {
        unsigned int flags=*(volatile uint16_t *)(target+0x34u);
        return (flags&0x1001u)==0x1000u;
    }
    return 0;
}

/* Original slot0 may return only to the already resident firearm or wrench.
 * In particular, a stale campaign request must not initiate a new stream. */
static int arena_traversal_gadget_valid(unsigned int gadget) {
    return gadget==0u || gadget==11u || (gadget==9u && arena_wrench_class_ready) ||
           (arena_weapon_definition(gadget) && arena_weapon_resident(gadget));
}

static int arena_traversal_hypershot_ready(void) {
    unsigned int d0=*(volatile uint8_t *)(rc3_base+0x00B8AF90u+0xD0u);
    unsigned int d1=*(volatile uint8_t *)(rc3_base+0x00B8AF90u+0xD1u);
    uintptr_t descriptor;
    if(!arena_traversal_asset(11u,0xD0u) || !arena_weapon_class(0xD0u,1) ||
       !arena_weapon_class(0xD1u,1) ||
       *(volatile uintptr_t *)(rc3_base+0x00B8A900u+d0*4u)!=(rc3_base+0x002628E9u) ||
       *(volatile uintptr_t *)(rc3_base+0x00B8A900u+d1*4u)!=(rc3_base+0x00267417u))return 0;
    descriptor=*(volatile uintptr_t *)(rc3_base+0x00B8A540u+d0*4u);
    /* Stock D0 has one animation, not a firearm's draw/idle/putaway set.
     * Native81113F96 and81113E14 themselves test>=2 and>=3 before using
     * those optional animations. Require only its actual animation0. */
    return arena_wrench_joint_available(descriptor,0u) &&
           arena_wrench_joint_available(descriptor,1u) &&
           *(volatile uint8_t *)(descriptor+0x0Cu)>=1u &&
           arena_siege_pointer(*(volatile uintptr_t *)(descriptor+0x48u),4u);
}

/* Read-only default MP equipment capability. PS3 grants11 at player init,
 * but this port never edits campaign FDAC/quickslots or firearm ownership.
 * Cache ownership is also the generation token; before() releases it on a
 * changed live Hero/span and release() clears the queued request on Quit. */
static int arena_traversal_equipment_available(void) {
    uintptr_t hero,start,end;
    unsigned int i;
    if(!arena_weapon_scene() || arena_respawn_phase!=ARENA_RESPAWN_ALIVE ||
       *(volatile int *)(rc3_base+0x00A0F700u)<=0 || arena_vehicle_active() ||
       arena_turret_active() || !arena_owner_chain_valid(0,&hero) ||
       hero!=arena_swing_hero || arena_swing_count!=14u ||
       arena_gstream_patch[0]<0 || arena_gstream_patch[0]==0x7FFFFFFF ||
       !arena_traversal_hypershot_ready())return 0;
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(start!=arena_swing_span || !arena_siege_pointer(start,0x100u) ||
       end<=start || end-start>0x400000u || ((end-start)&0xFFu))return 0;
    for(i=0;i<32u;++i) {
        uintptr_t m=arena_swing_targets[i];
        if(*(volatile uintptr_t *)(rc3_base+0x00B5FFC8u+i*4u)!=m ||
           (m && (m<start || m>=end || ((m-start)&0xFFu) ||
             *(volatile uint16_t *)(m+0xAAu)!=0x19C4u ||
             *(volatile uint8_t *)(m+0x20u)>=0x80u)))return 0;
    }
    return *(volatile uint16_t *)(rc3_base+0x00809500u+11u*0xF0u+0x38u)==0xEABEu &&
           *(volatile uint16_t *)(rc3_base+0x00809500u+11u*0xF0u+0x44u)==0x0BA7u;
}
static int arena_traversal_equipment_queue(void) {
    if(!arena_traversal_equipment_available() || arena_weapon_request || arena_weapon_stage)return 0;
    arena_swing_equipment_hero=arena_swing_hero;
    arena_swing_equipment_span=arena_swing_span;
    arena_swing_equipment_pending=11u;
    append_log("Arena equipment: Swingshot queued; waiting for wheel input release.\n");
    return 1;
}
static int arena_traversal_equipment_request_valid(uintptr_t hero) {
    if(!arena_swing_equipment_pending)return 0;
    if(arena_swing_equipment_hero!=hero || arena_swing_equipment_span!=arena_swing_span ||
       !arena_traversal_equipment_available() || arena_weapon_request || arena_weapon_stage) {
        arena_traversal_equipment_cancel();return 0;
    }
    return 1;
}

/* 811246BE calls the joint-cache producer81120740 immediately before this
 * hooked auxiliary stage at811246C2. It produces9 matrices via8117A6F6;
 * no stale cache or guessed hand-joint transform is substituted here. */
static int arena_traversal_placement_valid(uintptr_t hero,uintptr_t held) {
    uintptr_t descriptor=*(volatile uintptr_t *)(hero+0x24u),matrix;
    unsigned int cell,i;
    unsigned int selector=*(volatile unsigned int *)(rc3_base+0x00809500u+11u*0xF0u+0xCu);
    arena_swing_place_selector=selector;arena_swing_place_descriptor=descriptor;
    arena_swing_place_slots=arena_swing_place_joints=arena_swing_place_finite=arena_swing_place_basis=0;
    arena_swing_place_first_cell=arena_swing_place_first_joint=~0u;arena_swing_place_other=0;
    memset(arena_swing_place_matrix,0,sizeof(arena_swing_place_matrix));
    /* The private clone's outer limit is1, so unrelated slots are never
     * read. Slot0 secondary/tertiary must still be null for native selector
     * and teardown, which also operate on the primary slot's cells. */
    for(cell=0;cell<3u;++cell) {
        uintptr_t value=*(volatile uintptr_t *)(rc3_base+0x00A0E0B0u+cell*4u);
        if(value && (cell || value!=held)) {
            arena_swing_place_slots|=1u<<cell;
            if(arena_swing_place_first_cell==~0u) {
                arena_swing_place_first_cell=cell;arena_swing_place_other=value;
            }
        }
    }
    for(i=0;i<9u;++i) {
        unsigned int joint=*(volatile unsigned int *)(rc3_base+0x0082E684u+i*4u);
        if(!arena_wrench_joint_available(descriptor,joint)) {
            arena_swing_place_joints|=1u<<i;
            if(arena_swing_place_first_joint==~0u)arena_swing_place_first_joint=joint;
        }
    }
    if(selector>=9u)return 0;
    matrix=rc3_base+0x00A0DAE0u+selector*0x40u;
    for(i=0;i<16u;++i) {
        arena_swing_place_matrix[i]=*(volatile uint32_t *)(matrix+i*4u);
        if(!__builtin_isfinite(*(volatile float *)(matrix+i*4u)))arena_swing_place_finite|=1u<<i;
    }
    for(i=0;i<3u;++i) {
        float x=*(volatile float *)(matrix+i*16u);
        float y=*(volatile float *)(matrix+i*16u+4u);
        float z=*(volatile float *)(matrix+i*16u+8u);
        float length=x*x+y*y+z*z;
        if(!__builtin_isfinite(length) || length<=0.0f)arena_swing_place_basis|=1u<<i;
    }
    return !(arena_swing_place_slots|arena_swing_place_joints|arena_swing_place_finite|arena_swing_place_basis);
}

static void arena_traversal_weapon_report(unsigned int reason,uintptr_t held) {
    unsigned int built=*(volatile unsigned int *)(rc3_base+0x00A0E0D8u);
    unsigned int pending=*(volatile unsigned int *)(rc3_base+0x00A0F4C4u);
    unsigned int mode=*(volatile unsigned int *)(rc3_base+0x00A0E0D4u);
    unsigned int key=reason|(built<<8)|(pending<<16)|(mode<<24);
    char line[256];
    if(arena_swing_weapon_reports>=48u ||
       (key==arena_swing_weapon_last_key && held==arena_swing_weapon_last_held))return;
    ++arena_swing_weapon_reports;arena_swing_weapon_last_key=key;arena_swing_weapon_last_held=held;
    snprintf(line,sizeof(line),"MP Hypershot weapon: reason=%u built=%u pending=%u mode=%u "
        "held=%08X auto=%u saved=%u return=%u state=%d.\n",reason,built,pending,mode,(unsigned)held,
        (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F497u),
        (unsigned)*(volatile unsigned int *)(rc3_base+0x00A0F4E0u),
        (unsigned)*(volatile unsigned int *)(rc3_base+0x00A0F4FCu),
        *(volatile int *)(rc3_base+0x00A0F474u));
    append_log(line);
    if(reason==2u) {
        snprintf(line,sizeof(line),"MP Hypershot selection: forced=%u nextSlot=%u deferred=%u "
            "selected=%u resident47/111=%d/%d F498=%u F49D/F496/F779=%u/%u/%u request/stage=%u/%u.\n",
            *(volatile unsigned int *)(rc3_base+0x00A0F4A8u),
            *(volatile unsigned int *)(rc3_base+0x00A0F4ACu),
            *(volatile unsigned int *)(rc3_base+0x00A0F518u),
            *(volatile unsigned int *)(rc3_base+0x00A0CE88u),
            arena_weapon_resident(47u),arena_weapon_resident(111u),
            (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F498u),
            (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F49Du),
            (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F496u),
            (unsigned)*(volatile uint8_t *)(rc3_base+0x00A0F779u),
            (unsigned)arena_weapon_request,(unsigned)arena_weapon_stage);
        append_log(line);
    }
    if(reason==3u) {
        char detail[768];
        uintptr_t other=arena_swing_place_other,desc=arena_swing_place_descriptor;
        unsigned int cls=0xFFFFu,object_state=0xFFu,bones=0;
        if(arena_siege_pointer(other,0x100u)) {
            cls=*(volatile uint16_t *)(other+0xAAu);
            object_state=*(volatile uint8_t *)(other+0x20u);
        }
        if(arena_siege_pointer(desc,0x50u))bones=*(volatile uint8_t *)(desc+8u);
        snprintf(detail,sizeof(detail),"MP Hypershot placement: selector=%u slotMask=%06X "
            "firstCell=%u other=%08X class=%04X mobystate=%u jointMask=%03X firstJoint=%u "
            "heroDesc=%08X bones=%u finiteMask=%04X basisMask=%X matrix="
            "%08X,%08X,%08X,%08X/%08X,%08X,%08X,%08X/"
            "%08X,%08X,%08X,%08X/%08X,%08X,%08X,%08X.\n",
            arena_swing_place_selector,arena_swing_place_slots,arena_swing_place_first_cell,
            (unsigned)other,cls,object_state,arena_swing_place_joints,arena_swing_place_first_joint,
            (unsigned)desc,bones,arena_swing_place_finite,arena_swing_place_basis,
            arena_swing_place_matrix[0],arena_swing_place_matrix[1],arena_swing_place_matrix[2],arena_swing_place_matrix[3],
            arena_swing_place_matrix[4],arena_swing_place_matrix[5],arena_swing_place_matrix[6],arena_swing_place_matrix[7],
            arena_swing_place_matrix[8],arena_swing_place_matrix[9],arena_swing_place_matrix[10],arena_swing_place_matrix[11],
            arena_swing_place_matrix[12],arena_swing_place_matrix[13],arena_swing_place_matrix[14],arena_swing_place_matrix[15]);
        append_log(detail);

    }
}

/* Called immediately AFTER the already retained8111FE72 constructor inside
 * hero_auxiliary_update_hook. Restore only the missing Hypershot slot0
 * selector, original placement and held callback, not the other6 selectors.
 * Native callbacks own D1 creation/deletion, Circle dispatch and swing states. */
static void __attribute__((unused)) arena_traversal_weapon_stage(void) {
    uintptr_t hero,held,pad,descriptor,pvar,child;
    unsigned int built,pending,mode,i,saved;
    int d0,automatic=0,manual;
    if(arena_weapon_request || arena_weapon_stage)arena_traversal_equipment_cancel();
    if(!(arena_traversal_override&1) || !arena_hero_frame_active ||
       arena_match_phase!=ARENA_PHASE_RUNNING || arena_local_ui_blocks_input() ||
       arena_respawn_phase!=ARENA_RESPAWN_ALIVE || arena_vehicle_active() || arena_turret_active() ||
       arena_weapon_request || arena_weapon_stage ||
       *(volatile int *)(rc3_base+0x00A0F700u)<=0 ||
       !arena_owner_chain_valid(0,&hero) || hero!=arena_swing_hero)return;
    manual=arena_traversal_equipment_request_valid(hero);
    built=*(volatile unsigned int *)(rc3_base+0x00A0E0D8u);
    pending=*(volatile unsigned int *)(rc3_base+0x00A0F4C4u);
    held=*(volatile uintptr_t *)(rc3_base+0x00A0E0B0u);
    mode=*(volatile unsigned int *)(rc3_base+0x00A0E0D4u);
    if(*(volatile uint8_t *)(rc3_base+0x00A0F497u) &&
       *(volatile int16_t *)(rc3_base+0x00A0D90Eu)==1) {
        uintptr_t target=*(volatile uintptr_t *)(rc3_base+0x00A0D900u);
        for(i=0;i<arena_swing_count;++i)if(target==arena_swing_targets[i]) {
            automatic=(*(volatile uint16_t *)(target+0x34u)&0x1001u)==0x1000u;break;
        }
    }
    if(built!=11u && pending!=11u && !automatic && !manual)return;
    if(!arena_traversal_hypershot_ready()) {arena_traversal_weapon_report(1u,held);return;}
    if(!arena_swing_placement_clone_validated) {
        arena_swing_placement_clone_validated=
            rc3_base==0x81000000u && !memcmp((const void *)(rc3_base+0x0011F3C2u),
                arena_hypershot_placement_original,sizeof(arena_hypershot_placement_original))?1:-1;
    }
    if(arena_swing_placement_clone_validated!=1) {arena_traversal_weapon_report(4u,held);return;}
    saved=*(volatile unsigned int *)(rc3_base+0x00A0F4E0u);
    /* Manual11 and its selected11 continuation do not consume a dormant saved return. With the allowed
     * slot0, only pre-existing F4FC can enter81113858; the internal
     * return-producing branch is slot3-only (8111374E..52). Keep the
     * exact saved-value check when an actual return is pending. */
    if((manual || ((built==11u || pending==11u) &&
        *(volatile unsigned int *)(rc3_base+0x00A0CE88u)==11u)) &&
       !*(volatile unsigned int *)(rc3_base+0x00A0F4FCu))saved=0u;
    /* Slot0's native auto-acquire overwrites F4E0 with built at811134D6,
     * before return consumption at81113858. Validate that value, not an
     * evicted prior firearm left by an explicit stream switch. F498 clears
     * intent except for built9 (8111331E..38). For wrench, F49D/F779
     * return before any saved-value read; otherwise auto-acquire overwrites
     * it. Square still yields below before calling the native selector. */
    if(automatic && held && mode==2u && built && built!=11u && pending!=11u &&
       (!*(volatile uint8_t *)(rc3_base+0x00A0F498u) || built==9u))
        saved=built;
    if(!arena_traversal_gadget_valid(built) || !arena_traversal_gadget_valid(pending) ||
       !arena_traversal_gadget_valid(saved) ||
       !arena_traversal_gadget_valid(*(volatile unsigned int *)(rc3_base+0x00A0F4A8u)) ||
       !arena_traversal_gadget_valid(*(volatile unsigned int *)(rc3_base+0x00A0F4ACu)) ||
       !arena_traversal_gadget_valid(*(volatile unsigned int *)(rc3_base+0x00A0F518u)) ||
       !arena_traversal_gadget_valid(*(volatile unsigned int *)(rc3_base+0x00A0CE88u))) {
        arena_traversal_weapon_report(2u,held);return;
    }
    pad=*(volatile uintptr_t *)(rc3_base+0x00815590u);
    if(!arena_siege_pointer(pad,0xC8u))return;
    /* Explicit Square remains the existing wrench owner's action. The native
     * selector checks Square beforeF497 and could otherwise immediately
     * replace that explicit choice with its automatic acquisition request. */
    if((*(volatile unsigned int *)(pad+0xA0u)|
        *(volatile unsigned int *)(pad+0xA4u))&0x80u) {
        if(manual)arena_traversal_equipment_cancel();
        return;
    }
    if(!arena_traversal_placement_valid(hero,held)) {arena_traversal_weapon_report(3u,held);return;}
    d0=built==11u;
    if(held) {
        if(!arena_siege_pointer(held,0x100u) ||
           !arena_siege_pointer(*(volatile uintptr_t *)(held+0x24u),0x50u) ||
           *(volatile uint8_t *)(held+0x20u)>=0x80u)return;
        if(d0) {
            if(*(volatile uint16_t *)(held+0xAAu)!=0xD0u ||
               *(volatile uintptr_t *)(held+0x64u)!=(rc3_base+0x002628E9u))return;
            pvar=*(volatile uintptr_t *)(held+0x68u);
            if(!arena_siege_pointer(pvar,0x40u))return;
            child=*(volatile uintptr_t *)(pvar+0x14u);
            if(child && (!arena_siege_pointer(child,0x100u) ||
               *(volatile uint16_t *)(child+0xAAu)!=0xD1u ||
               *(volatile uintptr_t *)(child+0x64u)!=(rc3_base+0x00267417u) ||
               !arena_siege_pointer(*(volatile uintptr_t *)(child+0x68u),0x80u)))return;
            /* Original placement math, bounded to slot0 inside the private
             * clone. Headerless native050A in slot2 is never accessed. */
            arena_hypershot_placement_clone(hero);
        } else if(!arena_native_gun_held() &&
                  !(built==9u && *(volatile uint16_t *)(held+0xAAu)==0x47u &&
                    arena_wrench_class_ready))return;
    }
    if(held && mode==3u) {
        /* Native81113FAC..FD8: slot0 goes straight to teardown, even when
         * putaway animation has not finished. Do not call a deleted pointer. */
        ++*(volatile uint8_t *)(rc3_base+0x00A0E0CBu);
        ((void(*)(int,int))(rc3_base+0x00113E8Du))(0,
            *(volatile int *)(rc3_base+0x009644C0u)+2);
        arena_traversal_weapon_report(0u,0);return;
    }
    if(!held || mode==2u) {
        if(d0 && held)++*(volatile unsigned int *)(rc3_base+0x00A0E0D0u);
        /* Retained wheel8115469E publishes F4A8. Selector811139BE..DE
         * owns pending/selected and original teardown. Publish only after
         * every resource/owner/placement/input guard, never from UI code.
         * If a native gate declines it, withdraw only our unchanged store;
         * retry locally next live frame. Successful pending11 is a handoff. */
        unsigned int previous_request=*(volatile unsigned int *)(rc3_base+0x00A0F4A8u);
        if(manual)*(volatile unsigned int *)(rc3_base+0x00A0F4A8u)=11u;
        ((void(*)(int))(rc3_base+0x001132F7u))(0);
        if(manual) {
            if(*(volatile unsigned int *)(rc3_base+0x00A0F4C4u)==11u &&
               *(volatile unsigned int *)(rc3_base+0x00A0CE88u)==11u) {
                /* Complete our accepted one-shot while still synchronous.
                 * Native equal-request81113958..5A/81113A14 does this on its
                 * next pass. Constructor8111FEBA explicitly accepts zero;
                 * leaving11 would block a death/weapon switch interrupting
                 * construction. Never clear another producer's new value. */
                if(*(volatile unsigned int *)(rc3_base+0x00A0F4A8u)==11u)
                    *(volatile unsigned int *)(rc3_base+0x00A0F4A8u)=0u;
                arena_traversal_equipment_cancel();
                arena_wrench_selected=0;
                append_log("Arena equipment: native selector accepted manual Swingshot.\n");
            } else if(*(volatile unsigned int *)(rc3_base+0x00A0F4A8u)==11u)
                *(volatile unsigned int *)(rc3_base+0x00A0F4A8u)=previous_request;
        }
        /* The existing post-Hero gun adapter supplies its one ready-counter
         * increment and callback. Never run those a second time here. */
        if(d0 && held) {
            descriptor=*(volatile uintptr_t *)(held+0x24u);
            if((*(volatile uint8_t *)(held+0x60u)&2u) &&
               !*(volatile uint8_t *)(held+0x43u) &&
               *(volatile uint8_t *)(descriptor+0x0Cu)>=2u)
                ((void(*)(uintptr_t,int,int,int))(rc3_base+0x00181317u))(held,1,0,2);
        }
    }
    if(d0 && held && *(volatile uintptr_t *)(rc3_base+0x00A0E0B0u)==held) {
        /* Original slot0 first-person exception81113FE6..FFF8 is retained. */
        if(*(volatile int *)(rc3_base+0x00A0E560u)!=2)
            ((void(*)(uintptr_t))(rc3_base+0x002628E9u))(held);
        if(arena_wrench_visual)set_arena_wrench_visible(arena_wrench_visual,0);
    }
    arena_traversal_weapon_report(0u,*(volatile uintptr_t *)(rc3_base+0x00A0E0B0u));
}

/* Intentionally not reset by release: a rejected cache must not log each
 * frame while the same lifecycle guard remains false. No gameplay writes. */
static unsigned int arena_swing_guard_reports,arena_swing_guard_last=~0u;
static void arena_traversal_guard_report(unsigned int reason,unsigned int index,uintptr_t record) {
    uintptr_t current=0,hero=0,start=0,end=0,expected=0,actual=0;
    unsigned int cls=0xFFFFu,state=0xFFu,flags=0;
    unsigned int key=reason|(index<<16);
    char line[512];
    if(!rc3_base || key==arena_swing_guard_last || arena_swing_guard_reports>=24u)return;
    arena_swing_guard_last=key;++arena_swing_guard_reports;
    current=*(volatile uintptr_t *)(rc3_base+0x009D4BD0u);
    hero=*(volatile uintptr_t *)(rc3_base+0x00A0F470u);
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(index<32u) {
        expected=arena_swing_targets[index];
        actual=*(volatile uintptr_t *)(rc3_base+0x00B5FFC8u+index*4u);
        if(arena_siege_pointer(expected,0x100u)) {
            cls=*(volatile uint16_t *)(expected+0xAAu);
            state=*(volatile uint8_t *)(expected+0x20u);
            flags=*(volatile uint16_t *)(expected+0x34u);
        }
    }
    snprintf(line,sizeof(line),"Swing frame guard: reason=%04X index=%u state=%d phase=%d respawn=%d "
        "record=%08X current=%08X hero=%08X savedHero=%08X span=%08X..%08X savedSpan=%08X "
        "cache=%08X expected=%08X class=%04X objstate=%u flags=%04X count=%u "
        "transition=%d level=%d players=%d HP=%d assets=%d/%d.\n",reason,index,
        *(volatile int *)(rc3_base+0x00A0F474u),arena_match_phase,arena_respawn_phase,
        (unsigned)record,(unsigned)current,(unsigned)hero,(unsigned)arena_swing_hero,
        (unsigned)start,(unsigned)end,(unsigned)arena_swing_span,(unsigned)actual,(unsigned)expected,
        cls,state,flags,arena_swing_count,
        *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET),
        *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET),
        *(volatile int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET),
        *(volatile int *)(rc3_base+0x00A0F700u),arena_traversal_asset(11u,0xD0u),
        arena_traversal_asset(13u,0xADu));
    append_log(line);
    if(reason==1u && arena_siege_pointer(current,0xB0u) &&
       arena_siege_pointer(record,0xB0u)) {
        uintptr_t state=*(volatile uintptr_t *)(current+0x70u);
        uintptr_t original=*(volatile uintptr_t *)(record+0x70u);
        snprintf(line,sizeof(line),"Swing camera guard: current=%08X state=%08X owner=%08X "
            "original=%08X owner=%08X slotHero=%08X type86/8C=%d/%d active8E=%d "
            "originalType86/8C=%d/%d originalActive8E=%d chain=%d.\n",
            (unsigned)current,(unsigned)state,
            arena_siege_pointer(state,0x144u)?(unsigned)*(volatile uintptr_t *)(state+0x140u):0u,
            (unsigned)original,
            arena_siege_pointer(original,0x144u)?(unsigned)*(volatile uintptr_t *)(original+0x140u):0u,
            (unsigned)*(volatile uintptr_t *)(rc3_base+0x009D4DC0u),
            *(volatile int16_t *)(current+0x86u),*(volatile int16_t *)(current+0x8Cu),
            *(volatile int16_t *)(current+0x8Eu),
            *(volatile int16_t *)(record+0x86u),*(volatile int16_t *)(record+0x8Cu),
            *(volatile int16_t *)(record+0x8Eu),
            state==rc3_base+0x009DE900u?arena_owner_chain_valid(0,0):-1);
        append_log(line);
    }
}

/* Native swing camera7/type6 keeps the live owner in E900 and parks the
 * ordinary camera's state in EB80. Camera selection is not owner loss. */
static int arena_traversal_camera_valid(uintptr_t record,uintptr_t hero) {
    uintptr_t current=*(volatile uintptr_t *)(rc3_base+0x009D4BD0u);
    int state=*(volatile int *)(rc3_base+0x00A0F474u);
    if(current==record)return 1;
    return arena_swing_count==14u && hero==arena_swing_hero &&
        (state==43 || state==44) &&
        current==rc3_base+0x009D69D0u &&
        *(volatile int16_t *)(current+0x86u)==7 &&
        *(volatile int16_t *)(current+0x8Cu)==6 &&
        *(volatile uintptr_t *)(current+0x70u)==rc3_base+0x009DE900u &&
        *(volatile uintptr_t *)(record+0x70u)==rc3_base+0x009DEB80u &&
        *(volatile uintptr_t *)(rc3_base+0x009DEB80u+0x140u)==hero;
}

static void arena_traversal_before(uintptr_t record) {
    uintptr_t hero,start,end,m;
    unsigned int i,count=0;
    uintptr_t targets[32]={0};
    if(!rc3_base || arena_match_phase!=ARENA_PHASE_RUNNING ||
       arena_target_level!=44 || record!=rc3_base+0x009D6710u ||
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=44 ||
       *(volatile int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)!=1 ||
       *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)!=0 ||
       !arena_traversal_camera_valid(record,*(volatile uintptr_t *)(rc3_base+0x00A0F470u)) ||
       !arena_owner_chain_valid(0,&hero)) {
        arena_traversal_guard_report(1u,32u,record); arena_traversal_release(); return;
    }
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(!arena_siege_pointer(start,0x100u) || end<=start ||
       end-start>0x400000u || ((end-start)&0xFFu)) {
        arena_traversal_guard_report(2u,32u,record); arena_traversal_release(); return;
    }
    if(arena_swing_span!=start || arena_swing_hero!=hero) {
        if(arena_swing_count)arena_traversal_guard_report(3u,32u,record);
        arena_traversal_release();
    }
    if(arena_swing_count) for(i=0;i<32u;++i) {
        m=arena_swing_targets[i];
        if(*(volatile uintptr_t *)(rc3_base+0x00B5FFC8u+i*4u)!=m ||
           (m && (m<start || m>=end || ((m-start)&0xFFu) ||
             *(volatile uint16_t *)(m+0xAAu)!=0x19C4u ||
             *(volatile uint8_t *)(m+0x20u)>=0x80u ||
             !arena_siege_pointer(*(volatile uintptr_t *)(m+0x68u),0x50u)))) {
            arena_traversal_guard_report(4u,i,record); arena_traversal_release(); return;
        }
    }
    if(!arena_swing_count) {
        for(m=start;m<end;m+=0x100u) {
            uintptr_t pvar;
            if(*(volatile uint16_t *)(m+0xAAu)!=0x19C4u) continue;
            pvar=*(volatile uintptr_t *)(m+0x68u);
            if(count>=32u || !arena_siege_pointer(pvar,0x50u) ||
               *(volatile uintptr_t *)(m+0x64u)!=((rc3_base+0x0025DD00u)|1u)) {
                arena_traversal_guard_report(5u,count,record);return;
            }
            targets[count++]=m;
        }
        /* Exact converted Metropolis authored target set. Do not overwrite
         * another native level's cache or publish a partial/stale set. */
        if(count!=14u) {arena_traversal_guard_report(6u,count,record);return;}
        for(i=0;i<32u;++i)
            if(*(volatile uintptr_t *)(rc3_base+0x00B5FFC8u+i*4u)) {
                arena_traversal_guard_report(7u,i,record);return;
            }
        for(i=0;i<count;++i) {
            arena_swing_targets[i]=targets[i];
            *(volatile uintptr_t *)(rc3_base+0x00B5FFC8u+i*4u)=targets[i];
        }
        arena_swing_count=count; arena_swing_span=start; arena_swing_hero=hero;
        append_log("MP Hypershot: bound14 authored19C4 targets to retained native swing cache.\n");
    }
    if(arena_respawn_phase!=ARENA_RESPAWN_ALIVE ||
       *(volatile int *)(rc3_base+0x00A0F700u)<=0 ||
       arena_gstream_patch[0]<0 || arena_gstream_patch[0]==0x7FFFFFFF) {
        arena_traversal_equipment_cancel();
        arena_traversal_guard_report(8u,32u,record);return;
    }
    if(arena_swing_equipment_pending && !arena_traversal_equipment_available())
        arena_traversal_equipment_cancel();
    /* A modal blocks input, not passive magnetic support. Native81111ED6
     * clears fixed368 every frame, then requires FDAC+13 to re-establish it.
     * The live-world pause still runs Hero physics with neutral input. Keep
     * this resource-validated lease through that frame; after restores it. */
    if(arena_traversal_asset(13u,0xADu)) {
        arena_traversal_saved_boots=*(volatile uint8_t *)(rc3_base+0x00A0FDB9u);
        *(volatile uint8_t *)(rc3_base+0x00A0FDB9u)=1;
        arena_traversal_override|=2;
    }
    if(arena_local_ui_blocks_input()) {
        arena_traversal_guard_report(8u,32u,record);return;
    }
    /* Limit availability to this validated player's native Hero update and
     * restore immediately afterwards. No inventory setter or save is called.
     * Boots remain subject to native surface2/11/12 gates at81111ED6. */
    if(arena_traversal_asset(11u,0xD0u)) {
        arena_traversal_saved_hypershot=*(volatile uint8_t *)(rc3_base+0x00A0FDB7u);
        *(volatile uint8_t *)(rc3_base+0x00A0FDB7u)=1;
        arena_traversal_override|=1;
    }
    if((unsigned int)arena_traversal_override!=arena_traversal_reported_assets) {
        char line[128];
        snprintf(line,sizeof(line),"MP traversal native-frame assets: Hypershot=%d GravityBoots=%d.\n",
                 !!(arena_traversal_override&1),!!(arena_traversal_override&2));
        append_log(line);
        arena_traversal_reported_assets=(unsigned int)arena_traversal_override;
    }
    if(!(arena_traversal_override&1))arena_traversal_guard_report(9u,32u,record);
    else arena_swing_guard_last=0;
    arena_traversal_mp_acquire();
    arena_traversal_probe_before();
}
