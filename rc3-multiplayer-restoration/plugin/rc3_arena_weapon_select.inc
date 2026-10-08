/* Original retained quickselect mesh composition with a bounded MP producer.
 * PS3 3382B0: normal-page slots are [1,5,4,7,2,6,3,9]; N60 is slot0.
 * Wrench is outside this wheel. N60 and Flux use their proved native paths.
 * No campaign radial update/prefetch, ownership grants or ammo writes. */
/* Definitions live in traversal.inc, later in this translation unit. */
static int arena_traversal_equipment_available(void);
static int arena_traversal_equipment_queue(void);
static void arena_traversal_equipment_cancel(void);
static unsigned int arena_weapon_select_page_ticks;
static volatile int arena_weapon_select_open;
static volatile int arena_weapon_select_quarantine;
static uint32_t arena_weapon_select_previous;
static int arena_weapon_select_choice;
static uintptr_t arena_weapon_select_atlas;
static uintptr_t arena_weapon_select_context;
static uintptr_t arena_weapon_select_root;
static unsigned int arena_weapon_select_detail_gadget,arena_weapon_select_detail_ammo;
static unsigned int arena_weapon_select_detail_logs;
static char arena_weapon_select_ammo_text[16];

#define ARENA_WEAPON_GROUP 0x000D0000
#define ARENA_WEAPON_ROOT  0x000D020B
#define ARENA_WEAPON_POINTER 0x000D0228
#define ARENA_WEAPON_ICON  0x000D0210
#define ARENA_WEAPON_NAME  0x000D0218
#define ARENA_WEAPON_AMMO  0x000D0219
#define ARENA_WEAPON_IMAGE 0x000D0240

static int arena_weapon_select_blocks_input(void) {
    return arena_weapon_select_open || arena_weapon_select_quarantine;
}

/* A failed/unknown proximity read withholds the chooser. Match the existing
 * teleporter interaction volume exactly, including its vertical interval. */
static int arena_weapon_select_near_teleporter(uintptr_t hero) {
    uintptr_t start=*(volatile uintptr_t *)(rc3_base+0x00B8F2A0u);
    uintptr_t end=*(volatile uintptr_t *)(rc3_base+0x00B8F2A4u),moby;
    float x,y,z;
    if(!hero || start<0x80000000u || end<=start || end-start>0x01000000u)
        return 1;
    x=*(volatile float *)(hero+0x10u);
    y=*(volatile float *)(hero+0x14u);
    z=*(volatile float *)(hero+0x18u);
    for(moby=start;moby+0x100u<=end;moby+=0x100u) {
        float dx,dy,dz;
        if(*(volatile int16_t *)(moby+0xAAu)!=0x10C3) continue;
        dx=x-*(volatile float *)(moby+0x10u);
        dy=y-*(volatile float *)(moby+0x14u);
        dz=z-*(volatile float *)(moby+0x18u);
        if(dx*dx+dy*dy<=36.0f && dz>=-3.0f && dz<=6.0f) return 1;
    }
    return 0;
}

static void arena_weapon_select_destroy(void) {
    typedef int (*DestroyFn)(uintptr_t,int);
    uintptr_t context=hud_context_zero();
    if(context && context==arena_weapon_select_context &&
       arena_weapon_select_root &&
       arena_pause_slot(context,0x10)==arena_weapon_select_root)
        ((DestroyFn)((rc3_base+0x00085B02u)|1u))(context,0x10);
    arena_weapon_select_context=arena_weapon_select_root=0;
}

static void arena_weapon_select_release(void) {
    arena_weapon_select_destroy();
    arena_traversal_equipment_cancel();
    arena_weapon_select_page_ticks=0;
    arena_weapon_select_open=arena_weapon_select_quarantine=0;
    arena_weapon_select_previous=0;
    arena_weapon_select_choice=-1;
    arena_weapon_select_atlas=0;
    arena_weapon_select_detail_gadget=arena_weapon_select_detail_ammo=0;
    arena_weapon_select_detail_logs=0;
    arena_weapon_select_ammo_text[0]=0;
}

static void arena_weapon_select_close(void) {
    arena_weapon_select_destroy();
    arena_weapon_select_open=0;
    arena_weapon_select_quarantine=1;
    append_log("Arena weapon chooser: closed; input resumes after release.\n");
}

/* CFCE is a read-only key lookup in the loaded hudw3d mesh dictionary. */
static uintptr_t arena_weapon_select_resources(void) {
    typedef uintptr_t (*LookupFn)(uintptr_t,int);
    static const int keys[6]={0x29,0x28,0x25,0x26,0x27,0x2a};
    uintptr_t owner=*(volatile uintptr_t *)(rc3_base+0x0082B254u),atlas;
    int i,count;
    if(owner<0x80000000u || owner>0xF0000000u) return 0;
    atlas=owner+0x7100u;
    count=*(volatile int *)(atlas+0x18u);
    if(count!=146) return 0;
    for(i=0;i<6;++i)
        if(!((LookupFn)((rc3_base+0x0023CFCEu)|1u))(atlas,keys[i])) return 0;
    return atlas;
}

/* PS3 C582CC: held right shoulder selects the equipment page. Releasing
 * only the modifier decrements its native trunc(scale*5.5) grace while the
 * wheel remains held; releasing Triangle commits the current page. */
static int arena_weapon_select_page(uint32_t buttons,int opening) {
    unsigned int previous=arena_weapon_select_page_ticks;
    if(opening)arena_weapon_select_page_ticks=0;
    if(buttons&SCE_CTRL_RTRIGGER) {
        if(!arena_weapon_select_page_ticks) {
            float ticks=*(volatile float *)(rc3_base+0x008155B4u)*5.5f;
            if(__builtin_isfinite(ticks) && ticks>=1.0f && ticks<=255.0f)
                arena_weapon_select_page_ticks=(unsigned int)ticks;
        }
    } else if(!opening && (buttons&SCE_CTRL_TRIANGLE) && arena_weapon_select_page_ticks)
        --arena_weapon_select_page_ticks;
    return !!previous!=!!arena_weapon_select_page_ticks;
}
static unsigned int arena_weapon_select_gadget(int direction) {
    if(arena_weapon_select_page_ticks)return direction==0?11u:0u;
    return direction==0?47u:(direction==6?111u:0u);
}
static int arena_weapon_select_available(unsigned int gadget) {
    if(gadget==11u)return arena_traversal_equipment_available();
    return gadget && arena_weapon_owned(gadget) && arena_weapon_available(gadget);
}

static void arena_weapon_select_details(void) {
    typedef void (*SetTextFn)(int,const char *);
    SetTextFn text=(SetTextFn)((rc3_base+0x0020BAC0u)|1u);
    NativeUiLocalizeFn localize=(NativeUiLocalizeFn)((rc3_base+NATIVE_UI_LOCALIZE_OFFSET)|1u);
    NativeUiTripleFn flag=(NativeUiTripleFn)((rc3_base+NATIVE_UI_SET_VISIBLE_OFFSET)|1u);
    NativeUiSetColorFn color=(NativeUiSetColorFn)((rc3_base+NATIVE_UI_SET_COLOR_OFFSET)|1u);
    unsigned int gadget=arena_weapon_select_gadget(arena_weapon_select_choice),ammo=0;
    int valid=arena_weapon_select_available(gadget);
    const char *name=0;
    if(valid) {
        uintptr_t definition=rc3_base+0x00809500u+gadget*0xF0u;
        /* Original81154C26 uses definition+44 for the selected name;
         * 81154A1E prints only the current ammo count, red when empty. */
        name=localize(*(volatile int16_t *)(definition+0x44u));
        if(!name || !*name) {
            valid=0;
            if(arena_weapon_select_detail_logs++<3u)
                append_log("Arena wheel: selected weapon localization unavailable; details withheld.\n");
        } else if(gadget!=11u)ammo=*(volatile uint32_t *)(rc3_base+0x00A0F900u+gadget*4u);
    }
    if(valid) {
        if(gadget!=arena_weapon_select_detail_gadget)
            text(ARENA_WEAPON_NAME,name);
        if(gadget!=11u && (gadget!=arena_weapon_select_detail_gadget || ammo!=arena_weapon_select_detail_ammo)) {
            snprintf(arena_weapon_select_ammo_text,sizeof(arena_weapon_select_ammo_text),"%u",ammo);
            text(ARENA_WEAPON_AMMO,arena_weapon_select_ammo_text);
            color(ARENA_WEAPON_AMMO,ammo?0x8066CCFFu:0x804040FFu);
        }
        arena_weapon_select_detail_gadget=gadget;
        arena_weapon_select_detail_ammo=ammo;
    } else arena_weapon_select_detail_gadget=0;
    flag(ARENA_WEAPON_NAME,1,valid);
    flag(ARENA_WEAPON_AMMO,1,valid && gadget!=11u);
}

static int arena_weapon_select_build(void) {
    /* 81241F30 draws these five half-mesh layers, then mirrors each in X.
     * The eight QSelBI objects exist but are NOT drawn by that native pass. */
    static const int resources[5]={0x29,0x28,0x25,0x26,0x27};
    NativeUiCreateContainerFn container=(NativeUiCreateContainerFn)((rc3_base+NATIVE_UI_CREATE_CONTAINER_OFFSET)|1u);
    NativeUiCreateImageFn image=(NativeUiCreateImageFn)((rc3_base+NATIVE_UI_CREATE_IMAGE_OFFSET)|1u);
    NativeUiCreateRectFn rect=(NativeUiCreateRectFn)((rc3_base+NATIVE_UI_CREATE_RECT_OFFSET)|1u);
    NativeUiCreateTextFn text=(NativeUiCreateTextFn)((rc3_base+NATIVE_UI_CREATE_TEXT_OFFSET)|1u);
    NativeUiPairFn child=(NativeUiPairFn)((rc3_base+NATIVE_UI_ADD_CHILD_OFFSET)|1u);
    NativeUiPairFn attach=(NativeUiPairFn)((rc3_base+NATIVE_UI_ATTACH_GROUP_OFFSET)|1u);
    NativeUiSetIntFn material=(NativeUiSetIntFn)((rc3_base+NATIVE_UI_SET_MATERIAL_OFFSET)|1u);
    NativeUiTripleFn flag=(NativeUiTripleFn)((rc3_base+0x0020B620u)|1u);
    NativeUiTripleFn anchor=(NativeUiTripleFn)((rc3_base+0x0020B788u)|1u);
    NativeUiPairFn fit_enabled=(NativeUiPairFn)((rc3_base+NATIVE_UI_SET_ANCHOR_OFFSET)|1u);
    NativeUiSetScaleFn fit=(NativeUiSetScaleFn)((rc3_base+NATIVE_UI_SET_SCALE_OFFSET)|1u);
    uintptr_t context=hud_context_zero(),atlas=arena_weapon_select_resources();
    volatile int *selected=(volatile int *)(rc3_base+0x009A20DCu);
    const float mesh_scale_x=1.184f,mesh_scale_y=1.13f,slot_radius=78.0f;
    unsigned int mapped,glyph,top=arena_weapon_select_page_ticks?11u:47u;
    int saved,i,side,ok=1,n60=arena_weapon_select_available(top);
    int flux=!arena_weapon_select_page_ticks && arena_weapon_owned(111u) &&
        arena_flux_loadout && arena_weapon_available(111u);
    /* Same immutable gadget->definition->glyph read as 81153B80..B96. */
    mapped=*(volatile uint8_t *)(rc3_base+0x00816468u+top);
    if(mapped!=top) return 0;
    glyph=*(volatile uint16_t *)(rc3_base+0x00809500u+mapped*0xF0u+0x38u);
    if(glyph<0xE000u || (!n60 && !flux && !arena_traversal_equipment_available()) || !atlas || !context ||
       lobby_ui_active || lobby_native_built || arena_pause_blocks_input() ||
       arena_pause_slot(context,0x10) || arena_pause_slot(context,0x11) ||
       arena_pause_lookup(context,ARENA_WEAPON_GROUP) ||
       arena_pause_lookup(context,ARENA_WEAPON_ROOT)) return 0;
    saved=*selected;
    if(saved<0 || saved>=4) return 0;
    *selected=0;
    container(ARENA_WEAPON_GROUP);
    container(ARENA_WEAPON_ROOT);
    child(ARENA_WEAPON_GROUP,ARENA_WEAPON_ROOT);
    for(side=0;side<2;++side) for(i=0;i<5;++i) {
        int id=ARENA_WEAPON_IMAGE+side*5+i;
        /* Legacy center125,208 in the 512x416 UI, with the widescreen
         * mesh scale applied by 8120A764..788 in the native wheel pass. */
        ok &= image(id,resources[i],i?0x462299DEu:0x41083471u,
                    125.0f/512.0f,208.0f/416.0f,
                    side?-mesh_scale_x:mesh_scale_x,mesh_scale_y,0.0f);
        flag(id,0x100,1);
        child(ARENA_WEAPON_ROOT,id);
    }
    ok &= image(ARENA_WEAPON_POINTER,0x2a,0x706EC8FFu,
                125.0f/512.0f,208.0f/416.0f,mesh_scale_x,mesh_scale_y,0.0f);
    flag(ARENA_WEAPON_POINTER,0x100,1);
    flag(ARENA_WEAPON_POINTER,1,0);
    child(ARENA_WEAPON_ROOT,ARENA_WEAPON_POINTER);
    /* Modern rectangles are center-anchored. Match the mesh octagon centers
     * and its stretch, not the old glyph pass's unscaled80.75-pixel ring. */
    if(n60) {
        rect(ARENA_WEAPON_ICON,0x706EC8FFu,0,125.0f/512.0f,
             (208.0f-slot_radius*mesh_scale_y)/416.0f,
             32.0f/512.0f,32.0f/416.0f);
        material(ARENA_WEAPON_ICON,(int)glyph);
        child(ARENA_WEAPON_ROOT,ARENA_WEAPON_ICON);
    }
    /* Original normal-page slot6 is Flux, at the left octagon. */
    if(flux) {
        mapped=*(volatile uint8_t *)(rc3_base+0x00816468u+111u);
        glyph=*(volatile uint16_t *)(rc3_base+0x00809500u+mapped*0xF0u+0x38u);
        if(mapped==111u && glyph>=0xE000u) {
            rect(ARENA_WEAPON_ICON+1,0x706EC8FFu,0,
                 (125.0f-slot_radius*mesh_scale_x)/512.0f,208.0f/416.0f,
                 32.0f/512.0f,32.0f/416.0f);
            material(ARENA_WEAPON_ICON+1,(int)glyph);
            child(ARENA_WEAPON_ROOT,ARENA_WEAPON_ICON+1);
        }
    }
    for(i=0;i<2;++i) {
        int id=i?ARENA_WEAPON_AMMO:ARENA_WEAPON_NAME;
        text(id,"",0x8066CCFFu,125.0f/512.0f,(i?233.0f:196.0f)/416.0f,1.0f,1.0f);
        flag(id,0x40,1);
        anchor(id,3,3);
        fit_enabled(id,1);
        fit(id,0.20f,0.0f);
        flag(id,1,0);
        child(ARENA_WEAPON_ROOT,id);
    }
    arena_weapon_select_detail_gadget=arena_weapon_select_detail_ammo=0;
    attach(0x10,ARENA_WEAPON_GROUP);
    arena_weapon_select_context=context;
    arena_weapon_select_root=arena_pause_slot(context,0x10);
    arena_weapon_select_atlas=atlas;
    *selected=saved;
    if(!ok || !arena_weapon_select_root) { arena_weapon_select_destroy();return 0; }
    return 1;
}

/* Native slot convention: up0, upper-right1, right2, lower-right3,
 * down4, lower-left5, left6, upper-left7. No atan/libm dependency. */
static int arena_weapon_select_direction(const SceCtrlData *pad) {
    int x=(int)pad->lx-128,y=(int)pad->ly-128,ax,ay;
    if(pad->buttons&SCE_CTRL_LEFT) x=-127;
    if(pad->buttons&SCE_CTRL_RIGHT) x=127;
    if(pad->buttons&SCE_CTRL_UP) y=-127;
    if(pad->buttons&SCE_CTRL_DOWN) y=127;
    ax=x<0?-x:x;ay=y<0?-y:y;
    if(ax<40 && ay<40) return -1;
    if(ay*1000<ax*414) return x<0?6:2;
    if(ax*1000<ay*414) return y<0?0:4;
    return y<0?(x<0?7:1):(x<0?5:3);
}

static void arena_weapon_select_frame(void) {
    typedef int (*SetFrameFn)(int,float);
    SceCtrlData pad;
    uint32_t pressed;
    uintptr_t hero,main_context,context;
    int valid,direction;
    memset(&pad,0,sizeof(pad));
    if(sceCtrlPeekBufferPositive(0,&pad,1)<=0) return;
    pressed=pad.buttons&~arena_weapon_select_previous;
    arena_weapon_select_previous=pad.buttons;
    hero=*(volatile uintptr_t *)(rc3_base+0x00A0F470u);
    main_context=*(volatile uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET);
    valid=arena_match_phase==ARENA_PHASE_RUNNING && arena_target_level>=40 &&
        *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)==arena_target_level &&
        *(volatile int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)==1 && hero &&
        main_context && *(volatile uint8_t *)(main_context+0xC8u) &&
        arena_respawn_phase==ARENA_RESPAWN_ALIVE &&
        *(volatile int *)(rc3_base+0x00A0F474u)!=121 && !arena_teleport_pending;
    direction=arena_weapon_select_direction(&pad);
    if(!valid || arena_vehicle_active() || arena_turret_active() ||
       *(volatile uintptr_t *)(rc3_base+0x009D4BD0u)!=rc3_base+0x009D6710u ||
       *(volatile uintptr_t *)(rc3_base+0x009D6780u)!=rc3_base+0x009DE900u ||
       arena_pause_blocks_input() || arena_minimap_blocks_input()) {
        if(!valid)arena_traversal_equipment_cancel();
        if(arena_weapon_select_open) arena_weapon_select_close();
        if(!pad.buttons && direction<0) arena_weapon_select_quarantine=0;
        return;
    }
    if(arena_pause_pad_uid<0) return;
    if(arena_weapon_select_quarantine) {
        if(!pad.buttons && direction<0) arena_weapon_select_quarantine=0;
        return;
    }
    if(pad.buttons&SCE_CTRL_START) {
        if(arena_weapon_select_open) arena_weapon_select_close();
        return;
    }
    if(!arena_weapon_select_open) {
        if((pressed&SCE_CTRL_TRIANGLE) && !arena_weapon_select_near_teleporter(hero) &&
           !arena_vehicle_near_interaction(hero) && !arena_turret_near_interaction(hero)) {
            arena_weapon_select_choice=-1;
            arena_weapon_select_page(pad.buttons,1);
            if(arena_weapon_select_build()) {
                arena_weapon_select_open=1;
                append_log("Arena quickselect: hold Triangle, aim, release; hold R for original equipment page.\n");
            }
        }
        return;
    }
    context=hud_context_zero();
    if(!context || context!=arena_weapon_select_context ||
       arena_pause_slot(context,0x10)!=arena_weapon_select_root ||
       arena_weapon_select_resources()!=arena_weapon_select_atlas ||
       (!(arena_weapon_owned(47u) && arena_weapon_available(47u)) &&
        !(arena_weapon_owned(111u) && arena_weapon_available(111u)) &&
        !arena_traversal_equipment_available())) {
        arena_weapon_select_close();return;
    }
    if(pressed&SCE_CTRL_CIRCLE) { arena_weapon_select_close();return; }
    if(arena_weapon_select_page(pad.buttons,0)) {
        int previous_choice=arena_weapon_select_choice;
        arena_weapon_select_destroy();
        if(!arena_weapon_select_build()) { arena_weapon_select_close();return; }
        /* Rebuild only our graph; force the retained pointer/name refresh. */
        arena_weapon_select_choice=-1;
        if(direction<0)direction=previous_choice;
        if(!(pad.buttons&SCE_CTRL_TRIANGLE))arena_weapon_select_choice=previous_choice;
    }
    if(!(pad.buttons&SCE_CTRL_TRIANGLE)) {
        unsigned int gadget=arena_weapon_select_gadget(arena_weapon_select_choice);
        if(arena_weapon_select_available(gadget)) {
            if(gadget==11u)arena_traversal_equipment_queue();
            else {
                arena_traversal_equipment_cancel();
                if(arena_weapon_select(gadget))arena_wrench_selected=0;
            }
        }
        arena_weapon_select_close();return;
    }
    if(direction>=0 && direction!=arena_weapon_select_choice) {
        volatile int *selected=(volatile int *)(rc3_base+0x009A20DCu);
        int saved=*selected;
        if(saved<0 || saved>=4) { arena_weapon_select_close();return; }
        *selected=0;
        arena_weapon_select_choice=direction;
        /* Float is the mesh's eight-frame animation index, not an angle. */
        ((SetFrameFn)((rc3_base+0x0020B56Cu)|1u))(ARENA_WEAPON_POINTER,(float)direction);
        ((NativeUiTripleFn)((rc3_base+0x0020B620u)|1u))(ARENA_WEAPON_POINTER,1,
            arena_weapon_select_available(arena_weapon_select_gadget(direction)));
        *selected=saved;
        native_lobby_play_sound(3);
    }
    {
        volatile int *selected=(volatile int *)(rc3_base+0x009A20DCu);
        int saved=*selected;
        if(saved<0 || saved>=4) { arena_weapon_select_close();return; }
        *selected=0;
        arena_weapon_select_details();
        *selected=saved;
    }
}
