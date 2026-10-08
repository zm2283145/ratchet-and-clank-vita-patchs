/* Emulator-only adapter for three verified RC3 short prologues.
 * Included only by build_rc3_vita3k.ps1's generated translation unit.
 * The physical-Vita source and native guards are deliberately unchanged. */
#ifndef RC3_VITA3K_HOOKS_H
#define RC3_VITA3K_HOOKS_H
#include <psp2/kernel/modulemgr.h>
#include <psp2/io/fcntl.h>
#include <taihen.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Absolute literals are intentional: installation rejects any different base.
 * Each trampoline reproduces every overwritten instruction and preserves LR,
 * APSR, r12, and the original branch's non-call semantics. */
__attribute__((naked,noinline,used,target("thumb")))
static void rc3emu_allocator_original(void) {
    __asm__ volatile(
        "push {r4,lr}\n"
        "adds r4,r0,#0\n"
        "bne 2f\n"
        "movw r0,#0x5228\n"
        "ldr.w pc,1f\n"
        ".balign 4\n"
        "1: .word 0x8161fbef\n"
        "2: ldr.w pc,3f\n"
        ".balign 4\n"
        "3: .word 0x8161fc21\n");
}
__attribute__((naked,noinline,used,target("thumb")))
static void rc3emu_particle_original(void) {
    __asm__ volatile(
        "push {r4,lr}\n"
        "ldrb r3,[r2,#1]\n"
        "cbnz r3,2f\n"
        "movs r3,#1\n"
        "strb r1,[r2]\n"
        "ldr.w pc,1f\n"
        ".balign 4\n"
        "1: .word 0x8117a2e1\n"
        "2: ldr.w pc,3f\n"
        ".balign 4\n"
        "3: .word 0x8117a315\n");
}
__attribute__((naked,noinline,used,target("thumb")))
static void rc3emu_frontend_original(void) {
    __asm__ volatile(
        "subs r0,#3\n"
        "cmp r0,#0x1e\n"
        "bhi 2f\n"
        "mov ip,r0\n"
        "movw r0,#0x45f8\n"
        "ldr.w pc,1f\n"
        ".balign 4\n"
        "1: .word 0x812009bb\n"
        "2: ldr.w pc,3f\n"
        ".balign 4\n"
        "3: .word 0x81200a33\n");
}

struct rc3emu_manual_hook {
    uint32_t offset;
    unsigned int size;
    uint8_t expected[12];
    void (*original)(void);
    struct _tai_hook_user reference;
    SceUID injection;
};
static struct rc3emu_manual_hook rc3emu_manual_hooks[3] = {
    {0x61fbe4,10,{0x10,0xb5,0x04,0x1c,0x1a,0xd1,0x45,0xf2,0x28,0x20},rc3emu_allocator_original,{0,0,0},-1},
    {0x17a2d6,10,{0x10,0xb5,0x53,0x78,0xdb,0xb9,0x01,0x23,0x11,0x70},rc3emu_particle_original,{0,0,0},-1},
    {0x2009ae,12,{0x03,0x38,0x1e,0x28,0x3e,0xd8,0x84,0x46,0x44,0xf2,0xf8,0x50},rc3emu_frontend_original,{0,0,0},-1}
};

static void rc3emu_hook_log(const char *action,uint32_t offset,int result) {
    char line[160];
    int n = snprintf(line,sizeof(line),"Vita3K manual hook: %s offset=%08X result=%08X\n",action,(unsigned)offset,(unsigned)result);
    SceUID fd = sceIoOpen("ux0:data/rc3mp/native_menu.log",SCE_O_WRONLY|SCE_O_CREAT|SCE_O_APPEND,0666);
    if(fd>=0) { if(n>0 && n<(int)sizeof(line)) sceIoWrite(fd,line,n); sceIoClose(fd); }
}

static SceUID rc3emu_hook_offset(tai_hook_ref_t *ref,SceUID modid,int segidx,
                               uint32_t offset,int thumb,const void *function) {
    unsigned int i;
    for(i=0;i<3;++i) {
        struct rc3emu_manual_hook *hook=&rc3emu_manual_hooks[i];
        SceKernelModuleInfo info;
        uint8_t patch[12];
        uint32_t target;
        unsigned int start,j;
        if(offset!=hook->offset) continue;
        memset(&info,0,sizeof(info)); info.size=sizeof(info);
        if(!ref || !function || segidx!=0 || thumb!=1 ||
           sceKernelGetModuleInfo(modid,&info)<0 ||
           (uintptr_t)info.segments[0].vaddr!=0x81000000u ||
           offset>info.segments[0].memsz || hook->size>info.segments[0].memsz-offset ||
           hook->injection>=0 ||
           memcmp((const uint8_t *)info.segments[0].vaddr+offset,hook->expected,hook->size)!=0) {
            rc3emu_hook_log("validation failed",offset,-1);
            return -1;
        }
        /* Fill the full displaced region with NOPs, then an aligned literal jump. */
        for(j=0;j<hook->size;j+=2) { patch[j]=0x00;patch[j+1]=0xbf; }
        start=(offset&2u)?2u:0u;
        patch[start]=0xdf;patch[start+1]=0xf8;patch[start+2]=0x00;patch[start+3]=0xf0;
        target=(uint32_t)(uintptr_t)function;
        memcpy(patch+start+4,&target,4);
        hook->reference.next=0;
        hook->reference.func=(void *)function;
        hook->reference.old=(void *)hook->original;
        *ref=(tai_hook_ref_t)&hook->reference;
        __sync_synchronize();
        hook->injection=taiInjectData(modid,0,offset,patch,hook->size);
        if(hook->injection<0) *ref=0;
        rc3emu_hook_log("installed",offset,hook->injection);
        return hook->injection;
    }
    return taiHookFunctionOffset(ref,modid,segidx,offset,thumb,function);
}

static int rc3emu_hook_release(SceUID uid,tai_hook_ref_t ref) {
    unsigned int i;
    for(i=0;i<3;++i) {
        struct rc3emu_manual_hook *hook=&rc3emu_manual_hooks[i];
        if(hook->injection>=0 && uid==hook->injection) {
            int result;
            if(ref!=(tai_hook_ref_t)&hook->reference) return -1;
            result=taiInjectRelease(uid);
            rc3emu_hook_log("released",hook->offset,result);
            if(result>=0) hook->injection=-1;
            return result;
        }
    }
    return taiHookRelease(uid,ref);
}
#define taiHookFunctionOffset rc3emu_hook_offset
#define taiHookRelease rc3emu_hook_release
#endif
