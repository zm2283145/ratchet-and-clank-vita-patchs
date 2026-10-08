/* Offline authority replaces only PS3 replication, not visible collection.
 * Independent Flux1096 art never enters the mutable held-weapon stream.
 * Health crate1AF2 / native Nanotech1AF3. PS3 739DA8,73B184,73C180,
 * 73A708..734; retained Vita spawn8150D34C/update8150D6BC/delete8150E1F4.
 * Offline local authority: break -> dropped -> consumed -> authored timer.
 * The four-orb collection curve ports769288/768FF0..7691FC. The absent
 * owner-attached geometry7683A8 uses native particles3B/3C only when the
 * allocator/destruction/unload ownership hooks are installed. */
static uintptr_t arena_pickups_code,arena_pickups_span,arena_pickups_end;
static unsigned int arena_pickups_frame,arena_pickup_sound_logs;
static int arena_pickups_frame_valid;
static void arena_drop_release_all(void);
static void arena_pad_release_all(void);

static int arena_pickup_ptr(uintptr_t p,unsigned int bytes) {
    return p>=0x81000000u && p<=0xA0000000u-bytes && !(p&3u);
}
static int arena_pickup_generation_valid(void) {
    return rc3_base && rc3_base==arena_pickups_code &&
        *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)==44 &&
        *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)==arena_pickups_span &&
        *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET)==arena_pickups_end;
}
static int arena_pickup_moby(uintptr_t m,int dynamic) {
    uintptr_t first,last;
    if(!arena_pickup_generation_valid())return 0;
    first=dynamic?arena_pickups_end:arena_pickups_span;
    last=dynamic?*(volatile uintptr_t *)(rc3_base+0x00B8F2A8u):arena_pickups_end;
    return last>=first && last<=0xA0000000u && last-arena_pickups_span<=0x400000u &&
        m>=first && m<=last-0x100u && !((m-arena_pickups_span)&0xFFu) &&
        *(volatile uint8_t *)(m+0x20u)<0x80u;
}
static int arena_pickups_begin_frame(void) {
    uintptr_t first,last;
    unsigned int frame;
    if(!arena_weapon_scene())return 0;
    first=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    last=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(!arena_pickup_ptr(first,0x100u) || last<=first || last>0xA0000000u ||
       last-first>0x400000u || ((last-first)&0xFFu))return 0;
    if(!arena_pickup_generation_valid()) {
        arena_pickups_release();
        arena_crate_count=-1;
        arena_pickups_code=rc3_base;arena_pickups_span=first;arena_pickups_end=last;
    }
    frame=*(volatile unsigned int *)(rc3_base+ARENA_GAME_FRAME_OFFSET);
    if(arena_pickups_frame_valid && frame==arena_pickups_frame)return 0;
    arena_pickups_frame=frame;arena_pickups_frame_valid=1;
    return 1;
}
static int arena_pickup_local(uintptr_t *hero) {
    return arena_weapon_scene() && arena_pickup_generation_valid() &&
        !arena_free_camera_enabled && !arena_local_ui_blocks_input() &&
        !arena_vehicle_active() && !arena_turret_active() &&
        *(volatile int *)(rc3_base+0x00A0F700u)>0 &&
        arena_owner_chain_valid(0,hero);
}
static uintptr_t arena_pickup_model(unsigned int cls) {
    unsigned int slot,count;
    uintptr_t d;
    if(!arena_pickup_generation_valid() || cls>0x2000u)return 0;
    slot=*(volatile uint8_t *)(rc3_base+0x00B8AF90u+cls);
    count=*(volatile unsigned int *)(rc3_base+ARENA_CLASS_COUNT_OFFSET);
    if(slot==255u || count>240u || slot>=count ||
       *(volatile uint16_t *)(rc3_base+0x00B8ADB0u+slot*2u)!=cls)return 0;
    d=*(volatile uintptr_t *)(rc3_base+0x00B8A540u+slot*4u);
    return arena_pickup_ptr(d,0x50u) &&
        arena_pickup_ptr(*(volatile uintptr_t *)d,0x10u)?d:0;
}
static void arena_pickup_sound(uintptr_t moby,int kind) {
    uintptr_t descriptor,table;
    int handle=-1;
    unsigned int index=kind==1?1u:0u;
    if(!arena_pickup_moby(moby,0))return;
    if(kind==2) {
        int bias=*(volatile int *)(rc3_base+0x00816874u);
        int count=*(volatile int *)(rc3_base+0x00B53A20u);
        table=*(volatile uintptr_t *)(rc3_base+0x00B53A24u);
        if(bias>=0 && bias<16384-0x15 && count>bias+0x15 && count<=16384 &&
           arena_pickup_ptr(table,(unsigned int)(bias+0x16)*0x20u))
            handle=((int(*)(int,int,uintptr_t,int))((rc3_base+0x001DF010u)|1u))(
                0x15,0,moby,0);
    } else {
        descriptor=kind==1?arena_pickup_model(0x1ABAu):
            *(volatile uintptr_t *)(moby+0x24u);
        if(arena_pickup_ptr(descriptor,0x30u) &&
           *(volatile uint8_t *)(descriptor+0xDu)>index &&
           arena_pickup_ptr(*(volatile uintptr_t *)(descriptor+0x28u),(index+1u)*0x20u)) {
            if(kind==1) {
                float offset[4] __attribute__((aligned(16)))={0,0,0.5f,0};
                handle=((int(*)(int,int,uintptr_t,int))((rc3_base+0x001DEE34u)|1u))(
                    1,0,moby,0x1ABA);
                if(handle>=0 && handle<52)
                    ((int(*)(int,const float *))((rc3_base+0x001DF156u)|1u))(handle,offset);
            } else handle=((int(*)(int,int,uintptr_t))((rc3_base+0x001DEDC4u)|1u))(0,0,moby);
        }
    }
    if(handle<0 && arena_pickup_sound_logs++<8u)
        append_log("Arena pickup: original sound descriptor/handle unavailable; no substitute sound.\n");
}
static uintptr_t arena_pickup_hit(uintptr_t moby) {
    uintptr_t hit=((uintptr_t(*)(uintptr_t,uint32_t,int))
        ((rc3_base+GET_HIT_EVENT_OFFSET)|1u))(moby,0x0B030001u,0);
    *(volatile uint8_t *)(moby+0xA8u)=0xFF;
    return arena_pickup_ptr(hit,0x40u) &&
        *(volatile uint32_t *)(hit+0x24u)!=0x02000000u &&
        *(volatile int32_t *)(hit+0x2Cu)>0?hit:0;
}
static void arena_pickup_break(int index,uintptr_t moby,uintptr_t hit) {
    ((void(*)(uintptr_t,uintptr_t,uintptr_t))
        ((rc3_base+CRATE_BREAK_EFFECT_OFFSET)|1u))(moby,0,hit);
    *(volatile uint16_t *)(moby+0x34u)=
        (uint16_t)((*(volatile uint16_t *)(moby+0x34u)|0x41u)&~0x1000u);
    *(volatile uintptr_t *)(moby+0x98u)=0;
    ((void(*)(uintptr_t,int,int))((rc3_base+MOBY_SET_STATE_OFFSET)|1u))(moby,4,-1);
    arena_crates[index].state=4;arena_crates[index].timer=0;
}
static int arena_pickup_near(uintptr_t hero,uintptr_t moby) {
    unsigned int j;float distance=0.0f;
    for(j=0;j<3u;++j) {
        float d=*(volatile float *)(hero+0x10u+j*4u)-
                *(volatile float *)(moby+0x10u+j*4u);
        distance+=d*d;
    }
    return distance<4.0f;
}
static void arena_pickup_consume(int index,uintptr_t moby) {
    arena_pickup_sound(moby,1);
    ((void(*)(uintptr_t,int,int))((rc3_base+MOBY_SET_STATE_OFFSET)|1u))(moby,6,-1);
    arena_crates[index].state=2;arena_crates[index].timer=arena_pickups_frame;
}
static int arena_pickup_respawn_ready(int index,uintptr_t pvar) {
    return arena_crates[index].state==2 && arena_crates[index].respawn_frames &&
        *(volatile uint32_t *)(pvar+0x84u)!=0u &&
        arena_pickups_frame-arena_crates[index].timer>=arena_crates[index].respawn_frames;
}
static void arena_pickup_restore(int index,uintptr_t moby,uintptr_t pvar) {
    *(volatile uint16_t *)(moby+0x34u)=arena_crates[index].saved_flags;
    *(volatile uint32_t *)(moby+0x98u)=arena_crates[index].saved_98;
    arena_crate_restore_health(moby,pvar);
    *(volatile uint8_t *)(moby+0xA8u)=0xFF;
    ((void(*)(uintptr_t,int,int))((rc3_base+MOBY_SET_STATE_OFFSET)|1u))(moby,1,-1);
    arena_crates[index].state=1;arena_crates[index].timer=0;
    arena_pickup_sound(moby,2);
}

typedef struct {
    uintptr_t sprite;
    float start[3],control[3];
    int remaining,total;
} ArenaNanoOrb;
typedef struct {
    uintptr_t crate,child,pvar,hero;
    unsigned int attempts,consume_frames,diag_frames,diag_waits,emission_logged;
    unsigned int retry_frame,arrived,spawn_blocked;
    unsigned int draw_calls,draw_flags,draw_bytes;
    float draw_basis[9];
    uintptr_t draw_texture[2],draw_resource[2];
    uint32_t draw_texture_words[2][4];
    ArenaNanoOrb orb[4];
} ArenaNanoPickup;
static ArenaNanoPickup arena_nano[ARENA_CRATE_MAX];
static ArenaNanoPickup arena_nano_retired_owner;

/* Exact allocation ownership, not cached-pointer ownership. The allocator
 * observer MUST see every810B7BFC return before its caller can reuse a slot.
 * Native free clears the active bit; any subsequent allocation clears our
 * entry even if type/owner/pool address happen to be identical. Pool reset
 * clears all active bits, so no stale handle is freed after same-base reset.
 * Main enables emission only after allocator, MobyDestroy and pre-unload
 * retirement are installed. No native particle layout bytes are repurposed. */
static uintptr_t arena_nano_particle_pool,arena_nano_particle_code;
static uintptr_t arena_nano_particle_last_allocation;
static uintptr_t arena_nano_particle_owner[4096];
static uint8_t arena_nano_particle_type[4096];
static unsigned int arena_nano_particle_count;
static int arena_nano_particle_hooks_ready;

static void arena_nano_particles_forget(void) {
    memset(arena_nano_particle_owner,0,sizeof(arena_nano_particle_owner));
    memset(arena_nano_particle_type,0,sizeof(arena_nano_particle_type));
    arena_nano_particle_count=0;
    arena_nano_particle_last_allocation=0;
}
static int arena_nano_particle_index(uintptr_t particle,uintptr_t pool) {
    if(!arena_pickup_ptr(pool,4096u*0x40u) || particle<pool ||
       particle-pool>=4096u*0x40u || ((particle-pool)&0x3Fu))return -1;
    return (int)((particle-pool)>>6);
}
static void arena_nano_particles_allocated(uintptr_t particle) {
    uintptr_t pool;
    int index;
    if(!rc3_base)return;
    pool=*(volatile uintptr_t *)(rc3_base+0x00BAE140u);
    if(arena_nano_particle_code!=rc3_base || arena_nano_particle_pool!=pool) {
        arena_nano_particles_forget();
        arena_nano_particle_code=rc3_base;arena_nano_particle_pool=pool;
    }
    index=arena_nano_particle_index(particle,pool);
    arena_nano_particle_last_allocation=index>=0?particle:0;
    if(index>=0 && arena_nano_particle_owner[index]) {
        arena_nano_particle_owner[index]=0;arena_nano_particle_type[index]=0;
        --arena_nano_particle_count;
    }
}
static int arena_nano_particle_active(uintptr_t particle) {
    int index=arena_nano_particle_index(particle,arena_nano_particle_pool);
    if(!rc3_base || arena_nano_particle_code!=rc3_base || index<0 ||
       *(volatile uintptr_t *)(rc3_base+0x00BAE140u)!=arena_nano_particle_pool ||
       *(volatile int *)(rc3_base+0x00BAE148u)<index ||
       *(volatile int *)(rc3_base+0x00BAE148u)>=4096 ||
       *(volatile int *)(rc3_base+0x00BAE14Cu)<=0 ||
       *(volatile int *)(rc3_base+0x00BAE14Cu)>4096 ||
       !(*(volatile uint8_t *)(rc3_base+0x00BAE180u+(unsigned int)index/8u)&
         (1u<<((unsigned int)index&7u))))return 0;
    return !(*(volatile uint8_t *)(particle+1u)&0x80u);
}
static int arena_nano_particle_live(uintptr_t particle,unsigned int type,uintptr_t owner) {
    unsigned int owner_offset=type==0x3Bu?0x34u:0x2Cu;
    unsigned int mode_offset=type==0x3Bu?0x30u:0x3Cu;
    return (type==0x3Bu || type==0x3Cu) && arena_nano_particle_active(particle) &&
        *(volatile uint8_t *)particle==type &&
        *(volatile unsigned int *)(particle+mode_offset)==1u &&
        *(volatile uintptr_t *)(particle+owner_offset)==owner;
}
static int arena_nano_particle_claim(uintptr_t particle,unsigned int type,uintptr_t owner) {
    int index;
    if(!particle || !arena_nano_particle_hooks_ready ||
       !arena_nano_particle_live(particle,type,owner)) {
        /* Called immediately after our factory. Both factories allocate once
         * and then call only leaf rounding81022CBE. If their result fails the
         * layout contract, retire that observed fresh birth, never a cached
         * pointer. Do not override texture bytes on an unclaimed result. */
        if(particle && particle==arena_nano_particle_last_allocation &&
           arena_nano_particle_active(particle))
            ((void (*)(uintptr_t))((rc3_base+0x000B7CE8u)|1u))(particle);
        return 0;
    }
    index=arena_nano_particle_index(particle,arena_nano_particle_pool);
    if(!arena_nano_particle_owner[index])++arena_nano_particle_count;
    arena_nano_particle_owner[index]=owner;
    arena_nano_particle_type[index]=(uint8_t)type;
    return 1;
}
static void arena_nano_particles_retire(uintptr_t owner) {
    unsigned int i;
    if(!arena_nano_particle_count)return;
    for(i=0;i<4096u;++i)if(arena_nano_particle_owner[i] &&
        (!owner || arena_nano_particle_owner[i]==owner)) {
        uintptr_t particle=arena_nano_particle_pool+i*0x40u;
        uintptr_t expected=arena_nano_particle_owner[i];
        unsigned int type=arena_nano_particle_type[i];
        /* Clear before the native free; never rely on the owner's readability. */
        arena_nano_particle_owner[i]=0;arena_nano_particle_type[i]=0;
        --arena_nano_particle_count;
        if(arena_nano_particle_live(particle,type,expected))
            ((void (*)(uintptr_t))((rc3_base+0x000B7CE8u)|1u))(particle);
    }
}
static void arena_nano_particles_before_destroy(uintptr_t moby) {
    if(moby)arena_nano_particles_retire(moby);
}
static void arena_nano_particles_release(void) {
    arena_nano_particles_retire(0);
    arena_nano_particles_forget();
    arena_nano_particle_pool=arena_nano_particle_code=0;
}
static void arena_nano_particles_enable(int ready) {
    if(!ready)arena_nano_particles_release();
    arena_nano_particle_hooks_ready=ready!=0;
}

static int arena_nano_child_valid(ArenaNanoPickup *n) {
    return arena_pickup_moby(n->child,1) &&
        *(volatile uint16_t *)(n->child+0xAAu)==0x1AF3u &&
        *(volatile uint8_t *)(n->child+0x20u)<0x80u &&
        *(volatile uintptr_t *)(n->child+0xB8u)==n->crate &&
        *(volatile uintptr_t *)(n->child+0x68u)==n->pvar &&
        arena_pickup_ptr(n->pvar,0x80u);
}

/* Observe this child's existing native callback at draw time. Update-time
 * render flags can be zero between passes and do not prove a draw rejection.
 * Capture only; preserve the native callback, material and geometry unchanged. */
static void arena_nano_draw(uintptr_t child) {
    ArenaNanoPickup *n=0;
    uintptr_t command,before=0,after=0;
    unsigned int i,j;
    for(i=0;i<ARENA_CRATE_MAX;++i)
        if(arena_nano[i].child==child){n=&arena_nano[i];break;}
    if(!n || arena_match_phase!=ARENA_PHASE_RUNNING || !arena_nano_child_valid(n))return;
    command=*(volatile uintptr_t *)(rc3_base+0x007FBEACu);
    if(arena_pickup_ptr(command,0x14u))before=*(volatile uintptr_t *)(command+4u);
    ++n->draw_calls;
    n->draw_flags=*(volatile uint32_t *)(rc3_base+0x009E29C4u);
    for(i=0;i<3u;++i)for(j=0;j<3u;++j)
        n->draw_basis[i*3u+j]=*(volatile float *)(rc3_base+
            (i==0u?0x009C5CD0u:i==1u?0x009C5CE0u:0x009C5D10u)+j*4u);
    for(i=0;i<2u;++i) {
        uintptr_t texture=0,resource=0;
        if(i==0u) {
            uintptr_t sprite=*(volatile uintptr_t *)(n->pvar+0x30u);
            if(arena_pickup_ptr(sprite,0x40u))
                texture=((uintptr_t (*)(unsigned int))((rc3_base+0x000E6D3Au)|1u))(
                    *(volatile uint8_t *)(sprite+2u));
        } else {
            uintptr_t lookup=*(volatile uintptr_t *)(rc3_base+0x00B5FC74u);
            /* Core uses the global logical texture table, unlike orbit sprites. */
            if(arena_pickup_ptr(lookup,0x110u))
                texture=((uintptr_t (*)(int))((rc3_base+0x000E4BB4u)|1u))(0x43);
        }
        n->draw_texture[i]=texture;
        if(arena_pickup_ptr(texture,0x74u))resource=*(volatile uintptr_t *)texture;
        n->draw_resource[i]=resource;
        for(j=0;j<4u;++j)n->draw_texture_words[i][j]=arena_pickup_ptr(resource,0x40u)?
            *(volatile uint32_t *)(resource+0x30u+j*4u):0;
    }
    ((void (*)(uintptr_t))((rc3_base+0x0050DF04u)|1u))(child);
    if(arena_pickup_ptr(command,0x14u))after=*(volatile uintptr_t *)(command+4u);
    n->draw_bytes=after>=before && after-before<0x100000u?(unsigned int)(after-before):0xFFFFFFFFu;
}

static void arena_nano_diagnostic(ArenaNanoPickup *n,const char *phase) {
    char line[512];
    uintptr_t s[4]={0},hero=0;unsigned int i;
    if(!arena_nano_child_valid(n)) {
        snprintf(line,sizeof(line),"Arena Nanotech diag %s: crate=%08X child=%08X pvar=%08X invalid.\n",
                 phase,(unsigned int)n->crate,(unsigned int)n->child,(unsigned int)n->pvar);
        append_log(line);return;
    }
    for(i=0;i<4;++i)s[i]=*(volatile uintptr_t *)(n->pvar+0x30u+i*4u);
    snprintf(line,sizeof(line),"Arena Nanotech diag %s: crate=%08X child=%08X state=%u draw=%u vis=%u flags=%04X update=%08X parent=%08X pos=%.2f,%.2f,%.2f singleton=%08X sprites=%08X,%08X,%08X,%08X.\n",
        phase,(unsigned int)n->crate,(unsigned int)n->child,
        *(volatile uint8_t *)(n->child+0x20u),*(volatile uint8_t *)(n->child+0x30u),
        *(volatile uint8_t *)(n->child+0x31u),*(volatile uint16_t *)(n->child+0x34u),
        (unsigned int)*(volatile uintptr_t *)(n->child+0x64u),
        (unsigned int)*(volatile uintptr_t *)(n->child+0xB8u),
        *(volatile float *)(n->child+0x10u),*(volatile float *)(n->child+0x14u),
        *(volatile float *)(n->child+0x18u),
        (unsigned int)*(volatile uintptr_t *)(rc3_base+0x010ACCD0u),
        (unsigned int)s[0],(unsigned int)s[1],(unsigned int)s[2],(unsigned int)s[3]);
    append_log(line);
    snprintf(line,sizeof(line),"Arena Nanotech draw: calls=%u flags=%08X commandbytes=%u orbit=%08X/%08X core=%08X/%08X basis=%.3f,%.3f,%.3f;%.3f,%.3f,%.3f;%.3f,%.3f,%.3f.\n",
        n->draw_calls,n->draw_flags,n->draw_bytes,
        (unsigned int)n->draw_texture[0],(unsigned int)n->draw_resource[0],
        (unsigned int)n->draw_texture[1],(unsigned int)n->draw_resource[1],
        n->draw_basis[0],n->draw_basis[1],n->draw_basis[2],
        n->draw_basis[3],n->draw_basis[4],n->draw_basis[5],
        n->draw_basis[6],n->draw_basis[7],n->draw_basis[8]);
    append_log(line);
    snprintf(line,sizeof(line),"Arena Nanotech texture: orbit=%08X,%08X,%08X,%08X core=%08X,%08X,%08X,%08X.\n",
        (unsigned int)n->draw_texture_words[0][0],(unsigned int)n->draw_texture_words[0][1],
        (unsigned int)n->draw_texture_words[0][2],(unsigned int)n->draw_texture_words[0][3],
        (unsigned int)n->draw_texture_words[1][0],(unsigned int)n->draw_texture_words[1][1],
        (unsigned int)n->draw_texture_words[1][2],(unsigned int)n->draw_texture_words[1][3]);
    append_log(line);
    {
        uintptr_t lookup=*(volatile uintptr_t *)(rc3_base+0x00BAEAD4u);
        uintptr_t textures=*(volatile uintptr_t *)(rc3_base+0x00B5943Cu);
        snprintf(line,sizeof(line),"Arena Nanotech render: flags=%08X pool=%08X high=%d active=%d callbacks=%d texlookup=%08X pair=%d,%d texbase=%08X texbias=%d.\n",
            (unsigned int)*(volatile uint32_t *)(rc3_base+0x009E29C4u),
            (unsigned int)*(volatile uintptr_t *)(rc3_base+0x00BAE140u),
            *(volatile int *)(rc3_base+0x00BAE148u),
            *(volatile int *)(rc3_base+0x00BAE14Cu),
            *(volatile int *)(rc3_base+0x009E436Cu),
            (unsigned int)lookup,
            arena_pickup_ptr(lookup,4u)?*(volatile uint8_t *)lookup:-1,
            arena_pickup_ptr(lookup,4u)?*(volatile uint8_t *)(lookup+1u):-1,
            (unsigned int)textures,*(volatile int *)(rc3_base+0x00BAED68u));
        append_log(line);
    }
    if(arena_owner_chain_valid(0,&hero)) {
        float distance=0.0f;
        for(i=0;i<3;++i) {
            float d=*(volatile float *)(hero+0x10u+i*4u)-
                    *(volatile float *)(n->crate+0x10u+i*4u);
            distance+=d*d;
        }
        snprintf(line,sizeof(line),"Arena Nanotech eligibility: hero=%08X hp=%d/%d distance2=%.3f overlay=%d childclass=%08X center=%.2f,%.2f,%.2f orbit=%08X,%08X.\n",
            (unsigned int)hero,*(volatile int *)(rc3_base+0x00A0F700u),
            *(volatile int *)(rc3_base+0x00816510u),distance,
            arena_local_ui_blocks_input(),
            (unsigned int)*(volatile uintptr_t *)(n->child+0x24u),
            *(volatile float *)(n->pvar+0x10u),*(volatile float *)(n->pvar+0x14u),
            *(volatile float *)(n->pvar+0x18u),
            (unsigned int)*(volatile uint32_t *)(n->pvar+4u),
            (unsigned int)*(volatile uint32_t *)(n->pvar+0x2Cu));
        append_log(line);
    }
    for(i=0;i<4;++i)if(arena_pickup_ptr(s[i],0x40u)) {
        snprintf(line,sizeof(line),"Arena Nanotech sprite%u: pos=%.2f,%.2f,%.2f color=%08X attrs=%08X radius=%08X angle=%08X header=%08X secondary=%08X.\n",i,
            *(volatile float *)(s[i]+0x10u),*(volatile float *)(s[i]+0x14u),
            *(volatile float *)(s[i]+0x18u),(unsigned int)*(volatile uint32_t *)(s[i]+4u),
            (unsigned int)*(volatile uint32_t *)(s[i]+0xCu),
            (unsigned int)*(volatile uint32_t *)(s[i]+0x28u),
            (unsigned int)*(volatile uint32_t *)(s[i]+0x2Cu),
            (unsigned int)*(volatile uint32_t *)s[i],
            (unsigned int)*(volatile uint32_t *)(s[i]+8u));
        append_log(line);
        if(i==0) {
            float plane[6];unsigned int j;
            union { uint32_t bits;float value; } scale={0x369FC873u};
            for(j=0;j<6u;++j) {
                volatile float *p=(volatile float *)(rc3_base+0x0113285Cu+j*16u);
                plane[j]=p[3]+p[0]**(volatile float *)(s[i]+0x10u)+
                    p[1]**(volatile float *)(s[i]+0x14u)+
                    p[2]**(volatile float *)(s[i]+0x18u)+
                    scale.value**(volatile float *)(s[i]+0xCu);
            }
            snprintf(line,sizeof(line),"Arena Nanotech frustum: %.3f,%.3f,%.3f,%.3f,%.3f,%.3f (negative rejects).\n",
                plane[0],plane[1],plane[2],plane[3],plane[4],plane[5]);
            append_log(line);
        }
    }
}

static void arena_nano_destroy(ArenaNanoPickup *n,int teardown) {
    if(arena_nano_child_valid(n)) {
        volatile uintptr_t *singleton=(volatile uintptr_t *)(rc3_base+0x010ACCD0u);
        /* Ordinary consume preserves native shared orbit owner in state4.
         * On arena teardown destroy our owned singleton too, before world unload. */
        if(teardown && *singleton==n->child)*singleton=0;
        ((void (*)(uintptr_t))((rc3_base+0x0050E1F4u)|1u))(n->child);
        if(!teardown && *singleton==n->child &&
           *(volatile uint8_t *)(n->child+0x20u)==4u)
            arena_nano_retired_owner=*n;
    }
    n->child=n->pvar=0;
    n->consume_frames=0;
    memset(n->orb,0,sizeof(n->orb));
}

static void arena_pickups_release(void) {
    unsigned int i;
    arena_nano_particles_release();
    arena_pad_release_all();
    arena_drop_release_all();
    for(i=0;i<ARENA_CRATE_MAX;++i) {
        ArenaNanoPickup *n=&arena_nano[i];
        if(arena_pickup_generation_valid() && n->crate && arena_crate_health_pvar(n->crate)) {
            uintptr_t p=*(volatile uintptr_t *)(n->crate+0x68u);
            if(*(volatile uintptr_t *)(p+0x78u)==n->child)
                *(volatile uintptr_t *)(p+0x78u)=0;
        }
        arena_nano_destroy(n,1);
    }
    arena_nano_destroy(&arena_nano_retired_owner,1);
    memset(&arena_nano_retired_owner,0,sizeof(arena_nano_retired_owner));
    memset(arena_nano,0,sizeof(arena_nano));
    arena_pickups_code=arena_pickups_span=arena_pickups_end=0;
    arena_pickups_frame=arena_pickup_sound_logs=0;arena_pickups_frame_valid=0;
}

static int arena_nano_spawn(ArenaNanoPickup *n,uintptr_t pvar) {
    uintptr_t child;
    if(arena_nano_child_valid(n))return 1;
    if(n->spawn_blocked || *(volatile uintptr_t *)(pvar+0x78u) ||
       (n->attempts && (int32_t)(arena_pickups_frame-n->retry_frame)<0))return 0;
    ++n->attempts;n->retry_frame=arena_pickups_frame+60u;
    if(!arena_weapon_projectile(0x1AF3u,(rc3_base+0x0050D6BCu)|1u)) {
        if(n->attempts<=3u)append_log("Arena Nanotech: native1AF3 registration unavailable; collection disabled.\n");
        return 0;
    }
    child=((uintptr_t (*)(uintptr_t,int))((rc3_base+0x0050D34Cu)|1u))(n->crate,0);
    if(!child) {
        if(n->attempts<=3u)append_log("Arena Nanotech: allocation unavailable; retrying owned drop, no grant/timer.\n");
        return 0;
    }
    if(!arena_pickup_moby(child,1) || *(volatile uint16_t *)(child+0xAAu)!=0x1AF3u) {
        n->spawn_blocked=1;
        append_log("Arena Nanotech: unexpected native allocation; collection disabled until release.\n");
        return 0;
    }
    n->child=child;n->pvar=*(volatile uintptr_t *)(child+0x68u);
    if(!arena_nano_child_valid(n)) {
        n->spawn_blocked=1;
        append_log("Arena Nanotech: native child validation failed.\n");return 0;
    }
    /* Native state0 copies the parent position/orientation itself. Its retained
     * state1/2 emitters place the Nanotech around the crate's up vector. */
    *(volatile uintptr_t *)(pvar+0x78u)=child;
    append_log("Arena Nanotech: native1AF3 child spawned; original orbit renderer active.\n");
    return 1;
}

static void arena_nano_emit_frame(ArenaNanoPickup *n) {
    typedef void (*GravityOffsetFn)(const float *,float *,const float *,float);
    typedef int (*VisibleFn)(const float *,float);
    typedef void (*OrbPointFn)(uintptr_t,float *,unsigned int);
    typedef void (*OrbEmitFn)(uintptr_t,const float *,unsigned int);
    float point[4] __attribute__((aligned(16)));
    uintptr_t view;
    unsigned int i;
    if(!arena_nano_child_valid(n) ||
       *(volatile uint8_t *)(n->child+0x20u)!=2u)return;
    view=*(volatile uintptr_t *)(rc3_base+0x007FBC74u);
    if(!arena_pickup_ptr(view,0x220u))return;
    for(i=0;i<4;++i)point[i]=*(volatile float *)(n->child+0x10u+i*4u);
    ((GravityOffsetFn)((rc3_base+0x0019F8BCu)|1u))(
        (const float *)(n->child+0x10u),point,point,-0.5f);
    point[3]=1.0f;
    /* 811B1A46 is the stripped multi-view wrapper: in MP it always returns
     * -1 (811B1A58..6A), so the otherwise retained state2 never emits.
     * Reproduce only 8150DE78..DEA6 for our children using its original
     * single-view primitive81022DF8. No global visibility or MP-mode patch. */
    if(((VisibleFn)((rc3_base+0x00022DF8u)|1u))(point,48.0f)<0)return;
    ((void (*)(uintptr_t,uintptr_t))((rc3_base+0x000E6F24u)|1u))(
        (uintptr_t)arena_nano_draw,n->child);
    for(i=0;i<4;++i) {
        ((OrbPointFn)((rc3_base+0x0050D3B4u)|1u))(n->child,point,i);
        ((OrbEmitFn)((rc3_base+0x0050D63Eu)|1u))(n->child,point,i);
    }
    if(!n->emission_logged && *(volatile uintptr_t *)(n->pvar+0x30u)) {
        n->emission_logged=1;
        append_log("Arena Nanotech: native orbit sprites emitted through local view.\n");
    }
}

static int arena_nano_target(uintptr_t hero,float target[4],float velocity[4]) {
    unsigned int j;
    for(j=0;j<3;++j) {
        float p=*(volatile float *)(hero+0x10u+j*4u);
        float v=*(volatile float *)(rc3_base+0x00A0CFA0u+j*4u);
        if(!(p>-10000.0f && p<10000.0f && v>-100.0f && v<100.0f))return 0;
        velocity[j]=v;target[j]=p-0.75f*v;
    }
    target[3]=1.0f;velocity[3]=0.0f;return 1;
}

static void arena_nano_arrival_frame(ArenaNanoPickup *n,const float target[4],
                                     const float velocity[4]) {
    typedef uintptr_t (*LayerFn)(const float *,uint32_t,int,int,int,int,int,uintptr_t,float);
    typedef uintptr_t (*FollowFn)(const float *,const float *,uint32_t,int,int,int,int,uintptr_t,float);
    static const float angle_step[4]={-2.0f,-4.25f,1.25f,3.5f};
    static const float size_scale[4]={4.0f,5.0f,3.0f,6.0f};
    static const float height[4]={-0.25f,-0.1f,0.15f,0.3f};
    float point[4] __attribute__((aligned(16))),axis[4] __attribute__((aligned(16)));
    float step[3],length,base_z,scale,dt;
    uintptr_t texture35,texture3e,context;
    unsigned int i,j,eligible=0;
    int total,period,early;
    if(!n->arrived || !arena_nano_particle_hooks_ready || !arena_nano_child_valid(n))return;
    context=*(volatile uintptr_t *)(rc3_base+0x007FBCA0u);
    if(!arena_pickup_ptr(context,0xCCu) || !*(volatile uint8_t *)(context+0xC8u))return;
    arena_nano_particles_allocated(0); /* Observe changed pool base without touching a slot. */
    if(!arena_pickup_ptr(arena_nano_particle_pool,4096u*0x40u) ||
       *(volatile uintptr_t *)(rc3_base+0x00BAE784u+0x3Bu*4u)!=((rc3_base+0x001C76AEu)|1u) ||
       *(volatile uintptr_t *)(rc3_base+0x00BAE784u+0x3Cu*4u)!=((rc3_base+0x001C78B0u)|1u))return;
    texture35=*(volatile uintptr_t *)(rc3_base+0x00BAE9DCu+0x35u*4u);
    texture3e=*(volatile uintptr_t *)(rc3_base+0x00BAE9DCu+0x3Eu*4u);
    if(!arena_pickup_ptr(texture35,4u) || !arena_pickup_ptr(texture3e,4u))return;
    scale=*(volatile float *)(rc3_base+0x008155B4u);
    dt=*(volatile float *)(rc3_base+0x008155B8u);
    if(!(scale>0.0f && scale<=16.0f && dt>0.0f && dt<0.1f))return;
    total=(int)(90.5f*scale);period=(int)(255.5f*scale);early=(int)(48.5f*scale);
    if(total<=0 || period<=0)return;
    for(j=0;j<3u;++j) {
        float camera=*(volatile float *)(rc3_base+0x009D4F60u+j*4u);
        if(!(camera>-10000.0f && camera<10000.0f))return;
        axis[j]=camera-target[j];
    }
    axis[3]=0.0f;
    length=__builtin_sqrtf(axis[0]*axis[0]+axis[1]*axis[1]+axis[2]*axis[2]);
    for(j=0;j<3u;++j) {
        float direction=length>0.0f?axis[j]/length:0.0f;
        point[j]=target[j]-0.3f*direction;step[j]=-0.1f*direction;
        *(volatile float *)(n->child+0x10u+j*4u)=target[j];
    }
    point[3]=1.0f;base_z=point[2];
    *(volatile float *)(n->child+0xFCu)=0.5235987901687622f;
    for(i=0;i<4u;++i) {
        uintptr_t timer=n->pvar+0x44u+i*2u,particle;
        float angle,blend,progress,size;
        uint32_t color;
        int remaining,alpha,angle_byte;
        if(((int (*)(uintptr_t))((rc3_base+0x000210B0u)|1u))(timer))continue;
        remaining=*(volatile int16_t *)timer;
        angle=*(volatile float *)(n->pvar+0x50u+i*4u);
        if(remaining<0 || remaining>total || !(angle>=0.0f && angle<=255.0f))continue;
        if(remaining>early)eligible=1;
        angle+=angle_step[i];
        if(angle>=255.0f)angle-=255.0f;
        else if(angle<=0.0f)angle+=255.0f;
        *(volatile float *)(n->pvar+0x50u+i*4u)=angle;
        blend=0.5f-(float)(period-remaining)/(float)period;
        if(blend<0.0f)blend=-blend;
        color=((uint32_t (*)(uint32_t,uint32_t,float))((rc3_base+0x00022CF4u)|1u))(
            0x407F2020u,0x107F2020u,blend);
        progress=1.0f-(float)remaining/(float)total;
        alpha=((int (*)(float))((rc3_base+0x00022CBEu)|1u))(
            (float)((int32_t)color>>24)*(1.0f-progress));
        angle_byte=(uint8_t)((int (*)(float))((rc3_base+0x00022CBEu)|1u))(angle);
        color=(color&0x00FFFFFFu)|((uint32_t)alpha<<24);
        point[2]=base_z+height[i];size=size_scale[i]*progress;
        particle=((LayerFn)((rc3_base+0x001C759Au)|1u))(
            point,color,angle_byte,0x35,0,2,1,n->hero,size);
        if(arena_nano_particle_claim(particle,0x3Bu,n->hero)) {
            *(volatile uint8_t *)(particle+2u)=*(volatile uint8_t *)texture3e;
        }
        particle=((LayerFn)((rc3_base+0x001C759Au)|1u))(
            point,((uint32_t)alpha<<24)|0x00FFFFFFu,angle_byte,0x35,0,2,1,n->hero,size*0.7f);
        if(arena_nano_particle_claim(particle,0x3Bu,n->hero)) {
            *(volatile uint8_t *)(particle+2u)=*(volatile uint8_t *)texture3e;
        }
        for(j=0;j<3u;++j)point[j]+=step[j];
    }
    if(eligible && !((int (*)(int))((rc3_base+0x000D4B34u)|1u))(5)) {
        float v[4] __attribute__((aligned(16)));
        float multiplier=((float (*)(float,float))((rc3_base+0x000D4B62u)|1u))(dt,2.0f*dt);
        float angle=((float (*)(void))((rc3_base+0x000D4BEAu)|1u))();
        for(j=0;j<3u;++j)v[j]=velocity[j]*multiplier;
        v[3]=0.0f;
        ((void (*)(float *,const float *,const float *,float))((rc3_base+0x00022658u)|1u))(v,v,axis,angle);
        for(i=0;i<2u;++i) {
            int random=((int (*)(int))((rc3_base+0x000D4B34u)|1u))(255);
            uintptr_t particle=((FollowFn)((rc3_base+0x001C775Eu)|1u))(
                target,v,i?0x407F7F7Fu:0x50804040u,60,random,1,64,n->hero,i?0.2f:0.4f);
            arena_nano_particle_claim(particle,0x3Cu,n->hero);
        }
    }
}

static int arena_nano_begin_collect(ArenaNanoPickup *n,uintptr_t hero) {
    typedef void (*RotateFn)(float *,const float *,const float *,float);
    typedef void (*GravityOffsetFn)(const float *,float *,const float *,float);
    float target[4],velocity[4],direction[4],back[4],cross[3],side[4],rotated[4];
    float length,ticks;
    unsigned int i,j,active=0;
    if(!arena_nano_child_valid(n) || !arena_nano_target(hero,target,velocity))return 0;
    for(j=0;j<3;++j) {
        direction[j]=target[j]-*(volatile float *)(n->child+0x10u+j*4u);
        back[j]=-5.0f*velocity[j];
    }
    direction[3]=back[3]=0.0f;
    /* PS3 223AC0, Vita8119F8BC: the original gravity-relative half-unit offset. */
    ((GravityOffsetFn)((rc3_base+0x0019F8BCu)|1u))(
        (const float *)(n->child+0x10u),direction,direction,0.5f);
    cross[0]=back[1]*direction[2]-back[2]*direction[1];
    cross[1]=back[2]*direction[0]-back[0]*direction[2];
    cross[2]=back[0]*direction[1]-back[1]*direction[0];
    side[0]=direction[1]*cross[2]-direction[2]*cross[1];
    side[1]=direction[2]*cross[0]-direction[0]*cross[2];
    side[2]=direction[0]*cross[1]-direction[1]*cross[0];side[3]=0.0f;
    ((RotateFn)((rc3_base+0x00022658u)|1u))(side,side,direction,-1.5707963705062866f);
    length=__builtin_sqrtf(side[0]*side[0]+side[1]*side[1]+side[2]*side[2]);
    for(j=0;j<3;++j)side[j]=length>0.0f?side[j]*5.0f/length:0.0f;
    {
        ticks=*(volatile float *)(rc3_base+0x008155B4u);
        if(!(ticks>0.0f && ticks<=16.0f))return 0;
        n->consume_frames=(unsigned int)(300.5f*ticks);
    }
    n->hero=hero;n->arrived=0;
    for(i=0;i<4;++i) {
        ArenaNanoOrb *orb=&n->orb[i];
        uintptr_t sprite=*(volatile uintptr_t *)(n->pvar+0x30u+i*4u);
        if(!arena_pickup_ptr(sprite,0x40u))continue;
        ++active;
        orb->sprite=sprite;
        ((RotateFn)((rc3_base+0x00022658u)|1u))(rotated,side,direction,
            (float)i*0.44854962825775146f);
        for(j=0;j<3;++j) {
            orb->start[j]=*(volatile float *)(sprite+0x10u+j*4u);
            orb->control[j]=rotated[j]+0.5f*direction[j];
        }
        /* PS3 769520..55C rounds the random duration before native scaling,
         * then truncates: orb travel and the overall lifetime share the scale. */
        orb->total=(int)(ticks*(0.5f+(float)
            ((int (*)(int,int))((rc3_base+0x000D4B48u)|1u))(20,80)));
        orb->remaining=orb->total;
    }
    if(!active){n->consume_frames=0;return 0;}
    /* State3 is stripped on Vita: plugin advances only owned native orbs.
     * No PS3 owner layout is placed into pvar+4C. */
    *(volatile uint8_t *)(n->child+0x20u)=3;
    *(volatile uint8_t *)(n->child+0x30u)=0xFFu;
    return 1;
}

static float arena_nano_curve(float a,float b,float c,float d,float t) {
    /* Instruction-equivalent scalar polynomial from PS3 1FFBDC. */
    float delta=a-b,cubic=(d-c)-delta;
    return b+(c-a)*t+(delta-cubic)*t*t+cubic*t*t*t;
}

static void arena_nano_collect_frame(ArenaNanoPickup *n) {
    typedef uintptr_t (*ParticleFn)(const float *,int,int,int);
    typedef float (*RandomFloatFn)(float,float);
    uintptr_t hero=0;
    float target[4],velocity[4];
    unsigned int i,j,active=0;
    if(!n->consume_frames)return;
    if(!arena_nano_child_valid(n) || !arena_owner_chain_valid(0,&hero) ||
       hero!=n->hero || !arena_nano_target(hero,target,velocity)) {
        arena_nano_destroy(n,0);return;
    }
    /* PS3 768D38..48 services the shared orbit owner even during attraction.
     * Vita state3 jumps straight to8150DEE6; states2/4 still do this natively.
     * On expiry the retained state4 callback resumes ownership. */
    if(*(volatile uintptr_t *)(rc3_base+0x010ACCD0u)==n->child)
        ((void(*)(void))((rc3_base+0x0050D498u)|1u))();
    /* Original768D38..F68: maintenance, previously latched arrival, then
     * collection timer. An orb expiring below starts geometry NEXT update. */
    arena_nano_arrival_frame(n,target,velocity);
    --n->consume_frames;
    if(!n->consume_frames){arena_nano_destroy(n,0);return;}
    for(i=0;i<4;++i) {
        ArenaNanoOrb *orb=&n->orb[i];
        uintptr_t sprite=orb->sprite,trail;
        float t,point[4];
        if(!sprite || *(volatile uintptr_t *)(n->pvar+0x30u+i*4u)!=sprite)continue;
        if(--orb->remaining<=0) {
            ((void (*)(uintptr_t))((rc3_base+0x000B7CE8u)|1u))(sprite);
            *(volatile uintptr_t *)(n->pvar+0x30u+i*4u)=0;orb->sprite=0;
            if(*(volatile uintptr_t *)(rc3_base+0x010ACCD0u))n->arrived=1;
            continue;
        }
        ++active;t=1.0f-(float)orb->remaining/(float)orb->total;
        for(j=0;j<3;++j) {
            float v=arena_nano_curve(orb->start[j]-orb->control[j],orb->start[j],
                                    target[j],target[j]-orb->control[j],t);
            *(volatile float *)(sprite+0x10u+j*4u)=v;
            point[j]=v+((RandomFloatFn)((rc3_base+0x000D4B9Eu)|1u))(0.0f,0.01f);
        }
        point[3]=1.0f;
        trail=((ParticleFn)((rc3_base+0x001C7EB6u)|1u))(point,20,0,0);
        if(trail) {
            *(volatile uint32_t *)(trail+4u)=0x7F7F4040u;
            *(volatile uint32_t *)(trail+0x0Cu)=0x461C4000u;
        }
    }
    /* Collection lifetime is independent of the final orb and attached
     * particle lifetime; native3B/3C callbacks own their ordinary expiry. */
    (void)active;
}

static int arena_health_pickup_frame(int index,uintptr_t m,uintptr_t pvar) {
    ArenaNanoPickup *n;
    uintptr_t hero=0,hit;
    int current,maximum;
    if(*(volatile uint16_t *)(m+0xAAu)!=0x1AF2u)return 0;
    if(index<0 || index>=ARENA_CRATE_MAX || arena_match_phase!=ARENA_PHASE_RUNNING)return 1;
    n=&arena_nano[index];
    if(n->crate && n->crate!=m)arena_nano_destroy(n,1);
    n->crate=m;
    arena_nano_collect_frame(n);
    arena_nano_emit_frame(n);
    ++n->diag_frames;
    if(n->diag_frames==30u || n->diag_frames==60u || n->diag_frames==120u)
        arena_nano_diagnostic(n,"initial");
    if(arena_crates[index].state==6)return 1; /* authored unavailable */
    if(arena_crates[index].state==1) {
        arena_nano_spawn(n,pvar);
        hit=arena_pickup_hit(m);
        if(!hit)return 1;
        arena_pickup_break(index,m,hit);
        arena_nano_diagnostic(n,"broken");
        append_log("Arena Nanotech: health crate broken; pickup remains until injured player collects.\n");
    }
    if(arena_crates[index].state==4) {
        arena_nano_spawn(n,pvar);
        if(n->diag_frames%180u==0u && n->diag_waits++<6u)
            arena_nano_diagnostic(n,"awaiting collection");
        if(!arena_pickup_local(&hero))return 1;
        if(!arena_nano_child_valid(n) || *(volatile uint8_t *)(n->child+0x20u)!=2u)
            return 1;
        if(*(volatile uintptr_t *)(pvar+0x78u)!=n->child)return 1;
        /* Wait until the retained native emitter has produced its first orb. */
        if(!*(volatile uintptr_t *)(n->pvar+0x30u) &&
           !*(volatile uintptr_t *)(n->pvar+0x34u) &&
           !*(volatile uintptr_t *)(n->pvar+0x38u) &&
           !*(volatile uintptr_t *)(n->pvar+0x3Cu))return 1;
        current=*(volatile int *)(rc3_base+0x00A0F700u);
        maximum=*(volatile int *)(rc3_base+0x00816510u);
        if(current<=0 || maximum<=0 || maximum>100000 || current>=maximum)return 1;
        if(!arena_pickup_near(hero,m))return 1;
        if(!arena_nano_begin_collect(n,hero))return 1;
        *(volatile uintptr_t *)(pvar+0x78u)=0;
        *(volatile int *)(rc3_base+0x00A0F700u)=maximum;
        arena_pickup_consume(index,m);
        append_log("Arena Nanotech: full heal; native orb attraction started; respawn timer begins.\n");
    } else if(arena_pickup_respawn_ready(index,pvar)) {
        arena_nano_destroy(n,0);n->attempts=n->retry_frame=0;
        arena_pickup_restore(index,m,pvar);
        arena_nano_spawn(n,pvar);
        append_log("Arena Nanotech: health crate and original Nanotech respawned.\n");
    }
    return 1;
}

typedef struct {
    uintptr_t crate,child,descriptor;
    unsigned int retry_frame,attempts,logs;
} ArenaWeaponDrop;
static ArenaWeaponDrop arena_weapon_drops[ARENA_CRATE_MAX];

static int arena_drop_valid(ArenaWeaponDrop *d) {
    uintptr_t p;
    if(!arena_pickup_moby(d->crate,0) || !arena_pickup_moby(d->child,1) ||
       *(volatile uint16_t *)(d->crate+0xAAu)!=0x1ABCu ||
       *(volatile uint16_t *)(d->child+0xAAu)!=0x1096u ||
       *(volatile uintptr_t *)(d->child+0x24u)!=d->descriptor ||
       *(volatile uintptr_t *)(d->child+0x64u) ||
       *(volatile uintptr_t *)(d->child+0x68u))return 0;
    p=arena_crate_health_pvar(d->crate);
    return p && *(volatile uintptr_t *)(p+0x78u)==d->child &&
        arena_pickup_model(0x1096u)==d->descriptor;
}
static void arena_drop_destroy(ArenaWeaponDrop *d) {
    if(arena_drop_valid(d)) {
        uintptr_t p=*(volatile uintptr_t *)(d->crate+0x68u);
        ((void(*)(uintptr_t))((rc3_base+0x00178AACu)|1u))(d->child);
        *(volatile uintptr_t *)(p+0x78u)=0;
    }
    d->child=d->descriptor=0;
}
static void arena_drop_release_all(void) {
    unsigned int i;
    for(i=0;i<ARENA_CRATE_MAX;++i)arena_drop_destroy(&arena_weapon_drops[i]);
    memset(arena_weapon_drops,0,sizeof(arena_weapon_drops));
}
static int arena_pickup_crate_reset(int index,uintptr_t moby,uintptr_t pvar) {
    ArenaWeaponDrop *d;
    if(index<0 || index>=ARENA_CRATE_MAX || !arena_pickup_generation_valid())return 0;
    d=&arena_weapon_drops[index];
    if(d->child) {
        if(d->crate!=moby || !arena_drop_valid(d))return 0;
        arena_drop_destroy(d);
    }
    if(*(volatile uintptr_t *)(pvar+0x78u))return 0;
    memset(d,0,sizeof(*d));
    return 1;
}
static int arena_drop_spawn(ArenaWeaponDrop *d,uintptr_t pvar) {
    uintptr_t model,child;
    float up[3],length,angle;
    uint16_t flags;
    unsigned int j;
    if(arena_drop_valid(d))return 1;
    if(d->child || *(volatile uintptr_t *)(pvar+0x78u) ||
       (d->attempts && (int32_t)(arena_pickups_frame-d->retry_frame)<0))return 0;
    ++d->attempts;d->retry_frame=arena_pickups_frame+60u;
    model=arena_pickup_model(0x1096u);
    if(!arena_weapon_available(111u) || !model ||
       *(volatile uint8_t *)(model+0xCu)<=1u ||
       !arena_pickup_ptr(*(volatile uintptr_t *)(model+0x4Cu),0x20u) ||
       model==*(volatile uintptr_t *)(rc3_base+ARENA_GSTREAM_OFFSET+0x40u)) {
        if(d->logs++<3u)
            append_log("Arena Flux pickup: independent1096 art/animation or native111 route unavailable; no grant/timer.\n");
        return 0;
    }
    length=0.0f;
    for(j=0;j<3u;++j) {
        up[j]=*(volatile float *)(d->crate+0xE0u+j*4u);
        if(!(up[j]>=-2.0f && up[j]<=2.0f))return 0;
        length+=up[j]*up[j];
        if(!arena_jump_finite(*(volatile float *)(d->crate+0x10u+j*4u)))return 0;
    }
    length=__builtin_sqrtf(length);
    angle=*(volatile uint32_t *)(d->crate+0xF0u)?
        *(volatile float *)(d->crate+0xF0u):*(volatile float *)(d->crate+0xF4u);
    if(!arena_jump_finite(angle))return 0;
    child=((uintptr_t(*)(unsigned int,unsigned int))((rc3_base+0x001789C4u)|1u))(0x1096u,0);
    if(!child) {
        if(d->logs++<3u)append_log("Arena Flux pickup: native allocation failed; retrying visible drop, no grant/timer.\n");
        return 0;
    }
    if(!arena_pickup_moby(child,1) ||
       *(volatile uint16_t *)(child+0xAAu)!=0x1096u ||
       *(volatile uintptr_t *)(child+0x24u)!=model ||
       *(volatile uintptr_t *)(child+0x68u)) {
        /* Do not call a destructor on an unvalidated foreign allocation. */
        d->child=child;
        append_log("Arena Flux pickup: unexpected constructor result; this drop is blocked until release.\n");
        return 0;
    }
    /* PS3 739ECC..739FFC. This is cosmetic pvar0 art, not a held controller. */
    *(volatile uintptr_t *)(child+0x64u)=0;
    flags=(uint16_t)(*(volatile uint16_t *)(child+0x34u)&~2u);
    *(volatile uint8_t *)(child+0x30u)=*(volatile uint8_t *)(d->crate+0x30u);
    *(volatile uint16_t *)(child+0x32u)=*(volatile uint16_t *)(d->crate+0x32u);
    for(j=0;j<3u;++j)
        *(volatile float *)(child+0x10u+j*4u)=
            *(volatile float *)(d->crate+0x10u+j*4u)+(length>0.0f?0.75f*up[j]/length:0.0f);
    *(volatile uint32_t *)(child+0x1Cu)=*(volatile uint32_t *)(d->crate+0x1Cu);
    *(volatile uint32_t *)(child+0xF0u)=0;
    *(volatile uint32_t *)(child+0xF8u)=0;
    {
        union { uint32_t bits;float value; } pitch={0xBFC8F5C3u};
        *(volatile float *)(child+0xF4u)=pitch.value+angle;
    }
    *(volatile uint16_t *)(child+0x34u)=
        (uint16_t)((flags&~0x41u)|(*(volatile uint16_t *)(model+0x44u)&0x1000u));
    *(volatile uintptr_t *)(child+0x98u)=*(volatile uintptr_t *)(model+0x10u);
    ((void(*)(uintptr_t,int,int,int))((rc3_base+0x00181316u)|1u))(child,1,0,0);
    ((void(*)(uintptr_t))((rc3_base+0x000B4C28u)|1u))(child);
    d->child=child;d->descriptor=model;
    *(volatile uintptr_t *)(pvar+0x78u)=child;
    append_log("Arena Flux pickup: original1096 world model/animation1 spawned independently of held stream.\n");
    return 1;
}
static int arena_drop_animate(ArenaWeaponDrop *d) {
    float axis[4] __attribute__((aligned(16)));
    float q[4] __attribute__((aligned(16)));
    float v[4] __attribute__((aligned(16)));
    float result[3],length=0.0f;
    float dt=*(volatile float *)(rc3_base+0x008155B8u);
    unsigned int j;
    if(!arena_drop_valid(d) || !(dt>0.0f && dt<0.1f))return 0;
    for(j=0;j<4u;++j) {
        axis[j]=*(volatile float *)(d->crate+0xE0u+j*4u);
        if(!arena_jump_finite(axis[j]))return 0;
        if(j<3u)length+=axis[j]*axis[j];
    }
    for(j=0;j<3u;++j) {
        /* Original73C010..38 uses the engine-updated origin at Moby+0. */
        v[j]=*(volatile float *)(d->child+0x10u+j*4u)-
            *(volatile float *)(d->child+j*4u)*0.0009765625f;
        if(!arena_jump_finite(v[j]))return 0;
    }
    v[3]=1.0f;
    ((void(*)(float *,const float *,float))((rc3_base+0x0018F6DAu)|1u))(
        q,axis,4.71238899230957f*dt);
    ((void(*)(float *,const float *,const float *))((rc3_base+0x000225C8u)|1u))(v,v,q);
    length=__builtin_sqrtf(length);
    for(j=0;j<3u;++j) {
        result[j]=*(volatile float *)(d->crate+0x10u+j*4u)+v[j]+
            (length>0.0f?0.75f*axis[j]/length:0.0f);
        if(!arena_jump_finite(result[j]))return 0;
    }
    *(volatile float *)(d->child+0xF8u)=
        ((float(*)(float,float))((rc3_base+0x00022B58u)|1u))(
            *(volatile float *)(d->child+0xF8u),4.71238899230957f*dt);
    for(j=0;j<3u;++j)*(volatile float *)(d->child+0x10u+j*4u)=result[j];
    *(volatile uint32_t *)(d->child+0x1Cu)=*(volatile uint32_t *)(d->crate+0x1Cu);
    return 1;
}
static int arena_weapon_pickup_frame(int index,uintptr_t moby,uintptr_t pvar) {
    ArenaWeaponDrop *d;
    uintptr_t hit,hero=0;
    if(*(volatile uint16_t *)(moby+0xAAu)!=0x1ABCu)return 0;
    if(index<0 || index>=ARENA_CRATE_MAX || !arena_pickup_generation_valid())return 1;
    d=&arena_weapon_drops[index];
    if(d->crate && d->crate!=moby)return 1;
    d->crate=moby;
    if(arena_crates[index].state==6)return 1;
    if(arena_crates[index].state==1) {
        hit=arena_pickup_hit(moby);
        if(!hit)return 1;
        arena_pickup_break(index,moby,hit);
        append_log("Arena Flux pickup: genuine crate hit; awaiting visible drop and world collection.\n");
    }
    if(arena_crates[index].state==4) {
        if(!arena_drop_spawn(d,pvar) || !arena_drop_animate(d) ||
           !arena_pickup_local(&hero) || !arena_pickup_near(hero,moby))return 1;
        if(!arena_weapon_grant(111u,"authored1ABC world collection")) {
            if(d->logs++<3u)append_log("Arena Flux pickup: inventory preflight failed; visible item retained.\n");
            return 1;
        }
        arena_drop_destroy(d);
        arena_pickup_consume(index,moby);
    } else if(arena_pickup_respawn_ready(index,pvar)) {
        arena_drop_destroy(d);
        d->attempts=d->retry_frame=0;
        arena_pickup_restore(index,moby,pvar);
        append_log("Arena Flux pickup: authored consumed-item timer restored crate.\n");
    }
    return 1;
}

enum { ARENA_PAD_MAX = 4 };
typedef struct {
    uintptr_t moby, pvar, descriptor, collector;
    uint8_t saved_pvar[0x50];
    uint8_t saved_state, saved_previous, saved_entry;
    uint16_t saved_age;
    unsigned int state, added, base_blocked, logs, draws, draw_reported;
} ArenaMapPad;
static ArenaMapPad arena_pads[ARENA_PAD_MAX];
static int arena_pad_count = -1;

static int arena_pad_valid(ArenaMapPad *p) {
    unsigned int cls;
    if(!arena_pickup_moby(p->moby, 0) || !arena_pickup_ptr(p->pvar, 0x60u) ||
       *(volatile uintptr_t *)(p->moby + 0x68u) != p->pvar ||
       *(volatile uintptr_t *)(p->moby + 0x24u) != p->descriptor ||
       *(volatile uint8_t *)(p->moby + 0x20u) != p->state) return 0;
    cls = *(volatile uint16_t *)(p->moby + 0xAAu);
    return (cls == 0x1388u || cls == 0x15EEu) &&
           *(volatile uintptr_t *)(p->moby + 0x64u) ==
               ((rc3_base + (cls == 0x1388u ? 0x003143D0u : 0x0032A5E8u)) | 1u) &&
           arena_pickup_model(cls) == p->descriptor;
}
static int arena_pad_chain(ArenaMapPad *p, int require_record) {
    uintptr_t link = *(volatile uintptr_t *)(p->moby + 0x54u);
    unsigned int n, found = 0;
    for(n = 0; link && n < 32u; ++n) {
        if(!arena_pickup_ptr(link, 0x40u)) return 0;
        if(link == p->pvar + 0x10u) ++found;
        link = *(volatile uintptr_t *)(link + 8u);
    }
    return !link && found == (unsigned int)require_record;
}
static void arena_pad_release_all(void) {
    int i;
    for(i = 0; i < arena_pad_count; ++i) {
        ArenaMapPad *p = &arena_pads[i];
        if(!arena_pad_valid(p) || !arena_pad_chain(p, p->added != 0u)) continue;
        if(p->added) {
            if(*(volatile uint32_t *)(p->pvar + 0x14u) != 0x70000040u) continue;
            ((void (*)(uintptr_t, uintptr_t))((rc3_base + 0x00178A72u) | 1u))(
                p->moby, p->pvar + 0x10u);
        } else if(*(volatile uint8_t *)(p->pvar + 0x11u) != p->saved_pvar[0x11u])
            continue;
        memcpy((void *)p->pvar, p->saved_pvar, sizeof(p->saved_pvar));
        *(volatile uint8_t *)(p->moby + 0x20u) = p->saved_state;
        *(volatile uint8_t *)(p->moby + 0x94u) = p->saved_previous;
        *(volatile uint8_t *)(p->moby + 0xBEu) =
            (uint8_t)((*(volatile uint8_t *)(p->moby + 0xBEu) & ~1u) | (p->saved_entry & 1u));
        *(volatile uint16_t *)(p->moby + 0x96u) = p->saved_age;
    }
    memset(arena_pads, 0, sizeof(arena_pads));
    arena_pad_count = -1;
}
static void arena_pad_discover(void) {
    uintptr_t m;
    arena_pad_count = 0;
    for(m = arena_pickups_span; m < arena_pickups_end; m += 0x100u) {
        unsigned int cls = *(volatile uint16_t *)(m + 0xAAu);
        ArenaMapPad candidate, *p;
        uintptr_t table, entry;
        if(cls != 0x1388u && cls != 0x15EEu) continue;
        if(arena_pad_count >= ARENA_PAD_MAX) break;
        memset(&candidate, 0, sizeof(candidate));
        candidate.moby = m;
        candidate.pvar = *(volatile uintptr_t *)(m + 0x68u);
        candidate.descriptor = arena_pickup_model(cls);
        if(!candidate.descriptor || !arena_pad_valid(&candidate) ||
           *(volatile uint8_t *)(candidate.pvar + 0x11u) ||
           !arena_pad_chain(&candidate, 0)) {
            append_log("Arena pad: foreign state/callback or missing model; pad controller not acquired.\n");
            continue;
        }
        table = *(volatile uintptr_t *)(candidate.descriptor + 0x1Cu);
        if(!arena_pickup_ptr(table, 8u) || *(volatile unsigned int *)table != 1u) {
            append_log("Arena pad: original attachment table unavailable; pad controller not acquired.\n");
            continue;
        }
        entry = *(volatile uintptr_t *)(table + 4u);
        if(!arena_pickup_ptr(entry, 8u) ||
           *(volatile uint8_t *)entry != 2u || *(volatile uint8_t *)(entry + 6u) != 1u) {
            append_log("Arena pad: original attachment binding unavailable; pad controller not acquired.\n");
            continue;
        }
        p = &arena_pads[arena_pad_count++];
        *p = candidate;
        memcpy(p->saved_pvar, (const void *)p->pvar, sizeof(p->saved_pvar));
        p->saved_state = *(volatile uint8_t *)(m + 0x20u);
        p->saved_previous = *(volatile uint8_t *)(m + 0x94u);
        p->saved_entry = *(volatile uint8_t *)(m + 0xBEu);
        p->saved_age = *(volatile uint16_t *)(m + 0x96u);
    }
    append_log("Arena pads: original Siege supplies rule enabled; combat-time base authority remains deferred.\n");
}
static int arena_pad_texture_ready(void) {
    uintptr_t texture, lookup = *(volatile uintptr_t *)(rc3_base + 0x00B5FC74u);
    if(!arena_pickup_ptr(lookup, 0x50u)) return 0;
    texture = ((uintptr_t (*)(int))((rc3_base + 0x000E4BB4u) | 1u))(0x13);
    return arena_pickup_ptr(texture, 0x74u) &&
           arena_pickup_ptr(*(volatile uintptr_t *)texture, 0x40u);
}
static void arena_pad_draw(uintptr_t moby) {
    int i;
    if(arena_match_phase != ARENA_PHASE_RUNNING || !arena_pickup_generation_valid()) return;
    for(i = 0; i < arena_pad_count; ++i) {
        ArenaMapPad *p = &arena_pads[i];
        if(p->moby != moby || !p->added || p->state != 2u ||
           !arena_pad_valid(p) || !arena_pad_texture_ready()) continue;
        ++p->draws;
        ((void (*)(uintptr_t))((rc3_base +
                                (*(volatile uint16_t *)(moby + 0xAAu) == 0x1388u ? 0x003143D2u : 0x0032A5EAu)) |
                               1u))(moby);
        return;
    }
}
static int arena_pad_base_available(ArenaMapPad *p, ArenaSiegeSample samples[2], int valid) {
    uint32_t index = *(volatile uint32_t *)(p->pvar + 0x50u);
    uintptr_t base, lp;
    unsigned int i;
    if(p->base_blocked || !valid || index >= (arena_pickups_end - arena_pickups_span) / 0x100u) return 0;
    base = arena_pickups_span + index * 0x100u;
    for(i = 0; i < 2u; ++i)
        if(samples[i].light == base) break;
    if(i == 2u || !arena_pickup_moby(base, 0) ||
       *(volatile uint16_t *)(base + 0xAAu) != 0x0CBEu) return 0;
    lp = *(volatile uintptr_t *)(base + 0x68u);
    if(!arena_pickup_ptr(lp, 0xBCu)) return 0;
    /* PS3 40EA70 uses40/B8, NOT base color or HP. Their MP event producer
     * is stripped. Native HP changing is a conservative stop, never a
     * substitute event or permission to re-enable an uncertain base. */
    if(*(volatile uint32_t *)(lp + 0x40u) ||
       *(volatile int32_t *)(lp + 0xB8u) > 2 ||
       samples[i].current != samples[i].maximum) {
        p->base_blocked = 1;
        append_log("Arena pad: base authority changed; further grants disabled pending original MP base-event restoration.\n");
        return 0;
    }
    return 1;
}
static void arena_pad_set_state(ArenaMapPad *p, unsigned int state) {
    ((void (*)(uintptr_t, int, int))((rc3_base + MOBY_SET_STATE_OFFSET) | 1u))(p->moby, (int)state, -1);
    p->state = state;
}
static void arena_pad_service(void) {
    ArenaSiegeSample samples[2];
    uintptr_t hero = 0;
    int i, base_valid, local;
    float dt = *(volatile float *)(rc3_base + 0x008155B8u);
    if(!(dt > 0.0f && dt < 0.1f)) return;
    if(arena_pad_count < 0) arena_pad_discover();
    base_valid = arena_siege_sample(samples);
    local = arena_pickup_local(&hero);
    for(i = 0; i < arena_pad_count; ++i) {
        ArenaMapPad *p = &arena_pads[i];
        float point[4] __attribute__((aligned(16)));
        unsigned int j, age;
        int available, contact, awarded = 0;
        if(!arena_pad_valid(p)) continue;
        age = *(volatile uint16_t *)(p->moby + 0x96u);
        if(age < 0x7FFDu) *(volatile uint16_t *)(p->moby + 0x96u) = (uint16_t)(age + 1u);
        for(j = 0; j < 3u; ++j)
            point[j] = *(volatile float *)(p->moby + 0x10u + j * 4u);
        point[3] = 2.0f;
        if(!arena_pickup_ptr(*(volatile uintptr_t *)(rc3_base + 0x007FBC74u), 0x220u) ||
           ((int (*)(const float *, float))((rc3_base + 0x00022DF8u) | 1u))(
               point, (float)*(volatile uint8_t *)(p->moby + 0x30u)) < 0) {
            *(volatile uint32_t *)(p->pvar + 8u) = 0;
            continue;
        }
        if(!arena_pad_texture_ready()) {
            if(p->logs++ < 2u) append_log("Arena pad: native logical texture13 unavailable; collection/presentation deferred.\n");
            continue;
        }
        if(!p->added) {
            if(p->state != 0u || !arena_pad_chain(p, 0) ||
               *(volatile uint8_t *)(p->pvar + 0x11u)) continue;
            ((void (*)(uintptr_t, int, uintptr_t))((rc3_base + 0x0017A2D6u) | 1u))(
                p->moby, 0, p->pvar + 0x10u);
            if(!arena_pad_chain(p, 1) ||
               *(volatile uint32_t *)(p->pvar + 0x14u) != 0x70000040u) continue;
            p->added = 1;
            arena_pad_set_state(p, 1u);
            append_log("Arena pad: original model attachment acquired; native rotation/effect controller active.\n");
        }
        available = arena_pad_base_available(p, samples, base_valid);
        contact = local && *(volatile uintptr_t *)(rc3_base + 0x00A0CEB0u + 0x35Cu) == p->moby &&
                  *(volatile int16_t *)(rc3_base + 0x00A0CEB0u + 0x36Eu) == 0;
        if(p->state == 1u) {
            if(p->collector) {
                if(!contact || hero != p->collector) p->collector = 0;
            } else if(contact && available) {
                if(!*(volatile uint32_t *)(p->pvar + 8u)) {
                    if(*(volatile uint16_t *)(p->moby + 0xAAu) == 0x1388u) {
                        if(arena_weapon_owned(47u))
                            awarded |= arena_weapon_grant(47u, "authored ammo pad");
                        if(arena_weapon_owned(111u))
                            awarded |= arena_weapon_grant(111u, "authored ammo pad");
                    } else {
                        int hp = *(volatile int *)(rc3_base + 0x00A0F700u);
                        int max = *(volatile int *)(rc3_base + 0x00816510u);
                        if(hp > 0 && max > hp && max <= 100000) {
                            *(volatile int *)(rc3_base + 0x00A0F700u) = max;
                            awarded = 1;
                        }
                    }
                    if(awarded) {
                        *(volatile uint32_t *)(p->pvar + 8u) = 1;
                        p->collector = hero;
                        arena_pickup_sound(p->moby, 0);
                        arena_pad_set_state(p, 2u);
                        append_log("Arena pad: genuine supported contact collected supply; original activation effect queued next tick.\n");
                    }
                }
            } else
                *(volatile uint32_t *)(p->pvar + 8u) = 0;
        } else if(p->state == 2u) {
            if(((int (*)(uintptr_t))((rc3_base + 0x001AB322u) | 1u))(p->moby))
                *(volatile float *)p->pvar = 0.0f;
            if(*(volatile float *)p->pvar < 0.85f) {
                ((void (*)(uintptr_t, uintptr_t))((rc3_base + 0x000E6F24u) | 1u))(
                    (uintptr_t)arena_pad_draw, p->moby);
                ((float (*)(float *, float, float))((rc3_base + 0x0018C034u) | 1u))(
                    (float *)p->pvar, 0.85f, 2.0f * dt);
            } else
                arena_pad_set_state(p, 1u);
        }
        *(volatile float *)(p->pvar + 0x30u) = available ? 1.0f : 0.0f;
        ((void (*)(float *, int, float))((rc3_base + 0x000221C2u) | 1u))(
            (float *)(p->pvar + 0x20u), 2, *(volatile float *)(p->pvar + 4u));
        *(volatile float *)(p->pvar + 4u) =
            ((float (*)(float, float))((rc3_base + 0x00022BB0u) | 1u))(
                *(volatile float *)(p->pvar + 4u), 3.4906585216522217f * dt);
        if(p->draws && !p->draw_reported) {
            p->draw_reported = 1;
            append_log("Arena pad: original activation renderer executed (visual/audio acceptance still requires observation).\n");
        }
    }
}
