/* Original retained MP health panel: Vita81214BAC == PS3 2D49D8.
 * The native update81214FB6 is a stub; restore only its value projection.
 * Widget graph, atlas52/53, digit glyphs and geometry are retail code. */
#define ARENA_HEALTH_SLOT 7u
#define ARENA_HEALTH_ROOT 0x00090000
static uintptr_t arena_health_hud_context;
static uintptr_t arena_health_hud_root;
static uint32_t arena_health_hud_descriptor[6];
static int arena_health_hud_last_current=-1;
static int arena_health_hud_last_maximum=-1;
static int arena_health_hud_failed;
static unsigned int arena_health_hud_reports;

static void arena_health_hud_release(void) {
    typedef void (*CleanupFn)(uintptr_t);
    uintptr_t context=hud_context_zero();
    volatile int *selected=(volatile int *)(rc3_base+0x009A20DCu);
    int saved=*selected;
    if(context && context==arena_health_hud_context && arena_health_hud_root &&
       arena_pause_slot(context,ARENA_HEALTH_SLOT)==arena_health_hud_root &&
       saved>=0 && saved<8) {
        *selected=0;
        ((CleanupFn)((rc3_base+0x00214FB8u)|1u))((uintptr_t)arena_health_hud_descriptor);
        *selected=saved;
    }
    arena_health_hud_context=arena_health_hud_root=0;
    arena_health_hud_descriptor[0]=0;
    arena_health_hud_last_current=arena_health_hud_last_maximum=-1;
    arena_health_hud_failed=0;
    arena_health_hud_reports=0;
}

/* Caller owns selected context0. Native builder only writes descriptor state,
 * its per-view enabled byte, and its own page9/slot7. No MP owner is accessed. */
static int arena_health_hud_build(uintptr_t context) {
    typedef void (*CreateFn)(uintptr_t);
    int widget;
    if(arena_pause_slot(context,ARENA_HEALTH_SLOT)) return 0;
    for(widget=0;widget<=6;++widget)
        if(arena_pause_lookup(context,ARENA_HEALTH_ROOT+widget)) return 0;
    arena_health_hud_descriptor[0]=0;
    ((CreateFn)((rc3_base+0x00214BACu)|1u))((uintptr_t)arena_health_hud_descriptor);
    arena_health_hud_context=context;
    arena_health_hud_root=arena_pause_slot(context,ARENA_HEALTH_SLOT);
    if(!arena_health_hud_root || arena_health_hud_root!=
       arena_pause_lookup(context,ARENA_HEALTH_ROOT)) {
        arena_health_hud_failed=1;
        append_log("Arena health HUD: retail constructor attachment failed.\n");
        return 0;
    }
    arena_health_hud_last_current=arena_health_hud_last_maximum=-1;
    return 1;
}

static void arena_health_hud_frame(void) {
    NativeUiSetIntFn glyph=(NativeUiSetIntFn)((rc3_base+0x0020BD04u)|1u);
    NativeUiSetPositionFn position=(NativeUiSetPositionFn)((rc3_base+0x0020B03Au)|1u);
    NativeUiSetScaleFn extent=(NativeUiSetScaleFn)((rc3_base+0x0020C0C8u)|1u);
    NativeUiTripleFn flag=(NativeUiTripleFn)((rc3_base+0x0020B620u)|1u);
    volatile int *selected=(volatile int *)(rc3_base+0x009A20DCu);
    uintptr_t main_context,context;
    int current,maximum,shown,percent,saved;
    float ratio;
    if(arena_match_phase!=ARENA_PHASE_RUNNING || arena_target_level<40 ||
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=arena_target_level ||
       *(volatile int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)!=1 ||
       !*(volatile uintptr_t *)(rc3_base+0x00A0F470u)) {
        if(arena_health_hud_context || arena_health_hud_failed) arena_health_hud_release();
        return;
    }
    main_context=*(volatile uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET);
    context=hud_context_zero();
    if(!main_context || !*(volatile uint8_t *)(main_context+0xC8u) || !context ||
       *(volatile int *)(rc3_base+0x00FC3C18u)!=1 || !arena_pause_slot(context,6)) {
        if(arena_health_hud_context) arena_health_hud_release();
        return;
    }
    current=*(volatile int *)(rc3_base+0x00A0F700u);
    maximum=*(volatile int *)(rc3_base+0x00816510u);
    if(maximum<=0) {
        if(arena_health_hud_context) arena_health_hud_release();
        return;
    }
    if(arena_health_hud_context && (arena_health_hud_context!=context ||
       arena_pause_slot(context,ARENA_HEALTH_SLOT)!=arena_health_hud_root))
        arena_health_hud_release();
    if(arena_health_hud_failed) return;
    saved=*selected;
    if(saved<0 || saved>=8) return;
    *selected=0;
    if(!arena_health_hud_root && !arena_health_hud_build(context)) {
        *selected=saved;
        return;
    }
    if(current!=arena_health_hud_last_current || maximum!=arena_health_hud_last_maximum) {
        shown=current<0?0:(current>maximum?maximum:current);
        ratio=(float)shown/(float)maximum;
        percent=(int)(((int64_t)shown*100)/maximum);
        /* PS3 2D4750: three native digit glyphs; two-digit layout shifts .01
         * left and hides the hundreds. Retain constructor digit tint/size. */
        glyph(0x90003,0xED1C+percent%10);
        glyph(0x90004,0xED1C+(percent/10)%10);
        glyph(0x90005,0xED1C+percent/100);
        position(0x90003,percent>=100?0.52799f:0.51799f,0.068f);
        position(0x90004,percent>=100?0.48049f:0.47049f,0.068f);
        flag(0x90005,1,percent>=100);
        flag(0x90003,1,1);
        flag(0x90004,1,1);
        flag(0x90000,1,1);
        /* PS3 2D5190; this is native width/height, not transform scale. */
        extent(0x90006,0.28f*ratio,0.048f);
        arena_health_hud_last_current=current;
        arena_health_hud_last_maximum=maximum;
        if(arena_health_hud_reports++<12u) {
            char line[144];
            snprintf(line,sizeof(line),"Arena health HUD: RETAIL panel current=%d max=%d percent=%d root=%08X.\n",
                current,maximum,percent,(unsigned int)arena_health_hud_root);
            append_log(line);
        }
    }
    *selected=saved;
}
