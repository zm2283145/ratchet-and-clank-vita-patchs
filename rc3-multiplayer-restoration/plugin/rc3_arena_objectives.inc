/* Metropolis MP directed jump pads. Native contact and Hero state86 drive
 * activation; no distance trigger, teleport, fabricated collision or input.
 * PS3 489050 / retained SP 812D6B4C, see objectives.md. Include after Siege. */
typedef struct ArenaJumpPad {
    uintptr_t moby, pvar;
    unsigned int destination_cycle;
    int initialized;
} ArenaJumpPad;
static ArenaJumpPad arena_jump_pads[8];
static uintptr_t arena_jump_span,arena_jump_hero,arena_jump_active;
static float arena_jump_target[3],arena_jump_velocity[2],arena_jump_deceleration;
static unsigned int arena_jump_frame,arena_jump_logs;
static int arena_jump_in_flight;
static uintptr_t arena_jump_profile_base;
static float arena_jump_saved_height,arena_jump_saved_gravity,arena_jump_last_height;

static void arena_objectives_release(void) {
    if(rc3_base && rc3_base==arena_jump_profile_base) {
        volatile float *height=(volatile float *)(rc3_base+0x0082BB10u);
        volatile float *gravity=(volatile float *)(rc3_base+0x0082BB20u);
        if(*height==arena_jump_last_height) *height=arena_jump_saved_height;
        if(*gravity==13.0f) *gravity=arena_jump_saved_gravity;
    }
    arena_jump_profile_base=0;
    memset(arena_jump_pads,0,sizeof(arena_jump_pads));
    arena_jump_span=arena_jump_hero=arena_jump_active=0;
    arena_jump_in_flight=0;
    arena_jump_frame=0xFFFFFFFFu;
    arena_jump_logs=0;
}

static int arena_jump_finite(float f) { return f>-100000.0f && f<100000.0f; }

static void arena_objectives_service(void) {
    typedef void (*MobyStateFn)(uintptr_t,int,int);
    typedef int (*HeroStateFn)(int,int);
    typedef void (*DestinationFn)(uintptr_t,float *);
    typedef void (*EffectFn)(uintptr_t);
    typedef int (*SoundFn)(int,int,uintptr_t);
    static const unsigned int cuboids[8]={4,5,7,6,0x17,0x18,0x16,0x15};
    /* PS3 AFBAC0 radii and AFBAD0 angles, indexed by cycle modulo12. */
    static const float landing_offset[12][2]={
        {0.000000008f,-0.700000000f},{-0.383022238f,-0.321393785f},
        {0.984807754f,0.173648173f},{-0.043412047f,0.246201938f},
        {0.449951324f,0.536231112f},{0.043577900f,0.498097347f},
        {-0.342020067f,-0.939692649f},{0.124999994f,0.216506355f},
        {0.689365428f,0.121553721f},{0.433012653f,-0.250000085f},
        {0.984807707f,-0.173648441f},{-0.125000013f,0.216506344f}
    };
    uintptr_t start,end,hero,contact,globals,cuboid_base;
    unsigned int i,frame;
    int state;
    float x,y,z,dt2;
    if(!rc3_base || arena_match_phase!=ARENA_PHASE_RUNNING ||
       arena_target_level!=44 || !arena_owner_chain_valid(0,&hero)) return;
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(!arena_siege_pointer(start,0x100u) || end<=start ||
       end-start>0x400000u || ((end-start)&0xFFu)) return;
    if(arena_jump_span!=start || arena_jump_hero!=hero) {
        arena_objectives_release(); arena_jump_span=start; arena_jump_hero=hero;
    }
    frame=*(volatile unsigned int *)(rc3_base+0x00B539F8u);
    if(frame==arena_jump_frame) return;
    arena_jump_frame=frame;
    globals=rc3_base+0x00A0CEB0u;
    state=*(volatile int *)(rc3_base+0x00A0F474u);
    if(*(volatile int *)(rc3_base+0x00A0F700u)<=0) {
        arena_jump_active=0; arena_jump_in_flight=0; return;
    }
    x=*(volatile float *)(globals+0x80u);
    y=*(volatile float *)(globals+0x84u);
    z=*(volatile float *)(globals+0x88u);
    dt2=*(volatile float *)(rc3_base+0x008155BCu);
    if(!arena_jump_finite(x)||!arena_jump_finite(y)||!arena_jump_finite(z)||
       !(dt2>0.0f && dt2<0.01f)) return;
    contact=*(volatile uintptr_t *)(globals+0x35Cu);
    cuboid_base=*(volatile uintptr_t *)(rc3_base+0x009D49A8u);
    if(!arena_siege_pointer(cuboid_base,0x19u*0x80u)) return;
    /* Bind only the exact eight authored destination references. */
    for(i=0;i<8;++i) {
        ArenaJumpPad *pad=&arena_jump_pads[i];
        uintptr_t moby=arena_siege_index(start,end,61u+i,0x10C4u),pvar;
        if(!moby) return;
        pvar=*(volatile uintptr_t *)(moby+0x68u);
        if(!arena_siege_pointer(pvar,0x1B4u)||
           *(volatile unsigned int *)pvar!=cuboids[i]||
           *(volatile int *)(pvar+4u)!=-1) return;
        if(pad->moby!=moby || pad->pvar!=pvar) {
            memset(pad,0,sizeof(*pad)); pad->moby=moby; pad->pvar=pvar;
        }
        if(!pad->initialized) {
            if(*(volatile uint8_t *)(moby+0x20u)!=0) return;
            pad->destination_cycle=(unsigned int)(*(volatile int16_t *)(moby+0xB2u))&7u;
            *(volatile uint16_t *)(moby+0x34u)|=0x2000u;
            *(volatile uint8_t *)(moby+0x30u)=0xFF;
            *(volatile uint16_t *)(moby+0x32u)=0x80;
            *(volatile uint8_t *)(moby+0x62u)=0x40;
            ((MobyStateFn)((rc3_base+0x0018189Cu)|1u))(moby,1,-1);
            pad->initialized=1;
        }
        if(*(volatile uint8_t *)(moby+0x31u))
            ((EffectFn)((rc3_base+0x002EE042u)|1u))(moby);
        if(!arena_jump_active && contact==moby && !arena_local_ui_blocks_input() &&
           *(volatile uint8_t *)(moby+0x20u)==1 &&
           !(*(volatile uint16_t *)(moby+0x34u)&1u) &&
           *(volatile uintptr_t *)(moby+0x98u) && (state==0 || state==1 || state==2)) {
            float destination[4],height;
            ((DestinationFn)((rc3_base+0x002EE1EAu)|1u))(moby,destination);
            if(!arena_jump_finite(destination[0])||!arena_jump_finite(destination[1])||
               !arena_jump_finite(destination[2])) return;
            height=destination[2]-z+6.0f; /* PS3 48985C..870 */
            if(!(height>0.0f && height<1000.0f)) return;
            if(!arena_jump_profile_base) {
                arena_jump_profile_base=rc3_base;
                arena_jump_saved_height=*(volatile float *)(rc3_base+0x0082BB10u);
                arena_jump_saved_gravity=*(volatile float *)(rc3_base+0x0082BB20u);
            }
            arena_jump_last_height=height;
            *(volatile float *)(rc3_base+0x0082BB10u)=height;
            *(volatile float *)(rc3_base+0x0082BB20u)=13.0f;
            ((HeroStateFn)((rc3_base+0x00141DA6u)|1u))(0x86,1);
            if(*(volatile int *)(rc3_base+0x00A0F474u)!=0x86) return;
            pad->destination_cycle=(pad->destination_cycle+1u)%12u;
            arena_jump_target[0]=destination[0]+landing_offset[pad->destination_cycle][0];
            arena_jump_target[1]=destination[1]+landing_offset[pad->destination_cycle][1];
            arena_jump_target[2]=height;
            arena_jump_active=moby; arena_jump_in_flight=0;
            if(arena_jump_logs++<12u) {
                char line[160];
                snprintf(line,sizeof(line),"MP jump pad %u contact native86 height=%.3f target=%.3f,%.3f\n",
                    i,height,arena_jump_target[0],arena_jump_target[1]);
                append_log(line);
            }
        }
    }
    if(!arena_jump_active) return;
    state=*(volatile int *)(rc3_base+0x00A0F474u);
    if(state!=0x86) { arena_jump_active=0; arena_jump_in_flight=0; return; }
    if(!arena_jump_in_flight) {
        float dx,dy,distance,speed;
        if(contact!=arena_jump_active || *(volatile float *)(globals+0xF8u)<=0.0f) return;
        dx=arena_jump_target[0]-x; dy=arena_jump_target[1]-y;
        distance=__builtin_sqrtf(dx*dx+dy*dy);
        if(!(distance>0.0f && distance<2000.0f)) return;
        arena_jump_deceleration=13.0f*dt2*distance*0.5f/arena_jump_target[2];
        speed=__builtin_sqrtf(arena_jump_deceleration*2.0f*distance);
        arena_jump_velocity[0]=dx*speed/distance;
        arena_jump_velocity[1]=dy*speed/distance;
        *(volatile float *)(globals+0xF0u)=0.0f;
        *(volatile float *)(globals+0xF4u)=0.0f;
        ((SoundFn)((rc3_base+0x001DEDC4u)|1u))(1,0,arena_jump_active);
        arena_jump_in_flight=1;
        return;
    }
    {
        float dx=arena_jump_target[0]-x,dy=arena_jump_target[1]-y;
        float vx=arena_jump_velocity[0],vy=arena_jump_velocity[1];
        float speed=__builtin_sqrtf(vx*vx+vy*vy),wanted=speed,scale;
        if(dx*dx+dy*dy<0.25f || dx*vx+dy*vy<0.0f) wanted=0.0f;
        scale=speed>0.0f?(wanted-arena_jump_deceleration)/speed:0.0f;
        arena_jump_velocity[0]=vx*scale; arena_jump_velocity[1]=vy*scale;
        *(volatile float *)(globals+0xF0u)=0.0f;
        *(volatile float *)(globals+0xF4u)=0.0f;
        *(volatile float *)(globals+0x100u)=arena_jump_velocity[0];
        *(volatile float *)(globals+0x104u)=arena_jump_velocity[1];
        *(volatile float *)(globals+0x108u)=0.0f;
        *(volatile float *)(globals+0x10Cu)=0.0f;
    }
}
