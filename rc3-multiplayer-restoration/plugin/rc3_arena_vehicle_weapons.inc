/* Hovership native15A5 firing and owned single-view detonation.
 * PS3 2D3C0 consumption + Vita812DE81E/8131D0C0. No global MP spoof. */
typedef struct {
    uintptr_t moby,pvar,ship;
    unsigned int born_frame,updates;
    float muzzle[3];
} ArenaVehicleShot;
static ArenaVehicleShot arena_vehicle_shots[64];
static ArenaVehicleShot *arena_vehicle_updating_shot;
static uintptr_t arena_vehicle_firing_ship;
static tai_hook_ref_t arena_vehicle_shot_ref,arena_vehicle_blast_ref,arena_vehicle_shot_update_ref;
static SceUID arena_vehicle_shot_uid=-1,arena_vehicle_blast_uid=-1,arena_vehicle_shot_update_uid=-1;
static unsigned int arena_vehicle_shot_logs,arena_vehicle_blast_logs,arena_vehicle_weapon_probe;
static unsigned int arena_vehicle_ammo_logs,arena_vehicle_ammo_release_logs;
static int arena_vehicle_weapon_held;

static uintptr_t arena_vehicle_projectile_class(void) {
    unsigned int slot=*(volatile uint8_t *)(rc3_base+0x00B8AF90u+0x15A5u);
    uintptr_t descriptor;
    if(slot==255u || slot>=*(volatile unsigned int *)(rc3_base+ARENA_CLASS_COUNT_OFFSET) ||
       *(volatile uint16_t *)(rc3_base+0x00B8ADB0u+slot*2u)!=0x15A5u ||
       *(volatile uintptr_t *)(rc3_base+0x00B8A900u+slot*4u)!=((rc3_base+0x0031D94Cu)|1u))return 0;
    descriptor=*(volatile uintptr_t *)(rc3_base+0x00B8A540u+slot*4u);
    return arena_siege_pointer(descriptor,0x48u) &&
        arena_siege_pointer(*(volatile uintptr_t *)descriptor,4u)?descriptor:0;
}
static int arena_vehicle_shot_valid(ArenaVehicleShot *shot) {
    unsigned int i;
    if(!arena_vehicle_world(0) || !shot->moby || (shot->moby&15u) ||
       !arena_siege_pointer(shot->moby,0x100u) ||
       *(volatile uint16_t *)(shot->moby+0xAAu)!=0x15A5u ||
       *(volatile uint8_t *)(shot->moby+0x20u)>=0x80u ||
       *(volatile uintptr_t *)(shot->moby+0x68u)!=shot->pvar ||
       !arena_siege_pointer(shot->pvar,0x80u) ||
       *(volatile uintptr_t *)(shot->pvar+0x30u)!=shot->ship)return 0;
    for(i=0;i<2u;++i)if(shot->ship==arena_vehicles[i].moby &&
        *(volatile uint16_t *)(shot->ship+0xAAu)==0x107Eu &&
        *(volatile uintptr_t *)(shot->ship+0x68u)==arena_vehicles[i].pvar)return 1;
    return 0;
}
static uintptr_t arena_vehicle_shot_hook(uintptr_t ship,const float *muzzle,
        const float *target,int target_id,int flags,float yaw,float pitch,
        float inherited_speed,float damage) {
    typedef uintptr_t (*Fn)(uintptr_t,const float *,const float *,int,int,float,float,float,float);
    struct _tai_hook_user *current=(struct _tai_hook_user *)arena_vehicle_shot_ref;
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    Fn function=(Fn)(next?next->func:current->old);
    uintptr_t result=function(ship,muzzle,target,target_id,flags,yaw,pitch,inherited_speed,damage);
    if(ship==arena_vehicle_firing_ship && ship && arena_vehicle_world(0) &&
       !(result&15u) && arena_siege_pointer(result,0x100u) &&
       *(volatile uint16_t *)(result+0xAAu)==0x15A5u) {
        ArenaVehicleShot shot={.moby=result,.pvar=*(volatile uintptr_t *)(result+0x68u),.ship=ship};
        if(arena_vehicle_shot_valid(&shot)) {
            unsigned int i,free_slot=64u;
            for(i=0;i<64u;++i) {
                if(arena_vehicle_shots[i].moby==result) { free_slot=i;break; }
                if(free_slot==64u && !arena_vehicle_shot_valid(&arena_vehicle_shots[i]))free_slot=i;
            }
            shot.born_frame=*(volatile unsigned int *)(rc3_base+0x00B539F8u);
            for(i=0;i<3u;++i)shot.muzzle[i]=muzzle[i];
            if(free_slot<64u)arena_vehicle_shots[free_slot]=shot;
            if(arena_vehicle_shot_logs++<8u) {
                char line[352];
                snprintf(line,sizeof(line),"MP Hovership shot: moby%08X class15A5 owner%08X tracked%u muzzle%.3f,%.3f,%.3f target%.3f,%.3f,%.3f yaw%.4f pitch%.4f inheritedSpeed%.3f nativeSpeedLimit%.3f damage%.1f.\n",
                    (unsigned int)result,(unsigned int)ship,free_slot<64u,
                    muzzle[0],muzzle[1],muzzle[2],target[0],target[1],target[2],
                    yaw,pitch,inherited_speed,*(volatile float *)(rc3_base+0x0107B228u),damage);
                append_log(line);
            }
        }
    }
    return result;
}

static void arena_vehicle_shot_update_hook(uintptr_t projectile) {
    typedef void (*Fn)(uintptr_t);
    struct _tai_hook_user *current=(struct _tai_hook_user *)arena_vehicle_shot_update_ref;
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    Fn function=(Fn)(next?next->func:current->old);
    ArenaVehicleShot *previous=arena_vehicle_updating_shot;unsigned int i;
    arena_vehicle_updating_shot=0;
    for(i=0;i<64u;++i)if(arena_vehicle_shots[i].moby==projectile &&
        arena_vehicle_shot_valid(&arena_vehicle_shots[i])) {
        arena_vehicle_updating_shot=&arena_vehicle_shots[i];
        ++arena_vehicle_updating_shot->updates;break;
    }
    function(projectile);
    arena_vehicle_updating_shot=previous;
}

static void arena_vehicle_blast_hook(uintptr_t moby,const float *impact,
                                     const float *position,float radius,float damage) {
    typedef void (*Fn)(uintptr_t,const float *,const float *,float,float);
    typedef int (*VisibleFn)(const float *,float);
    typedef void (*EffectFn)(uintptr_t,const float *,const float *,int,int,int,int,
                            int,int,int,int,int,float,float,float,float,float,float,float);
    struct _tai_hook_user *current=(struct _tai_hook_user *)arena_vehicle_blast_ref;
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    Fn function=(Fn)(next?next->func:current->old);
    unsigned int i;ArenaVehicleShot *owned=arena_vehicle_updating_shot;
    /* E2C6 loads r0=pvar30 (ship), retained unchanged until E33A's blast.
     * Prove the tracked projectile through the synchronous native update,
     * never mistake the effect's ship source for the projectile itself. */
    if(!owned || moby!=owned->ship || !arena_vehicle_shot_valid(owned)) {
        function(moby,impact,position,radius,damage);return;
    }
    /* Capture the actual native hit before effect/visibility calls can reuse
     * the global collision result. Diagnostic data never changes the shot. */
    uintptr_t hit_moby=*(volatile uintptr_t *)(rc3_base+0x00B53E98u);
    int hit_world=*(volatile int *)(rc3_base+0x00B53E9Cu);
    /* Native MP detonation has no tail work after the omitted effect branch.
     * Preserve its impact vector and original ship source. */
    const float *point=position?position:(const float *)(moby+0x10u);
    float sphere[4] __attribute__((aligned(16))),distance2=0.0f;
    uintptr_t view=*(volatile uintptr_t *)(rc3_base+0x007FBC74u);
    if(!arena_siege_pointer(view,0x220u) || !arena_siege_pointer((uintptr_t)point,16u) ||
       !arena_siege_pointer((uintptr_t)impact,16u) || !(radius>=0.0f && radius<=64.0f) ||
       !(damage>=0.0f && damage<=1000.0f))return;
    for(i=0;i<3u;++i) {
        float camera=*(volatile float *)(rc3_base+0x009D4F60u+i*4u);
        if(!arena_vehicle_finite(point[i]) || !arena_vehicle_finite(camera) ||
           !arena_vehicle_finite(impact[i]))return;
        sphere[i]=point[i];distance2+=(point[i]-camera)*(point[i]-camera);
    }
    sphere[3]=radius;
    if(((VisibleFn)((rc3_base+0x00022DF8u)|1u))(sphere,128.0f)<0) {
        if(arena_vehicle_blast_logs++<8u)
            append_log("MP Hovership detonation: tracked native15A5 impact rejected by original local-view visibility.\n");
        return;
    }
    /* 811B1A84..C8 gives squared camera distance. 8131D124..15C selects
     * exact particle budgets from the float-bit thresholds64 and32. */
    int sparks=10,fragments=3,trails=9;
    if(distance2>64.0f) { sparks=0;fragments=trails=1; }
    else if(distance2>32.0f) { sparks=5;trails=1; }
    ((EffectFn)((rc3_base+0x00190606u)|1u))(moby,impact,point,sparks,fragments,trails,
        0,1,1,-1,0,0x01010001,radius,damage,4.0f,2.0f,9.0f,1.0f,15.0f);
    if(arena_vehicle_blast_logs++<8u) {
        char line[384];
        snprintf(line,sizeof(line),"MP Hovership detonation: owned15A5%08X sourceShip%08X native effects/radius damage radius%.2f damage%.1f age%u updates%u muzzle%.3f,%.3f,%.3f point%.3f,%.3f,%.3f hitMoby%08X world%d; target injury unverified.\n",
            (unsigned int)owned->moby,(unsigned int)moby,radius,damage,
            *(volatile unsigned int *)(rc3_base+0x00B539F8u)-owned->born_frame,owned->updates,
            owned->muzzle[0],owned->muzzle[1],owned->muzzle[2],point[0],point[1],point[2],
            (unsigned int)hit_moby,hit_world);append_log(line);
    }
}

static void arena_vehicle_weapons_release(void) {
    arena_vehicle_firing_ship=0;
    arena_vehicle_updating_shot=0;
    if(arena_vehicle_shot_update_uid>=0)taiHookRelease(arena_vehicle_shot_update_uid,arena_vehicle_shot_update_ref);
    if(arena_vehicle_shot_uid>=0)taiHookRelease(arena_vehicle_shot_uid,arena_vehicle_shot_ref);
    if(arena_vehicle_blast_uid>=0)taiHookRelease(arena_vehicle_blast_uid,arena_vehicle_blast_ref);
    arena_vehicle_shot_uid=arena_vehicle_blast_uid=arena_vehicle_shot_update_uid=-1;
    arena_vehicle_shot_ref=arena_vehicle_blast_ref=arena_vehicle_shot_update_ref=0;
    arena_vehicle_shot_logs=arena_vehicle_blast_logs=arena_vehicle_weapon_probe=0;
    arena_vehicle_ammo_logs=arena_vehicle_ammo_release_logs=0;arena_vehicle_weapon_held=0;
    memset(arena_vehicle_shots,0,sizeof(arena_vehicle_shots));
}
static int arena_vehicle_weapons_ready(void) {
    static const uint8_t ctor_sig[8]={0x2D,0xE9,0xF0,0x4F,0x2D,0xED,0x04,0x8A};
    static const uint8_t blast_sig[8]={0x2D,0xE9,0xF0,0x49,0x2D,0xED,0x02,0x8A};
    static const uint8_t update_sig[8]={0x2D,0xE9,0xF0,0x4F,0xC3,0xB0,0xEB,0x46};
    if(arena_vehicle_shot_uid==-1 && arena_vehicle_blast_uid==-1) {
        if(memcmp((const void *)(rc3_base+0x0031D2C4u),ctor_sig,8u) ||
           memcmp((const void *)(rc3_base+0x0031D0C0u),blast_sig,8u) ||
           memcmp((const void *)(rc3_base+0x0031D94Cu),update_sig,8u)) {
            arena_vehicle_shot_uid=arena_vehicle_blast_uid=arena_vehicle_shot_update_uid=-2;
            append_log("MP Hovership weapons: native signature rejected.\n");return 0;
        }
        arena_vehicle_shot_uid=taiHookFunctionOffset(&arena_vehicle_shot_ref,
            rc3_modid,0,0x0031D2C4u,1,arena_vehicle_shot_hook);
        arena_vehicle_blast_uid=taiHookFunctionOffset(&arena_vehicle_blast_ref,
            rc3_modid,0,0x0031D0C0u,1,arena_vehicle_blast_hook);
        arena_vehicle_shot_update_uid=taiHookFunctionOffset(&arena_vehicle_shot_update_ref,
            rc3_modid,0,0x0031D94Cu,1,arena_vehicle_shot_update_hook);
        if(arena_vehicle_shot_uid<0 || arena_vehicle_blast_uid<0 || arena_vehicle_shot_update_uid<0) {
            arena_vehicle_weapons_release();arena_vehicle_shot_uid=arena_vehicle_blast_uid=arena_vehicle_shot_update_uid=-2;
            append_log("MP Hovership weapons: hooks unavailable; firing disabled.\n");return 0;
        }
        append_log("MP Hovership weapons: owned native shot/detonation hooks ready.\n");
    }
    return arena_vehicle_shot_uid>=0 && arena_vehicle_blast_uid>=0 && arena_vehicle_shot_update_uid>=0;
}
static void arena_vehicle_weapons_frame(ArenaVehicle *v,uintptr_t pad) {
    uintptr_t map,descriptor;int index,ammo,age,cooldown,fire;
    if(!arena_vehicle_active() || !arena_vehicle_valid(v) ||
       !arena_vehicle_weapons_ready())return;
    descriptor=arena_vehicle_projectile_class();
    if(arena_vehicle_weapon_probe++==0u) {
        unsigned int slot=*(volatile uint8_t *)(rc3_base+0x00B8AF90u+0x15A5u);
        char line[192];
        snprintf(line,sizeof(line),"MP Hovership weapons: classslot%02X descriptor%08X ammo%d cooldown%d age%d.\n",
            slot,(unsigned int)descriptor,*(volatile int *)(v->pvar+0x3D4u),
            *(volatile int16_t *)(v->pvar+0x37Eu),*(volatile int *)(v->pvar+0x3E4u));
        append_log(line);
    }
    if(!descriptor)return;
    map=*(volatile uintptr_t *)(rc3_base+0x00B5FC74u);
    if(!arena_siege_pointer(map,0x90u))return;
    index=*(volatile int *)(map+0x23u*4u);
    if(index<0 || index>=1024 || !arena_siege_pointer(
        *(volatile uintptr_t *)(rc3_base+0x00B5943Cu),(unsigned int)(index+1)*0x74u))return;
    ammo=*(volatile int *)(v->pvar+0x3D4u);age=*(volatile int *)(v->pvar+0x3E4u);
    cooldown=*(volatile int16_t *)(v->pvar+0x37Eu);
    if(ammo<0 || ammo>8 || age<0 || age>10 || cooldown<0 || cooldown>1024)return;
    fire=cooldown==0 && ammo>0 && age>=2 && (*(volatile uint32_t *)(pad+0xA0u)&0x28u);
    arena_vehicle_firing_ship=v->moby;
    ((void(*)(uintptr_t))((rc3_base+0x002DE81Eu)|1u))(v->moby);
    arena_vehicle_firing_ship=0;
    /* PS32D5A8..C8 consumes one magazine unit at admitted MP fire, even if
     * allocation fails. Retained Vita omits that decrement. UnlimitedAmmo is
     * currently fixed OFF in the supported staging rules. Native regen stays. */
    if(fire && *(volatile int *)(v->pvar+0x3D4u)==ammo)
        *(volatile int *)(v->pvar+0x3D4u)=ammo-1;
    {
        int held=(*(volatile uint32_t *)(pad+0xA0u)&0x28u)!=0;
        int log_ammo=fire?(arena_vehicle_ammo_logs++<12u):
            (arena_vehicle_weapon_held && !held && arena_vehicle_ammo_release_logs++<4u);
        if(log_ammo) {
            char line[192];
            snprintf(line,sizeof(line),"MP Hovership ammo %s: before%d after%d cooldown%d regen%d age%d.\n",
                fire?"shot":"release",ammo,*(volatile int *)(v->pvar+0x3D4u),
                *(volatile int16_t *)(v->pvar+0x37Eu),*(volatile int *)(v->pvar+0x3D8u),
                *(volatile int *)(v->pvar+0x3E4u));append_log(line);
        }
        arena_vehicle_weapon_held=held;
    }
}
