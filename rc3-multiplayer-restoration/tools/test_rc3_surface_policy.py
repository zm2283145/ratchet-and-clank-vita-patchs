"""Actual-source surface wrapper/owner tests; native physics is not simulated."""
from pathlib import Path
import os, re, subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build" / "tests" / "surface_policy"
src = (ROOT / "plugin/rc3_native_menu.c").read_text(encoding="utf-8")

def function(name):
    m = re.search(r"(?m)^static [^\n]*\b" + name + r"\([^;]*?\)\s*\{", src)
    assert m, name
    brace = src.index("{", m.start())
    masked = re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"', lambda x: " " * len(x[0]), src[brace:], flags=re.S)
    depth = 0
    for i, c in enumerate(masked):
        depth += (c == "{") - (c == "}")
        if depth == 0:
            return src[m.start():brace+i+1]
    raise AssertionError(name)

# Exact hook prefix contains no PC-relative load/branch. Installation must
# still be admitted by the emulator's separate relocation adapter.
from native_reference import check_bytes
check_bytes({0x81111ED6: bytes.fromhex("2de9f0414ef220344ef22f36")})

header = r'''
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
typedef char require_x86[sizeof(uintptr_t)==4?1:-1];
#define ARENA_PHASE_RUNNING 3
#define CURRENT_LEVEL_OFFSET 0x816464u
#define ACTIVE_PLAYER_COUNT_OFFSET 0x1810000u
#define FRONTEND_TRANSITION_DATA_OFFSET 0x10u
#define MAIN_CONTEXT_PTR_DATA_OFFSET 0x20u
struct _tai_hook_user {uintptr_t next,func,old;};
static uintptr_t rc3_base,rc3_data_base,arena_sample_hero,hero_surface_policy_ref,live_hero;
static struct _tai_hook_user surface_ref,second_ref;
static int arena_hero_frame_active,arena_match_phase,arena_target_level;
static unsigned int hero_surface_policy_logs;
static int owner_ok,vehicle,turret,calls,seen_material,seen_boots,ui_modal;
static int arena_vehicle_active(void){return vehicle;}
static int arena_turret_active(void){return turret;}
static int arena_plausible_pointer(uintptr_t p){return p>=0x80000000u && p<0xA0000000u;}
static int arena_owner_chain_valid(void *a,uintptr_t *out){(void)a;if(out)*out=live_hero;return owner_ok;}
static void append_log(const char *s){assert(s);}
static void original_surface(void){
    ++calls;seen_material=*(int16_t *)(rc3_base+0xA0E320);
    seen_boots=*(uint8_t *)(rc3_base+0xA0FDB9);
    /* Source-proven policy outcomes only, not a clone of native physics. */
    *(uint8_t *)(rc3_base+0xA0E327)=(uint8_t)(seen_material==1);
}
'''
tests = r'''
static void reset(int material){
    memset((void *)rc3_base,0,0x2000000);rc3_data_base=rc3_base+0x1900000;
    live_hero=arena_sample_hero=rc3_base+0x1700000;
    arena_hero_frame_active=owner_ok=1;arena_match_phase=ARENA_PHASE_RUNNING;arena_target_level=44;
    vehicle=turret=calls=ui_modal=0;seen_material=99;
    surface_ref.next=0;surface_ref.old=(uintptr_t)original_surface;
    second_ref.func=(uintptr_t)original_surface;hero_surface_policy_ref=(uintptr_t)&surface_ref;
    *(int *)(rc3_base+CURRENT_LEVEL_OFFSET)=44;*(int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)=1;
    *(uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET)=rc3_base+0x1800000;
    *(uint8_t *)(rc3_base+0x18000C8)=1;*(uintptr_t *)(rc3_base+0xA0F470)=live_hero;
    *(int16_t *)(rc3_base+0xA0E320)=(int16_t)material;*(int *)(rc3_base+0xA0F700)=10;
    *(uint8_t *)(rc3_base+0xA0FDB9)=7;
}
int main(void){
    unsigned int i;int material;
    rc3_base=(uintptr_t)VirtualAlloc((void *)0x81000000u,0x2000000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    assert(rc3_base==0x81000000u);
    for(material=-1;material<=31;material++){
        reset(material);hero_surface_policy_hook();
        assert(calls==1 && seen_material==(material==1?-1:material));
        assert(*(int16_t *)(rc3_base+0xA0E320)==material && seen_boots==7);
        assert(*(uint8_t *)(rc3_base+0xA0FDB9)==7 && *(int *)(rc3_base+0xA0F700)==10);
        assert(!*(uint8_t *)(rc3_base+0xA0E327));
    }
    for(i=0;i<15;i++){
        reset(1);
        switch(i){
        case 0:arena_hero_frame_active=0;break;
        case 1:arena_match_phase=0;break;
        case 2:arena_target_level=1;break;
        case 3:*(int *)(rc3_base+CURRENT_LEVEL_OFFSET)=1;break;
        case 4:*(int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)=2;break;
        case 5:*(int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)=1;break;
        case 6:*(uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET)=0;break;
        case 7:*(uint8_t *)(rc3_base+0x18000C8)=0;break;
        case 8:owner_ok=0;break;
        case 9:arena_sample_hero=live_hero+0x100;break;
        case 10:*(uintptr_t *)(rc3_base+0xA0F470)=live_hero+0x100;break;
        case 11:vehicle=1;break;
        case 12:turret=1;break;
        case 13:live_hero=arena_sample_hero=0;break;
        case 14:ui_modal=1;arena_hero_frame_active=0;break;
        }
        hero_surface_policy_hook();assert(calls==1 && seen_material==1);
        assert(*(int16_t *)(rc3_base+0xA0E320)==1 && *(int *)(rc3_base+0xA0F700)==10);
    }
    /* Live-world pause does not remove validated passive policy; a frontend
       modal without an active native Hero was rejected above. */
    reset(1);ui_modal=1;hero_surface_policy_hook();assert(seen_material==-1);
    reset(1);surface_ref.next=(uintptr_t)&second_ref;hero_surface_policy_hook();
    assert(calls==1 && seen_material==-1 && *(int16_t *)(rc3_base+0xA0E320)==1);
    assert(VirtualFree((void *)rc3_base,0,MEM_RELEASE));
    puts("PASS: actual surface wrapper owner gating, exact material1 lease/restore, other materials/boots and chained native hook preservation.");
    return 0;
}
'''
OUT.mkdir(parents=True, exist_ok=True)
(OUT / "surface.c").write_text(header + function("arena_surface_policy_owner") + function("hero_surface_policy_hook") + tests, encoding="utf-8")
vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
vs = subprocess.check_output([str(vswhere), "-latest", "-products", "*", "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"], text=True).strip()
vcvars = Path(vs) / "VC/Auxiliary/Build/vcvarsall.bat"
cmd = f'call "{vcvars}" x86 >nul && cl /nologo /W3 /WX /std:c11 surface.c /Fe:surface.exe /Fo:surface.obj /link /LARGEADDRESSAWARE && .\\surface.exe'
subprocess.run(f'"{os.environ["ComSpec"]}" /d /s /c "{cmd}"', cwd=OUT, check=True)
