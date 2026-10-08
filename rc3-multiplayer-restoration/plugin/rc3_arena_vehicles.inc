/* Metropolis107E Hovership: retained flight/attachment, bounded local owner.
 * See vehicles.md for restored camera, flight, fire and occupancy color;
 * the stripped network vehicle manager is never fabricated. */
#define RC3_ARENA_VEHICLES_AVAILABLE 1
#include "rc3_arena_vehicle_camera_clone.inc"
typedef struct {
    uintptr_t moby,pvar;
    uint32_t installed_color;
    unsigned int color_owned;
    unsigned int lifecycle_ready,spawn_timer,spawn_logs,passive_ticks;
    int capture_team,fixed_team;
    float home[4],home_orientation[4];
} ArenaVehicle;
static ArenaVehicle arena_vehicles[2];
static uintptr_t arena_vehicle_span,arena_vehicle_code,arena_vehicle_hero;
static uintptr_t arena_vehicle_sync;
static uintptr_t arena_vehicle_passive_sync;
static int arena_vehicle_selected=-1;
static unsigned int arena_vehicle_frame=0xFFFFFFFFu,arena_vehicle_ticks;
static unsigned int arena_vehicle_logs;
static unsigned int arena_vehicle_service_ticks;
static unsigned int arena_vehicle_admission_logs;
static uint32_t arena_vehicle_saved_render,arena_vehicle_saved_stance;
static int16_t arena_vehicle_saved_seat;
static tai_hook_ref_t arena_vehicle_collision_ref;
static SceUID arena_vehicle_collision_uid=-1;
static tai_hook_ref_t arena_vehicle_camera_ref;
static SceUID arena_vehicle_camera_uid=-1;
static unsigned int arena_vehicle_camera_logs,arena_vehicle_camera_reject_logs;

static int arena_vehicle_finite(float f) { return f>-4096.0f && f<4096.0f; }

static int arena_vehicle_world(uintptr_t *hero_out) {
    uintptr_t hero,start,end;
    if(!rc3_base || rc3_base!=arena_vehicle_code ||
       arena_match_phase!=ARENA_PHASE_RUNNING || arena_target_level!=44 ||
       *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)!=0 ||
       !arena_owner_chain_valid(0,&hero) || hero!=arena_vehicle_hero)return 0;
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(start!=arena_vehicle_span || !arena_siege_pointer(start,0x100u) ||
       end<=start || end-start>0x400000u || ((end-start)&0xFFu))return 0;
    if(hero_out)*hero_out=hero;
    return 1;
}

static int arena_vehicle_valid_mode(ArenaVehicle *v,int validation_mode) {
    uintptr_t start,end,cls,cuboids;unsigned int i;
    if(!arena_vehicle_world(0))return 0;
    start=arena_vehicle_span;
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(v->moby<start || v->moby>=end || ((v->moby-start)&0xFFu) ||
       *(volatile uint16_t *)(v->moby+0xAAu)!=0x107Eu ||
       *(volatile uintptr_t *)(v->moby+0x68u)!=v->pvar ||
       !arena_siege_pointer(v->pvar,0x450u) ||
       *(volatile uint8_t *)(v->moby+0x20u)>=0x80u ||
       (*(volatile uint8_t *)(v->moby+0xBCu)>=7u &&
        !(validation_mode==2 && *(volatile uint8_t *)(v->moby+0xBCu)<=8u)) ||
       *(volatile uintptr_t *)(v->moby+0x64u)!=((rc3_base+0x002E21AEu)|1u) ||
       *(volatile int *)(v->pvar+0x3BCu)!=1 ||
       *(volatile int *)(v->pvar+0x3ECu)!=20 ||
       *(volatile int *)(v->pvar+0x43Cu)!=-1)return 0;
    cls=*(volatile uintptr_t *)(v->moby+0x24u);
    if(!arena_siege_pointer(cls,0x48u) || !*(volatile uintptr_t *)(cls+0x10u) ||
       (*(volatile uintptr_t *)(v->moby+0x98u)!=*(volatile uintptr_t *)(cls+0x10u) &&
        !(validation_mode && !*(volatile uintptr_t *)(v->moby+0x98u))))return 0;
    for(i=6;i<=8;++i)if(!arena_wrench_joint_available(cls,i))return 0;
    cuboids=*(volatile uintptr_t *)(rc3_base+0x009D49A8u);
    if(!arena_siege_pointer(cuboids,21u*0x80u))return 0;
    for(i=0;i<18u;++i) {
        int index=*(volatile int *)(v->pvar+0x308u+i*4u);
        if(index!=(i<6u?(int)(69u+i):-1))return 0;
        if(index>=0) {
            uintptr_t barrier=start+(unsigned int)index*0x100u,bc;
            if(barrier>=end)return 0;
            bc=*(volatile uintptr_t *)(barrier+0x24u);
            if(!arena_siege_pointer(bc,0x14u) || !*(volatile uintptr_t *)(bc+0x10u))return 0;
        }
    }
    for(i=0;i<3u;++i) {
        float p=*(volatile float *)(v->moby+0x10u+i*4u);
        float speed=*(volatile float *)(v->pvar+0x290u+i*4u);
        if(!arena_vehicle_finite(p) || !(speed>-100.0f && speed<100.0f))return 0;
    }
    return *(volatile float *)(v->pvar+0x300u)==390.0f &&
           *(volatile float *)(v->pvar+0x304u)==320.0f;
}

static int arena_vehicle_valid(ArenaVehicle *v) { return arena_vehicle_valid_mode(v,0); }

/* PS3 shared manager381CD8..381FD8: occupied107E uses the driver's
 * team RGB; this authored non-fixed-team vehicle becomes neutral when empty.
 * Native810B42F0 preserves Moby38 lowword and updates only its RGB highword. */
static void arena_vehicle_hull_color(ArenaVehicle *v,int occupied,const char *stage) {
    uintptr_t end;unsigned int red,green,blue;uint32_t before,after;
    char line[192];
    if(!rc3_base || rc3_base!=arena_vehicle_code ||
       *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)!=arena_vehicle_span)return;
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(!arena_siege_pointer(arena_vehicle_span,0x100u) || end<=arena_vehicle_span ||
       end-arena_vehicle_span>0x400000u || ((end-arena_vehicle_span)&0xFFu) ||
       v->moby<arena_vehicle_span || v->moby>=end ||
       ((v->moby-arena_vehicle_span)&0xFFu) ||
       *(volatile uint16_t *)(v->moby+0xAAu)!=0x107Eu ||
       *(volatile uintptr_t *)(v->moby+0x68u)!=v->pvar ||
       !arena_siege_pointer(v->pvar,0x450u) ||
       *(volatile uint8_t *)(v->moby+0x20u)>=0x80u ||
       *(volatile uintptr_t *)(v->moby+0x64u)!=((rc3_base+0x002E21AEu)|1u))return;
    before=*(volatile uint32_t *)(v->moby+0x3Cu);
    if(occupied) {
        int team;
        if(occupied==2) {
            if(!v->lifecycle_ready || !v->fixed_team ||
               v->capture_team<0 || v->capture_team>1 || !arena_vehicle_valid_mode(v,2))return;
            team=v->capture_team;
        } else {
            if(!arena_vehicle_active() || !arena_vehicle_valid(v) ||
               v!=&arena_vehicles[arena_vehicle_selected])return;
            team=(int)(local_team_index&1u);
        }
        if(team) { red=120u;green=15u;blue=0u; }
        else { red=green=60u;blue=100u; }
    } else {
        if(!v->color_owned || before!=v->installed_color) {
            v->color_owned=0;return;
        }
        red=green=blue=128u;
    }
    ((void(*)(uintptr_t,unsigned int,unsigned int,unsigned int))
        ((rc3_base+0x000B42F0u)|1u))(v->moby,red,green,blue);
    after=*(volatile uint32_t *)(v->moby+0x3Cu);
    v->installed_color=after;v->color_owned=occupied!=0;
    snprintf(line,sizeof(line),"MP Hovership hull %s: moby%08X team%d RGB%u,%u,%u original%08X current%08X.\n",
        stage,(unsigned int)v->moby,occupied==2?v->capture_team:(occupied?(int)(local_team_index&1u):-1),
        red,green,blue,(unsigned int)before,(unsigned int)after);
    append_log(line);
}

/* Private replacement for the absent1981/MP-manager link. Exact authored
 * node3->pad79->ship43 and node2->pad80->ship44; never infer from proximity. */
static uintptr_t arena_vehicle_capture_pad(unsigned int slot) {
    uintptr_t end,pad,pvar,node,np;
    unsigned int node_id=slot?92u:93u,pad_id=slot?80u:79u;
    if(slot>=2 || !arena_vehicle_world(0))return 0;
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    pad=arena_siege_index(arena_vehicle_span,end,pad_id,0x1981u);
    node=arena_siege_index(arena_vehicle_span,end,node_id,0x1A47u);
    if(!pad || !node)return 0;
    pvar=*(volatile uintptr_t *)(pad+0x68u);np=*(volatile uintptr_t *)(node+0x68u);
    if(!arena_siege_pointer(pvar,0x40u) || !arena_siege_pointer(np,0x40u) ||
       *(volatile int *)pvar!=-1 || *(volatile int *)(pvar+4u)!=(int)(43u+slot) ||
       *(volatile int *)(pvar+8u)!=-1 || *(volatile int *)np!=(int)pad_id)return 0;
    return pvar;
}
static int arena_vehicle_lifecycle_init(ArenaVehicle *v,unsigned int slot) {
    typedef int (*RayFn)(const float *,const float *,int,uintptr_t,int);
    float upper[4] __attribute__((aligned(16))),lower[4] __attribute__((aligned(16)));
    unsigned int j;char line[160];
    if(!arena_vehicle_valid(v) || !arena_vehicle_capture_pad(slot) ||
       *(volatile int *)(v->pvar+0x3D0u)!=0 ||
       *(volatile uint8_t *)(v->moby+0x95u)!=2u)return 0;
    for(j=0;j<4u;++j) {
        upper[j]=lower[j]=*(volatile float *)(v->pvar+0x400u+j*4u);
        v->home_orientation[j]=*(volatile float *)(v->pvar+0x410u+j*4u);
        if(!arena_vehicle_finite(upper[j]) || !arena_vehicle_finite(v->home_orientation[j]))return 0;
    }
    upper[2]+=10.0f;lower[2]-=10.0f;
    if(((RayFn)((rc3_base+0x00086A38u)|1u))(upper,lower,4,v->moby,0))
        for(j=0;j<4u;++j)lower[j]=*(volatile float *)(rc3_base+0x00B53EA0u+j*4u);
    for(j=0;j<4u;++j)if(!arena_vehicle_finite(lower[j]))return 0;
    lower[2]+=1.0f;
    for(j=0;j<4u;++j)v->home[j]=lower[j];
    v->capture_team=-1;v->fixed_team=0;v->spawn_timer=0;v->lifecycle_ready=1;
    *(volatile uint8_t *)(v->moby+0xBCu)=8u;
    *(volatile uintptr_t *)(v->moby+0x98u)=0;
    *(volatile uint16_t *)(v->moby+0x34u)|=0x41u;
    snprintf(line,sizeof(line),"MP Hovership%u: awaiting node%u capture; original ground home %.3f,%.3f,%.3f.\n",
        slot,slot?2u:3u,v->home[0],v->home[1],v->home[2]);append_log(line);
    return 1;
}
static void arena_vehicle_lifecycle_frame(ArenaVehicle *v,unsigned int slot) {
    typedef int (*RadiusFn)(const float *,int,uintptr_t,uintptr_t,float);
    uintptr_t pad,first;unsigned int j,state;int team,count;
    if(!v->lifecycle_ready && !arena_vehicle_lifecycle_init(v,slot))return;
    if(!arena_vehicle_valid_mode(v,2))return;
    pad=arena_vehicle_capture_pad(slot);if(!pad)return;
    state=*(volatile uint8_t *)(v->moby+0xBCu);
    if(*(volatile int16_t *)(pad+0xCu)==4) {
        team=*(volatile int16_t *)(pad+0xEu);
        if(team>=0 && team<=1 && arena_node_team(slot?2u:3u)==team) {
            float distance2=0.0f;
            for(j=0;j<3u;++j) {
                float d=v->home[j]-*(volatile float *)(v->moby+0x10u+j*4u);distance2+=d*d;
            }
            v->capture_team=team;
            if(distance2<0.2f || state==7u || state==8u)v->fixed_team=1;
            *(volatile int16_t *)(pad+0xCu)=0;
            if(state==8u) {
                *(volatile uint8_t *)(v->moby+0xBCu)=7u;v->spawn_timer=1;
                append_log("MP Hovership: exact native pad capture accepted; spawn waits for original clearance.\n");
                return;
            }
            if(v->fixed_team && arena_vehicle_selected!=(int)slot)arena_vehicle_hull_color(v,2,"capture");
        }
    }
    if(*(volatile uint8_t *)(v->moby+0xBCu)!=7u)return;
    if(v->spawn_timer && --v->spawn_timer)return;
    count=((RadiusFn)((rc3_base+0x0008B404u)|1u))(v->home,1,0,0,4.375f);
    first=count==1?*(volatile uintptr_t *)(rc3_base+0x00B57F40u):0;
    if(count!=0 && !(count==1 && arena_siege_pointer(first,0x100u) &&
                    *(volatile uint16_t *)(first+0xAAu)==0x1981u)) {
        if(v->spawn_logs++<3u)append_log("MP Hovership: original spawn sphere occupied; remaining hidden.\n");
        return;
    }
    for(j=0;j<4u;++j) {
        *(volatile float *)(v->moby+0x10u+j*4u)=v->home[j];
        *(volatile float *)(v->moby+0xF0u+j*4u)=v->home_orientation[j];
    }
    /* Original manager invokes its registered reset callback on actual spawn.
     * Retained MP initializer is safe here; never repeat it on ordinary ticks. */
    ((void(*)(uintptr_t))((rc3_base+0x002DF06Cu)|1u))(v->moby);
    *(volatile uint8_t *)(v->moby+0xA8u)=0xFFu;
    *(volatile uintptr_t *)(v->moby+0x98u)=*(volatile uintptr_t *)(*(volatile uintptr_t *)(v->moby+0x24u)+0x10u);
    *(volatile uint16_t *)(v->moby+0x34u)&=(uint16_t)~0x41u;
    *(volatile uint8_t *)(v->moby+0xBCu)=0;
    arena_vehicle_hull_color(v,2,"capture-spawn");
    append_log("MP Hovership: captured-node spawn completed through original clearance/reset.\n");
}

/* Only the synchronous plugin-owned drive call gets an empty MP occupant
 * list. All ordinary callers preserve their ABI and original return value. */
static int arena_vehicle_collision_hook(uintptr_t moby,int count) {
    typedef int (*Fn)(uintptr_t,int);
    struct _tai_hook_user *current=(struct _tai_hook_user *)arena_vehicle_collision_ref;
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    Fn function=(Fn)(next?next->func:current->old);
    if(arena_vehicle_passive_sync==moby && moby) {
        unsigned int i;
        for(i=0;i<2u;++i)if(arena_vehicles[i].moby==moby)break;
        if(i==2u || arena_vehicle_selected==(int)i || !arena_vehicles[i].lifecycle_ready ||
           !arena_vehicle_valid(&arena_vehicles[i]) ||
           *(volatile uint8_t *)(moby+0xBCu)!=0u ||
           *(volatile uintptr_t *)(rc3_base+0x00A0E890u)==moby)return 0;
        count=0;
    } else if(arena_vehicle_sync==moby && moby) {
        if(arena_vehicle_selected<0 || arena_vehicle_selected>=2 ||
           arena_vehicles[arena_vehicle_selected].moby!=moby ||
           !arena_vehicle_valid(&arena_vehicles[arena_vehicle_selected]) ||
           *(volatile int *)(rc3_base+0x00A0F474u)!=0x31 ||
           *(volatile uintptr_t *)(rc3_base+0x00A0E890u)!=moby)return 0;
        count=0;
    }
    return function(moby,count);
}

static int arena_vehicle_active(void) {
    return arena_vehicle_selected>=0 && arena_vehicle_selected<2 &&
        arena_vehicle_world(0) &&
        *(volatile int *)(rc3_base+0x00A0F474u)==0x31 &&
        *(volatile uintptr_t *)(rc3_base+0x00A0E890u)==
            arena_vehicles[arena_vehicle_selected].moby;
}

static int arena_vehicle_near_interaction(uintptr_t hero) {
    unsigned int i;
    if(arena_turret_active())return 0;
    if(arena_vehicle_active())return 1;
    if(arena_vehicle_collision_uid<0 || !arena_vehicle_world(0) ||
       hero!=arena_vehicle_hero || *(volatile int *)(rc3_base+0x00A0F700u)<=0 ||
       *(volatile int *)(rc3_base+0x00A0F474u)>2)return 0;
    for(i=0;i<2u;++i)if(arena_vehicles[i].lifecycle_ready &&
                            arena_vehicle_valid(&arena_vehicles[i])) {
        uintptr_t m=arena_vehicles[i].moby,p=arena_vehicles[i].pvar;
        unsigned int state=*(volatile uint8_t *)(m+0x95u);
        float d=0.0f,dz;unsigned int j;
        if((state!=2u && state!=3u) || !(*(volatile float *)(p+0x30u)>0.0f))continue;
        /* PS3380028..64: a captured, never-boarded ship is team-locked.
         * Original driver entry clears fixed-team400, allowing later steals. */
        if(arena_vehicles[i].fixed_team && arena_vehicles[i].capture_team!=(int)(local_team_index&1u))continue;
        dz=*(volatile float *)(hero+0x18u)-*(volatile float *)(m+0x18u);
        if(dz< -2.5f || dz>3.0f)continue;
        for(j=0;j<2u;++j) {
            float x=*(volatile float *)(hero+0x10u+j*4u)-*(volatile float *)(m+0x10u+j*4u);
            d+=x*x;
        }
        /* PS33800DC..124: normal Hovership08000000 flags use XY squared20,
         * with the separate vertical interval above, not the SP3D sphere. */
        if(d<20.0f)return (int)i+1;
    }
    return 0;
}

static int arena_vehicle_board_animation(uintptr_t hero) {
    uintptr_t cls=*(volatile uintptr_t *)(hero+0x24u),group,frame;
    unsigned int count;
    if(!arena_relocation_animation_valid(hero) ||
       !arena_siege_pointer(cls,0x80u))return 0;
    group=*(volatile uintptr_t *)(cls+0x48u+13u*4u);
    if(!arena_siege_pointer(group,0x20u))return 0;
    count=*(volatile uint8_t *)(group+0x10u);
    if(!count || !arena_siege_pointer(group,0x1Cu+count*4u))return 0;
    frame=*(volatile uintptr_t *)(group+0x1Cu);
    return arena_siege_pointer(frame,8u) &&
        *(volatile int16_t *)(frame+6u)>=0 && *(volatile int16_t *)(frame+6u)<95;
}

/* Read-only, bounded mount diagnostics: camera globals are the same view
 * position consumed by native812E27C8; no guessed camera structure fields. */
static void arena_vehicle_observe(const char *stage) {
    uintptr_t record,state=0,m; int kind=-999,flags=-999,first=-1; unsigned int i;
    char line[512];
    if(!arena_vehicle_world(0) || arena_vehicle_selected<0 || arena_vehicle_selected>=2)return;
    m=arena_vehicles[arena_vehicle_selected].moby;
    record=*(volatile uintptr_t *)(rc3_base+0x009D4BD0u);
    if(arena_siege_pointer(record,0xB0u)) {
        state=*(volatile uintptr_t *)(record+0x70u);
        kind=*(volatile int16_t *)(record+0x86u);
        flags=*(volatile int16_t *)(record+0x8Cu);
    }
    for(i=0;i<48u;++i)if(*(volatile int16_t *)(rc3_base+0x009D6500u+i*0xB0u+0x86u)==0) {
        first=(int)i;break;
    }
    snprintf(line,sizeof(line),"MP Hovership view %s tick%u rec%08X state%08X type%d flags%d first%d callback%08X ship%.3f,%.3f,%.3f hero%.3f,%.3f,%.3f camera%.3f,%.3f,%.3f anchor%.3f,%.3f,%.3f scale%.3f render%08X.\n",
        stage,arena_vehicle_ticks,(unsigned int)record,(unsigned int)state,kind,flags,first,
        (unsigned int)*(volatile uintptr_t *)(rc3_base+0x009A8BD4u),
        *(volatile float *)(m+0x10u),*(volatile float *)(m+0x14u),*(volatile float *)(m+0x18u),
        *(volatile float *)(arena_vehicle_hero+0x10u),*(volatile float *)(arena_vehicle_hero+0x14u),*(volatile float *)(arena_vehicle_hero+0x18u),
        *(volatile float *)(rc3_base+0x009D4B80u),*(volatile float *)(rc3_base+0x009D4B84u),*(volatile float *)(rc3_base+0x009D4B88u),
        *(volatile float *)(rc3_base+0x00A0CF80u),*(volatile float *)(rc3_base+0x00A0CF84u),*(volatile float *)(rc3_base+0x00A0CF88u),
        *(volatile float *)(m+0x2Cu),(unsigned int)*(volatile uint32_t *)(m+0x9Cu));
    append_log(line);
}

/* Exact observed camera29 owns the ordinary state bank, not crank mode5.
 * Native810CB484 resolves this same spec and stores vehicle at spec+20. */
static int arena_vehicle_camera_owned(uintptr_t record) {
    uintptr_t table,spec,hero_class;int index;
    if(rc3_base!=0x81000000u || !arena_vehicle_active() ||
       /*810D8E30..3E hides the exact mounted ship collision before camera
        * dispatch; only this callback may accept that transient zero. */
       !arena_vehicle_valid_mode(&arena_vehicles[arena_vehicle_selected],1) ||
       record!=rc3_base+0x009D65B0u ||
       *(volatile uintptr_t *)(rc3_base+0x009D4BD0u)!=record ||
       *(volatile uintptr_t *)(record+0x70u)!=rc3_base+0x009DE900u ||
       *(volatile int16_t *)(record+0x86u)!=29 ||
       *(volatile int16_t *)(record+0x8Cu)!=20 ||
       *(volatile int *)(record+0x94u)!=0 ||
       *(volatile uintptr_t *)(rc3_base+0x00A0DAA8u)!=arena_vehicle_hero)return 0;
    hero_class=*(volatile uintptr_t *)(arena_vehicle_hero+0x24u);
    if(!arena_siege_pointer(hero_class,0x14u))return 0;
    index=*(volatile int16_t *)(record+0x84u);
    table=*(volatile uintptr_t *)(rc3_base+0x009E0910u);
    if(index<0 || index>=48 || !arena_siege_pointer(table,(unsigned int)(index+1)*0x20u))return 0;
    spec=*(volatile uintptr_t *)(table+(unsigned int)index*0x20u+0x1Cu);
    return arena_siege_pointer(spec,0x100u) &&
        *(volatile uintptr_t *)(spec+0x20u)==arena_vehicles[arena_vehicle_selected].moby;
}
static void arena_vehicle_camera_hook(uintptr_t record) {
    typedef void (*Fn)(uintptr_t);
    struct _tai_hook_user *current=(struct _tai_hook_user *)arena_vehicle_camera_ref;
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    Fn function=(Fn)(next?next->func:current->old);
    if(arena_vehicle_camera_owned(record)) {
        arena_vehicle_camera_clone(record);
        if(arena_vehicle_camera_logs++==0u)
            append_log("MP Hovership: original camera29 offset/collision repair active.\n");
    } else {
        if(rc3_base==arena_vehicle_code && arena_vehicle_selected>=0 && arena_vehicle_selected<2 &&
           *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)==arena_vehicle_span &&
           arena_vehicle_camera_reject_logs++<4u) {
            char line[400];uintptr_t spec=0,vehicle=0;int index=-1,kind=-1,flags=-1,view=-1;
            uintptr_t table=*(volatile uintptr_t *)(rc3_base+0x009E0910u),state=0;
            if(arena_siege_pointer(record,0xB0u)) {
                index=*(volatile int16_t *)(record+0x84u);kind=*(volatile int16_t *)(record+0x86u);
                flags=*(volatile int16_t *)(record+0x8Cu);view=*(volatile int *)(record+0x94u);
                state=*(volatile uintptr_t *)(record+0x70u);
                if(index>=0 && index<48 && arena_siege_pointer(table,(unsigned int)(index+1)*0x20u)) {
                    spec=*(volatile uintptr_t *)(table+(unsigned int)index*0x20u+0x1Cu);
                    if(arena_siege_pointer(spec,0x100u))vehicle=*(volatile uintptr_t *)(spec+0x20u);
                }
            }
            snprintf(line,sizeof(line),"MP Hovership camera reject: arg%08X current%08X state%08X index%d kind%d flags%d view%d table%08X spec%08X vehicle%08X expected%08X BF8%08X Hero%08X valid%d active%d native%d E890%08X.\n",
                (unsigned int)record,(unsigned int)*(volatile uintptr_t *)(rc3_base+0x009D4BD0u),
                (unsigned int)state,index,kind,flags,view,(unsigned int)table,(unsigned int)spec,
                (unsigned int)vehicle,(unsigned int)arena_vehicles[arena_vehicle_selected].moby,
                (unsigned int)*(volatile uintptr_t *)(rc3_base+0x00A0DAA8u),(unsigned int)arena_vehicle_hero,
                arena_vehicle_valid(&arena_vehicles[arena_vehicle_selected]),arena_vehicle_active(),
                *(volatile int *)(rc3_base+0x00A0F474u),
                (unsigned int)*(volatile uintptr_t *)(rc3_base+0x00A0E890u));
            append_log(line);
        }
        function(record);
    }
}

static int arena_vehicle_exit(void) {
    typedef int (*RayFn)(const float *,const float *,int,uintptr_t,int);
    typedef int (*SphereFn)(const float *,int,uintptr_t,float);
    typedef void (*RelocateFn)(const float *,const float *,int,int);
    ArenaVehicle *v;
    uintptr_t hero,record,state,model;
    float target[4],orientation[4],origin[4],rightx,righty,length;
    unsigned int i;
    if(!arena_vehicle_active() || !arena_vehicle_world(&hero))return 0;
    v=&arena_vehicles[arena_vehicle_selected];
    if(!arena_vehicle_valid(v) || !arena_relocation_animation_valid(hero))return 0;
    record=*(volatile uintptr_t *)(rc3_base+0x009D4BD0u);
    state=record?*(volatile uintptr_t *)(record+0x70u):0;
    /* Native relocation resets the current camera and selects first free0.
     * Mounted29 is valid only for our exact ship/spec and ordinary state bank. */
    if(state!=rc3_base+0x009DE900u ||
       !((record==rc3_base+0x009D6710u &&
          *(volatile int16_t *)(record+0x86u)==0 &&
          *(volatile int16_t *)(record+0x8Cu)==0) || arena_vehicle_camera_owned(record)) ||
       *(volatile uintptr_t *)(rc3_base+0x009A8BD4u)!=((rc3_base+0x000BD398u)|1u))return 0;
    for(i=0;i<48u;++i) {
        uintptr_t candidate=rc3_base+0x009D6500u+i*0xB0u;
        if(*(volatile int16_t *)(candidate+0x86u)==0) {
            if(candidate!=rc3_base+0x009D6710u)return 0;
            break;
        }
    }
    if(i==48u)return 0;
    for(i=0;i<4u;++i) {
        target[i]=*(volatile float *)(v->moby+0x10u+i*4u);
        orientation[i]=*(volatile float *)(rc3_base+0x00A0CF40u+i*4u);
        origin[i]=*(volatile float *)(hero+0x10u+i*4u);
        if(!arena_vehicle_finite(target[i]) || !arena_vehicle_finite(origin[i]) ||
           !(orientation[i]>-100.0f && orientation[i]<100.0f))return 0;
    }
    /* Exact native dismount812DEB30..BA: current view right,2.5 XY,+.7 Z. */
    rightx=*(volatile float *)(rc3_base+0x009D4B20u);
    righty=*(volatile float *)(rc3_base+0x009D4B24u);
    if(!arena_vehicle_finite(rightx)||!arena_vehicle_finite(righty))return 0;
    length=__builtin_sqrtf(rightx*rightx+righty*righty);
    if(length>0.0f) { target[0]+=2.5f*rightx/length;target[1]+=2.5f*righty/length; }
    target[2]+=0.7f;target[3]=1.0f;
    model=*(volatile uintptr_t *)(v->moby+0x98u);
    *(volatile uintptr_t *)(v->moby+0x98u)=0;
    if(((RayFn)((rc3_base+0x00086A38u)|1u))(origin,target,2,hero,0)) {
        for(i=0;i<4u;++i)target[i]=*(volatile float *)(rc3_base+0x00B53EA0u+i*4u);
        if(((SphereFn)((rc3_base+0x000881CEu)|1u))(target,2,hero,0.4f))
            for(i=0;i<4u;++i)target[i]=*(volatile float *)(rc3_base+0x00B53EA0u+i*4u);
    }
    for(i=0;i<3u;++i)if(!arena_vehicle_finite(target[i])) {
        *(volatile uintptr_t *)(v->moby+0x98u)=model;return 0;
    }
    *(volatile uintptr_t *)(rc3_base+0x00A0E890u)=0;
    *(volatile int16_t *)(rc3_base+0x00A0E894u)=-1;
    *(volatile uint8_t *)(rc3_base+0x00A0F495u)=0;
    /* Restore the exact stance we installed before810D9112 exports Hero view
     * and chooses the native ordinary camera. Never force a camera pointer. */
    if(*(volatile uint32_t *)(rc3_base+0x00A0F6BCu)==0x1Du)
        *(volatile uint32_t *)(rc3_base+0x00A0F6BCu)=arena_vehicle_saved_stance;
    ((RelocateFn)((rc3_base+0x00130D8Eu)|1u))(target,orientation,0,1);
    {
        char line[128];
        snprintf(line,sizeof(line),"MP Hovership dismount result state%d category%d camera%08X.\n",
            *(volatile int *)(rc3_base+0x00A0F474u),*(volatile int *)(rc3_base+0x00A0F47Cu),
            (unsigned int)*(volatile uintptr_t *)(rc3_base+0x009D4BD0u));
        append_log(line);
    }
    *(volatile uintptr_t *)(v->moby+0x98u)=model;
    if(*(volatile uint32_t *)(hero+0x9Cu)==0xFFFFFFFFu)
        *(volatile uint32_t *)(hero+0x9Cu)=arena_vehicle_saved_render;
    if(*(volatile uint32_t *)(rc3_base+0x00A0F6BCu)==0x1Du)
        *(volatile uint32_t *)(rc3_base+0x00A0F6BCu)=arena_vehicle_saved_stance;
    ((void(*)(uintptr_t,int,int))((rc3_base+0x0018189Cu)|1u))(v->moby,0,3);
    arena_vehicle_hull_color(v,0,"exit");
    arena_vehicle_selected=-1;arena_vehicle_ticks=0;
    append_log("MP Hovership: native collision-tested dismount.\n");
    return 1;
}

#include "rc3_arena_vehicle_weapons.inc"

static void arena_vehicle_abandon_attachment(void) {
    if(arena_vehicle_selected>=0 && arena_vehicle_selected<2)
        arena_vehicle_hull_color(&arena_vehicles[arena_vehicle_selected],0,"attachment-release");
    /* Clear only the attachment this adapter installed. Teardown must not
     * invoke a camera or world solver after the level starts unloading. */
    if(rc3_base && rc3_base==arena_vehicle_code && arena_vehicle_selected>=0 &&
       arena_vehicle_selected<2 &&
       *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)==arena_vehicle_span &&
       *(volatile uintptr_t *)(rc3_base+0x00A0F470u)==arena_vehicle_hero &&
       *(volatile uintptr_t *)(rc3_base+0x00A0E890u)==arena_vehicles[arena_vehicle_selected].moby) {
        *(volatile uintptr_t *)(rc3_base+0x00A0E890u)=0;
        if(*(volatile int16_t *)(rc3_base+0x00A0E894u)==-1)
            *(volatile int16_t *)(rc3_base+0x00A0E894u)=arena_vehicle_saved_seat;
        if(*(volatile uint32_t *)(arena_vehicle_hero+0x9Cu)==0xFFFFFFFFu)
            *(volatile uint32_t *)(arena_vehicle_hero+0x9Cu)=arena_vehicle_saved_render;
        if(*(volatile uint32_t *)(rc3_base+0x00A0F6BCu)==0x1Du)
            *(volatile uint32_t *)(rc3_base+0x00A0F6BCu)=arena_vehicle_saved_stance;
    }
    arena_vehicle_sync=0;
    arena_vehicle_selected=-1;arena_vehicle_ticks=0;
}

static void arena_vehicles_release(void) {
    unsigned int i;
    arena_vehicle_weapons_release();
    arena_vehicle_abandon_attachment();
    for(i=0;i<2u;++i)if(arena_vehicles[i].color_owned)
        arena_vehicle_hull_color(&arena_vehicles[i],0,"release");
    arena_vehicle_passive_sync=0;
    if(arena_vehicle_collision_uid>=0)
        taiHookRelease(arena_vehicle_collision_uid,arena_vehicle_collision_ref);
    arena_vehicle_collision_uid=-1;arena_vehicle_collision_ref=0;
    if(arena_vehicle_camera_uid>=0)taiHookRelease(arena_vehicle_camera_uid,arena_vehicle_camera_ref);
    arena_vehicle_camera_uid=-1;arena_vehicle_camera_ref=0;arena_vehicle_camera_logs=0;arena_vehicle_camera_reject_logs=0;
    memset(arena_vehicles,0,sizeof(arena_vehicles));
    arena_vehicle_span=arena_vehicle_code=arena_vehicle_hero=0;
    arena_vehicle_selected=-1;arena_vehicle_frame=0xFFFFFFFFu;
    arena_vehicle_ticks=arena_vehicle_logs=arena_vehicle_service_ticks=0;
    arena_vehicle_admission_logs=0;
}

static void arena_vehicles_service(void) {
    static const uint8_t collision_signature[8]={0x2D,0xE9,0xF0,0x4F,0x2D,0xED,0x0E,0x8A};
    uintptr_t hero,start,end,pad;unsigned int frame,i;int near;
    if(!rc3_base || arena_match_phase!=ARENA_PHASE_RUNNING || arena_target_level!=44 ||
       !arena_owner_chain_valid(0,&hero))return;
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(arena_vehicle_span!=start || arena_vehicle_code!=rc3_base || arena_vehicle_hero!=hero) {
        arena_vehicles_release();
        arena_vehicle_span=start;arena_vehicle_code=rc3_base;arena_vehicle_hero=hero;
    }
    if(!arena_vehicle_world(0))return;
    frame=*(volatile unsigned int *)(rc3_base+0x00B539F8u);
    if(frame==arena_vehicle_frame)return;
    arena_vehicle_frame=frame;
    for(i=0;i<2u;++i) {
        uintptr_t m=arena_siege_index(start,end,43u+i,0x107Eu);
        uintptr_t p;
        if(!m)return;
        p=*(volatile uintptr_t *)(m+0x68u);
        if(arena_vehicles[i].moby!=m || arena_vehicles[i].pvar!=p)
            memset(&arena_vehicles[i],0,sizeof(arena_vehicles[i]));
        arena_vehicles[i].moby=m;arena_vehicles[i].pvar=p;
    }
    if(++arena_vehicle_service_ticks==60u)for(i=0;i<2u;++i) {
        ArenaVehicle *v=&arena_vehicles[i];char line[240];
        if(!arena_siege_pointer(v->pvar,0x450u))continue;
        snprintf(line,sizeof(line),"MP Hovership%u: valid=%d moby=%08X pvar=%08X aux=%u damage=%u model=%08X hp=%.1f mode=%d radius=%.1f.\n",
            i,arena_vehicle_valid(v),(unsigned int)v->moby,(unsigned int)v->pvar,
            *(volatile uint8_t *)(v->moby+0x95u),*(volatile uint8_t *)(v->moby+0xBCu),
            (unsigned int)*(volatile uintptr_t *)(v->moby+0x98u),
            *(volatile float *)(v->pvar+0x30u),*(volatile int *)(v->pvar+0x3BCu),
            *(volatile float *)(v->pvar+0x444u));
        append_log(line);
    }
    if(arena_vehicle_collision_uid==-1) {
        if(memcmp((const void *)(rc3_base+0x002DF684u),collision_signature,8u)) {
            arena_vehicle_collision_uid=-2;
            append_log("MP Hovership: collision signature rejected.\n");return;
        }
        arena_vehicle_collision_uid=taiHookFunctionOffset(&arena_vehicle_collision_ref,
            rc3_modid,0,0x002DF684u,1,arena_vehicle_collision_hook);
        if(arena_vehicle_collision_uid<0)arena_vehicle_collision_uid=-2;
        append_log(arena_vehicle_collision_uid>=0?
            "MP Hovership: guarded native collision hook ready.\n":
            "MP Hovership: collision hook unavailable; boarding disabled.\n");
    }
    if(arena_vehicle_camera_uid==-1) {
        static const uint8_t signature[8]={0x2D,0xE9,0xF0,0x4F,0x2D,0xED,0x10,0x8A};
        if(rc3_base!=0x81000000u || memcmp((const void *)(rc3_base+0x000CC03Cu),signature,8u)) {
            arena_vehicle_camera_uid=-2;
            append_log("MP Hovership: camera signature rejected.\n");return;
        }
        arena_vehicle_camera_uid=taiHookFunctionOffset(&arena_vehicle_camera_ref,
            rc3_modid,0,0x000CC03Cu,1,arena_vehicle_camera_hook);
        if(arena_vehicle_camera_uid<0)arena_vehicle_camera_uid=-2;
        append_log(arena_vehicle_camera_uid>=0?
            "MP Hovership: guarded camera29 repair hook ready.\n":
            "MP Hovership: camera hook unavailable; boarding disabled.\n");
    }
    if(arena_vehicle_collision_uid<0 || arena_vehicle_camera_uid<0)return;
    for(i=0;i<2u;++i) {
        ArenaVehicle *v=&arena_vehicles[i];
        arena_vehicle_lifecycle_frame(v,i);
        if(v->lifecycle_ready && arena_vehicle_selected!=(int)i && arena_vehicle_valid(v) &&
           *(volatile uint8_t *)(v->moby+0xBCu)==0u &&
           *(volatile uintptr_t *)(rc3_base+0x00A0E890u)!=v->moby &&
           *(volatile float *)(rc3_base+0x008155B8u)>0.0f &&
           *(volatile float *)(rc3_base+0x008155B8u)<0.1f) {
            arena_vehicle_passive_sync=v->moby;
            ((void(*)(uintptr_t))((rc3_base+0x002E0398u)|1u))(v->moby);
            arena_vehicle_passive_sync=0;
            if(++v->passive_ticks==1u || v->passive_ticks==30u || v->passive_ticks==120u) {
                char line[192];
                snprintf(line,sizeof(line),"MP Hovership%u passive%u XYZ%.3f,%.3f,%.3f aux%u BC%u.\n",
                    i,v->passive_ticks,*(volatile float *)(v->moby+0x10u),
                    *(volatile float *)(v->moby+0x14u),*(volatile float *)(v->moby+0x18u),
                    *(volatile uint8_t *)(v->moby+0x95u),*(volatile uint8_t *)(v->moby+0xBCu));
                append_log(line);
            }
        }
    }
    pad=*(volatile uintptr_t *)(rc3_base+0x00815590u);
    if(!arena_siege_pointer(pad,0xA8u))return;
    if(arena_vehicle_selected>=0) {
        ArenaVehicle *v=&arena_vehicles[arena_vehicle_selected];
        if(!arena_vehicle_active() || *(volatile int *)(rc3_base+0x00A0F700u)<=0) {
            /* Player death/attachment loss is not a new arena generation.
             * Keep consumed capture events, home and parked vehicle state. */
            arena_vehicle_abandon_attachment();return;
        }
        if(!arena_vehicle_valid(v) || arena_local_ui_blocks_input())return;
        float scale=*(volatile float *)(rc3_base+0x008155B4u);
        if(!(scale>0.1f && scale<4.0f))return;
        if(++arena_vehicle_ticks>30.5f*scale && (*(volatile uint32_t *)(pad+0xA4u)&0x10u)) {
            if(!arena_vehicle_exit() && arena_vehicle_logs++<8u) {
                arena_vehicle_observe("exit-rejected");
                append_log("MP Hovership: dismount preflight rejected; attachment retained.\n");
            }
            return;
        }
        arena_vehicle_sync=v->moby;
        ((void(*)(uintptr_t))((rc3_base+0x002E0456u)|1u))(v->moby);
        arena_vehicle_sync=0;
        if(!arena_vehicle_valid(v))return;
        ((void(*)(uintptr_t))((rc3_base+0x002DE9DCu)|1u))(v->moby);
        arena_vehicle_weapons_frame(v,pad);
        if(arena_vehicle_ticks==1u || arena_vehicle_ticks==30u || arena_vehicle_ticks==120u)
            arena_vehicle_observe("flight");
        if(*(volatile uint8_t *)(v->moby+0x95u)!=5u)
            ((void(*)(uintptr_t,int,int))((rc3_base+0x0018189Cu)|1u))(v->moby,0,5);
        return;
    }
    if(!(*(volatile uint32_t *)(pad+0xA4u)&0x10u))return;
    if(arena_vehicle_admission_logs<8u)for(i=0;i<2u;++i) {
        ArenaVehicle *v=&arena_vehicles[i];float dx,dy,dz;char line[288];
        if(!v->lifecycle_ready || !arena_vehicle_valid_mode(v,2))continue;
        dx=*(volatile float *)(hero+0x10u)-*(volatile float *)(v->moby+0x10u);
        dy=*(volatile float *)(hero+0x14u)-*(volatile float *)(v->moby+0x14u);
        dz=*(volatile float *)(hero+0x18u)-*(volatile float *)(v->moby+0x18u);
        if(dx*dx+dy*dy>100.0f)continue;
        ++arena_vehicle_admission_logs;
        snprintf(line,sizeof(line),"MP Hovership%u admission hero%.3f,%.3f,%.3f ship%.3f,%.3f,%.3f xy2%.3f dz%.3f aux%u BC%u fixed%d team%d state%d ui%d.\n",
            i,*(volatile float *)(hero+0x10u),*(volatile float *)(hero+0x14u),*(volatile float *)(hero+0x18u),
            *(volatile float *)(v->moby+0x10u),*(volatile float *)(v->moby+0x14u),*(volatile float *)(v->moby+0x18u),
            dx*dx+dy*dy,dz,*(volatile uint8_t *)(v->moby+0x95u),*(volatile uint8_t *)(v->moby+0xBCu),
            v->fixed_team,v->capture_team,*(volatile int *)(rc3_base+0x00A0F474u),arena_local_ui_blocks_input());
        append_log(line);
    }
    if(arena_local_ui_blocks_input())return;
    near=arena_vehicle_near_interaction(hero);
    if(near<1 || near>2 || !arena_vehicle_board_animation(hero))return;
    {
        ArenaVehicle *v=&arena_vehicles[(unsigned int)near-1u];
        if(*(volatile uintptr_t *)(rc3_base+0x00A0E890u))return;
        arena_vehicle_saved_render=*(volatile uint32_t *)(hero+0x9Cu);
        arena_vehicle_saved_stance=*(volatile uint32_t *)(rc3_base+0x00A0F6BCu);
        arena_vehicle_saved_seat=*(volatile int16_t *)(rc3_base+0x00A0E894u);
        ((int(*)(int,int))((rc3_base+0x00141DA6u)|1u))(0x31,0);
        if(*(volatile int *)(rc3_base+0x00A0F474u)!=0x31)return;
        ((void(*)(int,int,float))((rc3_base+0x0010F812u)|1u))(13,0,15.0f);
        ((void(*)(uintptr_t))((rc3_base+0x002DE9DCu)|1u))(v->moby);
        *(volatile uintptr_t *)(rc3_base+0x00A0E890u)=v->moby;
        *(volatile uint32_t *)(hero+0x9Cu)=0xFFFFFFFFu;
        *(volatile uint32_t *)(rc3_base+0x00A0F6BCu)=0x1Du;
        ((void(*)(uintptr_t,int,int))((rc3_base+0x0018189Cu)|1u))(v->moby,0,4);
        arena_vehicle_selected=near-1;arena_vehicle_ticks=0;
        v->fixed_team=0; /* Original driver entry clears manager flag400. */
        arena_vehicle_hull_color(v,1,"board");
        arena_vehicle_observe("board");
        append_log("MP Hovership: native state31/animation13/joint8 boarding.\n");
    }
}
