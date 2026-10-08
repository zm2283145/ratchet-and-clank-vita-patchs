/* PS3 local modal28 (9598F8/95A248) and modal0D (92B828/92CA40).
 * Worker changes only requests/data. Native widgets are created on UI tick.
 * Advanced settings are deliberately locked until their arena consumers exist.
 * See setup-modals-native.md for exact source and temporary capability limits. */
static volatile unsigned int arena_setup_weapon_mask=0x03u;
static volatile int arena_setup_modal;
static int arena_setup_modal_built,arena_setup_parent_selected;
static volatile int arena_setup_selected;
static int arena_setup_modal_page;
static const unsigned short arena_setup_glyphs[8]={0xED32,0xED2E,0xED31,0xED2F,0xED4F,0xED2D,0xEA77,0xEA69};
static const unsigned short arena_setup_names[8]={0xAA3,0xB8,0xD31,0xD32,0xD2F,0xD30,0x14D4,0x38};
static const unsigned short arena_setup_advanced_names[8]={0xF41,0x1628,0x1642,0x17F0,0x17F1,0x17F2,0x17F3,0x18B5};
/* Original93CD0C..50 defaults; no claim that unconnected options apply. */
static const unsigned short arena_setup_advanced_values[8]={0x102B,0x102B,0x102B,0x102B,0x102C,0x102C,0x102C,0x1658};
static int arena_setup_weapon_enabled(unsigned int gadget) {
    if(gadget==111u)return (arena_setup_weapon_mask&1u)!=0;
    if(gadget==47u)return (arena_setup_weapon_mask&2u)!=0;
    return 0;
}
static int arena_setup_modals_active(void) {return arena_setup_modal!=0;}
static void arena_setup_modals_reset(void) {
    arena_setup_modal=0;arena_setup_modal_built=0;arena_setup_selected=0;
}
static void arena_setup_modals_open(int modal) {
    if(lobby_ui_screen!=LOBBY_GUI_SCREEN_RULES || !lobby_native_built ||
       arena_setup_modal || (modal!=0x28 && modal!=0x0D))return;
    arena_setup_parent_selected=lobby_ui_selected;
    arena_setup_selected=0;arena_setup_modal=modal;
    lobby_native_rebuild_pending=1;lobby_input_quarantine=1;
    append_log(modal==0x28?"Setup: native Weapons modal28 opened.\n":
        "Setup: native Advanced modal0D opened; unconnected settings locked.\n");
}
static int arena_setup_modals_input(uint32_t pressed) {
    int s=arena_setup_selected;
    if(!arena_setup_modal)return 0;
    if(pressed&SCE_CTRL_CIRCLE) {
        arena_setup_modal=0;lobby_ui_selected=arena_setup_parent_selected;
        lobby_native_rebuild_pending=1;lobby_input_quarantine=1;
        native_lobby_play_sound(0x17);
        append_log("Setup: modal values retained; returned to parent row.\n");
        return 1;
    }
    if(arena_setup_modal==0x28) {
        if(pressed&SCE_CTRL_LEFT)s=(s&4)|((s+3)&3);
        else if(pressed&SCE_CTRL_RIGHT)s=(s&4)|((s+1)&3);
        else if(pressed&(SCE_CTRL_UP|SCE_CTRL_DOWN))s=(s+4)&7;
        if((pressed&SCE_CTRL_CROSS) && s<2) {
            unsigned int next=arena_setup_weapon_mask^(1u<<(unsigned int)s);
            /* Temporary supported-loadout constraint approved by parent.
             * Original95A478 allowed all eight off; this is not retail parity. */
            if(next&3u) {
                arena_setup_weapon_mask=next;__sync_synchronize();
                native_lobby_play_sound(4);
                lobby_native_style_pending=1;
            }
        }
    } else {
        if(pressed&SCE_CTRL_UP)s=(s+7)&7;
        else if(pressed&SCE_CTRL_DOWN)s=(s+1)&7;
        /* No ignored advanced toggles: exact rows/defaults, locked state2. */
    }
    if(s!=arena_setup_selected) {
        arena_setup_selected=s;lobby_native_style_pending=1;native_lobby_play_sound(3);
    }
    return 1;
}
static void arena_setup_text(int id,int locale,float x,float y,float width,int anchor) {
    NativeUiLocalizeFn localize=(NativeUiLocalizeFn)((rc3_base+NATIVE_UI_LOCALIZE_OFFSET)|1u);
    NativeUiCreateTextFn text=(NativeUiCreateTextFn)((rc3_base+NATIVE_UI_CREATE_TEXT_OFFSET)|1u);
    NativeUiTripleFn anchor_box=(NativeUiTripleFn)((rc3_base+0x0020B788u)|1u);
    NativeUiPairFn fit_enabled=(NativeUiPairFn)((rc3_base+NATIVE_UI_SET_ANCHOR_OFFSET)|1u);
    NativeUiTripleFn visible=(NativeUiTripleFn)((rc3_base+NATIVE_UI_SET_VISIBLE_OFFSET)|1u);
    NativeUiSetScaleFn fit=(NativeUiSetScaleFn)((rc3_base+NATIVE_UI_SET_SCALE_OFFSET)|1u);
    /* This creator returns legacy type2 (8120FBC4), whose draw is8120FCFA.
     * Modern text mode8120D0E8 rejects that type. PS395D3C4/95D474 instead
     * anchor the measured glyph bounds left1/right2, verticalcenter3. */
    text(id,localize(locale),0x8066CCFFu,x,y,1.0f,1.0f);
    visible(id,0x40,1);
    anchor_box(id,anchor==1?3:(anchor==2?2:1),3);
    /* 8120CA76 sets maximum fit width/minimum scale, not glyph X/Y scale.
     * PS395DB20 (virtual40) fits labels only;8120FEFC..FF48/810F7046
     * preserve natural size until it exceeds the authored width. */
    fit_enabled(id,width>0.0f);
    if(width>0.0f)fit(id,width,0.0f);
}
static int arena_setup_modals_style(void) {
    NativeUiSetColorFn color=(NativeUiSetColorFn)((rc3_base+NATIVE_UI_SET_COLOR_OFFSET)|1u);
    NativeUiSetPositionFn pos=(NativeUiSetPositionFn)((rc3_base+NATIVE_UI_SET_POSITION_OFFSET)|1u);
    NativeUiSetIntFn material=(NativeUiSetIntFn)((rc3_base+NATIVE_UI_SET_MATERIAL_OFFSET)|1u);
    NativeUiLocalizeFn localize=(NativeUiLocalizeFn)((rc3_base+NATIVE_UI_LOCALIZE_OFFSET)|1u);
    int i,p=arena_setup_modal_page,s=arena_setup_selected;
    if(!arena_setup_modal || !arena_setup_modal_built)return 0;
    if(arena_setup_modal==0x28) {
        for(i=0;i<8;++i) {
            color(p+0x100+i,i>=2?0x80404040u:
                (arena_setup_weapon_mask&(1u<<(unsigned int)i)?0x706EC8FFu:0x80404040u));
            material(p+0x100+i,arena_setup_glyphs[i]);
        }
        pos(p+0x120,0.338875f+0.10875f*(float)(s&3),s<4?0.41166667f:0.505f);
        ((void(*)(int,const char *))((rc3_base+0x0020BAC0u)|1u))(p+0x110,localize(arena_setup_names[s]));
    } else {
        for(i=0;i<8;++i) {
            color(p+0x100+i,0x80808080u);color(p+0x110+i,0x80808080u);
        }
    }
    return 1;
}
static int arena_setup_modals_rebuild(void) {
    NativeUiDestroyGroupFn destroy=(NativeUiDestroyGroupFn)((rc3_base+NATIVE_UI_DESTROY_GROUP_OFFSET)|1u);
    NativeUiCreateContainerFn group=(NativeUiCreateContainerFn)((rc3_base+NATIVE_UI_CREATE_CONTAINER_OFFSET)|1u);
    NativeUiPairFn child=(NativeUiPairFn)((rc3_base+NATIVE_UI_ADD_CHILD_OFFSET)|1u);
    NativeUiPairFn attach=(NativeUiPairFn)((rc3_base+NATIVE_UI_ATTACH_GROUP_OFFSET)|1u);
    NativeUiCreateImageFn image=(NativeUiCreateImageFn)((rc3_base+NATIVE_UI_CREATE_IMAGE_OFFSET)|1u);
    NativeUiCreateRectFn rect=(NativeUiCreateRectFn)((rc3_base+NATIVE_UI_CREATE_RECT_OFFSET)|1u);
    NativeUiCreateOutlineFn outline=(NativeUiCreateOutlineFn)((rc3_base+NATIVE_UI_CREATE_OUTLINE_OFFSET)|1u);
    static const unsigned int tint[5]={0x80000000u,0x331465B7u,0x802299DEu,0x332299DEu,0x332299DEu};
    static const int art[5]={0x3F,0x3F,0x40,0x3D,0x3E};
    int i,p,was=arena_setup_modal_built;
    float x,y,depth;
    if(was) {destroy(0x11);arena_setup_modal_built=0;}
    if(!arena_setup_modal)return was;
    if(lobby_ui_screen!=LOBBY_GUI_SCREEN_RULES || !lobby_native_built) {
        arena_setup_modals_reset();return 0;
    }
    p=arena_setup_modal==0x28?0x00320000:0x002E0000;
    arena_setup_modal_page=p;
    group(p);group(p+0xB);group(p+0x25);group(p+0x26);
    child(p,p+0xB);child(p,p+0x25);child(p,p+0x26);
    x=arena_setup_modal==0x28?.5f:.6f;y=x;
    depth=arena_setup_modal==0x28?.56f:1.5f;
    /* Exact90F0C0 background layers; image namespace is original modal page. */
    for(i=0;i<5;++i) {
        float expansion=i==0?.006f:(i==1?.001f:0.0f);
        if(!image(p+0x40+i,art[i],tint[i],x,y,1.0f+expansion,1.0f+expansion,depth)) {
            attach(0x11,p);destroy(0x11);arena_setup_modal=0;
            append_log("Setup: original modal frame resource unavailable.\n");return 1;
        }
        child(p+0xB,p+0x40+i);
    }
    if(arena_setup_modal==0x28) {
        for(i=0;i<8;++i) {
            rect(p+0x100+i,0x706EC8FFu,0,.338875f+.10875f*(float)(i&3),
                 i<4?.41166667f:.505f,.05f,.05f);
            child(p+0x25,p+0x100+i);
        }
        arena_setup_text(p+0x110,arena_setup_names[0],.502f,.59833333f,.435f,1);
        child(p+0x25,p+0x110);
        outline(p+0x120,0x332299DEu,.338875f,.41166667f,.075f,.075f,.004f,.005f);
        child(p+0x25,p+0x120);
    } else {
        for(i=0;i<8;++i) {
            float row=.39388889f+.05277778f*(float)i;
            float width=i>=3&&i<=6?.32625f:.435f;
            arena_setup_text(p+0x100+i,arena_setup_advanced_names[i],.3845f,row,width,0);
            /* PS395D6D0..E8 uses descriptor+5C=.435 for the value column.
             * The shorter label fit width above does not move that column. */
            arena_setup_text(p+0x110+i,arena_setup_advanced_values[i],.3845f+.435f,row,0.0f,2);
            child(p+0x25,p+0x100+i);child(p+0x26,p+0x110+i);
        }
    }
    attach(0x11,p);arena_setup_modal_built=1;arena_setup_modals_style();
    return 1;
}
