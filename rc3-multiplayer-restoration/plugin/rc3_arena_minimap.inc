/* Original MP radar and tactical map. Retained constructors:
 * Vita81615BDC == PS3 2D8AC0; Vita8161502C == PS3 2D5D30.
 * The missing maps_mp assets are converted by tools/convert_rc3_mp_maps.py.
 * Native global HUD load81243590 owns the map buffer/descriptor. No allocation,
 * MP owner fabrication, native update registration, or world writes here. */
#define ARENA_MAP_SLOT 0x17u
#define ARENA_MAP_ROOT 0x50000
#define ARENA_RADAR_SLOT 0x15u
#define ARENA_RADAR_ROOT 0x30000
static uintptr_t arena_minimap_context,arena_minimap_root,arena_radar_root;
static uint32_t arena_minimap_descriptor[6],arena_radar_descriptor[6];
static uint32_t arena_minimap_previous;
static volatile int arena_minimap_open,arena_minimap_quarantine;
static int arena_minimap_failed,arena_radar_failed,arena_minimap_asset_logged;
static uint64_t arena_minimap_asset_retry;
static int arena_minimap_alpha,arena_minimap_alpha_step=7;
static int arena_minimap_death_visible;
static char arena_minimap_respawn_text[128];

static int arena_minimap_blocks_input(void) {
    return arena_minimap_open || arena_minimap_quarantine || arena_respawn_ui_active();
}

static int arena_minimap_pointer(uintptr_t p,unsigned int bytes) {
    return p>=0x80000000u && p<0xA0000000u-bytes && !(p&3u);
}

/* PS3 2D5A08 and C4EE80+4*32; all189 converted authored positions match.
 * These are final full-screen coordinates, not coordinates within a box. */
static int arena_minimap_project(uintptr_t moby,float *x,float *y) {
    float wx,wy;
    if(!arena_minimap_pointer(moby,0x100u)) return 0;
    wx=*(volatile float *)(moby+0x10u);wy=*(volatile float *)(moby+0x14u);
    if(!(wx>400.0f && wx<1100.0f && wy>0.0f && wy<700.0f)) return 0;
    *x=0.8f*(wx-610.906982421875f)/(903.8629760742188f-610.906982421875f)+0.1f;
    *y=0.7f*(1.0f-(wy-199.5590057373047f)/(478.5150146484375f-199.5590057373047f))+0.1699999869f;
    if(*x<0.0f)*x=0.0f;
    if(*x>1.0f)*x=1.0f;
    if(*y<0.0f)*y=0.0f;
    if(*y>1.0f)*y=1.0f;
    return 1;
}

/* Blue/red references are MP Config+40/+44, never uninitialized light+1C. */
static int arena_minimap_lights(uintptr_t out[2]) {
    uintptr_t start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    uintptr_t end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    uintptr_t m,config=0,p;
    unsigned int i,count;
    if(!arena_minimap_pointer(start,0x100u) || end<=start ||
       end-start>0x00400000u || ((end-start)&0xFFu)) return 0;
    count=(end-start)/0x100u;
    for(m=start;m<end;m+=0x100u) if(*(volatile uint16_t *)(m+0xAAu)==0x106Au) {
        if(config)return 0;
        config=m;
    }
    if(!config)return 0;
    p=*(volatile uintptr_t *)(config+0x68u);
    if(!arena_minimap_pointer(p,0x48u))return 0;
    for(i=0;i<2;++i) {
        uint32_t index=*(volatile uint32_t *)(p+0x40u+4u*i),base_index;
        uintptr_t lp,bp,base;
        if(index>=count)return 0;
        out[i]=start+index*0x100u;
        if(*(volatile uint16_t *)(out[i]+0xAAu)!=0x0CBEu ||
           *(volatile uint8_t *)(out[i]+0x20u)>=0x80u)return 0;
        lp=*(volatile uintptr_t *)(out[i]+0x68u);
        if(!arena_minimap_pointer(lp,0xB8u))return 0;
        base_index=*(volatile uint32_t *)(lp+0xB4u);
        if(base_index>=count)return 0;
        base=start+base_index*0x100u;
        if(*(volatile uint16_t *)(base+0xAAu)!=0x1C57u)return 0;
        bp=*(volatile uintptr_t *)(base+0x68u);
        if(!arena_minimap_pointer(bp,0x90u) ||
           *(volatile uint32_t *)(bp+0x8Cu)!=index)return 0;
    }
    return out[0]!=out[1];
}

/* The map is GPU backing, not a CPU Moby allocation: observed native CDRAM
 * buffer62376D80 is below the CPU-object interval. Validate loader identity
 * and the exact expanded BC3 descriptor instead of dereferencing that buffer.
 * Loader81243670 writes buffer-GPUbase; expansion8102438E retains it at+24
 * and81024408 publishes the descriptor's own+24 address in its first word. */
static unsigned int arena_minimap_resource_reject(void) {
    uintptr_t manager=rc3_base+0x00FC4124u;
    uintptr_t buffer=*(volatile uintptr_t *)(manager+0x0Cu);
    uintptr_t expected=*(volatile uintptr_t *)(rc3_base+0x00B53E58u);
    uintptr_t descriptor=manager+0x14u;
    uintptr_t renderer=*(volatile uintptr_t *)(rc3_base+0x007FBFF4u);
    uint32_t state=*(volatile uint32_t *)(manager+4u);
    unsigned int bad=0;
    if(*(volatile uintptr_t *)manager!=rc3_base+0x007F6B0Cu)bad|=1;
    if(state!=1u && state!=2u)bad|=2;
    if(!buffer || (buffer&15u) || buffer>0xFFFFFFFFu-0x55570u)bad|=4;
    if(buffer!=expected)bad|=8;
    if(*(volatile uintptr_t *)descriptor!=descriptor+0x24u ||
       *(volatile uint32_t *)(descriptor+4u)!=0x87000000u ||
       *(volatile uint32_t *)(descriptor+0x0Cu)!=10u ||
       *(volatile uint32_t *)(descriptor+0x18u)!=0x02000200u ||
       *(volatile uint32_t *)(descriptor+0x1Cu)!=0x00055570u)bad|=0x10;
    if(!arena_minimap_pointer(renderer,0x330u))bad|=0x20;
    else {
        uintptr_t gpu_base=*(volatile uintptr_t *)(renderer+0x32Cu);
        if(buffer<gpu_base || *(volatile uint32_t *)(descriptor+0x24u)!=buffer-gpu_base)bad|=0x20;
    }
    return bad;
}

static uintptr_t arena_minimap_manager(void) {
    return arena_minimap_resource_reject()?0:rc3_base+0x00FC4124u;
}

static void arena_minimap_resource_diagnostic(void) {
    uintptr_t manager=rc3_base+0x00FC4124u;
    uintptr_t buffer=*(volatile uintptr_t *)(manager+0x0Cu);
    uintptr_t expected=*(volatile uintptr_t *)(rc3_base+0x00B53E58u);
    uintptr_t table=*(volatile uintptr_t *)manager;
    uint32_t state=*(volatile uint32_t *)(manager+4u),bad=arena_minimap_resource_reject();
    char line[304];
    snprintf(line,sizeof(line),
        "Arena map resource: manager=%08X vtable=%08X state=%u buffer=%08X size=%08X global=%08X reject=%X desc=%08X,%08X,%08X,%08X dims=%08X bytes=%08X.\n",
        (unsigned)manager,(unsigned)table,(unsigned)state,(unsigned)buffer,
        (unsigned)*(volatile uint32_t *)(manager+0x10u),(unsigned)expected,(unsigned)bad,
        (unsigned)*(volatile uint32_t *)(manager+0x14u),
        (unsigned)*(volatile uint32_t *)(manager+0x18u),
        (unsigned)*(volatile uint32_t *)(manager+0x1Cu),
        (unsigned)*(volatile uint32_t *)(manager+0x20u),
        (unsigned)*(volatile uint32_t *)(manager+0x2Cu),
        (unsigned)*(volatile uint32_t *)(manager+0x30u));
    append_log(line);
}

static void arena_minimap_release(void) {
    typedef void (*CleanupFn)(uintptr_t);
    uintptr_t context=hud_context_zero();
    volatile int *selected=(volatile int *)(rc3_base+0x009A20DCu);
    int saved=*selected;
    arena_minimap_open=arena_minimap_quarantine=0;
    if(context && context==arena_minimap_context && saved>=0 && saved<8) {
        *selected=0;
        if(arena_minimap_root && arena_pause_slot(context,ARENA_MAP_SLOT)==arena_minimap_root)
            ((CleanupFn)((rc3_base+0x006158E6u)|1u))((uintptr_t)arena_minimap_descriptor);
        if(arena_radar_root && arena_pause_slot(context,ARENA_RADAR_SLOT)==arena_radar_root)
            ((CleanupFn)((rc3_base+0x0061651Cu)|1u))((uintptr_t)arena_radar_descriptor);
        *selected=saved;
    }
    arena_minimap_context=arena_minimap_root=arena_radar_root=0;
    memset(arena_minimap_descriptor,0,sizeof(arena_minimap_descriptor));
    memset(arena_radar_descriptor,0,sizeof(arena_radar_descriptor));
    arena_minimap_previous=0;
    arena_minimap_death_visible=0;
    arena_minimap_respawn_text[0]=0;
    arena_minimap_failed=arena_radar_failed=arena_minimap_asset_logged=0;
    arena_minimap_asset_retry=0;
    arena_minimap_alpha=0;arena_minimap_alpha_step=7;
}

/* Private descriptor avoids enqueuing the stripped MP update callbacks.
 * Save the level loader's map buffer: the retail constructor temporarily
 * binds an obsolete map-renderer singleton at8200FD70 instead. It does not
 * change the descriptor; restore buffer and size before any rendering. */
static int arena_minimap_build(uintptr_t context,int radar) {
    typedef void (*CreateFn)(uintptr_t);
    NativeUiTripleFn flag=(NativeUiTripleFn)((rc3_base+0x0020B620u)|1u);
    unsigned int slot=radar?ARENA_RADAR_SLOT:ARENA_MAP_SLOT;
    int root=radar?ARENA_RADAR_ROOT:ARENA_MAP_ROOT,i;
    uintptr_t manager=0,buffer=0;
    uint32_t size=0;
    if(arena_pause_slot(context,slot))return 0;
    for(i=0;i<=(radar?0x17:0x24);++i)
        if(arena_pause_lookup(context,root+i))return 0;
    if(!radar) {
        manager=arena_minimap_manager();
        if(!manager)return 0;
        buffer=*(volatile uintptr_t *)(manager+0x0Cu);
        size=*(volatile uint32_t *)(manager+0x10u);
    }
    ((CreateFn)((rc3_base+(radar?0x00615BDCu:0x0061502Cu))|1u))(
        (uintptr_t)(radar?arena_radar_descriptor:arena_minimap_descriptor));
    if(!radar) {
        typedef int (*ResourceUpdateFn)(uintptr_t);
        *(volatile uintptr_t *)(manager+0x0Cu)=buffer;
        *(volatile uint32_t *)(manager+0x10u)=size;
        /* The stripped HUD resource service left manager0 in state1.
         * This exact native virtual update publishes state2 iff buffer!=0;
         * dynamic draw8120F5A2 requires that ready state. */
        ((ResourceUpdateFn)((rc3_base+0x002158BEu)|1u))(manager);
        arena_minimap_resource_diagnostic();
    }
    arena_minimap_context=context;
    if(radar)arena_radar_root=arena_pause_slot(context,slot);
    else arena_minimap_root=arena_pause_slot(context,slot);
    if(!arena_pause_slot(context,slot) || arena_pause_slot(context,slot)!=arena_pause_lookup(context,root)) {
        if(radar)arena_radar_failed=1;else arena_minimap_failed=1;
        append_log("Arena map/radar: retail constructor attachment failed.\n");return 0;
    }
    if(radar) {
        /* Current supported match has one local player and no remote owners.
         * The frame feed publishes its centered arrow after pointer validation. */
        for(i=4;i<=0x0B;++i)flag(root+i,1,0);
        flag(root+0x0C,1,0);flag(root+0x16,1,0);flag(root+0x17,1,0);
        flag(root,1,1);
        append_log("Arena radar: RETAIL page3 constructor, atlas2F/30/31, one local view.\n");
    } else {
        for(i=0;i<=5;++i)flag(root+i,1,1);
        for(i=7;i<=0x24;++i)flag(root+i,1,0);
        flag(root,1,0);
        append_log("Arena tactical map: RETAIL page5 constructor and loaded maps_mp4 texture; Select toggles.\n");
    }
    return 1;
}

static void arena_minimap_frame(void) {
    NativeUiTripleFn flag=(NativeUiTripleFn)((rc3_base+0x0020B620u)|1u);
    NativeUiSetPositionFn position=(NativeUiSetPositionFn)((rc3_base+0x0020B03Au)|1u);
    NativeUiSetScaleFn extent=(NativeUiSetScaleFn)((rc3_base+0x0020C0C8u)|1u);
    NativeUiSetColorFn color=(NativeUiSetColorFn)((rc3_base+0x0020BC50u)|1u);
    typedef void (*AngleFn)(int,float);
    AngleFn angle=(AngleFn)((rc3_base+0x0020B4B8u)|1u);
    uintptr_t context,hero,main_context,lights[2];
    volatile int *selected=(volatile int *)(rc3_base+0x009A20DCu);
    SceCtrlData pad;
    uint32_t pressed;
    float x,y;
    int saved,i,other_ui,death_ui,map_visible;
    main_context=*(volatile uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET);
    if(arena_match_phase!=ARENA_PHASE_RUNNING || arena_target_level!=44 ||
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=44 ||
       *(volatile int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)!=1 ||
       !arena_minimap_pointer(main_context,0xCCu) || !*(volatile uint8_t *)(main_context+0xC8u)) {
        if(arena_minimap_context || arena_minimap_blocks_input())arena_minimap_release();
        return;
    }
    context=hud_context_zero();hero=*(volatile uintptr_t *)(rc3_base+0x00A0F470u);
    if(!context || !arena_pause_slot(context,6) || !arena_minimap_project(hero,&x,&y))return;
    if(arena_minimap_context && (context!=arena_minimap_context ||
       (arena_minimap_root && arena_pause_slot(context,ARENA_MAP_SLOT)!=arena_minimap_root) ||
       (arena_radar_root && arena_pause_slot(context,ARENA_RADAR_SLOT)!=arena_radar_root)))
        arena_minimap_release();
    saved=*selected;if(saved<0 || saved>=8)return;*selected=0;
    if(!arena_radar_root && !arena_radar_failed)arena_minimap_build(context,1);
    if(!arena_minimap_root && !arena_minimap_failed) {
        if(arena_minimap_manager())arena_minimap_build(context,0);
        else if(arena_minimap_asset_logged<3) {
            uint64_t now=(uint64_t)sceKernelGetSystemTimeWide();
            if(now>=arena_minimap_asset_retry) {
                arena_minimap_resource_diagnostic();
                ++arena_minimap_asset_logged;
                arena_minimap_asset_retry=now+1000000u;
            }
        }
    }
    memset(&pad,0,sizeof(pad));
    if(sceCtrlPeekBufferPositive(0,&pad,1)<=0){*selected=saved;return;}
    pressed=pad.buttons&~arena_minimap_previous;arena_minimap_previous=pad.buttons;
    other_ui=arena_pause_blocks_input() || arena_weapon_select_blocks_input();
    death_ui=arena_respawn_ui_active();
    if(arena_minimap_death_visible && !death_ui) {
        arena_minimap_open=0;
        arena_minimap_quarantine=1;
    }
    arena_minimap_death_visible=death_ui;
    if(arena_minimap_quarantine) {
        if(!pad.buttons)arena_minimap_quarantine=0;
    } else if(arena_minimap_open) {
        if(other_ui || (pressed&(SCE_CTRL_SELECT|SCE_CTRL_CIRCLE|SCE_CTRL_START))) {
            arena_minimap_open=0;arena_minimap_quarantine=1;
        }
    } else if(!other_ui && !death_ui && arena_pause_pad_uid>=0 && arena_minimap_root &&
              (pressed&SCE_CTRL_SELECT) && *(volatile int *)(rc3_base+0x00A0F700u)>0) {
        arena_minimap_open=1;arena_minimap_quarantine=1;
    }
    if(other_ui)arena_minimap_open=0;
    map_visible=(arena_minimap_open || death_ui) && !other_ui;
    if(arena_radar_root)flag(ARENA_RADAR_ROOT,1,!map_visible && !other_ui);
    if(arena_radar_root && !map_visible && !other_ui) {
        uintptr_t slot=rc3_base+0x009D4B80u;
        uintptr_t record=*(volatile uintptr_t *)(slot+0x50u),state=0;
        int valid=0;
        if(arena_minimap_pointer(record,0x74u))state=*(volatile uintptr_t *)(record+0x70u);
        if(arena_minimap_pointer(state,0x144u) &&
           *(volatile uintptr_t *)(slot+0x240u)==hero &&
           *(volatile uintptr_t *)(state+0x140u)==hero) {
            /* PS3 owner+2624 is its view slot (stride460), matching retained
             * Vita slot819D4B80. 2DA298/2DA628 subtract slot heading+18 from
             * hero heading+F8; the two -pi/2 adjustments cancel. */
            float rotation=*(volatile float *)(hero+0xF8u)-*(volatile float *)(slot+0x18u);
            if(rotation>-100.0f && rotation<100.0f) {
                while(rotation>3.141592653589793f)rotation-=6.283185307179586f;
                while(rotation< -3.141592653589793f)rotation+=6.283185307179586f;
                position(0x30004,0.865f,0.83f);
                extent(0x30004,0.03f,0.03f*1.2307692766189575f);
                color(0x30004,(local_team_index&1u)?0x802020C0u:0x80C02020u);
                angle(0x30004,rotation);
                valid=1;
            }
        }
        flag(0x30004,1,valid);
    }
    if(arena_minimap_root) {
        typedef const char *(*LocalizeFn)(int);
        typedef void (*SetTextFn)(int,const char *);
        LocalizeFn localize=(LocalizeFn)((rc3_base+0x00103294u)|1u);
        SetTextFn text=(SetTextFn)((rc3_base+0x0020BAC0u)|1u);
        flag(ARENA_MAP_ROOT,1,map_visible);
        flag(0x50023,1,death_ui && !other_ui);
        if(death_ui && !other_ui && arena_pause_lookup(context,0x50023)) {
            unsigned int remaining=arena_respawn_remaining_frames();
            const char *label=localize(remaining?0x12BD:0x12A5);
            if(label) {
                if(remaining) {
                    float seconds=(float)remaining*1.5f/
                        (float)(arena_respawn_duration_frames?arena_respawn_duration_frames:90u);
                    snprintf(arena_minimap_respawn_text,sizeof(arena_minimap_respawn_text),
                             "%.1f %s",seconds,label);
                    text(0x50023,arena_minimap_respawn_text);
                } else text(0x50023,label);
                /* PS3 2D7B48 single-player text scale; original ctor owns
                 * position/font/color and the same locale button glyph. */
                extent(0x50023,1.0f,1.0f);
            }
        }
    }
    if(map_visible && arena_minimap_root) {
        /* PS3 2D8128: native pulsing local-position glyph ED1C. */
        position(0x50008,x+0.0035f,y+0.002f);extent(0x50008,0.05f,0.062f);
        arena_minimap_alpha+=arena_minimap_alpha_step;
        if(arena_minimap_alpha>=128){arena_minimap_alpha=128;arena_minimap_alpha_step=-7;}
        if(arena_minimap_alpha<=0){arena_minimap_alpha=0;arena_minimap_alpha_step=7;}
        /* PS3 C4EE49 / Vita8189D1D8: RGB 00,FF,00; alpha pulses. */
        color(0x50008,((uint32_t)arena_minimap_alpha<<24)|0x0000FF00u);flag(0x50008,1,!death_ui);
        if(arena_minimap_lights(lights)) for(i=0;i<2;++i) {
            float rotation=*(volatile float *)(lights[i]+0xF8u)-1.570796326794897f;
            if(arena_minimap_project(lights[i],&x,&y) && rotation>-100.0f && rotation<100.0f) {
                while(rotation>3.141592653589793f)rotation-=6.283185307179586f;
                while(rotation< -3.141592653589793f)rotation+=6.283185307179586f;
                position(0x50009+i,x,y);angle(0x50009+i,rotation);
                color(0x50009+i,i?0x60000066u:0x60801010u);flag(0x50009+i,1,1);
            } else flag(0x50009+i,1,0);
        } else {flag(0x50009,1,0);flag(0x5000A,1,0);}
        {
            uintptr_t markers[8];unsigned int cuboids[8];
            int valid=arena_respawn_points(markers,cuboids);
            int choice=valid?arena_respawn_choice():-1;
            /* PS3 2D7F04: original node glyphs5000B..12, no new widgets.
             * Endpoint ownership is authoritative through partial recapture. */
            for(i=0;i<8;++i) {
                int show=valid && i<6 && arena_minimap_project(markers[i],&x,&y);
                if(show) {
                    int team=arena_node_team((unsigned int)i);
                    position(0x5000B+i,x,y);extent(0x5000B+i,0.05f,0.062f);
                    color(0x5000B+i,team==0?0x60801010u:
                        (team==1?0x60000066u:0x602299DEu));
                }
                flag(0x5000B+i,1,show);
            }
            /* PS3 2D7CD4: original white pulsing selection ring50007. */
            if(death_ui && choice>=0 && arena_minimap_project(markers[choice],&x,&y)) {
                position(0x50007,x+0.002f,y+0.001f);extent(0x50007,0.075f,0.093f);
                color(0x50007,((uint32_t)arena_minimap_alpha<<24)|0x00FFFFFFu);
                flag(0x50007,1,1);
            } else flag(0x50007,1,0);
        }
    }
    *selected=saved;
}
