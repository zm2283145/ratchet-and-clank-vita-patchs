/* Temporary bounded crate-hit observations. All hooks forward native calls;
 * records are flushed from the ordinary arena poll, never inside collision.
 * Include at EOF. Declare four callout prototypes near arena_crate_service. */
typedef struct ArenaCrateHitObservation {
    uintptr_t target, attacker;
    uint32_t frame, type, damage, health;
    uint16_t oclass, flags;
    uint8_t source, slot, accepted, state;
    float hero_x, hero_y, crate_x, crate_y;
    float endpoints[12];
} ArenaCrateHitObservation;

enum { ARENA_CRATE_DIAG_RING = 32, ARENA_CRATE_DIAG_LIMIT = 192,
       ARENA_CRATE_DIAG_SWEEPS = 96, ARENA_CRATE_DIAG_SAMPLES = 64 };
static ArenaCrateHitObservation arena_crate_diag_ring[ARENA_CRATE_DIAG_RING];
static unsigned int arena_crate_diag_count, arena_crate_diag_total;
static unsigned int arena_crate_diag_frame, arena_crate_diag_dropped;
static unsigned int arena_crate_diag_sample_frame;
static unsigned int arena_crate_diag_events, arena_crate_diag_sweeps;
static unsigned int arena_crate_diag_samples;
static int arena_crate_diag_attempted;
static tai_hook_ref_t arena_crate_diag_refs[3];
static SceUID arena_crate_diag_uids[3] = {-1, -1, -1};

static int arena_crate_diag_pointer(uintptr_t p, unsigned int size) {
    return p >= 0x80000000u && p <= 0xA0000000u-size && !(p&3u);
}

static ArenaCrateHitObservation *arena_crate_diag_record(uintptr_t m,
                                                       unsigned int source) {
    uintptr_t first, last, hero, pvar;
    ArenaCrateHitObservation *r;
    if(arena_match_phase!=ARENA_PHASE_RUNNING) return NULL;
    if(source=='S') {
        if(arena_crate_diag_samples>=ARENA_CRATE_DIAG_SAMPLES) return NULL;
    } else if(source=='W') {
        if(arena_crate_diag_sweeps>=ARENA_CRATE_DIAG_SWEEPS) return NULL;
    } else if(arena_crate_diag_events>=ARENA_CRATE_DIAG_LIMIT) return NULL;
    first=*(volatile uintptr_t *)(rc3_base+0x00B8F2A0u);
    last=*(volatile uintptr_t *)(rc3_base+0x00B8F2A4u);
    if(!arena_crate_diag_pointer(first,0x100u) || last<=first ||
       last>0xA0000000u || last-first>0x00400000u ||
       m<first || m>=last || ((m-first)&0xFFu) ||
       !is_arena_crate_class(*(volatile uint16_t *)(m+0xAAu))) return NULL;
    if(arena_crate_diag_count>=ARENA_CRATE_DIAG_RING) {
        ++arena_crate_diag_dropped;
        return NULL;
    }
    r=&arena_crate_diag_ring[arena_crate_diag_count++];
    ++arena_crate_diag_total;
    if(source=='S') ++arena_crate_diag_samples;
    else if(source=='W') ++arena_crate_diag_sweeps;
    else ++arena_crate_diag_events;
    memset(r,0,sizeof(*r));
    r->source=(uint8_t)source;
    r->frame=arena_crate_diag_frame;
    r->target=m;
    r->oclass=*(volatile uint16_t *)(m+0xAAu);
    r->flags=*(volatile uint16_t *)(m+0x34u);
    r->state=*(volatile uint8_t *)(m+0x20u);
    r->slot=*(volatile uint8_t *)(m+0xA8u);
    r->crate_x=*(volatile float *)(m+0x10u);
    r->crate_y=*(volatile float *)(m+0x14u);
    hero=*(volatile uintptr_t *)(rc3_base+0x00A0F470u);
    if(arena_crate_diag_pointer(hero,0x100u)) {
        r->hero_x=*(volatile float *)(hero+0x10u);
        r->hero_y=*(volatile float *)(hero+0x14u);
    }
    pvar=arena_crate_health_pvar(m);
    if(pvar) r->health=*(volatile uint32_t *)(pvar+0x30u);
    return r;
}

static void arena_crate_diag_produced(uintptr_t m, uintptr_t descriptor,
                                      unsigned int source) {
    ArenaCrateHitObservation *r;
    if(!arena_crate_diag_pointer(descriptor,0x2Cu)) return;
    r=arena_crate_diag_record(m,source);
    if(!r) return;
    r->attacker=*(volatile uintptr_t *)(descriptor+0x10u);
    r->type=*(volatile uint32_t *)(descriptor+0x14u);
    r->damage=*(volatile uint32_t *)(descriptor+0x1Cu);
}

static void arena_crate_diag_forward(unsigned int which, uintptr_t m,
                                     uintptr_t descriptor) {
    typedef void (*Fn)(uintptr_t,uintptr_t);
    struct _tai_hook_user *current=
        (struct _tai_hook_user *)arena_crate_diag_refs[which];
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    Fn function=(Fn)(next ? next->func : current->old);
    function(m,descriptor);
    arena_crate_diag_produced(m,descriptor,which ? 'G' : 'R');
}
static void arena_crate_diag_ray(uintptr_t m,uintptr_t descriptor) {
    arena_crate_diag_forward(0,m,descriptor);
}
static void arena_crate_diag_generic(uintptr_t m,uintptr_t descriptor) {
    arena_crate_diag_forward(1,m,descriptor);
}

/* Native wrench81559C86 passes four segment endpoint vectors, excluded owner,
 * damage descriptor and five interpolation steps. Observe returned collision
 * and untouched inputs; do not alter sweep or synthesize any hit. */
static int arena_crate_diag_sweep(uintptr_t a,uintptr_t b,uintptr_t previous_a,
                                 uintptr_t previous_b,uintptr_t owner,
                                 uintptr_t descriptor,unsigned int steps) {
    typedef int (*Fn)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,
                     uintptr_t,unsigned int);
    struct _tai_hook_user *current=(struct _tai_hook_user *)arena_crate_diag_refs[2];
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    Fn function=(Fn)(next?next->func:current->old);
    int result=function(a,b,previous_a,previous_b,owner,descriptor,steps);
    uintptr_t hero,nearest=0;
    float best=36.0f;
    unsigned int i,j;
    uintptr_t points[4]={a,b,previous_a,previous_b};
    ArenaCrateHitObservation *r;
    if(steps!=5u || arena_match_phase!=ARENA_PHASE_RUNNING ||
       arena_crate_diag_sweeps>=ARENA_CRATE_DIAG_SWEEPS ||
       !arena_crate_diag_pointer(descriptor,0x2Cu) ||
       !(*(volatile uint32_t *)(descriptor+0x14u)&0x10000u)) return result;
    for(i=0;i<4;++i) if(!arena_crate_diag_pointer(points[i],16u)) return result;
    hero=*(volatile uintptr_t *)(rc3_base+0x00A0F470u);
    if(!arena_crate_diag_pointer(hero,0x100u)) return result;
    for(i=0;i<(unsigned int)(arena_crate_count>0?arena_crate_count:0);++i) {
        uintptr_t m=arena_crates[i].moby;
        float dx,dy,dz,distance;
        if(arena_crates[i].state!=1 || !arena_crate_health_pvar(m)) continue;
        dx=*(volatile float *)(hero+0x10u)-*(volatile float *)(m+0x10u);
        dy=*(volatile float *)(hero+0x14u)-*(volatile float *)(m+0x14u);
        dz=*(volatile float *)(hero+0x18u)-*(volatile float *)(m+0x18u);
        distance=dx*dx+dy*dy+dz*dz;
        if(distance<best) { best=distance; nearest=m; }
    }
    if(!nearest) return result;
    r=arena_crate_diag_record(nearest,'W');
    if(!r) return result;
    r->accepted=(uint8_t)(result!=0);
    r->attacker=result?*(volatile uintptr_t *)(rc3_base+0x00B53E98u):0;
    r->type=*(volatile uint32_t *)(descriptor+0x14u);
    r->damage=*(volatile uint32_t *)(descriptor+0x1Cu);
    for(i=0;i<4;++i) for(j=0;j<3;++j)
        r->endpoints[i*3+j]=*(volatile float *)(points[i]+j*4u);
    return result;
}

/* Called immediately after GetHitEvent, BEFORE clearing A8. raw_slot must be
 * captured before GetHitEvent because it clears mismatching event masks. */
static void arena_crate_diag_poll(uintptr_t m,unsigned int raw_slot,
                                  uintptr_t accepted_hit) {
    ArenaCrateHitObservation *r;
    uintptr_t event;
    if(raw_slot>=64u) return;
    r=arena_crate_diag_record(m,'C');
    if(!r) return;
    r->slot=(uint8_t)raw_slot;
    event=rc3_base+0x00B58140u+raw_slot*0x40u;
    r->accepted=0;
    if(*(volatile uintptr_t *)(event+0x38u)!=m) {
        r->accepted=2; /* ring entry overwritten or stale target */
        return;
    }
    r->attacker=*(volatile uintptr_t *)(event+0x20u);
    r->type=*(volatile uint32_t *)(event+0x24u);
    r->damage=*(volatile uint32_t *)(event+0x2Cu);
    if(accepted_hit==event && r->type!=0x02000000u &&
       (int32_t)r->damage>0) r->accepted=1;
}

static void arena_crate_diag_service(void) {
    char line[512];
    unsigned int i;
    if(!arena_crate_diag_attempted) {
        arena_crate_diag_attempted=1;
        arena_crate_diag_uids[0]=taiHookFunctionOffset(&arena_crate_diag_refs[0],
            rc3_modid,0,0x000861C2u,1,arena_crate_diag_ray);
        arena_crate_diag_uids[1]=taiHookFunctionOffset(&arena_crate_diag_refs[1],
            rc3_modid,0,0x00189040u,1,arena_crate_diag_generic);
        arena_crate_diag_uids[2]=taiHookFunctionOffset(&arena_crate_diag_refs[2],
            rc3_modid,0,0x00189232u,1,arena_crate_diag_sweep);
        snprintf(line,sizeof(line),"Crate hit diag: ray=%d generic=%d sweep=%d eventcap=%u sweepcap=%u samplecap=%u.\n",
            (int)arena_crate_diag_uids[0],(int)arena_crate_diag_uids[1],
            (int)arena_crate_diag_uids[2],(unsigned int)ARENA_CRATE_DIAG_LIMIT,
            (unsigned int)ARENA_CRATE_DIAG_SWEEPS,(unsigned int)ARENA_CRATE_DIAG_SAMPLES);
        append_log(line);
    }
    ++arena_crate_diag_frame;
    /* One nearest visible crate sample per30 polls while within6 world units.
     * Sampling records failed attempts too; it never synthesizes a hit. */
    if(arena_crate_diag_frame-arena_crate_diag_sample_frame>=30u &&
       arena_crate_diag_samples<ARENA_CRATE_DIAG_SAMPLES) {
        uintptr_t hero=*(volatile uintptr_t *)(rc3_base+0x00A0F470u);
        uintptr_t nearest=0;
        float best=36.0f;
        arena_crate_diag_sample_frame=arena_crate_diag_frame;
        if(arena_crate_diag_pointer(hero,0x100u)) {
            for(i=0;i<(unsigned int)(arena_crate_count>0?arena_crate_count:0);++i) {
                uintptr_t m=arena_crates[i].moby;
                float dx,dy,dz,distance;
                if(arena_crates[i].state!=1 || !arena_crate_health_pvar(m)) continue;
                dx=*(volatile float *)(hero+0x10u)-*(volatile float *)(m+0x10u);
                dy=*(volatile float *)(hero+0x14u)-*(volatile float *)(m+0x14u);
                dz=*(volatile float *)(hero+0x18u)-*(volatile float *)(m+0x18u);
                distance=dx*dx+dy*dy+dz*dz;
                if(distance<best) { best=distance; nearest=m; }
            }
            if(nearest) {
                ArenaCrateHitObservation *r=arena_crate_diag_record(nearest,'S');
                if(r) {
                    r->type=*(volatile uint32_t *)(rc3_base+0x00A0F474u);
                    r->damage=*(volatile uint32_t *)(rc3_base+0x00A0F4C4u);
                }
            }
        }
    }
    for(i=0;i<arena_crate_diag_count;++i) {
        ArenaCrateHitObservation *r=&arena_crate_diag_ring[i];
        snprintf(line,sizeof(line),
            "Crate hit %c f=%u m=%08X class=%04X flags=%04X state=%u hp=%08X slot=%02X accept=%u attacker=%08X type=%08X damage=%08X heroXY=%.2f,%.2f crateXY=%.2f,%.2f.\n",
            r->source,r->frame,(unsigned int)r->target,r->oclass,r->flags,r->state,
            r->health,r->slot,r->accepted,(unsigned int)r->attacker,r->type,r->damage,
            (double)r->hero_x,(double)r->hero_y,(double)r->crate_x,(double)r->crate_y);
        append_log(line);
        if(r->source=='W') {
            snprintf(line,sizeof(line),
                "Crate sweep f=%u result=%u collided=%08X A=%.3f,%.3f,%.3f B=%.3f,%.3f,%.3f prevA=%.3f,%.3f,%.3f prevB=%.3f,%.3f,%.3f.\n",
                r->frame,r->accepted,(unsigned int)r->attacker,
                (double)r->endpoints[0],(double)r->endpoints[1],(double)r->endpoints[2],
                (double)r->endpoints[3],(double)r->endpoints[4],(double)r->endpoints[5],
                (double)r->endpoints[6],(double)r->endpoints[7],(double)r->endpoints[8],
                (double)r->endpoints[9],(double)r->endpoints[10],(double)r->endpoints[11]);
            append_log(line);
        }
    }
    arena_crate_diag_count=0;
}

static void arena_crate_diag_release(void) {
    unsigned int i;
    char line[112];
    for(i=0;i<3;++i) {
        if(arena_crate_diag_uids[i]>=0)
            taiHookRelease(arena_crate_diag_uids[i],arena_crate_diag_refs[i]);
        arena_crate_diag_uids[i]=-1;
    }
    if(arena_crate_diag_attempted) {
        snprintf(line,sizeof(line),"Crate hit diag: released records=%u events=%u sweeps=%u samples=%u buffered=%u dropped=%u.\n",
            arena_crate_diag_total,arena_crate_diag_events,arena_crate_diag_sweeps,
            arena_crate_diag_samples,arena_crate_diag_count,arena_crate_diag_dropped);
        append_log(line);
    }
    arena_crate_diag_attempted=0;
    arena_crate_diag_count=arena_crate_diag_total=arena_crate_diag_frame=0;
    arena_crate_diag_dropped=arena_crate_diag_sample_frame=0;
    arena_crate_diag_events=arena_crate_diag_sweeps=arena_crate_diag_samples=0;
}
