"""Run pickup, inventory and wheel-detail branches in an isolated x86 mock process.

Requires the already installed Visual Studio C compiler, not Vita3K or a game.
Native engine calls are replaced by deterministic ABI stubs; geometry/render/
audio authenticity remains covered by the separate ELF audit and runtime tests.
Generated files stay in the repository's excluded research build directory.
"""
from pathlib import Path
import os
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "plugin"
OUT = ROOT / "build" / "tests" / "pickups"


def function(text, name):
    start = re.search(r"(?m)^\s*static [^\n]*\b" + name + r"\([^;]*?\)\s*\{", text)
    if not start:
        raise AssertionError("missing source function: " + name)
    brace = text.index("{", start.start())
    masked = re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"', lambda m: " " * len(m[0]),
                    text[brace:], flags=re.S)
    depth = 0
    for i, c in enumerate(masked):
        depth += (c == "{") - (c == "}")
        if not depth:
            return text[start.start():brace + i + 1].strip()
    raise AssertionError("unclosed function: " + name)


def structure(text, name):
    end = text.index("} " + name + ";") + len("} " + name + ";")
    start = text.rfind("typedef struct", 0, end)
    return text[start:end]


weapons = (SOURCE / "rc3_arena_weapons.inc").read_text()
pickups = (SOURCE / "rc3_arena_pickups.inc").read_text()
main = (SOURCE / "rc3_native_menu.c").read_text()
wheel = (SOURCE / "rc3_arena_weapon_select.inc").read_text()
prefix = weapons[:weapons.index("static const ArenaNativeWeapon *arena_weapon_definition")]
header = r'''
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <math.h>
#define __sync_synchronize() MemoryBarrier()
#define __builtin_sqrtf sqrtf
typedef char require_x86[sizeof(uintptr_t)==4?1:-1];
#define ARENA_GSTREAM_OFFSET 0x00A03980u
#define ARENA_CLASS_COUNT_OFFSET 0x00B8CF90u
#define MOBY_ARRAY_BEGIN_OFFSET 0x00B8F2A0u
#define MOBY_ARRAY_END_OFFSET 0x00B8F2A4u
#define CURRENT_LEVEL_OFFSET 0x00816464u
#define ARENA_PHASE_RUNNING 3
#define ARENA_CRATE_MAX 32
#define ARENA_PAD_MAX 4
static uintptr_t rc3_base,arena_pickups_code,arena_pickups_span,arena_pickups_end;
static unsigned int arena_pickups_frame;
static int arena_match_phase=3,arena_free_camera_enabled;
static unsigned int enabled=3,available=3,owner_ok=1,scene_ok=1,ui_blocked;
static unsigned int diagnostic,hit_enabled,spawn_ok,animate_ok=1,breaks,consumes,restores;
static unsigned int allocations,queues,visible=1,nano_alloc_ok,nano_allocations;
static uintptr_t hero,crate,crate_pvar,drop_child,pad,pad_pvar,base,base_pvar;
static uintptr_t nano_child,nano_pvar,hit_event;
static struct {uintptr_t moby;unsigned int state,respawn_frames,timer,saved_flags,saved_98;} arena_crates[32];
typedef struct {uintptr_t computer,light;float current,maximum;unsigned int native_gadget_eligible;} ArenaSiegeSample;
static ArenaSiegeSample sample[2];
static int sample_valid=1;
static void append_log(const char *s){assert(s && *s);}
static int arena_weapon_scene(void){return scene_ok;}
static int arena_plausible_pointer(uintptr_t p){return p!=0;}
static int install_arena_gstream_patch(void){return 1;}
static int arena_owner_chain_valid(int x,uintptr_t *out){(void)x;if(out)*out=hero;return owner_ok;}
static int arena_vehicle_active(void){return 0;}
static int arena_turret_active(void){return 0;}
static int arena_local_ui_blocks_input(void){return ui_blocked;}
static int arena_jump_finite(float x){return isfinite(x);}
static int arena_weapon_available(unsigned int);
static int arena_setup_weapon_enabled(unsigned int);
static void arena_weapon_gate_probe(const char *s,unsigned int g,unsigned int reason){
    (void)s;(void)g;diagnostic=reason;
}
static int arena_siege_sample(ArenaSiegeSample out[2]){memcpy(out,sample,sizeof(sample));return sample_valid;}
'''
parts = [header, prefix]
for name in ("arena_weapon_definition", "arena_weapon_bit", "arena_weapon_owned"):
    parts.append(function(weapons, name))
parts.append(r'''
static int arena_weapon_available(unsigned int g){return (available&enabled&arena_weapon_bit(g))!=0;}
static int arena_setup_weapon_enabled(unsigned int g){return (enabled&arena_weapon_bit(g))!=0;}
static int install_arena_native_gun_capacity(void){
    *(uint16_t *)(rc3_base+0x809500+47*0xF0+0x8A)=500;return 1;
}
static int arena_weapon_projectile(unsigned int c,uintptr_t p){(void)c;(void)p;return 1;}
''')
for name in ("arena_weapon_prepare", "arena_weapon_grant", "arena_weapon_select",
             "arena_weapon_restore_firearm", "arena_weapons_release"):
    parts.append(function(weapons, name))
parts.append(function(main, "arena_weapon_default_loadout"))
parts.extend([structure(pickups, "ArenaWeaponDrop"),
              structure(pickups, "ArenaNanoOrb"), structure(pickups, "ArenaNanoPickup"),
              structure(pickups, "ArenaMapPad")])
parts.append(r'''
static ArenaWeaponDrop arena_weapon_drops[32];
static ArenaNanoPickup arena_nano_retired_owner,arena_nano[ARENA_CRATE_MAX];
static void arena_nano_emit_frame(ArenaNanoPickup *n){(void)n;}
/* Full arrival code and particle lifetime are executed by test_rc3_nano_arrival.py. */
static void arena_nano_arrival_frame(ArenaNanoPickup *n,const float *target,const float *velocity){
    (void)n;(void)target;(void)velocity;
}
static void arena_nano_diagnostic(ArenaNanoPickup *n,const char *phase){(void)n;(void)phase;}
static unsigned int nano_random=20,nano_deleted,nano_destroyed,nano_maintained,nano_trails;
static void native_nano_gravity(const float *position,float *out,const float *in,float amount){
    (void)position;if(out!=in)memcpy(out,in,4*sizeof(float));out[2]+=amount;
}
static void native_nano_rotate(float *out,const float *in,const float *axis,float angle){
    (void)axis;(void)angle;if(out!=in)memcpy(out,in,4*sizeof(float));
}
static int native_nano_random(int low,int high){assert(low==20 && high==80);return (int)nano_random;}
static float native_nano_float(float low,float high){assert(low==0.0f && high==0.01f);return 0.0f;}
static void native_nano_delete(uintptr_t sprite){assert(sprite);++nano_deleted;}
static void native_nano_maintain(void){++nano_maintained;}
static uintptr_t native_nano_trail(const float *p,int lifetime,int a,int b){
    assert(p[3]==1.0f && lifetime==20 && !a && !b);++nano_trails;return 0;
}
static void native_nano_destroy(uintptr_t child){
    unsigned int i;uintptr_t pv=*(uintptr_t *)(child+0x68);assert(child==nano_child);++nano_destroyed;
    for(i=0;i<4;i++){uintptr_t sprite=*(uintptr_t *)(pv+0x30+i*4);
        if(sprite){native_nano_delete(sprite);*(uintptr_t *)(pv+0x30+i*4)=0;}}
    *(uint8_t *)(child+0x20)=*(uintptr_t *)(rc3_base+0x10ACCD0)==child?4:0x80;
}

static ArenaMapPad arena_pads[4];
static int arena_pad_count;
static void arena_pickup_sound(uintptr_t m,int kind){assert(m);if(kind==1)++consumes;}
static uintptr_t native_hit(uintptr_t m,uint32_t mask,int keep){
    assert(m==crate && mask==0x0B030001 && !keep);return hit_enabled?hit_event:0;
}
static void native_break(uintptr_t m,uintptr_t owner,uintptr_t hit){
    assert(m==crate && !owner && hit==hit_event);++breaks;
}
static void native_state(uintptr_t m,int state,int secondary){
    assert(secondary==-1);*(uint8_t *)(m+0x20)=(uint8_t)state;*(uint8_t *)(m+0xBE)&=~1;
}
static uintptr_t native_nano(uintptr_t m,int flags){
    assert(m==crate && flags==0);++nano_allocations;
    if(!nano_alloc_ok)return 0;
    *(uintptr_t *)(nano_child+0x68)=nano_pvar;
    *(uintptr_t *)(nano_child+0xB8)=m;
    *(uint16_t *)(nano_child+0xAA)=0x1AF3;
    return nano_child;
}
static void arena_crate_restore_health(uintptr_t m,uintptr_t p){(void)m;*(float *)(p+0x30)=1.0f;}
static uintptr_t arena_crate_health_pvar(uintptr_t m){return m==crate?crate_pvar:0;}
static int native_visible(const float *p,float radius){assert(p[3]==2.0f && radius==64.0f);return visible?0:-1;}
static uintptr_t native_texture(int logical){assert(logical==0x13);return rc3_base+0x1808000;}
static void native_attach(uintptr_t m,int index,uintptr_t record){
    assert(m==pad && !index && record==pad_pvar+0x10);
    *(uint8_t *)(record+1)=1;*(uint32_t *)(record+4)=0x70000040;
    *(uintptr_t *)(record+8)=*(uintptr_t *)(m+0x54);*(uintptr_t *)(m+0x54)=record;
}
static void native_unlink(uintptr_t m,uintptr_t record){
    assert(m==pad && record==pad_pvar+0x10 && *(uintptr_t *)(m+0x54)==record);
    *(uintptr_t *)(m+0x54)=*(uintptr_t *)(record+8);memset((void *)record,0,0x40);
}
static int native_enter(uintptr_t m){int first=!(*(uint8_t *)(m+0xBE)&1);*(uint8_t *)(m+0xBE)|=1;return first;}
static void native_queue(uintptr_t callback,uintptr_t m){assert(callback && m==pad);++queues;}
static float native_approach(float *p,float target,float step){
    float d=target-*p;if(d>step)d=step;if(d<-step)d=-step;*p+=d;return fabsf(target-*p);
}
static void native_quat(float *out,int axis,float angle){assert(axis==2);out[0]=out[1]=0;out[2]=angle;out[3]=1;}
static float native_angle(float a,float b){return a-b;}
static void arena_pad_draw(uintptr_t m){(void)m;}
static void arena_pad_discover(void){assert(0);}
''')
for name in ("arena_pickup_ptr", "arena_pickup_generation_valid", "arena_pickup_moby",
             "arena_pickup_local", "arena_pickup_model", "arena_pickup_hit",
             "arena_pickup_break", "arena_pickup_near", "arena_pickup_consume",
             "arena_pickup_respawn_ready", "arena_pickup_restore",
             "arena_nano_child_valid", "arena_nano_spawn", "arena_nano_destroy",
             "arena_nano_target", "arena_nano_begin_collect", "arena_nano_curve",
             "arena_nano_collect_frame", "arena_health_pickup_frame"):
    parts.append(function(pickups, name))
parts.append(r'''
static int arena_drop_valid(ArenaWeaponDrop *d){return d->child && *(uintptr_t *)(crate_pvar+0x78)==d->child;}
static int arena_drop_spawn(ArenaWeaponDrop *d,uintptr_t p){
    if(!spawn_ok)return 0;if(!d->child)++allocations;
    d->child=drop_child;*(uintptr_t *)(p+0x78)=drop_child;return 1;
}
static int arena_drop_animate(ArenaWeaponDrop *d){assert(d->child);return animate_ok;}
static void arena_drop_destroy(ArenaWeaponDrop *d){d->child=0;*(uintptr_t *)(crate_pvar+0x78)=0;}
''')
for name in ("arena_pickup_crate_reset", "arena_weapon_pickup_frame",
             "arena_pad_valid", "arena_pad_chain", "arena_pad_release_all", "arena_pad_texture_ready",
             "arena_pad_base_available", "arena_pad_set_state", "arena_pad_service"):
    parts.append(function(pickups, name))
parts.append(r'''
static uint32_t *ammo(unsigned int g){return (uint32_t *)(rc3_base+0xA0F900+4*g);}
static void reset(void){
    arena_weapons_release();memset((void *)rc3_base,0,0x02000000);
    memset(arena_crates,0,sizeof(arena_crates));memset(arena_weapon_drops,0,sizeof(arena_weapon_drops));
    memset(arena_nano,0,sizeof(arena_nano));
    enabled=available=3;owner_ok=scene_ok=1;ui_blocked=0;hit_enabled=0;spawn_ok=0;animate_ok=1;
    breaks=consumes=restores=allocations=queues=0;visible=sample_valid=1;
    arena_pickups_code=rc3_base;arena_pickups_span=rc3_base+0x1700000;arena_pickups_end=arena_pickups_span+0x10000;
    *(uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)=arena_pickups_span;
    *(uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET)=arena_pickups_end;
    *(uintptr_t *)(rc3_base+0xB8F2A8)=arena_pickups_end+0x10000;
    *(int *)(rc3_base+CURRENT_LEVEL_OFFSET)=44;*(int *)(rc3_base+0xA0F700)=50;
    *(int *)(rc3_base+0x816510)=100;*(unsigned int *)(rc3_base+ARENA_CLASS_COUNT_OFFSET)=10;
    *(float *)(rc3_base+0x8155B8)=1.0f/60.0f;*(float *)(rc3_base+0x8155B4)=1.0f;
    *(uint16_t *)(rc3_base+0x809500+111*0xF0+0x8A)=10;
    hero=arena_pickups_end+0x100;crate=arena_pickups_span;crate_pvar=rc3_base+0x1800000;
    hit_event=rc3_base+0x1802000;drop_child=arena_pickups_end+0x200;
    nano_child=arena_pickups_end+0x300;nano_pvar=rc3_base+0x180A000;
    *(uint16_t *)(crate+0xAA)=0x1ABC;*(uintptr_t *)(crate+0x68)=crate_pvar;
    *(uint32_t *)(hit_event+0x24)=1;*(int *)(hit_event+0x2C)=1;
    arena_crates[0].moby=crate;arena_crates[0].state=1;arena_pickups_frame=100;
    *ammo(47)=37;*ammo(111)=5;
}
static void inventory_tests(void){
    reset();assert(arena_weapon_prepare());assert(!arena_weapon_owned(47) && !arena_weapon_owned(111));
    assert(*ammo(47)==37 && *ammo(111)==5);
    assert(arena_weapon_default_loadout());assert(arena_weapon_owned(47) && !arena_weapon_owned(111));
    assert(*ammo(47)==500 && *ammo(111)==5);
    assert(!arena_weapon_select(111) && (diagnostic&16));
    *(uint32_t *)(rc3_base+0xA0F4C4)=47;*(uint32_t *)(rc3_base+0xA0CE88)=47;
    assert(arena_weapon_grant(111,"world test"));assert(arena_weapon_owned(111) && *ammo(111)==8);
    assert(*(uint32_t *)(rc3_base+0xA0F4C4)==47 && *(uint32_t *)(rc3_base+0xA0CE88)==47);
    *ammo(111)=0;assert(arena_weapon_select(111));assert(*ammo(111)==0);
    arena_weapons_release();assert(*ammo(47)==37 && *ammo(111)==5);
    assert(!arena_weapon_owned(47) && !arena_weapon_owned(111));
    reset();enabled=available=2;assert(arena_weapon_default_loadout());
    assert(!arena_weapon_owned(47) && arena_weapon_owned(111) && *ammo(111)==8);
    reset();available=2;assert(!arena_weapon_default_loadout());assert(!arena_weapon_owned(111));
    reset();*(int *)(rc3_base+0xA0F700)=0;assert(!arena_weapon_grant(111,"dead"));assert(*ammo(111)==5);
    reset();owner_ok=0;assert(!arena_weapon_grant(111,"foreign owner"));
    reset();assert(arena_weapon_grant(111,"generation test"));*ammo(111)=3;
    *(uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)+=0x100;
    assert(!arena_weapon_owned(111));arena_weapons_release();assert(*ammo(111)==3);
}
static void drop_tests(void){
    reset();assert(arena_weapon_default_loadout());
    arena_weapon_pickup_frame(0,crate,crate_pvar);assert(!breaks && !consumes && !arena_weapon_owned(111));
    hit_enabled=1;arena_weapon_pickup_frame(0,crate,crate_pvar);
    assert(breaks==1 && arena_crates[0].state==4 && !consumes && !arena_crates[0].timer);
    spawn_ok=1;animate_ok=0;arena_weapon_pickup_frame(0,crate,crate_pvar);assert(!consumes);
    animate_ok=1;ui_blocked=1;arena_weapon_pickup_frame(0,crate,crate_pvar);assert(!consumes);
    ui_blocked=0;*(float *)(hero+0x10)=3;arena_weapon_pickup_frame(0,crate,crate_pvar);assert(!consumes);
    *(float *)(hero+0x10)=0;arena_pickups_frame=777;arena_weapon_pickup_frame(0,crate,crate_pvar);
    assert(consumes==1 && arena_weapon_owned(111) && *ammo(111)==8 && allocations==1);
    assert(arena_crates[0].state==2 && arena_crates[0].timer==777 && !*(uintptr_t *)(crate_pvar+0x78));
    assert(*(uint8_t *)(crate+0x20)==6);
    arena_weapon_pickup_frame(0,crate,crate_pvar);assert(consumes==1);
    arena_crates[0].respawn_frames=80;arena_crates[0].timer=0xFFFFFFC0;arena_pickups_frame=0x10;
    assert(!arena_pickup_respawn_ready(0,crate_pvar));
    *(uint32_t *)(crate_pvar+0x84)=1;assert(arena_pickup_respawn_ready(0,crate_pvar));
    arena_crates[0].respawn_frames=0;assert(!arena_pickup_respawn_ready(0,crate_pvar));
    *(uintptr_t *)(crate_pvar+0x78)=123;assert(!arena_pickup_crate_reset(0,crate,crate_pvar));
    *(uintptr_t *)(crate_pvar+0x78)=0;assert(arena_pickup_crate_reset(0,crate,crate_pvar));
    *(uint16_t *)(crate+0xAA)=0x1ABD;assert(!arena_weapon_pickup_frame(0,crate,crate_pvar));
}
static void allocation_tests(void){
    ArenaNanoPickup n;reset();memset(&n,0,sizeof(n));n.crate=crate;
    nano_allocations=nano_alloc_ok=0;
    assert(!arena_nano_spawn(&n,crate_pvar));assert(nano_allocations==1 && !consumes);
    arena_pickups_frame=159;assert(!arena_nano_spawn(&n,crate_pvar));assert(nano_allocations==1);
    arena_pickups_frame=160;nano_alloc_ok=1;assert(arena_nano_spawn(&n,crate_pvar));
    assert(nano_allocations==2 && *(uintptr_t *)(crate_pvar+0x78)==nano_child);
    assert(arena_nano_spawn(&n,crate_pvar) && nano_allocations==2);
    reset();memset(&n,0,sizeof(n));n.crate=crate;nano_allocations=0;
    *(uintptr_t *)(crate_pvar+0x78)=drop_child;
    assert(!arena_nano_spawn(&n,crate_pvar) && nano_allocations==0);
}
static void nano_setup(ArenaNanoPickup *n,float scale){
    unsigned int i;
    reset();memset(n,0,sizeof(*n));memset(&arena_nano_retired_owner,0,sizeof(arena_nano_retired_owner));
    n->crate=crate;nano_alloc_ok=1;nano_random=20;
    nano_deleted=nano_destroyed=nano_maintained=nano_trails=0;
    assert(arena_nano_spawn(n,crate_pvar));
    *(float *)(rc3_base+0x8155B4)=scale;
    *(uint8_t *)(nano_child+0x20)=2;
    *(float *)(hero+0x10)=1.0f;
    for(i=0;i<4;i++){
        uintptr_t sprite=rc3_base+0x180B000+i*0x40;
        *(uintptr_t *)(nano_pvar+0x30+i*4)=sprite;
        *(float *)(sprite+0x10)=0.25f*(float)i;
    }
}
static void nano_lifecycle_tests(void){
    ArenaNanoPickup n;unsigned int i,frames;
    const float scales[]={0.5f,1.0f,2.0f,1.25f};
    const unsigned int random_values[]={20,79};
    unsigned int k;
    for(i=0;i<4;i++)for(k=0;k<2;k++){
        nano_setup(&n,scales[i]);nano_random=random_values[k];
        assert(arena_nano_begin_collect(&n,hero));
        assert(n.consume_frames==(unsigned int)(300.5f*scales[i]));
        assert(n.orb[0].total==(int)(scales[i]*((float)nano_random+0.5f)));
        assert(n.orb[3].remaining==n.orb[0].total);
        assert(*(uint8_t *)(nano_child+0x20)==3 && *(uint8_t *)(nano_child+0x30)==255);
        assert(*(int *)(rc3_base+0xA0F700)==50); /* visual initializer grants no HP */
    }
    nano_setup(&n,0.0f);assert(!arena_nano_begin_collect(&n,hero));
    assert(!n.consume_frames && *(uint8_t *)(nano_child+0x20)==2);
    nano_setup(&n,17.0f);assert(!arena_nano_begin_collect(&n,hero));
    nano_setup(&n,1.0f);memset((void *)(nano_pvar+0x30),0,16);
    assert(!arena_nano_begin_collect(&n,hero) && !n.consume_frames);
    nano_setup(&n,1.0f);*(float *)(hero+0x10)=NAN;
    assert(!arena_nano_begin_collect(&n,hero) && !n.consume_frames);
    nano_setup(&n,1.0f);*(uintptr_t *)(rc3_base+0x10ACCD0)=nano_child;
    assert(arena_nano_begin_collect(&n,hero));
    frames=n.consume_frames;
    for(i=0;i<20;i++)arena_nano_collect_frame(&n);
    assert(n.arrived && n.consume_frames==frames-20 && n.child==nano_child);
    assert(nano_deleted==4 && !nano_destroyed && nano_trails==19*4 && nano_maintained==20);
    assert(*(uint8_t *)(nano_child+0x20)==3);
    while(n.consume_frames)arena_nano_collect_frame(&n);
    assert(nano_destroyed==1 && nano_deleted==4 && !n.child);
    assert(*(int *)(rc3_base+0xA0F700)==50);
    nano_setup(&n,2.0f);*(uintptr_t *)(rc3_base+0x10ACCD0)=nano_child;
    assert(arena_nano_begin_collect(&n,hero));frames=n.consume_frames;
    while(n.consume_frames)arena_nano_collect_frame(&n);
    assert(nano_maintained==frames && nano_destroyed==1 && nano_deleted==4);
    assert(arena_nano_retired_owner.child==nano_child && *(uint8_t *)(nano_child+0x20)==4);
    arena_nano_destroy(&arena_nano_retired_owner,1);
    assert(!*(uintptr_t *)(rc3_base+0x10ACCD0) && nano_destroyed==2 && nano_deleted==4);
    nano_setup(&n,1.0f);assert(arena_nano_begin_collect(&n,hero));owner_ok=0;
    arena_nano_collect_frame(&n);assert(!n.child && !n.consume_frames && nano_destroyed==1);
    nano_setup(&n,1.0f);assert(arena_nano_begin_collect(&n,hero));hero+=0x100;
    arena_nano_collect_frame(&n);assert(!n.child && nano_destroyed==1);
    nano_setup(&n,1.0f);assert(arena_nano_begin_collect(&n,hero));
    *(uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)+=0x100;
    arena_nano_collect_frame(&n);assert(!n.child && !n.consume_frames && !nano_destroyed && !nano_deleted);
    nano_setup(&n,1.0f);assert(arena_nano_begin_collect(&n,hero));
    *(uintptr_t *)(nano_pvar+0x30)=0; /* independently removed sprite stays untouched */
    arena_nano_collect_frame(&n);assert(!nano_deleted && nano_trails==3);
}

static void nano_health_setup(void){
    ArenaNanoPickup n;nano_setup(&n,1.0f);arena_nano[0]=n;
    *(uint16_t *)(crate+0xAA)=0x1AF2;arena_crates[0].state=4;
}
static void nano_health_tests(void){
    nano_health_setup();*(int *)(rc3_base+0xA0F700)=100;
    assert(arena_health_pickup_frame(0,crate,crate_pvar));
    assert(!consumes && !arena_nano[0].consume_frames && arena_crates[0].state==4);
    nano_health_setup();*(int *)(rc3_base+0xA0F700)=0;
    arena_health_pickup_frame(0,crate,crate_pvar);assert(!consumes && *(int *)(rc3_base+0xA0F700)==0);
    nano_health_setup();ui_blocked=1;
    arena_health_pickup_frame(0,crate,crate_pvar);assert(!consumes && *(int *)(rc3_base+0xA0F700)==50);
    nano_health_setup();owner_ok=0;
    arena_health_pickup_frame(0,crate,crate_pvar);assert(!consumes);
    nano_health_setup();*(float *)(hero+0x10)=3;
    arena_health_pickup_frame(0,crate,crate_pvar);assert(!consumes);
    nano_health_setup();memset((void *)(nano_pvar+0x30),0,16);
    arena_health_pickup_frame(0,crate,crate_pvar);assert(!consumes && *(int *)(rc3_base+0xA0F700)==50);
    nano_health_setup();*(float *)(rc3_base+0x8155B4)=0;
    arena_health_pickup_frame(0,crate,crate_pvar);assert(!consumes && *(int *)(rc3_base+0xA0F700)==50);
    nano_health_setup();*(uintptr_t *)(crate_pvar+0x78)=drop_child;
    arena_health_pickup_frame(0,crate,crate_pvar);assert(!consumes);
    nano_health_setup();arena_pickups_frame=777;
    assert(arena_health_pickup_frame(0,crate,crate_pvar));
    assert(consumes==1 && *(int *)(rc3_base+0xA0F700)==100);
    assert(arena_crates[0].state==2 && arena_crates[0].timer==777);
    assert(!*(uintptr_t *)(crate_pvar+0x78) && arena_nano[0].consume_frames==300);
    assert(*(uint8_t *)(nano_child+0x20)==3);
    *(int *)(rc3_base+0xA0F700)=40;arena_health_pickup_frame(0,crate,crate_pvar);
    assert(consumes==1 && *(int *)(rc3_base+0xA0F700)==40 && arena_nano[0].consume_frames==299);
}

static void pad_setup(unsigned int cls){
    uintptr_t desc=rc3_base+0x1805000;
    reset();assert(arena_weapon_default_loadout());*ammo(47)=10;
    memset(arena_pads,0,sizeof(arena_pads));arena_pad_count=1;
    pad=arena_pickups_span+0x100;pad_pvar=rc3_base+0x1804000;
    base=arena_pickups_span+0x200;base_pvar=rc3_base+0x1806000;
    arena_pads[0].moby=pad;arena_pads[0].pvar=pad_pvar;arena_pads[0].descriptor=desc;
    *(uint16_t *)(pad+0xAA)=(uint16_t)cls;*(uintptr_t *)(pad+0x68)=pad_pvar;
    *(uintptr_t *)(pad+0x24)=desc;*(uint8_t *)(pad+0x30)=64;
    *(uintptr_t *)(pad+0x64)=(rc3_base+(cls==0x1388?0x3143D0:0x32A5E8))|1;
    *(uint8_t *)(rc3_base+0xB8AF90+cls)=2;*(uint16_t *)(rc3_base+0xB8ADB0+4)=(uint16_t)cls;
    *(uintptr_t *)(rc3_base+0xB8A540+8)=desc;*(uintptr_t *)desc=desc+0x100;
    *(uint32_t *)(pad_pvar+0x50)=2;*(uint16_t *)(base+0xAA)=0xCBE;*(uintptr_t *)(base+0x68)=base_pvar;
    *(uintptr_t *)(rc3_base+0x7FBC74)=rc3_base+0x1807000;
    *(uintptr_t *)(rc3_base+0xB5FC74)=rc3_base+0x1809000;
    *(uintptr_t *)(rc3_base+0x1808000)=rc3_base+0x1808100;
    memset(sample,0,sizeof(sample));sample[0].light=base;sample[0].current=sample[0].maximum=100;
}
static void pad_tests(void){
    int i;pad_setup(0x1388);
    arena_pad_service();assert(*ammo(47)==10 && !arena_pads[0].collector);
    *(uintptr_t *)(rc3_base+0xA0CEB0+0x35C)=pad;
    *(int16_t *)(rc3_base+0xA0CEB0+0x36E)=1;arena_pad_service();assert(*ammo(47)==10);
    *(int16_t *)(rc3_base+0xA0CEB0+0x36E)=0;arena_pad_service();
    assert(*ammo(47)==500 && !arena_weapon_owned(111) && *ammo(111)==5);
    assert(arena_pads[0].state==2 && arena_pads[0].collector==hero);
    *ammo(47)=499;for(i=0;i<40;i++)arena_pad_service();assert(*ammo(47)==499 && queues>0);
    *(uintptr_t *)(rc3_base+0xA0CEB0+0x35C)=0;arena_pad_service();arena_pad_service();
    *(uintptr_t *)(rc3_base+0xA0CEB0+0x35C)=pad;arena_pad_service();assert(*ammo(47)==500);
    pad_setup(0x1388);sample[0].current=99;*(uintptr_t *)(rc3_base+0xA0CEB0+0x35C)=pad;
    arena_pad_service();assert(*ammo(47)==10 && arena_pads[0].base_blocked);
    sample[0].current=100;arena_pad_service();assert(*ammo(47)==10);
    pad_setup(0x15EE);*(uintptr_t *)(rc3_base+0xA0CEB0+0x35C)=pad;
    *(int *)(rc3_base+0xA0F700)=100;arena_pad_service();assert(arena_pads[0].state==1);
    *(int *)(rc3_base+0xA0F700)=0;arena_pad_service();assert(*(int *)(rc3_base+0xA0F700)==0);
    *(int *)(rc3_base+0xA0F700)=20;arena_pad_service();
    assert(*(int *)(rc3_base+0xA0F700)==100 && arena_pads[0].state==2);
    assert(*ammo(47)==10);
    arena_pad_release_all();
    assert(arena_pad_count==-1 && !*(uintptr_t *)(pad+0x54));
    assert(!*(uint8_t *)(pad+0x20) && !*(uint8_t *)(pad_pvar+0x11));
    assert(*(uint32_t *)(pad_pvar+0x50)==2);
    pad_setup(0x1388);visible=0;*(uintptr_t *)(rc3_base+0xA0CEB0+0x35C)=pad;
    arena_pad_service();assert(*ammo(47)==10 && !arena_pads[0].added);
    visible=1;arena_pad_service();assert(*ammo(47)==500);
    *(uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)+=0x100;
    arena_pad_release_all();assert(*(uintptr_t *)(pad+0x54)==pad_pvar+0x10);
}
int main(void){
    rc3_base=(uintptr_t)VirtualAlloc((void *)0x81000000u,0x02000000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    assert(rc3_base==0x81000000u);
    inventory_tests();drop_tests();allocation_tests();nano_lifecycle_tests();nano_health_tests();pad_tests();
    assert(VirtualFree((void *)rc3_base,0,MEM_RELEASE));
    puts("PASS: actual-source inventory, world drops, retries, timers, pad contact/latches/heal, Nanotech health grant/scaled travel/lifetime/cleanup, base stops and wheel details.");
    return 0;
}
''')
code = "\n\n".join(parts)
wheel_support = r'''
typedef const char *(*NativeUiLocalizeFn)(int);
typedef void (*NativeUiTripleFn)(int,int,int);
typedef void (*NativeUiSetColorFn)(int,uint32_t);
static int arena_weapon_select_choice;
static unsigned int arena_weapon_select_page_ticks;
static int arena_traversal_equipment_available(void){return 0;}
static unsigned int arena_weapon_select_detail_gadget,arena_weapon_select_detail_ammo;
static unsigned int arena_weapon_select_detail_logs,wheel_color;
static unsigned int wheel_name_visible,wheel_ammo_visible;
static char arena_weapon_select_ammo_text[16],wheel_name[64],wheel_ammo[16];
static const char *wheel_localize(int id){
    return id==0xB8?"N60 Storm":(id==0xAA3?"Flux Rifle":0);
}
static void wheel_text(int id,const char *text){
    if(id==ARENA_WEAPON_NAME)snprintf(wheel_name,sizeof(wheel_name),"%s",text);
    else {assert(id==ARENA_WEAPON_AMMO);snprintf(wheel_ammo,sizeof(wheel_ammo),"%s",text);}
}
static void wheel_flag(int id,int bit,int active){
    assert(bit==1);
    if(id==ARENA_WEAPON_NAME)wheel_name_visible=(unsigned int)active;
    else {assert(id==ARENA_WEAPON_AMMO);wheel_ammo_visible=(unsigned int)active;}
}
static void wheel_set_color(int id,uint32_t color){assert(id==ARENA_WEAPON_AMMO);wheel_color=color;}
'''
wheel_tests = r'''
static void wheel_tests(void){
    reset();
    *(int16_t *)(rc3_base+0x809500+47*0xF0+0x44)=0xB8;
    *(int16_t *)(rc3_base+0x809500+111*0xF0+0x44)=0xAA3;
    arena_weapon_select_detail_gadget=arena_weapon_select_detail_ammo=0;
    arena_weapon_select_choice=0;
    arena_weapon_select_details();assert(!wheel_name_visible && !wheel_ammo_visible);
    assert(arena_weapon_default_loadout());
    arena_weapon_select_details();
    assert(wheel_name_visible && wheel_ammo_visible);
    assert(!strcmp(wheel_name,"N60 Storm") && !strcmp(wheel_ammo,"500"));
    arena_weapon_select_choice=6;
    arena_weapon_select_details();assert(!wheel_name_visible && !wheel_ammo_visible);
    assert(arena_weapon_grant(111,"wheel grant"));
    arena_weapon_select_details();
    assert(wheel_name_visible && wheel_ammo_visible);
    assert(!strcmp(wheel_name,"Flux Rifle") && !strcmp(wheel_ammo,"8"));
    *ammo(111)=0;arena_weapon_select_details();
    assert(!strcmp(wheel_ammo,"0") && wheel_color==0x804040FFu && *ammo(111)==0);
    arena_weapon_select_choice=1;arena_weapon_select_details();
    assert(!wheel_name_visible && !wheel_ammo_visible);
    arena_weapon_select_choice=0;*ammo(47)=37;arena_weapon_select_details();
    assert(!strcmp(wheel_name,"N60 Storm") && !strcmp(wheel_ammo,"37") && *ammo(47)==37);
    assert(wheel_color==0x8066CCFFu);
    *(int16_t *)(rc3_base+0x809500+47*0xF0+0x44)=0;
    arena_weapon_select_details();assert(!wheel_name_visible && !wheel_ammo_visible);
    assert(arena_weapon_select_detail_logs==1);
}
'''
wheel_defines = "\n".join(
    re.search(r"(?m)^#define\s+" + name + r"\s+.+$", wheel).group(0)
    for name in ("ARENA_WEAPON_NAME", "ARENA_WEAPON_AMMO")
)
wheel_code = wheel_defines + "\n" + wheel_support + "\n" + "\n".join(
    function(wheel, name) for name in ("arena_weapon_select_gadget", "arena_weapon_select_available", "arena_weapon_select_details")
) + "\n" + wheel_tests
code = code.replace("int main(void){", wheel_code + "\nint main(void){", 1)
code = code.replace("inventory_tests();drop_tests();allocation_tests();nano_lifecycle_tests();nano_health_tests();pad_tests();",
                    "inventory_tests();drop_tests();allocation_tests();nano_lifecycle_tests();nano_health_tests();pad_tests();wheel_tests();")
targets = {
    "0x0019F8BCu": "native_nano_gravity", "0x00022658u": "native_nano_rotate",
    "0x000D4B48u": "native_nano_random", "0x000D4B9Eu": "native_nano_float",
    "0x000B7CE8u": "native_nano_delete", "0x0050D498u": "native_nano_maintain",
    "0x0050E1F4u": "native_nano_destroy", "0x001C7EB6u": "native_nano_trail",
    "GET_HIT_EVENT_OFFSET": "native_hit", "CRATE_BREAK_EFFECT_OFFSET": "native_break",
    "MOBY_SET_STATE_OFFSET": "native_state", "0x0050D34Cu": "native_nano",
    "0x00022DF8u": "native_visible", "0x000E4BB4u": "native_texture",
    "0x0017A2D6u": "native_attach", "0x001AB322u": "native_enter",
    "0x00178A72u": "native_unlink",
    "0x000E6F24u": "native_queue", "0x0018C034u": "native_approach",
    "0x000221C2u": "native_quat", "0x00022BB0u": "native_angle",
    "0x0020BAC0u": "wheel_text", "NATIVE_UI_LOCALIZE_OFFSET": "wheel_localize",
    "NATIVE_UI_SET_VISIBLE_OFFSET": "wheel_flag", "NATIVE_UI_SET_COLOR_OFFSET": "wheel_set_color",
}
for offset, target in targets.items():
    code = re.sub(r"\(\(\s*rc3_base\s*\+\s*" + re.escape(offset) + r"\s*\)\s*\|\s*1u\s*\)",
                  "(uintptr_t)" + target, code)
code = code.replace(" __attribute__((aligned(16)))", "")
assert "!active || !n->consume_frames" not in function(pickups, "arena_nano_collect_frame")
collect = function(pickups, "arena_nano_collect_frame")
assert collect.index("if(!n->consume_frames){arena_nano_destroy(n,0);return;}") < collect.index("for(i=0;i<4;++i)")
OUT.mkdir(parents=True, exist_ok=True)
(OUT / "pickup-regression.generated.c").write_text(code)
vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio" / "Installer" / "vswhere.exe"
vs = subprocess.check_output([str(vswhere), "-latest", "-products", "*", "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"], text=True).strip()
vcvars = Path(vs) / "VC" / "Auxiliary" / "Build" / "vcvarsall.bat"
cmd = (f'call "{vcvars}" x86 >nul && cl /nologo /W3 /WX /std:c11 '
       'pickup-regression.generated.c /Fe:pickup-regression.exe '
       '/Fo:pickup-regression.obj /link /LARGEADDRESSAWARE && .\\pickup-regression.exe')
environment = dict(os.environ)
environment["PATH"] = str(vswhere.parent) + os.pathsep + environment.get("PATH", "")
subprocess.run(f'"{os.environ["ComSpec"]}" /d /s /c "{cmd}"',
               cwd=OUT, env=environment, check=True)
