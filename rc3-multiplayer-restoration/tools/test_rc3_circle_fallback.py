"""Extracted Circle arbitration tests. No emulator input or native physics simulation."""
from pathlib import Path
import os
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build" / "tests" / "circle_fallback"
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

poll = function("poll_arena_weapon_diagnostic")
owner = function("general_game_update_hook")
assert "arena_weapon_restore_firearm()" not in poll
assert poll.index("arena_weapons_service()") < poll.index("arena_circle_fallback_capture(")
assert "ArenaCircleFallback circle={0};" in owner
assert owner.index("poll_arena_weapon_diagnostic(hero,&circle)") < owner.index("arena_traversal_before(")
assert owner.index("HERO_FRAME_OWNER_OFFSET) | 1u))();") < owner.index("arena_circle_fallback_after_hero(&circle)")
assert owner.index("arena_circle_fallback_after_hero(&circle)") < owner.index("arena_traversal_after()")
assert owner.index("arena_circle_fallback_after_hero(&circle)") < owner.index("arena_hero_frame_active = 0")
assert owner.index("arena_circle_fallback_after_hero(&circle)") < owner.index("++arena_hero_frame_calls")
assert "sceCtrl" not in function("arena_circle_fallback_after_hero")
assert "0x00123BB7" not in function("arena_circle_fallback_after_hero")

header = r'''
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
typedef char require_x86[sizeof(uintptr_t)==4?1:-1];
#define SCE_CTRL_SELECT 1u
#define SCE_CTRL_CIRCLE 0x2000u
#define SCE_CTRL_SQUARE 0x8000u
#define MOBY_ARRAY_BEGIN_OFFSET 0xB8F2A0u
#define ARENA_RESPAWN_ALIVE 0
static uintptr_t rc3_base,rc3_data_base,arena_sample_hero,live_hero;
static int scene,chain,ui,vehicle,turret,manual,available,fresh_target,restore_calls;
static int arena_free_camera_enabled,arena_respawn_phase,arena_respawn_input_quarantine;
static int arena_hero_frame_calls,arena_hero_frame_active;
static unsigned int arena_weapon_stage,arena_weapon_request;
static int arena_weapon_scene(void){return scene;}
static int arena_local_ui_blocks_input(void){return ui;}
static int arena_vehicle_active(void){return vehicle;}
static int arena_turret_active(void){return turret;}
static int arena_owner_chain_valid(void *unused,uintptr_t *out){(void)unused;*out=live_hero;return chain;}
static int arena_weapon_supported_selection(void){
 unsigned int a=*(unsigned int *)(rc3_base+0xA0F4C4),b=*(unsigned int *)(rc3_base+0xA0E0D8);
 return arena_weapon_request || a==47 || a==111 || b==47 || b==111;
}
static int arena_traversal_equipment_pending(void){return manual;}
static int arena_weapon_available(unsigned int gadget){(void)gadget;return available;}
static int arena_siege_pointer(uintptr_t p,unsigned int n){return p>=rc3_base && p+n<=rc3_base+0x2000000;}
/* The native scanner/selector are not simulated. This substitute represents
 * their current-frame decision; the real traversal helper has its own tests. */
static int arena_traversal_blocks_gun_fallback(void){
 return fresh_target || *(unsigned int *)(rc3_base+0xA0E0D8)==11 ||
        *(unsigned int *)(rc3_base+0xA0F4C4)==11;
}
static void arena_weapon_restore_firearm(void){++restore_calls;arena_weapon_request=47;}
'''
tests = r'''
static void reset(void){
 memset((void *)rc3_base,0,0x2000000);rc3_data_base=rc3_base+0x1900000;
 live_hero=arena_sample_hero=rc3_base+0x1700000;
 scene=chain=available=1;ui=vehicle=turret=manual=fresh_target=restore_calls=0;
 arena_free_camera_enabled=arena_respawn_phase=arena_respawn_input_quarantine=0;
 arena_weapon_stage=arena_weapon_request=0;arena_hero_frame_calls=17;arena_hero_frame_active=0;
 *(int *)(rc3_base+0xA0F700)=10;*(uintptr_t *)(rc3_base+0xA0F470)=live_hero;
 *(uintptr_t *)(rc3_base+0x9D4BD0)=rc3_base+0x9D6710;
 *(uintptr_t *)(rc3_base+0x9D6780)=rc3_base+0x9DE900;
 *(uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET)=rc3_base+0x1600000;
 *(uintptr_t *)(rc3_base+0x815590)=rc3_base+0x1800000;
 *(unsigned int *)(rc3_base+0xA0E0D8)=9;*(unsigned int *)(rc3_base+0xA0F4C4)=9;
}
static ArenaCircleFallback capture(void){
 ArenaCircleFallback x={0};arena_circle_fallback_capture(&x,live_hero,SCE_CTRL_CIRCLE,SCE_CTRL_CIRCLE);
 assert(x.pending && restore_calls==0 && arena_weapon_request==0);return x;
}
int main(void){
 unsigned int i;ArenaCircleFallback x;
 rc3_base=(uintptr_t)VirtualAlloc((void *)0x81000000u,0x2000000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
 assert(rc3_base==0x81000000u);
 /* The first Circle sees no previous target; this very Hero frame acquires.
    Capture must leave the transaction free, so the native selector can run. */
 reset();x=capture();fresh_target=1;arena_hero_frame_active=1;
 arena_circle_fallback_after_hero(&x);assert(!x.pending && !restore_calls);
 /* No target: request is issued after the frame, consumed once next frame. */
 reset();x=capture();arena_hero_frame_active=1;arena_circle_fallback_after_hero(&x);
 assert(!x.pending && restore_calls==1 && arena_weapon_request==47);
 arena_circle_fallback_after_hero(&x);assert(restore_calls==1);
 /* A stale previous target cannot block when this frame's scan clears it. */
 reset();fresh_target=1;x=capture();fresh_target=0;arena_hero_frame_active=1;
 arena_circle_fallback_after_hero(&x);assert(restore_calls==1);
 for(i=0;i<24;i++){
   reset();x=capture();arena_hero_frame_active=1;
   switch(i){
   case 0:arena_hero_frame_active=0;break;
   case 1:x.code+=4;break;case 2:x.data+=4;break;case 3:x.span+=0x100;break;
   case 4:++arena_hero_frame_calls;break;case 5:live_hero+=0x100;break;
   case 6:ui=1;break;case 7:vehicle=1;break;case 8:turret=1;break;
   case 9:*(int *)(rc3_base+0xA0F700)=0;break;
   case 10:*(int *)(rc3_base+0xA0F47C)=20;break;
   case 11:*(int *)(rc3_base+0xA0F474)=121;break;
   case 12:arena_respawn_phase=1;break;case 13:arena_respawn_input_quarantine=1;break;
   case 14:arena_free_camera_enabled=1;break;case 15:scene=0;break;
   case 16:chain=0;break;case 17:manual=1;break;case 18:arena_weapon_stage=1;break;
   case 19:arena_weapon_request=111;break;
   case 20:*(unsigned int *)(rc3_base+0xA0F4C4)=11;break;
   case 21:*(unsigned int *)(rc3_base+0xA0E0D8)=11;break;
   case 22:*(unsigned int *)(rc3_base+0x18000A0)=0x80;break;
   case 23:*(unsigned int *)(rc3_base+0x18000A4)=0x80;break;
   }
   arena_circle_fallback_after_hero(&x);assert(!restore_calls && !x.pending);
 }
 /* Raw held Square, refill chord, stale Circle and no firearm never enqueue. */
 for(i=0;i<9;i++){
   uint32_t buttons=SCE_CTRL_CIRCLE,pressed=SCE_CTRL_CIRCLE;
   reset();memset(&x,0,sizeof(x));
   switch(i){
   case 0:buttons|=SCE_CTRL_SQUARE;break;case 1:buttons|=SCE_CTRL_SELECT;break;
   case 2:pressed=0;break;case 3:available=0;break;case 4:manual=1;break;
   case 5:ui=1;break;case 6:*(unsigned int *)(rc3_base+0xA0E0D8)=111;break;
   case 7:*(unsigned int *)(rc3_base+0xA0F4C4)=47;break;case 8:arena_weapon_stage=1;break;
   }
   arena_circle_fallback_capture(&x,live_hero,buttons,pressed);assert(!x.pending && !restore_calls);
 }
 assert(VirtualFree((void *)rc3_base,0,MEM_RELEASE));
 puts("PASS: actual Circle capture/post-Hero arbitration, fresh acquisition priority, same next-frame firearm request and cancellation/once-only scope.");
 return 0;
}
'''
struct = re.search(r"typedef struct ArenaCircleFallback \{.*?\} ArenaCircleFallback;", src, re.S)[0]
code = header + struct + "\n" + "\n".join(function(n) for n in (
    "arena_circle_fallback_owner", "arena_circle_fallback_capture", "arena_circle_fallback_after_hero")) + tests
OUT.mkdir(parents=True, exist_ok=True)
(OUT / "circle.c").write_text(code, encoding="utf-8")
vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
vs = subprocess.check_output([str(vswhere), "-latest", "-products", "*", "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"], text=True).strip()
vcvars = Path(vs) / "VC/Auxiliary/Build/vcvarsall.bat"
cmd = f'call "{vcvars}" x86 >nul && cl /nologo /W3 /WX /std:c11 circle.c /Fe:circle.exe /Fo:circle.obj /link /LARGEADDRESSAWARE && .\\circle.exe'
subprocess.run(f'"{os.environ["ComSpec"]}" /d /s /c "{cmd}"', cwd=OUT, check=True)
