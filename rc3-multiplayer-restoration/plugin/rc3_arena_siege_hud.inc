/* Level44 Siege health projection. Include after rc3_arena_pause.inc.
 * Reads native health only: no damage consumption, HP writes, team writes,
 * object callback replacement, destruction or match-result production.
 * See research/20261007-subsystems/base_health_feed.md for source evidence. */
#define ARENA_SIEGE_SLOT  0x19u
#define ARENA_SIEGE_GROUP 0x00070000
#define ARENA_SIEGE_ROOT  0x00070000

typedef struct ArenaSiegeSample {
    uintptr_t computer;
    uintptr_t light;
    float current;
    float maximum;
    unsigned int native_gadget_eligible;
} ArenaSiegeSample;

static uintptr_t arena_siege_context;
static uintptr_t arena_siege_root;
static uint32_t arena_siege_descriptor[6];
static unsigned int arena_siege_node_count;
static int arena_siege_failed;
static int arena_siege_logged;
static unsigned int arena_siege_failure_log;
static unsigned int arena_siege_source_stage;
static uintptr_t arena_siege_source_detail;

/* Engine-owned pointers, within the user address interval used by the
 * established arena adapters. This is not a substitute for generation guards. */
static int arena_siege_pointer(uintptr_t pointer, unsigned int bytes) {
    return pointer >= 0x80000000u && pointer < 0xA0000000u - bytes &&
           (pointer & 3u) == 0;
}

static uintptr_t arena_siege_index(uintptr_t start, uintptr_t end,
                                  uint32_t index, uint16_t oclass) {
    uintptr_t moby;
    if(index >= (end-start)/0x100u) return 0;
    moby=start+(uintptr_t)index*0x100u;
    if(*(volatile uint16_t *)(moby+0xAAu)!=oclass ||
       *(volatile uint8_t *)(moby+0x20u)>=0x80u) return 0;
    return moby;
}

/* Re-resolve every pointer from the current authored Moby span. Team is the
 * blue/red reference slot in MP Config, not BaseLight+1C (its initializer is
 * stripped on Vita, so both authored fields are zero). Require reciprocal
 * links and distinct objects before publishing either team's value. */
static int arena_siege_sample(ArenaSiegeSample out[2]) {
    uintptr_t start,end,moby,config=0,pvar,main_context;
    unsigned int team;
    arena_siege_source_stage=1;
    arena_siege_source_detail=0;
    if(!rc3_base || !rc3_data_base || arena_match_phase!=ARENA_PHASE_RUNNING ||
       arena_target_level!=44 ||
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=44 ||
       *(volatile int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)!=1 ||
       !*(volatile uintptr_t *)(rc3_base+0x00A0F470u)) return 0;
    main_context=*(volatile uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET);
    arena_siege_source_stage=2;
    if(!arena_siege_pointer(main_context,0xCCu) ||
       !*(volatile uint8_t *)(main_context+0xC8u)) return 0;
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    arena_siege_source_stage=3;
    if(!arena_siege_pointer(start,0x100u) || end<=start ||
       end-start>0x00400000u || ((end-start)&0xFFu)) return 0;
    arena_siege_source_stage=4;
    for(moby=start;moby<end;moby+=0x100u) {
        if(*(volatile uint16_t *)(moby+0xAAu)!=0x106Au ||
           *(volatile uint8_t *)(moby+0x20u)>=0x80u) continue;
        if(config) return 0;
        config=moby;
    }
    if(!config) return 0;
    pvar=*(volatile uintptr_t *)(config+0x68u);
    arena_siege_source_stage=5;
    if(!arena_siege_pointer(pvar,0x80u)) return 0;
    for(team=0;team<2;++team) {
        uint32_t light_index=*(volatile uint32_t *)(pvar+0x40u+4u*team);
        uintptr_t light=arena_siege_index(start,end,light_index,0x0CBEu);
        uintptr_t lp,bp,computer,descriptor;
        uint32_t authored;
        int maximum;
        float current;
        arena_siege_source_stage=10+team*10;
        arena_siege_source_detail=light_index;
        if(!light) return 0;
        lp=*(volatile uintptr_t *)(light+0x68u);
        arena_siege_source_stage=11+team*10;
        if(!arena_siege_pointer(lp,0xB8u)) return 0;
        computer=arena_siege_index(start,end,*(volatile uint32_t *)(lp+0xB4u),0x1C57u);
        arena_siege_source_stage=12+team*10;
        arena_siege_source_detail=*(volatile uint32_t *)(lp+0xB4u);
        if(!computer) return 0;
        bp=*(volatile uintptr_t *)(computer+0x68u);
        arena_siege_source_stage=13+team*10;
        arena_siege_source_detail=bp;
        if(!arena_siege_pointer(bp,0x90u)) return 0;
        arena_siege_source_stage=14+team*10;
        arena_siege_source_detail=*(volatile uint32_t *)(bp+0x8Cu);
        if(*(volatile uint32_t *)(bp+0x8Cu)!=light_index) return 0;
        arena_siege_source_stage=15+team*10;
        arena_siege_source_detail=*(volatile uint16_t *)(computer+0x34u);
        if(!(*(volatile uint16_t *)(computer+0x34u)&0x20u)) return 0;
        arena_siege_source_stage=16+team*10;
        arena_siege_source_detail=*(volatile uintptr_t *)bp;
        if(*(volatile uintptr_t *)bp!=bp+0x30u) return 0;
        /* The exact hardware v124 bundle converted this mixed halfword word
         * as a u32: 00 00 64 00. Accept that documented form and the correct
         * little-endian form. Never repair native data from a HUD service. */
        authored=*(volatile uint32_t *)(bp+0x34u);
        arena_siege_source_stage=17+team*10;
        arena_siege_source_detail=authored;
        if(authored==0x00640000u) maximum=100;
        else if((authored&0xFFFF0000u)==0) maximum=(int16_t)authored;
        else return 0;
        current=*(volatile float *)(bp+0x30u);
        arena_siege_source_stage=18+team*10;
        arena_siege_source_detail=*(volatile uint32_t *)(bp+0x30u);
        if(maximum<=0 || !(current>=0.0f) || !(current<=(float)maximum)) return 0;
        out[team].computer=computer;
        out[team].light=light;
        out[team].current=current;
        out[team].maximum=(float)maximum;
        descriptor=*(volatile uintptr_t *)(computer+0x24u);
        out[team].native_gadget_eligible=
            arena_siege_pointer(descriptor,0x48u) &&
            *(volatile uint8_t *)(descriptor+0x46u)==5 &&
            (*(volatile uint16_t *)(computer+0x34u)&0x1000u) &&
            *(volatile uintptr_t *)(computer+0x98u)!=0;
    }
    arena_siege_node_count=0;
    arena_siege_source_stage=31;
    for(team=0;team<8;++team) {
        uint32_t index=*(volatile uint32_t *)(pvar+0x60u+team*4u);
        uintptr_t node,np,crank,cp;
        if(index==0xFFFFFFFFu) continue;
        node=arena_siege_index(start,end,index,0x1A47u);
        if(!node) return 0;
        np=*(volatile uintptr_t *)(node+0x68u);
        if(!arena_siege_pointer(np,0x40u)) return 0;
        crank=arena_siege_index(start,end,*(volatile uint32_t *)(np+0x3Cu),0x1A27u);
        if(!crank) return 0;
        cp=*(volatile uintptr_t *)(crank+0x68u);
        if(!arena_siege_pointer(cp,4u)) return 0;
        /* PS3 6F8F64 compares capture to exact0.5 for neutral; authored
         * level44 six cranks all start0.5. Never guess later ownership. */
        if(!(*(volatile float *)cp>=0.0f && *(volatile float *)cp<=1.0f)) return 0;
        ++arena_siege_node_count;
    }
    if(arena_siege_node_count!=6) return 0;
    arena_siege_source_stage=30;
    if(out[0].computer==out[1].computer || out[0].light==out[1].light) return 0;
    arena_siege_source_stage=0;
    return 1;
}

/* Native constructor81613E12 matches PS3 2D2AB0. The same exact vector
 * assets, glyphs, colors, anchoring and graph are retained in hudw3d. */
static void arena_siege_hud_destroy(void) {
    typedef void (*CleanupFn)(uintptr_t);
    uintptr_t context=hud_context_zero();
    volatile int *selected=(volatile int *)(rc3_base+0x009A20DCu);
    int saved=*selected;
    if(context && context==arena_siege_context && arena_siege_root &&
       arena_pause_slot(context,ARENA_SIEGE_SLOT)==arena_siege_root &&
       saved>=0 && saved<8) {
        *selected=0;
        ((CleanupFn)((rc3_base+0x00614B86u)|1u))((uintptr_t)arena_siege_descriptor);
        *selected=saved;
    }
    arena_siege_context=arena_siege_root=0;
    arena_siege_descriptor[0]=0;
}

static void arena_siege_hud_release(void) {
    arena_siege_hud_destroy();
    arena_siege_logged=0;
    arena_siege_failure_log=0;
    arena_siege_failed=0;
    arena_siege_node_count=0;
}

/* Caller owns context0. Audit found only native widget calls in this builder;
 * stripped PS3 coordinator lookups are absent from its Vita port. */
static int arena_siege_hud_build(uintptr_t context) {
    typedef void (*CreateFn)(uintptr_t);
    unsigned int id;
    if(lobby_ui_active || lobby_native_built ||
       arena_pause_slot(context,ARENA_SIEGE_SLOT)) return 0;
    for(id=0;id<=0x22u;++id)
        if(arena_pause_lookup(context,ARENA_SIEGE_ROOT+(int)id)) return 0;
    arena_siege_descriptor[0]=0;
    ((CreateFn)((rc3_base+0x00613E12u)|1u))((uintptr_t)arena_siege_descriptor);
    arena_siege_context=context;
    arena_siege_root=arena_pause_slot(context,ARENA_SIEGE_SLOT);
    if(!arena_siege_root || arena_siege_root!=
       arena_pause_lookup(context,ARENA_SIEGE_ROOT)) {
        arena_siege_failed=1;
        append_log("Siege HUD: retail constructor attachment failed.\n");
        return 0;
    }
    return 1;
}

static void arena_siege_hud_service(void) {
    typedef void (*FeedFn)(int,const float *,const float *);
    typedef void (*UpdateFn)(uintptr_t);
    NativeUiSetScaleFn extent=(NativeUiSetScaleFn)((rc3_base+0x0020C0C8u)|1u);
    NativeUiSetPositionFn position=(NativeUiSetPositionFn)((rc3_base+NATIVE_UI_SET_POSITION_OFFSET)|1u);
    NativeUiTripleFn flag=(NativeUiTripleFn)((rc3_base+NATIVE_UI_SET_VISIBLE_OFFSET)|1u);
    ArenaSiegeSample sample[2];
    uintptr_t context;
    volatile int *selected;
    int saved,team;
    float ratios[2],flash[2]={0.0f,0.0f};
    if(!arena_siege_sample(sample)) {
        arena_siege_hud_destroy();
        if(arena_match_phase==ARENA_PHASE_RUNNING && arena_target_level==44 &&
           arena_siege_failure_log++==120u) {
            char line[160];
            snprintf(line,sizeof(line),"Siege HUD: source guard stage=%u detail=%08X; no health writes or fabricated meter.\n",
                arena_siege_source_stage,(unsigned int)arena_siege_source_detail);
            append_log(line);
        }
        return;
    }
    context=hud_context_zero();
    if(!context) { arena_siege_context=arena_siege_root=0; return; }
    if(arena_siege_root && (context!=arena_siege_context ||
       arena_pause_slot(context,ARENA_SIEGE_SLOT)!=arena_siege_root))
        arena_siege_context=arena_siege_root=0;
    if(arena_siege_failed) return;
    selected=(volatile int *)(rc3_base+0x009A20DCu);
    saved=*selected;
    if(saved<0 || saved>=8) return;
    *selected=0;
    if(!arena_siege_root && !arena_siege_hud_build(context)) {
        *selected=saved;
        return;
    }
    for(team=0;team<2;++team) ratios[team]=sample[team].current/sample[team].maximum;
    ((FeedFn)((rc3_base+0x00613BD8u)|1u))(10,ratios,flash);
    ((UpdateFn)((rc3_base+0x00614882u)|1u))((uintptr_t)arena_siege_descriptor);
    /* The Vita update keeps retail placement but lost the mode/owner feed.
     * PS3 2D3D34 selects this group for Siege, with <=2 local views. */
    flag(0x70001,1,1);
    flag(0x70012,1,0);
    flag(0x7001A,1,0);
    /* PS3 2D4154/41B8: vertical native extent, blue then red. Preserve
     * native bottom anchoring, two frame layers, background and team tints. */
    extent(0x70004,0.016f,0.184f*ratios[0]);
    extent(0x70005,0.016f,0.184f*ratios[1]);
    /* PS3 2D3ED0..3FE0 counts captured nodes, ordering local-team cards
     * first and enemy cards last. Middle cards retain the neutral tint. */
    {
    unsigned int counts[2]={0,0},i,local=local_team_index&1u;
    NativeUiSetColorFn color=(NativeUiSetColorFn)((rc3_base+0x0020BC50u)|1u);
    for(i=0;i<arena_siege_node_count;++i) {
        int owner=arena_node_team(i);
        if(owner==0 || owner==1) ++counts[owner];
    }
    for(team=0;team<7;++team) {
        flag(0x7000B+team,1,(unsigned int)team<arena_siege_node_count);
        if((unsigned int)team<arena_siege_node_count) {
            uint32_t tint=0x331465B7u;
            if((unsigned int)team<counts[local]) tint=local?0x400000FFu:0x40FF0000u;
            else if(arena_siege_node_count-(unsigned int)team<=counts[local^1u])
                tint=local?0x40FF0000u:0x400000FFu;
            position(0x7000B+team,0.887f,0.096f+0.047f*(float)team);
            extent(0x7000B+team,0.020f,0.0376f);
            color(0x7000B+team,tint);
        }
    }
    }
    *selected=saved;
    if(!arena_siege_logged) {
        char line[240];
        snprintf(line,sizeof(line),"Siege HUD: RETAIL panel blue=%u/%u base=%08X red=%u/%u base=%08X gadget_eligible=%u/%u nodes=%u; read-only.\n",
            (unsigned int)sample[0].current,(unsigned int)sample[0].maximum,
            (unsigned int)sample[0].computer,(unsigned int)sample[1].current,
            (unsigned int)sample[1].maximum,(unsigned int)sample[1].computer,
            sample[0].native_gadget_eligible,sample[1].native_gadget_eligible,arena_siege_node_count);
        append_log(line);
        arena_siege_logged=1;
    }
}
