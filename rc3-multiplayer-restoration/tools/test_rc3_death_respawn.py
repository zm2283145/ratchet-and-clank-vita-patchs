"""Exercise actual death admission/countdown code in isolated x86 mock memory.

This is an offline adapter test, not a damage fixture or native physics test.
"""
from pathlib import Path
import os
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build" / "tests" / "death_respawn"
src = (ROOT / "plugin/rc3_native_menu.c").read_text()


def function(name):
    m = re.search(r"(?m)^static [^\n]*\b" + name + r"\([^;]*?\)\s*\{", src)
    assert m, name
    brace = src.index("{", m.start())
    masked = re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"',
                    lambda x: " " * len(x[0]), src[brace:], flags=re.S)
    depth = 0
    for i, c in enumerate(masked):
        depth += (c == "{") - (c == "}")
        if depth == 0:
            return src[m.start():brace+i+1]
    raise AssertionError(name)


header = r'''
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
typedef char require_x86[sizeof(uintptr_t)==4?1:-1];
typedef struct { unsigned int buttons; } SceCtrlData;
#define SCE_CTRL_CROSS 0x40u
#define ARENA_PHASE_RUNNING 3
#define ARENA_RESPAWN_ALIVE 0
#define ARENA_RESPAWN_DEATH_WAIT 1
#define ARENA_RESPAWN_RELOCATE 2
#define ARENA_RESPAWN_RECOVERING 3
#define FRONTEND_TRANSITION_DATA_OFFSET 0x10u
#define MAIN_CONTEXT_PTR_DATA_OFFSET 0x20u
#define CURRENT_LEVEL_OFFSET 0x816464u
#define ACTIVE_PLAYER_COUNT_OFFSET 0x1810000u
#define ARENA_WRENCH_IDLE_ANIM 1
#define ARENA_WRENCH_RUN_ANIM 2
struct _tai_hook_user { uintptr_t next,func,old; };
static uintptr_t rc3_base,rc3_data_base,hero;
static uintptr_t arena_sample_hero,hero_animation_set_ref,hero_state_transition_ref;
static struct _tai_hook_user animation_ref,transition_ref;
static int arena_target_level=44,arena_anim_preview=-1;
static unsigned int arena_animation_trace_calls,arena_anim_seen_count,arena_animation_rejects;
static uint16_t arena_anim_seen[48];
static int arena_wrench_selected,arena_wrench_idle_remap,arena_gun_fire_anim_logged;
static int arena_last_hero_transition_state,arena_hero_transition_log_count,arena_hero_frame_calls;
static int arena_look_hold_logged,arena_gun_throw_state_logged,arena_respawn_relocation_transition;
static int animation_calls,animation_arg,transition_calls,transition_state,transition_restart;
static unsigned int arena_respawn_previous_buttons,arena_respawn_recovery_frames;
static unsigned int arena_respawn_deadline_frame,arena_respawn_duration_frames,arena_respawn_count;
static int arena_match_phase,arena_respawn_phase,arena_game_update_calls;
static int arena_respawn_input_quarantine,arena_kill_z_captured,arena_kill_z_lowered;
static int arena_teleport_pending,arena_start_position_valid,arena_start_ground_frames;
static float arena_kill_z_original,arena_last_ground_z,arena_start_ground_candidate[4],arena_start_position[4];
static int owner_ok,modal,prepare_ok,prepared,refills;
static int arena_hero_frame_active,mounted_vehicle,mounted_turret;
static unsigned int hero_death_normalize_logs;
static unsigned int buttons;
static uint32_t float_word(float f){uint32_t u;memcpy(&u,&f,4);return u;}
static int arena_owner_chain_valid(void *a,void *b){(void)a;if(b)*(uintptr_t *)b=hero;return owner_ok;}
static int arena_vehicle_active(void){return mounted_vehicle;}
static int arena_turret_active(void){return mounted_turret;}
static int arena_plausible_pointer(uintptr_t p){return p>=0x80000000u && p<0xA0000000u;}
static int sceCtrlPeekBufferPositive(int p,SceCtrlData *d,int n){(void)p;(void)n;d->buttons=buttons;return 1;}
static void append_log(const char *s){assert(s);}
static int arena_native_gun_loaded(void){return 1;}
static int arena_native_gun_held(void){return 0;}
static void animation_original(int a,int b,float t){assert(b==0);(void)t;++animation_calls;animation_arg=a;}
static void transition_original(int s,int r){++transition_calls;transition_state=s;transition_restart=r;}
static void refill_arena_native_gun(const char *s){assert(s);++refills;}
static int arena_pause_blocks_input(void){return modal;}
static int arena_weapon_select_blocks_input(void){return 0;}
static void arena_respawn_select(unsigned int b){(void)b;}
static unsigned int arena_respawn_remaining_frames(void){return arena_game_update_calls<(int)arena_respawn_deadline_frame?arena_respawn_deadline_frame-arena_game_update_calls:0;}
static int arena_respawn_prepare(uintptr_t h){assert(h==hero);++prepared;return prepare_ok;}
static void __sync_synchronize(void){MemoryBarrier();}
static int scale_ticks(int ticks){return ticks;}
static void code_stub(uintptr_t p,void *f){unsigned char *b=(unsigned char *)p;b[0]=0xB8;memcpy(b+1,&f,4);b[5]=0xFF;b[6]=0xE0;}
'''

tests = r'''
static void reset(unsigned int state,int category,int hp){
    memset((void *)rc3_base,0,0x2000000);
    code_stub((rc3_base+0x689AECu)|1u,scale_ticks);
    hero=rc3_base+0x1700000;rc3_data_base=rc3_base+0x1800000;
    arena_match_phase=ARENA_PHASE_RUNNING;arena_respawn_phase=ARENA_RESPAWN_ALIVE;
    arena_respawn_previous_buttons=0;arena_respawn_input_quarantine=0;
    arena_respawn_deadline_frame=arena_respawn_duration_frames=0;
    arena_respawn_recovery_frames=0;arena_game_update_calls=100;
    arena_teleport_pending=0;arena_start_position_valid=1;
    arena_kill_z_captured=1;arena_kill_z_original=0;arena_kill_z_lowered=0;
    owner_ok=prepare_ok=1;modal=prepared=refills=0;buttons=0;
    arena_hero_frame_active=1;mounted_vehicle=mounted_turret=0;
    arena_sample_hero=hero;animation_calls=transition_calls=0;
    arena_animation_trace_calls=arena_anim_seen_count=48;arena_hero_transition_log_count=160;
    arena_anim_preview=-1;arena_respawn_relocation_transition=0;
    animation_ref.old=(uintptr_t)animation_original;hero_animation_set_ref=(uintptr_t)&animation_ref;
    transition_ref.old=(uintptr_t)transition_original;hero_state_transition_ref=(uintptr_t)&transition_ref;
    *(int *)(rc3_base+CURRENT_LEVEL_OFFSET)=44;*(int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)=1;
    *(uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET)=rc3_base+0x1708000;
    *(uint8_t *)(rc3_base+0x17080C8)=1;
    *(uintptr_t *)(rc3_base+0xA0F470)=hero;
    *(unsigned int *)(rc3_base+0xA0F474)=state;
    *(int *)(rc3_base+0xA0F47C)=category;*(int *)(rc3_base+0xA0F700)=hp;
}
static void animation_resources(void){
    unsigned int i;uintptr_t d=rc3_base+0x1710000,g=rc3_base+0x1711000,r=rc3_base+0x1712000;
    *(uintptr_t *)(hero+0x24)=d;*(uint8_t *)(d+0xC)=0x45;
    for(i=0;i<0x45;i++)*(uintptr_t *)(d+0x48+i*4)=g;
    *(uint8_t *)(g+0x10)=1;*(uintptr_t *)(g+0x1C)=r;
    *(uint8_t *)(hero+0x42)=0xFF;*(uint8_t *)(hero+0x43)=1;
}
int main(void){
    unsigned int i;
    rc3_base=(uintptr_t)VirtualAlloc((void *)0x81000000u,0x2000000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);
    assert(rc3_base==0x81000000u);
    /* Existing fall121 keeps positive-HP admission and its counter cap. */
    reset(121,20,10);*(int *)(rc3_base+0xA0D068)=300;
    update_arena_respawn(hero);assert(arena_respawn_phase==ARENA_RESPAWN_DEATH_WAIT);
    assert(*(int *)(rc3_base+0xA0F700)==0 && *(int *)(rc3_base+0xA0D068)==118);
    /* Native damage57 is admitted only with category20 and actual HP0. */
    reset(57,20,0);*(int *)(rc3_base+0xA0D068)=300;
    update_arena_respawn(hero);assert(arena_respawn_phase==ARENA_RESPAWN_DEATH_WAIT);
    assert(arena_respawn_deadline_frame==190 && *(int *)(rc3_base+0xA0D068)==300);
    buttons=SCE_CTRL_CROSS;update_arena_respawn(hero);assert(!prepared && !arena_teleport_pending);
    buttons=0;arena_game_update_calls=191;update_arena_respawn(hero);
    modal=1;buttons=SCE_CTRL_CROSS;update_arena_respawn(hero);assert(!prepared);
    modal=0;buttons=0;update_arena_respawn(hero);buttons=SCE_CTRL_CROSS;
    update_arena_respawn(hero);assert(prepared==1 && arena_teleport_pending && arena_respawn_phase==ARENA_RESPAWN_RELOCATE && arena_respawn_input_quarantine);
    for(i=0;i<7;i++){
        reset(57,20,0);
        switch(i){
        case 0:*(int *)(rc3_base+0xA0F700)=1;break;
        case 1:*(int *)(rc3_base+0xA0F47C)=7;break;
        case 2:*(int *)(rc3_base+0xA0F474)=2;break;
        case 3:*(int *)(rc3_base+0xA0F474)=22;*(int *)(rc3_base+0xA0F47C)=7;break;
        case 4:owner_ok=0;break;
        case 5:arena_match_phase=0;break;
        case 6:*(int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)=1;break;
        }
        update_arena_respawn(hero);assert(arena_respawn_phase==ARENA_RESPAWN_ALIVE && !prepared);
    }
    reset(57,20,0);update_arena_respawn(hero);
    *(int *)(rc3_base+0xA0F474)=0;*(int *)(rc3_base+0xA0F47C)=0;*(int *)(rc3_base+0xA0F700)=10;
    update_arena_respawn(hero);assert(arena_respawn_phase==ARENA_RESPAWN_ALIVE);
    reset(57,20,0);arena_respawn_phase=ARENA_RESPAWN_RECOVERING;
    update_arena_respawn(hero);assert(arena_respawn_phase==ARENA_RESPAWN_DEATH_WAIT && !refills);
    reset(0,0,10);arena_respawn_phase=ARENA_RESPAWN_RECOVERING;
    *(int16_t *)(rc3_base+0xA0D21E)=1;update_arena_respawn(hero);assert(!refills && arena_respawn_phase==ARENA_RESPAWN_RECOVERING);
    *(int16_t *)(rc3_base+0xA0D21E)=0;update_arena_respawn(hero);assert(refills==1 && arena_respawn_phase==ARENA_RESPAWN_ALIVE);
    /* The permission helper remains true after legitimate refill; entry does not. */
    reset(57,20,10);assert(arena_respawn_native_death_state(57,20) && !arena_respawn_death_active(57));
    assert(!arena_respawn_native_death_state(22,7) && !arena_respawn_native_death_state(0,20));
    reset(57,20,0);animation_resources();hero_animation_set_hook(0x40,0,12.0f);
    assert(animation_calls==1 && animation_arg==0x34);
    /* Common actual-resource guard still fails closed on missing MP animation. */
    for(i=0;i<4;i++){
        reset(57,20,0);animation_resources();
        switch(i){
        case 0:*(uint8_t *)(rc3_base+0x171000C)=0x34;break;
        case 1:*(uintptr_t *)(rc3_base+0x1710000+0x48+0x34*4)=0;break;
        case 2:*(uint8_t *)(rc3_base+0x1711010)=0;break;
        case 3:*(uintptr_t *)(rc3_base+0x171101C)=0;break;
        }
        hero_animation_set_hook(0x40,0,12.0f);assert(!animation_calls);
    }
    for(i=0;i<4;i++){
        reset(57,20,0);animation_resources();
        switch(i){
        case 0:*(int *)(rc3_base+0xA0F700)=1;break;
        case 1:*(int *)(rc3_base+0xA0F47C)=7;break;
        case 2:owner_ok=0;break;
        case 3:arena_sample_hero=0;break;
        }
        hero_animation_set_hook(0x40,0,12.0f);assert(animation_calls==1 && animation_arg==0x40);
    }
    for(i=0;i<2;i++){
        reset(i?121:57,20,10);arena_respawn_phase=ARENA_RESPAWN_RELOCATE;
        arena_respawn_relocation_transition=1;hero_state_transition_hook(0,2);
        assert(transition_calls==1 && transition_state==0 && transition_restart==3 && !arena_respawn_relocation_transition);
    }
    for(i=0;i<5;i++){
        reset(57,20,10);arena_respawn_phase=ARENA_RESPAWN_RELOCATE;arena_respawn_relocation_transition=1;
        switch(i){
        case 0:arena_respawn_relocation_transition=0;break;
        case 1:arena_respawn_phase=ARENA_RESPAWN_DEATH_WAIT;break;
        case 2:owner_ok=0;break;
        case 3:*(int *)(rc3_base+0xA0F700)=0;break;
        case 4:*(int *)(rc3_base+0xA0F474)=22;break;
        }
        hero_state_transition_hook(0,2);assert(transition_calls==1 && transition_restart==2);
    }

    /* Normalize only the actual unsupported campaign126 request, before its
       constructor. Its caller may still have a living-state category: the
       native57 constructor, not this hook, will publish category20. */
    reset(56,4,0);animation_resources();hero_state_transition_hook(126,1);
    assert(transition_calls==1 && transition_state==57 && transition_restart==1);
    assert(*(int *)(rc3_base+0xA0F47C)==4 && *(int *)(rc3_base+0xA0F700)==0);
    for(i=0;i<3;i++){
        reset(56,4,0);animation_resources();
        *(uint8_t *)(rc3_base+0x171000C)=(uint8_t)(i==0?0x35:i==1?69:88);
        hero_state_transition_hook(126,1);assert(transition_state==57);
    }
    for(i=0;i<18;i++){
        reset(56,4,0);animation_resources();
        switch(i){
        case 0:*(int *)(rc3_base+0xA0F700)=1;break;
        case 1:*(int *)(rc3_base+0xA0F700)=-1;break;
        case 2:*(uint8_t *)(rc3_base+0x171000C)=89;break;
        case 3:*(uint8_t *)(rc3_base+0x171000C)=0x34;break;
        case 4:*(uintptr_t *)(hero+0x24)=0;break;
        case 5:*(uintptr_t *)(rc3_base+0x1710000+0x48+0x34*4)=0;break;
        case 6:*(uint8_t *)(rc3_base+0x1711010)=0;break;
        case 7:*(uintptr_t *)(rc3_base+0x171101C)=0;break;
        case 8:owner_ok=0;break;
        case 9:arena_hero_frame_active=0;break;
        case 10:arena_sample_hero=hero+0x100;break;
        case 11:*(uintptr_t *)(rc3_base+0xA0F470)=hero+0x100;break;
        case 12:*(uint8_t *)(rc3_base+0x17080C8)=0;break;
        case 13:*(int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)=1;break;
        case 14:*(int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)=2;break;
        case 15:mounted_vehicle=1;break;
        case 16:mounted_turret=1;break;
        case 17:arena_match_phase=0;break;
        }
        hero_state_transition_hook(126,1);assert(transition_calls==1 && transition_state==126);
    }
    reset(56,4,0);animation_resources();hero_state_transition_hook(126,2);assert(transition_state==126);
    reset(57,20,0);animation_resources();hero_state_transition_hook(57,1);assert(transition_state==57);
    reset(121,20,0);animation_resources();hero_state_transition_hook(121,1);assert(transition_state==121);

    assert(VirtualFree((void *)rc3_base,0,MEM_RELEASE));
    puts("PASS: actual native57/121 admission/countdown/recovery, authentic animation/resource guard and scoped relocation permission; no game input.");
    return 0;
}
'''

OUT.mkdir(parents=True, exist_ok=True)
(OUT / "death-respawn.c").write_text(header + "\n".join(function(n) for n in (
    "arena_respawn_native_death_state", "arena_respawn_death_active", "update_arena_respawn",
    "arena_surface_policy_owner", "arena_death126_normalize_ready",
    "hero_animation_set_hook", "hero_state_transition_hook")) + tests)
vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
vs = subprocess.check_output([str(vswhere), "-latest", "-products", "*", "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"], text=True).strip()
vcvars = Path(vs) / "VC/Auxiliary/Build/vcvarsall.bat"
cmd = f'call "{vcvars}" x86 >nul && cl /nologo /W3 /WX /std:c11 death-respawn.c /Fe:death-respawn.exe /Fo:death-respawn.obj /link /LARGEADDRESSAWARE && .\\death-respawn.exe'
subprocess.run(f'"{os.environ["ComSpec"]}" /d /s /c "{cmd}"', cwd=OUT, check=True)
