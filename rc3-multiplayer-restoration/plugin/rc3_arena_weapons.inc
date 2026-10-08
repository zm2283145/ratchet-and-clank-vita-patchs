/* Two proved native firearms only. The archive stream owns one mutable
 * model buffer/index, so UI selection is a request, never a synchronous load.
 * 81113E8C invokes the old held cleanup before deletion; 8116E48C owns sound
 * replacement, texture rebinding and native model registration. */
typedef struct ArenaNativeWeapon {
    unsigned int gadget,oclass,shot,slot,callback;
} ArenaNativeWeapon;
static const ArenaNativeWeapon arena_native_weapons[2]={
    {47u,0x18BEu,0x1851u,17u,0x0042A512u},
    {111u,0x0C04u,0x186Fu,27u,0x0029E132u}
};
static volatile unsigned int arena_weapon_request;
static unsigned int arena_weapon_stage,arena_weapon_wait_frame;
static uintptr_t arena_weapon_generation,arena_weapon_span;
static int arena_weapon_reserved=-1;
static unsigned int arena_weapon_last_firearm=47u;
static uintptr_t arena_flux_capacity;
static uint16_t arena_flux_saved_capacity;
static int arena_flux_loadout;
static volatile unsigned int arena_weapon_owned_mask;
static unsigned int arena_weapon_saved_ammo_mask;
static uint32_t arena_weapon_saved_ammo[2];
static int install_arena_native_gun_capacity(void);
static unsigned int arena_weapon_probe_frame,arena_weapon_probe_step;
static unsigned int arena_weapon_probe_gadget;
static unsigned int arena_weapon_gate_logs,arena_weapon_gate_last;
static unsigned int arena_weapon_service_frame;
static unsigned int arena_default_loadout_failures;

static const ArenaNativeWeapon *arena_weapon_definition(unsigned int gadget) {
    unsigned int i;
    for(i=0;i<2u;++i)if(arena_native_weapons[i].gadget==gadget)return &arena_native_weapons[i];
    return 0;
}
static int arena_weapon_scene(void) {
    uintptr_t context;
    if(!rc3_base || !rc3_data_base || arena_match_phase!=ARENA_PHASE_RUNNING ||
       arena_target_level!=44 || *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=44 ||
       *(volatile int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)!=1 ||
       *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)!=0)return 0;
    context=*(volatile uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET);
    return arena_plausible_pointer(context) && *(volatile uint8_t *)(context+0xC8u)==1u;
}
/* Arena inventory is not the archive's availability, nor campaign ownership.
 * PS3 8C0488 grants a bit/quick-select entry without equipping the weapon. */
static unsigned int arena_weapon_bit(unsigned int gadget) {
    return gadget==47u?1u:(gadget==111u?2u:0u);
}
static int arena_weapon_owned(unsigned int gadget) {
    return arena_weapon_scene() && arena_weapon_generation==rc3_base &&
        *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)==arena_weapon_span &&
        (arena_weapon_owned_mask&arena_weapon_bit(gadget))!=0u;
}
static int arena_weapon_class(unsigned int cls,int model) {
    unsigned int slot=*(volatile uint8_t *)(rc3_base+0x00B8AF90u+cls);
    uintptr_t descriptor;
    if(slot==255u || slot>=*(volatile unsigned int *)(rc3_base+ARENA_CLASS_COUNT_OFFSET) ||
       *(volatile uint16_t *)(rc3_base+0x00B8ADB0u+slot*2u)!=cls)return 0;
    descriptor=*(volatile uintptr_t *)(rc3_base+0x00B8A540u+slot*4u);
    return arena_plausible_pointer(descriptor) &&
        (!model || arena_plausible_pointer(*(volatile uintptr_t *)descriptor));
}
/* Headerless projectile rows use the supplemental registration pool. Native
 * 811788E4 compares the bound model class, then chooses CF94 on mismatch or
 * A900 on match; a null model is normal for these procedural projectiles. */
static int arena_weapon_projectile(unsigned int cls,uintptr_t expected) {
    unsigned int slot=*(volatile uint8_t *)(rc3_base+0x00B8AF90u+cls);
    if(slot==255u)return 0;
    if(slot<*(volatile unsigned int *)(rc3_base+ARENA_CLASS_COUNT_OFFSET) &&
       *(volatile uint16_t *)(rc3_base+0x00B8ADB0u+slot*2u)==cls)
        return *(volatile uintptr_t *)(rc3_base+0x00B8A900u+slot*4u)==expected;
    return slot<*(volatile unsigned int *)(rc3_base+0x00B8D214u) &&
        *(volatile uintptr_t *)(rc3_base+0x00B8CF94u+slot*4u)==expected;
}
static int arena_weapon_available(unsigned int gadget) {
    const ArenaNativeWeapon *w=arena_weapon_definition(gadget);
    uintptr_t stream=rc3_base+ARENA_GSTREAM_OFFSET,header,definition;
    if(!w || !arena_setup_weapon_enabled(gadget) || !arena_weapon_scene())return 0;
    definition=rc3_base+0x00809500u+gadget*0xF0u;
    header=*(volatile uintptr_t *)(stream+0x44u);
    if(!arena_weapon_projectile(w->shot,
       (rc3_base+(gadget==47u?0x003C8090u:0x003F7538u))|1u))return 0;
    return *(volatile uint8_t *)(rc3_base+0x00816468u+gadget)==gadget &&
        *(volatile uint32_t *)(definition+0x10u)==w->oclass &&
        arena_plausible_pointer(*(volatile uintptr_t *)(stream+0x40u)) &&
        arena_gstream_slot(header,w->oclass)==(int)w->slot;
}
static int arena_weapon_resident(unsigned int gadget) {
    const ArenaNativeWeapon *w=arena_weapon_definition(gadget);
    uintptr_t stream=rc3_base+ARENA_GSTREAM_OFFSET;
    if(!w || !arena_weapon_available(gadget) || arena_weapon_reserved<0 ||
       arena_weapon_generation!=rc3_base ||
       *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)!=arena_weapon_span ||
       *(volatile int16_t *)(stream+0x12u)!=arena_weapon_reserved ||
       *(volatile int16_t *)(stream+0x14u)!=(int)w->slot ||
       *(volatile uint8_t *)(rc3_base+0x00B8AF90u+w->oclass)!=(unsigned int)arena_weapon_reserved)
        return 0;
    return arena_weapon_class(w->oclass,1) &&
        *(volatile uintptr_t *)(rc3_base+0x00B8A900u+arena_weapon_reserved*4u)==
            ((rc3_base+w->callback)|1u) &&
        *(volatile uintptr_t *)(rc3_base+0x00B8A540u+arena_weapon_reserved*4u)==
            *(volatile uintptr_t *)(stream+0x40u);
}
static int arena_weapon_prepare(void) {
    uintptr_t stream=rc3_base+ARENA_GSTREAM_OFFSET;
    volatile unsigned int *count=(volatile unsigned int *)(rc3_base+ARENA_CLASS_COUNT_OFFSET);
    uintptr_t span=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    if((!arena_weapon_available(47u) && !arena_weapon_available(111u)) ||
       !arena_plausible_pointer(span))return 0;
    if(arena_weapon_reserved>=0)
        return arena_weapon_generation==rc3_base && arena_weapon_span==span &&
            *(volatile int16_t *)(stream+0x12u)==arena_weapon_reserved;
    if(!*count || *count>=239u || !install_arena_gstream_patch())return 0;
    arena_weapon_generation=rc3_base;arena_weapon_span=span;
    arena_weapon_reserved=(int)*count;
    *(volatile int16_t *)(stream+0x12u)=(int16_t)arena_weapon_reserved;
    *(volatile int16_t *)(stream+0x14u)=-1;
    ++*count;
    /* Definition lease only. Resource preparation must not grant ownership
     * or ammo; the configured spawn supply and genuine pickups do that. */
    if(arena_weapon_available(111u)) {
        volatile uint16_t *cap=(volatile uint16_t *)(rc3_base+0x00809500u+111u*0xF0u+0x8Au);
        if(*cap==10u) {
            arena_flux_capacity=(uintptr_t)cap;arena_flux_saved_capacity=*cap;
            *cap=8u;
            arena_flux_loadout=1;
            append_log("Arena weapons: Flux capacity10 -> PS3 MP8; inventory unchanged.\n");
        }
    }
    __sync_synchronize();
    append_log("Arena weapons: one shared stream index reserved for N60/Flux.\n");
    return 1;
}
static int arena_weapon_grant(unsigned int gadget,const char *reason) {
    unsigned int bit=arena_weapon_bit(gadget),index=gadget==111u?1u:0u;
    unsigned int capacity=gadget==111u?8u:500u,before,was_owned;
    volatile uint32_t *ammo;
    char line[224];
    if(!bit || !arena_weapon_scene() || !arena_owner_chain_valid(0,0) ||
       *(volatile int *)(rc3_base+0x00A0F700u)<=0 ||
       !arena_weapon_available(gadget) || !arena_weapon_prepare() ||
       (gadget==47u && !install_arena_native_gun_capacity()) ||
       (gadget==111u && !arena_flux_loadout) ||
       *(volatile uint16_t *)(rc3_base+0x00809500u+gadget*0xF0u+0x8Au)!=capacity)
        return 0;
    ammo=(volatile uint32_t *)(rc3_base+0x00A0F900u+gadget*4u);
    before=*ammo;
    if(!(arena_weapon_saved_ammo_mask&bit)) {
        arena_weapon_saved_ammo[index]=before;arena_weapon_saved_ammo_mask|=bit;
    }
    was_owned=arena_weapon_owned_mask&bit;
    *ammo=capacity;
    arena_weapon_owned_mask|=bit;
    __sync_synchronize();
    snprintf(line,sizeof(line),"Arena weapon grant: %s gadget%u owned%u->1 ammo%u->%u; selection unchanged.\n",
             reason,gadget,was_owned!=0u,before,capacity);
    append_log(line);
    return 1;
}
static int arena_weapon_supported_selection(void) {
    unsigned int selected=*(volatile unsigned int *)(rc3_base+0x00A0F4C4u);
    unsigned int built=*(volatile unsigned int *)(rc3_base+0x00A0E0D8u);
    return arena_weapon_request || arena_weapon_definition(selected) || arena_weapon_definition(built);
}
/* Request/cancellation evidence also covers failures before stream commit.
 * All inferred pointers are range checked; no admission state is changed. */
static void arena_weapon_gate_probe(const char *reason,unsigned int gadget,unsigned int detail) {
    uintptr_t record,state=0,owner=0,context;int mp=-1;
    char line[704];
    if(!rc3_base || !rc3_data_base || arena_weapon_gate_logs>=64u)return;
    ++arena_weapon_gate_logs;
    record=*(volatile uintptr_t *)(rc3_base+0x009D4BD0u);
    context=*(volatile uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET);
    if(arena_plausible_pointer(context) && context<=0x9FFFFF37u)
        mp=*(volatile uint8_t *)(context+0xC8u);
    if(arena_plausible_pointer(record) && record<=0x9FFFFF8Cu)
        state=*(volatile uintptr_t *)(record+0x70u);
    if(arena_plausible_pointer(state) && state<=0x9FFFFEBCu)
        owner=*(volatile uintptr_t *)(state+0x140u);
    snprintf(line,sizeof(line),
        "Arena weapon gate: %s gadget%u reason%02X request%u stage%u frame%u serviced%u phase%d level%d transition%d MP%d HP%d free%d slot50%08X state%08X fixedState%08X expected%08X chain%d owner%08X slotHero%08X Hero%08X sample%08X native%d held%08X built%u mode%u deadline%u forced%u pending%u selected%u F497=%u F4FC=%u reserved%d span%08X/%08X clockGate=%u/%u gameState=%d.\n",
        reason,gadget,detail,arena_weapon_request,arena_weapon_stage,
        *(volatile unsigned int *)(rc3_base+ARENA_GAME_FRAME_OFFSET),arena_weapon_service_frame,
        arena_match_phase,*(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET),
        *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET),mp,
        *(volatile int *)(rc3_base+0x00A0F700u),arena_free_camera_enabled,
        (unsigned int)record,(unsigned int)state,
        *(volatile unsigned int *)(rc3_base+0x009D6780u),(unsigned int)(rc3_base+0x009DE900u),
        arena_plausible_pointer(context) && arena_plausible_pointer(record) &&
            arena_plausible_pointer(state)?arena_owner_chain_valid(0,0):0,(unsigned int)owner,
        *(volatile unsigned int *)(rc3_base+0x009D4DC0u),
        *(volatile unsigned int *)(rc3_base+0x00A0F470u),(unsigned int)arena_sample_hero,
        *(volatile int *)(rc3_base+0x00A0F474u),
        *(volatile unsigned int *)(rc3_base+0x00A0E0B0u),
        *(volatile unsigned int *)(rc3_base+0x00A0E0D8u),
        *(volatile unsigned int *)(rc3_base+0x00A0E0D4u),
        *(volatile unsigned int *)(rc3_base+0x00A0E0C4u),
        *(volatile unsigned int *)(rc3_base+0x00A0F4A8u),
        *(volatile unsigned int *)(rc3_base+0x00A0F4C4u),
        *(volatile unsigned int *)(rc3_base+0x00A0CE88u),
        *(volatile uint8_t *)(rc3_base+0x00A0F497u),
        *(volatile uint8_t *)(rc3_base+0x00A0F4FCu),arena_weapon_reserved,
        (unsigned int)arena_weapon_span,*(volatile unsigned int *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET),
        *(volatile uint8_t *)(rc3_base+0x00A0F4A2u),
        *(volatile unsigned int *)(rc3_base+0x00B53A08u),
        *(volatile int *)(rc3_base+0x00B539F4u));
    append_log(line);
}
static int arena_weapon_select(unsigned int gadget) {
    unsigned int reason=(!arena_weapon_definition(gadget)?1u:0u) |
        (arena_weapon_reserved<0?2u:0u) | (!arena_weapon_available(gadget)?4u:0u) |
        ((gadget==111u && !arena_flux_loadout)?8u:0u) |
        (!arena_weapon_owned(gadget)?16u:0u);
    if(reason) { arena_weapon_gate_probe("select-rejected",gadget,reason);return 0; }
    arena_weapon_request=gadget;arena_weapon_stage=0;
    arena_weapon_gate_last=0;
    arena_weapon_gate_probe("queued",gadget,0u);
    __sync_synchronize();
    return 1;
}
static void arena_weapon_restore_firearm(void) {
    unsigned int gadget=arena_weapon_last_firearm;
    if(!arena_weapon_available(gadget) || !arena_weapon_owned(gadget))
        gadget=arena_weapon_available(47u) && arena_weapon_owned(47u)?47u:111u;
    if(!arena_weapon_owned(gadget))return;
    arena_weapon_select(gadget);
}
/* Read-only constructor admission evidence, at commit and the first owner
 * frame at/after +1,+30,+120. Never repairs a rejected native condition. */
static void arena_weapon_constructor_probe(int commit) {
    static const unsigned int ages[4]={0u,1u,30u,120u};
    uintptr_t start,end,pool_end,held;
    unsigned int frame,age,valid,cls=0xFFFFu,callback=0u,heldstate=0xFFu;
    char line[416];
    if(!arena_weapon_probe_gadget || arena_weapon_probe_step>=4u ||
       !arena_weapon_scene() || arena_weapon_generation!=rc3_base)return;
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    /*811789C4 allocates runtime Mobys in [B8F2A4,B8F2A8), after the
     * authored span; a held gun normally belongs to this second range. */
    pool_end=*(volatile uintptr_t *)(rc3_base+0x00B8F2A8u);
    if(start!=arena_weapon_span)return;
    frame=*(volatile unsigned int *)(rc3_base+ARENA_GAME_FRAME_OFFSET);
    age=frame-arena_weapon_probe_frame;
    if(!commit && age<ages[arena_weapon_probe_step])return;
    held=*(volatile uintptr_t *)(rc3_base+0x00A0E0B0u);
    valid=start>=0x81000000u && end>start && pool_end>=end &&
        pool_end<=0xA0000000u && pool_end-start<=0x400000u &&
        held>=start && held<=pool_end-0x100u &&
        ((held-start)&0xFFu)==0u;
    if(valid) {
        cls=*(volatile uint16_t *)(held+0xAAu);
        callback=*(volatile uint32_t *)(held+0x64u);
        heldstate=*(volatile uint8_t *)(held+0x20u);
    }
    snprintf(line,sizeof(line),
        "Arena weapon constructor: requested%u age%u frame%u held%08X valid%u class%04X callback%08X mobystate%u built%u mode%u deadline%u forced%u pending%u selected%u resident%d Hero%u F495=%u ready%u mask%02X.\n",
        arena_weapon_probe_gadget,age,frame,(unsigned int)held,valid,cls,callback,heldstate,
        *(volatile unsigned int *)(rc3_base+0x00A0E0D8u),
        *(volatile unsigned int *)(rc3_base+0x00A0E0D4u),
        *(volatile unsigned int *)(rc3_base+0x00A0E0C4u),
        *(volatile unsigned int *)(rc3_base+0x00A0F4A8u),
        *(volatile unsigned int *)(rc3_base+0x00A0F4C4u),
        *(volatile unsigned int *)(rc3_base+0x00A0CE88u),
        arena_weapon_resident(arena_weapon_probe_gadget),
        *(volatile unsigned int *)(rc3_base+0x00A0F474u),
        *(volatile uint8_t *)(rc3_base+0x00A0F495u),
        *(volatile unsigned int *)(rc3_base+0x00A0E0D0u),
        *(volatile unsigned int *)(rc3_base+0x00A0E0C0u));
    append_log(line);
    ++arena_weapon_probe_step;
}
static void __attribute__((unused)) arena_weapons_service(void) {
    const ArenaNativeWeapon *w;
    uintptr_t stream=rc3_base+ARENA_GSTREAM_OFFSET,held;
    unsigned int frame,old_class,reason;char line[192];
    if(rc3_base)arena_weapon_service_frame=*(volatile unsigned int *)(rc3_base+ARENA_GAME_FRAME_OFFSET);
    arena_weapon_constructor_probe(0);
    if(!arena_weapon_request)return;
    if(!arena_weapon_scene()) {
        if(arena_weapon_gate_last!=1u)arena_weapon_gate_probe("scene-wait",arena_weapon_request,1u);
        arena_weapon_gate_last=1u;return;
    }
    reason=(arena_vehicle_active()?1u:0u) | (arena_turret_active()?2u:0u) |
       (*(volatile int *)(rc3_base+0x00A0F700u)<=0?4u:0u) | (!arena_owner_chain_valid(0,0)?8u:0u) |
       (*(volatile uintptr_t *)(rc3_base+0x009D4BD0u)!=rc3_base+0x009D6710u?16u:0u) |
       (*(volatile uintptr_t *)(rc3_base+0x009D6780u)!=rc3_base+0x009DE900u?32u:0u);
    if(reason) {
        arena_weapon_gate_probe("owner-cancel",arena_weapon_request,reason);
        arena_weapon_request=arena_weapon_stage=0;return;
    }
    w=arena_weapon_definition(arena_weapon_request);
    if(!w || !arena_weapon_owned(w->gadget) ||
       !arena_weapon_available(w->gadget) || !arena_weapon_prepare()) {
        arena_weapon_gate_probe("resource-cancel",arena_weapon_request,!w?1u:(!arena_weapon_available(w->gadget)?2u:4u));
        arena_weapon_request=arena_weapon_stage=0;return;
    }
    frame=*(volatile unsigned int *)(rc3_base+ARENA_GAME_FRAME_OFFSET);
    held=*(volatile uintptr_t *)(rc3_base+0x00A0E0B0u);
    if(!arena_weapon_stage) {
        if(arena_weapon_resident(w->gadget) && held &&
           *(volatile unsigned int *)(rc3_base+0x00A0E0D8u)==w->gadget) {
            arena_weapon_last_firearm=w->gadget;arena_weapon_request=0;return;
        }
        /* Keep constructor on resident wrench until the old firearm's
         * callback/destructor has returned and a later owner frame begins. */
        *(volatile unsigned int *)(rc3_base+0x00A0F4C4u)=9u;
        ((void(*)(int,int))((rc3_base+ARENA_GADGET_TEARDOWN_OFFSET)|1u))(0,(int)frame+2);
        arena_weapon_wait_frame=frame;arena_weapon_stage=1;
        return;
    }
    if(frame==arena_weapon_wait_frame)return;
    if(held) {
        if(*(volatile uint16_t *)(held+0xAAu)!=0x0047u) {
            arena_weapon_gate_probe("held-cancel",arena_weapon_request,*(volatile uint16_t *)(held+0xAAu));
            arena_weapon_request=arena_weapon_stage=0;return;
        }
        ((void(*)(int,int))((rc3_base+ARENA_GADGET_TEARDOWN_OFFSET)|1u))(0,(int)frame+2);
        if(*(volatile uintptr_t *)(rc3_base+0x00A0E0B0u))return;
    }
    if(!arena_weapon_resident(w->gadget)) {
        old_class=*(volatile uint16_t *)(rc3_base+0x00B8ADB0u+arena_weapon_reserved*2u);
        if(*(volatile int16_t *)(stream+0x14u)>=0 &&
           old_class!=0x18BEu && old_class!=0x0C04u) {
            arena_weapon_gate_probe("stream-cancel",arena_weapon_request,old_class);
            arena_weapon_request=arena_weapon_stage=0;return;
        }
        if((old_class==0x18BEu || old_class==0x0C04u) &&
           *(volatile uint8_t *)(rc3_base+0x00B8AF90u+old_class)==(unsigned int)arena_weapon_reserved)
            *(volatile uint8_t *)(rc3_base+0x00B8AF90u+old_class)=0xFFu;
        *(volatile int16_t *)(stream+0x14u)=-1;
        ((void(*)(unsigned int))((rc3_base+ARENA_GSTREAM_REQUEST_OFFSET)|1u))(w->oclass);
        *(volatile int16_t *)(stream+0x14u)=(int16_t)w->slot;
        __sync_synchronize();
    }
    if(arena_weapon_resident(w->gadget)) {
        *(volatile unsigned int *)(rc3_base+0x00A0CE88u)=w->gadget;
        *(volatile unsigned int *)(rc3_base+0x00A0F4C4u)=w->gadget;
        arena_weapon_last_firearm=w->gadget;arena_wrench_selected=0;
        snprintf(line,sizeof(line),"Arena weapons: stream committed gadget%u class%04X slot%u ammo%u.\n",
                 w->gadget,w->oclass,w->slot,
                 *(volatile unsigned int *)(rc3_base+0x00A0F900u+w->gadget*4u));
        append_log(line);
        arena_weapon_probe_frame=frame;arena_weapon_probe_step=0;
        arena_weapon_probe_gadget=w->gadget;
        arena_weapon_constructor_probe(1);
    } else append_log("Arena weapons: stream verification failed; retaining wrench selection.\n");
    arena_weapon_request=arena_weapon_stage=0;
}
static void arena_weapons_release(void) {
    arena_weapon_request=arena_weapon_stage=0;
    arena_weapon_probe_gadget=arena_weapon_probe_step=0;
    arena_weapon_gate_logs=arena_weapon_gate_last=arena_weapon_service_frame=0;
    arena_default_loadout_failures=0;
    if(arena_flux_capacity && arena_weapon_generation==rc3_base) {
        volatile uint16_t *cap=(volatile uint16_t *)arena_flux_capacity;
        if(*cap==8u)*cap=arena_flux_saved_capacity;
    }
    if(rc3_base && arena_weapon_generation==rc3_base &&
       *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)==arena_weapon_span) {
        unsigned int i;
        for(i=0;i<2u;++i)if(arena_weapon_saved_ammo_mask&(1u<<i))
            *(volatile uint32_t *)(rc3_base+0x00A0F900u+
                arena_native_weapons[i].gadget*4u)=arena_weapon_saved_ammo[i];
    }
    arena_weapon_owned_mask=arena_weapon_saved_ammo_mask=0;
    memset(arena_weapon_saved_ammo,0,sizeof(arena_weapon_saved_ammo));
    arena_flux_capacity=0;arena_flux_loadout=0;
    arena_weapon_reserved=-1;arena_weapon_generation=arena_weapon_span=0;
    arena_weapon_last_firearm=47u;
}
