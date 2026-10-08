"""Compile actual saved-value preflight; native selector path is separately evidenced.

This does not execute ARM physics, selector, resource loading or hardware input.
"""
from pathlib import Path
import os, re, subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build" / "tests" / "traversal_selection"
src = (ROOT / "plugin/rc3_arena_traversal.inc").read_text(encoding="utf-8")
start = src.index("    saved=", src.index("static void __attribute__((unused)) arena_traversal_weapon_stage"))
end = src.index("    if(!arena_traversal_placement_valid", start)
preflight = src[start:end]
gadget = re.search(r"static int arena_traversal_gadget_valid\([^}]+\}", src)[0]

# Optional independent checks against a user-supplied native ELF, not the C.
from native_reference import check_instructions
check_instructions({
    0x8111331E: ("cmp", "r0, #9"),
    0x81113320: ("beq", "#0x81113338"),
    0x8111332A: ("strb", "r5, [r0]"),
    0x811133B0: ("cmp", "r0, #9"),
    0x811133B6: ("b.w", "#0x81113e80"),
    0x811133E4: ("cmp", "r0, #9"),
    0x811133EA: ("b.w", "#0x81113e80"),
    0x81113438: ("cmp.w", "lr, #9"),
    0x8111343C: ("beq", "#0x8111348c"),
    0x811134D6: ("str.w", "lr, [r0]"),
    0x81113858: ("ldr.w", "sl, [r6, ip]"),
})

header = r'''
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef char require_x86[sizeof(uintptr_t)==4?1:-1];
static uintptr_t rc3_base;
static int arena_wrench_class_ready, resident47, resident111, accepted, reason;
static unsigned int observed_saved;
static int manual;
static void arena_traversal_equipment_cancel(void){}
static int arena_weapon_definition(unsigned int g){return g==47 || g==111;}
static int arena_weapon_resident(unsigned int g){return g==47?resident47:g==111?resident111:0;}
static int arena_siege_pointer(uintptr_t p,unsigned int n){return p>=rc3_base && p<=rc3_base+0x2000000-n;}
static void arena_traversal_weapon_report(unsigned int r,uintptr_t h){(void)h;reason=(int)r;}
'''
wrapper = "\nstatic void preflight(int automatic,uintptr_t held,unsigned int mode,unsigned int built,unsigned int pending){\nunsigned int saved;uintptr_t pad;\n" + preflight + "\naccepted=1;observed_saved=saved;\n}\n"
tests = r'''
#define WORD(o) (*(unsigned int *)(rc3_base+(o)))
#define BYTE(o) (*(uint8_t *)(rc3_base+(o)))
static void reset(void){
    memset((void *)rc3_base,0,0x2000000);arena_wrench_class_ready=1;
    resident47=0;resident111=1;accepted=reason=0;observed_saved=0;
    WORD(0xA0F4E0)=47;WORD(0xA0CE88)=111;WORD(0x815590)=rc3_base+0x1700000;
}
int main(void){
    unsigned int lock,f496,f49d,f779,square,i;
    rc3_base=(uintptr_t)VirtualAlloc((void *)0x81000000u,0x2000000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    assert(rc3_base==0x81000000u);
    for(lock=0;lock<2;lock++){
        reset();BYTE(0xA0F498)=(uint8_t)lock;preflight(1,1,2,9,9);
        assert(accepted && observed_saved==9 && WORD(0xA0F4E0)==47);
        reset();BYTE(0xA0F498)=(uint8_t)lock;preflight(1,1,2,111,111);
        assert(lock?(!accepted && reason==2):(accepted && observed_saved==111));
        reset();resident47=1;BYTE(0xA0F498)=(uint8_t)lock;preflight(1,1,2,47,47);
        assert(accepted && observed_saved==47);
        reset();WORD(0xA0F4E0)=111;BYTE(0xA0F498)=(uint8_t)lock;preflight(1,1,2,9,9);
        assert(accepted && observed_saved==9);
    }
    /* Intervening native wrench gates: F49D/F779 return without consuming
       saved, independent of F496. Square yields in actual C before selector. */
    for(f496=0;f496<2;f496++)for(f49d=0;f49d<2;f49d++)
    for(f779=0;f779<2;f779++)for(square=0;square<3;square++){
        reset();BYTE(0xA0F498)=1;BYTE(0xA0F496)=(uint8_t)f496;
        BYTE(0xA0F49D)=(uint8_t)f49d;BYTE(0xA0F779)=(uint8_t)f779;
        if(square)WORD(0x1700000+(square==1?0xA0:0xA4))=0x80;
        preflight(1,1,2,9,9);assert(accepted==!square && !reason);
        assert(WORD(0xA0F4E0)==47); /* guard never mutates native saved value */
    }
    /* Every original prediction condition remains required. */
    for(i=0;i<6;i++){
        reset();BYTE(0xA0F498)=1;
        preflight(i!=0,i==1?0:1,i==2?3:2,i==3?0:i==4?11:9,i==5?11:9);
        assert(!accepted && reason==2);
    }
    reset();arena_wrench_class_ready=0;BYTE(0xA0F498)=1;preflight(1,1,2,9,9);assert(reason==2 && !accepted);
    reset();resident111=0;preflight(1,1,2,111,111);assert(reason==2 && !accepted);
    /* Saved substitution does not admit stale forced/next/deferred/selected. */
    {unsigned int fields[]={0xA0F4A8,0xA0F4AC,0xA0F518,0xA0CE88};
     for(i=0;i<4;i++){reset();WORD(fields[i])=47;BYTE(0xA0F498)=1;
        preflight(1,1,2,9,9);assert(reason==2 && !accepted);}}
    assert(VirtualFree((void *)rc3_base,0,MEM_RELEASE));
    puts("PASS: actual saved-value preflight, resident/evicted origin matrix, F498 wrench exception, Square and remaining guard exclusions.");
    return 0;
}
'''
OUT.mkdir(parents=True, exist_ok=True)
(OUT / "selection.c").write_text(header + gadget + wrapper + tests, encoding="utf-8")
vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
vs = subprocess.check_output([str(vswhere), "-latest", "-products", "*", "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"], text=True).strip()
vcvars = Path(vs) / "VC/Auxiliary/Build/vcvarsall.bat"
cmd = f'call "{vcvars}" x86 >nul && cl /nologo /W3 /WX /std:c11 selection.c /Fe:selection.exe /Fo:selection.obj /link /LARGEADDRESSAWARE && .\\selection.exe'
subprocess.run(f'"{os.environ["ComSpec"]}" /d /s /c "{cmd}"', cwd=OUT, check=True)
