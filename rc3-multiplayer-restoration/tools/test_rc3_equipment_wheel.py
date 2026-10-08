"""Actual-source equipment page/queue/preflight tests with native selector stubs.

No ARM constructor, rendering, hardware input or attachment acceptance is claimed.
"""
from pathlib import Path
import os, re, subprocess
ROOT=Path(__file__).resolve().parents[1]
OUT = ROOT / "build" / "tests" / "equipment_wheel"
tr=(ROOT/"plugin/rc3_arena_traversal.inc").read_text()
wheel=(ROOT/"plugin/rc3_arena_weapon_select.inc").read_text()
def function(src,name):
    m=re.search(r"(?m)^static [^\n]*\b"+name+r"\([^;]*?\)\s*\{",src);assert m,name
    b=src.index("{",m.start());depth=0
    masked=re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"',lambda m:" "*len(m[0]),src[b:],flags=re.S)
    for i,c in enumerate(masked):
        depth+=(c=="{")-(c=="}")
        if not depth:return src[m.start():b+i+1].replace("__attribute__((unused)) ","")
    raise AssertionError(name)
from native_reference import check_instructions
check_instructions({
    0x81154696:("movw","r0, #0xf4a8"),0x8115469E:("str.w","sl, [r0]"),
    0x811139C6:("str.w","lr, [r6, r0]"),0x811139D6:("movw","r0, #0xce88"),
    0x811139DE:("str.w","lr, [r6, r0]"),0x81113844:("beq","#0x811138ca"),
    0x81113320:("beq","#0x81113338"),
})
header=r"""
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#define __builtin_isfinite isfinite
#define ARENA_PHASE_RUNNING 2
#define ARENA_RESPAWN_ALIVE 0
#define SCE_CTRL_TRIANGLE 0x1000
#define SCE_CTRL_RTRIGGER 0x200
#define MOBY_ARRAY_BEGIN_OFFSET 0xB8F2A0
#define MOBY_ARRAY_END_OFFSET 0xB8F2A4
#define FRONTEND_TRANSITION_DATA_OFFSET 0x100
#define ARENA_WEAPON_NAME 0xD0218
#define ARENA_WEAPON_AMMO 0xD0219
#define WORD(o) (*(unsigned int *)(rc3_base+(o)))
#define BYTE(o) (*(uint8_t *)(rc3_base+(o)))
#define HALF(o) (*(uint16_t *)(rc3_base+(o)))
typedef char require_x86[sizeof(uintptr_t)==4?1:-1];
static uintptr_t rc3_base,rc3_data_base,hero,held,pad;
static uintptr_t arena_swing_targets[32],arena_swing_span,arena_swing_hero;
static uintptr_t arena_swing_equipment_hero,arena_swing_equipment_span;
static unsigned int arena_swing_equipment_pending,arena_swing_count;
static int arena_gstream_patch[1],arena_respawn_phase,arena_match_phase,arena_target_level;
static int arena_hero_frame_active,arena_traversal_override,arena_weapon_request,arena_weapon_stage;
static int scene,owner,mounted,turret,resources,modal,placement,resident47,resident111;
static int arena_wrench_class_ready=1,arena_wrench_selected;
static uintptr_t arena_wrench_visual;
static int arena_swing_placement_clone_validated=1;
static const unsigned char arena_hypershot_placement_original[]={1};
static unsigned int selector_calls,selector_result,report_reason,owned_mask=3,held_updates,placements;
static int arena_weapon_scene(void){return scene;}
static int arena_vehicle_active(void){return mounted;}
static int arena_turret_active(void){return turret;}
static int arena_owner_chain_valid(void *out,uintptr_t *h){(void)out;if(h)*h=hero;return owner;}
static int arena_siege_pointer(uintptr_t p,unsigned int n){return p>=rc3_base && p<=rc3_base+0x2000000-n;}
static int arena_traversal_hypershot_ready(void){return resources;}
static int arena_traversal_asset(unsigned int g,unsigned int c){assert(g==11 && c==0xD0);return resources;}
static int arena_local_ui_blocks_input(void){return modal;}
static int arena_weapon_definition(unsigned int g){return g==47 || g==111;}
static int arena_weapon_resident(unsigned int g){return g==47?resident47:g==111?resident111:0;}
static int arena_weapon_owned(unsigned int g){return g==47?(owned_mask&1):g==111?(owned_mask&2):0;}
static int arena_weapon_available(unsigned int g){return g==47 || g==111;}
static int arena_traversal_placement_valid(uintptr_t h,uintptr_t m){assert(h==hero);(void)m;return placement;}
static int arena_native_gun_held(void){return WORD(0xA0E0D8)==47 || WORD(0xA0E0D8)==111;}
static void arena_hypershot_placement_clone(uintptr_t h){assert(h==hero);++placements;}
static void held_update_mock(uintptr_t h){assert(h==held);++held_updates;}
static void set_arena_wrench_visible(uintptr_t m,int v){(void)m;(void)v;assert(0);}
static void arena_traversal_weapon_report(unsigned int r,uintptr_t h){(void)h;report_reason=r;}
static void append_log(const char *s){assert(s);}
static void native_selector(int slot){
    assert(!slot && arena_hero_frame_active && !modal && (arena_traversal_override&1));
    assert(WORD(0xA0F4A8)==(arena_swing_equipment_pending?11u:0u));++selector_calls;
    if(selector_result==1 || selector_result==3){WORD(0xA0F4C4)=11;WORD(0xA0CE88)=11;WORD(0xA0E0D4)=3;
        if(selector_result==3)WORD(0xA0F4A8)=9;}
    else if(selector_result==2)WORD(0xA0F4A8)=9; /* another native producer wins */
}
static unsigned int arena_weapon_select_page_ticks,arena_weapon_select_detail_gadget,arena_weapon_select_detail_ammo;
static unsigned int arena_weapon_select_detail_logs,name_visible,ammo_visible,text_ammo_calls;
static int arena_weapon_select_choice;
static char arena_weapon_select_ammo_text[16],name_text[40];
typedef const char *(*NativeUiLocalizeFn)(int);
typedef void (*NativeUiTripleFn)(int,int,int);
typedef void (*NativeUiSetColorFn)(int,uint32_t);
static const char *localize_mock(int id){return id==0xBA7?"Swingshot":id==1?"N60 Storm":id==2?"Flux Rifle":"";}
static void text_mock(int id,const char *s){if(id==ARENA_WEAPON_NAME)snprintf(name_text,sizeof(name_text),"%s",s);else ++text_ammo_calls;}
static void flag_mock(int id,int bit,int v){assert(bit==1);if(id==ARENA_WEAPON_NAME)name_visible=v;else ammo_visible=v;}
static void color_mock(int id,uint32_t c){assert(id==ARENA_WEAPON_AMMO);(void)c;}
"""
parts=[header]
for name in ("arena_traversal_equipment_pending","arena_traversal_equipment_cancel",
             "arena_traversal_equipment_available","arena_traversal_equipment_queue",
             "arena_traversal_equipment_request_valid","arena_traversal_gadget_valid",
             "arena_traversal_blocks_gun_fallback","arena_traversal_weapon_stage"):
    parts.append(function(tr,name))
for name in ("arena_weapon_select_page","arena_weapon_select_gadget","arena_weapon_select_available","arena_weapon_select_details"):
    parts.append(function(wheel,name))
code="\n".join(parts)
code=code.replace("((void(*)(int))(rc3_base+0x001132F7u))(0);","native_selector(0);")
code=code.replace("((void(*)(uintptr_t))(rc3_base+0x002628E9u))(held);","held_update_mock(held);")
for a,b in {
    '(SetTextFn)((rc3_base+0x0020BAC0u)|1u)':'text_mock',
    '(NativeUiLocalizeFn)((rc3_base+NATIVE_UI_LOCALIZE_OFFSET)|1u)':'localize_mock',
    '(NativeUiTripleFn)((rc3_base+NATIVE_UI_SET_VISIBLE_OFFSET)|1u)':'flag_mock',
    '(NativeUiSetColorFn)((rc3_base+NATIVE_UI_SET_COLOR_OFFSET)|1u)':'color_mock',
}.items():assert a in code;code=code.replace(a,b)
tests=r"""
static void reset(unsigned int built){
    unsigned int i;memset((void *)rc3_base,0,0x2000000);
    hero=rc3_base+0x1701000;held=rc3_base+0x1702000;pad=rc3_base+0x1800000;
    arena_swing_hero=hero;arena_swing_span=rc3_base+0x1700000;arena_swing_count=14;
    WORD(MOBY_ARRAY_BEGIN_OFFSET)=arena_swing_span;WORD(MOBY_ARRAY_END_OFFSET)=arena_swing_span+0x1000;
    for(i=0;i<32;i++){
        uintptr_t m=i<14?arena_swing_span+i*0x100:0;arena_swing_targets[i]=m;
        WORD(0xB5FFC8+i*4)=m;
        if(m){*(uint16_t *)(m+0xAA)=0x19C4;*(uint16_t *)(m+0x34)=0x5000;}
    }
    WORD(0xA0F700)=10;WORD(0xA0E0D8)=WORD(0xA0F4C4)=WORD(0xA0CE88)=built;
    WORD(0xA0E0B0)=held;WORD(0xA0E0D4)=2;WORD(0x815590)=pad;
    *(uintptr_t *)(held+0x24)=rc3_base+0x1703000;*(uint16_t *)(held+0xAA)=built==9?0x47:0x18BE;
    HALF(0x809500+11*0xF0+0x38)=0xEABE;HALF(0x809500+11*0xF0+0x44)=0xBA7;
    HALF(0x809500+47*0xF0+0x44)=1;HALF(0x809500+111*0xF0+0x44)=2;
    *(float *)(rc3_base+0x8155B4)=1.0f;
    arena_gstream_patch[0]=0;arena_respawn_phase=0;arena_match_phase=2;arena_target_level=44;
    arena_hero_frame_active=1;arena_traversal_override=1;arena_weapon_request=arena_weapon_stage=0;
    scene=owner=resources=placement=resident47=resident111=1;mounted=turret=modal=0;
    selector_calls=report_reason=held_updates=placements=0;selector_result=1;arena_wrench_selected=built==9;
    arena_swing_placement_clone_validated=1;arena_wrench_class_ready=1;
    arena_weapon_select_page_ticks=0;arena_weapon_select_choice=-1;owned_mask=3;
    arena_weapon_select_detail_gadget=arena_weapon_select_detail_ammo=arena_weapon_select_detail_logs=0;
    name_visible=ammo_visible=text_ammo_calls=0;name_text[0]=0;
    arena_traversal_equipment_cancel();
}
int main(void){
    unsigned int i,built;uint8_t inventory[256];uint32_t ammo[128];
    rc3_base=(uintptr_t)VirtualAlloc((void *)0x81000000u,0x2000000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    assert(rc3_base==0x81000000u);rc3_data_base=rc3_base+0x1F00000;
    reset(47);assert(arena_traversal_equipment_available());
    for(i=0;i<8;i++)assert(arena_weapon_select_gadget(i)==(i==0?47:i==6?111:0));
    assert(arena_weapon_select_page(SCE_CTRL_TRIANGLE|SCE_CTRL_RTRIGGER,1));
    assert(arena_weapon_select_page_ticks==5);
    for(i=0;i<8;i++)assert(arena_weapon_select_gadget(i)==(i==0?11:0));
    for(i=0;i<20;i++)assert(!arena_weapon_select_page(SCE_CTRL_TRIANGLE|SCE_CTRL_RTRIGGER,0));
    assert(arena_weapon_select_page_ticks==5);
    for(i=0;i<4;i++)assert(!arena_weapon_select_page(SCE_CTRL_TRIANGLE,0));
    assert(arena_weapon_select_page_ticks==1);
    assert(!arena_weapon_select_page(0,0) && arena_weapon_select_page_ticks==1); /* wheel release commits equipment */
    assert(arena_weapon_select_page(SCE_CTRL_TRIANGLE,0) && !arena_weapon_select_page_ticks);
    *(float *)(rc3_base+0x8155B4)=2.0f;arena_weapon_select_page(SCE_CTRL_RTRIGGER,1);assert(arena_weapon_select_page_ticks==11);
    *(float *)(rc3_base+0x8155B4)=NAN;arena_weapon_select_page(SCE_CTRL_RTRIGGER,1);assert(!arena_weapon_select_page_ticks);
    reset(47);arena_weapon_select_page(SCE_CTRL_RTRIGGER,1);arena_weapon_select_choice=0;owned_mask=0;
    arena_weapon_select_details();assert(name_visible && !ammo_visible && !strcmp(name_text,"Swingshot") && !text_ammo_calls);
    for(i=1;i<8;i++){arena_weapon_select_choice=(int)i;arena_weapon_select_details();assert(!name_visible && !ammo_visible);}
    arena_weapon_select_page_ticks=0;arena_weapon_select_choice=0;arena_weapon_select_details();assert(!name_visible);
    owned_mask=1;WORD(0xA0F900+47*4)=500;arena_weapon_select_details();assert(name_visible && ammo_visible && text_ammo_calls==1);
    /* Source-defined scene/resource/generation exclusions, independent of a target. */
    for(i=0;i<14;i++){
        reset(47);
        switch(i){case 0:scene=0;break;case 1:arena_respawn_phase=1;break;case 2:WORD(0xA0F700)=0;break;
        case 3:mounted=1;break;case 4:turret=1;break;case 5:owner=0;break;case 6:arena_swing_hero+=256;break;
        case 7:resources=0;break;case 8:WORD(MOBY_ARRAY_BEGIN_OFFSET)+=256;break;
        case 9:WORD(0xB5FFC8)=0;break;case 10:HALF(0x809500+11*0xF0+0x38)=0;break;
        case 11:HALF(0x809500+11*0xF0+0x44)=0;break;case 12:arena_gstream_patch[0]=-1;break;
        case 13:*(uint8_t *)(arena_swing_targets[0]+0x20)=0x80;break;}
        assert(!arena_traversal_equipment_available() && !arena_traversal_equipment_queue());
    }
    for(built=0;built<3;built++){
        reset(built==0?9:built==1?47:111);
        /* Dormant evicted return is not consumed by this manual path. */
        if(built!=1){resident47=0;WORD(0xA0F4E0)=47;WORD(0xA0CE88)=111;}
        memset((void *)(rc3_base+0xA0FDAC),0x5A,256);memcpy(inventory,(void *)(rc3_base+0xA0FDAC),256);
        memset((void *)(rc3_base+0xA0F900),0x33,sizeof(ammo));memcpy(ammo,(void *)(rc3_base+0xA0F900),sizeof(ammo));
        assert(arena_traversal_equipment_queue() && arena_traversal_equipment_pending());
        assert(!WORD(0xA0F4A8) && !BYTE(0xA0F497) && !WORD(0xA0D900));
        modal=1;arena_traversal_weapon_stage();assert(!selector_calls && arena_traversal_equipment_pending());
        modal=0;arena_traversal_weapon_stage();assert(selector_calls==1 && !arena_traversal_equipment_pending());
        assert(!WORD(0xA0F4A8) && WORD(0xA0F4C4)==11 && WORD(0xA0CE88)==11 && !BYTE(0xA0F497) && !WORD(0xA0D900));
        assert(!memcmp(inventory,(void *)(rc3_base+0xA0FDAC),256) && !memcmp(ammo,(void *)(rc3_base+0xA0F900),sizeof(ammo)));
    }
    /* Manual acceptance must survive its cleared local queue on later
       constructor/held frames, with dormant saved47 still evicted. */
    reset(111);resident47=0;WORD(0xA0F4E0)=47;arena_traversal_equipment_queue();arena_traversal_weapon_stage();
    assert(selector_calls==1 && !arena_traversal_equipment_pending() && !WORD(0xA0F4A8));
    WORD(0xA0E0B0)=0;WORD(0xA0E0D8)=0;WORD(0xA0E0D4)=0;selector_result=0;
    arena_traversal_weapon_stage();arena_traversal_weapon_stage();assert(selector_calls==3 && !report_reason);
    WORD(0xA0E0B0)=held;WORD(0xA0E0D8)=11;WORD(0xA0E0D4)=2;
    *(uint16_t *)(held+0xAA)=0xD0;*(uintptr_t *)(held+0x64)=rc3_base+0x2628E9;
    *(uintptr_t *)(held+0x68)=rc3_base+0x1704000;
    arena_traversal_weapon_stage();arena_traversal_weapon_stage();
    assert(selector_calls==5 && held_updates==2 && placements==2 && WORD(0xA0F4E0)==47);
    WORD(0xA0F4FC)=1;arena_traversal_weapon_stage();assert(selector_calls==5 && held_updates==2 && report_reason==2);
    /* Automatic11 (CE88 still firearm) retains the original saved guard. */
    reset(111);resident47=0;WORD(0xA0F4E0)=47;WORD(0xA0F4C4)=11;
    arena_traversal_weapon_stage();assert(!selector_calls && report_reason==2);
    /* Other stale fields still fail closed; manual intent does not waive residency. */
    {unsigned int fields[]={0xA0F4A8,0xA0F4AC,0xA0F518,0xA0CE88};
     for(i=0;i<4;i++){reset(111);resident47=0;WORD(fields[i])=47;arena_traversal_equipment_queue();
        arena_traversal_weapon_stage();assert(!selector_calls && report_reason==2);}}
    reset(111);resident47=0;WORD(0xA0F4E0)=47;WORD(0xA0F4FC)=1;assert(arena_traversal_equipment_queue());
    arena_traversal_weapon_stage();assert(!selector_calls && report_reason==2 && !WORD(0xA0F4A8));
    reset(47);WORD(0xA0F4A8)=47;selector_result=0;arena_traversal_equipment_queue();arena_traversal_weapon_stage();
    assert(selector_calls==1 && WORD(0xA0F4A8)==47 && arena_traversal_equipment_pending());
    selector_result=2;arena_traversal_weapon_stage();assert(WORD(0xA0F4A8)==9 && arena_traversal_equipment_pending());
    reset(47);selector_result=3;arena_traversal_equipment_queue();arena_traversal_weapon_stage();
    assert(WORD(0xA0F4A8)==9 && !arena_traversal_equipment_pending());
    for(i=0;i<6;i++){
        reset(47);arena_traversal_equipment_queue();
        switch(i){case 0:hero+=256;break;case 1:arena_swing_span+=256;break;case 2:WORD(0xA0F700)=0;break;
        case 3:arena_weapon_request=111;break;case 4:arena_weapon_stage=1;break;case 5:scene=0;break;}
        assert(!arena_traversal_equipment_request_valid(hero) && !arena_traversal_equipment_pending());
    }
    reset(47);arena_traversal_equipment_queue();WORD(0x1800000+0xA4)=0x80;arena_traversal_weapon_stage();
    assert(!selector_calls && !arena_traversal_equipment_pending());
    reset(47);arena_traversal_equipment_queue();placement=0;arena_traversal_weapon_stage();
    assert(!selector_calls && !WORD(0xA0F4A8) && report_reason==3);
    /* Fallback veto respects pending manual intent and native wrench F498 exception. */
    reset(9);BYTE(0xA0F498)=1;BYTE(0xA0F497)=1;HALF(0xA0D90E)=1;WORD(0xA0D900)=arena_swing_targets[0];
    assert(arena_traversal_blocks_gun_fallback());WORD(0xA0E0D8)=47;assert(!arena_traversal_blocks_gun_fallback());
    WORD(0xA0E0D8)=111;assert(!arena_traversal_blocks_gun_fallback());WORD(0xA0E0D8)=9;
    BYTE(0xA0F497)=0;assert(!arena_traversal_blocks_gun_fallback());BYTE(0xA0F497)=1;
    HALF(0xA0D90E)=0;assert(!arena_traversal_blocks_gun_fallback());HALF(0xA0D90E)=1;
    WORD(0xA0D900)=held;assert(!arena_traversal_blocks_gun_fallback());WORD(0xA0D900)=arena_swing_targets[0];
    BYTE(0xA0F497)=0;HALF(0xA0D90E)=0;WORD(0xA0D900)=0;arena_traversal_equipment_queue();
    assert(arena_traversal_equipment_pending() && arena_traversal_blocks_gun_fallback());
    scene=0;assert(arena_traversal_equipment_pending()); /* unconditional intent API never synthesizes fallback */
    arena_traversal_equipment_cancel();assert(!arena_traversal_equipment_pending());
    assert(VirtualFree((void *)rc3_base,0,MEM_RELEASE));
    puts("PASS: actual equipment page/grace/slots/no-ammo, queue ownership/lifetime, guarded native handoff/rollback, no inventory/ammo/target writes, fallback priority.");
    return 0;
}
"""
OUT.mkdir(parents=True,exist_ok=True)
(OUT/"equipment.c").write_text(code+tests)
vswhere=Path(os.environ["ProgramFiles(x86)"])/"Microsoft Visual Studio/Installer/vswhere.exe"
vs=subprocess.check_output([str(vswhere),"-latest","-products","*","-requires","Microsoft.VisualStudio.Component.VC.Tools.x86.x64","-property","installationPath"],text=True).strip()
vcvars=Path(vs)/"VC/Auxiliary/Build/vcvarsall.bat"
cmd=f'call "{vcvars}" x86 >nul && cl /nologo /W3 /WX /std:c11 equipment.c /Fe:equipment.exe /Fo:equipment.obj /link /LARGEADDRESSAWARE && .\\equipment.exe'
subprocess.run(f'"{os.environ["ComSpec"]}" /d /s /c "{cmd}"',cwd=OUT,check=True)
