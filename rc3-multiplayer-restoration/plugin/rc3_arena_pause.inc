/* Live-world arena menu. Included at the end of rc3_native_menu.c so it can
 * reuse the established native UI and level-lifecycle boundaries. */
static tai_hook_ref_t arena_pause_pad_ref;
static SceUID arena_pause_pad_uid = -1;
static int arena_pause_pad_attempted;
static volatile int arena_pause_open;
static volatile int arena_pause_quarantine;
static int arena_pause_confirm;
static int arena_pause_selection;
static int arena_pause_built;
static int arena_pause_dirty;
static uint32_t arena_pause_previous;
static uintptr_t arena_pause_context;
static uintptr_t arena_pause_root;
static uintptr_t arena_pause_content;
static int arena_pause_quit_pending;

#define ARENA_PAUSE_GROUP 0x000D0000
#define ARENA_PAUSE_ROOT  0x000D000B
#define ARENA_PAUSE_PANEL 0x000D0028
#define ARENA_PAUSE_CONTENT 0x000D0025
#define ARENA_PAUSE_TEXT  0x000D000C
#define ARENA_PAUSE_IMAGE 0x000D0000

static int arena_pause_blocks_input(void) {
    return arena_pause_open || arena_pause_quarantine || arena_pause_quit_pending;
}

static int arena_local_ui_blocks_input(void) {
    return arena_respawn_input_quarantine || arena_pause_blocks_input() ||
        arena_weapon_select_blocks_input() || arena_minimap_blocks_input();
}

/* The game import is separate from this plugin's import. On Vita3K the
 * continuation also preserves any earlier emulator input helper hook. */
static int arena_pause_pad_hook(int port,SceCtrlData *data,int count) {
    typedef int (*PeekFn)(int,SceCtrlData *,int);
    struct _tai_hook_user *current=(struct _tai_hook_user *)arena_pause_pad_ref;
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    PeekFn original=(PeekFn)(next?next->func:current->old);
    int result=original(port,data,count),i;
    if(port==0 && data && result>0 && arena_local_ui_blocks_input()) {
        for(i=0;i<result && i<count;++i) {
            data[i].buttons=0;
            data[i].lx=data[i].ly=data[i].rx=data[i].ry=128;
            data[i].up=data[i].right=data[i].down=data[i].left=0;
            data[i].lt=data[i].rt=data[i].l1=data[i].r1=0;
            data[i].triangle=data[i].circle=data[i].cross=data[i].square=0;
        }
    }
    return result;
}

static uintptr_t arena_pause_current_context(void) {
    return hud_context_zero();
}

static uintptr_t arena_pause_slot(uintptr_t context,unsigned int slot) {
    uintptr_t data;
    if(!context || slot>=0x23u) return 0;
    data=*(volatile uintptr_t *)context;
    return data?*(volatile uintptr_t *)(data+0x50u+slot*4u):0;
}

static uintptr_t arena_pause_lookup(uintptr_t context,int handle) {
    typedef uintptr_t (*LookupFn)(uintptr_t,int);
    return context?((LookupFn)((rc3_base+0x00085A3Eu)|1u))(context,handle):0;
}

static void arena_pause_destroy(void) {
    typedef int (*DestroyFn)(uintptr_t,int);
    uintptr_t context=arena_pause_current_context();
    /* The original graph has independent frame/text roots in slots 10/11.
     * Each deletion requires the saved pointer and current generation. */
    if(context && context==arena_pause_context) {
        if(arena_pause_content && arena_pause_slot(context,0x11u)==arena_pause_content)
            ((DestroyFn)((rc3_base+0x00085B02u)|1u))(context,0x11);
        if(arena_pause_root && arena_pause_slot(context,0x10u)==arena_pause_root)
            ((DestroyFn)((rc3_base+0x00085B02u)|1u))(context,0x10);
    }
    arena_pause_built=0;
    arena_pause_context=arena_pause_root=arena_pause_content=0;
}

static int arena_pause_resources_ready(void) {
    typedef uintptr_t (*LookupFn)(uintptr_t,int);
    uintptr_t owner=*(volatile uintptr_t *)(rc3_base+0x0082B254u),atlas;
    int key;
    if(owner<0x80000000u || owner>0xF0000000u) return 0;
    atlas=owner+0x7100u;
    if(*(volatile int *)(atlas+0x18u)!=146) return 0;
    for(key=0x3d;key<=0x40;++key)
        if(!((LookupFn)((rc3_base+0x0023CFCEu)|1u))(atlas,key)) return 0;
    return 1;
}

static int arena_pause_build(void) {
    /* PS3 2DC998: four authentic hudw3d layers, three original rows,
     * and an independent six-label content root. No campaign callbacks. */
    static const int resources[4]={0x3d,0x3e,0x3f,0x40};
    static const uint32_t colors[4]={0x332299DEu,0x332299DEu,0x331465B7u,0x802299DEu};
    static const int ids[6]={0xD000C,0xD000D,0xD000E,0xD0013,0xD0014,0xD0015};
    static const int locales[6]={0x02CC,0x0107,0x014A,0x1031,0x08E3,0x08DF};
    static const float xs[6]={0.5f,0.5f,0.5f,0.5f,0.35f,0.65f};
    static const float ys[6]={0.430f,0.507f,0.584f,0.430f,0.584f,0.584f};
    NativeUiCreateContainerFn container=(NativeUiCreateContainerFn)((rc3_base+NATIVE_UI_CREATE_CONTAINER_OFFSET)|1u);
    NativeUiCreateImageFn image=(NativeUiCreateImageFn)((rc3_base+NATIVE_UI_CREATE_IMAGE_OFFSET)|1u);
    NativeUiCreateRectFn rect=(NativeUiCreateRectFn)((rc3_base+NATIVE_UI_CREATE_RECT_OFFSET)|1u);
    NativeUiCreateTextFn text=(NativeUiCreateTextFn)((rc3_base+NATIVE_UI_CREATE_TEXT_OFFSET)|1u);
    NativeUiLocalizeFn localize=(NativeUiLocalizeFn)((rc3_base+NATIVE_UI_LOCALIZE_OFFSET)|1u);
    NativeUiTripleFn flag=(NativeUiTripleFn)((rc3_base+NATIVE_UI_SET_VISIBLE_OFFSET)|1u);
    NativeUiPairFn child=(NativeUiPairFn)((rc3_base+NATIVE_UI_ADD_CHILD_OFFSET)|1u);
    NativeUiPairFn attach=(NativeUiPairFn)((rc3_base+NATIVE_UI_ATTACH_GROUP_OFFSET)|1u);
    uintptr_t context;
    volatile int *selected=(volatile int *)(rc3_base+0x009A20DCu);
    const char *labels[6];
    int saved,i,ok=1;
    arena_pause_destroy();
    context=arena_pause_current_context();
    if(!context || !arena_pause_resources_ready() || lobby_ui_active || lobby_native_built ||
       arena_pause_slot(context,0x10) || arena_pause_slot(context,0x11) ||
       arena_pause_lookup(context,ARENA_PAUSE_GROUP) ||
       arena_pause_lookup(context,ARENA_PAUSE_ROOT) ||
       arena_pause_lookup(context,ARENA_PAUSE_CONTENT)) {
        append_log("Arena pause: native graph resources/slots unavailable; open withheld.\n");
        return 0;
    }
    for(i=0;i<6;++i) { labels[i]=localize(locales[i]);if(!labels[i]) return 0; }
    saved=*selected;
    if(saved<0 || saved>=8) return 0;
    *selected=0;
    container(ARENA_PAUSE_ROOT);
    container(ARENA_PAUSE_CONTENT);
    for(i=0;i<4;++i) {
        /* Native wide-view branch: X1.2/Y1, mesh animation frame0.7.
         * The final image argument is an animation frame, not depth. */
        ok &= image(ARENA_PAUSE_IMAGE+i,resources[i],colors[i],0.5f,0.5f,1.2f,1.0f,0.7f);
        child(ARENA_PAUSE_ROOT,ARENA_PAUSE_IMAGE+i);
    }
    rect(ARENA_PAUSE_PANEL,0x402299DEu,0,0.502f,
         0.430f+0.077f*(float)arena_pause_selection,0.45f,0.05f);
    flag(ARENA_PAUSE_PANEL,1,!arena_pause_confirm);
    child(ARENA_PAUSE_ROOT,ARENA_PAUSE_PANEL);
    for(i=0;i<6;++i) {
        /* Options is retained in its authentic position but visibly disabled
         * until its nested settings owner is restored safely. */
        text(ids[i],labels[i],i==1?0x40404080u:0x8066CCFFu,xs[i],ys[i],1.0f,1.0f);
        flag(ids[i],0x40,1);
        flag(ids[i],1,arena_pause_confirm?(i>=3):(i<3));
        child(ARENA_PAUSE_CONTENT,ids[i]);
    }
    attach(0x10,ARENA_PAUSE_ROOT);
    attach(0x11,ARENA_PAUSE_CONTENT);
    arena_pause_context=context;
    arena_pause_root=arena_pause_slot(context,0x10);
    arena_pause_content=arena_pause_slot(context,0x11);
    *selected=saved;
    arena_pause_built=ok && arena_pause_root && arena_pause_content;
    arena_pause_dirty=0;
    if(!arena_pause_built) { arena_pause_destroy();return 0; }
    return 1;
}

static void arena_pause_close(void) {
    arena_pause_destroy();
    arena_pause_open=0;
    arena_pause_confirm=0;
    arena_pause_quarantine=1;
    arena_pause_previous=0;
    append_log("Arena pause: closed; local input resumes after release.\n");
}

static void arena_pause_release(void) {
    arena_weapon_select_release();
    arena_pause_destroy();
    arena_pause_open=arena_pause_quarantine=arena_pause_quit_pending=0;
    arena_pause_previous=0;
    arena_pause_confirm=arena_pause_selection=arena_pause_dirty=0;
    if(arena_pause_pad_uid>=0) {
        taiHookRelease(arena_pause_pad_uid,arena_pause_pad_ref);
        arena_pause_pad_uid=-1;
    }
    arena_pause_pad_attempted=0;
}

static void arena_pause_return_to_lobby(void) {
    /* Called only from the normal main-thread UI frame, never pad/worker. */
    arena_match_phase=ARENA_PHASE_ENDING;
    arena_pause_return_to_create=1;
    arena_pause_release();
    arena_health_hud_release();
    arena_minimap_release();
    arena_siege_hud_release();
    arena_no_pack_release();
    /* 0x811E6E46 is arena-only: it must be gone before state 39 is entered. */
    if(arena_transition_hook_uid>=0) {
        taiHookRelease(arena_transition_hook_uid,arena_transition_ref);
        arena_transition_hook_uid=-1;
    }
    release_arena_trail_patch();
    release_arena_damage_service();
    if(arena_f495_callbacks_applied) {
        *(volatile uint32_t *)(rc3_base+GAME_MODE_GET_F495_PTR_OFFSET)=arena_saved_f495_getter;
        *(volatile uint32_t *)(rc3_base+GAME_MODE_SET_F495_PTR_OFFSET)=arena_saved_f495_setter;
        __sync_synchronize();
        arena_f495_callbacks_applied=0;
    }
    arena_teleport_pending=0;
    arena_free_camera_enabled=0;
    /* Only intent/rule values survive. Native transition owns authored Mobys. */
    lobby_scene_ready=0;
    lobby_reopen_pending=0;
    state39_arena_launch_pending=0;
    /* SetLevel(39) inside the running arena takes a special return branch
     * which does not reload engine.ps3. Use the already-established native
     * title unload, then let title_update_hook request fresh state39 data.
     * lobby_exit_to_title clears the old generation but preserves the
     * Create Game intent until the new lobby manager consumes it. */
    lobby_exit_to_title();
    state39_request_pending=1;
    __sync_synchronize();
    append_log("Arena pause: confirmed quit; ENDING -> native title unload -> deferred state 39/Create Game.\n");
}

static void arena_pause_frame(void) {
    SceCtrlData pad;
    uint32_t pressed;
    int level=*(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET);
    if(level!=arena_target_level || arena_match_phase!=ARENA_PHASE_RUNNING) {
        if(arena_pause_pad_uid>=0 || arena_pause_open) arena_pause_release();
        return;
    }
    if(!arena_pause_pad_attempted) {
        char line[112];
        arena_pause_pad_attempted=1;
        arena_pause_pad_uid=taiHookFunctionImport(&arena_pause_pad_ref,"NetBootVita",
            0xD197E3C7u,0xA9C3CED6u,arena_pause_pad_hook);
        snprintf(line,sizeof(line),"Arena pause: local-input hook uid=%08X.\n",(unsigned)arena_pause_pad_uid);
        append_log(line);
    }
    if(arena_pause_pad_uid<0) return; /* Do not show a menu that leaks controls. */
    memset(&pad,0,sizeof(pad));
    if(sceCtrlPeekBufferPositive(0,&pad,1)<=0) return;
    pressed=pad.buttons&~arena_pause_previous;
    arena_pause_previous=pad.buttons;
    if(arena_pause_quarantine) {
        if(!pad.buttons) arena_pause_quarantine=0;
        return;
    }
    if(!arena_pause_open) {
        if(pressed&SCE_CTRL_START) {
            arena_weapon_select_release();
            arena_pause_selection=arena_pause_confirm=0;
            if(arena_pause_build()) {
                arena_pause_open=1;
                arena_pause_quarantine=1;
                append_log("Arena pause: opened; world/camera/audio remain live.\n");
            }
        }
        return;
    }
    if(arena_pause_context!=arena_pause_current_context() ||
       arena_pause_slot(arena_pause_context,0x10)!=arena_pause_root ||
       arena_pause_slot(arena_pause_context,0x11)!=arena_pause_content) {
        arena_pause_close();
        return;
    }
    /* Locales08E3/08DF contain their original Circle Yes/Triangle No
     * glyphs. Keep confirmation controls faithful to the visible prompts. */
    if((pressed&SCE_CTRL_START) ||
       (pressed&(arena_pause_confirm?SCE_CTRL_TRIANGLE:SCE_CTRL_CIRCLE))) {
        if(arena_pause_confirm) {
            arena_pause_confirm=0;arena_pause_selection=0;arena_pause_dirty=1;
        } else arena_pause_close();
    } else if(!arena_pause_confirm && (pressed&(SCE_CTRL_UP|SCE_CTRL_DOWN))) {
        NativeUiSetPositionFn position=(NativeUiSetPositionFn)((rc3_base+NATIVE_UI_SET_POSITION_OFFSET)|1u);
        volatile int *selected=(volatile int *)(rc3_base+0x009A20DCu);
        int saved=*selected;
        if(saved<0 || saved>=8) { arena_pause_close();return; }
        *selected=0;
        arena_pause_selection=arena_pause_selection==0?2:0;
        position(ARENA_PAUSE_PANEL,0.502f,0.430f+0.077f*(float)arena_pause_selection);
        native_lobby_play_sound(3);
        *selected=saved;
    } else if(pressed&(arena_pause_confirm?SCE_CTRL_CIRCLE:SCE_CTRL_CROSS)) {
        native_lobby_play_sound(4);
        if(arena_pause_confirm) {
            /* Original confirmation is a pair of button prompts, not a
             * second selectable two-row menu. Circle confirms; Triangle backs.
             * Edge input prevents the root Cross event from confirming. */
            arena_pause_quit_pending=1;
        } else if(arena_pause_selection==0) {
            arena_pause_close();
        } else if(arena_pause_selection==2) {
            arena_pause_confirm=1;arena_pause_selection=0;arena_pause_dirty=1;
        }
    }
    if(arena_pause_quit_pending) { arena_pause_return_to_lobby();return; }
    if(arena_pause_open && arena_pause_dirty && !arena_pause_build()) arena_pause_close();
}
