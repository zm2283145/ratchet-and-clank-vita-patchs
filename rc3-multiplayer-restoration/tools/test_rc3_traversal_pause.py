"""Actual traversal before/after tests; native magnetic physics remains runtime-only."""
from pathlib import Path
import os,re,subprocess
ROOT=Path(__file__).resolve().parents[1]
OUT = ROOT / "build" / "tests" / "traversal_pause"
src=(ROOT/"plugin/rc3_arena_traversal.inc").read_text(encoding="utf-8")
def function(name):
    start=re.search(r"(?m)^static [^\n]*\b"+name+r"\([^;]*?\)\s*\{",src)
    assert start
    brace=src.index("{",start.start());depth=0
    masked=re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"',lambda m:" "*len(m[0]),src[brace:],flags=re.S)
    for i,c in enumerate(masked):
        depth+=(c=="{")-(c=="}")
        if not depth:return src[start.start():brace+i+1]
    raise AssertionError(name)
header=r'''
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
typedef char require_x86[sizeof(uintptr_t)==4?1:-1];
#define ARENA_PHASE_RUNNING 3
#define ARENA_RESPAWN_ALIVE 0
#define CURRENT_LEVEL_OFFSET 0x816464u
#define ACTIVE_PLAYER_COUNT_OFFSET 0x1810000u
#define FRONTEND_TRANSITION_DATA_OFFSET 0x10u
#define MOBY_ARRAY_BEGIN_OFFSET 0xB8F2A0u
#define MOBY_ARRAY_END_OFFSET 0xB8F2A4u
static uintptr_t rc3_base,rc3_data_base,arena_swing_targets[32],arena_swing_span,arena_swing_hero;
static uintptr_t arena_traversal_last_target;
static unsigned int arena_swing_count,arena_swing_guard_last,arena_traversal_reported_assets;
static unsigned int arena_traversal_target_logs,arena_swing_probe_count;
static int arena_swing_probe_pending,arena_traversal_override;
static char arena_swing_probe_gate[8],arena_swing_probe_orb[8];
static uint8_t arena_traversal_saved_hypershot,arena_traversal_saved_boots;
static int arena_match_phase,arena_target_level,arena_respawn_phase,arena_gstream_patch[1];
static int owner_ok,camera_ok,modal,boots_asset,swing_asset,acquire_calls,probe_calls,releases;
static void append_log(const char *s){assert(s);}
static unsigned int arena_swing_equipment_pending;
static void arena_traversal_equipment_cancel(void){arena_swing_equipment_pending=0;}
static int arena_traversal_equipment_available(void){return 1;}
static int arena_local_ui_blocks_input(void){return modal;}
static int arena_traversal_camera_valid(uintptr_t r,uintptr_t h){(void)r;(void)h;return camera_ok;}
static int arena_owner_chain_valid(void *out,uintptr_t *h){(void)out;*h=arena_swing_hero;return owner_ok;}
static int arena_siege_pointer(uintptr_t p,unsigned int bytes){return p>=rc3_base && p<=rc3_base+0x2000000-bytes;}
static int arena_traversal_asset(unsigned int g,unsigned int c){
    assert((g==13 && c==0xAD)||(g==11 && c==0xD0));return g==13?boots_asset:swing_asset;
}
static void arena_traversal_guard_report(unsigned int r,unsigned int i,uintptr_t p){(void)r;(void)i;(void)p;}
static void arena_traversal_mp_acquire(void){++acquire_calls;}
static void arena_traversal_probe_before(void){++probe_calls;}
static void arena_traversal_action_probe(void){assert(0);}
static void arena_traversal_release(void){++releases;}
'''
tests=r'''
static void reset(void){
    unsigned int i;memset((void *)rc3_base,0,0x2000000);
    memset(arena_swing_targets,0,sizeof(arena_swing_targets));
    arena_swing_span=rc3_base+0x1700000;arena_swing_hero=rc3_base+0x1701000;
    arena_swing_count=14;arena_match_phase=ARENA_PHASE_RUNNING;arena_target_level=44;
    arena_respawn_phase=ARENA_RESPAWN_ALIVE;arena_gstream_patch[0]=0;
    owner_ok=camera_ok=boots_asset=swing_asset=1;modal=acquire_calls=probe_calls=releases=0;
    arena_traversal_override=arena_swing_probe_pending=0;
    *(int *)(rc3_base+CURRENT_LEVEL_OFFSET)=44;*(int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)=1;
    *(int *)(rc3_base+0xA0F700)=10;*(uintptr_t *)(rc3_base+0xA0F470)=arena_swing_hero;
    *(uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)=arena_swing_span;
    *(uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET)=arena_swing_span+0x1000;
    for(i=0;i<14;i++){
        uintptr_t m=arena_swing_span+i*0x100;arena_swing_targets[i]=m;
        *(uintptr_t *)(rc3_base+0xB5FFC8+i*4)=m;
        *(uint16_t *)(m+0xAA)=0x19C4;*(uintptr_t *)(m+0x68)=rc3_base+0x1800000+i*0x100;
    }
}
static void before(void){arena_traversal_before(rc3_base+0x9D6710);}
int main(void){
    unsigned int i;rc3_base=(uintptr_t)VirtualAlloc((void *)0x81000000u,0x2000000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    assert(rc3_base==0x81000000u);rc3_data_base=rc3_base+0x1900000;
    reset();modal=1;before();assert(arena_traversal_override==2 && *(uint8_t *)(rc3_base+0xA0FDB9)==1);
    assert(!*(uint8_t *)(rc3_base+0xA0FDB7) && !acquire_calls && !probe_calls);
    arena_traversal_after();assert(!arena_traversal_override && !*(uint8_t *)(rc3_base+0xA0FDB9));
    reset();modal=1;*(uint8_t *)(rc3_base+0xA0FDB9)=7;before();arena_traversal_after();
    assert(*(uint8_t *)(rc3_base+0xA0FDB9)==7); /* exact preexisting byte restoration */
    reset();before();assert(arena_traversal_override==3 && acquire_calls==1 && probe_calls==1);
    arena_traversal_after();assert(!*(uint8_t *)(rc3_base+0xA0FDB9) && !*(uint8_t *)(rc3_base+0xA0FDB7));
    reset();modal=1;boots_asset=0;before();assert(!arena_traversal_override && !acquire_calls);
    for(i=0;i<9;i++){
        reset();modal=1;
        switch(i){
        case 0:owner_ok=0;break;case 1:camera_ok=0;break;
        case 2:arena_match_phase=4;break;case 3:arena_respawn_phase=1;break;
        case 4:*(int *)(rc3_base+0xA0F700)=0;break;
        case 5:*(int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)=1;break;
        case 6:*(uintptr_t *)(rc3_base+0xB5FFC8)=0;break;
        case 7:arena_gstream_patch[0]=-1;break;
        case 8:*(int *)(rc3_base+CURRENT_LEVEL_OFFSET)=1;break;
        }
        before();assert(!arena_traversal_override && !*(uint8_t *)(rc3_base+0xA0FDB9) && !acquire_calls);
    }
    assert(VirtualFree((void *)rc3_base,0,MEM_RELEASE));
    puts("PASS: actual traversal modal boots lease/restoration, action exclusion and invalid lifecycle/resource rejection.");return 0;
}
'''
OUT.mkdir(parents=True,exist_ok=True)
(OUT/"magnetic-pause.c").write_text(header+function("arena_traversal_after")+function("arena_traversal_before")+tests,encoding="utf-8")
vswhere=Path(os.environ["ProgramFiles(x86)"])/"Microsoft Visual Studio/Installer/vswhere.exe"
vs=subprocess.check_output([str(vswhere),"-latest","-products","*","-requires","Microsoft.VisualStudio.Component.VC.Tools.x86.x64","-property","installationPath"],text=True).strip()
vcvars=Path(vs)/"VC/Auxiliary/Build/vcvarsall.bat"
cmd=f'call "{vcvars}" x86 >nul && cl /nologo /W3 /WX /std:c11 magnetic-pause.c /Fe:magnetic-pause.exe /Fo:magnetic-pause.obj /link /LARGEADDRESSAWARE && .\\magnetic-pause.exe'
subprocess.run(f'"{os.environ["ComSpec"]}" /d /s /c "{cmd}"',cwd=OUT,check=True)
