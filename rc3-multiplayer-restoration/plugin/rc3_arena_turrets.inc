/* Local player-operated10C2 turret. PS3 40108/3FE10/3FC58/3F830.
 * No PS3 manager pointer is installed in Vita pvars. Native animation,
 * camera, aim, joint matrices and EA7 projectile routines remain the owners
 * of their respective work. See player-turret-native.md for limits. */
#define RC3_ARENA_TURRETS_AVAILABLE 1
typedef struct ArenaTurret {
    uintptr_t moby,pvar;
    float home_z,rise_speed;
    unsigned int initialized,barrel,cooldown;
} ArenaTurret;
static ArenaTurret arena_turrets[2];
static uintptr_t arena_turret_code,arena_turret_span,arena_turret_hero;
static uintptr_t arena_turret_player_record,arena_turret_saved_state,arena_turret_camera;
static int arena_turret_selected=-1;
static unsigned int arena_turret_frame=0xFFFFFFFFu,arena_turret_ticks,arena_turret_logs;
static unsigned int arena_turret_shot_logs;

static int arena_turret_finite(float x) { return x>-4096.0f && x<4096.0f; }
static void arena_turret_log(const char *message) {
    if(arena_turret_logs<24u) { ++arena_turret_logs;append_log(message); }
}
static int arena_turret_scene(void) {
    uintptr_t context;
    if(!rc3_base || rc3_base!=arena_turret_code || !rc3_data_base ||
       arena_target_level!=44 ||
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=44 ||
       *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)!=arena_turret_span ||
       *(volatile uintptr_t *)(rc3_base+0x00A0F470u)!=arena_turret_hero ||
       *(volatile uintptr_t *)(rc3_base+0x009D4DC0u)!=arena_turret_hero ||
       *(volatile int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)!=1)return 0;
    context=*(volatile uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET);
    return arena_siege_pointer(context,0xCCu) && *(volatile uint8_t *)(context+0xC8u)==1u;
}
static int arena_turret_chain(void) {
    return arena_turret_selected>=0 && arena_turret_selected<2 &&
        arena_turret_scene() &&
        *(volatile uintptr_t *)(rc3_base+0x009D4BD0u)==arena_turret_camera &&
        arena_turret_player_record==rc3_base+0x009D6710u &&
        arena_turret_saved_state==rc3_base+0x009DEB80u &&
        *(volatile uintptr_t *)(arena_turret_player_record+0x70u)==arena_turret_saved_state &&
        *(volatile uintptr_t *)(arena_turret_saved_state+0x140u)==arena_turret_hero;
}
static int __attribute__((unused)) arena_turret_owner_valid(uintptr_t *state,uintptr_t *hero) {
    if(arena_match_phase!=ARENA_PHASE_RUNNING || !arena_turret_chain() ||
       *(volatile int *)(rc3_base+0x00A0F474u)!=0x31)return 0;
    if(state)*state=arena_turret_saved_state;
    if(hero)*hero=arena_turret_hero;
    return 1;
}
static int __attribute__((unused)) arena_turret_active(void) {
    return arena_turret_owner_valid(0,0);
}
static uintptr_t arena_turret_class(unsigned int cls) {
    unsigned int slot=*(volatile uint8_t *)(rc3_base+0x00B8AF90u+cls);
    uintptr_t descriptor;
    if(slot==255u || slot>=*(volatile unsigned int *)(rc3_base+ARENA_CLASS_COUNT_OFFSET) ||
       *(volatile uint16_t *)(rc3_base+0x00B8ADB0u+slot*2u)!=cls)return 0;
    descriptor=*(volatile uintptr_t *)(rc3_base+0x00B8A540u+slot*4u);
    return arena_siege_pointer(descriptor,0x48u)?descriptor:0;
}
static int arena_turret_valid(ArenaTurret *t) {
    uintptr_t end,descriptor;unsigned int i;
    if(!arena_turret_scene())return 0;
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(t->moby<arena_turret_span || t->moby>=end ||
       ((t->moby-arena_turret_span)&255u) ||
       *(volatile uint16_t *)(t->moby+0xAAu)!=0x10C2u ||
       *(volatile uint8_t *)(t->moby+0x20u)>=0x80u ||
       *(volatile uintptr_t *)(t->moby+0x64u)!=((rc3_base+0x002ED866u)|1u) ||
       *(volatile uintptr_t *)(t->moby+0x68u)!=t->pvar ||
       !arena_siege_pointer(t->pvar,0x360u) ||
       *(volatile uintptr_t *)t->pvar!=t->pvar+0x70u ||
       *(volatile uintptr_t *)(t->pvar+0x1F8u)!=0)return 0;
    descriptor=arena_turret_class(0x10C2u);
    if(!descriptor || *(volatile uintptr_t *)(t->moby+0x24u)!=descriptor ||
       !arena_siege_pointer(*(volatile uintptr_t *)(descriptor+0x10u),4u) ||
       *(volatile uintptr_t *)(t->moby+0x98u)!=*(volatile uintptr_t *)(descriptor+0x10u))return 0;
    for(i=0;i<4u;++i)if(!arena_wrench_joint_available(descriptor,i))return 0;
    for(i=0;i<3u;++i)
        if(!arena_turret_finite(*(volatile float *)(t->moby+0x10u+i*4u)))return 0;
    return 1;
}
static int __attribute__((unused)) arena_turret_near_interaction(uintptr_t hero) {
    unsigned int i;float best=8.0f;int result=0;
    if(arena_turret_active())return 1;
    if(arena_match_phase!=ARENA_PHASE_RUNNING || !arena_turret_scene() ||
       hero!=arena_turret_hero || arena_vehicle_active() ||
       *(volatile int *)(rc3_base+0x00A0F474u)>2 ||
       *(volatile int *)(rc3_base+0x00A0F700u)<=0)return 0;
    for(i=0;i<2u;++i) {
        ArenaTurret *t=&arena_turrets[i];float dx,dy,dz,distance;
        if(!t->initialized || !arena_turret_valid(t) ||
           *(volatile uint8_t *)(t->moby+0x20u)!=1u ||
           !(*(volatile float *)(t->pvar+0x70u)>0.0f))continue;
        dx=*(volatile float *)(hero+0x10u)-*(volatile float *)(t->moby+0x10u);
        dy=*(volatile float *)(hero+0x14u)-*(volatile float *)(t->moby+0x14u);
        dz=*(volatile float *)(hero+0x18u)-*(volatile float *)(t->moby+0x18u);
        distance=dx*dx+dy*dy;
        if(dz>=-2.5f && dz<=3.0f && distance<best) { best=distance;result=(int)i+1; }
    }
    return result;
}
static void arena_turret_point(uintptr_t moby,float x,float y,float z,float out[4]) {
    unsigned int i;
    for(i=0;i<3u;++i)out[i]=*(volatile float *)(moby+0x10u+i*4u)+
        x**(volatile float *)(moby+0xC0u+i*4u)+
        y**(volatile float *)(moby+0xD0u+i*4u)+
        z**(volatile float *)(moby+0xE0u+i*4u);
    out[3]=1.0f;
}
static void arena_turret_pose(ArenaTurret *t) {
    float position[4];unsigned int i;uintptr_t hero=arena_turret_hero,g=rc3_base+0x00A0CEB0u;
    arena_turret_point(t->moby,-0.666f,0.0f,1.4f,position);
    for(i=0;i<4u;++i) {
        *(volatile float *)(g+0x80u+i*4u)=position[i];
        *(volatile float *)(hero+0x10u+i*4u)=position[i];
        *(volatile float *)(g+0x90u+i*4u)=*(volatile float *)(t->moby+0xF0u+i*4u);
        *(volatile float *)(hero+0xF0u+i*4u)=*(volatile float *)(t->moby+0xF0u+i*4u);
    }
    ((void(*)(uintptr_t,uintptr_t))((rc3_base+0x00021748u)|1u))(hero+0xC0u,g+0x90u);
    memset((void *)(g+0xF0u),0,0xA0u);
}
static void arena_turret_unmount(int relocate) {
    if(arena_turret_chain()) {
        ArenaTurret *t=&arena_turrets[arena_turret_selected];
        int same_state=*(volatile int *)(rc3_base+0x00A0F474u)==0x31;
        int animation_ready=arena_relocation_animation_valid(arena_turret_hero);
        if(relocate && same_state) {
            uintptr_t first=0;unsigned int slot;
            for(slot=0;slot<48u;++slot) {
                uintptr_t candidate=rc3_base+0x009D6500u+slot*0xB0u;
                if(*(volatile int16_t *)(candidate+0x86u)==0) { first=candidate;break; }
            }
            /*810D9112 selects firstfree0, even while the owned mode5 release
             * is still asynchronous. Reject before touching our camera. */
            if(!animation_ready || first!=arena_turret_player_record ||
               *(volatile int16_t *)(first+0x8Cu)!=0 ||
               *(volatile uintptr_t *)(rc3_base+0x009A8BD4u)!=((rc3_base+0x000BD398u)|1u)) {
                arena_turret_log("MP turret: exit preflight rejected; mount retained.\n");return;
            }
        }
        ((void(*)(int,int,int,float,float,float,float))((rc3_base+0x000D554Au)|1u))(
            0,0,0,1.11002934f,0.005f,0.2f,0.0f);
        /* Original3FFF0 pops the owned camera before native Hero relocation.
         * An external death state is preserved, never restarted as alive. */
        ((void(*)(int,int))((rc3_base+0x000CFB68u)|1u))(0,0);
        uintptr_t popped=*(volatile uintptr_t *)(rc3_base+0x009D4BD0u);
        if(relocate) {
            char line[200];
            snprintf(line,sizeof(line),"MP turret exit: current%d camera%08X expected%08X animation%d.\n",
                *(volatile int *)(rc3_base+0x00A0F474u),(unsigned int)popped,
                (unsigned int)arena_turret_player_record,animation_ready);
            append_log(line);
        }
        /*CFB68/810D60A8 only marks record+7E=1; it does not synchronously
         * switch currentrecord. Original3FFF0 immediately relocates afterward.
         * Accept our same exact chain, or its completed ordinary destination. */
        int released_owner=(popped==arena_turret_camera && arena_turret_chain()) ||
            (popped==arena_turret_player_record &&
             *(volatile uintptr_t *)(popped+0x70u)==rc3_base+0x009DE900u &&
             *(volatile uintptr_t *)(rc3_base+0x009DEA40u)==arena_turret_hero);
        if(relocate && same_state && released_owner && animation_ready) {
            float position[4],orientation[4];unsigned int i;
            for(i=0;i<4u;++i) {
                position[i]=*(volatile float *)(rc3_base+0x00A0CF30u+i*4u);
                orientation[i]=*(volatile float *)(rc3_base+0x00A0CF40u+i*4u);
            }
            ((void(*)(float *,float *,int,int))((rc3_base+0x00130D8Eu)|1u))(position,orientation,0,1);
            char line[160];
            snprintf(line,sizeof(line),"MP turret exit: relocation returned state%d category%d XYZ%.3f,%.3f,%.3f.\n",
                *(volatile int *)(rc3_base+0x00A0F474u),*(volatile int *)(rc3_base+0x00A0F47Cu),
                *(volatile float *)(rc3_base+0x00A0CF30u),*(volatile float *)(rc3_base+0x00A0CF34u),
                *(volatile float *)(rc3_base+0x00A0CF38u));
            append_log(line);
        }
        if(arena_turret_valid(t))
            ((void(*)(uintptr_t,int,int))((rc3_base+0x0018189Cu)|1u))(t->moby,1,-1);
        arena_turret_log("MP turret: owned camera released.\n");
    }
    arena_turret_selected=-1;arena_turret_ticks=0;
}
static void __attribute__((unused)) arena_turrets_release(void) {
    /* Parent calls this synchronously before native loader/module teardown.
     * Scene/code/span/record equality is still required; after destruction
     * no camera, Hero or pvar cleanup is attempted. */
    arena_turret_unmount(0);
    memset(arena_turrets,0,sizeof(arena_turrets));
    arena_turret_code=arena_turret_span=arena_turret_hero=0;
    arena_turret_player_record=arena_turret_saved_state=arena_turret_camera=0;
    arena_turret_frame=0xFFFFFFFFu;arena_turret_logs=0;arena_turret_shot_logs=0;
}
static int arena_turret_mount(unsigned int slot) {
    ArenaTurret *t=&arena_turrets[slot];uintptr_t ctx=t->pvar+0x200u;
    float position[4],yaw;unsigned int i;int previous_state;
    uintptr_t expected_camera=rc3_base+0x009D67C0u;
    if(!arena_turret_valid(t) || !arena_relocation_animation_valid(arena_turret_hero) ||
       *(volatile uintptr_t *)(rc3_base+0x00A0E890u))return 0;
    arena_turret_player_record=*(volatile uintptr_t *)(rc3_base+0x009D4BD0u);
    if(arena_turret_player_record!=rc3_base+0x009D6710u ||
       *(volatile uintptr_t *)(arena_turret_player_record+0x70u)!=rc3_base+0x009DE900u ||
       *(volatile uint16_t *)(expected_camera+0x86u)!=5u)return 0;
    for(i=0;i<2u;++i) {
        uintptr_t joint=t->pvar+0xD0u+i*0x80u;
        if(*(volatile uintptr_t *)(joint+0x78u) &&
           *(volatile uintptr_t *)(joint+0x78u)!=t->moby)return 0;
    }
    previous_state=*(volatile int *)(rc3_base+0x00A0F474u);
    if(previous_state<0 || previous_state>2)return 0;
    ((int(*)(int,int))((rc3_base+0x00141DA6u)|1u))(0x31,1);
    if(*(volatile int *)(rc3_base+0x00A0F474u)!=0x31)return 0;
    ((void(*)(int,uintptr_t,uintptr_t,int,int,int))((rc3_base+0x000CF980u)|1u))(
        0,rc3_base+0x009D4B80u,rc3_base+0x009D4B90u,3,60,0);
    arena_turret_camera=*(volatile uintptr_t *)(rc3_base+0x009D4BD0u);
    arena_turret_saved_state=*(volatile uintptr_t *)(arena_turret_player_record+0x70u);
    arena_turret_selected=(int)slot;
    if(arena_turret_camera!=expected_camera || !arena_turret_chain()) {
        /* Partial mount must not rely on the final ownership predicate for
         * rollback. Only unwind the exact record just requested, then undo
         * our state31 if the original player chain is restored. */
        if(arena_turret_scene() &&
           *(volatile uintptr_t *)(rc3_base+0x009D4BD0u)==expected_camera &&
           *(volatile uintptr_t *)(arena_turret_player_record+0x70u)==rc3_base+0x009DEB80u)
            ((void(*)(int,int))((rc3_base+0x000CFB68u)|1u))(0,0);
        if(arena_turret_scene() &&
           *(volatile uintptr_t *)(rc3_base+0x009D4BD0u)==arena_turret_player_record &&
           *(volatile uintptr_t *)(arena_turret_player_record+0x70u)==rc3_base+0x009DE900u &&
           *(volatile uintptr_t *)(rc3_base+0x009DEA40u)==arena_turret_hero &&
           *(volatile int *)(rc3_base+0x00A0F474u)==0x31)
            ((int(*)(int,int))((rc3_base+0x00141DA6u)|1u))(previous_state,1);
        arena_turret_selected=-1;
        arena_turret_log("MP turret: mount ownership rejected; guarded rollback attempted.\n");
        return 0;
    }
    arena_turret_point(t->moby,0.0f,0.0f,4.5f,position);
    yaw=*(volatile float *)(t->moby+0xF8u);
    memset((void *)ctx,0,0x150u);
    ((void(*)(uintptr_t,float *,uintptr_t,float,float))((rc3_base+0x000F93A8u)|1u))(
        ctx,position,t->moby,yaw,0.0f);
    *(volatile uint16_t *)(ctx+0xE0u)=9u;
    *(volatile float *)(ctx+0xB4u)=1.04719755f;
    *(volatile float *)(ctx+0xB8u)=-0.87266463f;
    *(volatile float *)(ctx+0x120u)=120.0f;
    *(volatile float *)(ctx+0x124u)=6.0f;
    *(volatile float *)(ctx+0xC0u)=-6.0f;
    /* MP343830 target callback is absent. Null uses the retained geometric
     * aim/collision query; team-aware auto-targeting is not yet restored. */
    *(volatile uintptr_t *)(ctx+0xE4u)=0;
    for(i=0;i<2u;++i) {
        uintptr_t joint=t->pvar+0xD0u+i*0x80u;
        *(volatile float *)(joint+0x70u)=1.0f;
    }
    *(volatile int *)(t->pvar+0x1F4u)=-1;
    *(volatile int *)(t->pvar+0x1F0u)=0;
    arena_turret_ticks=0;t->cooldown=t->barrel=0;
    ((void(*)(uintptr_t,int,int))((rc3_base+0x0018189Cu)|1u))(t->moby,2,-1);
    arena_turret_pose(t);
    arena_turret_log("MP turret: native state31 and original aim camera mounted.\n");
    return 1;
}
/* Original PS3 40B84..40D78 primary sight, retained display queue124CF8
 * ==810DB2A4; native renderer already consumes it at810E5F52. The ordinary
 * sight is centered. Projected lock-on sight needs a validated target feed. */
static void arena_turret_reticle(ArenaTurret *t) {
    typedef void (*QueueFn)(int,uintptr_t,uint32_t,const float *,int,int,int,
                           float,float,float,float,float,float,float);
    uintptr_t map=*(volatile uintptr_t *)(rc3_base+0x00B5FC74u);
    uintptr_t textures=*(volatile uintptr_t *)(rc3_base+0x00B5943Cu);
    int count=*(volatile int *)(rc3_base+0x009D6200u),index;
    float focus=*(volatile float *)(t->pvar+0x2B0u);
    if(!arena_turret_active() || !arena_turret_valid(t) ||
       *(volatile int *)(t->pvar+0x1FCu)!=0 || count<0 || count>=14 ||
       !arena_siege_pointer(map,0x88u) || !(focus>=-1.01f && focus<=1.01f))return;
    index=*(volatile int *)(map+0x21u*4u);
    if(index<0 || index>=1024 || !arena_siege_pointer(textures,(unsigned int)(index+1)*0x74u))return;
    ((QueueFn)((rc3_base+0x000DB2A4u)|1u))(0,t->moby,
        __builtin_fabsf(focus)<0.9f?0x600FFF0Fu:0x600F0FFFu,
        0,0x21,-1,4,1.0f,0.0f,90.0f,0.5f,0.5f,40.0f,40.0f);
}

static void arena_turret_fire(ArenaTurret *t,uintptr_t pad,float ticks) {
    float matrix[16] __attribute__((aligned(16))),velocity[4],length=0.0f,dot=0.0f,speed;
    uintptr_t cls;unsigned int i;
    if(t->cooldown) { --t->cooldown;return; }
    if(!(*(volatile uint32_t *)(pad+0xA0u)&0xA8u))return;
    cls=arena_turret_class(0xEA7u);
    /* Actual level44 EA7 is a primary model with mesh+0 and no collision
     * resource+10. Native registry810A0090 binds its wrapper812CA4A8. */
    unsigned int shot_slot=*(volatile uint8_t *)(rc3_base+0x00B8AF90u+0xEA7u);
    if(!cls || !arena_siege_pointer(*(volatile uintptr_t *)cls,4u) ||
       *(volatile uintptr_t *)(rc3_base+0x00B8A900u+shot_slot*4u)!=((rc3_base+0x002CA4A8u)|1u)) {
        if(arena_turret_logs<24u) {
            unsigned int slot=*(volatile uint8_t *)(rc3_base+0x00B8AF90u+0xEA7u);
            uintptr_t raw=0,mesh=0,collision=0,callback=0,supplement=0;
            unsigned int bound=0xFFFFu;
            char line[256];
            if(slot!=255u) {
                bound=*(volatile uint16_t *)(rc3_base+0x00B8ADB0u+slot*2u);
                raw=*(volatile uintptr_t *)(rc3_base+0x00B8A540u+slot*4u);
                callback=*(volatile uintptr_t *)(rc3_base+0x00B8A900u+slot*4u);
                if(slot<*(volatile unsigned int *)(rc3_base+0x00B8D214u))
                    supplement=*(volatile uintptr_t *)(rc3_base+0x00B8CF94u+slot*4u);
                if(arena_siege_pointer(raw,0x48u)) {
                    mesh=*(volatile uintptr_t *)raw;
                    collision=*(volatile uintptr_t *)(raw+0x10u);
                }
            }
            snprintf(line,sizeof(line),"MP turret: EA7 rejected slot%02X bound%04X descriptor%08X mesh%08X collision%08X callback%08X supplemental%08X count%u.\n",
                slot,bound,(unsigned int)raw,(unsigned int)mesh,(unsigned int)collision,
                (unsigned int)callback,(unsigned int)supplement,
                *(volatile unsigned int *)(rc3_base+0x00B8D214u));
            arena_turret_log(line);
        }
        return;
    }
    ((void(*)(uintptr_t,int,float *))((rc3_base+0x0017A414u)|1u))(t->moby,(int)t->barrel,matrix);
    speed=75.0f**(volatile float *)(rc3_base+0x008155B8u);
    for(i=0;i<3u;++i) {
        if(!arena_turret_finite(matrix[12u+i]))return;
        velocity[i]=*(volatile float *)(t->pvar+0x310u+i*4u)-matrix[12u+i];
        if(!arena_turret_finite(velocity[i]))return;
        dot+=velocity[i]*matrix[i];length+=velocity[i]*velocity[i];
    }
    if(dot<=0.0f) {
        length=0.0f;
        for(i=0;i<3u;++i) { velocity[i]=*(volatile float *)(t->pvar+0x200u+i*4u);length+=velocity[i]*velocity[i]; }
    }
    if(!(length>0.000001f && length<10000000.0f))return;
    length=__builtin_sqrtf(length);
    for(i=0;i<3u;++i)velocity[i]*=speed/length;
    velocity[3]=0.0f;
    uintptr_t shot=((uintptr_t(*)(uintptr_t,float *,float *,int,int,int,int,float))((rc3_base+0x002CA942u)|1u))(
        t->moby,velocity,matrix+12,0,-1,1,(int)(local_team_index&1u),3.0f);
    if(arena_turret_shot_logs++<8u) {
        unsigned int shot_class=0xFFFFu;char line[320];
        /* Native allocated projectiles use the dynamic pool, outside authored
         * static Mobyspan. Validate the returned object and exact live model. */
        if(!(shot&15u) && arena_siege_pointer(shot,0x100u) &&
           *(volatile uintptr_t *)(shot+0x24u)==cls)
            shot_class=*(volatile uint16_t *)(shot+0xAAu);
        snprintf(line,sizeof(line),"MP turret shot: result%08X class%04X barrel%u start%.3f,%.3f,%.3f velocity%.3f,%.3f,%.3f aim%.3f,%.3f,%.3f yaw%.4f pitch%.4f.\n",
            (unsigned int)shot,shot_class,t->barrel,matrix[12],matrix[13],matrix[14],
            velocity[0],velocity[1],velocity[2],
            *(volatile float *)(t->pvar+0x310u),*(volatile float *)(t->pvar+0x314u),
            *(volatile float *)(t->pvar+0x318u),*(volatile float *)(t->pvar+0x240u),
            *(volatile float *)(t->pvar+0x260u));
        append_log(line);
    }
    t->barrel^=1u;t->cooldown=(unsigned int)(8.5f*ticks);
}
static void __attribute__((unused)) arena_turrets_service(void) {
    uintptr_t hero,start,end,pad;unsigned int i,frame;float dt,dt2,ticks;
    if(!rc3_base || arena_match_phase!=ARENA_PHASE_RUNNING || arena_target_level!=44)return;
    if(arena_turret_selected>=0 && arena_turret_chain())hero=arena_turret_hero;
    else if(!arena_owner_chain_valid(0,&hero))return;
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(!arena_siege_pointer(start,0x100u)||end<=start||end-start>0x400000u||((end-start)&255u))return;
    if(arena_turret_code!=rc3_base || arena_turret_span!=start || arena_turret_hero!=hero) {
        arena_turrets_release();arena_turret_code=rc3_base;arena_turret_span=start;arena_turret_hero=hero;
    }
    if(!arena_turret_scene())return;
    frame=*(volatile unsigned int *)(rc3_base+0x00B539F8u);
    if(frame==arena_turret_frame)return;
    arena_turret_frame=frame;
    dt=*(volatile float *)(rc3_base+0x008155B8u);dt2=*(volatile float *)(rc3_base+0x008155BCu);
    ticks=*(volatile float *)(rc3_base+0x008155B4u);
    if(!(dt>0.0f&&dt<.1f&&dt2>0.0f&&dt2<.01f&&ticks>0.0f&&ticks<10.0f))return;
    for(i=0;i<2u;++i) {
        ArenaTurret *t=&arena_turrets[i];uintptr_t m=arena_siege_index(start,end,185u+i,0x10C2u);
        if(!m)return;
        if(t->moby && (m!=t->moby || *(volatile uintptr_t *)(m+0x68u)!=t->pvar))return;
        t->moby=m;t->pvar=*(volatile uintptr_t *)(m+0x68u);
        if(!arena_turret_valid(t))continue;
        if(!t->initialized) {
            if(*(volatile uint8_t *)(m+0x20u)!=0u)continue;
            t->home_z=*(volatile float *)(m+0x18u);
            *(volatile float *)(t->pvar+0x70u)=50.0f;
            *(volatile uint16_t *)(t->pvar+0x74u)=50u;
            *(volatile uint8_t *)(t->pvar+0x7Eu)=3u;
            *(volatile float *)(t->pvar+0x80u)=2.0f;
            *(volatile uint16_t *)(m+0x34u)|=0x5020u;
            *(volatile float *)(m+0x18u)=t->home_z-1.0f;
            ((void(*)(uintptr_t,int,int))((rc3_base+0x0018189Cu)|1u))(m,1,-1);
            t->initialized=1;
            arena_turret_log("MP turret: original50HP/lowered idle initialized.\n");
        }
        /* PS3 40700..40764 only lowers idle1/5 outside the .01 tolerance.
         * Rising2 uses6 at4079C; steady occupied4 does not run this solver.
         * Empty10C2 does not track a nearest player's yaw in the original. */
        unsigned int state=*(volatile uint8_t *)(m+0x20u);
        int rising=arena_turret_selected==(int)i && state==2u;
        int lowering=arena_turret_selected!=(int)i && (state==1u || state==5u) &&
            __builtin_fabsf(*(volatile float *)(m+0x18u)-t->home_z+1.0f)>0.01f;
        if(rising || lowering) {
            float rate=rising?6.0f:2.0f;
            ((void(*)(float *,float *,float,float,float,float))((rc3_base+0x0018C16Eu)|1u))(
                (float *)(m+0x18u),&t->rise_speed,
                t->home_z-(rising?0.0f:1.0f),rate*dt2,rate*dt2,rate*dt);
        }
    }
    pad=*(volatile uintptr_t *)(rc3_base+0x00815590u);
    if(!arena_siege_pointer(pad,0xA8u))return;
    if(arena_turret_selected>=0) {
        ArenaTurret *t=&arena_turrets[arena_turret_selected];float position[4],zero[4]={0,0,0,0};
        if(!arena_turret_active() || !arena_turret_valid(t) ||
           *(volatile int *)(rc3_base+0x00A0F700u)<=0) { arena_turret_unmount(0);return; }
        if(arena_local_ui_blocks_input())return;
        if(++arena_turret_ticks>(unsigned int)(30.5f*ticks) &&
           (*(volatile uint32_t *)(pad+0xA4u)&0x10u)) { arena_turret_unmount(1);return; }
        arena_turret_point(t->moby,0.0f,0.0f,4.5f,position);
        ((void(*)(uintptr_t,uintptr_t,float *,float *,float *,int,float))((rc3_base+0x000FA7BEu)|1u))(
            t->pvar+0x200u,pad,position,zero,position,0,1.0f);
        ((void(*)(uintptr_t,int))((rc3_base+0x000FBA10u)|1u))(t->pvar+0x200u,0);
        if(*(volatile uint32_t *)(pad+0xA4u)&4u)
            *(volatile int *)(t->pvar+0x1F0u)^=1;
        /* PS3 3FE58/3FF7C: original zoom edge and63.6/30-degree FOV. */
        ((void(*)(int,int,int,float,float,float,float))((rc3_base+0x000D554Au)|1u))(
            0,0,0,*(volatile int *)(t->pvar+0x1F0u)?0.523598776f:1.11002934f,
            0.005f,0.2f,0.0f);
        ((void(*)(uintptr_t))((rc3_base+0x002ED9DEu)|1u))(t->moby);
        arena_turret_fire(t,pad,ticks);arena_turret_pose(t);arena_turret_reticle(t);
        /* Original4097C..409A4 enters steady4 after the rising2 frame's
         * aim/fire/seat work, comparing remaining height with native speed. */
        if(*(volatile uint8_t *)(t->moby+0x20u)==2u &&
           __builtin_fabsf(*(volatile float *)(t->moby+0x18u)-t->home_z)<=t->rise_speed)
            ((void(*)(uintptr_t,int,int))((rc3_base+0x0018189Cu)|1u))(t->moby,4,-1);
    } else if(!arena_vehicle_active() && !arena_local_ui_blocks_input() &&
              (*(volatile uint32_t *)(pad+0xA4u)&0x10u)) {
        int near=arena_turret_near_interaction(hero);
        if(near>0)arena_turret_mount((unsigned int)near-1u);
    }
}
