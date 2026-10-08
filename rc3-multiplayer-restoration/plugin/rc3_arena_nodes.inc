/* Offline MP crank controller: PS3 6F4240/6F4760, Vita Hero state0x37.
 * Runtime ownership is private; only the proven crank progress word is
 * published to authored pvars. Never calls the campaign crank callback. */
#include <math.h>
#define RC3_ARENA_NODES_AVAILABLE 1
#define NODE_PI 3.14159265358979323846f
typedef struct ArenaNode {
    uintptr_t node,crank,pvar;
    float bias,angle,speed,fall,smooth,previous[2],base_z;
    unsigned int idle_ticks,attached_ticks,endpoint_ticks;
    uint32_t color_target;
    unsigned int defense_color_seen;
    int defense_color_team;
    int initialized,direction,owner;
} ArenaNode;
static ArenaNode arena_nodes[6];
static uintptr_t arena_nodes_span,arena_nodes_hero,arena_nodes_code;
static uintptr_t arena_node_player_record,arena_node_player_state,arena_node_camera_record;
static uint16_t arena_node_saved_flag;
static int arena_node_active=-1;
static unsigned int arena_nodes_frame=0xFFFFFFFFu,arena_nodes_logs;
static uintptr_t arena_node_wrench_visual;
static void arena_node_log(const char *event,unsigned int index,float bias);
static unsigned int arena_node_pose_samples,arena_node_pose_total;
static void arena_node_pose_diagnostic(uintptr_t hero,uintptr_t visual);

/* PS3 state37 ctor371B38..4C starts held18AB animationB, blend2,
 * duration scaled(8)+scaled(5). Vita81148698..A0 does the same to0047.
 * The separate visible18AB must retain that pose too; the generic arena
 * visual otherwise replaces it with calibration idle2 every frame. */
static int arena_nodes_wrench_visual(uintptr_t hero,uintptr_t weapon,uintptr_t visual);

/* A native crank uses camera mode5; its current record is not the player
 * camera record. Preserve and validate the established owner independently. */
static int arena_nodes_chain_valid(int require_crank,uintptr_t *state_out,uintptr_t *hero_out) {
    uintptr_t context,slot,current_camera;
    if(arena_node_active<0 || arena_node_active>=6 || rc3_base!=arena_nodes_code ||
       !rc3_data_base || arena_target_level!=44) return 0;
    slot=rc3_base+0x009D4B80u;
    current_camera=*(volatile uintptr_t *)(slot+0x50u);
    context=*(volatile uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET);
    if(!arena_siege_pointer(context,0xCCu)||!*(volatile uint8_t *)(context+0xC8u)||
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=44||
       *(volatile int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)!=1||
       (require_crank && *(volatile int *)(rc3_base+0x00A0F474u)!=0x37)||
       *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)!=arena_nodes_span||
       (current_camera!=arena_node_camera_record && current_camera!=arena_node_player_record)||
       *(volatile uintptr_t *)(slot+0x240u)!=arena_nodes_hero||
       *(volatile uintptr_t *)(rc3_base+0x00A0F470u)!=arena_nodes_hero||
       !arena_siege_pointer(arena_node_player_record,0x74u)||
       !arena_siege_pointer(arena_node_player_state,0x144u)||
       *(volatile uintptr_t *)(arena_node_player_record+0x70u)!=arena_node_player_state||
       *(volatile uintptr_t *)(arena_node_player_state+0x140u)!=arena_nodes_hero) return 0;
    if(state_out) *state_out=arena_node_player_state;
    if(hero_out) *hero_out=arena_nodes_hero;
    return 1;
}
static int arena_nodes_owner_valid(uintptr_t *state_out,uintptr_t *hero_out) {
    return arena_match_phase==ARENA_PHASE_RUNNING &&
        arena_nodes_chain_valid(1,state_out,hero_out);
}

/* Called after the ordinary hand attachment, before its idle/attack selector.
 * Return1 only for the exact live crank owner. No guessed bolt-space offset
 * or Hero animation change: original animationB supplies the wrench pose. */
static int arena_nodes_wrench_visual(uintptr_t hero,uintptr_t weapon,uintptr_t visual) {
    uintptr_t wd,vd,hd;
    unsigned int hero_anim,crank_anim;
    int duration;
    if(!arena_nodes_owner_valid(0,0)||hero!=arena_nodes_hero||
       weapon!=*(volatile uintptr_t *)(rc3_base+0x00A0E0B0u)||
       visual!=arena_wrench_visual||
       !arena_siege_pointer(weapon,0x100u)||!arena_siege_pointer(visual,0x100u)||
       *(volatile uint16_t *)(weapon+0xAAu)!=0x47u||
       *(volatile uint16_t *)(visual+0xAAu)!=0x18ABu||
       *(volatile uintptr_t *)(visual+0xB8u)!=hero) return 0;
    wd=*(volatile uintptr_t *)(weapon+0x24u);
    vd=*(volatile uintptr_t *)(visual+0x24u);
    hd=*(volatile uintptr_t *)(hero+0x24u);
    if(!arena_siege_pointer(wd,0x78u)||!arena_siege_pointer(vd,0x78u)||
       *(volatile uint8_t *)(wd+0xCu)<=0xBu||*(volatile uint8_t *)(vd+0xCu)<=0xBu||
       !arena_siege_pointer(*(volatile uintptr_t *)(wd+0x74u),0x20u)||
       !arena_siege_pointer(*(volatile uintptr_t *)(vd+0x74u),0x20u)) return 0;
    if(!arena_siege_pointer(hd,0x78u)||!arena_wrench_joint_available(hd,0u)) return 0;
    /* Original MP wrench10 definitionC57620 byte+A selects Hero joint0.
     * 34FE3C/3500E4 compute that frame;352514..630 copy it to held18AB.
     * Crank animations contain their own hand placement: applying the
     * general calibrated joint29 transform a second time points jaws away
     * from the bolt. Reattach at the proven root, with no calibration offset. */
    ((void(*)(uintptr_t,uintptr_t,int,int))((rc3_base+0x0019ADBAu)|1u))(
        hero,visual,0,0);
    if(arena_node_wrench_visual!=visual) {
        typedef void (*WrenchAnimFn)(uintptr_t,int,int,int);
        typedef int (*ScaleTicksFn)(int);
        ScaleTicksFn scale=(ScaleTicksFn)((rc3_base+0x00689AECu)|1u);
        WrenchAnimFn animate=(WrenchAnimFn)((rc3_base+0x00181316u)|1u);
        duration=scale(8)+scale(5);
        if(duration<=0||duration>120) return 0;
        /* Native ctor already started functionalB. Only repair it if that
         * exact controller lost the request; do not restart each frame. */
        if(*(volatile uint8_t *)(weapon+0x43u)!=0xBu)
            animate(weapon,0xB,2,duration);
        animate(visual,0xB,2,duration);
        arena_node_wrench_visual=visual;
        arena_wrench_mirror_active=0;
        arena_node_log("wrench crank animationB",(unsigned int)arena_node_active,
                       arena_nodes[arena_node_active].bias);
    }
    /* PS3 627418..578: moving crank is wrench13 for Hero30, wrench12
     * for Hero31. Copy both frame indices and interpolation, then rebuild
     * animation pointers. Vita815575C2 stripped this MP synchronization. */
    hero_anim=*(volatile uint8_t *)(hero+0x43u);
    crank_anim=hero_anim==0x30u?0x13u:(hero_anim==0x31u?0x12u:0xBu);
    if(crank_anim!=0xBu) {
        uintptr_t group;
        unsigned int f0=*(volatile uint8_t *)(hero+0x40u);
        unsigned int f1=*(volatile uint8_t *)(hero+0x41u);
        float blend=*(volatile float *)(hero+0x44u);
        if(*(volatile uint8_t *)(hero+0x42u)!=hero_anim) f0=f1;
        if(*(volatile uint8_t *)(vd+0xCu)<=crank_anim) return 1;
        group=*(volatile uintptr_t *)(vd+0x48u+crank_anim*4u);
        if(!arena_siege_pointer(group,0x20u)||
           f0>=*(volatile uint8_t *)(group+0x10u)||
           f1>=*(volatile uint8_t *)(group+0x10u)||
           !arena_siege_pointer(group,0x20u+(f0>f1?f0:f1)*4u)||
           !arena_siege_pointer(*(volatile uintptr_t *)(group+0x1Cu+f0*4u),0x10u)||
           !arena_siege_pointer(*(volatile uintptr_t *)(group+0x1Cu+f1*4u),0x10u)||
           !arena_jump_finite(blend)) return 1;
        if(*(volatile uint8_t *)(visual+0x43u)!=crank_anim)
            arena_node_log(crank_anim==0x13u?"wrench slow13 sync":"wrench fast12 sync",
                (unsigned int)arena_node_active,arena_nodes[arena_node_active].bias);
        *(volatile uint8_t *)(visual+0x42u)=(uint8_t)crank_anim;
        *(volatile uint8_t *)(visual+0x43u)=(uint8_t)crank_anim;
        *(volatile uint8_t *)(visual+0x40u)=(uint8_t)f0;
        *(volatile uint8_t *)(visual+0x41u)=(uint8_t)f1;
        *(volatile float *)(visual+0x44u)=blend;
        ((void(*)(uintptr_t))((rc3_base+0x001787DAu)|1u))(visual);
    } else if(*(volatile uint8_t *)(visual+0x43u)!=0xBu) {
        float ticks=*(volatile float *)(rc3_base+0x008155B4u);
        if(arena_jump_finite(ticks)&&ticks>0.0f&&ticks<=16.0f)
            ((void(*)(uintptr_t,int,int,int))((rc3_base+0x00181316u)|1u))(
                visual,0xB,0,(int)(7.5f*ticks));
    }
    set_arena_wrench_visible(visual,1);
    arena_node_pose_diagnostic(hero,visual);
    return 1;
}

/* Read-only, bounded samples after the final visible pose. The original
 * tangent-heading formula is preserved; these separate Hero orientation,
 * root/hand attachment and authored wrench geometry without trial rotations. */
static void arena_node_pose_diagnostic(uintptr_t hero,uintptr_t visual) {
    static const unsigned int at[4]={0,30,120,300};
    typedef void (*JointMatrixFn)(uintptr_t,int,float *);
    float root[16] __attribute__((aligned(16)));
    float hand[16] __attribute__((aligned(16)));
    float jaw[16] __attribute__((aligned(16)));
    uintptr_t hd=*(volatile uintptr_t *)(hero+0x24u);
    uintptr_t vd=*(volatile uintptr_t *)(visual+0x24u);
    ArenaNode *n=&arena_nodes[arena_node_active];
    JointMatrixFn joint=(JointMatrixFn)((rc3_base+0x0017A414u)|1u);
    char line[768];
    float cx,cy,hx,hy;
    if(arena_node_pose_samples>=4u||arena_node_pose_total>=24u||
       n->attached_ticks<at[arena_node_pose_samples]||
       !arena_wrench_joint_available(hd,0)||!arena_wrench_joint_available(hd,29)||
       !arena_wrench_joint_available(vd,1)) return;
    ++arena_node_pose_samples; ++arena_node_pose_total;
    joint(hero,0,root); joint(hero,29,hand); joint(visual,1,jaw);
    cx=*(volatile float *)(n->crank+0x10u); cy=*(volatile float *)(n->crank+0x14u);
    hx=*(volatile float *)(rc3_base+0x00A0CF30u);
    hy=*(volatile float *)(rc3_base+0x00A0CF34u);
    snprintf(line,sizeof(line),
        "MP node pose tick=%u dir=%d flags=%04X heroanim=%u/%u wrench=%u/%u hero=(%.3f,%.3f,%.3f) bolt=(%.3f,%.3f,%.3f) inward=%.4f requested=%.4f actual=%.4f boltYaw=%.4f root=(%.3f,%.3f,%.3f) hand=(%.3f,%.3f,%.3f) jaw1=(%.3f,%.3f,%.3f).\n",
        n->attached_ticks,n->direction,*(volatile uint16_t *)(hero+0x34u),*(volatile uint8_t *)(hero+0x42u),
        *(volatile uint8_t *)(hero+0x43u),*(volatile uint8_t *)(visual+0x42u),
        *(volatile uint8_t *)(visual+0x43u),hx,hy,
        *(volatile float *)(rc3_base+0x00A0CF38u),cx,cy,*(volatile float *)(n->crank+0x18u),
        atan2f(cy-hy,cx-hx),*(volatile float *)(rc3_base+0x00A0D050u),
        *(volatile float *)(hero+0xF8u),*(volatile float *)(n->crank+0xF8u),
        root[12],root[13],root[14],hand[12],hand[13],hand[14],jaw[12],jaw[13],jaw[14]);
    append_log(line);
    snprintf(line,sizeof(line),
        "MP node pose matrices rootX=(%.3f,%.3f,%.3f) rootY=(%.3f,%.3f,%.3f) handX=(%.3f,%.3f,%.3f) handY=(%.3f,%.3f,%.3f) visual=(%.3f,%.3f,%.3f) visualX=(%.3f,%.3f,%.3f) visualY=(%.3f,%.3f,%.3f) jawX=(%.3f,%.3f,%.3f).\n",
        root[0],root[1],root[2],root[4],root[5],root[6],
        hand[0],hand[1],hand[2],hand[4],hand[5],hand[6],
        *(volatile float *)(visual+0x10u),*(volatile float *)(visual+0x14u),*(volatile float *)(visual+0x18u),
        *(volatile float *)(visual+0xC0u),*(volatile float *)(visual+0xC4u),*(volatile float *)(visual+0xC8u),
        *(volatile float *)(visual+0xD0u),*(volatile float *)(visual+0xD4u),*(volatile float *)(visual+0xD8u),
        jaw[0],jaw[1],jaw[2]);
    append_log(line);
}

static float arena_node_clamp(float x,float lo,float hi) {
    return x<lo?lo:(x>hi?hi:x);
}
static float arena_node_wrap(float x) {
    while(x>NODE_PI) x-=2.0f*NODE_PI;
    while(x<-NODE_PI) x+=2.0f*NODE_PI;
    return x;
}
static void arena_node_state(uintptr_t moby,int state) {
    ((void(*)(uintptr_t,int,int))((rc3_base+0x0018189Cu)|1u))(moby,state,-1);
}
static void arena_node_log(const char *event,unsigned int index,float bias) {
    if(arena_nodes_logs<24u) {
        char line[128]; ++arena_nodes_logs;
        snprintf(line,sizeof(line),"MP node %u %s progress=%.4f team=%u\n",
                 index,event,bias,local_team_index&1u);
        append_log(line);
    }
}
static void arena_node_owner_log(const char *event) {
    char line[384]; uintptr_t current;
    if(!rc3_base || rc3_base!=arena_nodes_code || arena_nodes_logs>=24u ||
       *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)!=arena_nodes_span ||
       *(volatile uintptr_t *)(rc3_base+0x00A0F470u)!=arena_nodes_hero ||
       !arena_siege_pointer(arena_nodes_hero,0x100u)) return;
    ++arena_nodes_logs;
    current=*(volatile uintptr_t *)(rc3_base+0x009D4BD0u);
    snprintf(line,sizeof(line),
        "MP node %s owner current=%08X installed=%08X original=%08X state=%08X reciprocal=%08X hero=%08X native=%d angles=%.4f,%.4f,%.4f moby=%.4f,%.4f,%.4f.\n",
        event,(unsigned int)current,(unsigned int)arena_node_camera_record,
        (unsigned int)arena_node_player_record,(unsigned int)arena_node_player_state,
        arena_siege_pointer(arena_node_player_state,0x144u)?(unsigned int)*(volatile uintptr_t *)(arena_node_player_state+0x140u):0u,
        (unsigned int)arena_nodes_hero,*(volatile int *)(rc3_base+0x00A0F474u),
        *(volatile float *)(rc3_base+0x00A0CF40u),*(volatile float *)(rc3_base+0x00A0CF44u),*(volatile float *)(rc3_base+0x00A0CF48u),
        *(volatile float *)(arena_nodes_hero+0xF0u),*(volatile float *)(arena_nodes_hero+0xF4u),*(volatile float *)(arena_nodes_hero+0xF8u));
    append_log(line);
}
static void arena_node_detach(int native_exit) {
    uintptr_t hero,start;
    arena_node_wrench_visual=0;
    arena_node_pose_samples=0;
    if(arena_node_active<0) return;
    start=rc3_base?*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET):0;
    if(rc3_base==arena_nodes_code && start==arena_nodes_span &&
       arena_nodes_chain_valid(0,0,&hero) && hero==arena_nodes_hero) {
        ArenaNode *n=&arena_nodes[arena_node_active];
        int still_cranking=*(volatile int *)(rc3_base+0x00A0F474u)==0x37;
        int owns_camera=(still_cranking || native_exit==2) &&
            *(volatile uintptr_t *)(rc3_base+0x009D4BD0u)==arena_node_camera_record;
        /* Native camera interpolation may already have returned to the exact
         * saved player record. End our crank then, but never pop that camera. */
        if(still_cranking) *(volatile uint16_t *)(hero+0x34u)=
            (*(volatile uint16_t *)(hero+0x34u)&(uint16_t)~0x8000u)|arena_node_saved_flag;
        arena_node_owner_log("detach-pre");
        if(native_exit==1 && still_cranking)
            ((int(*)(int,int))((rc3_base+0x00141DA6u)|1u))(0,1);
        /* Retained crank8129A802 releases its camera using mode4. */
        if(owns_camera) ((void(*)(int,int))((rc3_base+0x000CFB68u)|1u))(0,4);
        if(arena_siege_pointer(n->crank,0x100u) &&
           *(volatile uintptr_t *)(n->crank+0x68u)==n->pvar)
            arena_node_state(n->crank,1);
        n->idle_ticks=0; n->speed=0.0f;
        arena_node_log("detach",(unsigned int)arena_node_active,n->bias);
    } else arena_node_owner_log("detach rejected");
    arena_node_active=-1;
}
/* Called immediately after the same synchronous native Hero frame whose
 * entry proved our ownership. A death/hit transition may change Hero state
 * but cannot justify overwriting that new state or its flags. */
static void arena_nodes_after_hero(int owned_at_entry) {
    if(owned_at_entry && arena_node_active>=0 &&
       *(volatile int *)(rc3_base+0x00A0F474u)!=0x37 &&
       arena_nodes_chain_valid(0,0,0)) arena_node_detach(2);
}
static void arena_nodes_release(void) {
    arena_node_detach(1);
    memset(arena_nodes,0,sizeof(arena_nodes));
    arena_nodes_span=arena_nodes_hero=arena_nodes_code=0;
    arena_node_player_record=arena_node_player_state=arena_node_camera_record=0;
    arena_nodes_frame=0xFFFFFFFFu; arena_nodes_logs=0;
}
/* Returns ownership only at an actual capture endpoint. Intermediate capture
 * tint is intentionally a separate presentation value. */
static int arena_node_team(unsigned int slot) {
    if(slot>=6 || !arena_nodes[slot].initialized || rc3_base!=arena_nodes_code ||
       arena_match_phase!=ARENA_PHASE_RUNNING || arena_target_level!=44 ||
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=44 ||
       *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)!=arena_nodes_span) return -1;
    return arena_nodes[slot].owner;
}
static int arena_nodes_bind(uintptr_t start,uintptr_t end) {
    static const unsigned int node_ids[6]={89,91,92,93,90,94};
    static const unsigned int crank_ids[6]={83,85,86,87,84,88};
    static const unsigned int cameras[6]={2,50,52,54,8,56};
    uintptr_t config=arena_siege_index(start,end,22,0x106Au),cp;
    unsigned int i;
    if(!config) return 0;
    cp=*(volatile uintptr_t *)(config+0x68u);
    if(!arena_siege_pointer(cp,0x80u)) return 0;
    for(i=0;i<6;++i) {
        uintptr_t node,np,crank,pvar;
        if(*(volatile unsigned int *)(cp+0x60u+i*4u)!=node_ids[i]) return 0;
        node=arena_siege_index(start,end,node_ids[i],0x1A47u);
        crank=arena_siege_index(start,end,crank_ids[i],0x1A27u);
        if(!node || !crank) return 0;
        np=*(volatile uintptr_t *)(node+0x68u);
        pvar=*(volatile uintptr_t *)(crank+0x68u);
        if(!arena_siege_pointer(np,0x40u)||!arena_siege_pointer(pvar,0x60u)||
           *(volatile unsigned int *)(np+0x3Cu)!=crank_ids[i]||
           *(volatile unsigned int *)(pvar+0x20u)!=cameras[i]||
           *(volatile float *)(pvar+0x30u)!=3.5f ||
           *(volatile unsigned int *)(pvar+0x34u)!=0) return 0;
        if(arena_nodes[i].initialized &&
           (arena_nodes[i].node!=node || arena_nodes[i].crank!=crank ||
            arena_nodes[i].pvar!=pvar)) return 0;
        arena_nodes[i].node=node; arena_nodes[i].crank=crank;
        arena_nodes[i].pvar=pvar;
    }
    return 1;
}
/* Authored level44 capture graph, in coordinator node order. A missing or
 * changed reference is never replaced by proximity or a generic callback. */
static uintptr_t arena_node_attachment(ArenaNode *n,unsigned int j) {
    static const int ids[6][8]={
        {123,127,-1,-1,-1,-1,-1,-1},{122,126,-1,-1,-1,-1,-1,-1},
        {80,138,134,-1,-1,-1,-1,-1},{79,139,135,-1,-1,-1,-1,-1},
        {128,124,-1,-1,-1,-1,-1,-1},{125,129,-1,-1,-1,-1,-1,-1}};
    uintptr_t np,end,m; int id; unsigned int cls;
    unsigned int slot=(unsigned int)(n-arena_nodes);
    if(slot>=6 || j>=8) return 0;
    np=*(volatile uintptr_t *)(n->node+0x68u);
    if(!arena_siege_pointer(np,0x40u)) return 0;
    id=ids[slot][j];
    if(id<0 || *(volatile int *)(np+j*4u)!=id) return 0;
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    m=arena_nodes_span+(unsigned int)id*0x100u;
    if(m>=end || *(volatile uint8_t *)(m+0x20u)>=0x80u) return 0;
    cls=*(volatile uint16_t *)(m+0xAAu);
    if(cls!=0x1ABBu && cls!=0x1ABCu && cls!=0x1ABEu && cls!=0x1AC0u && cls!=0x1981u) return 0;
    return m;
}
/* Original automatic turret707348 resolves its authored parent24C, sets
 * BE team bits at707454..49C, and copies node78 to turret/owned basechild78
 * at708370..394. Its Vita callback is stripped; restore only presentation,
 * never allocate a manager, acquire targets or start its AI state machine. */
static void arena_node_defense_color(ArenaNode *n,uint32_t color) {
    static const int turret_ids[6][3]={
        {96,97,101},{104,105,106},{107,108,109},
        {110,111,112},{102,103,-1},{113,114,-1}};
    uintptr_t end;unsigned int slot=(unsigned int)(n-arena_nodes),i,count=0;
    int parent;
    if(slot>=6u || n->owner< -1 || n->owner>1 || !arena_nodes_span ||
       rc3_base!=arena_nodes_code ||
       *(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)!=arena_nodes_span)return;
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(end<=arena_nodes_span || end-arena_nodes_span>0x400000u ||
       ((end-arena_nodes_span)&0xFFu) || n->node<arena_nodes_span ||
       n->node>=end || ((n->node-arena_nodes_span)&0xFFu) ||
       *(volatile uint16_t *)(n->node+0xAAu)!=0x1A47u)return;
    parent=(int)((n->node-arena_nodes_span)/0x100u);
    for(i=0;i<3u;++i) {
        uintptr_t m,p,child;uint8_t team_bits;
        if(turret_ids[slot][i]<0)continue;
        m=arena_siege_index(arena_nodes_span,end,(unsigned int)turret_ids[slot][i],0x1A63u);
        if(!m || *(volatile uint8_t *)(m+0x20u)>=0x80u ||
           *(volatile uintptr_t *)(m+0x64u)!=((rc3_base+0x004C75F2u)|1u))continue;
        p=*(volatile uintptr_t *)(m+0x68u);
        if(!arena_siege_pointer(p,0x260u) || *(volatile int *)(p+0x24Cu)!=parent)continue;
        team_bits=*(volatile uint8_t *)(m+0xBEu)&(uint8_t)~0x18u;
        if(n->owner==0)team_bits|=0x10u;
        else if(n->owner==1)team_bits|=0x08u;
        *(volatile uint8_t *)(m+0xBEu)=team_bits;
        *(volatile uint32_t *)(m+0x78u)=color;
        ++count;
        child=*(volatile uintptr_t *)(p+0x258u);
        if(child>=arena_nodes_span && child<end && !((child-arena_nodes_span)&0xFFu) &&
           *(volatile uint8_t *)(child+0x20u)<0x80u &&
           *(volatile uint16_t *)(child+0xAAu)==0x15CAu &&
           *(volatile uintptr_t *)(child+0xB8u)==m)
            *(volatile uint32_t *)(child+0x78u)=color;
    }
    if(!n->defense_color_seen || n->defense_color_team!=n->owner) {
        char line[144];
        n->defense_color_seen=1;n->defense_color_team=n->owner;
        snprintf(line,sizeof(line),"MP node%u original defense color: team%d bound%u pulse%08X.\n",
            slot,n->owner,count,(unsigned int)color);append_log(line);
    }
}
static void arena_node_present(ArenaNode *n,int force) {
    typedef uint32_t (*BlendFn)(uint32_t,uint32_t,float);
    BlendFn blend=(BlendFn)((rc3_base+0x00022CF4u)|1u);
    float bias=n->bias,scale=*(volatile float *)(rc3_base+0x008155ACu);
    uint32_t base,current,next; unsigned int j;
    if(!(scale>0.0f && scale<10.0f)) return;
    if(bias>0.5f) bias+=0.0001f;
    bias=arena_node_clamp(bias,0.0f,1.0f);
    base=bias<0.5f?0x80C02020u:(bias>0.5f?0x802020C0u:0x80FFFFFFu);
    current=*(volatile uint32_t *)(n->node+0x78u);
    if(force) current=n->color_target=base;
    /* 6F8FB8: endpoints alternate targets only after reaching the previous
     * target; partial capture samples the original flicker distribution. */
    if(current==n->color_target && (bias==0.0f || bias==0.5f || bias==1.0f))
        n->color_target=current==base?
            (0x80000000u|((base&0x00FCFCFCu)>>2)):base;
    else if(bias>0.0f && bias<1.0f && bias!=0.5f) {
        float random=((float(*)(float,float))((rc3_base+0x000D4B62u)|1u))(-0.25f,0.25f);
        float amount=arena_node_clamp((bias<0.5f?bias:1.0f-bias)+0.5f+random,0.5f,1.0f);
        n->color_target=blend(base,0x80FFFFFFu,amount);
    }
    next=blend(current,n->color_target,0.07f*scale);
    if(next==current) next=n->color_target;
    *(volatile uint32_t *)(n->node+0x78u)=next;
    for(j=0;j<8;++j) {
        uintptr_t m=arena_node_attachment(n,j);
        if(m) *(volatile uint32_t *)(m+0x78u)=next;
    }
    arena_node_defense_color(n,next);
}
static void arena_node_capture(ArenaNode *n,int team) {
    unsigned int j,index,sound=(team==(int)(local_team_index&1u))?2u:1u;
    uintptr_t descriptor,sounds;
    n->owner=team;
    /* Event04027571, PS3 6F9660. Never run the disabled-nodes initializer
     * (04027572) on an initially neutral Siege node. */
    for(j=0;j<8;++j) {
        uintptr_t m=arena_node_attachment(n,j),pvar;
        if(!m) continue;
        if(*(volatile uint16_t *)(m+0xAAu)==0x1981u) {
            pvar=*(volatile uintptr_t *)(m+0x68u);
            if(arena_siege_pointer(pvar,0x40u) &&
               *(volatile uint16_t *)(rc3_base+0x0046CBBCu)==0x2204u)
                ((void(*)(uintptr_t,int,uintptr_t))((rc3_base+0x0046CBBCu)|1u))(m,team,n->node);
            else arena_node_log("attached allegiance unavailable",(unsigned int)(n-arena_nodes),n->bias);
        } else if(!arena_crate_node_capture(m,n->node,team))
            arena_node_log("attached crate refused",(unsigned int)(n-arena_nodes),n->bias);
    }
    /* PS3 6F93A0 -> Vita811DEE34. The class sound bank must actually exist. */
    index=*(volatile uint8_t *)(rc3_base+0x00B8AF90u+0x1C2Fu);
    descriptor=*(volatile uintptr_t *)(rc3_base+0x00B8A540u+index*4u);
    if(index!=0xFFu && *(volatile uint16_t *)(rc3_base+0x00B8ADB0u+index*2u)==0x1C2Fu &&
       arena_siege_pointer(descriptor,0x2Cu) && *(volatile uint8_t *)(descriptor+0xDu)>sound &&
       arena_siege_pointer((sounds=*(volatile uintptr_t *)(descriptor+0x28u)),(sound+1u)*0x20u))
        ((int(*)(int,int,uintptr_t,int))((rc3_base+0x001DEE34u)|1u))((int)sound,0x110,n->node,0x1C2F);
    else arena_node_log("capture sound bank unavailable",(unsigned int)(n-arena_nodes),n->bias);
    arena_node_present(n,1);
    arena_node_log("ownership changed",(unsigned int)(n-arena_nodes),n->bias);
}
static int arena_node_initialize(ArenaNode *n) {
    typedef int (*RayFn)(float *,float *,int,uintptr_t,int);
    float from[4],to[4]; unsigned int j;
    if(*(volatile uint8_t *)(n->crank+0x20u)!=0 ||
       *(volatile float *)n->pvar!=0.5f) return 0;
    for(j=0;j<4;++j) from[j]=to[j]=*(volatile float *)(n->crank+0x10u+j*4u);
    if(!arena_jump_finite(from[0])||!arena_jump_finite(from[1])||!arena_jump_finite(from[2])) return 0;
    from[2]+=0.5f; to[2]-=0.5f;
    /* Same line-test ABI as retained812D6CB4, MP mask0x12 at6F49D8. */
    if(((RayFn)((rc3_base+0x00086A38u)|1u))(from,to,0x12,n->crank,0)) {
        float floor=*(volatile float *)(rc3_base+0x00B53EA8u);
        if(arena_jump_finite(floor) && fabsf(floor-from[2])<1.1f)
            *(volatile float *)(n->crank+0x18u)=floor-0.3f;
    }
    n->base_z=*(volatile float *)(n->crank+0x18u);
    n->bias=0.5f; n->angle=3.5f*NODE_PI; n->initialized=1; n->owner=-1;
    if(*(volatile uint8_t *)(n->node+0x20u)==0) arena_node_state(n->node,1);
    arena_node_state(n->crank,1);
    arena_node_present(n,1);
    return 1;
}
static void arena_node_attach(unsigned int i,uintptr_t hero,float ticks) {
    typedef void (*CameraFn)(int,uintptr_t,uintptr_t,int,int,int);
    typedef void (*CameraVectorFn)(int,uintptr_t);
    ArenaNode *n=&arena_nodes[i];
    uintptr_t cuboids=*(volatile uintptr_t *)(rc3_base+0x009D49A8u);
    unsigned int camera=*(volatile unsigned int *)(n->pvar+0x20u);
    uintptr_t descriptor=*(volatile uintptr_t *)(hero+0x24u);
    uintptr_t wrench=*(volatile uintptr_t *)(rc3_base+0x00A0E0B0u),wd;
    static const unsigned int animations[5]={0x2F,0x30,0x31,0x33,0x3F};
    unsigned int k;
    if(!arena_siege_pointer(cuboids,57u*0x80u)) return;
    /* Native state37 ctor briefly requests campaign3F/wrenchB. MP uses
     * 33 for entry and2F/30/31 for idle/slow/fast crank (PS3 6F5338..5504).
     * Validate both constructor safety and the actual MP animation groups. */
    if(!arena_siege_pointer(descriptor,0x148u)||!arena_siege_pointer(wrench,0x100u)||
       *(volatile uint16_t *)(wrench+0xAAu)!=0x47u) return;
    wd=*(volatile uintptr_t *)(wrench+0x24u);
    if(!arena_siege_pointer(wd,0x78u)||
       !arena_siege_pointer(*(volatile uintptr_t *)(wd+0x48u+0xBu*4u),0x20u)) {
        arena_node_log("wrench animation unavailable",i,n->bias); return;
    }
    for(k=0;k<5;++k)
        if(!arena_siege_pointer(*(volatile uintptr_t *)(descriptor+0x48u+animations[k]*4u),0x20u)) {
            arena_node_log("Hero animation unavailable",i,n->bias); return;
        }
    if(!arena_owner_chain_valid(&arena_node_player_state,0)) return;
    arena_node_player_record=*(volatile uintptr_t *)(rc3_base+0x009D4BD0u);
    if(arena_node_player_record!=rc3_base+0x009D6710u ||
       arena_node_player_state!=rc3_base+0x009DE900u) return;
    arena_node_saved_flag=*(volatile uint16_t *)(hero+0x34u)&0x8000u;
    ((int(*)(int,int))((rc3_base+0x00141DA6u)|1u))(0x37,1);
    if(*(volatile int *)(rc3_base+0x00A0F474u)!=0x37) return;
    ((void(*)(int,int,float))((rc3_base+0x0010F812u)|1u))(0x33,2,
        (float)((int(*)(int))((rc3_base+0x00689AECu)|1u))(8));
    ((CameraFn)((rc3_base+0x000CF980u)|1u))(0,rc3_base+0x009D4B80u,
        rc3_base+0x009D4B90u,3,(int)(180.5f*ticks),0);
    arena_node_camera_record=*(volatile uintptr_t *)(rc3_base+0x009D4BD0u);
    /* 810D633A..6366 moves the original player record's state into the
     * native saved-state slot+280 before assigning base state to mode5.
     * Capturing the pre-push pointer made our ownership guard always fail. */
    if(*(volatile uintptr_t *)(arena_node_player_record+0x70u)!=arena_node_player_state+0x280u ||
       *(volatile uintptr_t *)(arena_node_player_state+0x280u+0x140u)!=hero) {
        ((int(*)(int,int))((rc3_base+0x00141DA6u)|1u))(0,1);
        ((void(*)(int,int))((rc3_base+0x000CFB68u)|1u))(0,4);
        arena_node_log("saved camera state rejected",i,n->bias); return;
    }
    arena_node_player_state+=0x280u;
    ((CameraVectorFn)((rc3_base+0x000CF72Cu)|1u))(0,cuboids+camera*0x80u+0x70u);
    ((CameraVectorFn)((rc3_base+0x000CF6E0u)|1u))(0,cuboids+camera*0x80u+0x30u);
    ((void(*)(int,float,float))((rc3_base+0x000CF898u)|1u))(0,
        *(volatile float *)(n->pvar+0x28u),*(volatile float *)(n->pvar+0x2Cu));
    n->direction=(local_team_index&1u)?3:4;
    n->angle=n->bias*3.5f*2.0f*NODE_PI;
    n->speed=n->fall=n->smooth=0.0f;
    n->previous[0]=n->previous[1]=0.0f;
    n->attached_ticks=n->endpoint_ticks=0;
    arena_node_active=(int)i;
    /* PS3 sets animation mirror8000 only in crank state3 at6F4FB0..FCC.
     * State4 (6F5950..599C) uses the unmirrored pose. Native animation
     * consumers8110FB20/81110180 negate X/change facing for this bit;
     * setting it for blue/state4 puts the hands and wrench away from bolt. */
    *(volatile uint16_t *)(hero+0x34u)=
        (*(volatile uint16_t *)(hero+0x34u)&(uint16_t)~0x8000u)|
        (n->direction==3?0x8000u:0u);
    arena_node_state(n->crank,n->direction);
    arena_node_owner_log("attach");
    arena_node_log("attach",i,n->bias);
}
static void arena_node_turn(ArenaNode *n,uintptr_t hero,float dt,float dt2,float ticks) {
    typedef void (*SmoothFn)(float *,float *,float,float,float,float);
    typedef void (*AngleFn)(float *,float,float,int);
    typedef void (*AnimFn)(int,int,float);
    uintptr_t g=rc3_base+0x00A0CEB0u;
    float *position=(float *)(g+0x80u);
    float cx=*(volatile float *)(n->crank+0x10u),cy=*(volatile float *)(n->crank+0x14u);
    float old=atan2f(cy-position[1],cx-position[0]);
    float inputx=*(volatile float *)(rc3_base+0x00A0F110u);
    float inputy=*(volatile float *)(rc3_base+0x00A0F114u);
    float yaw=*(volatile float *)(rc3_base+0x009D4B98u);
    float maxspeed=3.7f*dt,accel=5.5f*dt2,length,dot,x,y,angle,radius,dx,dy;
    float heading=*(volatile float *)(hero+0xF8u),floor,oldz=position[2];
    unsigned int animation=*(volatile uint8_t *)(hero+0x42u);
    int endpoint=n->direction==3?n->bias==1.0f:n->bias==0.0f;
    if(!arena_jump_finite(inputx)||!arena_jump_finite(inputy)||
       !arena_jump_finite(yaw)||!arena_jump_finite(heading)) { arena_node_detach(1); return; }
    if(endpoint) inputx=inputy=0.0f;
    if(n->direction==3) { inputx=-inputx; inputy=-inputy; }
    length=sqrtf(inputx*inputx+inputy*inputy);
    if(length>1.0f) { inputx/=length; inputy/=length; }
    x=inputx*cosf(yaw)-inputy*sinf(yaw);
    y=inputx*sinf(yaw)+inputy*cosf(yaw);
    dot=x*n->previous[0]+y*n->previous[1];
    n->previous[0]=x; n->previous[1]=y;
    n->speed=arena_node_clamp(n->speed+arena_node_clamp(dot-n->speed,-accel,accel),0.0f,maxspeed);
    if(n->speed<accel*0.25f) n->speed=0.0f;
    if(*(volatile uint8_t *)(hero+0x43u)!=0x33u &&
       !*(volatile unsigned int *)(g+0xC0Cu)) {
        int next=-1; float duration=14.5f;
        if(endpoint || (animation==0x30 && n->speed==0.0f)) next=0x2F;
        else if(animation==0x2F && n->speed>0.0f) next=0x30;
        else if(animation==0x30 && n->speed>maxspeed*0.6f) next=0x31;
        else if(animation==0x31 && n->speed<maxspeed*0.4f) { next=0x30; duration=16.5f; }
        if(next>=0 && next!=(int)animation)
            ((AnimFn)((rc3_base+0x0010F812u)|1u))(next,0,(float)(int)(duration*ticks));
    } else if((*(volatile unsigned int *)(g+0xC08u)&2u) &&
              *(volatile uint8_t *)(hero+0x43u)==0x33u)
        ((AnimFn)((rc3_base+0x0010F812u)|1u))(0x2F,0,(float)(int)(7.5f*ticks));
    position[0]+=cosf(heading)*n->speed;
    position[1]+=sinf(heading)*n->speed;
    angle=atan2f(cy-position[1],cx-position[0]);
    if(n->direction==4) { angle=arena_node_wrap(angle+NODE_PI); old=arena_node_wrap(old+NODE_PI); }
    radius=n->direction==3?-1.05f:1.05f;
    dx=cx+radius*cosf(angle)-position[0];
    dy=cy+radius*sinf(angle)-position[1]; length=sqrtf(dx*dx+dy*dy);
    if(length>0.0f) {
        float negative=-length,scale=*(volatile float *)(rc3_base+0x008155B0u);
        ((SmoothFn)((rc3_base+0x0018C16Eu)|1u))(&negative,&n->smooth,
            0.0f,0.015f*scale,0.3f*scale,7.0f*dt);
        position[0]+=dx*n->smooth/length; position[1]+=dy*n->smooth/length;
    }
    heading=arena_node_wrap(angle+NODE_PI*0.5f);
    *(volatile float *)(g+0x1A0u)=heading;
    ((AngleFn)((rc3_base+0x0018C5A2u)|1u))((float *)(g+0x98u),heading,dt*2.0f*NODE_PI,0);
    n->fall+=9.8f*dt2; position[2]-=n->fall-2.0f;
    floor=((float(*)(float *,int,int,float))((rc3_base+0x0018296Au)|1u))(position,0,0,0.5f);
    if(!arena_jump_finite(floor)) { position[2]=oldz; arena_node_detach(1); return; }
    position[2]-=2.0f;
    if(position[2]<floor) { position[2]=floor; n->fall=0.0f; }
    if(*(volatile uint8_t *)(hero+0x43u)!=0x33u) {
        float target=arena_node_wrap(angle+(n->direction==3?-1.0f:1.0f)*NODE_PI/12.0f);
        float *crankyaw=(float *)(n->crank+0xF8u);
        ((AngleFn)((rc3_base+0x0018C5A2u)|1u))(crankyaw,target,dt*NODE_PI,0);
        *crankyaw=arena_node_wrap(target+arena_node_clamp(arena_node_wrap(*crankyaw-target),-NODE_PI/3.0f,NODE_PI/3.0f));
    }
    n->angle+=(n->direction==3?1.0f:-1.0f)*arena_node_wrap(angle-old);
    n->bias=arena_node_clamp(n->angle/(3.5f*2.0f*NODE_PI),0.0f,1.0f);
    *(volatile float *)n->pvar=n->bias;
    /* PS3 6F9790..9864 changes allegiance only on an endpoint event;
     * partial recapture does not discard the last captured owner. */
    if(n->bias==0.0f && n->owner!=0) arena_node_capture(n,0);
    else if(n->bias==1.0f && n->owner!=1) arena_node_capture(n,1);
    /* Native SP8129C018 clears exactly this movement block after turning. */
    memset((void *)(g+0xF0u),0,0xA0u);
    ++n->attached_ticks;
    endpoint=n->direction==3?n->bias==1.0f:n->bias==0.0f;
    if(endpoint && ++n->endpoint_ticks>=(unsigned int)(60.5f*ticks)) {
        arena_node_log("captured",(unsigned int)arena_node_active,n->bias);
        arena_node_detach(1);
    }
}
static void arena_nodes_service(void) {
    typedef int (*InputFn)(int,int,int,int);
    uintptr_t hero,start,end,g; unsigned int i,frame;
    float dt,dt2,ticks; int state;
    if(!rc3_base || arena_match_phase!=ARENA_PHASE_RUNNING || arena_target_level!=44 ||
       !arena_owner_chain_valid(0,&hero)) return;
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(!arena_siege_pointer(start,0x100u)||end<=start||end-start>0x400000u||((end-start)&255u)) return;
    if(arena_nodes_span!=start || arena_nodes_hero!=hero || arena_nodes_code!=rc3_base) {
        arena_nodes_release(); arena_nodes_span=start; arena_nodes_hero=hero; arena_nodes_code=rc3_base;
    }
    frame=*(volatile unsigned int *)(rc3_base+0x00B539F8u);
    if(frame==arena_nodes_frame) return;
    arena_nodes_frame=frame;
    if(!arena_nodes_bind(start,end)) { arena_node_detach(1); return; }
    g=rc3_base+0x00A0CEB0u;
    if(!arena_jump_finite(*(volatile float *)(g+0x80u))||
       !arena_jump_finite(*(volatile float *)(g+0x84u))||
       !arena_jump_finite(*(volatile float *)(g+0x88u))) { arena_node_detach(1); return; }
    dt=*(volatile float *)(rc3_base+0x008155B8u);
    dt2=*(volatile float *)(rc3_base+0x008155BCu);
    ticks=*(volatile float *)(rc3_base+0x008155B4u);
    if(!(dt>0.0f&&dt<0.1f&&dt2>0.0f&&dt2<0.01f&&ticks>0.0f&&ticks<10.0f)) return;
    state=*(volatile int *)(rc3_base+0x00A0F474u);
    if(*(volatile int *)(rc3_base+0x00A0F700u)<=0) { arena_node_detach(0); return; }
    if(arena_local_ui_blocks_input()) return;
    if(arena_node_active>=0) {
        ArenaNode *n=&arena_nodes[arena_node_active];
        float dx=*(volatile float *)(n->crank+0x10u)-*(volatile float *)(g+0x80u);
        float dy=*(volatile float *)(n->crank+0x14u)-*(volatile float *)(g+0x84u);
        if(state!=0x37 || dx*dx+dy*dy>=16.0f ||
           (n->attached_ticks>(unsigned int)(60.5f*ticks) &&
            ((InputFn)((rc3_base+0x001BA9FCu)|1u))(0x80,(int)(7.5f*ticks),0,0))) {
            arena_node_detach(state==0x37); return;
        }
        arena_node_turn(n,hero,dt,dt2,ticks);
    }
    for(i=0;i<6;++i) {
        ArenaNode *n=&arena_nodes[i]; float dx,dy,dz,error;
        if(!n->initialized && !arena_node_initialize(n)) continue;
        arena_node_present(n,0);
        if(arena_node_active>=0) continue;
        if(n->idle_ticks<0x7FFFFFFFu) ++n->idle_ticks;
        if(state!=0 && state!=1 && state!=2) continue;
        if(n->bias==((local_team_index&1u)?1.0f:0.0f)) continue;
        dx=*(volatile float *)(n->crank+0x10u)-*(volatile float *)(g+0x80u);
        dy=*(volatile float *)(n->crank+0x14u)-*(volatile float *)(g+0x84u);
        dz=*(volatile float *)(g+0x88u)-0.3f-*(volatile float *)(n->crank+0x18u);
        error=fabsf(arena_node_wrap(*(volatile float *)(g+0x98u)-atan2f(dy,dx)));
        if(!(dx*dx+dy*dy<9.0f && fabsf(dz)<0.2f && error<1.91986215f)||
           n->idle_ticks<=(unsigned int)(90.5f*ticks)||
           *(volatile float *)(n->crank+0x18u)!=n->base_z||
           *(volatile int *)(rc3_base+0x00A0E0D8u)!=9||
           !*(volatile uintptr_t *)(g+0x1200u)||
           *(volatile uint8_t *)(rc3_base+0x00A0E0CAu)||
           *(volatile uint8_t *)(rc3_base+0x00A0F494u)) continue;
        if(((InputFn)((rc3_base+0x001BA9FCu)|1u))(0x80,(int)(12.5f*ticks),0,0))
            arena_node_attach(i,hero,ticks);
    }
}
