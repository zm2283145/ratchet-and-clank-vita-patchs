/* Explicit optional emulator test fixture, appended only with -TestHarness.
 * Never included by the hardware build. Does not simulate hit/pickup success.
 * Request: sequence snapshot | sequence ammo N | sequence crate N
 * Crate approaches: craten/crates/cratee/cratew N (world +/-Y, +/-X).
 * Vehicle approach: vehicle0/1 selects available authored Hovership43/44;
 * hidden or respawning vehicles are rejected; no boarding or state changes.
 * Turret approach: turret0/1 selects authored10C2 objects185/186; no mounting.
 * UI fixtures: sequence health N | bluehealth N | redhealth N.
 * Health fixtures change validated emulator memory solely to test UI feeds;
 * they are never evidence that native combat or objective damage works.
 * The existing request is ignored on the first arena tick. */
static void rc3emu_test_service(void) {
    static uint64_t last_poll;
    static unsigned int sequence;
    static int initialized;
    uint64_t now;
    char request[96], command[24], line[240];
    unsigned int incoming;
    int argument = -1, bytes, i;
    SceUID fd;
    uintptr_t hero;
    if (arena_match_phase != ARENA_PHASE_RUNNING || arena_target_level != 44 ||
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) != 44 ||
        *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET) != 1)
        return;
    hero = *(volatile uintptr_t *)(rc3_base + 0x00A0F470u);
    if (!hero) return;
    now = (uint64_t)sceKernelGetSystemTimeWide();
    if (initialized && now - last_poll < 250000u) return;
    last_poll = now;
    fd = sceIoOpen("ux0:data/rc3mp/emulator_test.request", SCE_O_RDONLY, 0);
    bytes = fd >= 0 ? sceIoRead(fd, request, sizeof(request)-1) : -1;
    if (fd >= 0) sceIoClose(fd);
    if (bytes <= 0) { initialized = 1; return; }
    request[bytes] = 0;
    if (sscanf(request, "%u %23s %d", &incoming, command, &argument) < 2) return;
    if (!initialized) { sequence = incoming; initialized = 1; return; }
    if (sequence == incoming) return;
    sequence = incoming;
    if (!strcmp(command, "ammo") && argument >= 0 && argument <= 500 &&
        arena_native_gun_loaded()) {
        *(volatile uint32_t *)(rc3_base + 0x00A0F900u + 47u*4u) = (uint32_t)argument;
        snprintf(line, sizeof(line), "EMU TEST setup seq=%u ammo=%d.\n", incoming, argument);
        append_log(line);
    } else if (!strcmp(command, "health") && argument >= 0 &&
               argument <= *(volatile int *)(rc3_base+0x00816510u) &&
               arena_respawn_phase == ARENA_RESPAWN_ALIVE) {
        *(volatile int *)(rc3_base+0x00A0F700u)=argument;
        snprintf(line,sizeof(line),"EMU TEST UI SETUP seq=%u health=%d; not combat evidence.\n",incoming,argument);
        append_log(line);
    } else if ((!strcmp(command,"bluehealth") || !strcmp(command,"redhealth")) && argument>=0) {
        ArenaSiegeSample sample[2];
        unsigned int team=!strcmp(command,"redhealth");
        uintptr_t pvar;
        if(!arena_siege_sample(sample) || (float)argument>sample[team].maximum) {
            append_log("EMU TEST rejected unvalidated base UI fixture.\n");return;
        }
        pvar=*(volatile uintptr_t *)(sample[team].computer+0x68u);
        *(volatile float *)(pvar+0x30u)=(float)argument;
        snprintf(line,sizeof(line),"EMU TEST UI SETUP seq=%u base=%u health=%d; not combat evidence.\n",incoming,team,argument);
        append_log(line);
#ifdef RC3_ARENA_NODES_AVAILABLE
    } else if (!strcmp(command,"node") && argument>=0 && argument<6 &&
               !arena_teleport_pending && arena_respawn_phase==ARENA_RESPAWN_ALIVE &&
               arena_node_active<0 && !arena_local_ui_blocks_input()) {
        ArenaNode *n=&arena_nodes[argument];
        uintptr_t first=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
        uintptr_t last=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
        if(!n->initialized || first!=arena_nodes_span ||
           !arena_siege_pointer(first,0x100u)||last<=first||last-first>0x400000u||
           n->crank<first||n->crank>=last||((n->crank-first)&0xFFu)||
           *(volatile uint16_t *)(n->crank+0xAAu)!=0x1A27u||
           *(volatile uintptr_t *)(n->crank+0x68u)!=n->pvar||
           *(volatile uint8_t *)(n->crank+0x20u)!=1u) {
            append_log("EMU TEST rejected stale or unavailable node approach.\n");return;
        }
        for(i=0;i<3;++i) {
            float value=*(volatile float *)(n->crank+0x10u+i*4u);
            if(!arena_jump_finite(value)) return;
            arena_teleport_target[i]=value;
        }
        arena_teleport_target[1]-=1.5f;
        arena_teleport_target[2]+=2.0f;
        arena_teleport_target[3]=1.0f;
        arena_teleport_pending=1;
        snprintf(line,sizeof(line),"EMU TEST seq=%u node%d south approach crank=%08X; facing, wrench input and capture unchanged.\n",
                 incoming,argument,(unsigned int)n->crank);
        append_log(line);
#endif
#ifdef RC3_ARENA_TURRETS_AVAILABLE
    } else if (!strcmp(command,"turret") && argument>=0 && argument<2 &&
               !arena_teleport_pending && arena_respawn_phase==ARENA_RESPAWN_ALIVE &&
               !arena_turret_active() && !arena_vehicle_active() && arena_node_active<0 &&
               !arena_local_ui_blocks_input()) {
        ArenaTurret *t=&arena_turrets[argument];
        if(!t->initialized || !arena_turret_valid(t) ||
           *(volatile uint8_t *)(t->moby+0x20u)!=1u ||
           !(*(volatile float *)(t->pvar+0x70u)>0.0f)) {
            append_log("EMU TEST rejected unavailable authored turret approach.\n");return;
        }
        for(i=0;i<3;++i) {
            float value=*(volatile float *)(t->moby+0x10u+i*4u);
            if(!arena_turret_finite(value))return;
            arena_teleport_target[i]=value;
        }
        arena_teleport_target[1]-=2.0f;
        arena_teleport_target[2]+=2.0f;
        arena_teleport_target[3]=1.0f;
        arena_teleport_pending=1;
        snprintf(line,sizeof(line),"EMU TEST seq=%u turret%d authored index%u approach; input, mount and turret state unchanged.\n",
                 incoming,argument,185u+(unsigned int)argument);
        append_log(line);
#endif
#ifdef RC3_ARENA_VEHICLES_AVAILABLE
    } else if (!strcmp(command,"vehicle") && argument>=0 && argument<2 &&
               !arena_teleport_pending && arena_respawn_phase==ARENA_RESPAWN_ALIVE &&
               !arena_vehicle_active() && arena_node_active<0 &&
               !arena_local_ui_blocks_input()) {
        uintptr_t first=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
        uintptr_t last=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
        uintptr_t m;
        if(!arena_siege_pointer(first,0x100u)||last<=first||last-first>0x400000u||
           ((last-first)&0xFFu))return;
        m=arena_siege_index(first,last,43u+(unsigned int)argument,0x107Eu);
        if(!m || *(volatile uint8_t *)(m+0x20u)>=0x80u ||
           *(volatile uint8_t *)(m+0xBCu)>=7u ||
           !*(volatile uintptr_t *)(m+0x98u)) {
            append_log("EMU TEST rejected unavailable authored vehicle approach.\n");return;
        }
        for(i=0;i<3;++i) {
            float value=*(volatile float *)(m+0x10u+i*4u);
            if(!(value>-4096.0f && value<4096.0f))return;
            arena_teleport_target[i]=value;
        }
        arena_teleport_target[1]-=2.0f;
        arena_teleport_target[2]+=1.0f;
        arena_teleport_target[3]=1.0f;
        arena_teleport_pending=1;
        snprintf(line,sizeof(line),"EMU TEST seq=%u vehicle%d authored index%u approach; input, boarding and vehicle state unchanged.\n",
            incoming,argument,43u+(unsigned int)argument);
        append_log(line);
#endif
    } else if ((!strcmp(command,"pad") || !strcmp(command,"swing")) && argument>=0 &&
               !arena_teleport_pending && arena_respawn_phase==ARENA_RESPAWN_ALIVE &&
               !arena_local_ui_blocks_input()) {
        uintptr_t first=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
        uintptr_t last=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET),m=0,p;
        unsigned int cls=!strcmp(command,"pad")?0x10C4u:0x19C4u;
        int index=0;
        if(!arena_siege_pointer(first,0x100u)||last<=first||last-first>0x400000u||
           ((last-first)&0xFFu)) return;
        for(p=first;p<last;p+=0x100u) if(*(volatile uint16_t *)(p+0xAAu)==cls) {
            if(index++==argument) {m=p;break;}
        }
        if(!m || *(volatile uint8_t *)(m+0x20u)>=0x80u) return;
        for(i=0;i<3;++i) {
            float v=*(volatile float *)(m+0x10u+i*4u);
            if(!(v>-100000.0f && v<100000.0f)) return;
            arena_teleport_target[i]=v;
        }
        /* Approach setup only. Native input, ground contact, range/cone/LOS,
         * state transitions and landing must still succeed normally. */
        arena_teleport_target[0]-=cls==0x10C4u?2.0f:8.0f;
        arena_teleport_target[2]+=cls==0x10C4u?1.0f:-7.0f;
        arena_teleport_target[3]=1.0f;
        arena_teleport_pending=1;
        snprintf(line,sizeof(line),"EMU TEST setup seq=%u approach %s%d; native activation unchanged.\n",incoming,command,argument);
        append_log(line);
    } else if ((!strcmp(command,"crate") || !strcmp(command,"craten") ||
                !strcmp(command,"crates") || !strcmp(command,"cratee") ||
                !strcmp(command,"cratew")) && argument >= 0 &&
               argument < arena_crate_count && !arena_teleport_pending &&
               arena_respawn_phase == ARENA_RESPAWN_ALIVE &&
               !arena_local_ui_blocks_input()) {
        uintptr_t crate = arena_crates[argument].moby;
        uintptr_t first=*(volatile uintptr_t *)(rc3_base+0x00B8F2A0u);
        uintptr_t last=*(volatile uintptr_t *)(rc3_base+0x00B8F2A4u);
        float x,y,z;
        if(first<0x80000000u || last>0xA0000000u || last<=first ||
           last-first>0x00400000u || ((last-first)&0xFFu) ||
           crate<first || crate>=last || ((crate-first)&0xFFu) ||
           arena_crates[argument].state!=1 ||
           *(volatile uint8_t *)(crate+0x20u)!=1u ||
           !is_arena_crate_class(*(volatile uint16_t *)(crate+0xAAu)) ||
           /* Authored available flags5060 already contain40. Hidden crates
            * gain bit01 (4061) and lose their model;40 alone is not hidden. */
           (*(volatile uint16_t *)(crate+0x34u)&0x01u) ||
           !*(volatile uintptr_t *)(crate+0x98u)) {
            append_log("EMU TEST rejected stale or unavailable crate approach.\n");return;
        }
        x=*(volatile float *)(crate+0x10u);
        y=*(volatile float *)(crate+0x14u);
        z=*(volatile float *)(crate+0x18u);
        if(!(x>-1000000.0f && x<1000000.0f && y>-1000000.0f &&
             y<1000000.0f && z>-1000000.0f && z<1000000.0f)) {
            append_log("EMU TEST rejected invalid crate coordinates.\n");return;
        }
        if(!strcmp(command,"craten")) y+=1.5f;
        else if(!strcmp(command,"cratee")) x+=1.5f;
        else if(!strcmp(command,"cratew")) x-=1.5f;
        else y-=1.5f; /* historical crate command remains the south approach */
        arena_teleport_target[0] = x;
        arena_teleport_target[1] = y;
        arena_teleport_target[2] = z + 2.0f;
        arena_teleport_target[3] = 1.0f;
        *(volatile float *)(rc3_base + 0x00A0CEB0u + 0x33Cu) = 0.0f;
        __sync_synchronize();
        arena_teleport_pending = 1;
        snprintf(line, sizeof(line), "EMU TEST setup seq=%u queued %s relocation near crate=%d; facing and attacks unchanged.\n", incoming, command, argument);
        append_log(line);
    } else if (strcmp(command, "snapshot")) {
        append_log("EMU TEST rejected command or unsafe setup state.\n");
        return;
    }
    snprintf(line, sizeof(line), "EMU TEST snapshot seq=%u ammo=%u gadget=%u hero_state=%d capacity=%u crates=%d.\n",
             incoming, (unsigned)*(volatile uint32_t *)(rc3_base+0x00A0F900u+47u*4u),
             (unsigned)*(volatile uint32_t *)(rc3_base+0x00A0E0D8u),
             *(volatile int *)(rc3_base+0x00A0F474u),
             (unsigned)*(volatile uint16_t *)(rc3_base+0x0080C19Au), arena_crate_count);
    append_log(line);
    snprintf(line,sizeof(line),"EMU TEST traversal cache=%u target=%08X valid=%d available11=%u available13=%u classD0=%u classAD=%u slots=%d,%d surface=%u magnetic=%u contact=%08X.\n",
        arena_swing_count,(unsigned)*(volatile uintptr_t *)(rc3_base+0x00A0D900u),
        *(volatile int16_t *)(rc3_base+0x00A0D90Eu),
        *(volatile uint8_t *)(rc3_base+0x00A0FDB7u),*(volatile uint8_t *)(rc3_base+0x00A0FDB9u),
        *(volatile uint8_t *)(rc3_base+0x00B8AF90u+0xD0u),*(volatile uint8_t *)(rc3_base+0x00B8AF90u+0xADu),
        arena_gstream_slot(*(volatile uintptr_t *)(rc3_base+ARENA_GSTREAM_OFFSET+0x44u),0xD0u),
        arena_gstream_slot(*(volatile uintptr_t *)(rc3_base+ARENA_GSTREAM_OFFSET+0x44u),0xADu),
        *(volatile uint8_t *)(rc3_base+0x00A0E320u),*(volatile uint8_t *)(rc3_base+0x00A0E329u),
        (unsigned)*(volatile uintptr_t *)(rc3_base+0x00A0D20Cu));
    append_log(line);
    snprintf(line,sizeof(line),"EMU TEST HUD health=%d/%d hero_pos=%08X,%08X,%08X.\n",
        *(volatile int *)(rc3_base+0x00A0F700u),*(volatile int *)(rc3_base+0x00816510u),
        (unsigned)*(volatile uint32_t *)(hero+0x10u),(unsigned)*(volatile uint32_t *)(hero+0x14u),
        (unsigned)*(volatile uint32_t *)(hero+0x18u));
    append_log(line);
    if(!strcmp(command,"snapshot")) {
        uintptr_t view=rc3_base+0x009D4B80u;
        snprintf(line,sizeof(line),
            "EMU TEST view: XYZ=%.4f,%.4f,%.4f angles=%.5f,%.5f,%.5f ammo47=%u ammo111=%u.\n",
            (double)*(volatile float *)(view+0x00u),(double)*(volatile float *)(view+0x04u),
            (double)*(volatile float *)(view+0x08u),(double)*(volatile float *)(view+0x10u),
            (double)*(volatile float *)(view+0x14u),(double)*(volatile float *)(view+0x18u),
            (unsigned)*(volatile uint32_t *)(rc3_base+0x00A0F900u+47u*4u),
            (unsigned)*(volatile uint32_t *)(rc3_base+0x00A0F900u+111u*4u));
        append_log(line);
    }
    for (i=0; i<arena_crate_count; ++i) {
        uintptr_t m=arena_crates[i].moby;
        snprintf(line,sizeof(line),"EMU TEST crate=%d class=%04X state=%u timer=%u pos=%08X,%08X,%08X flags=%04X.\n",
                 i,(unsigned)*(volatile uint16_t *)(m+0xAAu),(unsigned)arena_crates[i].state,
                 (unsigned)arena_crates[i].timer,(unsigned)*(volatile uint32_t *)(m+0x10u),
                 (unsigned)*(volatile uint32_t *)(m+0x14u),(unsigned)*(volatile uint32_t *)(m+0x18u),
                 (unsigned)*(volatile uint16_t *)(m+0x34u));
        append_log(line);
    }
}
