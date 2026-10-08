"""Execute actual Nanotech arrival/ownership C helpers with deterministic native stubs.

No emulator, device, game assets or installed plugin is touched. Requires the
installed Visual Studio x86 compiler; native hard-float ABI remains an ELF audit.
"""
from pathlib import Path
import os
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build" / "tests" / "nano_arrival"
source = (ROOT / "plugin/rc3_arena_pickups.inc").read_text()


def function(name):
    match = re.search(r"(?m)^static [^\n]*\b" + name + r"\([^;]*?\)\s*\{", source)
    assert match, name
    brace = source.index("{", match.start())
    masked = re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"',
                    lambda m: " " * len(m[0]), source[brace:], flags=re.S)
    depth = 0
    for i, c in enumerate(masked):
        depth += (c == "{") - (c == "}")
        if not depth:
            return source[match.start():brace+i+1]
    raise AssertionError(name)


def structure(name):
    end = source.index("} " + name + ";") + len("} " + name + ";")
    return source[source.rfind("typedef struct", 0, end):end]


header = r'''
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <math.h>
#define __builtin_sqrtf sqrtf
typedef char require_x86[sizeof(uintptr_t)==4?1:-1];
static uintptr_t rc3_base=0x81000000u,hero=0x82900000u;
static unsigned int destroys,maintains,frees,layers,follows,random5=1,random255,trails;
static int allocation_ok=1,child_ok=1,owner_ok=1;
typedef struct {float p[4],v[4],size;uint32_t color;int angle,life;uintptr_t owner;} Record;
static Record layer[32],follow[8];
static void arena_nano_particles_allocated(uintptr_t);
static uintptr_t native_alloc(unsigned int type) {
    unsigned int i;uintptr_t p,pool=*(uintptr_t *)(rc3_base+0xBAE140);
    if(!allocation_ok)return 0;
    for(i=0;i<4096;++i)if(!(*(uint8_t *)(rc3_base+0xBAE180+i/8)&(1u<<(i&7))))break;
    if(i==4096)return 0;
    p=pool+i*64;memset((void *)p,0,64);*(uint8_t *)p=(uint8_t)type;
    *(uint8_t *)(rc3_base+0xBAE180+i/8)|=(uint8_t)(1u<<(i&7));
    ++*(int *)(rc3_base+0xBAE14C);
    if(*(int *)(rc3_base+0xBAE148)<(int)i)*(int *)(rc3_base+0xBAE148)=(int)i;
    arena_nano_particles_allocated(p);return p;
}
static void native_free(uintptr_t p) {
    unsigned int i=(unsigned int)((p-*(uintptr_t *)(rc3_base+0xBAE140))/64);
    assert(i<4096 && (*(uint8_t *)(rc3_base+0xBAE180+i/8)&(1u<<(i&7))));
    *(uint8_t *)(rc3_base+0xBAE180+i/8)&=(uint8_t)~(1u<<(i&7));
    --*(int *)(rc3_base+0xBAE14C);*(uint8_t *)(p+1)=0x80;++frees;
}
static int native_timer(uintptr_t p) {
    int16_t *t=(int16_t *)p;
    if(!*t)return 1;
    --*t;return *t?0:2;
}
static uint32_t native_blend(uint32_t a,uint32_t b,float t) {
    assert(a==0x407F2020u && b==0x107F2020u && t>=0 && t<=1);return a;
}
static int native_round(float v){return (int)(v>=0?v+0.0001f:v-0.0001f);}
static uintptr_t native_layer(const float *p,uint32_t c,int angle,int texture,
                             int blend,int life,int mode,uintptr_t owner,float size) {
    uintptr_t out=native_alloc(0x3B);Record *r=&layer[layers++];
    assert(layers<=32 && texture==0x35 && !blend && life==2 && mode==1 && owner==hero);
    memcpy(r->p,p,16);r->color=c;r->angle=angle;r->size=size;r->life=life;r->owner=owner;
    if(out){*(unsigned int *)(out+0x30)=1;*(uintptr_t *)(out+0x34)=owner;*(uint8_t *)(out+2)=0x35;}
    return out;
}
static uintptr_t native_follow(const float *p,const float *v,uint32_t color,int life,
                              int random,int mode,int rotation,uintptr_t owner,float size) {
    uintptr_t out=native_alloc(0x3C);Record *r=&follow[follows++];
    assert(follows<=8 && life==60 && mode==1 && rotation==64 && owner==hero && random>=17);
    memcpy(r->p,p,16);memcpy(r->v,v,16);r->size=size;r->color=color;r->life=life;
    if(out){*(unsigned int *)(out+0x3C)=1;*(uintptr_t *)(out+0x2C)=owner;*(uint8_t *)(out+2)=0x35;}
    return out;
}
static int native_random(int max){assert(max==5 || max==255);return max==5?(int)random5:(int)(17+random255++);}
static float native_float(float lo,float hi){assert(fabsf(hi-2*lo)<.00001f);return lo;}
static float native_angle(void){return 0;}
static void native_rotate(float *out,const float *v,const float *axis,float angle){
    assert(!angle && isfinite(axis[0]));memmove(out,v,16);
}
static void native_maintain(void){++maintains;}
static uintptr_t native_trail(const float *p,int life,int a,int b){(void)p;(void)life;(void)a;(void)b;++trails;return 0;}
static float native_jitter(float a,float b){(void)a;(void)b;return 0;}
static int arena_owner_chain_valid(int slot,uintptr_t *out){assert(!slot);*out=hero;return owner_ok;}
'''
parts = [header, structure("ArenaNanoOrb"), structure("ArenaNanoPickup")]
start = source.index("static uintptr_t arena_nano_particle_pool")
end = source.index("static void arena_nano_particles_forget", start)
parts.append(source[start:end])
parts += [function("arena_pickup_ptr")]
for name in ("arena_nano_particles_forget", "arena_nano_particle_index",
             "arena_nano_particles_allocated", "arena_nano_particle_active", "arena_nano_particle_live",
             "arena_nano_particle_claim", "arena_nano_particles_retire",
             "arena_nano_particles_before_destroy", "arena_nano_particles_release",
             "arena_nano_particles_enable"):
    parts.append(function(name))
parts.append(r'''
static int arena_nano_child_valid(ArenaNanoPickup *n){(void)n;return child_ok;}
static void arena_nano_destroy(ArenaNanoPickup *n,int teardown){(void)teardown;++destroys;n->child=n->consume_frames=0;}
''')
for name in ("arena_nano_target", "arena_nano_arrival_frame", "arena_nano_curve",
             "arena_nano_collect_frame"):
    parts.append(function(name))
parts.append(r'''
static ArenaNanoPickup nano;
static const float target[4]={10,10,10,1},velocity[4]={6,0,0,0};
static void reset(void) {
    arena_nano_particles_enable(0);
    memset((void *)rc3_base,0,0x2000000);memset(&nano,0,sizeof(nano));
    memset(layer,0,sizeof(layer));memset(follow,0,sizeof(follow));
    destroys=maintains=frees=layers=follows=random255=trails=0;random5=1;
    allocation_ok=child_ok=owner_ok=1;
    *(uintptr_t *)(rc3_base+0xBAE140)=rc3_base+0x1800000;
    *(uintptr_t *)(rc3_base+0x7FBCA0)=rc3_base+0x1600000;
    *(uint8_t *)(rc3_base+0x16000C8)=1;
    *(int *)(rc3_base+0xBAE148)=-1;
    *(uintptr_t *)(rc3_base+0xBAE784+0x3B*4)=(rc3_base+0x1C76AE)|1u;
    *(uintptr_t *)(rc3_base+0xBAE784+0x3C*4)=(rc3_base+0x1C78B0)|1u;
    *(uintptr_t *)(rc3_base+0xBAE9DC+0x35*4)=rc3_base+0x1700000;
    *(uintptr_t *)(rc3_base+0xBAE9DC+0x3E*4)=rc3_base+0x1700010;
    *(uint8_t *)(rc3_base+0x1700010)=0x73;
    *(float *)(rc3_base+0x8155B4)=1;*(float *)(rc3_base+0x8155B8)=1.0f/60;
    *(float *)(rc3_base+0x9D4F60)=20;*(float *)(rc3_base+0x9D4F64)=10;*(float *)(rc3_base+0x9D4F68)=10;
    nano.child=rc3_base+0x1901000;nano.pvar=rc3_base+0x1902000;nano.hero=hero;
    nano.arrived=1;nano.consume_frames=300;
    for(unsigned int i=0;i<4;++i)*(int16_t *)(nano.pvar+0x44+i*2)=90;
    memcpy((void *)(hero+0x10),target,16);
    arena_nano_particles_enable(1);
}
static void geometry_tests(void) {
    unsigned int i;uintptr_t pool;
    reset();nano.arrived=0;arena_nano_arrival_frame(&nano,target,velocity);assert(!layers);
    nano.arrived=1;arena_nano_particles_enable(0);arena_nano_arrival_frame(&nano,target,velocity);assert(!layers);
    arena_nano_particles_enable(1);*(uintptr_t *)(rc3_base+0xBAE9DC+0x3E*4)=0;
    arena_nano_arrival_frame(&nano,target,velocity);assert(!layers && *(int16_t *)(nano.pvar+0x44)==90);
    reset();random5=0;arena_nano_arrival_frame(&nano,target,velocity);
    assert(layers==8 && follows==2 && arena_nano_particle_count==10 && random255==2);
    assert(fabsf(layer[0].p[0]-9.7f)<.0001f && fabsf(layer[2].p[0]-9.6f)<.0001f);
    assert(fabsf(layer[0].p[2]-9.75f)<.0001f && fabsf(layer[2].p[2]-9.9f)<.0001f);
    assert(fabsf(layer[4].p[2]-10.15f)<.0001f && fabsf(layer[6].p[2]-10.3f)<.0001f);
    assert(layer[0].angle==253 && layer[2].angle==250 && layer[4].angle==1 && layer[6].angle==3);
    assert(fabsf(layer[0].size-4.0f/90)<.0001f && fabsf(layer[1].size-layer[0].size*.7f)<.0001f);
    assert((layer[1].color&0xFFFFFF)==0xFFFFFF && follow[0].color==0x50804040 && follow[1].color==0x407F7F7F);
    assert(fabsf(follow[0].v[0]-.1f)<.0001f && follow[0].life==60 && follow[1].size==.2f);
    pool=arena_nano_particle_pool;for(i=0;i<8;++i)assert(*(uint8_t *)(pool+i*64+2)==0x73);
    assert(*(uint8_t *)(pool+8*64+2)==0x35);
    arena_nano_particles_before_destroy(hero+0x100);assert(!frees);
    arena_nano_particles_before_destroy(hero);assert(frees==10 && !arena_nano_particle_count);
    arena_nano_particles_release();assert(frees==10);
    reset();for(i=0;i<4;++i)*(int16_t *)(nano.pvar+0x44+i*2)=49;
    random5=0;arena_nano_arrival_frame(&nano,target,velocity);assert(layers==8 && !follows);
    reset();for(i=0;i<4;++i)*(int16_t *)(nano.pvar+0x44+i*2)=1;
    arena_nano_arrival_frame(&nano,target,velocity);assert(!layers && !follows);
    reset();memcpy((void *)(rc3_base+0x9D4F60),target,12);
    arena_nano_arrival_frame(&nano,target,velocity);assert(layers==8 && layer[0].p[0]==10 && isfinite(layer[0].p[2]));
    reset();allocation_ok=0;random5=0;arena_nano_arrival_frame(&nano,target,velocity);
    assert(layers==8 && follows==2 && !arena_nano_particle_count && !frees);
}
static void ownership_tests(void) {
    uintptr_t p,pool;unsigned int before;
    reset();p=native_layer(target,0,0,0x35,0,2,1,hero,1);arena_nano_particle_claim(p,0x3B,hero);
    native_free(p);before=frees;arena_nano_particles_release();assert(frees==before);
    reset();p=native_layer(target,0,0,0x35,0,2,1,hero,1);arena_nano_particle_claim(p,0x3B,hero);
    native_free(p);before=frees;
    assert(native_layer(target,0,0,0x35,0,2,1,hero,1)==p); /* indistinguishable foreign reuse */
    assert(!arena_nano_particle_count);arena_nano_particles_release();assert(frees==before);
    reset();p=native_layer(target,0,0,0x35,0,2,1,hero,1);arena_nano_particle_claim(p,0x3B,hero);
    memset((void *)(rc3_base+0xBAE180),0,512);*(int *)(rc3_base+0xBAE14C)=0;*(int *)(rc3_base+0xBAE148)=-1;
    arena_nano_particles_release();assert(!frees); /* reset same base, no allocation */
    reset();p=native_layer(target,0,0,0x35,0,2,1,hero,1);arena_nano_particle_claim(p,0x3B,hero);
    memset((void *)(rc3_base+0xBAE180),0,512);*(int *)(rc3_base+0xBAE14C)=0;*(int *)(rc3_base+0xBAE148)=-1;
    assert(native_layer(target,0,0,0x35,0,2,1,hero,1)==p);
    arena_nano_particles_before_destroy(hero);assert(!frees); /* reset + identical foreign allocation */
    reset();p=native_layer(target,0,0,0x35,0,2,1,hero,1);arena_nano_particle_claim(p,0x3B,hero);
    pool=arena_nano_particle_pool;*(uintptr_t *)(rc3_base+0xBAE140)=pool+0x40000;
    arena_nano_particles_release();assert(!frees); /* never dereference old pool */
    reset();p=native_layer(target,0,0,0x35,0,2,1,hero,1);arena_nano_particle_claim(p,0x3B,hero);
    *(uintptr_t *)(p+0x34)=hero+0x100;arena_nano_particles_release();assert(!frees);
    reset();p=native_layer(target,0,0,0x35,0,2,1,hero,1);
    *(unsigned int *)(p+0x30)=0;assert(!arena_nano_particle_claim(p,0x3B,hero));
    assert(frees==1 && !arena_nano_particle_count); /* rejected fresh birth cannot survive */
}
static void latch_tests(void) {
    uintptr_t p;
    reset();nano.arrived=0;
    p=native_alloc(7);nano.orb[0].sprite=p;nano.orb[0].remaining=nano.orb[0].total=1;
    *(uintptr_t *)(nano.pvar+0x30)=p;
    arena_nano_collect_frame(&nano);assert(!nano.arrived && !layers && frees==1);
    p=native_alloc(7);nano.orb[0].sprite=p;nano.orb[0].remaining=nano.orb[0].total=1;
    *(uintptr_t *)(nano.pvar+0x30)=p;*(uintptr_t *)(rc3_base+0x10ACCD0)=nano.child;
    arena_nano_collect_frame(&nano);assert(nano.arrived && !layers && maintains==1);
    arena_nano_collect_frame(&nano);assert(layers==8 && maintains==2 && nano.consume_frames==297);
    assert(!destroys);nano.consume_frames=1;layers=0;
    p=native_alloc(7);nano.orb[0].sprite=p;nano.orb[0].remaining=nano.orb[0].total=2;
    *(uintptr_t *)(nano.pvar+0x30)=p;
    arena_nano_collect_frame(&nano);assert(layers==8 && destroys==1 && !nano.consume_frames);
    assert(nano.orb[0].remaining==2 && !trails); /* final frame bypasses orb service */
}
int main(void) {
    assert(VirtualAlloc((void *)rc3_base,0x2000000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)==(void *)rc3_base);
    geometry_tests();ownership_tests();latch_tests();arena_nano_particles_enable(0);
    puts("PASS: actual Nanotech arrival geometry, allocation identity, teardown and next-frame latch");return 0;
}
''')
code = "\n".join(parts).replace(" __attribute__((aligned(16)))", "")
targets = {"0x000B7CE8u": "native_free", "0x000210B0u": "native_timer",
           "0x00022CBEu": "native_round",
           "0x00022CF4u": "native_blend", "0x001C759Au": "native_layer",
           "0x001C775Eu": "native_follow", "0x000D4B34u": "native_random",
           "0x000D4B62u": "native_float", "0x000D4BEAu": "native_angle",
           "0x00022658u": "native_rotate", "0x0050D498u": "native_maintain",
           "0x001C7EB6u": "native_trail", "0x000D4B9Eu": "native_jitter"}
for offset, target_name in targets.items():
    code = re.sub(r"\(\(\s*rc3_base\s*\+\s*" + offset + r"\s*\)\s*\|\s*1u\s*\)",
                  "(uintptr_t)" + target_name, code)
OUT.mkdir(parents=True, exist_ok=True)
(OUT / "arrival.generated.c").write_text(code)
vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
vs = subprocess.check_output([str(vswhere), "-latest", "-products", "*", "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"], text=True).strip()
vcvars = Path(vs) / "VC/Auxiliary/Build/vcvarsall.bat"
cmd = (f'call "{vcvars}" x86 >nul && cl /nologo /W3 /WX /std:c11 arrival.generated.c '
       '/Fe:arrival.exe /Fo:arrival.obj /link /LARGEADDRESSAWARE && .\\arrival.exe')
subprocess.run(f'"{os.environ["ComSpec"]}" /d /s /c "{cmd}"', cwd=OUT, check=True)
