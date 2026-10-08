#include <psp2/ctrl.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/threadmgr.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <taihen.h>

/* PCSA00133 USA rc3.self only. */
#define RC3_TEXT_FILESZ 0x007F93C4u
#define RC3_TEXT_MEMSZ  0x007F93CCu
#define RC3_DATA_FILESZ 0x000AA754u
#define RC3_DATA_MEMSZ  0x0098724Cu

/* Native RC3 front-end menu.  These are offsets from the RX segment. */
#define MENU_TABLE_OFFSET       0x00221D84u
#define MENU_FRAME_SCALE_MOVW_OFFSET 0x00221C50u
#define MENU_FRAME_SCALE_MOVT_OFFSET 0x00221C5Cu
#define MENU_INIT_COUNT_OFFSET  0x00221E52u
#define MENU_LAYOUT_COUNT_OFFSET 0x00221E70u
#define MENU_TEXT_Y_PAD_MOVW_OFFSET 0x00221E8Au
#define MENU_TEXT_Y_PAD_MOVT_OFFSET 0x00221E8Eu
#define MENU_DIVIDER_COUNT_OFFSET 0x00221F78u
#define MENU_LAST_INDEX_OFFSET  0x00221FE0u
#define MENU_TOUCH_COUNT_OFFSET 0x00222090u
#define MENU_DOWN_COUNT_OFFSET  0x002220ACu
#define MENU_DRAW_COUNT_OFFSET  0x00222260u

#define MENU_TABLE_REF_0_MOVW 0x00221D84u
#define MENU_TABLE_REF_0_MOVT 0x00221D88u
#define MENU_TABLE_REF_1_MOVW 0x0022209Cu
#define MENU_TABLE_REF_1_MOVT 0x002220A4u
#define MENU_TABLE_REF_2_MOVW 0x002220D6u
#define MENU_TABLE_REF_2_MOVT 0x002220DEu
#define MENU_TABLE_REF_3_MOVW 0x0022211Au
#define MENU_TABLE_REF_3_MOVT 0x00222120u
#define MENU_TABLE_REF_4_MOVW 0x00222222u
#define MENU_TABLE_REF_4_MOVT 0x00222226u

/* The original three-record Vita table is in the RW segment. */
#define ORIGINAL_TABLE_DATA_OFFSET 0x0004D7A8u
#define FRAME_ORNAMENT_Y_DATA_OFFSET 0x0004D878u
#define DIVIDER_Y_DATA_OFFSET       0x0004D880u
#define SELECTOR_Y_DATA_OFFSET      0x0004D89Cu

#define CALLBACK_NEW_GAME_OFFSET 0x00221C0Cu
#define CALLBACK_LOAD_GAME_OFFSET 0x00221C14u
#define CALLBACK_OPTIONS_OFFSET  0x00221C34u

#define MENU_NATIVE_INIT_OFFSET    0x00221C48u
#define MENU_NATIVE_UPDATE_OFFSET  0x00221FCEu
#define MENU_NATIVE_CLEANUP_OFFSET 0x00222278u
#define MENU_NATIVE_NOOP_0_OFFSET  0x00222288u
#define MENU_NATIVE_NOOP_1_OFFSET  0x0022228Au
#ifdef RC3_LOBBY_TEST
#define SET_LEVEL_OFFSET                0x0034E35Cu
#define STATE39_NATIVE_UPDATE_OFFSET    0x001EFC2Eu
#define ASYNC_LEVEL_TRANSITION_OFFSET  0x001EA890u
#define LEVEL_UNLOAD_OFFSET             0x001EA086u
#define STATE16_NATIVE_UPDATE_OFFSET    0x001EE320u
#define NATIVE_UI_FRAME_OWNER_OFFSET    0x001DD576u
#define CAMERA_FRAME_OWNER_OFFSET       0x00124126u
#define PLAYER_UI_CONTEXTS_INIT_OFFSET  0x0023CCD2u
#define FRONTEND_MODE_SET_OFFSET        0x00101048u
#define GENERAL_GAME_INIT_OFFSET        0x00215AB8u
#define GENERAL_GAME_UPDATE_OFFSET      0x00215D6Cu
#define PLAYER_CONTROLLER_UPDATE_OFFSET 0x000BA9AEu
#define GAMEPLAY_FRAME_OWNER_OFFSET     0x001F1D80u
#define MOBY_DRAW_BUILDER_OFFSET        0x0017E73Au
#define RENDER_VIEW_SETUP_OFFSET         0x000DE94Cu
#define HERO_FRAME_OWNER_OFFSET          0x00124126u
#define HERO_STATE_TRANSITION_OFFSET     0x00141DA6u
#define HERO_CHECKPOINT_REQUEST_OFFSET   0x0011252Cu
#define HERO_SURFACE_POLICY_OFFSET       0x00111ED6u
#define HERO_AUXILIARY_UPDATE_OFFSET     0x0012068Cu
#define HERO_WEAPON_UPDATE_OFFSET        0x0011FE72u
#define CLASS_LOAD_OFFSET                0x0016E48Cu
#define HERO_EFFECT_UPDATE_OFFSET        0x0011B594u
#define HERO_ANIMATION_SET_OFFSET        0x0010F812u
#define NATIVE_WEAPON_ATTACH_OFFSET      0x00181316u
#define PARTICLE_OWNER_INIT_OFFSET       0x0017A2D6u
#define GENERIC_CHILD_MOBY_INIT_OFFSET   0x001AB2BCu
#define RANGER_FEET_INIT_OFFSET           0x002EAFFAu
#define COMMON_LEVEL_LOADER_OFFSET       0x0016F716u
#define FRONTEND_SPACESHIP_ASSEMBLY_OFFSET 0x001DFE56u
#define MOBY_DESTROY_OFFSET              0x00178AACu
#define ARENA_TRANSITION_OFFSET          0x001E6E46u

/* Internal calls made by the retained transition before control can reach
 * the common loader.  These hooks are installed only when Local Play Start
 * is pressed, after state 39 has completed. */
#define ARENA_STAGE_READY_OFFSET          0x001EA890u
#define ARENA_STAGE_DELAY_OFFSET          0x000E7236u
#define ARENA_STAGE_TASK_RESET_OFFSET     0x0002351Cu
#define ARENA_STAGE_FRONTEND_CLOSE_OFFSET 0x001DF6C4u
#define ARENA_STAGE_SCENE_CLOSE_OFFSET    0x001B964Eu
#define ARENA_STAGE_PREPARE_OFFSET        0x001EA402u
#define ARENA_STAGE_SESSION_OFFSET        0x001B239Eu
#define ARENA_STAGE_STATE_CLEAN_OFFSET    0x0017A356u
#define ARENA_STAGE_RENDER_RESET_OFFSET   0x000FBF6Eu
#define ARENA_STAGE_LEVEL_BIND_OFFSET     0x000B89F4u
#define ARENA_STAGE_CALLBACK_SETUP_OFFSET 0x001EA2FEu
#define ARENA_STAGE_FINALIZE_OFFSET       0x00200D10u
#define ARENA_STAGE_GPU_CLOSE_OFFSET      0x00200852u
#define ARENA_STAGE_GPU_WAIT_OFFSET       0x002007DAu
#define ARENA_STAGE_FRAME_CLOSE_OFFSET    0x000FC090u
#define ARENA_STAGE_FRAME_MODE_OFFSET     0x000FC0B6u
#define ARENA_STAGE_FRAME_SYNC_OFFSET     0x000FBFA8u
#define ARENA_STAGE_FRAME_FLUSH_OFFSET    0x000FBFAAu
#define ARENA_STAGE_LOAD_RESET_OFFSET     0x000E337Cu
#define ARENA_STAGE_SCENE_RESET_OFFSET    0x001BABECu
#define ARENA_STAGE_MP_INIT_OFFSET        0x001F0306u
#define ARENA_STAGE_MP_UPDATE_OFFSET      0x001F035Eu
#define ALLOCATOR_LIST_NEXT_OFFSET        0x0061FBE4u
#define PLAYER_POSITION_SETUP_OFFSET      0x000BBA4Eu
#define PLAYER_OBJECT_CALLBACK_OFFSET     0x00246EACu

/* Retained game-mode stack functions.  These were previously misidentified
 * as local-session roster helpers and must never be used to register players. */
#define RESET_GAME_MODE_OFFSET          0x001B22C0u
#define REQUEST_GAME_MODE_OFFSET        0x001B20E8u
#define MULTIPLAYER_STATE_GETTER_OFFSET 0x0002EDE0u

/* Surviving Vita ports of the PS3 multiplayer front-end path. */
#define MULTIPLAYER_MODE_STORE_0_OFFSET  0x000011CEu
#define MULTIPLAYER_MODE_STORE_1_OFFSET  0x000011D6u

/* RW offsets from the Vita data segment (runtime base 0x817FA000). */
#define FRONTEND_TRANSITION_DATA_OFFSET      0x003599D0u
#define FRONTEND_REQUEST_DATA_OFFSET         0x003599D4u
#define MAIN_CONTEXT_PTR_DATA_OFFSET         0x00001CA0u
#define TRANSITION_OWNER_SLOTS_DATA_OFFSET   0x00207D50u

#define CURRENT_LEVEL_OFFSET 0x00816464u
#define ACTIVE_PLAYER_COUNT_OFFSET 0x0081558Cu
#define GAME_MODE_STACK_DEPTH_OFFSET 0x00BAE0ACu
#define GAME_MODE_STACK_OFFSET       0x00BAE08Cu
#define LOCAL_PROFILE_OFFSET      0x00B539F4u
#define PRESENTATION_CURRENT_OFFSET 0x00B539F8u
#define PRESENTATION_PENDING_OFFSET 0x00816870u
#define FRONTEND_SCREEN_39_CALLBACKS_DATA_OFFSET 0x00046AF8u
#define MENU_SELECTION_DATA_OFFSET               0x0004D7D8u
/* First word in RW is the mode-0 frontend inactivity counter.  Retail sends
 * the frontend to attract/Press-Start after about 7209 inactive frames. */
#define FRONTEND_IDLE_COUNTER_DATA_OFFSET         0x00000004u

/* Retained native widget operations.  These are exact Vita counterparts of
 * the PS3 operations used by LobbyGUI and the title menu. */
#define NATIVE_UI_LOCALIZE_OFFSET        0x00103294u
#define NATIVE_UI_CREATE_CONTAINER_OFFSET 0x00689C68u
#define NATIVE_UI_CREATE_RECT_OFFSET     0x0020D3B2u
#define NATIVE_UI_CREATE_IMAGE_OFFSET    0x0020D1DCu
#define NATIVE_UI_CREATE_OUTLINE_OFFSET  0x0020D476u
#define NATIVE_UI_SET_MATERIAL_OFFSET    0x0020BD04u
#define NATIVE_UI_CREATE_TEXT_OFFSET     0x0020D27Cu
#define NATIVE_UI_ADD_CHILD_OFFSET       0x0020C76Cu
#define NATIVE_UI_ATTACH_GROUP_OFFSET    0x0020C4D2u
#define NATIVE_UI_DESTROY_GROUP_OFFSET   0x0020C6C6u
#define NATIVE_UI_SET_VISIBLE_OFFSET     0x0020B620u
#define NATIVE_UI_SET_POSITION_OFFSET    0x0020B03Au
#define NATIVE_UI_SET_SCALE_OFFSET       0x0020CA76u
#define NATIVE_UI_SET_ANCHOR_OFFSET      0x0020CB2Au
#define NATIVE_UI_SET_COLOR_OFFSET       0x0020BC50u
#define NATIVE_UI_SET_MODE_OFFSET        0x0020D0E8u
#define NATIVE_UI_SOUND_OFFSET           0x001DEFB4u
#define NATIVE_UI_PULSE_ADVANCE_OFFSET   0x00219BC8u
#define NATIVE_UI_PULSE_APPLY_OFFSET     0x00219B9Eu
#define NATIVE_UI_PHASE_END_OFFSET       0x000E6524u
#define NATIVE_UI_PHASE_BEGIN_OFFSET     0x000E6526u
#define MP_LOADING_BACKDROP_OFFSET       0x001F0C84u
#define MP_LOADING_SCROLL_A_OFFSET       0x0084178Cu
#define MP_LOADING_TILE_WIDTH_OFFSET     0x00FBCC2Cu
#define MP_LOADING_SCROLL_B_OFFSET       0x00FBCC38u

/* Retained multiplayer streamed-music owner functions.  Vita kept the
 * complete engine but removed the LobbyGUI caller which selected and pumped
 * its stream. */
#define MP_MUSIC_SELECT_OFFSET           0x001B942Eu
#define MP_MUSIC_GATE_RESET_OFFSET       0x001B9710u
#define MP_MUSIC_ENABLE_OFFSET           0x001B9742u
#define MP_MUSIC_SERVICE_OFFSET          0x001BA554u
#define MP_MUSIC_SHUTDOWN_OFFSET         0x001B964Eu

/* Retained rich multiplayer loading presentation. */
#define MP_LOADING_INIT_OFFSET           0x001F0306u
#define MP_LOADING_STATE_OFFSET          0x00FBBF70u
#define MP_LOADING_WEAPONS_OFFSET        0x00FBCBFCu
#define MP_LOADING_HELP_ID_OFFSET        0x00FBCBF4u
#define MP_LOADING_HELP_TEXT_OFFSET      0x00FBCA71u
#define MP_LOADING_HELP_TEXT_CAPACITY    0x183u

/* The retained campaign Hero constructor adds Clank and a movement pack.
 * Multiplayer Ratchet must skip that companion branch while retaining the
 * rest of the native Hero construction path. */
#define HERO_COMPANION_BRANCH_OFFSET     0x00120050u

#define GAME_CAMERA_TABLE_OFFSET         0x009E0910u
#define GAME_CAMERA_COUNT_OFFSET         0x009E0914u
#define MOBY_ARRAY_BEGIN_OFFSET          0x00B8F2A0u
#define MOBY_ARRAY_END_OFFSET            0x00B8F2A4u

/* Bounded trace points resolved by the consolidated PS3/Vita audit. */
#define STATE39_LEVEL_BUILDER_OFFSET      0x0016CCD8u
#define STATE39_ASYNC_COMPLETE_OFFSET     0x00175F0Au
#define FRONTEND_VIEW_BIND_OFFSET         0x002009AEu
#define FRONTEND_SCENE_SUBMIT_0_OFFSET    0x0023CDE8u
#define FRONTEND_SCENE_SUBMIT_1_OFFSET    0x0023CE18u
#define FRONTEND_SCENE_SUBMIT_2_OFFSET    0x0023CE00u
#define FRONTEND_SCENE_QUEUE_EARLY_OFFSET 0x00085EC8u
#define FRONTEND_SCENE_QUEUE_LATE_OFFSET  0x00085EE4u
#define MP_LOADING_COMPOSITE_OFFSET       0x001F1896u
#define GADGET_DAMAGE_OFFSET              0x002F1DB4u
#define MOBY_HEALTH_GETTER_OFFSET         0x000D4A08u
#endif

#define TEXT_LOAD_GAME            0x014Cu
#define TEXT_NEW_GAME             0x014Eu
#define TEXT_MULTIPLAYER          0x11E6u
#define TEXT_MULTIPLAYER_TUTORIAL 0x169Cu
#define TEXT_OPTIONS              0x0107u

typedef void (*MenuCallback)(void);
typedef void (*SetLevelFn)(int level);

typedef struct MenuRecord {
    uint16_t widget_id;
    uint16_t group_id;
    uint32_t text_id;
    uint32_t enabled;
    MenuCallback callback;
} MenuRecord;

typedef char MenuRecordMustBe16Bytes[(sizeof(MenuRecord) == 16) ? 1 : -1];

static const uint8_t expected_original_table[48] = {
    0x0C, 0x00, 0x0D, 0x00, 0x4C, 0x01, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x15, 0x1C, 0x22, 0x81,
    0x0D, 0x00, 0x0D, 0x00, 0x4E, 0x01, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x0D, 0x1C, 0x22, 0x81,
    0x10, 0x00, 0x0D, 0x00, 0x07, 0x01, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x35, 0x1C, 0x22, 0x81
};

typedef struct CodePatch {
    uint32_t offset;
    uint8_t size;
    uint8_t expected[4];
    uint8_t replacement[4];
} CodePatch;

static uintptr_t rc3_base;
static uintptr_t rc3_data_base;
static MenuRecord restored_menu[5] __attribute__((aligned(4)));
static SceUID injections[40];
static int injection_count;

#ifdef RC3_LOBBY_TEST
static SceUID rc3_modid = -1;
static tai_hook_ref_t title_update_ref;
static SceUID title_update_hook_uid = -1;
static tai_hook_ref_t state39_update_ref;
static SceUID state39_update_hook_uid = -1;
static tai_hook_ref_t async_level_transition_ref;
static SceUID async_level_transition_hook_uid = -1;
static tai_hook_ref_t state39_unload_ref;
static SceUID state39_unload_hook_uid = -1;
static tai_hook_ref_t nano_particle_allocator_ref,nano_moby_destroy_ref;
static SceUID nano_particle_allocator_uid=-1,nano_moby_destroy_uid=-1;
static tai_hook_ref_t state39_level_builder_ref;
static SceUID state39_level_builder_hook_uid = -1;
static tai_hook_ref_t state39_async_complete_ref;
static SceUID state39_async_complete_hook_uid = -1;
static tai_hook_ref_t frontend_view_bind_ref;
static SceUID frontend_view_bind_hook_uid = -1;
static tai_hook_ref_t frontend_scene_submit_refs[3];
static SceUID frontend_scene_submit_hook_uids[3] = { -1, -1, -1 };
static tai_hook_ref_t frontend_scene_queue_refs[2];
static SceUID frontend_scene_queue_hook_uids[2] = { -1, -1 };
static tai_hook_ref_t state16_update_ref;
static SceUID state16_update_hook_uid = -1;
static tai_hook_ref_t native_ui_frame_owner_ref;
static SceUID native_ui_frame_owner_hook_uid = -1;
static tai_hook_ref_t native_ui_phase_begin_ref;
static SceUID native_ui_phase_begin_hook_uid = -1;
static tai_hook_ref_t general_game_init_ref;
static SceUID general_game_init_hook_uid = -1;
static tai_hook_ref_t general_game_update_ref;
static SceUID general_game_update_hook_uid = -1;
static tai_hook_ref_t player_controller_update_ref;
static SceUID player_controller_update_hook_uid = -1;
static tai_hook_ref_t gameplay_frame_owner_ref;
static SceUID gameplay_frame_owner_hook_uid = -1;
static tai_hook_ref_t moby_draw_builder_ref;
static SceUID moby_draw_builder_hook_uid = -1;
static tai_hook_ref_t render_view_setup_ref;
static SceUID render_view_setup_hook_uid = -1;
static tai_hook_ref_t hero_auxiliary_update_ref;
static SceUID hero_auxiliary_update_hook_uid = -1;
static tai_hook_ref_t hero_effect_update_ref;
static SceUID hero_effect_update_hook_uid = -1;
static tai_hook_ref_t hero_state_transition_ref;
static SceUID hero_state_transition_hook_uid = -1;
static tai_hook_ref_t hero_checkpoint_request_ref;
static SceUID hero_checkpoint_request_hook_uid = -1;
static unsigned int hero_checkpoint_request_logs;
static tai_hook_ref_t hero_surface_policy_ref;
static SceUID hero_surface_policy_hook_uid = -1;
static unsigned int hero_surface_policy_logs,hero_death_normalize_logs;
static tai_hook_ref_t hero_animation_set_ref;
static SceUID hero_animation_set_hook_uid = -1;
static tai_hook_ref_t native_weapon_attach_ref;
static SceUID native_weapon_attach_hook_uid = -1;
static tai_hook_ref_t particle_owner_init_ref;
static SceUID particle_owner_init_hook_uid = -1;
static tai_hook_ref_t common_level_loader_ref;
static SceUID common_level_loader_hook_uid = -1;
static tai_hook_ref_t frontend_spaceship_assembly_ref;
static SceUID frontend_spaceship_assembly_hook_uid = -1;
static tai_hook_ref_t arena_transition_ref;
static SceUID arena_transition_hook_uid = -1;
static tai_hook_ref_t allocator_list_next_ref;
static SceUID allocator_list_next_hook_uid = -1;
static tai_hook_ref_t player_position_setup_ref;
static SceUID player_position_setup_hook_uid = -1;
static tai_hook_ref_t player_object_callback_ref;
static SceUID player_object_callback_hook_uid = -1;
static volatile int arena_pre_slot_owner_bind_active;
static unsigned int player_object_missing_mask;
enum { ARENA_STAGE_COUNT = 14 };
static tai_hook_ref_t arena_stage_refs[ARENA_STAGE_COUNT];
static SceUID arena_stage_hook_uids[ARENA_STAGE_COUNT] = {
    -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1
};
static volatile int arena_stage_trace_active;
static int arena_last_mp_update_state = -999;
static int arena_last_mp_update_result = -999;
static volatile int arena_gate_override_active;
static int arena_gate_hero_positioned;
static int arena_post_slot_hero_positioned;
static int arena_game_update_calls;
static int arena_hero_frame_calls;
static volatile int arena_hero_frame_active;
static int arena_hero_auxiliary_skip_logged;
static int arena_hero_effect_skip_logged;
static int player_controller_update_calls;
static int arena_frame_owner_calls;
static int arena_player_sync_calls;
static int arena_final_record_seeded;
static int arena_camera_anchor_seeded;
static int arena_music_started;
static unsigned int arena_music_service_calls;
static int arena_loading_snapshot_populated;
static tai_hook_ref_t arena_loading_init_ref;
static SceUID arena_loading_init_hook_uid = -1;
static tai_hook_ref_t arena_loading_composite_ref;
static SceUID arena_loading_composite_hook_uid = -1;
static tai_hook_ref_t gadget_damage_ref;
static SceUID gadget_damage_hook_uid = -1;
static unsigned int state39_builder_trace_count;
static unsigned int state39_complete_trace_count;
static unsigned int state39_view_trace_count;
static unsigned int state39_scene_submit_counts[3];
static unsigned int state39_scene_queue_counts[2];
static unsigned int state39_resource_trace_count;
static unsigned int state39_resource_ready_frames;
static int state39_world_loader_requested;
static int state39_suppress_single_player_stages;
static uintptr_t state39_saved_camera_table;
static unsigned int state39_saved_camera_count;
static int state39_spaceship_suppression_logged;
static uint8_t state39_saved_world_build_gate;
static int state39_world_build_gate_forced;
static unsigned int arena_loading_composite_calls;
static unsigned int arena_damage_trace_calls;
enum ArenaMatchPhase {
    ARENA_PHASE_FRONTEND = 0,
    ARENA_PHASE_LEVEL_READY,
    ARENA_PHASE_OWNER_BOUND,
    ARENA_PHASE_RUNNING,
    ARENA_PHASE_ENDING
};
static volatile int arena_match_phase;
static int arena_wrench_preflight_attempted;
static int arena_wrench_class_ready;
static uintptr_t arena_wrench_visual;
static int arena_wrench_visual_attempted;
static unsigned int arena_wrench_render_guard_logs;
/* Hardware calibration of the converted 0x18AB held visual: L+SELECT steps
 * through the 24 axis-aligned local rotations applied on top of the joint-14
 * frame, R+SELECT steps the forced animation (1, 0, 2, 3, unforced). */
/* v89 hardware result on joint 14: orientation 21 with anim 2 looked right,
 * but joint 14 is the MP skin's left hand.  L+R+SELECT steps the joint.
 * v90 joint dump (hero-local, +x forward, +y left): 14=(.27,-.02,.78),
 * 29=(.19,-.35,.62), 42=(.24,.12,.70).  Class byte +0x08 reads 86 but joint
 * 45 faulted inside 0x810B6B0A, so cycling stays within verified 0..44. */
#define ARENA_WRENCH_SAFE_JOINTS 45u
/* Hardware-calibrated (v93): identity on joint 29 matches the swing pose. */
static volatile unsigned int arena_wrench_orient_index = 0u;
/* Grip offset along the wrench's own normalized axes, applied after the
 * per-frame joint attach.  SELECT held + D-pad left/right = X, L/R = Y,
 * up/down = Z (0.01 steps). */
static volatile int arena_wrench_offset[3] = { -4, 9, 0 };
static volatile unsigned int arena_gun_orient_index = 0u;
static volatile int arena_gun_offset[3] = { 0, 0, 0 };
static uintptr_t arena_gun_visual_last;
static unsigned int arena_gun_visual_frames;
static int arena_gun_throw_state_logged;
static int arena_gun_fire_anim_logged;
static unsigned int arena_crouch_throw_frames;
static unsigned int arena_default_gun_frames;
static int arena_default_gun_done;
/* PS3 MP N60 definition 0xC571A0+0x1E, used by player spawn 0x378CC8. */
#define ARENA_NATIVE_GUN_CAPACITY 500u
static uintptr_t arena_native_gun_capacity_slot;
static uint16_t arena_native_gun_saved_capacity;
static int arena_native_gun_capacity_failed;
static int arena_anim_seek_guard_logged;
static int arena_look_hold_logged;
/* First-person look diagnostic: snapshot of the fixed Hero state block
 * taken on entering state 1/29, diffed after a fixed number of frames so
 * campaign and arena look/aim writers can be compared. */
#define FP_DIAG_BASE_OFFSET 0x00A0CEB0u
#define FP_DIAG_WORDS       (0x2A00u / 4u)
static uint32_t fp_diag_snapshot[FP_DIAG_WORDS];
static uint32_t fp_diag_view_snapshot[16];
static int fp_diag_frames = -1;
static int fp_diag_reports;
static void fp_look_diagnostic_frame(void);
/* Game-mode callbacks chosen by the level setup 0x8100226E from ctx+0xC8.
 * SP: get F495 0x81002F57, set F495 0x81002F6D.  MP: 0x81002F51 (return 0)
 * and 0x81002F55 (no-op).  The type-4 camera update 0x810CEE94 calls the
 * setter while the camera is settled, and 0x8110CEEA only switches E560 to
 * first person (2) for control mode 0 in states 1/29 when F495 is set. */
#define GAME_MODE_GET_F495_PTR_OFFSET 0x008FC514u
#define GAME_MODE_SET_F495_PTR_OFFSET 0x008FC518u
static uint32_t arena_saved_f495_getter;
static uint32_t arena_saved_f495_setter;
static int arena_f495_callbacks_applied;
/* v113: MP selects 0x81002F89 (returns 0) for the wrench-hit callback at
 * 0x818FC510; SP uses 0x81002F7B (gadget == 9).  0x811A871C consults it at
 * 0x811A8C6C to aim the wrench knockback away from the hero. */
#define GAME_MODE_WRENCH_HIT_PTR_OFFSET 0x008FC510u
#define DAMAGE_QUERY_OFFSET             0x001A871Cu
static uint32_t arena_saved_wrench_hit;
static int arena_wrench_hit_applied;
static tai_hook_ref_t arena_wrench_pose_ref;
static SceUID arena_wrench_pose_uid = -1;
static unsigned int arena_wrench_pose_logs;
static tai_hook_ref_t damage_query_ref;
static SceUID damage_query_hook_uid = -1;
static int damage_diag_frames;
enum { DAMAGE_DIAG_CLASSES = 48 };
static struct { int16_t oclass; uint32_t calls; uint32_t hits; } damage_diag[DAMAGE_DIAG_CLASSES];
static int damage_diag_count;
static void arena_moby_census(void);
/* v115: plugin-owned crate adapter.  Vita registers weapon crates
 * 0x1ABA..0x1AC1/0x1B09 and health crate 0x1AF2 with the bx-lr stub
 * 0x814EC94F.  PS3 0x0073BA18 state 1 polls hit events with 0x00208DBC,
 * whose exact Vita twin is 0x81189B0A(moby, mask, keep). */
#define GET_HIT_EVENT_OFFSET 0x00189B0Au
/* Vita twins of the PS3 crate helpers: 0x814ECA68 = crate break effect
 * 0x0073A828 (break sound via 0x811DEDC4, particles 0x811BE5EA, debris
 * 0x811A3532); 0x8118189C = moby set-state 0x001FF9E8. */
#define CRATE_BREAK_EFFECT_OFFSET 0x004ECA68u
#define MOBY_SET_STATE_OFFSET     0x0018189Cu
/* Vita twin of PS3 0x0027D754: play class sound (index, flags, moby). */
#define MOBY_PLAY_CLASS_SOUND_OFFSET 0x001DEDC4u
enum { ARENA_CRATE_MAX = 32 };
static struct {
    uintptr_t moby;
    uint8_t state;           /* 1 available, 4 dropped, 2 consumed, 6 disabled */
    uint16_t saved_flags;
    uint32_t saved_98;
    uint32_t respawn_frames;
    uint32_t timer;          /* native frame at consumption, not at the hit */
} arena_crates[ARENA_CRATE_MAX];
static int arena_crate_count = -1;
static void arena_crate_service(void);
static int arena_health_pickup_frame(int index,uintptr_t moby,uintptr_t pvar);
static int arena_weapon_pickup_frame(int index,uintptr_t moby,uintptr_t pvar);
static int arena_pickups_begin_frame(void);
static void arena_pad_service(void);
static int arena_pickup_crate_reset(int index,uintptr_t moby,uintptr_t pvar);
static void arena_pickups_release(void);
static void arena_nano_particles_allocated(uintptr_t particle);
static void arena_nano_particles_before_destroy(uintptr_t moby);
static void arena_nano_particles_release(void);
static void arena_nano_particles_enable(int ready);
/* v121: UI frame 0x81215D6C skips the campaign weapon/ammo HUD feed
 * (0x812112B4 quick-select, 0x81211300 ammo, 0x812115DC gadget, 0x81211762)
 * with `bne.w` at 0x81215DA8 when main_context+0xC8 is set.  NOP that one
 * branch while an arena is live; released at level load/module stop. */
#define ARENA_HUD_SKIP_BRANCH_OFFSET 0x00215DA8u
static SceUID arena_hud_patch = -1;
static int arena_hud_gate_logged;
static int arena_hud_queue_attempted;
static unsigned int hud_probe_frames;
static int hud_probe_level = -2;
static void install_arena_hud_patch(void);
static void release_arena_hud_patch(void);
static void log_arena_hud_gates(void);
static void arena_hud_registration_service(void);
static void native_hud_registration_probe(void);
#define ARENA_WRENCH_OFFSET_STEP 0.01f
/* Hardware-identified (v93 preview): MP skin channel 0x3C is the
 * wrench-held idle.  RPCS3 shows PS3 MP keeps the wrench drawn after Square
 * until Circle fires or a weapon is selected, so the remap follows that. */
#define ARENA_WRENCH_IDLE_ANIM 0x3C
#define ARENA_WRENCH_WALK_ANIM 0x3B
#define ARENA_WRENCH_RUN_ANIM 0x44
/* Vita wrench trail compares SP Hyperstrike anim 0x28; MP skin uses 0x27
 * (PS3 trail routine 0x626E08).  Patched only while the arena is live. */
#define ARENA_TRAIL_CMP_A_OFFSET 0x00557206u
#define ARENA_TRAIL_CMP_B_OFFSET 0x00557394u
#define ARENA_TRAIL_ARM_OFFSET 0x005591D8u
static SceUID arena_trail_patch[3] = {-1, -1, -1};
/* Campaign gadget stream (0x81A03980) copies held weapon models out of the
 * resident global gadgets.ps3 image.  Its request (0x8116E48C) and register
 * (0x8116E2F8) routines return early when main_context+0xC8 is set; both
 * gates are removed only while the arena is live. */
#define ARENA_GSTREAM_OFFSET 0x00A03980u
#define ARENA_GSTREAM_REQUEST_OFFSET 0x0016E48Cu
#define ARENA_GSTREAM_REQUEST_GATE 0x0016E4A2u
#define ARENA_GSTREAM_REGISTER_GATE 0x0016E310u
#define ARENA_GADGET_ARM_MODE_STORE 0x120042
#define ARENA_NATIVE_GUN_GADGET 47u
#define ARENA_NATIVE_GUN_CLASS 0x18BEu
#define ARENA_NATIVE_GUN_SHOT_CLASS 0x1851u
static SceUID arena_gstream_patch[3] = {-1, -1, -1};
static const int arena_wrench_idle_remap = 1;
static volatile unsigned int arena_wrench_anim_mode = 2u;
static volatile unsigned int arena_wrench_joint = 29u;
/* PS3 MP starts gun-held; the wrench only appears once Square selects it. */
static volatile int arena_wrench_selected;
/* Native 0x0047 animation mirrored onto the 0x18AB visual during attacks
 * (Vita 0x81146638 / PS3 0x370D48 play wrench anim 10 for Hyperstrike). */
static unsigned int arena_wrench_native_anim_last = 0xFFu;
static int arena_wrench_hero_state_last = -1;
static int arena_wrench_mirror_active;
static unsigned int arena_wrench_mirror_logs;
static uint16_t arena_anim_seen[48];
static unsigned int arena_anim_seen_count;
/* Upper-body animation layers (Vita 0x81179C40 alloc, pool 0x81B81880,
 * 24 x 0x40, chained from moby+0x50; +0 joint, +8 weight, +0x23 anim,
 * +0x34 fade-out).  L+R+SELECT toggles zeroing every Hero layer weight to
 * test whether the gun-hold arms come from a layer or from the base anim. */
static volatile int arena_layer_mute;
/* Base-animation preview: L+R+SELECT steps +1, R+SELECT steps +10 through the
 * Hero class channels (wrapping to off = -1); every arena SetAnim request is
 * replaced with the preview index so the MP skin's stances can be identified. */
static volatile int arena_anim_preview = -1;
static volatile int arena_anim_preview_pending;
static uint32_t arena_layer_signature;
static unsigned int arena_layer_log_count;
static int arena_layer_log_countdown;
static volatile float arena_controller_position[4];
static volatile int arena_controller_position_valid;
static int arena_visibility_repair_logged;
static int arena_free_camera_initialized;
static float arena_free_camera_position[4];
static float arena_free_camera_seed[4];
static float arena_free_camera_seed_forward[3];
static float arena_free_camera_seed_right[3];
static float arena_free_camera_seed_up[3];
static int arena_free_camera_seed_valid;
static float arena_free_camera_forward[3];
static float arena_free_camera_right[3];
static float arena_free_camera_up[3];
static int arena_free_camera_log_calls;
static int arena_free_camera_input_logged;
static int arena_free_camera_enabled;
static int arena_native_view_reseed_pending;
static uint32_t arena_free_camera_previous_buttons;
static uint64_t arena_free_camera_last_timestamp;
static uint32_t arena_weapon_diag_previous_buttons;
static uint64_t arena_weapon_diag_last_timestamp;
static int arena_system_bindings_logged;
static int arena_player_owner_probe_logged;
static int arena_teleport_latched;
static unsigned int arena_teleport_count;
static uint32_t arena_teleport_previous_buttons;
static uint64_t arena_teleport_last_timestamp;
static volatile int arena_teleport_pending;
static float arena_teleport_target[4];
enum ArenaRespawnPhase {
    ARENA_RESPAWN_ALIVE = 0,
    ARENA_RESPAWN_DEATH_WAIT,
    ARENA_RESPAWN_RELOCATE,
    ARENA_RESPAWN_RECOVERING
};
static volatile int arena_respawn_phase;
static unsigned int arena_respawn_deadline_frame;
static unsigned int arena_respawn_count;
static unsigned int arena_respawn_duration_frames;
static uint32_t arena_respawn_previous_buttons;
static int arena_respawn_input_quarantine;
static int arena_respawn_relocation_transition;
static int arena_respawn_selected_node=-1,arena_respawn_selected_base=-1;
static unsigned int arena_respawn_select_deadline,arena_respawn_select_logs;
static unsigned int arena_respawn_recovery_frames;
static float arena_respawn_orientation[4];
static int arena_respawn_orientation_valid;
static unsigned int arena_start_ground_frames;
static float arena_start_ground_candidate[3];
static int arena_ranger_init_done;
static int arena_pack_state_corrected_logged;
static int arena_pack_state_audit_logged;
static int arena_last_hero_transition_state = -1;
static unsigned int arena_hero_transition_log_count;
static unsigned int arena_native_weapon_attach_calls;
static int arena_native_wrench_attach_logged;
static unsigned int arena_particle_owner_rejects;
static unsigned int arena_animation_rejects;
static unsigned int arena_animation_trace_calls;
static void general_game_update_hook(int view);
static void player_controller_update_hook(uintptr_t record);
static void gameplay_frame_owner_hook(void);
static int moby_draw_builder_hook(uintptr_t start, uintptr_t output,
                                  unsigned int count);
static void render_view_setup_hook(void);
static void hero_auxiliary_update_hook(void);
static void hero_effect_update_hook(void);
static void hero_state_transition_hook(int state, int restart);
static void hero_checkpoint_request_hook(void);
static void hero_surface_policy_hook(void);
static void hero_animation_set_hook(int animation, int blend, float rate);
static void native_weapon_attach_hook(uintptr_t object, int a1, int a2,
                                      int a3);
static void particle_owner_init_hook(uintptr_t object, int index,
                                     uintptr_t particle);
static int arena_loading_init_hook(void);
static void arena_loading_composite_hook(void);
static int gadget_damage_hook(uintptr_t target, int gadget_id,
                              uintptr_t source);
static void seed_arena_camera_anchor(uintptr_t hero);
static void update_arena_respawn(uintptr_t hero);
static int arena_start_position_valid;
static int arena_kill_z_captured;
static int arena_kill_z_lowered;
static void ensure_arena_wrench_visual(uintptr_t hero, uintptr_t weapon);
static void cycle_arena_wrench_calibration(uint32_t buttons,
                                           uint32_t pressed);
/* Keep the next crash dump free of transition-hook side effects.  This is a
 * runtime flag (rather than compiling the hooks out) so the same source keeps
 * the established tracing machinery ready for the following diagnostic. */
static int arena_clean_core_control = 1;
static int allocator_bad_link_seen;
static volatile int lobby_menu_pending;
static volatile int local_menu_pending;
static volatile int title_menu_pending;
static volatile int state39_request_pending;
static volatile int state39_handoff_armed;
static volatile int state39_update_seen;
static volatile int state39_completion_seen;
static volatile int state39_async_bypass_logged;
static volatile int state39_controller_started;
static volatile int state39_activation_frames;
static volatile int state39_arena_launch_pending;
static volatile int state39_marker_restore_attempted;
static volatile int lobby_scene_ready;
static volatile int lobby_reopen_pending;
static volatile int arena_target_level = 44;
static volatile int lobby_menu_active;
static volatile int lobby_screen;
static void arena_transition_hook(void);
static int arena_pause_blocks_input(void);
static int arena_weapon_select_blocks_input(void);
static int arena_local_ui_blocks_input(void);
static void arena_weapon_select_frame(void);
static void arena_weapon_select_release(void);
static void arena_pause_frame(void);
static void arena_pause_release(void);
static void arena_health_hud_frame(void);
static void arena_health_hud_release(void);
static void arena_minimap_frame(void);
static void arena_minimap_release(void);
static int arena_minimap_blocks_input(void);
static int arena_siege_pointer(uintptr_t pointer,unsigned int bytes);
static void arena_siege_hud_service(void);
static void arena_siege_hud_release(void);
static void arena_objectives_service(void);
static void arena_objectives_release(void);
static void arena_nodes_service(void);
static void arena_nodes_release(void);
static int arena_node_team(unsigned int slot);
static int arena_minimap_project(uintptr_t moby,float *x,float *y);
static int arena_minimap_lights(uintptr_t out[2]);
static int arena_nodes_owner_valid(uintptr_t *state_out,uintptr_t *hero_out);
static int arena_nodes_wrench_visual(uintptr_t hero,uintptr_t weapon,uintptr_t visual);
static void arena_nodes_after_hero(int owned_at_entry);
static int arena_vehicle_active(void);
static int arena_vehicle_near_interaction(uintptr_t hero);
static void arena_vehicles_service(void);
static void arena_vehicles_release(void);
static int arena_turret_active(void);
static int arena_turret_near_interaction(uintptr_t hero);
static int arena_turret_owner_valid(uintptr_t *state,uintptr_t *hero);
static void arena_turrets_service(void);
static void arena_turrets_release(void);
static void arena_traversal_before(uintptr_t record);
static void arena_traversal_after(void);
static void arena_traversal_weapon_stage(void);
static int arena_traversal_blocks_gun_fallback(void);
static int arena_traversal_equipment_pending(void);
static void arena_traversal_release(void);
static void arena_no_pack_service(void);
static void arena_no_pack_release(void);
static void request_state39_scene(void);
static volatile int arena_pause_return_to_create;

#endif

static void initialize_restored_table(void);
static void append_log(const char *message);

#ifdef RC3_LOBBY_TEST
static SceUID lobby_worker = -1;
static volatile int lobby_worker_running;
static volatile int lobby_ui_active;
static int lobby_camera_owner_logged;
static volatile int lobby_ui_selected;
static volatile int lobby_ui_screen;
static volatile int lobby_native_rebuild_pending;
static volatile int lobby_native_cleanup_pending;
static volatile int lobby_native_style_pending;
static volatile int lobby_input_quarantine;
static int lobby_native_built;
static int lobby_idle_watchdog_suppressed_logged;
static int lobby_music_started;
static unsigned int lobby_scene_sample_frames;
static unsigned int lobby_scene_sample_count;
static int lobby_panorama_draw_logged;
static int lobby_panorama_scroll_ready;
static float lobby_panorama_scroll_phase;
static int lobby_panorama_drawn_this_frame;
static unsigned int lobby_text_pulse_frame;
static unsigned int local_team_index;
static unsigned int local_skin_index;
static int lobby_profiles_launch_flow;
static int arena_setup_weapon_enabled(unsigned int gadget);
static int arena_setup_modals_active(void);
static void arena_setup_modals_reset(void);
static void arena_setup_modals_open(int modal);
static int arena_setup_modals_input(uint32_t pressed);
static int arena_setup_modals_style(void);
static int arena_setup_modals_rebuild(void);

enum {
    LOBBY_GUI_SCREEN_PROFILES = 0x00,
    LOBBY_GUI_SCREEN_RULES = 0x15,
    LOBBY_GUI_SCREEN_STAGING = 0x17,
    LOBBY_GUI_SCREEN_MAIN = 0x18,
    LOBBY_GUI_SCREEN_PROFILE_EDITOR = 0x1D
};

enum {
    LOBBY_GUI_SELECTOR_BACK = 0x2C,
    LOBBY_GUI_SELECTOR_NONE = 0x2D,
    LOBBY_GUI_STACK_CAPACITY = 8
};

typedef struct LobbyGUIManagerLite {
    int active_stack[LOBBY_GUI_STACK_CAPACITY];
    int normal_top;
    int popup_top;
    int transition;
    int requested_push;
    int requested_replacement;
    int requested_popup;
} LobbyGUIManagerLite;

static LobbyGUIManagerLite lobby_manager;
static int enforce_multiplayer_context(void);

static int lobby_screen_item_count(int screen) {
    switch (screen) {
    case LOBBY_GUI_SCREEN_RULES:
        return 5;
    case LOBBY_GUI_SCREEN_PROFILES:
        return 1;
    case LOBBY_GUI_SCREEN_PROFILE_EDITOR:
        return 6;
    case LOBBY_GUI_SCREEN_STAGING:
        /* Retail Staging focus is permanently owned by START.  JOIN rows
         * reflect additional controllers; they are not menu selections. */
        return 1;
    case LOBBY_GUI_SCREEN_MAIN:
    default:
        return 4;
    }
}

static void lobby_manager_enter(int screen, int selected) {
    char line[112];
    lobby_ui_screen = screen;
    lobby_ui_selected = selected;
    lobby_text_pulse_frame = 0;
    lobby_manager.transition = 0;
    lobby_manager.requested_push = LOBBY_GUI_SELECTOR_NONE;
    lobby_manager.requested_replacement = LOBBY_GUI_SELECTOR_NONE;
    lobby_manager.requested_popup = LOBBY_GUI_SELECTOR_NONE;
    lobby_native_rebuild_pending = 1;
    snprintf(line, sizeof(line),
             "LobbyGUI manager: entered screen 0x%02X at stack depth %d.\n",
             screen, lobby_manager.normal_top + 1);
    append_log(line);
}

static void lobby_manager_reset(void) {
    memset(&lobby_manager, 0, sizeof(lobby_manager));
    lobby_manager.normal_top = 0;
    lobby_manager.popup_top = -1;
    lobby_manager.active_stack[0] = LOBBY_GUI_SCREEN_MAIN;
    lobby_profiles_launch_flow = 0;
    lobby_input_quarantine = 1;
    if (arena_pause_return_to_create) {
        arena_pause_return_to_create = 0;
        lobby_manager.active_stack[0] = LOBBY_GUI_SCREEN_RULES;
        lobby_manager_enter(LOBBY_GUI_SCREEN_RULES, 0);
        append_log("Arena return: fresh Create Game screen 0x15 entered.\n");
    } else {
        lobby_manager_enter(LOBBY_GUI_SCREEN_MAIN, 0);
    }
}

static void lobby_manager_push(int screen) {
    lobby_manager.requested_push = screen;
    lobby_manager.transition = 1;
    if (lobby_manager.normal_top + 1 >= LOBBY_GUI_STACK_CAPACITY) {
        append_log("LobbyGUI manager: screen push rejected; stack full.\n");
        lobby_manager.transition = 0;
        lobby_manager.requested_push = LOBBY_GUI_SELECTOR_NONE;
        return;
    }
    ++lobby_manager.normal_top;
    lobby_manager.active_stack[lobby_manager.normal_top] = screen;
    lobby_manager_enter(screen, 0);
}

static int lobby_manager_back(void) {
    int screen;
    lobby_manager.requested_push = LOBBY_GUI_SELECTOR_BACK;
    lobby_manager.transition = 1;
    if (lobby_manager.normal_top <= 0) {
        lobby_manager.transition = 0;
        return 0;
    }
    --lobby_manager.normal_top;
    screen = lobby_manager.active_stack[lobby_manager.normal_top];
    lobby_manager_enter(screen,
                        screen == LOBBY_GUI_SCREEN_MAIN ? 1 : 0);
    return 1;
}

/* Presentation namespaces are part of the retained Vita object/resource
 * lookup contract.  Using the old plugin-private 0x006C namespace caused
 * valid logical IDs to resolve to unrelated HUD images. */
static int lobby_native_namespace = 0x00380000;
#define LOBBY_NATIVE_PANEL_ID         (lobby_native_namespace + 0x0028)
#define LOBBY_NATIVE_GROUP_ID         (lobby_native_namespace)
#define LOBBY_NATIVE_ROOT_ID          (lobby_native_namespace + 0x000B)
#define LOBBY_NATIVE_MENU_ROOT_ID     (lobby_native_namespace + 0x0025)
#define LOBBY_NATIVE_DIVIDER_ROOT_ID  (lobby_native_namespace + 0x0026)
#define LOBBY_NATIVE_BORDER_ROOT_ID   (lobby_native_namespace + 0x0027)
#define LOBBY_NATIVE_BORDER2_ROOT_ID  (lobby_native_namespace + 0x0029)
#define LOBBY_NATIVE_FOOTER_ROOT_ID   (lobby_native_namespace + 0x002A)
#define LOBBY_NATIVE_HEADING_ID       (lobby_native_namespace + 0x0100)
#define LOBBY_NATIVE_ROW_FIRST_ID     (lobby_native_namespace + 0x0110)
#define LOBBY_NATIVE_FRAME_FIRST_ID   (lobby_native_namespace + 0x0140)
#define LOBBY_NATIVE_DIVIDER_FIRST_ID (lobby_native_namespace + 0x0150)
#define LOBBY_NATIVE_DECOR_FIRST_ID   (lobby_native_namespace + 0x0160)

typedef const char *(*NativeUiLocalizeFn)(int text_id);
typedef void (*NativeUiCreateContainerFn)(int object_id);
typedef void (*NativeUiCreateRectFn)(int object_id, uint32_t color, int flags,
                                     float x, float y, float width,
                                     float height);
typedef int (*NativeUiCreateImageFn)(int object_id, int resource_id,
                                    uint32_t color, float x, float y,
                                    float width, float height, float depth);
typedef int (*NativeUiCreateOutlineFn)(int object_id, uint32_t color,
                                      float x, float y, float width,
                                      float height, float material_x,
                                      float material_y);
typedef void (*NativeUiCreateTextFn)(int object_id, const char *text,
                                     uint32_t color, float x, float y,
                                     float width, float height);
typedef void (*NativeUiPairFn)(int first, int second);
typedef void (*NativeUiSetIntFn)(int object_id, int value);
typedef void (*NativeUiTripleFn)(int object_id, int value, int enabled);
typedef void (*NativeUiSetPositionFn)(int object_id, float x, float y);
typedef void (*NativeUiSetScaleFn)(int object_id, float x, float y);
typedef void (*NativeUiSetColorFn)(int object_id, uint32_t color);
typedef void (*NativeUiDestroyGroupFn)(int group);
typedef void (*NativeUiSoundFn)(int event, int argument, int owner);

static void native_lobby_play_sound(int event) {
    NativeUiSoundFn play_sound = (NativeUiSoundFn)
        ((rc3_base + NATIVE_UI_SOUND_OFFSET) | 1u);
    play_sound(event, 0, 0);
}

static void native_lobby_destroy(void) {
    NativeUiDestroyGroupFn destroy_group;

    arena_setup_modals_reset();
    if (!lobby_native_built)
        return;
    destroy_group = (NativeUiDestroyGroupFn)
        ((rc3_base + NATIVE_UI_DESTROY_GROUP_OFFSET) | 1u);
    destroy_group(0x10);
    destroy_group(0x11);
    lobby_native_built = 0;
    append_log("Native LobbyGUI: widget groups destroyed.\n");
}

static void native_lobby_set_colors(void) {
    NativeUiSetColorFn set_color = (NativeUiSetColorFn)
        ((rc3_base + NATIVE_UI_SET_COLOR_OFFSET) | 1u);
    NativeUiSetPositionFn set_position = (NativeUiSetPositionFn)
        ((rc3_base + NATIVE_UI_SET_POSITION_OFFSET) | 1u);
    int count = lobby_screen_item_count(lobby_ui_screen);
    float row_start = 0.397f;
    float row_step = 0.078f;
    int item;

    if(arena_setup_modals_style())return;
    if (!lobby_native_built)
        return;
    if (lobby_ui_screen == LOBBY_GUI_SCREEN_RULES) {
        row_start = 0.17267853f;
        row_step = 0.10071433f;
    } else if (lobby_ui_screen == LOBBY_GUI_SCREEN_PROFILES) {
        row_start = 0.470f;
        row_step = 0.080f;
    } else if (lobby_ui_screen == LOBBY_GUI_SCREEN_PROFILE_EDITOR) {
        row_start = 0.180f;
        row_step = 0.073f;
    } else if (lobby_ui_screen == LOBBY_GUI_SCREEN_STAGING) {
        row_start = 0.340f;
        row_step = 0.0f;
    }
    for (item = 0; item < count; ++item) {
        set_color(LOBBY_NATIVE_ROW_FIRST_ID + item,
                  item == lobby_ui_selected ? 0x66D6EEFAu : 0x8066CCFFu);
    }
    if (lobby_ui_screen == LOBBY_GUI_SCREEN_RULES)
        set_position(LOBBY_NATIVE_PANEL_ID, 0.293f,
                     row_start + lobby_ui_selected * row_step);
    else if (lobby_ui_screen == LOBBY_GUI_SCREEN_PROFILE_EDITOR)
        set_position(LOBBY_NATIVE_PANEL_ID, 0.340f,
                     row_start + lobby_ui_selected * row_step);
    else if (lobby_ui_screen == LOBBY_GUI_SCREEN_STAGING)
        set_position(LOBBY_NATIVE_PANEL_ID,
                     0.287f, 0.340f);
    else
        set_position(LOBBY_NATIVE_PANEL_ID, 0.5f,
                     row_start + lobby_ui_selected * row_step);
}

/* The PS3 lobby and retained Vita screen 0x81221C48 use this exact four-image
 * quartet for the translucent gold circuit/bevel frame. */
static void native_lobby_create_frame(NativeUiPairFn add_child) {
    static const int resources[4] = { 0x3d, 0x3e, 0x3f, 0x40 };
    static const uint32_t colors[4] = {
        0x332299DEu, 0x332299DEu, 0x331465B7u, 0x802299DEu
    };
    NativeUiCreateImageFn create_image = (NativeUiCreateImageFn)
        ((rc3_base + NATIVE_UI_CREATE_IMAGE_OFFSET) | 1u);
    NativeUiCreateRectFn create_rect = (NativeUiCreateRectFn)
        ((rc3_base + NATIVE_UI_CREATE_RECT_OFFSET) | 1u);
    NativeUiCreateOutlineFn create_outline = (NativeUiCreateOutlineFn)
        ((rc3_base + NATIVE_UI_CREATE_OUTLINE_OFFSET) | 1u);
    NativeUiSetIntFn set_material = (NativeUiSetIntFn)
        ((rc3_base + NATIVE_UI_SET_MATERIAL_OFFSET) | 1u);
    /* The PS3 reference is close to 4:3.  On Vita's 16:9 framebuffer the
     * same normalized X/Y expansion makes the panel physically too wide;
     * keep its native width and expand only Y to preserve the PS3 shape. */
    int layer;

    if (lobby_ui_screen != LOBBY_GUI_SCREEN_MAIN) {
        static const float corner_geometry[4][4] = {
            { 0.0390f, 0.0530f, -0.0700f,  0.08615385f },
            { 0.9675f, 0.0530f,  0.0700f,  0.08615385f },
            { 0.0390f, 0.9525f, -0.0700f, -0.08615385f },
            { 0.9675f, 0.9525f,  0.0700f, -0.08615385f }
        };
        int image33 = LOBBY_NATIVE_FRAME_FIRST_ID + 0;
        int image34 = LOBBY_NATIVE_FRAME_FIRST_ID + 1;
        int image35 = LOBBY_NATIVE_FRAME_FIRST_ID + 2;
        int image36 = LOBBY_NATIVE_FRAME_FIRST_ID + 3;
        int body = LOBBY_NATIVE_FRAME_FIRST_ID + 4;
        int outline = LOBBY_NATIVE_FRAME_FIRST_ID + 5;

        /* Clone 0x8121A754 exactly: it constructs 35/36/33/34, but the root
         * owns them in 33/34/35/36 order before body and outline. */
        create_image(image35, 0x35, 0x331465B7u,
                     0.5f, 0.5f, 1.055f, 1.0f, 6.0f);
        create_image(image36, 0x36, 0x802299DEu,
                     0.5f, 0.5f, 1.055f, 1.0f, 6.0f);
        create_image(image33, 0x33, 0x332299DEu,
                     0.5f, 0.5f, 1.055f, 1.0f, 6.0f);
        create_image(image34, 0x34, 0x332299DEu,
                     0.5f, 0.5f, 1.055f, 1.0f, 6.0f);
        create_rect(body, 0x331465B7u, 0,
                    0.5f, 0.5f, 0.8850f, 0.75f);
        create_outline(outline, 0x332299DEu,
                       0.5f, 0.5f, 0.8850f, 0.75f,
                       0.0040f, 0.0050f);
        add_child(LOBBY_NATIVE_ROOT_ID, image33);
        add_child(LOBBY_NATIVE_ROOT_ID, image34);
        add_child(LOBBY_NATIVE_ROOT_ID, image35);
        add_child(LOBBY_NATIVE_ROOT_ID, image36);
        add_child(LOBBY_NATIVE_ROOT_ID, body);
        add_child(LOBBY_NATIVE_ROOT_ID, outline);
        for (layer = 0; layer < 4; ++layer) {
            int corner = LOBBY_NATIVE_FRAME_FIRST_ID + 6 + layer;
            create_rect(corner, 0x332299DEu, 0,
                        corner_geometry[layer][0], corner_geometry[layer][1],
                        corner_geometry[layer][2], corner_geometry[layer][3]);
            set_material(corner, 0xED5A);
            add_child(LOBBY_NATIVE_ROOT_ID, corner);
        }
        return;
    }
    for (layer = 0; layer < 4; ++layer) {
        int object_id = LOBBY_NATIVE_FRAME_FIRST_ID + layer;
        create_image(object_id, resources[layer], colors[layer],
                     0.5f, 0.5f, 1.02f, 0.84f, 0.25f);
        add_child(LOBBY_NATIVE_ROOT_ID, object_id);
    }
}

static void native_lobby_create_text_at(int object_id, int text_id,
                                        float x, float y,
                                        float scale_x, float scale_y) {
    NativeUiLocalizeFn localize = (NativeUiLocalizeFn)
        ((rc3_base + NATIVE_UI_LOCALIZE_OFFSET) | 1u);
    NativeUiCreateTextFn create_text = (NativeUiCreateTextFn)
        ((rc3_base + NATIVE_UI_CREATE_TEXT_OFFSET) | 1u);
    NativeUiTripleFn set_visible = (NativeUiTripleFn)
        ((rc3_base + NATIVE_UI_SET_VISIBLE_OFFSET) | 1u);
    NativeUiTripleFn set_mode = (NativeUiTripleFn)
        ((rc3_base + NATIVE_UI_SET_MODE_OFFSET) | 1u);
    NativeUiSetPositionFn set_position = (NativeUiSetPositionFn)
        ((rc3_base + NATIVE_UI_SET_POSITION_OFFSET) | 1u);
    NativeUiSetScaleFn set_scale = (NativeUiSetScaleFn)
        ((rc3_base + NATIVE_UI_SET_SCALE_OFFSET) | 1u);
    NativeUiPairFn set_anchor = (NativeUiPairFn)
        ((rc3_base + NATIVE_UI_SET_ANCHOR_OFFSET) | 1u);

    create_text(object_id, localize(text_id), 0x8066CCFFu,
                0.0f, 0.0f, 1.0f, 1.0f);
    set_visible(object_id, 0x40, 1);
    set_mode(object_id, 1, 1);
    set_scale(object_id, scale_x, scale_y);
    set_anchor(object_id, 1);
    set_position(object_id, x, y);
}

static void native_lobby_create_text(int object_id, int text_id, float y) {
    native_lobby_create_text_at(object_id, text_id, 0.5f, y,
                                0.425f, 0.85f);
}

static void native_lobby_create_literal_at(int object_id, const char *text,
                                           float x, float y,
                                           float scale_x, float scale_y) {
    NativeUiCreateTextFn create_text = (NativeUiCreateTextFn)
        ((rc3_base + NATIVE_UI_CREATE_TEXT_OFFSET) | 1u);
    NativeUiTripleFn set_visible = (NativeUiTripleFn)
        ((rc3_base + NATIVE_UI_SET_VISIBLE_OFFSET) | 1u);
    NativeUiTripleFn set_mode = (NativeUiTripleFn)
        ((rc3_base + NATIVE_UI_SET_MODE_OFFSET) | 1u);
    NativeUiSetPositionFn set_position = (NativeUiSetPositionFn)
        ((rc3_base + NATIVE_UI_SET_POSITION_OFFSET) | 1u);
    NativeUiSetScaleFn set_scale = (NativeUiSetScaleFn)
        ((rc3_base + NATIVE_UI_SET_SCALE_OFFSET) | 1u);
    NativeUiPairFn set_anchor = (NativeUiPairFn)
        ((rc3_base + NATIVE_UI_SET_ANCHOR_OFFSET) | 1u);

    create_text(object_id, text, 0x8066CCFFu,
                0.0f, 0.0f, 1.0f, 1.0f);
    set_visible(object_id, 0x40, 1);
    set_mode(object_id, 1, 1);
    set_scale(object_id, scale_x, scale_y);
    set_anchor(object_id, 1);
    set_position(object_id, x, y);
}

static void native_lobby_create_literal(int object_id, const char *text,
                                        float y) {
    native_lobby_create_literal_at(object_id, text, 0.5f, y,
                                   0.425f, 0.85f);
}

/* Shared geometry used by the PS3/Vita full-screen Options family.  The
 * decorative material is deliberately kept separate from the geometry so a
 * later resource-binding pass can replace the temporary flat fills without
 * moving any screen-specific children. */
static void native_lobby_create_full_shell(NativeUiPairFn add_child,
                                           const char *title) {
    native_lobby_create_frame(add_child);
    native_lobby_create_literal_at(LOBBY_NATIVE_HEADING_ID, title,
                                   0.500f, 0.068f, 0.520f, 1.040f);
    add_child(LOBBY_NATIVE_MENU_ROOT_ID, LOBBY_NATIVE_HEADING_ID);
}

static void native_lobby_add_literal(NativeUiPairFn add_child, int id,
                                     const char *text, float x, float y,
                                     float scale_x, float scale_y) {
    native_lobby_create_literal_at(id, text, x, y, scale_x, scale_y);
    add_child(LOBBY_NATIVE_MENU_ROOT_ID, id);
}

static void native_lobby_add_box_edges(NativeUiPairFn add_child,
                                       int parent_id, int first_id,
                                       float x, float y,
                                       float width, float height);

static void native_lobby_add_footer(NativeUiPairFn add_child,
                                    const char *left,
                                    const char *middle,
                                    const char *right) {
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_FOOTER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 48,
                               0.205f, 0.927f, 0.285f, 0.066f);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_FOOTER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 52,
                               0.500f, 0.927f, 0.300f, 0.066f);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_FOOTER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 56,
                               0.795f, 0.927f, 0.285f, 0.066f);
    /* Keep the three footer labels in the footer container.  Retained UI
     * containers have a small fixed child array; putting these back in the
     * menu container makes the later Staging/Profile labels silently fail. */
    if (left) {
        native_lobby_create_literal_at(LOBBY_NATIVE_DECOR_FIRST_ID + 40,
                                       left, 0.195f, 0.927f,
                                       0.330f, 0.660f);
        add_child(LOBBY_NATIVE_FOOTER_ROOT_ID,
                  LOBBY_NATIVE_DECOR_FIRST_ID + 40);
    }
    if (middle) {
        native_lobby_create_literal_at(LOBBY_NATIVE_DECOR_FIRST_ID + 41,
                                       middle, 0.500f, 0.927f,
                                       0.330f, 0.660f);
        add_child(LOBBY_NATIVE_FOOTER_ROOT_ID,
                  LOBBY_NATIVE_DECOR_FIRST_ID + 41);
    }
    if (right) {
        native_lobby_create_literal_at(LOBBY_NATIVE_DECOR_FIRST_ID + 42,
                                       right, 0.795f, 0.927f,
                                       0.330f, 0.660f);
        add_child(LOBBY_NATIVE_FOOTER_ROOT_ID,
                  LOBBY_NATIVE_DECOR_FIRST_ID + 42);
    }
}

/* The retained outline helper does not consistently emit all four sides for
 * plugin-owned full-screen children.  Build section frames from four narrow
 * rectangles so every edge survives clipping and aspect-ratio conversion. */
static void native_lobby_add_box_edges(NativeUiPairFn add_child,
                                       int parent_id, int first_id,
                                       float x, float y,
                                       float width, float height) {
    NativeUiCreateRectFn create_rect = (NativeUiCreateRectFn)
        ((rc3_base + NATIVE_UI_CREATE_RECT_OFFSET) | 1u);
    const uint32_t color = 0xA066CCFFu;
    const float line_x = 0.0030f;
    const float line_y = 0.0040f;

    create_rect(first_id + 0, color, 0,
                x, y - height * 0.5f, width, line_y);
    create_rect(first_id + 1, color, 0,
                x, y + height * 0.5f, width, line_y);
    create_rect(first_id + 2, color, 0,
                x - width * 0.5f, y, line_x, height);
    create_rect(first_id + 3, color, 0,
                x + width * 0.5f, y, line_x, height);
    add_child(parent_id, first_id + 0);
    add_child(parent_id, first_id + 1);
    add_child(parent_id, first_id + 2);
    add_child(parent_id, first_id + 3);
}

#include "rc3_arena_setup_modals.inc"

static void native_lobby_rebuild_rules(void) {
    static const char *labels[5] = {
        "MAP:", "MODE:", "TIMED:", "WEAPONS", "ADVANCED OPTIONS"
    };
    static const char *values[3] = { "Metropolis", "Siege", "No" };
    NativeUiCreateContainerFn create_container = (NativeUiCreateContainerFn)
        ((rc3_base + NATIVE_UI_CREATE_CONTAINER_OFFSET) | 1u);
    NativeUiCreateRectFn create_rect = (NativeUiCreateRectFn)
        ((rc3_base + NATIVE_UI_CREATE_RECT_OFFSET) | 1u);
    NativeUiPairFn add_child = (NativeUiPairFn)
        ((rc3_base + NATIVE_UI_ADD_CHILD_OFFSET) | 1u);
    NativeUiPairFn attach_group = (NativeUiPairFn)
        ((rc3_base + NATIVE_UI_ATTACH_GROUP_OFFSET) | 1u);
    const float row_start = 0.17267853f;
    const float row_step = 0.10071433f;
    int item;

    native_lobby_destroy();
    lobby_native_namespace = 0x00360000;
    create_container(LOBBY_NATIVE_GROUP_ID);
    create_container(LOBBY_NATIVE_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_ROOT_ID);
    create_container(LOBBY_NATIVE_MENU_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_MENU_ROOT_ID);
    create_container(LOBBY_NATIVE_DIVIDER_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_DIVIDER_ROOT_ID);
    create_container(LOBBY_NATIVE_BORDER_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_BORDER_ROOT_ID);
    create_container(LOBBY_NATIVE_BORDER2_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_BORDER2_ROOT_ID);
    create_container(LOBBY_NATIVE_FOOTER_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_FOOTER_ROOT_ID);
    native_lobby_create_full_shell(add_child, "CREATE GAME");
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 4, 0x332299DEu, 0,
                0.293f, 0.500f, 0.410f, 0.725f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 4);
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 5, 0x332299DEu, 0,
                0.708f, 0.266f, 0.405f, 0.255f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 5);
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 6, 0x332299DEu, 0,
                0.708f, 0.631f, 0.405f, 0.461f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 6);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_BORDER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 20,
                               0.293f, 0.500f, 0.404f, 0.715f);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_BORDER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 24,
                               0.708f, 0.266f, 0.395f, 0.245f);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_BORDER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 28,
                               0.708f, 0.631f, 0.395f, 0.451f);
    /* Preview and diagram raw descriptors require a plugin-owned streamed
     * texture manager.  Leave their panels empty in this gameplay build; the
     * v22 attempt to borrow the retail object tree crashed at 0x81085C44. */
    create_rect(LOBBY_NATIVE_PANEL_ID, 0x602299DEu, 0,
                0.293f, row_start, 0.410f, 0.072f);
    add_child(LOBBY_NATIVE_MENU_ROOT_ID, LOBBY_NATIVE_PANEL_ID);
    /* Five rows each own a visibly separated upper/lower rule.  The rules
     * are paired around the row rather than packed at ordinary menu spacing. */
    for (item = 0; item < 10; ++item) {
        int divider_id = LOBBY_NATIVE_DIVIDER_FIRST_ID + item;
        int row = item / 2;
        float line_y = row_start + row * row_step +
            ((item & 1) ? 0.025f : -0.025f);
        create_rect(divider_id, 0x8066CCFFu, 0,
                    0.293f, line_y,
                    0.405f, 0.0025f);
        add_child(LOBBY_NATIVE_DIVIDER_ROOT_ID, divider_id);
    }
    for (item = 0; item < 5; ++item) {
        float y = row_start + item * row_step;
        float x = item < 3 ? 0.190f : 0.300f;
        native_lobby_create_literal_at(LOBBY_NATIVE_ROW_FIRST_ID + item,
                                       labels[item], x, y, 0.37f, 0.74f);
        add_child(LOBBY_NATIVE_MENU_ROOT_ID,
                  LOBBY_NATIVE_ROW_FIRST_ID + item);
        if (item < 3) {
            native_lobby_create_literal_at(LOBBY_NATIVE_DECOR_FIRST_ID + 8 + item,
                                           values[item], 0.392f, y,
                                           0.30f, 0.68f);
            add_child(LOBBY_NATIVE_MENU_ROOT_ID,
                      LOBBY_NATIVE_DECOR_FIRST_ID + 8 + item);
        }
    }
    native_lobby_add_footer(add_child, "\x10 SELECT", "\x11 CREATE",
                            "\x12 BACK");
    attach_group(0x10, LOBBY_NATIVE_GROUP_ID);
    lobby_native_built = 1;
    native_lobby_set_colors();
    append_log("Native LobbyGUI: PS3-style Create Game layout created.\n");
}

static void native_lobby_rebuild_profiles(void) {
    NativeUiCreateContainerFn create_container = (NativeUiCreateContainerFn)
        ((rc3_base + NATIVE_UI_CREATE_CONTAINER_OFFSET) | 1u);
    NativeUiCreateRectFn create_rect = (NativeUiCreateRectFn)
        ((rc3_base + NATIVE_UI_CREATE_RECT_OFFSET) | 1u);
    NativeUiPairFn add_child = (NativeUiPairFn)
        ((rc3_base + NATIVE_UI_ADD_CHILD_OFFSET) | 1u);
    NativeUiPairFn attach_group = (NativeUiPairFn)
        ((rc3_base + NATIVE_UI_ATTACH_GROUP_OFFSET) | 1u);
    int item;

    native_lobby_destroy();
    lobby_native_namespace = 0x003D0000;
    create_container(LOBBY_NATIVE_GROUP_ID);
    create_container(LOBBY_NATIVE_ROOT_ID);
    create_container(LOBBY_NATIVE_MENU_ROOT_ID);
    create_container(LOBBY_NATIVE_DIVIDER_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_MENU_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_DIVIDER_ROOT_ID);
    create_container(LOBBY_NATIVE_BORDER_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_BORDER_ROOT_ID);
    create_container(LOBBY_NATIVE_BORDER2_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_BORDER2_ROOT_ID);
    create_container(LOBBY_NATIVE_FOOTER_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_FOOTER_ROOT_ID);
    native_lobby_create_full_shell(add_child, "PROFILES");
    /* The upper panorama and lower list are separate clipped children in the
     * original screen.  Flat fills preserve their exact ownership/geometry
     * until the panorama material binding is available. */
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 4, 0x202299DEu, 0,
                0.500f, 0.292f, 0.675f, 0.266f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 4);
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 5, 0x332299DEu, 0,
                0.500f, 0.595f, 0.675f, 0.312f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 5);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_BORDER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 20,
                               0.500f, 0.292f, 0.675f, 0.266f);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_BORDER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 24,
                               0.500f, 0.595f, 0.675f, 0.312f);
    create_rect(LOBBY_NATIVE_PANEL_ID, 0x602299DEu, 0,
                0.500f, 0.470f, 0.650f, 0.060f);
    add_child(LOBBY_NATIVE_MENU_ROOT_ID, LOBBY_NATIVE_PANEL_ID);
    native_lobby_add_literal(add_child, LOBBY_NATIVE_ROW_FIRST_ID,
                             "CREATE NEW PROFILE", 0.500f, 0.470f,
                             0.390f, 0.780f);
    /* The profile browser is a ruled list even while it contains only the
     * Create New Profile entry.  Keep the empty slots visible like PS3. */
    for (item = 0; item < 5; ++item) {
        int divider_id = LOBBY_NATIVE_DIVIDER_FIRST_ID + item;
        create_rect(divider_id, 0x332299DEu, 0,
                    0.500f, 0.505f + item * 0.058f,
                    0.640f, 0.0025f);
        add_child(LOBBY_NATIVE_DIVIDER_ROOT_ID, divider_id);
    }
    native_lobby_add_footer(add_child, "\x10 SELECT", 0, "\x12 BACK");
    attach_group(0x10, LOBBY_NATIVE_GROUP_ID);
    lobby_native_built = 1;
    native_lobby_set_colors();
    append_log("Native LobbyGUI: Profiles browser layout created.\n");
}

static void native_lobby_rebuild_profile_editor(void) {
    static const char *labels[6] = {
        "USERNAME:", "CONTROLS / CAMERA", "MAP ACCESS:",
        "HELP MESSAGES:", "SKIN:", "MUSIC VOLUME:"
    };
    static const char *values[4] = { "Player 1", "[select]", "Yes", "Ratchet" };
    NativeUiCreateContainerFn create_container = (NativeUiCreateContainerFn)
        ((rc3_base + NATIVE_UI_CREATE_CONTAINER_OFFSET) | 1u);
    NativeUiCreateRectFn create_rect = (NativeUiCreateRectFn)
        ((rc3_base + NATIVE_UI_CREATE_RECT_OFFSET) | 1u);
    NativeUiPairFn add_child = (NativeUiPairFn)
        ((rc3_base + NATIVE_UI_ADD_CHILD_OFFSET) | 1u);
    NativeUiPairFn attach_group = (NativeUiPairFn)
        ((rc3_base + NATIVE_UI_ATTACH_GROUP_OFFSET) | 1u);
    int item;

    native_lobby_destroy();
    lobby_native_namespace = 0x003E0000;
    create_container(LOBBY_NATIVE_GROUP_ID);
    create_container(LOBBY_NATIVE_ROOT_ID);
    create_container(LOBBY_NATIVE_MENU_ROOT_ID);
    create_container(LOBBY_NATIVE_BORDER_ROOT_ID);
    create_container(LOBBY_NATIVE_BORDER2_ROOT_ID);
    create_container(LOBBY_NATIVE_FOOTER_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_MENU_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_BORDER_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_BORDER2_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_FOOTER_ROOT_ID);
    native_lobby_create_full_shell(add_child, "PROFILES");
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 4, 0x332299DEu, 0,
                0.340f, 0.485f, 0.405f, 0.620f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 4);
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 5, 0x202299DEu, 0,
                0.695f, 0.485f, 0.285f, 0.620f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 5);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_BORDER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 20,
                               0.340f, 0.485f, 0.395f, 0.610f);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_BORDER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 24,
                               0.695f, 0.485f, 0.275f, 0.610f);
    create_rect(LOBBY_NATIVE_PANEL_ID, 0x602299DEu, 0,
                0.340f, 0.180f, 0.385f, 0.055f);
    add_child(LOBBY_NATIVE_MENU_ROOT_ID, LOBBY_NATIVE_PANEL_ID);
    for (item = 0; item < 6; ++item) {
        float y = 0.180f + item * 0.073f;
        native_lobby_add_literal(add_child, LOBBY_NATIVE_ROW_FIRST_ID + item,
                                 labels[item], 0.220f, y, 0.300f, 0.600f);
    }
    native_lobby_add_literal(add_child, LOBBY_NATIVE_DECOR_FIRST_ID + 10,
                             values[0], 0.430f, 0.180f, 0.270f, 0.540f);
    native_lobby_add_literal(add_child, LOBBY_NATIVE_DECOR_FIRST_ID + 11,
                             values[1], 0.430f, 0.326f, 0.270f, 0.540f);
    native_lobby_add_literal(add_child, LOBBY_NATIVE_DECOR_FIRST_ID + 12,
                             values[2], 0.430f, 0.399f, 0.270f, 0.540f);
    native_lobby_add_literal(add_child, LOBBY_NATIVE_DECOR_FIRST_ID + 13,
                             values[3], 0.430f, 0.472f, 0.270f, 0.540f);
    /* Preview ownership lives in the right pane.  The label prevents the
     * empty placeholder from being mistaken for part of the left menu. */
    native_lobby_add_literal(add_child, LOBBY_NATIVE_DECOR_FIRST_ID + 14,
                             "RATCHET", 0.695f, 0.745f, 0.300f, 0.600f);
    native_lobby_add_footer(add_child, "\x10 SELECT", "\x11 SAVE & EXIT",
                            "\x12 EXIT");
    attach_group(0x10, LOBBY_NATIVE_GROUP_ID);
    lobby_native_built = 1;
    native_lobby_set_colors();
    append_log("Native LobbyGUI: Profile Editor layout created.\n");
}

static void native_lobby_rebuild_staging(void) {
    static const uint32_t team_colors[2] = {
        0x80C02020u, 0x802020C0u
    };
    NativeUiCreateContainerFn create_container = (NativeUiCreateContainerFn)
        ((rc3_base + NATIVE_UI_CREATE_CONTAINER_OFFSET) | 1u);
    NativeUiCreateRectFn create_rect = (NativeUiCreateRectFn)
        ((rc3_base + NATIVE_UI_CREATE_RECT_OFFSET) | 1u);
    NativeUiSetColorFn set_color = (NativeUiSetColorFn)
        ((rc3_base + NATIVE_UI_SET_COLOR_OFFSET) | 1u);
    NativeUiSetIntFn set_material = (NativeUiSetIntFn)
        ((rc3_base + NATIVE_UI_SET_MATERIAL_OFFSET) | 1u);
    NativeUiPairFn add_child = (NativeUiPairFn)
        ((rc3_base + NATIVE_UI_ADD_CHILD_OFFSET) | 1u);
    NativeUiPairFn attach_group = (NativeUiPairFn)
        ((rc3_base + NATIVE_UI_ATTACH_GROUP_OFFSET) | 1u);
    int item;

    native_lobby_destroy();
    lobby_native_namespace = 0x00410000;
    create_container(LOBBY_NATIVE_GROUP_ID);
    create_container(LOBBY_NATIVE_ROOT_ID);
    create_container(LOBBY_NATIVE_MENU_ROOT_ID);
    create_container(LOBBY_NATIVE_DIVIDER_ROOT_ID);
    create_container(LOBBY_NATIVE_BORDER_ROOT_ID);
    create_container(LOBBY_NATIVE_BORDER2_ROOT_ID);
    create_container(LOBBY_NATIVE_FOOTER_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_MENU_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_DIVIDER_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_BORDER_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_BORDER2_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_FOOTER_ROOT_ID);
    native_lobby_create_full_shell(add_child, "STAGING");
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 8, 0x332299DEu, 0,
                0.500f, 0.140f, 0.825f, 0.065f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 8);
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 4, 0x332299DEu, 0,
                0.287f, 0.225f, 0.400f, 0.104f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 4);
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 5, 0x202299DEu, 0,
                0.704f, 0.275f, 0.400f, 0.230f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 5);
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 6, 0x332299DEu, 0,
                0.287f, 0.340f, 0.400f, 0.118f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 6);
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 7, 0x332299DEu, 0,
                0.500f, 0.648f, 0.825f, 0.432f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 7);
    create_rect(LOBBY_NATIVE_PANEL_ID, 0x602299DEu, 0,
                0.287f, 0.340f, 0.380f, 0.070f);
    add_child(LOBBY_NATIVE_MENU_ROOT_ID, LOBBY_NATIVE_PANEL_ID);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_BORDER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 20,
                               0.287f, 0.225f, 0.392f, 0.098f);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_BORDER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 24,
                               0.287f, 0.340f, 0.392f, 0.110f);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_BORDER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 28,
                               0.704f, 0.275f, 0.410f, 0.240f);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_BORDER_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 32,
                               0.500f, 0.648f, 0.815f, 0.422f);
    native_lobby_add_box_edges(add_child, LOBBY_NATIVE_BORDER2_ROOT_ID,
                               LOBBY_NATIVE_DECOR_FIRST_ID + 44,
                               0.500f, 0.140f, 0.815f, 0.058f);
    native_lobby_add_literal(add_child, LOBBY_NATIVE_DECOR_FIRST_ID + 10,
                             "LOCAL PLAY", 0.500f, 0.140f, 0.420f, 0.840f);
    native_lobby_add_literal(add_child, LOBBY_NATIVE_DECOR_FIRST_ID + 11,
                             "Metropolis", 0.287f, 0.210f, 0.310f, 0.620f);
    native_lobby_add_literal(add_child, LOBBY_NATIVE_DECOR_FIRST_ID + 12,
                             "Siege", 0.287f, 0.250f, 0.300f, 0.600f);
    native_lobby_add_literal(add_child, LOBBY_NATIVE_ROW_FIRST_ID,
                             "START", 0.287f, 0.340f, 0.390f, 0.780f);
    native_lobby_add_literal(add_child, LOBBY_NATIVE_DECOR_FIRST_ID + 13,
                             "PLAYER", 0.265f, 0.4832f, 0.270f, 0.540f);
    native_lobby_add_literal(add_child, LOBBY_NATIVE_DECOR_FIRST_ID + 14,
                             "\x14 TEAM \x15", 0.550f, 0.4832f,
                             0.270f, 0.540f);
    native_lobby_add_literal(add_child, LOBBY_NATIVE_DECOR_FIRST_ID + 15,
                             "<  SKIN  >", 0.780f, 0.4832f,
                             0.270f, 0.540f);
    native_lobby_add_literal(add_child, LOBBY_NATIVE_DECOR_FIRST_ID + 16,
                             "Player 1", 0.255f, 0.5656f,
                             0.270f, 0.540f);
    create_rect(LOBBY_NATIVE_DECOR_FIRST_ID + 17, 0x706EC8FFu, 0,
                0.550f, 0.5656f, 0.021f, 0.028f);
    set_material(LOBBY_NATIVE_DECOR_FIRST_ID + 17, 0xED3D);
    add_child(LOBBY_NATIVE_MENU_ROOT_ID,
              LOBBY_NATIVE_DECOR_FIRST_ID + 17);
    set_color(LOBBY_NATIVE_DECOR_FIRST_ID + 17,
              team_colors[local_team_index & 1u]);
    native_lobby_create_text_at(LOBBY_NATIVE_DECOR_FIRST_ID + 18,
                                0x0F22 + (int)(local_skin_index % 7u),
                                0.780f, 0.5656f, 0.250f, 0.500f);
    add_child(LOBBY_NATIVE_MENU_ROOT_ID, LOBBY_NATIVE_DECOR_FIRST_ID + 18);
    for (item = 1; item < 4; ++item) {
        native_lobby_add_literal(add_child,
                                 LOBBY_NATIVE_DECOR_FIRST_ID + 35 + item,
                                 "\x11 JOIN", 0.255f,
                                 0.5656f + item * 0.0824f,
                                 0.270f, 0.540f);
    }
    /* Header baseline plus one rule beneath every occupied/join slot. */
    for (item = 0; item < 4; ++item) {
        int divider_id = LOBBY_NATIVE_DIVIDER_FIRST_ID + item;
        create_rect(divider_id, 0x8066CCFFu, 0,
                    0.500f, 0.5244f + item * 0.0824f,
                    0.785f, 0.0025f);
        add_child(LOBBY_NATIVE_DIVIDER_ROOT_ID, divider_id);
    }
    native_lobby_add_footer(add_child, "\x10 SELECT", 0, "\x12 BACK");
    attach_group(0x10, LOBBY_NATIVE_GROUP_ID);
    lobby_native_built = 1;
    native_lobby_set_colors();
    append_log("Native LobbyGUI: Staging layout created.\n");
}

static void native_lobby_rebuild(void) {
    static const int main_text_ids[4] = {
        0x0F56, 0x0F58, 0x18CC, 0x15CE
    };
    int local_text_ids[5];
    int staging_text_ids[4];
    const int *text_ids;
    const char **literal_text = 0;
    int count;
    int item;
    float row_start = 0.38f;
    float row_step = 0.095f;
    NativeUiCreateContainerFn create_container = (NativeUiCreateContainerFn)
        ((rc3_base + NATIVE_UI_CREATE_CONTAINER_OFFSET) | 1u);
    NativeUiCreateRectFn create_rect = (NativeUiCreateRectFn)
        ((rc3_base + NATIVE_UI_CREATE_RECT_OFFSET) | 1u);
    NativeUiPairFn add_child = (NativeUiPairFn)
        ((rc3_base + NATIVE_UI_ADD_CHILD_OFFSET) | 1u);
    NativeUiPairFn attach_group = (NativeUiPairFn)
        ((rc3_base + NATIVE_UI_ATTACH_GROUP_OFFSET) | 1u);

    if(arena_setup_modals_rebuild())return;
    if (lobby_ui_screen == LOBBY_GUI_SCREEN_RULES) {
        native_lobby_rebuild_rules();
        return;
    }
    if (lobby_ui_screen == LOBBY_GUI_SCREEN_PROFILES) {
        native_lobby_rebuild_profiles();
        return;
    }
    if (lobby_ui_screen == LOBBY_GUI_SCREEN_PROFILE_EDITOR) {
        native_lobby_rebuild_profile_editor();
        return;
    }
    if (lobby_ui_screen == LOBBY_GUI_SCREEN_STAGING) {
        native_lobby_rebuild_staging();
        return;
    }

    native_lobby_destroy();
    if (lobby_ui_screen == LOBBY_GUI_SCREEN_MAIN)
        lobby_native_namespace = 0x00380000;
    else if (lobby_ui_screen == LOBBY_GUI_SCREEN_PROFILES)
        lobby_native_namespace = 0x003D0000;
    else
        lobby_native_namespace = 0x00410000;
    if (lobby_ui_screen == LOBBY_GUI_SCREEN_MAIN) {
        text_ids = main_text_ids;
        count = 4;
        row_start = 0.397f;
        row_step = 0.078f;
    } else if (lobby_ui_screen == LOBBY_GUI_SCREEN_PROFILES) {
        local_text_ids[0] = 0x0FF5;
        local_text_ids[1] = 0x0F1A + (int)local_team_index;
        local_text_ids[2] = 0x0F22 + (int)local_skin_index;
        local_text_ids[3] = 0x0FF9;
        local_text_ids[4] = 0x0CD5;
        text_ids = local_text_ids;
        count = 5;
    } else {
        staging_text_ids[0] = 0x0FF5;
        staging_text_ids[1] = 0x1102;
        staging_text_ids[2] = 0x0FF9;
        staging_text_ids[3] = 0x0CD5;
        text_ids = staging_text_ids;
        count = 4;
    }

    create_container(LOBBY_NATIVE_GROUP_ID);
    create_container(LOBBY_NATIVE_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_ROOT_ID);
    native_lobby_create_frame(add_child);
    create_rect(LOBBY_NATIVE_PANEL_ID, 0x602299DEu, 0,
                0.5f, row_start,
                lobby_ui_screen == LOBBY_GUI_SCREEN_MAIN ? 0.36f : 0.56f,
                row_step * 0.78f);
    add_child(LOBBY_NATIVE_ROOT_ID, LOBBY_NATIVE_PANEL_ID);
    if (lobby_ui_screen == LOBBY_GUI_SCREEN_MAIN) {
        /* LobbyGUIScreenMain places a gold rule between each neighboring row.
         * Keep these independent of the moving selection rectangle. */
        for (item = 0; item < 3; ++item) {
            int divider_id = LOBBY_NATIVE_DIVIDER_FIRST_ID + item;
            create_rect(divider_id, 0xA066CCFFu, 0,
                        0.5f, row_start + (item + 0.5f) * row_step,
                        0.36f, 0.0050f);
            add_child(LOBBY_NATIVE_ROOT_ID, divider_id);
        }
    }
    create_container(LOBBY_NATIVE_MENU_ROOT_ID);
    add_child(LOBBY_NATIVE_GROUP_ID, LOBBY_NATIVE_MENU_ROOT_ID);
    /* The PS3 root multiplayer page has no standalone MULTIPLAYER title; the
     * upper circuit strip is intentionally left empty.  Child pages receive
     * their own screen-specific headings when their full layouts are built. */
    if (lobby_ui_screen != LOBBY_GUI_SCREEN_MAIN) {
        native_lobby_create_text(LOBBY_NATIVE_HEADING_ID,
                                 TEXT_MULTIPLAYER, 0.25f);
        add_child(LOBBY_NATIVE_MENU_ROOT_ID, LOBBY_NATIVE_HEADING_ID);
    }
    for (item = 0; item < count; ++item) {
        if (literal_text) {
            native_lobby_create_literal(LOBBY_NATIVE_ROW_FIRST_ID + item,
                                        literal_text[item],
                                        row_start + item * row_step);
        } else {
            native_lobby_create_text(LOBBY_NATIVE_ROW_FIRST_ID + item,
                                     text_ids[item],
                                     row_start + item * row_step);
        }
        add_child(LOBBY_NATIVE_MENU_ROOT_ID,
                  LOBBY_NATIVE_ROW_FIRST_ID + item);
    }
    attach_group(0x10, LOBBY_NATIVE_GROUP_ID);
    lobby_native_built = 1;
    native_lobby_set_colors();
    append_log("Native LobbyGUI: authentic resource 3D-40 frame, selection "
               "bar, and localized rows created.\n");
}

static void native_lobby_tick(void) {
    int current_level =
        *(volatile const int *)(rc3_base + CURRENT_LEVEL_OFFSET);
    if (lobby_ui_active && state39_handoff_armed &&
        state39_completion_seen && !state39_arena_launch_pending &&
        (current_level == 39 ||
         (current_level == -1 && state39_controller_started))) {
        *(volatile unsigned int *)(rc3_data_base +
                                   FRONTEND_IDLE_COUNTER_DATA_OFFSET) = 0;
        if (!lobby_idle_watchdog_suppressed_logged) {
            lobby_idle_watchdog_suppressed_logged = 1;
            append_log("LobbyGUI owner: frontend inactivity watchdog held "
                       "at zero while resident state 39 is active.\n");
        }
    } else {
        lobby_idle_watchdog_suppressed_logged = 0;
    }
    if (lobby_native_cleanup_pending) {
        lobby_native_cleanup_pending = 0;
        native_lobby_destroy();
    }
    if (!lobby_ui_active)
        return;
    if (lobby_native_rebuild_pending) {
        lobby_native_rebuild_pending = 0;
        native_lobby_rebuild();
        lobby_native_style_pending = 0;
    } else if (lobby_native_style_pending) {
        lobby_native_style_pending = 0;
        native_lobby_set_colors();
    }
    if (lobby_native_built && !arena_setup_modals_active()) {
        NativeUiSetColorFn set_color = (NativeUiSetColorFn)
            ((rc3_base + NATIVE_UI_SET_COLOR_OFFSET) | 1u);
        unsigned int phase = lobby_text_pulse_frame++ % 180u;
        unsigned int ramp = phase < 90u ? phase : 179u - phase;
        int red = 0xFA + (int)(5u * ramp / 89u);
        int green = 0xEE - (int)(34u * ramp / 89u);
        int blue = 0xD6 - (int)(112u * ramp / 89u);
        uint32_t color = 0x80000000u | ((uint32_t)blue << 16) |
            ((uint32_t)green << 8) | (uint32_t)red;
        /* Multiplayer selection pulses slowly from warm white to gold.  The
         * bar stays at a fixed alpha; text alpha also remains fixed so the
         * selected row never fades toward black. */
        set_color(LOBBY_NATIVE_ROW_FIRST_ID + lobby_ui_selected, color);
    }
}

/* Recreate the small per-frame owner removed with LobbyGUI.  The music calls
 * are the retained Vita counterparts of the PS3 state-39 sequence.  Sampling
 * the serialized scene camera at the same boundary tells us whether its
 * native pan is alive or whether the stripped owner must also advance it. */
static void lobby_scene_frame_service(void) {
    typedef void (*MusicRangeFn)(int first, int last);
    typedef void (*MusicArgumentFn)(int value);
    typedef void (*MusicVoidFn)(void);
    int current_level =
        *(volatile const int *)(rc3_base + CURRENT_LEVEL_OFFSET);
    int owns_lobby = lobby_ui_active && state39_handoff_armed &&
        state39_completion_seen && !state39_arena_launch_pending &&
        (current_level == 39 ||
         (current_level == -1 && state39_controller_started));

    if (!owns_lobby)
        return;

    if (!lobby_music_started) {
        uintptr_t stream = rc3_base + 0x00A01BBCu;
        char line[192];
        if (enforce_multiplayer_context() != 0) {
            append_log("Lobby music: multiplayer context was not ready.\n");
            return;
        }
        ((MusicRangeFn)((rc3_base + MP_MUSIC_SELECT_OFFSET) | 1u))(0, 0);
        ((MusicArgumentFn)((rc3_base + MP_MUSIC_GATE_RESET_OFFSET) | 1u))(0);
        ((MusicVoidFn)((rc3_base + MP_MUSIC_ENABLE_OFFSET) | 1u))();
        lobby_music_started = 1;
        snprintf(line, sizeof(line),
                 "Lobby music: selected retail MP stream 0; status=%u "
                 "phase=%u handle=%08X index=%d state=%u.\n",
                 (unsigned int)*(volatile uint8_t *)(stream + 0x04u),
                 (unsigned int)*(volatile uint8_t *)(stream + 0x3Cu),
                 (unsigned int)*(volatile uintptr_t *)(stream + 0x60u),
                 (int)*(volatile int16_t *)(stream + 0x64u),
                 (unsigned int)*(volatile uint8_t *)(stream + 0x6Au));
        append_log(line);
    }

    ((MusicArgumentFn)((rc3_base + MP_MUSIC_SERVICE_OFFSET) | 1u))(0);

    if (++lobby_scene_sample_frames >= 60u && lobby_scene_sample_count < 8u) {
        uintptr_t camera = rc3_base + 0x00A0CEB0u;
        uintptr_t camera_snapshot = rc3_base + 0x00A0F190u;
        uintptr_t stream = rc3_base + 0x00A01BBCu;
        char line[320];
        lobby_scene_sample_frames = 0;
        ++lobby_scene_sample_count;
        snprintf(line, sizeof(line),
                 "Lobby scene sample %u: camera=%08X,%08X,%08X,%08X "
                 "snapshot=%08X,%08X,%08X,%08X mode=%u "
                 "music status=%u phase=%u handle=%08X index=%d state=%u.\n",
                 lobby_scene_sample_count,
                 (unsigned int)*(volatile uint32_t *)(camera + 0x80u),
                 (unsigned int)*(volatile uint32_t *)(camera + 0x84u),
                 (unsigned int)*(volatile uint32_t *)(camera + 0x88u),
                 (unsigned int)*(volatile uint32_t *)(camera + 0x8Cu),
                 (unsigned int)*(volatile uint32_t *)(camera_snapshot + 0x00u),
                 (unsigned int)*(volatile uint32_t *)(camera_snapshot + 0x04u),
                 (unsigned int)*(volatile uint32_t *)(camera_snapshot + 0x08u),
                 (unsigned int)*(volatile uint32_t *)(camera_snapshot + 0x0Cu),
                 (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00A0F494u),
                 (unsigned int)*(volatile uint8_t *)(stream + 0x04u),
                 (unsigned int)*(volatile uint8_t *)(stream + 0x3Cu),
                 (unsigned int)*(volatile uintptr_t *)(stream + 0x60u),
                 (int)*(volatile int16_t *)(stream + 0x64u),
                 (unsigned int)*(volatile uint8_t *)(stream + 0x6Au));
        append_log(line);
    }
}

/* The retail rich-loading initializer survives, but the stripped session
 * owner no longer copies the frozen match settings into its BSS snapshot.
 * Populate only presentation-owned fields after the native initializer has
 * cleared them.  These writes do not advance the match phase. */
static int arena_loading_init_hook(void) {
    typedef int (*LoadingInitFn)(void);
    NativeUiLocalizeFn localize = (NativeUiLocalizeFn)
        ((rc3_base + NATIVE_UI_LOCALIZE_OFFSET) | 1u);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)arena_loading_init_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    LoadingInitFn function =
        (LoadingInitFn)(next ? next->func : current->old);
    int result = function();
    volatile uint8_t *loading =
        (volatile uint8_t *)(rc3_base + MP_LOADING_STATE_OFFSET);
    volatile uint8_t *weapons =
        (volatile uint8_t *)(rc3_base + MP_LOADING_WEAPONS_OFFSET);
    int index;
    char line[320];
    char *weapons_label = (char *)(rc3_base + 0x00FBC4B1u);
    char *map_label = (char *)(rc3_base + 0x00FBC4F1u);
    char *type_label = (char *)(rc3_base + 0x00FBC531u);
    char *map_value =
        (char *)(rc3_base + MP_LOADING_STATE_OFFSET + 0x40u + 4u * 0x40u);
    char *type_value = (char *)(rc3_base + 0x00FBC230u);
    volatile int *help_id =
        (volatile int *)(rc3_base + MP_LOADING_HELP_ID_OFFSET);
    char *help_text = (char *)(rc3_base + MP_LOADING_HELP_TEXT_OFFSET);
    const char *localized_help;

    /* Map index four is Metropolis.  Recreate the stripped session owner's
     * two visible reference rows; the remaining nine are intentionally
     * hidden, matching the retail Siege loading screen. */
    *(volatile int *)(loading + 0x0Cu) = 4;
    for (index = 0; index < 11; ++index)
        loading[index] = index < 2 ? 0u : 1u;
    for (index = 0; index < 8; ++index)
        /* Original loading order equals packed setup bits: Flux,N60,
         * Blitz,Minirocket,GravityBomb,Mine,Holo,Lava. The last six stay
         * disabled while their gameplay controllers are unavailable. */
        weapons[index] = (uint8_t)(index == 0 ? arena_setup_weapon_enabled(111u) :
                                  index == 1 ? arena_setup_weapon_enabled(47u) : 0);
    /* Native 811F0FD4 draws this separate heading above the weapon grid.
     * The original session producer copies localization 116D here. */
    memset(weapons_label, 0, 0x40u);
    {
        const char *label = localize(0x116D);
        if (label)
            strncpy(weapons_label, label, 0x3Fu);
    }
    memset(map_label, 0, 0x40u);
    memset(type_label, 0, 0x40u);
    memset(map_value, 0, 0x40u);
    memset(type_value, 0, 0x40u);
    strncpy(map_label, "MAP", 0x3Fu);
    strncpy(type_label, "TYPE", 0x3Fu);
    strncpy(map_value, "Metropolis", 0x3Fu);
    strncpy(type_value, "Siege (Normal)", 0x3Fu);
    /* The stripped LobbyGUI/session owner normally publishes one localized
     * loading hint into this fixed presentation snapshot.  Use the first
     * retail Siege objective for the initial deterministic test. */
    *help_id = 0x18DE;
    localized_help = localize(*help_id);
    memset(help_text, 0, MP_LOADING_HELP_TEXT_CAPACITY);
    if (localized_help)
        strncpy(help_text, localized_help,
                MP_LOADING_HELP_TEXT_CAPACITY - 1u);
    __sync_synchronize();
    arena_loading_snapshot_populated = 1;

    snprintf(line, sizeof(line),
             "Arena loading snapshot: native init=%d map=%d "
             "rows=%u,%u,%u,%u hide_tail=%u weapons="
             "%u%u%u%u%u%u%u%u fade=%d timer=%d "
              "labels=%02X,%02X values=%02X,%02X,%02X help=%04X/%02X.\n",
             result, *(volatile int *)(loading + 0x0Cu),
             (unsigned int)loading[0], (unsigned int)loading[1],
             (unsigned int)loading[2], (unsigned int)loading[3],
             (unsigned int)loading[10],
             (unsigned int)weapons[0], (unsigned int)weapons[1],
             (unsigned int)weapons[2], (unsigned int)weapons[3],
             (unsigned int)weapons[4], (unsigned int)weapons[5],
             (unsigned int)weapons[6], (unsigned int)weapons[7],
             *(volatile int *)(loading + 0x14u),
             *(volatile int *)(loading + 0x10u),
             (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00FBC4F1u),
             (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00FBC531u),
             (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00FBC230u),
             (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00FBC270u),
              (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00FBC2B0u),
              (unsigned int)*help_id,
              (unsigned int)*(volatile uint8_t *)help_text);
    append_log(line);
    return result;
}

static void arena_loading_composite_hook(void) {
    typedef void (*LoadingCompositeFn)(void);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)arena_loading_composite_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    LoadingCompositeFn function =
        (LoadingCompositeFn)(next ? next->func : current->old);

    if (arena_loading_composite_calls < 8u) {
        const volatile uint8_t *text =
            (const volatile uint8_t *)(rc3_base + MP_LOADING_HELP_TEXT_OFFSET);
        unsigned int length = 0;
        char line[320];
        while (length < MP_LOADING_HELP_TEXT_CAPACITY && text[length])
            ++length;
        snprintf(line, sizeof(line),
                 "Loading composite %u: help=%04X length=%u bytes="
                 "%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X "
                 "stage=%d timer=%d generation=%d.\n",
                 arena_loading_composite_calls + 1u,
                 (unsigned int)*(volatile uint32_t *)(
                     rc3_base + MP_LOADING_HELP_ID_OFFSET),
                 length,
                 text[0], text[1], text[2], text[3],
                 text[4], text[5], text[6], text[7],
                 *(volatile int *)(rc3_base + 0x00FBBF84u),
                 *(volatile int *)(rc3_base + 0x00FBBF80u),
                 (int)arena_match_phase);
        append_log(line);
    }
    ++arena_loading_composite_calls;
    function();
}

static int gadget_damage_hook(uintptr_t target, int gadget_id,
                              uintptr_t source) {
    typedef int (*GadgetDamageFn)(uintptr_t, int, uintptr_t);
    typedef uintptr_t (*HealthGetterFn)(uintptr_t);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)gadget_damage_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    GadgetDamageFn function =
        (GadgetDamageFn)(next ? next->func : current->old);
    HealthGetterFn get_health = (HealthGetterFn)
        ((rc3_base + MOBY_HEALTH_GETTER_OFFSET) | 1u);
    uintptr_t before_record = target ? get_health(target) : 0;
    uint32_t before_health = before_record
        ? *(volatile uint32_t *)(before_record + 0x00u) : 0;
    int result = function(target, gadget_id, source);

    if (arena_damage_trace_calls < 48u) {
        uintptr_t after_record = target ? get_health(target) : 0;
        uint32_t after_health = after_record
            ? *(volatile uint32_t *)(after_record + 0x00u) : 0;
        char line[256];
        snprintf(line, sizeof(line),
                 "Native damage %u: target=%08X class=%04X gadget=%d "
                 "source=%08X result=%d health_record=%08X/%08X "
                 "health=%08X->%08X.\n",
                 arena_damage_trace_calls + 1u, (unsigned int)target,
                 target ? (unsigned int)*(volatile uint16_t *)(target + 0xAAu)
                        : 0u,
                 gadget_id, (unsigned int)source, result,
                 (unsigned int)before_record, (unsigned int)after_record,
                 before_health, after_health);
        append_log(line);
    }
    ++arena_damage_trace_calls;
    return result;
}

static void arena_music_frame_service(void) {
    typedef void (*MusicRangeFn)(int first, int last);
    typedef void (*MusicArgumentFn)(int value);
    typedef void (*MusicVoidFn)(void);
    uintptr_t stream = rc3_base + 0x00A01BBCu;

    if (!arena_music_started) {
        char line[224];
        /* Hardware regression proof: selecting 4..13 without first closing
         * the state-39 stream leaves a valid handle in an inaudible state.
         * The previously working build performed this reset immediately
         * before the arena selection. */
        ((MusicVoidFn)((rc3_base + MP_MUSIC_SHUTDOWN_OFFSET) | 1u))();
        ((MusicRangeFn)((rc3_base + MP_MUSIC_SELECT_OFFSET) | 1u))(4, 13);
        ((MusicArgumentFn)((rc3_base + MP_MUSIC_GATE_RESET_OFFSET) | 1u))(0);
        ((MusicVoidFn)((rc3_base + MP_MUSIC_ENABLE_OFFSET) | 1u))();
        arena_music_started = 1;
        snprintf(line, sizeof(line),
                 "Arena music: selected retail MP range 4..13; "
                 "status=%u phase=%u handle=%08X index=%d state=%u.\n",
                 (unsigned int)*(volatile uint8_t *)(stream + 0x04u),
                 (unsigned int)*(volatile uint8_t *)(stream + 0x3Cu),
                 (unsigned int)*(volatile uintptr_t *)(stream + 0x60u),
                 (int)*(volatile int16_t *)(stream + 0x64u),
                 (unsigned int)*(volatile uint8_t *)(stream + 0x6Au));
        append_log(line);
    }

    ((MusicArgumentFn)((rc3_base + MP_MUSIC_SERVICE_OFFSET) | 1u))(0);
    ++arena_music_service_calls;
    if (arena_music_service_calls == 60u ||
        arena_music_service_calls == 300u) {
        char line[224];
        snprintf(line, sizeof(line),
                 "Arena music service %u: status=%u phase=%u "
                 "handle=%08X index=%d state=%u.\n",
                 arena_music_service_calls,
                 (unsigned int)*(volatile uint8_t *)(stream + 0x04u),
                 (unsigned int)*(volatile uint8_t *)(stream + 0x3Cu),
                 (unsigned int)*(volatile uintptr_t *)(stream + 0x60u),
                 (int)*(volatile int16_t *)(stream + 0x64u),
                 (unsigned int)*(volatile uint8_t *)(stream + 0x6Au));
        append_log(line);
    }
}

#endif

static void append_log(const char *message) {
    SceUID fd;
    sceIoMkdir("ux0:data/rc3mp", 0777);
    fd = sceIoOpen("ux0:data/rc3mp/native_menu.log",
                   SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
    if (fd >= 0) {
        sceIoWrite(fd, message, strlen(message));
        sceIoClose(fd);
    }
}

#ifdef RC3_LOBBY_TEST
typedef uintptr_t (*ArenaStageFn)(uintptr_t, uintptr_t, uintptr_t, uintptr_t);
typedef uintptr_t (*AllocatorListNextFn)(uintptr_t node);
typedef void (*PlayerPositionSetupFn)(int player, int use_camera);
typedef void (*PlayerObjectCallbackFn)(uintptr_t object);
/* v23 slot-bracket probes.  Single-player level init calls 0x81107BF2 and
 * 0x81108644 before the per-player slot initializer 0x810D924E; multiplayer
 * skips both.  Record slot0+0x50 (player moby), slot0+0x240 (the missing
 * view object) and player_state0+0x140 around each stage so the stage that
 * binds slot+0x240 in single-player is identified from the log. */
enum { SLOT_PROBE_COUNT = 5 };
static const uint32_t slot_probe_offsets[SLOT_PROBE_COUNT] = {
    0x00107BF2u, 0x00108644u, 0x000D924Eu, 0x000E337Cu, 0x000D8DAAu
};
static const char *const slot_probe_names[SLOT_PROBE_COUNT] = {
    "sp-hero-spawn 107BF2", "sp-view-setup 108644", "slot-init D924E",
    "pre-slot reset E337C", "post-slot D8DAA"
};
static tai_hook_ref_t slot_probe_refs[SLOT_PROBE_COUNT];
static SceUID slot_probe_uids[SLOT_PROBE_COUNT] = { -1, -1, -1, -1, -1 };
static int slot_probe_calls[SLOT_PROBE_COUNT];
static int slot_probe_dumped;

static void slot_probe_log(int index, const char *phase) {
    uintptr_t slot0 = rc3_base + 0x009D4B80u;
    uintptr_t state0 = rc3_base + 0x009DE900u;
    uintptr_t context = *(volatile uintptr_t *)(rc3_data_base +
                                                MAIN_CONTEXT_PTR_DATA_OFFSET);
    uintptr_t moby = *(volatile uintptr_t *)(slot0 + 0x50u);
    uintptr_t view = *(volatile uintptr_t *)(slot0 + 0x240u);
    uintptr_t target = *(volatile uintptr_t *)(state0 + 0x140u);
    int level = *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET);
    int mp = context ? *(volatile uint8_t *)(context + 0xC8u) : -1;
    char line[224];
    snprintf(line, sizeof(line),
             "Slot probe: %s %s call=%d level=%d mp=%d slot50=%08X "
             "slot240=%08X state140=%08X.\n",
             slot_probe_names[index], phase, slot_probe_calls[index],
             level, mp, (unsigned int)moby, (unsigned int)view,
             (unsigned int)target);
    append_log(line);
    if (view && !slot_probe_dumped) {
        const volatile uint32_t *w = (const volatile uint32_t *)view;
        slot_probe_dumped = 1;
        snprintf(line, sizeof(line),
                 "Slot probe: view=%08X text_off=%08X data_off=%08X "
                 "w0=%08X w1=%08X w2=%08X w3=%08X w4=%08X w5=%08X.\n",
                 (unsigned int)view, (unsigned int)(view - rc3_base),
                 (unsigned int)(view - rc3_data_base),
                 (unsigned int)w[0], (unsigned int)w[1], (unsigned int)w[2],
                 (unsigned int)w[3], (unsigned int)w[4], (unsigned int)w[5]);
        append_log(line);
        snprintf(line, sizeof(line),
                 "Slot probe: view+10=%08X %08X %08X %08X +C0=%08X %08X "
                 "%08X +E0=%08X %08X %08X +1C=%08X +70=%08X.\n",
                 (unsigned int)w[4], (unsigned int)w[5], (unsigned int)w[6],
                 (unsigned int)w[7], (unsigned int)w[0x30],
                 (unsigned int)w[0x31], (unsigned int)w[0x32],
                 (unsigned int)w[0x38], (unsigned int)w[0x39],
                 (unsigned int)w[0x3A], (unsigned int)w[7],
                 (unsigned int)w[0x1C]);
        append_log(line);
    }
}

static uintptr_t continue_slot_probe(int index, uintptr_t a0, uintptr_t a1,
                                     uintptr_t a2, uintptr_t a3) {
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)slot_probe_refs[index];
    struct _tai_hook_user *next = (struct _tai_hook_user *)current->next;
    ArenaStageFn function = (ArenaStageFn)(next ? next->func : current->old);
    return function(a0, a1, a2, a3);
}

#define DEFINE_SLOT_PROBE(index)                                            \
    static uintptr_t slot_probe_hook_##index(uintptr_t a0, uintptr_t a1,    \
                                             uintptr_t a2, uintptr_t a3) {  \
        uintptr_t result;                                                   \
        int verbose = slot_probe_calls[index] < 4;                          \
        if (verbose)                                                        \
            slot_probe_log(index, "enter");                                 \
        if ((index) != 3 && state39_suppress_single_player_stages) {        \
            ++slot_probe_calls[index];                                      \
            return 0;                                                       \
        }                                                                   \
        result = continue_slot_probe(index, a0, a1, a2, a3);                \
        if (verbose)                                                        \
            slot_probe_log(index, "exit");                                  \
        ++slot_probe_calls[index];                                          \
        return result;                                                      \
    }

DEFINE_SLOT_PROBE(0)
DEFINE_SLOT_PROBE(1)

/* v24: single-player binds slot+0x240 (the hero moby, also the global at
 * 0x81A0F470) in 0x81107BF2, which scans the level moby table for the first
 * oClass-0 instance.  Multiplayer skips that stage and 0x810D924E then runs
 * with no hero.  Before the arena's slot initializer, locate a class-0 moby
 * and, only if one exists, run the retained hero stage and view stage in the
 * same order single-player uses. */
typedef void (*VoidFn)(void);
static int arena_hero_bootstrap_done;
static void start_arena_sampler(uintptr_t hero);

static void prepare_arena_hero_transform(uintptr_t hero) {
    static const uint32_t metropolis_spawn_position[2][3] = {
        {0x4441DC38u, 0x43DE39F4u, 0x43A7A664u},
        {0x4437D489u, 0x4369435Eu, 0x43A7A664u}
    };
    static const uint32_t metropolis_spawn_basis[2][12] = {
        {
            0xBBC32CF8u, 0xBF7FFED6u, 0x00000000u, 0x00000000u,
            0x3F7FFED6u, 0xBBC32CF8u, 0x00000000u, 0x00000000u,
            0x00000000u, 0x00000000u, 0x3F800000u, 0x00000000u
        },
        {
            0xB90759AAu, 0x3F800000u, 0x00000000u, 0x00000000u,
            0xBF800000u, 0xB90759AAu, 0x00000000u, 0x00000000u,
            0x00000000u, 0x00000000u, 0x3F800000u, 0x00000000u
        }
    };
    static const uint32_t metropolis_spawn_rotation_z[2] = {
        0xBFC9D308u, 0x3FC91415u
    };
    unsigned int team = local_team_index & 1u;
    unsigned int matrix_word;
    uint32_t w;

    if (!hero)
        return;
    w = *(volatile uint32_t *)(hero + 0x1Cu);
    if (!w)
        w = 0x3F800000u;
    *(volatile uint32_t *)(hero + 0x10u) =
        metropolis_spawn_position[team][0];
    *(volatile uint32_t *)(hero + 0x14u) =
        metropolis_spawn_position[team][1];
    *(volatile uint32_t *)(hero + 0x18u) =
        metropolis_spawn_position[team][2];
    *(volatile uint32_t *)(hero + 0x1Cu) = w;
    for (matrix_word = 0; matrix_word < 12u; ++matrix_word)
        *(volatile uint32_t *)(hero + 0xC0u + matrix_word * 4u) =
            metropolis_spawn_basis[team][matrix_word];
    *(volatile uint32_t *)(hero + 0xF0u) = 0;
    *(volatile uint32_t *)(hero + 0xF4u) = 0;
    *(volatile uint32_t *)(hero + 0xF8u) =
        metropolis_spawn_rotation_z[team];
    *(volatile uint32_t *)(hero + 0xFCu) = 0;
    __sync_synchronize();
    seed_arena_camera_anchor(hero);
    append_log("Arena hero: authored transform published before sole view setup.\n");
}

static void arena_hero_bootstrap(void) {
    uintptr_t first = *(volatile uintptr_t *)(rc3_base + 0x00B8F2A0u);
    uintptr_t last = *(volatile uintptr_t *)(rc3_base + 0x00B8F2A4u);
    uintptr_t hero_global = *(volatile uintptr_t *)(rc3_base + 0x00A0F470u);
    uintptr_t marker = 0x87AA6E40u;
    uintptr_t cursor;
    uintptr_t hero = 0;
    unsigned int count = 0;
    int marker_class = -1;
    char line[224];

    if (arena_hero_bootstrap_done)
        return;
    arena_hero_bootstrap_done = 1;
    if (first && last > first && last - first < 0x01000000u) {
        count = (unsigned int)((last - first) / 0x100u);
        for (cursor = first; cursor < last; cursor += 0x100u) {
            int oclass = *(volatile int16_t *)(cursor + 0xAAu);
            if (cursor == marker)
                marker_class = oclass;
            if (!hero && oclass == 0)
                hero = cursor;
        }
    }
    snprintf(line, sizeof(line),
             "Arena hero: moby table %08X..%08X count=%u class0=%08X "
             "hero_global=%08X marker_class=%d.\n",
             (unsigned int)first, (unsigned int)last, count,
             (unsigned int)hero, (unsigned int)hero_global, marker_class);
    append_log(line);
    snprintf(line, sizeof(line),
             "Arena hero: marker %08X class=%d; class0 map byte=%02X.\n",
             (unsigned int)marker, (int)*(volatile int16_t *)(marker + 0xAAu),
             (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00B8AF90u));
    append_log(line);
    if (!hero) {
        /* PS3 MP heroes are not class 0: 0x003786D0 spawns
         * skinClass[profile skin] from the table at PS3 0x00AFA004. */
        static const uint16_t mp_skin_classes[22] = {
            0x171C, 0x18CB, 0x18CC, 0x18CF, 0x18CD, 0x1ADC, 0x16DB, 0x1CFC,
            0x1E68, 0x1E07, 0x1CFB, 0x1E77, 0x1E78, 0x1CFD, 0x1CFE, 0x1E4C,
            0x1E65, 0x1E4D, 0x1E69, 0x1E59, 0x1E7A, 0x1E83
        };
        typedef uintptr_t (*SpawnMobyFn)(int oclass, int pvar_size);
        SpawnMobyFn spawn_moby =
            (SpawnMobyFn)((rc3_base + 0x001789C4u) | 1u);
        volatile uintptr_t *scan_end =
            (volatile uintptr_t *)(rc3_base + 0x00B8F2A4u);
        volatile uint8_t *class_map =
            (volatile uint8_t *)(rc3_base + 0x00B8AF90u);
        uintptr_t saved_end = *scan_end;
        int skin = (int)(local_skin_index %
                         (sizeof(mp_skin_classes) /
                          sizeof(mp_skin_classes[0])));
        int k;
        int16_t real_class;
        char map_line[256];
        int pos = snprintf(map_line, sizeof(map_line), "Arena hero: MP skin class map:");
        for (k = 0; k < 22; ++k) {
            uint8_t v = class_map[mp_skin_classes[k]];
            if (pos < (int)sizeof(map_line) - 12)
                pos += snprintf(map_line + pos, sizeof(map_line) - pos,
                                " %X=%02X", mp_skin_classes[k], v);
        }
        append_log(map_line);
        append_log(".\n");
        if (class_map[mp_skin_classes[skin]] == 0xFFu) {
            skin = -1;
            for (k = 0; k < 22; ++k) {
                if (class_map[mp_skin_classes[k]] != 0xFFu) {
                    skin = k;
                    break;
                }
            }
            if (skin < 0) {
                append_log("Arena hero: no MP skin class loaded in arena "
                           "data; spawn skipped.\n");
                return;
            }
        }
        hero = spawn_moby(mp_skin_classes[skin], 0x80);
        snprintf(line, sizeof(line),
                 "Arena hero: spawned MP skin %d class=%X moby=%08X (dynamic start=%08X).\n",
                 skin, mp_skin_classes[skin], (unsigned int)hero,
                 (unsigned int)saved_end);
        append_log(line);
        if (!hero || hero < saved_end) {
            append_log("Arena hero: spawn failed; retained hero stage skipped.\n");
            return;
        }
        /* Match the confirmed PS3 multiplayer hero constructor sequence:
         * SpawnMoby(skin, 0x80), then generic child-Moby initialization with
         * a null parent, before the player-owner bind.  Vita retains the
         * structurally identical initializer at 0x811AB2BC. */
        ((void (*)(uintptr_t, uintptr_t))
            ((rc3_base + GENERIC_CHILD_MOBY_INIT_OFFSET) | 1u))(hero, 0);
        append_log("Arena hero: applied retained generic Moby initializer "
                   "1AB2BC(hero, 0).\n");
        /* 0x81107BF2 binds the first class-0 moby in [F2A0, F2A4).  Present
         * the spawned skin hero as class 0 and in range only for that call,
         * then restore its real class and the dynamic-region start. */
        real_class = *(volatile int16_t *)(hero + 0xAAu);
        *(volatile int16_t *)(hero + 0xAAu) = 0;
        *scan_end = hero + 0x100u;
        append_log("Arena hero: running retained hero stage 107BF2 on MP skin hero.\n");
        ((VoidFn)((rc3_base + 0x00107BF2u) | 1u))();
        *scan_end = saved_end;
        *(volatile int16_t *)(hero + 0xAAu) = real_class;
        slot_probe_log(0, "arena-forced");
        /* The original spawned-MP-hero branch returned here, although the
         * normal retained single-player order is hero bind 107BF2 followed
         * by view/player-owner setup 108644.  Run the missing second stage
         * after restoring the hero's real class and table boundary. */
        prepare_arena_hero_transform(hero);
        append_log("Arena hero: running sole retained view stage 108644 on "
                   "bound MP skin hero.\n");
        ((VoidFn)((rc3_base + 0x00108644u) | 1u))();
        slot_probe_log(1, "arena-forced-mp");
        start_arena_sampler(hero);
        return;
    }
    append_log("Arena hero: running retained hero stage 107BF2.\n");
    ((VoidFn)((rc3_base + 0x00107BF2u) | 1u))();
    slot_probe_log(0, "arena-forced");
    hero = *(volatile uintptr_t *)(rc3_base + 0x00A0F470u);
    prepare_arena_hero_transform(hero);
    append_log("Arena hero: running sole retained view stage 108644.\n");
    ((VoidFn)((rc3_base + 0x00108644u) | 1u))();
    slot_probe_log(1, "arena-forced");
}

/* v27: once the MP skin hero is bound, sample the live hero and slot-0 view
 * fields once per second so the log shows whether the world is simulating
 * behind the black screen.  Floats are logged as raw IEEE words. */
static volatile uintptr_t arena_sample_hero;
static unsigned int arena_sample_generation;
static unsigned int arena_sample_owner_generation;
static unsigned int arena_sample_frames;
static unsigned int arena_sample_count;
static int arena_sample_armed;
static int arena_owner_chain_valid(uintptr_t *state_out, uintptr_t *hero_out);

enum { ARENA_DRAW_TRACE_CAPACITY = 64 };

typedef struct ArenaDrawTrace {
    volatile unsigned int complete;
    unsigned int call;
    uintptr_t start;
    uintptr_t output;
    unsigned int count;
    int result;
    uint32_t planes[5];
    uint32_t distance_squared;
    uint32_t limit_squared;
    uint32_t camera[3];
    uint16_t flags;
    uint16_t mask;
    int8_t state;
    uint8_t pre_accepted;
    uint8_t post_accepted;
    uint8_t pvs_enabled;
    uint8_t pvs_inverted;
    uint8_t pvs_active;
    uint8_t pvs_rejected;
    int8_t failed_plane;
    uint8_t distance_passed;
    uint8_t emitted;
} ArenaDrawTrace;

static ArenaDrawTrace arena_draw_traces[ARENA_DRAW_TRACE_CAPACITY];
static volatile unsigned int arena_draw_trace_calls;
static volatile unsigned int arena_draw_trace_count;
static unsigned int arena_draw_trace_logged;

/* Admission-time color evidence for the two authored Hoverships. This
 * observes existing records only; it creates no draw callback or command. */
enum { ARENA_HULL_DRAW_CAPACITY = 32 };
typedef struct {
    volatile unsigned int complete;
    unsigned int frame,call,index,mounted;
    uintptr_t moby,view,model,mesh;
    uint32_t color38,color3c,color78;
    uint16_t flags,parts,vertices,metal_vertices,color2_begin;
    uint8_t state,aux,bc,bones,mesh_valid;
    uint32_t variant;
    uintptr_t program_definition,program_entry;
    uint32_t program_header[8];
    uint16_t ambient_resource,ambient_count,glow_resource,glow_count;
    uint8_t remap_valid;
} ArenaHullDrawTrace;
static ArenaHullDrawTrace arena_hull_draw_traces[ARENA_HULL_DRAW_CAPACITY];
static unsigned int arena_hull_draw_count,arena_hull_draw_logged;
static volatile unsigned int arena_hull_draw_busy;
static uint32_t arena_hull_draw_last[2][4];
static unsigned int arena_hull_draw_seen[2],arena_hull_draw_frame[2];

static void observe_arena_hull_records(uintptr_t output,int count,unsigned int call) {
    uintptr_t start,end;
    unsigned int i,j,frame;
    if(!rc3_base || arena_match_phase!=ARENA_PHASE_RUNNING || arena_target_level!=44 ||
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=44 ||
       *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)!=0 ||
       count<=0 || count>=2048 || output<0x81000000u ||
       output>0xA0000000u-(unsigned int)count*0x2Cu || (output&3u))return;
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(start<0x81000000u || end>0xA0000000u || end<=start ||
       end-start<45u*0x100u || end-start>0x400000u || (start&0xFu))return;
    if(__sync_lock_test_and_set(&arena_hull_draw_busy,1u))return;
    frame=*(volatile unsigned int *)(rc3_base+0x00B539F8u);
    for(i=0;i<(unsigned int)count && arena_hull_draw_count<ARENA_HULL_DRAW_CAPACITY;++i) {
        uintptr_t moby=*(volatile uintptr_t *)(output+i*0x2Cu+0x28u),model;
        unsigned int slot,mounted;uint32_t key[4];ArenaHullDrawTrace *t;
        if(moby==start+43u*0x100u)slot=0;
        else if(moby==start+44u*0x100u)slot=1;
        else continue;
        if(*(volatile uint16_t *)(moby+0xAAu)!=0x107Eu ||
           *(volatile uintptr_t *)(moby+0x64u)!=((rc3_base+0x002E21AEu)|1u))continue;
        model=*(volatile uintptr_t *)(moby+0x24u);
        if(model<0x81000000u || model>0xA0000000u-0x48u || (model&3u))continue;
        mounted=*(volatile int *)(rc3_base+0x00A0F474u)==0x31 &&
            *(volatile uintptr_t *)(rc3_base+0x00A0E890u)==moby;
        key[0]=*(volatile uint32_t *)(moby+0x38u);
        key[1]=*(volatile uint32_t *)(moby+0x3Cu);
        key[2]=*(volatile uint32_t *)(moby+0x78u);key[3]=mounted;
        for(j=0;j<4u;++j)if(key[j]!=arena_hull_draw_last[slot][j])break;
        if(arena_hull_draw_seen[slot] && j==4u) {
            if(arena_hull_draw_seen[slot]!=1u || frame-arena_hull_draw_frame[slot]<60u)continue;
            arena_hull_draw_seen[slot]=2u;
        } else {
            for(j=0;j<4u;++j)arena_hull_draw_last[slot][j]=key[j];
            arena_hull_draw_seen[slot]=1u;arena_hull_draw_frame[slot]=frame;
        }
        t=&arena_hull_draw_traces[arena_hull_draw_count++];
        t->frame=frame;t->call=call;t->index=43u+slot;t->mounted=mounted;
        t->moby=moby;t->model=model;t->mesh=*(volatile uintptr_t *)model;
        t->view=*(volatile uintptr_t *)(rc3_base+0x007FBC74u);
        t->color38=key[0];t->color3c=key[1];t->color78=key[2];
        t->flags=*(volatile uint16_t *)(moby+0x34u);
        t->parts=*(volatile uint16_t *)(moby+0x7Cu);
        t->state=*(volatile uint8_t *)(moby+0x20u);
        t->aux=*(volatile uint8_t *)(moby+0x95u);t->bc=*(volatile uint8_t *)(moby+0xBCu);
        t->bones=*(volatile uint8_t *)(model+8u);
        t->mesh_valid=0;t->vertices=0;t->metal_vertices=0;t->color2_begin=0;
        if(t->mesh>=0x81000000u && t->mesh<=0xA0000000u-0x20u && !(t->mesh&3u)) {
            t->vertices=*(volatile uint16_t *)(t->mesh+0x18u);
            t->metal_vertices=*(volatile uint16_t *)(t->mesh+0x1Au);
            t->color2_begin=*(volatile uint16_t *)(t->mesh+0x1Cu);t->mesh_valid=1;
        }
        /* Read the exact regular-mesh variant selection at8117B072/B1D0 and
         * the descriptor lookup at8102AB66. This predicts its admission-time
         * selection only; it does not observe GPU execution or mutate a queue. */
        t->variant=((key[0]&0xFFFFu)==0x0F0Fu?2u:1u)|(t->bones>1u?0x1000u:0u);
        t->program_definition=*(volatile uintptr_t *)(rc3_base+0x0096472Cu+0x11u*4u);
        t->program_entry=0;
        if(t->program_definition>=0x81000000u && t->program_definition<=0xA0000000u-0x3Cu &&
           !(t->program_definition&3u)) {
            uintptr_t entries=*(volatile uintptr_t *)(t->program_definition+0xCu);
            unsigned int entry=(t->variant&0xFFu)*
                *(volatile uint16_t *)(t->program_definition+0x28u)+
                ((t->variant>>12)&1u)* *(volatile uint16_t *)(t->program_definition+0x30u);
            if(entry<4096u && entries>=0x81000000u && !(entries&3u) &&
               entries<=0xA0000000u-((uintptr_t)entry*12u+8u))
                t->program_entry=*(volatile uintptr_t *)(entries+(uintptr_t)entry*12u+4u);
        }
        memset(t->program_header,0,sizeof(t->program_header));
        t->remap_valid=0;t->ambient_resource=t->glow_resource=0xFFFFu;
        t->ambient_count=t->glow_count=0;
        if(t->program_entry>=0x81000000u && t->program_entry<=0xA0000000u-0x20u &&
           !(t->program_entry&3u)) {
            unsigned int k;
            for(k=0;k<8u;++k)t->program_header[k]=*(volatile uint32_t *)(t->program_entry+k*4u);
            /* Native8101BCCA..BD5C consumes a relative6-byte uniform map at
             * program+18, count+1C. Only parse the original FLUX wrapper and
             * bounded relative data; never infer fields from an opaque handle. */
            if(t->program_header[0]==0x58554C46u && t->program_header[6]<0x100000u &&
               t->program_header[7]<=256u) {
                uintptr_t map=t->program_entry+0x18u+t->program_header[6];
                unsigned int n=t->program_header[7];
                if(map>=t->program_entry && !(map&1u) && map<=0xA0000000u-n*6u) {
                    t->remap_valid=1;
                    for(k=0;k<n;++k) {
                        unsigned int source=*(volatile uint16_t *)(map+k*6u);
                        if(source==0x1Fu) {
                            t->ambient_resource=*(volatile uint16_t *)(map+k*6u+2u);
                            t->ambient_count=*(volatile uint16_t *)(map+k*6u+4u);
                        } else if(source==0x23u) {
                            t->glow_resource=*(volatile uint16_t *)(map+k*6u+2u);
                            t->glow_count=*(volatile uint16_t *)(map+k*6u+4u);
                        }
                    }
                }
            }
        }
        __sync_synchronize();t->complete=1u;
    }
    __sync_lock_release(&arena_hull_draw_busy);
}

static void log_arena_hull_draw_traces(void) {
    char line[320];
    while(arena_hull_draw_logged<arena_hull_draw_count &&
          arena_hull_draw_logged<ARENA_HULL_DRAW_CAPACITY) {
        ArenaHullDrawTrace *t=&arena_hull_draw_traces[arena_hull_draw_logged];
        if(!t->complete)break;
        snprintf(line,sizeof(line),"Hovership draw admission: index%u frame%u call%u mounted%u "
            "moby%08X view%08X model%08X mesh%08X color38/3C/78=%08X/%08X/%08X "
            "flags%04X parts%04X state%u aux%u BC%u.\n",t->index,t->frame,t->call,t->mounted,
            (unsigned)t->moby,(unsigned)t->view,(unsigned)t->model,(unsigned)t->mesh,
            (unsigned)t->color38,(unsigned)t->color3c,(unsigned)t->color78,
            (unsigned)t->flags,(unsigned)t->parts,(unsigned)t->state,(unsigned)t->aux,(unsigned)t->bc);
        append_log(line);
        snprintf(line,sizeof(line),"Hovership material admission: index%u frame%u meshValid%u "
            "vertices%u metal%u color2Begin%u bones%u predictedVariant%04X definition%08X program%08X "
            "lightIndices%u/%u blendWord%u constantsAmbient1F/Glow23.\n",
            t->index,t->frame,(unsigned)t->mesh_valid,(unsigned)t->vertices,
            (unsigned)t->metal_vertices,(unsigned)t->color2_begin,(unsigned)t->bones,
            (unsigned)t->variant,(unsigned)t->program_definition,(unsigned)t->program_entry,
            (unsigned)(t->color38&255u),(unsigned)((t->color38>>8)&255u),
            (unsigned)(t->color38>>16));
        append_log(line);
        snprintf(line,sizeof(line),"Hovership shader admission: index%u frame%u header="
            "%08X,%08X,%08X,%08X,%08X,%08X,%08X,%08X remapValid%u "
            "ambient1F=%u/%u glow23=%u/%u.\n",t->index,t->frame,
            (unsigned)t->program_header[0],(unsigned)t->program_header[1],
            (unsigned)t->program_header[2],(unsigned)t->program_header[3],
            (unsigned)t->program_header[4],(unsigned)t->program_header[5],
            (unsigned)t->program_header[6],(unsigned)t->program_header[7],
            (unsigned)t->remap_valid,(unsigned)t->ambient_resource,(unsigned)t->ambient_count,
            (unsigned)t->glow_resource,(unsigned)t->glow_count);
        append_log(line);++arena_hull_draw_logged;
    }
}

static uint32_t float_word(float value) {
    uint32_t word;
    memcpy(&word, &value, sizeof(word));
    return word;
}

static int moby_draw_builder_hook(uintptr_t start, uintptr_t output,
                                  unsigned int count) {
    typedef int (*MobyDrawBuilderFn)(uintptr_t start, uintptr_t output,
                                     unsigned int count);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)moby_draw_builder_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    MobyDrawBuilderFn function =
        (MobyDrawBuilderFn)(next ? next->func : current->old);
    uintptr_t hero = arena_sample_hero;
    unsigned int call = __sync_fetch_and_add(&arena_draw_trace_calls, 1u);
    int capture =
        arena_match_phase==ARENA_PHASE_RUNNING &&
        arena_sample_owner_generation==arena_sample_generation &&
        *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)==arena_target_level &&
        hero && hero==*(volatile uintptr_t *)(rc3_base+0x00A0F470u) &&
        hero==*(volatile uintptr_t *)(rc3_base+0x009D4B80u+0x240u) &&
        start <= hero && (hero - start) / 0x100u < count &&
        (hero - start) % 0x100u == 0 &&
        (call < 16u || (call % 30u) == 0);
    ArenaDrawTrace trace;
    int result;

    memset(&trace, 0, sizeof(trace));
    trace.failed_plane = -1;
    if (capture) {
        uintptr_t renderer =
            *(volatile uintptr_t *)(rc3_base + 0x007FBFF4u);
        uintptr_t visibility =
            renderer ? *(volatile uintptr_t *)(renderer + 0x29Cu) : 0;
        volatile float *planes =
            (volatile float *)(rc3_base + 0x0113285Cu);
        volatile float *camera =
            (volatile float *)(rc3_base + 0x011328BCu);
        float scale = 1.0f / 1024.0f;
        float x = *(volatile float *)(hero + 0x00u) * scale;
        float y = *(volatile float *)(hero + 0x04u) * scale;
        float z = *(volatile float *)(hero + 0x08u) * scale;
        float radius = *(volatile float *)(hero + 0x0Cu);
        float extent =
            (float)*(volatile int16_t *)(hero + 0x32u) + radius * scale;
        float dx;
        float dy;
        float dz;
        float distance_squared;
        float limit_squared;
        unsigned int plane;
        unsigned int index;
        unsigned int bit;

        trace.call = call;
        trace.start = start;
        trace.output = output;
        trace.count = count;
        trace.state = *(volatile int8_t *)(hero + 0x20u);
        trace.pre_accepted = *(volatile uint8_t *)(hero + 0x31u);
        trace.flags = *(volatile uint16_t *)(hero + 0x34u);
        trace.mask = *(volatile uint16_t *)(hero + 0x36u);
        trace.pvs_enabled =
            *(volatile uint8_t *)(rc3_base + 0x007FBC70u);
        trace.pvs_inverted =
            *(volatile uint8_t *)(rc3_base + 0x0095C42Cu);
        index = trace.mask >> 8;
        bit = trace.mask & 0xFFu;
        trace.pvs_active =
            visibility &&
            (*(volatile uint8_t *)(visibility + index) & bit) != 0;
        trace.pvs_rejected =
            trace.pvs_enabled &&
            (trace.pvs_inverted ? trace.pvs_active : !trace.pvs_active);
        for (plane = 0; plane < 5u; ++plane) {
            float value =
                planes[plane * 4u + 3u] +
                planes[plane * 4u + 0u] * x +
                planes[plane * 4u + 2u] * z +
                planes[plane * 4u + 1u] * y +
                radius * scale;
            trace.planes[plane] = float_word(value);
            if (value < 0.0f && trace.failed_plane < 0)
                trace.failed_plane = (int8_t)plane;
        }
        trace.camera[0] = float_word(camera[0]);
        trace.camera[1] = float_word(camera[1]);
        trace.camera[2] = float_word(camera[2]);
        dx = x - camera[0];
        dy = y - camera[1];
        dz = z - camera[2];
        distance_squared = dx * dx + dy * dy + dz * dz;
        limit_squared = extent * extent;
        trace.distance_squared = float_word(distance_squared);
        trace.limit_squared = float_word(limit_squared);
        trace.distance_passed = distance_squared <= limit_squared;
    }

    result = function(start, output, count);
    observe_arena_hull_records(output,result,call);
    if (capture) {
        unsigned int index;
        unsigned int slot;

        trace.result = result;
        trace.post_accepted = *(volatile uint8_t *)(hero + 0x31u);
        if (output && result > 0 && result < 2048) {
            for (index = 0; index < (unsigned int)result; ++index) {
                if (*(volatile uintptr_t *)
                        (output + (uintptr_t)index * 0x2Cu + 0x28u) == hero) {
                    trace.emitted = 1;
                    break;
                }
            }
        }
        slot = __sync_fetch_and_add(&arena_draw_trace_count, 1u);
        if (slot < ARENA_DRAW_TRACE_CAPACITY) {
            arena_draw_traces[slot] = trace;
            __sync_synchronize();
            arena_draw_traces[slot].complete = 1u;
        }
    }
    return result;
}

static void log_arena_draw_traces(void) {
    unsigned int available = arena_draw_trace_count;
    char line[320];

    log_arena_hull_draw_traces();

    if (available > ARENA_DRAW_TRACE_CAPACITY)
        available = ARENA_DRAW_TRACE_CAPACITY;
    while (arena_draw_trace_logged < available) {
        ArenaDrawTrace *trace = &arena_draw_traces[arena_draw_trace_logged];
        if (!trace->complete)
            break;
        snprintf(line, sizeof(line),
                 "Arena draw trace %u call=%u range=%08X+%u out=%08X "
                 "result=%d accepted=%u->%u emitted=%u state=%d "
                 "flags=%04X mask=%04X.\n",
                 arena_draw_trace_logged, trace->call,
                 (unsigned int)trace->start, trace->count,
                 (unsigned int)trace->output, trace->result,
                 (unsigned int)trace->pre_accepted,
                 (unsigned int)trace->post_accepted,
                 (unsigned int)trace->emitted, (int)trace->state,
                 (unsigned int)trace->flags, (unsigned int)trace->mask);
        append_log(line);
        snprintf(line, sizeof(line),
                 "Arena draw trace %u pvs: enabled=%u inverted=%u active=%u "
                 "rejected=%u; planes=%08X,%08X,%08X,%08X,%08X fail=%d.\n",
                 arena_draw_trace_logged,
                 (unsigned int)trace->pvs_enabled,
                 (unsigned int)trace->pvs_inverted,
                 (unsigned int)trace->pvs_active,
                 (unsigned int)trace->pvs_rejected,
                 (unsigned int)trace->planes[0],
                 (unsigned int)trace->planes[1],
                 (unsigned int)trace->planes[2],
                 (unsigned int)trace->planes[3],
                 (unsigned int)trace->planes[4],
                 (int)trace->failed_plane);
        append_log(line);
        snprintf(line, sizeof(line),
                 "Arena draw trace %u distance=%08X limit=%08X pass=%u "
                 "camera=%08X,%08X,%08X.\n",
                 arena_draw_trace_logged,
                 (unsigned int)trace->distance_squared,
                 (unsigned int)trace->limit_squared,
                 (unsigned int)trace->distance_passed,
                 (unsigned int)trace->camera[0],
                 (unsigned int)trace->camera[1],
                 (unsigned int)trace->camera[2]);
        append_log(line);
        ++arena_draw_trace_logged;
    }
}

/* Diagnostics run on the existing gameplay owner, never a sleeping worker.
 * A worker's generation check alone races native unload after the check. */
static void arena_sampler_frame(void) {
    uintptr_t hero=0;
    int n;
    if(!arena_sample_armed) return;
    if(arena_sample_owner_generation!=arena_sample_generation ||
       !arena_sample_hero || arena_match_phase==ARENA_PHASE_ENDING ||
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=arena_target_level) {
        arena_sample_armed=0;
        arena_sample_hero=0;
        return;
    }
    /* Arm occurs before slot publication. Wait for the native owner; a
     * replaced/dead Hero during RUNNING ends this diagnostic generation. */
    if(arena_match_phase!=ARENA_PHASE_RUNNING) return;
    if(*(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)!=0 ||
       arena_respawn_phase!=ARENA_RESPAWN_ALIVE ||
       !arena_owner_chain_valid(0,&hero) || hero!=arena_sample_hero) {
        arena_sample_armed=0;
        arena_sample_hero=0;
        return;
    }
    if(++arena_sample_frames<60u) return;
    arena_sample_frames=0;
    n=(int)arena_sample_count++;
    if(arena_sample_count>=12u) arena_sample_armed=0;
    uintptr_t slot0 = rc3_base + 0x009D4B80u;
    uintptr_t record = *(volatile uintptr_t *)(slot0 + 0x50u);
    volatile uintptr_t *special =
        (volatile uintptr_t *)(rc3_base + 0x00BABEACu);
    uintptr_t draw_base =
        *(volatile uintptr_t *)(rc3_base + 0x00B8F29Cu);
    uintptr_t draw_end =
        *(volatile uintptr_t *)(rc3_base + 0x00B8F298u);
    uintptr_t class_data = *(volatile uintptr_t *)(hero + 0x24u);
    int draw_count = 0;
    int draw_hero_index = -1;
    int special_count = 0;
    int special_hero_index = -1;
    char line[320];
    while (special_count < 64 && special[special_count]) {
        if (special[special_count] == hero)
            special_hero_index = special_count;
        ++special_count;
    }
    if (draw_base && draw_end >= draw_base &&
        (draw_end - draw_base) / 0x2Cu < 2048u) {
        draw_count = (int)((draw_end - draw_base) / 0x2Cu);
        while (draw_hero_index < 0 && draw_count > 0) {
            int index;
            for (index = 0; index < draw_count; ++index) {
                if (*(volatile uintptr_t *)
                        (draw_base + (uintptr_t)index * 0x2Cu + 0x28u) ==
                    hero) {
                    draw_hero_index = index;
                    break;
                }
            }
            break;
        }
    }
    snprintf(line, sizeof(line),
             "Arena sample %d: level=%d hero=%08X pos=%08X,%08X,%08X "
             "flags34=%04X b20=%02X upd=%08X slot190=%08X,%08X,%08X "
             "slot0=%08X,%08X,%08X rec=%08X rec30=%08X,%08X,%08X "
             "heroglobal=%08X dispatch=%d presentation=%d views=%d.\n",
             n, *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET),
             (unsigned int)hero,
             (unsigned int)*(volatile uint32_t *)(hero + 0x10u),
             (unsigned int)*(volatile uint32_t *)(hero + 0x14u),
             (unsigned int)*(volatile uint32_t *)(hero + 0x18u),
             (unsigned int)*(volatile uint16_t *)(hero + 0x34u),
             (unsigned int)*(volatile uint8_t *)(hero + 0x20u),
             (unsigned int)*(volatile uint32_t *)(hero + 0x3Cu),
             (unsigned int)*(volatile uint32_t *)(slot0 + 0x190u),
             (unsigned int)*(volatile uint32_t *)(slot0 + 0x194u),
             (unsigned int)*(volatile uint32_t *)(slot0 + 0x198u),
             (unsigned int)*(volatile uint32_t *)(slot0 + 0x0u),
             (unsigned int)*(volatile uint32_t *)(slot0 + 0x4u),
             (unsigned int)*(volatile uint32_t *)(slot0 + 0x8u),
             (unsigned int)record,
             record ? (unsigned int)*(volatile uint32_t *)(record + 0x30u) : 0u,
             record ? (unsigned int)*(volatile uint32_t *)(record + 0x34u) : 0u,
             record ? (unsigned int)*(volatile uint32_t *)(record + 0x38u) : 0u,
             (unsigned int)*(volatile uintptr_t *)(rc3_base + 0x00A0F470u),
             *(volatile int *)(rc3_base + 0x00B539FCu),
             *(volatile int *)(rc3_base + 0x00B539F4u),
             *(volatile int *)(rc3_base + 0x0081558Cu));
    append_log(line);
    snprintf(line, sizeof(line),
             "Arena sample %d lists: special_count=%d hero_index=%d "
             "active=%08X draw=%08X-%08X count=%d hero_index=%d.\n",
             n, special_count, special_hero_index,
             (unsigned int)*(volatile uintptr_t *)
                 (rc3_base + 0x00B8F2ACu),
             (unsigned int)draw_base, (unsigned int)draw_end,
             draw_count, draw_hero_index);
    append_log(line);
    snprintf(line, sizeof(line),
             "Arena sample %d render gate: b20=%02X b31=%02X "
             "bounds=%08X,%08X,%08X radius=%08X cull32=%04X mask=%04X "
             "anim=%02X,%02X,%02X,%02X speed=%08X "
             "class=%08X class8=%02X "
             "model10=%08X draw14=%08X draw18=%08X.\n",
             n,
             (unsigned int)*(volatile uint8_t *)(hero + 0x20u),
             (unsigned int)*(volatile uint8_t *)(hero + 0x31u),
             (unsigned int)*(volatile uint32_t *)(hero + 0x00u),
             (unsigned int)*(volatile uint32_t *)(hero + 0x04u),
             (unsigned int)*(volatile uint32_t *)(hero + 0x08u),
             (unsigned int)*(volatile uint32_t *)(hero + 0x0Cu),
             (unsigned int)*(volatile uint16_t *)(hero + 0x32u),
             (unsigned int)*(volatile uint16_t *)(hero + 0x36u),
             (unsigned int)*(volatile uint8_t *)(hero + 0x40u),
             (unsigned int)*(volatile uint8_t *)(hero + 0x41u),
             (unsigned int)*(volatile uint8_t *)(hero + 0x42u),
             (unsigned int)*(volatile uint8_t *)(hero + 0x43u),
             (unsigned int)*(volatile uint32_t *)(hero + 0x4Cu),
             (unsigned int)class_data,
             class_data
                 ? (unsigned int)*(volatile uint8_t *)(class_data + 0x08u)
                 : 0u,
             class_data
                 ? (unsigned int)*(volatile uintptr_t *)(class_data + 0x10u)
                 : 0u,
             class_data
                 ? (unsigned int)*(volatile uintptr_t *)(class_data + 0x14u)
                 : 0u,
             class_data
                 ? (unsigned int)*(volatile uintptr_t *)(class_data + 0x18u)
                 : 0u);
    append_log(line);
    log_arena_draw_traces();
}

static void start_arena_sampler(uintptr_t hero) {
    arena_sample_hero=hero;
    arena_sample_owner_generation=arena_sample_generation;
    arena_sample_frames=arena_sample_count=0;
    arena_sample_armed=hero!=0;
}

static int arena_owner_chain_valid(uintptr_t *state_out,
                                   uintptr_t *hero_out) {
    if(arena_nodes_owner_valid(state_out,hero_out)) return 1;
    if(arena_turret_owner_valid(state_out,hero_out)) return 1;
    uintptr_t context = *(volatile uintptr_t *)(rc3_data_base +
                                                MAIN_CONTEXT_PTR_DATA_OFFSET);
    uintptr_t slot = rc3_base + 0x009D4B80u;
    uintptr_t record = *(volatile uintptr_t *)(slot + 0x50u);
    uintptr_t state = record ? *(volatile uintptr_t *)(record + 0x70u) : 0;
    uintptr_t hero = *(volatile uintptr_t *)(slot + 0x240u);
    int valid =
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) ==
            arena_target_level &&
        context && *(volatile uint8_t *)(context + 0xC8u) == 1u &&
        *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET) == 1 &&
        record && state && hero &&
        *(volatile uintptr_t *)(state + 0x140u) == hero &&
        *(volatile uintptr_t *)(rc3_base + 0x00A0F470u) == hero;

    if (state_out)
        *state_out = state;
    if (hero_out)
        *hero_out = hero;
    return valid;
}

static void arena_preflight_retail_wrench(void) {
    volatile uint8_t *class_map =
        (volatile uint8_t *)(rc3_base + 0x00B8AF90u);
    uintptr_t resource_table =
        *(volatile uintptr_t *)(rc3_base + 0x00A039C4u);
    uintptr_t resource_object =
        *(volatile uintptr_t *)(rc3_base + 0x00A039C0u);
    uintptr_t current_resource =
        *(volatile uintptr_t *)(rc3_base + 0x00A039B0u);
    int current_slot =
        *(volatile int16_t *)(rc3_base + 0x00A03994u);
    int binder_index =
        *(volatile int16_t *)(rc3_base + 0x00A03992u);
    uint8_t index;
    int16_t bound = -1;
    uintptr_t class_data = 0;
    uintptr_t auxiliary = 0;
    uintptr_t callback = 0;
    int first_match = -1;
    unsigned int matches = 0;
    uintptr_t first_resource = 0;
    unsigned int slot;
    char line[320];

    if (arena_wrench_preflight_attempted ||
        arena_match_phase != ARENA_PHASE_OWNER_BOUND)
        return;
    arena_wrench_preflight_attempted = 1;

    if (resource_table) {
        for (slot = 0; slot < 48u; ++slot) {
            if (*(volatile uint32_t *)(resource_table + 0x240u +
                                       slot * 4u) == 0x0047u) {
                if (first_match < 0) {
                    first_match = (int)slot;
                    first_resource = *(volatile uintptr_t *)(
                        resource_table + 0x180u + slot * 4u);
                }
                ++matches;
            }
        }
    }

    index = class_map[0x0047u];
    if (index != 0xFFu) {
        bound = *(volatile int16_t *)(rc3_base + 0x00B8ADB0u +
                                      index * 2u);
        class_data = *(volatile uintptr_t *)(rc3_base + 0x00B8A540u +
                                             index * 4u);
        auxiliary = *(volatile uintptr_t *)(rc3_base + 0x00B8A900u +
                                            index * 4u);
        callback = *(volatile uintptr_t *)(rc3_base + 0x00B8CF94u +
                                           index * 4u);
    }
    arena_wrench_class_ready =
        index != 0xFFu && bound == 0x0047 && class_data != 0;
    snprintf(line, sizeof(line),
             "Arena phase: wrench resource audit table=%08X object=%08X "
             "current=%08X slot=%d binder=%d matches=%u first=%d "
             "resource=%08X; map=%02X bound=%04X class=%08X "
             "aux=%08X callback=%08X ready=%d.\n",
             (unsigned int)resource_table, (unsigned int)resource_object,
             (unsigned int)current_resource, current_slot, binder_index,
             matches, first_match, (unsigned int)first_resource,
             index, (unsigned int)(uint16_t)bound,
             (unsigned int)class_data, (unsigned int)auxiliary,
             (unsigned int)callback, arena_wrench_class_ready);
    append_log(line);
}

static void __attribute__((unused)) sync_arena_player_to_hero(void) {
    static const uint32_t metropolis_spawn_position[2][3] = {
        {0x4441DC38u, 0x43DE39F4u, 0x43A7A664u},
        {0x4437D489u, 0x4369435Eu, 0x43A7A664u}
    };
    uintptr_t context = *(volatile uintptr_t *)(rc3_data_base +
                                                MAIN_CONTEXT_PTR_DATA_OFFSET);
    uintptr_t slot = rc3_base + 0x009D4B80u;
    uintptr_t record = *(volatile uintptr_t *)(slot + 0x50u);
    uintptr_t hero = *(volatile uintptr_t *)(slot + 0x240u);
    uintptr_t player_state =
        record ? *(volatile uintptr_t *)(record + 0x70u) : 0;
    uintptr_t global_camera = rc3_base + 0x00A0CEB0u;
    float x;
    float y;
    float z;
    float w;
    float forward_x;
    float forward_y;
    float forward_z;
    float up_x;
    float up_y;
    float up_z;
    float camera_x;
    float camera_y;
    float camera_z;
    if (*(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) !=
            arena_target_level ||
        !context || !*(volatile uint8_t *)(context + 0xC8u) ||
        *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET) != 1 ||
        !record || !player_state || !hero ||
        *(volatile uintptr_t *)(player_state + 0x140u) != hero)
        return;

    if (!arena_final_record_seeded &&
        *(volatile int *)(rc3_base + PRESENTATION_CURRENT_OFFSET) == 0) {
        unsigned int team = local_team_index & 1u;
        uint32_t spawn_x = metropolis_spawn_position[team][0];
        uint32_t spawn_y = metropolis_spawn_position[team][1];
        uint32_t spawn_z = metropolis_spawn_position[team][2];
        *(volatile uint32_t *)(player_state + 0x60u) = spawn_x;
        *(volatile uint32_t *)(player_state + 0x64u) = spawn_y;
        *(volatile uint32_t *)(player_state + 0x68u) = spawn_z;
        *(volatile uint32_t *)(player_state + 0x6Cu) =
            *(volatile uint32_t *)(record + 0x3Cu);
        *(volatile uint32_t *)(player_state + 0x70u) = spawn_x;
        *(volatile uint32_t *)(player_state + 0x74u) = spawn_y;
        *(volatile uint32_t *)(player_state + 0x78u) = spawn_z;
        *(volatile uint32_t *)(player_state + 0x7Cu) =
            *(volatile uint32_t *)(record + 0x3Cu);
        *(volatile uint32_t *)(player_state + 0x80u) = spawn_x;
        *(volatile uint32_t *)(player_state + 0x84u) = spawn_y;
        *(volatile uint32_t *)(player_state + 0x88u) = spawn_z;
        *(volatile uint32_t *)(player_state + 0x8Cu) =
            *(volatile uint32_t *)(record + 0x3Cu);
        *(volatile uint32_t *)(player_state + 0x90u) = spawn_x;
        *(volatile uint32_t *)(player_state + 0x94u) = spawn_y;
        *(volatile uint32_t *)(player_state + 0x98u) = spawn_z;
        *(volatile uint32_t *)(player_state + 0x9Cu) =
            *(volatile uint32_t *)(record + 0x3Cu);
        *(volatile uint32_t *)(player_state + 0xB0u) = spawn_x;
        *(volatile uint32_t *)(player_state + 0xB4u) = spawn_y;
        *(volatile uint32_t *)(player_state + 0xB8u) = spawn_z;
        *(volatile uint32_t *)(player_state + 0xBCu) =
            *(volatile uint32_t *)(record + 0x3Cu);
        arena_final_record_seeded = 1;
        append_log("Arena player sync: seeded authoritative player-state transform.\n");
    }

    if (arena_controller_position_valid) {
        x = arena_controller_position[0];
        y = arena_controller_position[1];
        z = arena_controller_position[2];
        w = arena_controller_position[3];
    } else {
        x = *(volatile float *)(player_state + 0x60u);
        y = *(volatile float *)(player_state + 0x64u);
        z = *(volatile float *)(player_state + 0x68u);
        w = *(volatile float *)(player_state + 0x6Cu);
    }
    *(volatile float *)(player_state + 0x60u) = x;
    *(volatile float *)(player_state + 0x64u) = y;
    *(volatile float *)(player_state + 0x68u) = z;
    *(volatile float *)(player_state + 0x6Cu) = w;
    *(volatile float *)(hero + 0x10u) = x;
    *(volatile float *)(hero + 0x14u) = y;
    *(volatile float *)(hero + 0x18u) = z;
    *(volatile float *)(hero + 0x1Cu) = w;
    ((void (*)(uintptr_t))((rc3_base + 0x000B4C28u) | 1u))(hero);
    if (*(volatile int *)(rc3_base + PRESENTATION_CURRENT_OFFSET) == 0)
        ((void (*)(uintptr_t))((rc3_base + 0x000B683Au) | 1u))(hero);
    if (*(volatile uint8_t *)(rc3_base + 0x007FBC70u)) {
        uintptr_t renderer =
            *(volatile uintptr_t *)(rc3_base + 0x007FBFF4u);
        uintptr_t visibility =
            renderer ? *(volatile uintptr_t *)(renderer + 0x29Cu) : 0;
        uint16_t mask = *(volatile uint16_t *)(hero + 0x36u);
        unsigned int index = mask >> 8;
        unsigned int bit = mask & 0xFFu;
        if (visibility &&
            !(*(volatile uint8_t *)(visibility + index) & bit)) {
            unsigned int active_index;
            for (active_index = 0; active_index < 256u; ++active_index) {
                unsigned int active =
                    *(volatile uint8_t *)(visibility + active_index);
                if (active) {
                    unsigned int active_bit = active & (~active + 1u);
                    *(volatile uint16_t *)(hero + 0x36u) =
                        (uint16_t)((active_index << 8) | active_bit);
                    if (!arena_visibility_repair_logged) {
                        char line[144];
                        snprintf(line, sizeof(line),
                                 "Arena hero render: visibility mask %04X "
                                 "repaired to %04X.\n",
                                 mask,
                                 (unsigned int)*(volatile uint16_t *)
                                     (hero + 0x36u));
                        append_log(line);
                        arena_visibility_repair_logged = 1;
                    }
                    break;
                }
            }
        }
    }

    forward_x = *(volatile float *)(hero + 0xC0u);
    forward_y = *(volatile float *)(hero + 0xC4u);
    forward_z = *(volatile float *)(hero + 0xC8u);
    up_x = *(volatile float *)(hero + 0xE0u);
    up_y = *(volatile float *)(hero + 0xE4u);
    up_z = *(volatile float *)(hero + 0xE8u);
    if (forward_x == 0.0f && forward_y == 0.0f && forward_z == 0.0f)
        forward_y = 1.0f;
    if (up_x == 0.0f && up_y == 0.0f && up_z == 0.0f)
        up_z = 1.0f;
    camera_x = x - forward_x * 6.0f + up_x * 2.5f;
    camera_y = y - forward_y * 6.0f + up_y * 2.5f;
    camera_z = z - forward_z * 6.0f + up_z * 2.5f;
    if (!arena_free_camera_initialized) {
        arena_free_camera_seed[0] = camera_x;
        arena_free_camera_seed[1] = camera_y;
        arena_free_camera_seed[2] = camera_z;
        arena_free_camera_seed[3] = w;
        arena_free_camera_seed_forward[0] = x - camera_x;
        arena_free_camera_seed_forward[1] = y - camera_y;
        arena_free_camera_seed_forward[2] = z - camera_z;
        arena_free_camera_seed_right[0] =
            arena_free_camera_seed_forward[1];
        arena_free_camera_seed_right[1] =
            -arena_free_camera_seed_forward[0];
        arena_free_camera_seed_right[2] = 0.0f;
        arena_free_camera_seed_up[0] =
            arena_free_camera_seed_right[1] *
            arena_free_camera_seed_forward[2];
        arena_free_camera_seed_up[1] =
            -arena_free_camera_seed_right[0] *
            arena_free_camera_seed_forward[2];
        arena_free_camera_seed_up[2] =
            arena_free_camera_seed_right[0] *
                arena_free_camera_seed_forward[1] -
            arena_free_camera_seed_right[1] *
                arena_free_camera_seed_forward[0];
        arena_free_camera_seed_valid = 1;
    }
    __sync_synchronize();

    if (arena_player_sync_calls < 6 || arena_free_camera_log_calls < 6) {
        char line[224];
        snprintf(line, sizeof(line),
                 "Arena player sync: call=%d record=%08X hero=%08X "
                 "position=%08X,%08X,%08X controller=%08X,%08X,%08X "
                 "camera=%08X,%08X,%08X.\n",
                 arena_player_sync_calls, (unsigned int)record,
                 (unsigned int)hero,
                 (unsigned int)*(volatile uint32_t *)(hero + 0x10u),
                 (unsigned int)*(volatile uint32_t *)(hero + 0x14u),
                 (unsigned int)*(volatile uint32_t *)(hero + 0x18u),
                 (unsigned int)*(volatile uint32_t *)(slot + 0x190u),
                 (unsigned int)*(volatile uint32_t *)(slot + 0x194u),
                 (unsigned int)*(volatile uint32_t *)(slot + 0x198u),
                 (unsigned int)*(volatile uint32_t *)(global_camera + 0x80u),
                 (unsigned int)*(volatile uint32_t *)(global_camera + 0x84u),
                 (unsigned int)*(volatile uint32_t *)(global_camera + 0x88u));
        append_log(line);
        ++arena_free_camera_log_calls;
    }
    ++arena_player_sync_calls;
}

/* 0x81107BF2 publishes the temporary Hero transform into the fixed camera
 * anchor before the plugin applies the authored arena spawn.  Refresh the
 * same retained fields exactly once before 0x81108644 builds the view. */
static void seed_arena_camera_anchor(uintptr_t hero) {
    uintptr_t fixed_state = rc3_base + 0x00A0CEB0u;
    uintptr_t mirror = rc3_base + 0x00A038E0u;
    uint32_t before_position[4];
    uint32_t before_basis[4];
    int index;
    char line[384];

    if (!hero || arena_camera_anchor_seeded)
        return;

    for (index = 0; index < 4; ++index) {
        before_position[index] =
            *(volatile uint32_t *)(fixed_state + 0x80u + index * 4u);
        before_basis[index] =
            *(volatile uint32_t *)(fixed_state + 0x90u + index * 4u);
        *(volatile uint32_t *)(fixed_state + 0x80u + index * 4u) =
            *(volatile uint32_t *)(hero + 0x10u + index * 4u);
        *(volatile uint32_t *)(mirror + index * 4u) =
            *(volatile uint32_t *)(hero + 0x10u + index * 4u);
        *(volatile uint32_t *)(fixed_state + 0x90u + index * 4u) =
            *(volatile uint32_t *)(hero + 0xF0u + index * 4u);
        *(volatile uint32_t *)(mirror + 0x10u + index * 4u) =
            *(volatile uint32_t *)(hero + 0xF0u + index * 4u);
    }
    __sync_synchronize();
    arena_camera_anchor_seeded = 1;
    snprintf(line, sizeof(line),
             "Arena camera anchor: direction=%08X,%08X,%08X,%08X "
             "position %08X,%08X,%08X,%08X -> "
             "%08X,%08X,%08X,%08X basis "
             "%08X,%08X,%08X,%08X -> %08X,%08X,%08X,%08X.\n",
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x20u),
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x24u),
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x28u),
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x2Cu),
             before_position[0], before_position[1],
             before_position[2], before_position[3],
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x80u),
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x84u),
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x88u),
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x8Cu),
             before_basis[0], before_basis[1], before_basis[2], before_basis[3],
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x90u),
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x94u),
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x98u),
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x9Cu));
    append_log(line);
}

static uintptr_t slot_probe_hook_2(uintptr_t a0, uintptr_t a1,
                                   uintptr_t a2, uintptr_t a3) {
    uintptr_t result;
    int verbose = slot_probe_calls[2] < 4;
    uintptr_t context = *(volatile uintptr_t *)(rc3_data_base +
                                                MAIN_CONTEXT_PTR_DATA_OFFSET);
    if (verbose)
        slot_probe_log(2, "enter");
    if (state39_suppress_single_player_stages) {
        ++slot_probe_calls[2];
        return 0;
    }
    if (arena_pre_slot_owner_bind_active && context &&
        *(volatile uint8_t *)(context + 0xC8u) &&
        !*(volatile uintptr_t *)(rc3_base + 0x009D4B80u + 0x240u))
        arena_hero_bootstrap();
    result = continue_slot_probe(2, a0, a1, a2, a3);
    if (!arena_post_slot_hero_positioned && context &&
        *(volatile uint8_t *)(context + 0xC8u)) {
        uintptr_t slot = rc3_base + 0x009D4B80u;
        uintptr_t record = *(volatile uintptr_t *)(slot + 0x50u);
        uintptr_t player_state =
            record ? *(volatile uintptr_t *)(record + 0x70u) : 0;
        uintptr_t hero = *(volatile uintptr_t *)(slot + 0x240u);
        uintptr_t state_hero =
            player_state ? *(volatile uintptr_t *)(player_state + 0x140u) : 0;

        if (record && player_state && hero && state_hero == hero) {
            unsigned int team = local_team_index & 1u;
            uint32_t before_x = *(volatile uint32_t *)(hero + 0x10u);
            uint32_t before_y = *(volatile uint32_t *)(hero + 0x14u);
            uint32_t before_z = *(volatile uint32_t *)(hero + 0x18u);
            uint32_t x;
            uint32_t y;
            uint32_t z;
            uintptr_t global_camera = rc3_base + 0x00A0CEB0u;
            uint32_t camera_before_x =
                *(volatile uint32_t *)(slot + 0x190u);
            uint32_t camera_before_y =
                *(volatile uint32_t *)(slot + 0x194u);
            uint32_t camera_before_z =
                *(volatile uint32_t *)(slot + 0x198u);
            char line[256];

            /* The authored transform was applied before the one-shot view
             * constructor.  After native slot publication, the slot/record
             * coordinates are view-domain state and must not be copied back
             * into Hero.  Only validate and finish non-transform ownership. */
            x = *(volatile uint32_t *)(hero + 0x10u);
            y = *(volatile uint32_t *)(hero + 0x14u);
            z = *(volatile uint32_t *)(hero + 0x18u);
            *(volatile uint8_t *)(hero + 0x30u) = 0xFFu;
            *(volatile uint8_t *)(hero + 0x31u) = 1u;
            *(volatile uint16_t *)(hero + 0x32u) = 0x00FFu;
            *(volatile uint16_t *)(hero + 0x34u) |= 0x106Eu;
            *(volatile uint8_t *)(hero + 0x62u) = 0;
            *(volatile uint8_t *)(hero + 0x7Eu) |= 0x82u;
            if (*(volatile uintptr_t *)(hero + 0x68u)) {
                uintptr_t pvar = *(volatile uintptr_t *)(hero + 0x68u);
                *(volatile uintptr_t *)(pvar + 0x00u) = pvar + 0x30u;
                *(volatile uint32_t *)(pvar + 0x30u) =
                    *(volatile uint32_t *)(hero + 0x2Cu);
                *(volatile uint16_t *)(pvar + 0x34u) = 15u;
                *(volatile uint8_t *)(pvar + 0x3Eu) = 1u;
                *(volatile uint32_t *)(pvar + 0x40u) = 0x3F266666u;
            }
            if (*(volatile uintptr_t *)(hero + 0x24u))
                *(volatile uint8_t *)
                    (*(volatile uintptr_t *)(hero + 0x24u) + 0x46u) = 5u;
            if (*(volatile uintptr_t *)(hero + 0x24u) &&
                *(volatile uint8_t *)
                    (*(volatile uintptr_t *)(hero + 0x24u) + 0x0Cu) != 0)
                ((void (*)(uintptr_t, unsigned int, unsigned int))
                    ((rc3_base + 0x00181242u) | 1u))(hero, 0u, 0u);
            ((void (*)(uintptr_t))((rc3_base + 0x000B4C28u) | 1u))(hero);
            __sync_synchronize();
            snprintf(line, sizeof(line),
                     "Arena hero init: class_data=%08X pvar=%08X model=%08X "
                     "class_update=%08X moby_update=%08X moby_model=%08X "
                     "mode=%02X state=%02X flags=%04X.\n",
                     (unsigned int)*(volatile uintptr_t *)(hero + 0x24u),
                     (unsigned int)*(volatile uintptr_t *)(hero + 0x68u),
                     *(volatile uintptr_t *)(hero + 0x24u)
                         ? (unsigned int)*(volatile uintptr_t *)
                             (*(volatile uintptr_t *)(hero + 0x24u) + 0x10u)
                         : 0u,
                     *(volatile uintptr_t *)(hero + 0x24u)
                         ? (unsigned int)*(volatile uintptr_t *)
                             (*(volatile uintptr_t *)(hero + 0x24u) + 0x40u)
                         : 0u,
                     (unsigned int)*(volatile uintptr_t *)(hero + 0x78u),
                     (unsigned int)*(volatile uintptr_t *)(hero + 0x98u),
                     (unsigned int)*(volatile uint8_t *)(hero + 0x7Eu),
                     (unsigned int)*(volatile uint8_t *)(hero + 0x31u),
                     (unsigned int)*(volatile uint16_t *)(hero + 0x34u));
            append_log(line);
            snprintf(line, sizeof(line),
                     "Arena hero render: scale=%08X anim=%08X time=%08X "
                     "speed=%08X duration=%08X frame0=%08X frame1=%08X "
                     "update=%08X owner=%08X.\n",
                     (unsigned int)*(volatile uint32_t *)(hero + 0x2Cu),
                     (unsigned int)*(volatile uint32_t *)(hero + 0x40u),
                     (unsigned int)*(volatile uint32_t *)(hero + 0x44u),
                     (unsigned int)*(volatile uint32_t *)(hero + 0x48u),
                     (unsigned int)*(volatile uint32_t *)(hero + 0x4Cu),
                     (unsigned int)*(volatile uintptr_t *)(hero + 0x58u),
                     (unsigned int)*(volatile uintptr_t *)(hero + 0x5Cu),
                     (unsigned int)*(volatile uintptr_t *)(hero + 0x78u),
                     (unsigned int)*(volatile uintptr_t *)(hero + 0x90u));
            append_log(line);
            if (*(volatile uintptr_t *)(hero + 0x98u)) {
                uintptr_t model = *(volatile uintptr_t *)(hero + 0x98u);
                snprintf(line, sizeof(line),
                         "Arena hero model: %08X header=%08X,%08X,%08X,%08X,"
                         "%08X,%08X,%08X,%08X.\n",
                         (unsigned int)model,
                         (unsigned int)*(volatile uint32_t *)(model + 0x00u),
                         (unsigned int)*(volatile uint32_t *)(model + 0x04u),
                         (unsigned int)*(volatile uint32_t *)(model + 0x08u),
                         (unsigned int)*(volatile uint32_t *)(model + 0x0Cu),
                         (unsigned int)*(volatile uint32_t *)(model + 0x10u),
                         (unsigned int)*(volatile uint32_t *)(model + 0x14u),
                         (unsigned int)*(volatile uint32_t *)(model + 0x18u),
                         (unsigned int)*(volatile uint32_t *)(model + 0x1Cu));
                append_log(line);
            }
            ((VoidFn)((rc3_base + 0x0017F4FCu) | 1u))();
            append_log("Arena hero: rebuilt retained Moby draw list after dynamic spawn.\n");
            {
                volatile uintptr_t *special =
                    (volatile uintptr_t *)(rc3_base + 0x00BABEACu);
                int special_count = 0;
                int special_hero_index = -1;
                while (special_count < 64 && special[special_count]) {
                    if (special[special_count] == hero)
                        special_hero_index = special_count;
                    ++special_count;
                }
                if (special_hero_index < 0 && special_count < 63) {
                    special[special_count] = hero;
                    special[special_count + 1] = 0;
                    special_hero_index = special_count;
                    ++special_count;
                    append_log("Arena hero: appended missing Hero to retained special list.\n");
                }
                snprintf(line, sizeof(line),
                         "Arena hero special list: count=%d hero_index=%d.\n",
                         special_count, special_hero_index);
                append_log(line);
            }
            snprintf(line, sizeof(line),
                     "Arena hero lists: special=%08X,%08X,%08X,%08X "
                     "active=%08X hero_next=%08X update=%08X "
                     "mode=%02X flags=%04X.\n",
                     (unsigned int)*(volatile uintptr_t *)
                         (rc3_base + 0x00BABEACu),
                     (unsigned int)*(volatile uintptr_t *)
                         (rc3_base + 0x00BABEB0u),
                     (unsigned int)*(volatile uintptr_t *)
                         (rc3_base + 0x00BABEB4u),
                     (unsigned int)*(volatile uintptr_t *)
                         (rc3_base + 0x00BABEB8u),
                     (unsigned int)*(volatile uintptr_t *)
                         (rc3_base + 0x00B8F2ACu),
                     (unsigned int)*(volatile uintptr_t *)(hero + 0x28u),
                     (unsigned int)*(volatile uintptr_t *)(hero + 0x64u),
                     (unsigned int)*(volatile uint8_t *)(hero + 0x7Eu),
                     (unsigned int)*(volatile uint16_t *)(hero + 0x34u));
            append_log(line);
            append_log("Arena hero: preserving the sole pre-slot native view "
                       "and its controller record.\n");
            arena_controller_position[0] =
                *(volatile float *)(player_state + 0x60u);
            arena_controller_position[1] =
                *(volatile float *)(player_state + 0x64u);
            arena_controller_position[2] =
                *(volatile float *)(player_state + 0x68u);
            arena_controller_position[3] =
                *(volatile float *)(player_state + 0x6Cu);
            arena_controller_position_valid = 1;
            snprintf(line, sizeof(line),
                     "Arena post-slot hero: record=%08X state=%08X hero=%08X "
                     "before=%08X,%08X,%08X after=%08X,%08X,%08X "
                     "state60=%08X,%08X,%08X state130=%08X "
                     "state1AC=%08X state1B0=%08X.\n",
                     (unsigned int)record, (unsigned int)player_state,
                     (unsigned int)hero, (unsigned int)before_x,
                     (unsigned int)before_y, (unsigned int)before_z,
                     (unsigned int)*(volatile uint32_t *)(hero + 0x10u),
                     (unsigned int)*(volatile uint32_t *)(hero + 0x14u),
                     (unsigned int)*(volatile uint32_t *)(hero + 0x18u),
                     (unsigned int)*(volatile uint32_t *)(player_state + 0x60u),
                     (unsigned int)*(volatile uint32_t *)(player_state + 0x64u),
                     (unsigned int)*(volatile uint32_t *)(player_state + 0x68u),
                     (unsigned int)*(volatile uint32_t *)(player_state + 0x130u),
                     (unsigned int)*(volatile uint32_t *)(player_state + 0x1ACu),
                     (unsigned int)*(volatile uint32_t *)(player_state + 0x1B0u));
            append_log(line);
            snprintf(line, sizeof(line),
                     "Arena spawn: Player Config cuboid=%u team=%u "
                     "Hero position=%08X,%08X,%08X retained from pre-slot bind.\n",
                     team ? 0u : 1u, local_team_index,
                     (unsigned int)x, (unsigned int)y,
                     (unsigned int)z);
            append_log(line);
            snprintf(line, sizeof(line),
                     "Arena camera seed: slot190=%08X,%08X,%08X -> "
                     "%08X,%08X,%08X from Hero spawn; global=%08X.\n",
                     (unsigned int)camera_before_x,
                     (unsigned int)camera_before_y,
                     (unsigned int)camera_before_z,
                     (unsigned int)*(volatile uint32_t *)(slot + 0x190u),
                     (unsigned int)*(volatile uint32_t *)(slot + 0x194u),
                     (unsigned int)*(volatile uint32_t *)(slot + 0x198u),
                     (unsigned int)global_camera);
            append_log(line);
            arena_post_slot_hero_positioned = 1;
            arena_match_phase = ARENA_PHASE_OWNER_BOUND;
            append_log("Arena phase: OWNER_BOUND after one-shot Blue-team "
                       "spawn release.\n");
        } else {
            append_log("Arena post-slot hero: incomplete player chain; placement skipped.\n");
        }
    }
    if (verbose)
        slot_probe_log(2, "exit");
    ++slot_probe_calls[2];
    return result;
}
DEFINE_SLOT_PROBE(3)
DEFINE_SLOT_PROBE(4)

static void *const slot_probe_hooks[SLOT_PROBE_COUNT] = {
    slot_probe_hook_0, slot_probe_hook_1, slot_probe_hook_2,
    slot_probe_hook_3, slot_probe_hook_4
};

static void install_slot_probes(void) {
    int index;
    int failures = 0;
    for (index = 0; index < SLOT_PROBE_COUNT; ++index) {
        slot_probe_uids[index] = taiHookFunctionOffset(
            &slot_probe_refs[index], rc3_modid, 0, slot_probe_offsets[index],
            1, slot_probe_hooks[index]);
        if (slot_probe_uids[index] < 0)
            ++failures;
    }
    append_log(failures ? "Slot probe: one or more hooks failed.\n"
                        : "Slot probe: v23 bracket hooks installed.\n");
}

static void release_slot_probes(void) {
    int index;
    for (index = SLOT_PROBE_COUNT - 1; index >= 0; --index) {
        if (slot_probe_uids[index] >= 0) {
            taiHookRelease(slot_probe_uids[index], slot_probe_refs[index]);
            slot_probe_uids[index] = -1;
        }
    }
}

static void continue_player_object_callback(uintptr_t object) {
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)player_object_callback_ref;
    struct _tai_hook_user *next = (struct _tai_hook_user *)current->next;
    PlayerObjectCallbackFn function =
        (PlayerObjectCallbackFn)(next ? next->func : current->old);
    function(object);
}

static void player_object_callback_hook(uintptr_t object) {
    unsigned int player = 0xFFFFFFFFu;
    uintptr_t slot = 0;
    uintptr_t attached = 0;
    char line[160];

    if (object)
        player = *(volatile uint8_t *)(object + 0xBCu);
    if (player < 4u) {
        slot = rc3_base + 0x009D4B80u + (uintptr_t)player * 0x460u;
        attached = *(volatile uintptr_t *)(slot + 0x240u);
        if (!attached) {
            unsigned int bit = 1u << player;
            if (!(player_object_missing_mask & bit)) {
                player_object_missing_mask |= bit;
                snprintf(line, sizeof(line),
                         "Player object guard: player=%u object=%08X "
                         "slot=%08X attached240=null; skipped.\n",
                         player, (unsigned int)object, (unsigned int)slot);
                append_log(line);
            }
            return;
        }
    }
    continue_player_object_callback(object);
}

static void continue_player_position_setup(int player, int use_camera) {
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)player_position_setup_ref;
    struct _tai_hook_user *next = (struct _tai_hook_user *)current->next;
    PlayerPositionSetupFn function =
        (PlayerPositionSetupFn)(next ? next->func : current->old);
    function(player, use_camera);
}

/* Multiplayer player construction normally installs a camera/target object
 * at player_state + 0x140 before this placement pass.  The Vita port retained
 * the placement pass but stripped the lobby/match constructors that populate
 * that pointer.  Log the exact chain and skip only the unsafe calculation so
 * the next missing dependency can be identified from a clean retail core. */
static void player_position_setup_hook(int player, int use_camera) {
    uintptr_t slot = rc3_base + 0x009D4B80u;
    uintptr_t record = 0;
    uintptr_t player_state = 0;
    uintptr_t target = 0;
    char line[192];

    if ((unsigned int)player < 4u) {
        slot += (uintptr_t)player * 0x460u;
        record = *(volatile uintptr_t *)(slot + 0x50u);
        if (record)
            player_state = *(volatile uintptr_t *)(record + 0x70u);
        if (player_state)
            target = *(volatile uintptr_t *)(player_state + 0x140u);
    }

    if (use_camera && player_state && !target) {
        snprintf(line, sizeof(line),
                 "Player setup guard: player=%d slot=%08X record=%08X "
                 "state=%08X target140=null; skipped.\n",
                 player, (unsigned int)slot, (unsigned int)record,
                 (unsigned int)player_state);
        append_log(line);
        return;
    }
    continue_player_position_setup(player, use_camera);
}

static int install_player_position_guard(void) {
    if (player_position_setup_hook_uid >= 0)
        return 0;
    player_position_setup_hook_uid = taiHookFunctionOffset(
        &player_position_setup_ref, rc3_modid, 0,
        PLAYER_POSITION_SETUP_OFFSET, 1, player_position_setup_hook);
    if (player_position_setup_hook_uid < 0) {
        append_log("Player setup guard: hook installation failed.\n");
        return -1;
    }
    append_log("Player setup guard: installed for arena transition.\n");
    return 0;
}

static int install_player_object_guard(void) {
    if (player_object_callback_hook_uid >= 0)
        return 0;
    player_object_missing_mask = 0;
    player_object_callback_hook_uid = taiHookFunctionOffset(
        &player_object_callback_ref, rc3_modid, 0,
        PLAYER_OBJECT_CALLBACK_OFFSET, 1, player_object_callback_hook);
    if (player_object_callback_hook_uid < 0) {
        append_log("Player object guard: hook installation failed.\n");
        return -1;
    }
    append_log("Player object guard: installed for arena transition.\n");
    return 0;
}

static uintptr_t allocator_list_next_hook(uintptr_t node) {
    volatile uintptr_t *head_ptr =
        (volatile uintptr_t *)(rc3_base + 0x0089DDD4u);
    char line[192];
    struct _tai_hook_user *current;
    struct _tai_hook_user *next;
    AllocatorListNextFn function;

    if (node >= 0x80000000u && node < 0xA0000000u) {
        uint32_t slot = *(volatile uint32_t *)(node + 0x48u);
        /* The list head must refer to an allocator node whose +0x48 field is
         * a small one-based table index.  Level 44 instead leaves the head
         * pointing into float-heavy geometry at 0x8B043F20. */
        if (slot > 0x00010000u) {
            const volatile uint32_t *words =
                (const volatile uint32_t *)node;
            *head_ptr = 0;
            __sync_synchronize();
            if (!allocator_bad_link_seen) {
                allocator_bad_link_seen = 1;
                snprintf(line, sizeof(line),
                         "Allocator repair: cleared head node=%08X "
                         "slot=%08X w0=%08X w1=%08X w16=%08X.\n",
                         (unsigned int)node, (unsigned int)slot,
                         (unsigned int)words[0], (unsigned int)words[1],
                         (unsigned int)words[16]);
                append_log(line);
            }
            return 0;
        }
    }

    current = (struct _tai_hook_user *)allocator_list_next_ref;
    next = (struct _tai_hook_user *)current->next;
    function = (AllocatorListNextFn)(next ? next->func : current->old);
    return function(node);
}

static int install_allocator_guard(void) {
    if (allocator_list_next_hook_uid >= 0)
        return 0;
    allocator_bad_link_seen = 0;
    allocator_list_next_hook_uid = taiHookFunctionOffset(
        &allocator_list_next_ref, rc3_modid, 0,
        ALLOCATOR_LIST_NEXT_OFFSET, 1, allocator_list_next_hook);
    if (allocator_list_next_hook_uid < 0) {
        append_log("Allocator repair: hook installation failed.\n");
        return -1;
    }
    append_log("Allocator repair: installed for arena transition.\n");
    return 0;
}

static uintptr_t continue_arena_stage(int index, uintptr_t a0, uintptr_t a1,
                                      uintptr_t a2, uintptr_t a3) {
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)arena_stage_refs[index];
    struct _tai_hook_user *next = (struct _tai_hook_user *)current->next;
    ArenaStageFn function = (ArenaStageFn)(next ? next->func : current->old);
    return function(a0, a1, a2, a3);
}

#define DEFINE_ARENA_STAGE_HOOK(index, name)                              \
    static uintptr_t arena_stage_hook_##index(                            \
        uintptr_t a0, uintptr_t a1, uintptr_t a2, uintptr_t a3) {         \
        uintptr_t result;                                                 \
        if (arena_stage_trace_active)                                     \
            append_log("Arena stage: " name " entered.\n");             \
        result = continue_arena_stage(index, a0, a1, a2, a3);             \
        if (arena_stage_trace_active)                                     \
            append_log("Arena stage: " name " returned.\n");            \
        return result;                                                    \
    }

DEFINE_ARENA_STAGE_HOOK(0, "ready gate")
DEFINE_ARENA_STAGE_HOOK(1, "transition delay")
DEFINE_ARENA_STAGE_HOOK(2, "task reset")
DEFINE_ARENA_STAGE_HOOK(3, "front-end close")
DEFINE_ARENA_STAGE_HOOK(4, "scene close")
DEFINE_ARENA_STAGE_HOOK(5, "transition prepare")
DEFINE_ARENA_STAGE_HOOK(6, "local session finalize")
DEFINE_ARENA_STAGE_HOOK(7, "state cleanup")
DEFINE_ARENA_STAGE_HOOK(8, "render reset")
DEFINE_ARENA_STAGE_HOOK(9, "level bind")
DEFINE_ARENA_STAGE_HOOK(10, "callback setup")
DEFINE_ARENA_STAGE_HOOK(11, "transition finalize")
DEFINE_ARENA_STAGE_HOOK(12, "multiplayer loader init")

static uintptr_t arena_stage_hook_13(uintptr_t a0, uintptr_t a1,
                                     uintptr_t a2, uintptr_t a3) {
    volatile int *timer = (volatile int *)(rc3_base + 0x00FBBF80u);
    volatile int *state = (volatile int *)(rc3_base + 0x00FBBF84u);
    uintptr_t original_signal = a0;
    uintptr_t slot = rc3_base + 0x009D4B80u;
    uintptr_t record = *(volatile uintptr_t *)(slot + 0x50u);
    uintptr_t player_state =
        record ? *(volatile uintptr_t *)(record + 0x70u) : 0;
    uintptr_t hero = *(volatile uintptr_t *)(slot + 0x240u);
    uintptr_t state_hero =
        player_state ? *(volatile uintptr_t *)(player_state + 0x140u) : 0;
    uintptr_t context = *(volatile uintptr_t *)(rc3_data_base +
                                                MAIN_CONTEXT_PTR_DATA_OFFSET);
    int current_level =
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET);
    int player_count =
        *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET);
    int ready = arena_gate_override_active && *state == 3 &&
                current_level == arena_target_level && context &&
                *(volatile uint8_t *)(context + 0xC8u) &&
                player_count == 1 && record && player_state && hero &&
                state_hero == hero;
    char line[256];

    if (ready) {
        if (!arena_gate_hero_positioned) {
            snprintf(line, sizeof(line),
                     "Arena gate owner-ready: slot_view=%08X,%08X,%08X "
                     "hero=%08X,%08X,%08X; no late transform rewrite.\n",
                     (unsigned int)*(volatile uint32_t *)(slot + 0x00u),
                     (unsigned int)*(volatile uint32_t *)(slot + 0x04u),
                     (unsigned int)*(volatile uint32_t *)(slot + 0x08u),
                     (unsigned int)*(volatile uint32_t *)(hero + 0x10u),
                     (unsigned int)*(volatile uint32_t *)(hero + 0x14u),
                     (unsigned int)*(volatile uint32_t *)(hero + 0x18u));
            append_log(line);
            arena_gate_hero_positioned = 1;
        }
        a0 = 1;
    }

    uintptr_t result = continue_arena_stage(13, a0, a1, a2, a3);
    int current_state = *state;
    int current_result = (int)result;

    if (arena_stage_trace_active &&
        (current_state != arena_last_mp_update_state ||
         current_result != arena_last_mp_update_result)) {
        char line[144];
        snprintf(line, sizeof(line),
                 "Arena gate: result=%d state=%d timer=%d signal=%lu "
                 "original=%lu ready=%d.\n",
                 current_result, current_state, *timer, (unsigned long)a0,
                 (unsigned long)original_signal, ready);
        append_log(line);
        arena_last_mp_update_state = current_state;
        arena_last_mp_update_result = current_result;
    }
    if (arena_gate_override_active && current_result == 1) {
        arena_gate_override_active = 0;
        append_log("Arena gate: staging completed through retained update.\n");
    }
    return result;
}

static void *const arena_stage_hooks[ARENA_STAGE_COUNT] = {
    arena_stage_hook_0, arena_stage_hook_1, arena_stage_hook_2,
    arena_stage_hook_3, arena_stage_hook_4, arena_stage_hook_5,
    arena_stage_hook_6, arena_stage_hook_7, arena_stage_hook_8,
    arena_stage_hook_9, arena_stage_hook_10, arena_stage_hook_11,
    arena_stage_hook_12, arena_stage_hook_13
};

static const uint32_t arena_stage_offsets[ARENA_STAGE_COUNT] = {
    ARENA_STAGE_READY_OFFSET,
    0,
    0,
    ARENA_STAGE_FRONTEND_CLOSE_OFFSET,
    ARENA_STAGE_SCENE_CLOSE_OFFSET,
    ARENA_STAGE_PREPARE_OFFSET,
    ARENA_STAGE_SESSION_OFFSET,
    ARENA_STAGE_STATE_CLEAN_OFFSET,
    0,
    0,
    ARENA_STAGE_CALLBACK_SETUP_OFFSET,
    0,
    ARENA_STAGE_MP_INIT_OFFSET,
    ARENA_STAGE_MP_UPDATE_OFFSET
};

static int install_arena_stage_hooks(void) {
    int index;
    int failures = 0;
    char line[112];
    for (index = 0; index < ARENA_STAGE_COUNT; ++index) {
        if (!arena_stage_offsets[index])
            continue;
        if (arena_stage_hook_uids[index] >= 0)
            continue;
        arena_stage_hook_uids[index] = taiHookFunctionOffset(
            &arena_stage_refs[index], rc3_modid, 0,
            arena_stage_offsets[index], 1, arena_stage_hooks[index]);
        if (arena_stage_hook_uids[index] < 0) {
            snprintf(line, sizeof(line),
                     "Arena diagnostic: stage hook %d failed (%d).\n",
                     index, arena_stage_hook_uids[index]);
            append_log(line);
            ++failures;
        }
    }
    if (failures)
        append_log("Arena diagnostic: one or more deferred stage hooks failed.\n");
    else
        append_log("Arena diagnostic: deferred stage hooks installed.\n");
    return failures ? -1 : 0;
}

static void release_arena_stage_hooks(void) {
    int index;
    arena_stage_trace_active = 0;
    for (index = ARENA_STAGE_COUNT - 1; index >= 0; --index) {
        if (arena_stage_hook_uids[index] >= 0) {
            taiHookRelease(arena_stage_hook_uids[index],
                           arena_stage_refs[index]);
            arena_stage_hook_uids[index] = -1;
        }
    }
}

/* The PS3 lobby runner sets two multiplayer bytes before constructing the
 * match and player managers.  They live in different objects: +0xC8 in the
 * main context and +0x28C in the state returned by 0x8102EDE0.  The Vita
 * runner was changed to clear them; the instruction patches restore the
 * original stores, and these runtime writes cover later resets. */
static int enforce_multiplayer_context(void) {
    typedef uintptr_t (*GetMultiplayerStateFn)(void);
    GetMultiplayerStateFn get_multiplayer_state =
        (GetMultiplayerStateFn)((rc3_base +
                                 MULTIPLAYER_STATE_GETTER_OFFSET) | 1u);
    uintptr_t context = *(volatile uintptr_t *)(rc3_data_base +
                                                MAIN_CONTEXT_PTR_DATA_OFFSET);
    uintptr_t multiplayer_state;
    if (!context) {
        append_log("Arena bootstrap: main context pointer is null.\n");
        return -1;
    }
    multiplayer_state = get_multiplayer_state();
    if (!multiplayer_state) {
        append_log("Arena bootstrap: multiplayer state pointer is null.\n");
        return -1;
    }
    *(volatile uint8_t *)(context + 0xC8u) = 1;
    *(volatile uint8_t *)(multiplayer_state + 0x28Cu) = 1;
    __sync_synchronize();
    append_log("Arena bootstrap: multiplayer context bytes set.\n");
    return 0;
}

static int request_test_arena(void) {
    SetLevelFn set_level =
        (SetLevelFn)((rc3_base + SET_LEVEL_OFFSET) | 1u);
    volatile int *active_count =
        (volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET);
    volatile int *pending_mode =
        (volatile int *)(rc3_base + PRESENTATION_PENDING_OFFSET);
    char bootstrap_line[144];

    if (enforce_multiplayer_context() != 0)
        return -1;
    /* Corrected audit: 0x811B20E8/0x811B22C0 own the frontend game-mode
     * stack, not a local roster.  Leave that stack to the retained level
     * transition and preserve the real active player/view count instead. */
    if (*active_count != 1) {
        snprintf(bootstrap_line, sizeof(bootstrap_line),
                 "Arena bootstrap: corrected active player/view count %d -> 1; "
                 "pending mode=%d.\n", *active_count, *pending_mode);
        append_log(bootstrap_line);
        *active_count = 1;
        __sync_synchronize();
    } else {
        snprintf(bootstrap_line, sizeof(bootstrap_line),
                 "Arena bootstrap: active player/view count=1; pending mode=%d; "
                 "mode stack untouched.\n", *pending_mode);
        append_log(bootstrap_line);
    }
    arena_last_mp_update_state = -999;
    arena_last_mp_update_result = -999;
    arena_gate_hero_positioned = 0;
    arena_post_slot_hero_positioned = 0;
    /* The pre-slot constructor is once per arena generation, not once per
     * process. Native unload clears slot+240; retaining this latch skipped
     * the actual spawn/view bind on the second match after Quit. */
    arena_hero_bootstrap_done = 0;
    append_log("Arena bootstrap: fresh generation armed for native hero/view binding.\n");
    arena_game_update_calls = 0;
    arena_hero_frame_calls = 0;
    arena_hero_frame_active = 0;
    arena_hero_auxiliary_skip_logged = 0;
    arena_hero_effect_skip_logged = 0;
    player_controller_update_calls = 0;
    arena_frame_owner_calls = 0;
    arena_player_sync_calls = 0;
    arena_final_record_seeded = 0;
    arena_camera_anchor_seeded = 0;
    arena_music_started = 0;
    arena_music_service_calls = 0;
    arena_loading_snapshot_populated = 0;
    arena_loading_composite_calls = 0;
    arena_damage_trace_calls = 0;
    arena_match_phase = ARENA_PHASE_FRONTEND;
    arena_wrench_preflight_attempted = 0;
    arena_wrench_class_ready = 0;
    arena_wrench_visual = 0;
    arena_wrench_visual_attempted = 0;
    arena_wrench_render_guard_logs = 0;
    arena_wrench_selected = 0;
    arena_gun_throw_state_logged = 0;
    arena_crouch_throw_frames = 0;
    arena_default_gun_frames = 0;
    arena_default_gun_done = 0;
    arena_anim_seek_guard_logged = 0;
    arena_look_hold_logged = 0;
    arena_gun_fire_anim_logged = 0;
    arena_layer_signature = 0;
    arena_layer_log_count = 0;
    arena_layer_log_countdown = 0;
    arena_anim_preview = -1;
    arena_anim_preview_pending = 0;
    arena_wrench_native_anim_last = 0xFFu;
    arena_wrench_hero_state_last = -1;
    arena_wrench_mirror_active = 0;
    arena_wrench_mirror_logs = 0;
    arena_anim_seen_count = 0;
    arena_controller_position_valid = 0;
    arena_visibility_repair_logged = 0;
    arena_free_camera_initialized = 0;
    arena_free_camera_enabled = 0;
    arena_native_view_reseed_pending = 0;
    arena_free_camera_previous_buttons = 0;
    arena_weapon_diag_previous_buttons = 0;
    arena_weapon_diag_last_timestamp = 0;
    arena_system_bindings_logged = 0;
    arena_teleport_latched = 0;
    arena_teleport_count = 0;
    arena_teleport_previous_buttons = 0;
    arena_teleport_last_timestamp = 0;
    arena_teleport_pending = 0;
    arena_respawn_phase = ARENA_RESPAWN_ALIVE;
    arena_respawn_deadline_frame = 0;
    arena_respawn_count = 0;
    arena_respawn_duration_frames = 0;
    arena_respawn_previous_buttons = 0;
    arena_respawn_input_quarantine = 0;
    arena_respawn_relocation_transition = 0;
    arena_respawn_selected_node = arena_respawn_selected_base = -1;
    arena_respawn_select_deadline = arena_respawn_select_logs = 0;
    arena_respawn_recovery_frames = 0;
    arena_respawn_orientation_valid = 0;
    arena_start_ground_frames = 0;
    arena_start_position_valid = 0;
    arena_kill_z_captured = 0;
    arena_kill_z_lowered = 0;
    arena_ranger_init_done = 0;
    arena_pack_state_corrected_logged = 0;
    arena_pack_state_audit_logged = 0;
    arena_last_hero_transition_state = -1;
    arena_hero_transition_log_count = 0;
    arena_native_weapon_attach_calls = 0;
    arena_native_wrench_attach_logged = 0;
    arena_particle_owner_rejects = 0;
    arena_animation_rejects = 0;
    arena_animation_trace_calls = 0;
    arena_free_camera_seed_valid = 0;
    arena_free_camera_log_calls = 0;
    arena_free_camera_input_logged = 0;
    arena_free_camera_last_timestamp = 0;
    memset(arena_free_camera_position, 0, sizeof(arena_free_camera_position));
    memset(arena_free_camera_seed, 0, sizeof(arena_free_camera_seed));
    memset(arena_free_camera_seed_forward, 0,
           sizeof(arena_free_camera_seed_forward));
    memset(arena_free_camera_seed_right, 0,
           sizeof(arena_free_camera_seed_right));
    memset(arena_free_camera_seed_up, 0,
           sizeof(arena_free_camera_seed_up));
    memset(arena_free_camera_forward, 0, sizeof(arena_free_camera_forward));
    memset(arena_free_camera_right, 0, sizeof(arena_free_camera_right));
    memset(arena_free_camera_up, 0, sizeof(arena_free_camera_up));
    ++arena_sample_generation;
    arena_sample_armed=0;
    arena_sample_frames=arena_sample_count=0;
    arena_sample_hero = 0;
    arena_draw_trace_calls = 0;
    arena_draw_trace_count = 0;
    arena_draw_trace_logged = 0;
    memset(arena_hull_draw_traces,0,sizeof(arena_hull_draw_traces));
    memset(arena_hull_draw_last,0,sizeof(arena_hull_draw_last));
    memset(arena_hull_draw_seen,0,sizeof(arena_hull_draw_seen));
    memset(arena_hull_draw_frame,0,sizeof(arena_hull_draw_frame));
    arena_hull_draw_count=arena_hull_draw_logged=arena_hull_draw_busy=0;
    memset(arena_draw_traces, 0, sizeof(arena_draw_traces));
    arena_gate_override_active = 1;
    if (arena_stage_hook_uids[13] < 0) {
        arena_stage_hook_uids[13] = taiHookFunctionOffset(
            &arena_stage_refs[13], rc3_modid, 0,
            ARENA_STAGE_MP_UPDATE_OFFSET, 1, arena_stage_hook_13);
        if (arena_stage_hook_uids[13] < 0) {
            arena_gate_override_active = 0;
            append_log("Arena gate: dedicated update hook failed; request blocked.\n");
            return -1;
        }
        append_log("Arena gate: dedicated update hook installed.\n");
    }
    if (general_game_update_hook_uid < 0) {
        general_game_update_hook_uid = taiHookFunctionOffset(
            &general_game_update_ref, rc3_modid, 0,
            GENERAL_GAME_UPDATE_OFFSET, 1, general_game_update_hook);
        if (general_game_update_hook_uid < 0)
            append_log("Arena game update: hook installation failed.\n");
        else
            append_log("Arena game update: scheduler hook installed.\n");
    }
    if (player_controller_update_hook_uid < 0) {
        player_controller_update_hook_uid = taiHookFunctionOffset(
            &player_controller_update_ref, rc3_modid, 0,
            PLAYER_CONTROLLER_UPDATE_OFFSET, 1,
            player_controller_update_hook);
        if (player_controller_update_hook_uid < 0)
            append_log("Arena player controller: trace hook installation failed.\n");
        else
            append_log("Arena player controller: trace hook installed.\n");
    }
    if (gameplay_frame_owner_hook_uid < 0) {
        gameplay_frame_owner_hook_uid = taiHookFunctionOffset(
            &gameplay_frame_owner_ref, rc3_modid, 0,
            GAMEPLAY_FRAME_OWNER_OFFSET, 1, gameplay_frame_owner_hook);
        if (gameplay_frame_owner_hook_uid < 0)
            append_log("Arena frame owner: hook installation failed.\n");
        else
            append_log("Arena frame owner: hook installed.\n");
    }
    if (moby_draw_builder_hook_uid < 0) {
        moby_draw_builder_hook_uid = taiHookFunctionOffset(
            &moby_draw_builder_ref, rc3_modid, 0,
            MOBY_DRAW_BUILDER_OFFSET, 1, moby_draw_builder_hook);
        if (moby_draw_builder_hook_uid < 0)
            append_log("Arena draw trace: builder hook installation failed.\n");
        else
            append_log("Arena draw trace: builder hook installed.\n");
    }
    if (render_view_setup_hook_uid < 0) {
        render_view_setup_hook_uid = taiHookFunctionOffset(
            &render_view_setup_ref, rc3_modid, 0,
            RENDER_VIEW_SETUP_OFFSET, 1, render_view_setup_hook);
        if (render_view_setup_hook_uid < 0)
            append_log("Arena free camera: render hook installation failed.\n");
        else
            append_log("Arena free camera: final render hook installed.\n");
    }
    if (hero_auxiliary_update_hook_uid < 0) {
        hero_auxiliary_update_hook_uid = taiHookFunctionOffset(
            &hero_auxiliary_update_ref, rc3_modid, 0,
            HERO_AUXILIARY_UPDATE_OFFSET, 1, hero_auxiliary_update_hook);
        if (hero_auxiliary_update_hook_uid < 0)
            append_log("Arena Hero owner: auxiliary guard hook failed; "
                       "native frame disabled.\n");
        else
            append_log("Arena Hero owner: auxiliary guard hook installed.\n");
    }
    if (hero_effect_update_hook_uid < 0) {
        hero_effect_update_hook_uid = taiHookFunctionOffset(
            &hero_effect_update_ref, rc3_modid, 0,
            HERO_EFFECT_UPDATE_OFFSET, 1, hero_effect_update_hook);
        if (hero_effect_update_hook_uid < 0)
            append_log("Arena Hero owner: effect guard hook failed; "
                       "native frame disabled.\n");
        else
            append_log("Arena Hero owner: effect guard hook installed.\n");
    }
    if (hero_surface_policy_hook_uid < 0) {
        static const uint8_t prologue[12]={0x2D,0xE9,0xF0,0x41,
            0x4E,0xF2,0x20,0x34,0x4E,0xF2,0x2F,0x36};
        if(!memcmp((const void *)(rc3_base+HERO_SURFACE_POLICY_OFFSET),
                   prologue,sizeof(prologue)))
            hero_surface_policy_hook_uid=taiHookFunctionOffset(
                &hero_surface_policy_ref,rc3_modid,0,HERO_SURFACE_POLICY_OFFSET,
                1,hero_surface_policy_hook);
        if(hero_surface_policy_hook_uid<0)
            append_log("Arena MP surface policy: hook/prologue unavailable.\n");
        else append_log("Arena MP surface policy: scoped material1 hook installed.\n");
    }
    if (hero_checkpoint_request_hook_uid < 0) {
        hero_checkpoint_request_hook_uid = taiHookFunctionOffset(
            &hero_checkpoint_request_ref, rc3_modid, 0,
            HERO_CHECKPOINT_REQUEST_OFFSET, 1, hero_checkpoint_request_hook);
        if (hero_checkpoint_request_hook_uid < 0)
            append_log("Arena death checkpoint request hook failed.\n");
        else
            append_log("Arena death checkpoint request hook installed.\n");
    }
    if (hero_state_transition_hook_uid < 0) {
        hero_state_transition_hook_uid = taiHookFunctionOffset(
            &hero_state_transition_ref, rc3_modid, 0,
            HERO_STATE_TRANSITION_OFFSET, 1, hero_state_transition_hook);
        if (hero_state_transition_hook_uid < 0)
            append_log("Arena Hero loadout: state-transition hook failed.\n");
        else
            append_log("Arena Hero loadout: no-pack transition hook installed.\n");
    }
    if (hero_animation_set_hook_uid < 0) {
        hero_animation_set_hook_uid = taiHookFunctionOffset(
            &hero_animation_set_ref, rc3_modid, 0,
            HERO_ANIMATION_SET_OFFSET, 1, hero_animation_set_hook);
        if (hero_animation_set_hook_uid < 0)
            append_log("Arena Hero animation: null-record guard failed.\n");
        else
            append_log("Arena Hero animation: null-record guard installed.\n");
    }
    if (native_weapon_attach_hook_uid < 0) {
        native_weapon_attach_hook_uid = taiHookFunctionOffset(
            &native_weapon_attach_ref, rc3_modid, 0,
            NATIVE_WEAPON_ATTACH_OFFSET, 1, native_weapon_attach_hook);
        if (native_weapon_attach_hook_uid < 0)
            append_log("Arena Hero weapon: attachment adapter hook failed.\n");
        else
            append_log("Arena Hero weapon: attachment adapter hook installed.\n");
    }
    if (particle_owner_init_hook_uid < 0) {
        particle_owner_init_hook_uid = taiHookFunctionOffset(
            &particle_owner_init_ref, rc3_modid, 0,
            PARTICLE_OWNER_INIT_OFFSET, 1, particle_owner_init_hook);
        if (particle_owner_init_hook_uid < 0)
            append_log("Arena particle owner: null-model guard hook failed.\n");
        else
            append_log("Arena particle owner: null-model guard installed.\n");
    }
    /* State 39 uses the same long-lived asynchronous transition routine.  A
     * permanent hook changes that lobby transition's lifetime, so attach the
     * diagnostic only after the lobby has completed and Start is pressed. */
    if (!arena_clean_core_control) {
        if (arena_transition_hook_uid < 0) {
            arena_transition_hook_uid = taiHookFunctionOffset(
                &arena_transition_ref, rc3_modid, 0,
                ARENA_TRANSITION_OFFSET, 1, arena_transition_hook);
            if (arena_transition_hook_uid < 0)
                append_log("Arena diagnostic: deferred transition hook failed.\n");
            else
                append_log("Arena diagnostic: deferred transition hook installed.\n");
        }
        install_arena_stage_hooks();
    } else {
        append_log("Arena diagnostic: clean core control; broad hooks disabled.\n");
    }
    install_allocator_guard();
    install_player_position_guard();
    install_player_object_guard();
    if (arena_loading_init_hook_uid < 0) {
        arena_loading_init_hook_uid = taiHookFunctionOffset(
            &arena_loading_init_ref, rc3_modid, 0,
            MP_LOADING_INIT_OFFSET, 1, arena_loading_init_hook);
        if (arena_loading_init_hook_uid < 0)
            append_log("Arena loading snapshot: init hook installation failed.\n");
        else
            append_log("Arena loading snapshot: init hook installed.\n");
    }
    if (arena_loading_composite_hook_uid < 0) {
        arena_loading_composite_hook_uid = taiHookFunctionOffset(
            &arena_loading_composite_ref, rc3_modid, 0,
            MP_LOADING_COMPOSITE_OFFSET, 1, arena_loading_composite_hook);
        if (arena_loading_composite_hook_uid < 0)
            append_log("Combined trace: loading composite hook failed.\n");
        else
            append_log("Combined trace: loading composite hook installed.\n");
    }
    if (gadget_damage_hook_uid < 0) {
        gadget_damage_hook_uid = taiHookFunctionOffset(
            &gadget_damage_ref, rc3_modid, 0,
            GADGET_DAMAGE_OFFSET, 1, gadget_damage_hook);
        if (gadget_damage_hook_uid < 0)
            append_log("Combined trace: native gadget-damage hook failed.\n");
        else
            append_log("Combined trace: native gadget-damage hook installed.\n");
    }
    arena_pre_slot_owner_bind_active = 1;
    append_log("Arena bootstrap: obsolete pseudo-roster mode hooks disabled.\n");
    append_log("Arena bootstrap: requesting Siege test on Metropolis level 44.\n");
    set_level(arena_target_level);
    append_log("Arena bootstrap: Metropolis request returned.\n");
    arena_stage_trace_active = 1;
    return 0;
}
#endif

/* Phase one deliberately leaves both restored actions inert.  The callbacks
 * prove that native menu dispatch works without entering an uninitialized
 * multiplayer state or loading an arena directly. */
#ifdef RC3_LOBBY_TEST
static void multiplayer_callback(void) {
    if (lobby_scene_ready) {
        append_log("Native Multiplayer row: reusing loaded state-39 "
                   "LobbyGUI resources.\n");
        lobby_reopen_pending = 1;
        return;
    }
    append_log("Native Multiplayer row: requesting state-39 lobby scene.\n");
    state39_arena_launch_pending = 0;
    state39_request_pending = 1;
}
#else
static void multiplayer_callback(void) {
    append_log("Native Multiplayer row selected.\n");
}
#endif

static void multiplayer_tutorial_callback(void) {
    append_log("Native Multiplayer Tutorial row selected.\n");
}

#ifdef RC3_LOBBY_TEST
#define TEXT_LOBBY_ONLINE        0x0F56u
#define TEXT_LOBBY_LOCAL         0x0F58u
#define TEXT_LOBBY_EDIT_PROFILES 0x18CCu
#define TEXT_LOBBY_EXIT          0x15CEu
#define TEXT_LOCAL_PLAYER_1      0x0FF5u
#define TEXT_LOCAL_PLAYER_2      0x0FF6u
#define TEXT_LOCAL_START         0x0FF9u
#define TEXT_LOCAL_BACK          0x0CD5u
#define TEXT_LOCAL_TEAM_FIRST    0x0F1Au
#define TEXT_LOCAL_TEAM_COUNT    8u
#define TEXT_LOCAL_SKIN_FIRST    0x0F22u
#define TEXT_LOCAL_SKIN_COUNT    7u

static void lobby_online_callback(void) {
    append_log("Native lobby: Online Play selected (not wired yet).\n");
}

static void lobby_local_callback(void) {
    append_log("Native lobby: scheduling Local Players screen.\n");
    local_menu_pending = 1;
}

static void lobby_profiles_callback(void) {
    append_log("Native lobby: Edit Profiles selected (not wired yet).\n");
}

static void lobby_exit_callback(void) {
    append_log("Native lobby: scheduling return to title table.\n");
    title_menu_pending = 1;
}

static void local_player_1_callback(void) {
    append_log("Native Local Players: Player 1 is the active local slot.\n");
}

static void local_team_callback(void) {
    local_team_index = (local_team_index + 1u) % TEXT_LOCAL_TEAM_COUNT;
    append_log("Native Local Players: cycled Player 1 team.\n");
    local_menu_pending = 1;
}

static void local_skin_callback(void) {
    local_skin_index = (local_skin_index + 1u) % TEXT_LOCAL_SKIN_COUNT;
    append_log("Native Local Players: cycled Player 1 skin.\n");
    local_menu_pending = 1;
}

static void local_start_callback(void) {
    append_log("Native Local Players: scheduling state-39 arena handoff.\n");
    state39_arena_launch_pending = 1;
    state39_request_pending = 1;
}

static void local_back_callback(void) {
    append_log("Native Local Players: scheduling return to lobby main.\n");
    lobby_menu_pending = 1;
}

static void initialize_lobby_table(void) {
    memset(restored_menu, 0, sizeof(restored_menu));

    restored_menu[0].widget_id = 0x0C;
    restored_menu[0].group_id = 0x0D;
    restored_menu[0].text_id = TEXT_LOBBY_ONLINE;
    restored_menu[0].enabled = 1;
    restored_menu[0].callback = lobby_online_callback;

    restored_menu[1].widget_id = 0x0D;
    restored_menu[1].group_id = 0x0D;
    restored_menu[1].text_id = TEXT_LOBBY_LOCAL;
    restored_menu[1].enabled = 1;
    restored_menu[1].callback = lobby_local_callback;

    restored_menu[2].widget_id = 0x0E;
    restored_menu[2].group_id = 0x0D;
    restored_menu[2].text_id = TEXT_LOBBY_EDIT_PROFILES;
    restored_menu[2].enabled = 1;
    restored_menu[2].callback = lobby_profiles_callback;

    restored_menu[3].widget_id = 0x0F;
    restored_menu[3].group_id = 0x0D;
    restored_menu[3].text_id = TEXT_LOBBY_EXIT;
    restored_menu[3].enabled = 1;
    restored_menu[3].callback = lobby_exit_callback;
}

/* First functional replacement for the PS3 Local Profiles screen.  Vita does
 * not contain the PS3 screen's multi-column widget classes, so the retained
 * title-list renderer presents one local slot followed by its live team and
 * skin values.  Selecting a value cycles it and rebuilds this same table.
 * The underlying locale IDs and order exactly match the PS3 constructor. */
static void initialize_local_players_table(void) {
    memset(restored_menu, 0, sizeof(restored_menu));

    restored_menu[0].widget_id = 0x0C;
    restored_menu[0].group_id = 0x0D;
    restored_menu[0].text_id = TEXT_LOCAL_PLAYER_1;
    restored_menu[0].enabled = 1;
    restored_menu[0].callback = local_player_1_callback;

    restored_menu[1].widget_id = 0x0D;
    restored_menu[1].group_id = 0x0D;
    restored_menu[1].text_id = TEXT_LOCAL_TEAM_FIRST + local_team_index;
    restored_menu[1].enabled = 1;
    restored_menu[1].callback = local_team_callback;

    restored_menu[2].widget_id = 0x0E;
    restored_menu[2].group_id = 0x0D;
    restored_menu[2].text_id = TEXT_LOCAL_SKIN_FIRST + local_skin_index;
    restored_menu[2].enabled = 1;
    restored_menu[2].callback = local_skin_callback;

    restored_menu[3].widget_id = 0x0F;
    restored_menu[3].group_id = 0x0D;
    restored_menu[3].text_id = TEXT_LOCAL_START;
    restored_menu[3].enabled = 1;
    restored_menu[3].callback = local_start_callback;

    restored_menu[4].widget_id = 0x10;
    restored_menu[4].group_id = 0x0D;
    restored_menu[4].text_id = TEXT_LOCAL_BACK;
    restored_menu[4].enabled = 1;
    restored_menu[4].callback = local_back_callback;
}
#endif

#ifdef RC3_LOBBY_TEST
static void lobby_exit_to_title(void) {
    lobby_ui_active = 0;
    lobby_music_started = 0;
    lobby_scene_sample_frames = 0;
    lobby_scene_sample_count = 0;
    lobby_native_cleanup_pending = 1;
    /* v79: Exit releases the resident level-39 generation (the unload veto
     * is disarmed below, so the native unload runs).  Forget it so the next
     * Multiplayer press repeats the full first-entry load/setup instead of
     * the reuse shortcut, which skipped the handoff, music and background. */
    lobby_scene_ready = 0;
    lobby_reopen_pending = 0;
    state39_request_pending = 0;
    state39_completion_seen = 0;
    state39_activation_frames = 0;
    lobby_panorama_scroll_ready = 0;
    lobby_panorama_draw_logged = 0;
    state39_handoff_armed = 0;
    state39_controller_started = 0;
    *(volatile int *)(rc3_data_base +
        FRONTEND_REQUEST_DATA_OFFSET) = -1;
    __sync_synchronize();
    *(volatile int *)(rc3_data_base +
        FRONTEND_TRANSITION_DATA_OFFSET) = 1;
    append_log("LobbyGUI manager: native title return requested.\n");
}

static void lobby_launch_selected_arena(int current) {
    char line[128];
    /* Siege owns exactly two teams.  Clamp stale profile/menu values before
     * they can index the gameplay team tables. */
    local_team_index &= 1u;
    snprintf(line, sizeof(line),
             "LobbyGUI screen 0x17: launch committed Siege/Metropolis/"
             "one-player/no-limit/all-weapons skin=%u team=%u.\n",
             local_skin_index, local_team_index);
    append_log(line);
    append_log("LobbyGUI manager: legacy kind-1 roster repair retained as "
               "a diagnostic fallback.\n");
    lobby_ui_active = 0;
    lobby_music_started = 0;
    lobby_native_cleanup_pending = 1;
    state39_controller_started = 0;
    if (current == 39 && state39_handoff_armed && state39_completion_seen) {
        /* v89: the resident 39 marker (and camera table) is plugin-restored
         * after the dispatcher already left level 39 at -1.  The deferred
         * launch below only fires from the loader update, which no longer
         * runs while resident, so Staging bounced back to Main and the idle
         * hold lapsed.  Return to the dispatcher's post-completion state
         * (level -1, no game cameras) and use the proven direct request. */
        *(volatile uintptr_t *)(rc3_base + GAME_CAMERA_TABLE_OFFSET) = 0;
        *(volatile unsigned int *)(rc3_base + GAME_CAMERA_COUNT_OFFSET) = 0;
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) = -1;
        __sync_synchronize();
        current = -1;
        append_log("LobbyGUI screen 0x17: resident level-39 marker released "
                   "for direct arena request.\n");
    }
    if (current == 39) {
        state39_arena_launch_pending = 1;
        append_log("LobbyGUI screen 0x17: arena handoff scheduled.\n");
    } else {
        state39_arena_launch_pending = 0;
        state39_handoff_armed = 0;
        request_test_arena();
    }
}

/* v81 diagnostic: main-thread heartbeat.  Re-entry froze on the loading
 * scene with no further main-thread hook activity; if the main thread stays
 * silent after state-39 completion, fault the worker so the core dump shows
 * where the main thread is parked. */
static volatile unsigned int main_thread_heartbeat;
static volatile int state39_pending_unload_wait_logged;
static unsigned int release_stale_transition_banks(const char *where,
                                                   int do_release);
static void bank_list_dump(const char *where);
static void capture_bank_baseline(void);

static int lobby_worker_main(SceSize argc, void *args) {
    SceCtrlData pad;
    unsigned int watchdog_last_heartbeat = 0;
    unsigned int watchdog_stall_ticks = 0;
    uint32_t previous = 0;
    int last_level = 0x7FFFFFFF;
    int last_transition = 0x7FFFFFFF;
    int last_request = 0x7FFFFFFF;
    (void)argc;
    (void)args;

    memset(&pad, 0, sizeof(pad));
    while (lobby_worker_running) {
        volatile const int *current_level =
            (volatile const int *)(rc3_base + CURRENT_LEVEL_OFFSET);
        volatile const int *transition =
            (volatile const int *)(rc3_data_base +
                                   FRONTEND_TRANSITION_DATA_OFFSET);
        volatile const int *request =
            (volatile const int *)(rc3_data_base +
                                   FRONTEND_REQUEST_DATA_OFFSET);
        int current = *current_level;

        if (state39_handoff_armed && state39_completion_seen &&
            !state39_arena_launch_pending) {
            unsigned int beat = main_thread_heartbeat;
            if (beat != watchdog_last_heartbeat) {
                watchdog_last_heartbeat = beat;
                watchdog_stall_ticks = 0;
            } else if (++watchdog_stall_ticks == 300u) {
                char line[224];
                snprintf(line, sizeof(line),
                         "Watchdog: main thread silent ~5s after state-39 "
                         "completion; level=%d transition=%d request=%d "
                         "beat=%u ctrl=%d ui=%d. Forcing diagnostic core.\n",
                         current, *transition, *request, beat,
                         state39_controller_started, lobby_ui_active);
                append_log(line);
                {
#define RC3_RD32(a) (*(volatile uint32_t *)(rc3_base + ((a) - 0x81000000u)))
#define RC3_RD8(a) (*(volatile uint8_t *)(rc3_base + ((a) - 0x81000000u)))
                    snprintf(line, sizeof(line),
                             "Watchdog loader: phase=%u busy=%u eng=%u "
                             "snd=%08X chunk=%08X lvl=%u done=%u "
                             "gate=%u bankerr=%08X\n",
                             (unsigned int)RC3_RD32(0x81A03854u),
                             (unsigned int)RC3_RD32(0x81A03858u),
                             (unsigned int)RC3_RD32(0x81B728C0u),
                             (unsigned int)RC3_RD32(0x81A01D50u),
                             (unsigned int)RC3_RD32(0x81A01D54u),
                             (unsigned int)RC3_RD32(0x81816464u),
                             (unsigned int)RC3_RD8(0x81FBBBD9u),
                             (unsigned int)RC3_RD32(0x81BB1EC0u),
                             (unsigned int)RC3_RD32(0x8216F304u));
                    append_log(line);
                    snprintf(line, sizeof(line),
                             "Watchdog banks: 1D58=%08X 1D5C=%08X 1D60=%08X "
                             "1D50..: %08X %08X %08X %08X %08X %08X\n",
                             (unsigned int)RC3_RD32(0x81A01D58u),
                             (unsigned int)RC3_RD32(0x81A01D5Cu),
                             (unsigned int)RC3_RD32(0x81A01D60u),
                             (unsigned int)RC3_RD32(0x81A01D50u),
                             (unsigned int)RC3_RD32(0x81A01D54u),
                             (unsigned int)RC3_RD32(0x81A01D50u + 0x40u),
                             (unsigned int)RC3_RD32(0x81A01CC0u + 0x90u),
                             (unsigned int)RC3_RD32(0x81A01CC0u + 0x94u),
                             (unsigned int)RC3_RD32(0x81A01CC0u + 0x98u));
                    append_log(line);
#undef RC3_RD32
#undef RC3_RD8
                }
                release_stale_transition_banks("watchdog", 0);
                bank_list_dump("watchdog");
                sceKernelDelayThread(200000);
                {
                    volatile uintptr_t fault_address = 0x10u;
                    *(volatile uint32_t *)fault_address = 0xDEADu;
                }
            }
        } else {
            watchdog_stall_ticks = 0;
            watchdog_last_heartbeat = main_thread_heartbeat;
        }

        /* Never leave plugin widgets attached after retail has taken the
         * frontend back.  This is the fail-safe for a native idle transition
         * or any other unexpected owner change. */
        if (lobby_ui_active && state39_controller_started &&
            !state39_arena_launch_pending && current != 39 && current != -1) {
            lobby_ui_active = 0;
            lobby_music_started = 0;
            lobby_native_cleanup_pending = 1;
            state39_controller_started = 0;
            append_log("LobbyGUI owner: unexpected frontend owner change; "
                       "detached widgets before title presentation.\n");
        }

        if (state39_handoff_armed && state39_completion_seen &&
            !state39_controller_started) {
            if (current == -1 && *transition == 0 && *request == 0 &&
                !state39_marker_restore_attempted) {
                uintptr_t game_cameras = *(volatile const uintptr_t *)(
                    rc3_base + GAME_CAMERA_TABLE_OFFSET);
                unsigned int game_camera_count =
                    *(volatile const unsigned int *)(
                        rc3_base + GAME_CAMERA_COUNT_OFFSET);
                uintptr_t moby_begin = *(volatile const uintptr_t *)(
                    rc3_base + MOBY_ARRAY_BEGIN_OFFSET);
                uintptr_t moby_end = *(volatile const uintptr_t *)(
                    rc3_base + MOBY_ARRAY_END_OFFSET);
                char line[256];
                state39_marker_restore_attempted = 1;
                if (!game_cameras && !game_camera_count &&
                    state39_saved_camera_table &&
                    state39_saved_camera_count == 8u) {
                    *(volatile uintptr_t *)(rc3_base +
                        GAME_CAMERA_TABLE_OFFSET) = state39_saved_camera_table;
                    *(volatile unsigned int *)(rc3_base +
                        GAME_CAMERA_COUNT_OFFSET) = state39_saved_camera_count;
                    __sync_synchronize();
                    game_cameras = state39_saved_camera_table;
                    game_camera_count = state39_saved_camera_count;
                }
                if (game_cameras && game_camera_count == 8u &&
                    moby_begin && moby_end == moby_begin) {
                    *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) = 39;
                    __sync_synchronize();
                    current = 39;
                    snprintf(line, sizeof(line),
                             "State39 owner: restored resident marker; "
                             "cameras=%08X count=%u mobys=%08X..%08X.\n",
                             (unsigned int)game_cameras, game_camera_count,
                             (unsigned int)moby_begin, (unsigned int)moby_end);
                } else {
                    snprintf(line, sizeof(line),
                             "State39 owner: marker restore withheld; "
                             "cameras=%08X count=%u mobys=%08X..%08X.\n",
                             (unsigned int)game_cameras, game_camera_count,
                             (unsigned int)moby_begin, (unsigned int)moby_end);
                }
                append_log(line);
            }
            if ((current == -1 || current == 39) &&
                *transition == 0 && *request == 0 &&
                state39_activation_frames > 0) {
                --state39_activation_frames;
            } else if ((current == -1 || current == 39) &&
                       *transition == 0 && *request == 0) {
                state39_controller_started = 1;
                lobby_manager_reset();
                lobby_ui_active = 1;
                previous = 0;
                append_log("LobbyGUI manager: selected destination activated; "
                           "native widget rebuild scheduled.\n");
            } else if (current == 39 && state39_activation_frames > 0) {
                --state39_activation_frames;
            } else if (current == 39 && *request < 0) {
                /* v82: pending=-1 belongs to the native dispatcher
                 * (0x811EA890 -> vetoed unload -> level -1 -> marker
                 * restore).  Overwriting it with 0 here raced the
                 * dispatcher into a level-0 load and hung re-entry in the
                 * native load wait loop at 0x811EAA68. */
                state39_activation_frames = 30;
                if (!state39_pending_unload_wait_logged) {
                    state39_pending_unload_wait_logged = 1;
                    append_log("State39 controller: waiting for native "
                               "dispatcher to consume pending=-1.\n");
                }
            } else if (current == 39) {
                *(volatile int *)(rc3_data_base +
                    FRONTEND_REQUEST_DATA_OFFSET) = 0;
                __sync_synchronize();
                *(volatile int *)(rc3_data_base +
                    FRONTEND_TRANSITION_DATA_OFFSET) = 0;
                state39_activation_frames = 30;
                append_log("State39 controller: cleared completed transition "
                           "while retaining level 39.\n");
            } else {
                state39_activation_frames = 30;
            }
        }
        if (state39_handoff_armed &&
            (current != last_level || *transition != last_transition ||
             *request != last_request)) {
            char line[112];
            snprintf(line, sizeof(line),
                     "State39 trace: level=%d transition=%d request=%d.\n",
                     current, *transition, *request);
            append_log(line);
            last_level = current;
            last_transition = *transition;
            last_request = *request;
        }

        if (lobby_ui_active && sceCtrlPeekBufferPositive(0, &pad, 1) > 0) {
            uint32_t pressed = pad.buttons & ~previous;
            int item_count = lobby_screen_item_count(lobby_ui_screen);
            if (lobby_input_quarantine) {
                previous = pad.buttons;
                if (!pad.buttons) {
                    lobby_input_quarantine = 0;
                    previous = 0;
                    append_log("LobbyGUI manager: input ownership acquired "
                               "after button release.\n");
                }
                sceKernelDelayThread(16667);
                continue;
            }
            if(arena_setup_modals_input(pressed)) {
                previous=pad.buttons;
                sceKernelDelayThread(16667);
                continue;
            }
            if (pressed & SCE_CTRL_UP) {
                lobby_ui_selected =
                    (lobby_ui_selected + item_count - 1) % item_count;
                lobby_native_style_pending = 1;
                native_lobby_play_sound(3);
            } else if (pressed & SCE_CTRL_DOWN) {
                lobby_ui_selected =
                    (lobby_ui_selected + 1) % item_count;
                lobby_native_style_pending = 1;
                native_lobby_play_sound(3);
            }
            if (lobby_ui_screen == LOBBY_GUI_SCREEN_PROFILE_EDITOR &&
                (pressed & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT))) {
                int direction = (pressed & SCE_CTRL_RIGHT) ? 1 : -1;
                if (lobby_ui_selected == 4) {
                    local_skin_index =
                        (local_skin_index + TEXT_LOCAL_SKIN_COUNT +
                         direction) % TEXT_LOCAL_SKIN_COUNT;
                    append_log("LobbyGUI screen 0x1D: profile skin changed.\n");
                    lobby_native_rebuild_pending = 1;
                } else if (lobby_ui_selected == 2) {
                    local_team_index =
                        (local_team_index + TEXT_LOCAL_TEAM_COUNT +
                         direction) % TEXT_LOCAL_TEAM_COUNT;
                    append_log("LobbyGUI screen 0x1D: profile map access changed.\n");
                    lobby_native_rebuild_pending = 1;
                }
            }
            if (lobby_ui_screen == LOBBY_GUI_SCREEN_STAGING) {
                if (pressed & (SCE_CTRL_LTRIGGER | SCE_CTRL_RTRIGGER)) {
                    int direction = (pressed & SCE_CTRL_RTRIGGER) ? 1 : -1;
                    local_team_index =
                        (local_team_index + 2u + direction) % 2u;
                    append_log("LobbyGUI screen 0x17: Player 1 team changed "
                               "with shoulder input.\n");
                    lobby_native_rebuild_pending = 1;
                }
                if (pressed & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT)) {
                    int direction = (pressed & SCE_CTRL_RIGHT) ? 1 : -1;
                    local_skin_index =
                        (local_skin_index + TEXT_LOCAL_SKIN_COUNT +
                         direction) % TEXT_LOCAL_SKIN_COUNT;
                    append_log("LobbyGUI screen 0x17: Player 1 skin changed "
                               "with D-pad input.\n");
                    lobby_native_rebuild_pending = 1;
                }
            }
            if (pressed & SCE_CTRL_CROSS) {
                native_lobby_play_sound(4);
                if (lobby_ui_screen == LOBBY_GUI_SCREEN_MAIN) {
                    if (lobby_ui_selected == 0) {
                        append_log("LobbyGUI screen 0x18: Online Play selected; "
                                   "network owner is unavailable.\n");
                    } else if (lobby_ui_selected == 1) {
                        lobby_profiles_launch_flow = 1;
                        lobby_manager_push(LOBBY_GUI_SCREEN_RULES);
                        append_log("LobbyGUI screen 0x18: Local Play pushed "
                                   "screen 0x15 Rules.\n");
                    } else if (lobby_ui_selected == 2) {
                        lobby_profiles_launch_flow = 0;
                        lobby_manager_push(LOBBY_GUI_SCREEN_PROFILES);
                        append_log("LobbyGUI screen 0x18: Edit Profiles pushed "
                                   "screen 0x00 Profiles browser.\n");
                    } else {
                        append_log("LobbyGUI screen 0x18: Exit Multiplayer selected.\n");
                        lobby_exit_to_title();
                    }
                } else if (lobby_ui_screen == LOBBY_GUI_SCREEN_RULES) {
                    if (lobby_ui_selected < 3) {
                        append_log("LobbyGUI screen 0x15: fixed temporary rule "
                                   "selected; value unchanged.\n");
                    } else if (lobby_ui_selected == 3) {
                        arena_setup_modals_open(0x28);
                    } else {
                        arena_setup_modals_open(0x0D);
                    }
                } else if (lobby_ui_screen == LOBBY_GUI_SCREEN_PROFILES) {
                    lobby_manager_push(LOBBY_GUI_SCREEN_PROFILE_EDITOR);
                    append_log("LobbyGUI screen 0x00: Create New Profile pushed "
                               "screen 0x1D Profile Editor.\n");
                } else if (lobby_ui_screen ==
                           LOBBY_GUI_SCREEN_PROFILE_EDITOR) {
                    append_log("LobbyGUI screen 0x1D: profile field selected.\n");
                } else if (lobby_ui_screen == LOBBY_GUI_SCREEN_STAGING) {
                    if (lobby_ui_selected == 0) {
                        lobby_launch_selected_arena(current);
                    } else {
                        append_log("LobbyGUI screen 0x17: local player join slot selected.\n");
                    }
                }
            } else if (pressed & SCE_CTRL_CIRCLE) {
                native_lobby_play_sound(4);
                if (lobby_ui_screen == LOBBY_GUI_SCREEN_RULES) {
                    lobby_profiles_launch_flow = 0;
                    lobby_manager_push(LOBBY_GUI_SCREEN_STAGING);
                    append_log("LobbyGUI screen 0x15: rules committed; "
                               "screen 0x17 Staging pushed.\n");
                } else if (lobby_ui_screen ==
                           LOBBY_GUI_SCREEN_PROFILE_EDITOR) {
                    lobby_manager_back();
                    append_log("LobbyGUI screen 0x1D: profile saved; "
                               "returned to Profiles.\n");
                } else if (!lobby_manager_back()) {
                    lobby_ui_selected = 3;
                    append_log("LobbyGUI screen 0x18: Circle selected Exit Multiplayer.\n");
                    lobby_exit_to_title();
                } else {
                    append_log("LobbyGUI manager: selector 0x2C popped screen.\n");
                }
            } else if (pressed & SCE_CTRL_TRIANGLE) {
                native_lobby_play_sound(4);
                if (!lobby_manager_back())
                    lobby_exit_to_title();
                else
                    append_log("LobbyGUI manager: Triangle popped screen.\n");
            }
            previous = pad.buttons;
        } else {
            previous = 0;
        }
        sceKernelDelayThread(16667);
    }
    return 0;
}

static void install_lobby_ui(void) {
    lobby_worker_running = 1;
    lobby_worker = sceKernelCreateThread("rc3_lobby_ui", lobby_worker_main,
                                         0x10000100, 0x4000, 0, 0, 0);
    if (lobby_worker < 0 ||
        sceKernelStartThread(lobby_worker, 0, 0) < 0) {
        lobby_worker_running = 0;
        if (lobby_worker >= 0) {
            sceKernelDeleteThread(lobby_worker);
            lobby_worker = -1;
        }
        append_log("Lobby UI: worker could not start.\n");
        return;
    }
    append_log("State39 controller: native LobbyGUI worker armed.\n");
}

static void release_lobby_ui(void) {
    lobby_worker_running = 0;
    if (lobby_worker >= 0) {
        sceKernelWaitThreadEnd(lobby_worker, 0, 0);
        sceKernelDeleteThread(lobby_worker);
        lobby_worker = -1;
    }
    native_lobby_destroy();
}
#endif

static void put_u16le(uint8_t *output, uint16_t value) {
    output[0] = (uint8_t)value;
    output[1] = (uint8_t)(value >> 8);
}

/* Encode a Thumb-2 MOVW or MOVT instruction. */
static void encode_thumb_mov(uint8_t output[4], int movt,
                             unsigned int rd, uint16_t immediate) {
    uint16_t first = (uint16_t)((movt ? 0xF2C0u : 0xF240u) |
                               ((immediate >> 12) & 0xFu) |
                               (((immediate >> 11) & 1u) << 10));
    uint16_t second = (uint16_t)((((immediate >> 8) & 7u) << 12) |
                                ((rd & 0xFu) << 8) |
                                (immediate & 0xFFu));
    put_u16le(output, first);
    put_u16le(output + 2, second);
}

static int add_patch(SceUID modid, const CodePatch *patch) {
    SceUID injection;
    const uint8_t *address = (const uint8_t *)(rc3_base + patch->offset);

    if (memcmp(address, patch->expected, patch->size) != 0)
        return -1;
    injection = taiInjectData(modid, 0, patch->offset,
                              patch->replacement, patch->size);
    if (injection < 0)
        return -1;
    injections[injection_count++] = injection;
    return 0;
}

static int add_data_patch(SceUID modid, uint32_t offset,
                          const uint8_t *expected,
                          const uint8_t *replacement, uint32_t size) {
    SceUID injection;
    const uint8_t *address = (const uint8_t *)(rc3_data_base + offset);

    if (memcmp(address, expected, size) != 0)
        return -1;
    injection = taiInjectData(modid, 1, offset, replacement, size);
    if (injection < 0)
        return -1;
    injections[injection_count++] = injection;
    return 0;
}

static int add_table_reference_patch(SceUID modid, uint32_t offset,
                                     int movt, unsigned int rd,
                                     const uint8_t expected[4],
                                     uintptr_t table_address) {
    CodePatch patch;
    patch.offset = offset;
    patch.size = 4;
    memcpy(patch.expected, expected, 4);
    encode_thumb_mov(patch.replacement, movt, rd,
                     (uint16_t)(movt ? table_address >> 16 : table_address));
    return add_patch(modid, &patch);
}

static int add_two_byte_patch(SceUID modid, uint32_t offset,
                              uint8_t old0, uint8_t old1,
                              uint8_t new0, uint8_t new1) {
    CodePatch patch;
    memset(&patch, 0, sizeof(patch));
    patch.offset = offset;
    patch.size = 2;
    patch.expected[0] = old0;
    patch.expected[1] = old1;
    patch.replacement[0] = new0;
    patch.replacement[1] = new1;
    return add_patch(modid, &patch);
}

static int add_four_byte_patch(SceUID modid, uint32_t offset,
                               const uint8_t expected[4],
                               const uint8_t replacement[4]) {
    CodePatch patch;
    patch.offset = offset;
    patch.size = 4;
    memcpy(patch.expected, expected, 4);
    memcpy(patch.replacement, replacement, 4);
    return add_patch(modid, &patch);
}

#ifdef RC3_LOBBY_TEST
static void install_arena_trail_patch(void) {
    static const uint8_t old_a[2] = {0x28, 0x2C};
    static const uint8_t new_a[2] = {0x27, 0x2C};
    static const uint8_t old_b[4] = {0xBC, 0xF1, 0x28, 0x0F};
    static const uint8_t new_b[4] = {0xBC, 0xF1, 0x27, 0x0F};
    static const uint8_t old_arm[4] = {0xBE, 0xF1, 0x28, 0x0F};
    static const uint8_t new_arm[4] = {0xBE, 0xF1, 0x27, 0x0F};
    char line[112];

    if (arena_trail_patch[0] >= 0 || rc3_modid < 0)
        return;
    if (memcmp((const void *)(rc3_base + ARENA_TRAIL_CMP_A_OFFSET),
               old_a, 2) != 0 ||
        memcmp((const void *)(rc3_base + ARENA_TRAIL_CMP_B_OFFSET),
               old_b, 4) != 0 ||
        memcmp((const void *)(rc3_base + ARENA_TRAIL_ARM_OFFSET),
               old_arm, 4) != 0) {
        append_log("Arena trail patch: unexpected bytes; skipped.\n");
        arena_trail_patch[0] = 0x7FFFFFFF;
        return;
    }
    arena_trail_patch[0] = taiInjectData(rc3_modid, 0,
                                         ARENA_TRAIL_CMP_A_OFFSET, new_a, 2);
    arena_trail_patch[1] = taiInjectData(rc3_modid, 0,
                                         ARENA_TRAIL_CMP_B_OFFSET, new_b, 4);
    /* Arming check (PS3 0x6287F8 uses 0x27 with the same 23-frame gate). */
    arena_trail_patch[2] = taiInjectData(rc3_modid, 0,
                                         ARENA_TRAIL_ARM_OFFSET, new_arm, 4);
    snprintf(line, sizeof(line),
             "Arena trail patch: installed a=%08X b=%08X arm=%08X.\n",
             (unsigned int)arena_trail_patch[0],
             (unsigned int)arena_trail_patch[1],
             (unsigned int)arena_trail_patch[2]);
    append_log(line);
    if (arena_trail_patch[0] < 0)
        arena_trail_patch[0] = 0x7FFFFFFF;
}

static void release_arena_trail_patch(void) {
    int i;
    for (i = 0; i < 3; ++i) {
        if (arena_trail_patch[i] >= 0 && arena_trail_patch[i] != 0x7FFFFFFF)
            taiInjectRelease(arena_trail_patch[i]);
        arena_trail_patch[i] = -1;
    }
    for (i = 0; i < 3; ++i) {
        if (arena_gstream_patch[i] >= 0 &&
            arena_gstream_patch[i] != 0x7FFFFFFF)
            taiInjectRelease(arena_gstream_patch[i]);
        arena_gstream_patch[i] = -1;
    }
}

static int install_arena_gstream_patch(void) {
    static const uint8_t old_request[2] = {0x58, 0xD1};
    static const uint8_t old_register[4] = {0x40, 0xF0, 0xB9, 0x80};
    static const uint8_t nop2[2] = {0x00, 0xBF};
    static const uint8_t nop4[4] = {0x00, 0xBF, 0x00, 0xBF};
    static const uint8_t old_arm[2] = {0x08, 0x70};
    char line[140];

    if (arena_gstream_patch[0] == 0x7FFFFFFF)
        return 0;
    if (arena_gstream_patch[0] >= 0)
        return 1;
    if (rc3_modid < 0 ||
        memcmp((const void *)(rc3_base + ARENA_GSTREAM_REQUEST_GATE),
               old_request, 2) != 0 ||
        memcmp((const void *)(rc3_base + ARENA_GSTREAM_REGISTER_GATE),
               old_register, 4) != 0 ||
        memcmp((const void *)(rc3_base + ARENA_GADGET_ARM_MODE_STORE),
               old_arm, 2) != 0) {
        append_log("Arena gadget stream patch: unexpected bytes; skipped.\n");
        arena_gstream_patch[0] = 0x7FFFFFFF;
        return 0;
    }
    arena_gstream_patch[0] = taiInjectData(
        rc3_modid, 0, ARENA_GSTREAM_REQUEST_GATE, nop2, 2);
    arena_gstream_patch[1] = taiInjectData(
        rc3_modid, 0, ARENA_GSTREAM_REGISTER_GATE, nop4, 4);
    /* Campaign firearms set 0x81A0F49C (def+0x18) which makes 0x8111C190
     * build an arm layer on class 1; MP levels do not load class 1, so the
     * layer reads model[0xFF] and faults at 0x81179D88.  MP skins already
     * carry their own gun stance, so keep the arm mode at zero. */
    arena_gstream_patch[2] = taiInjectData(
        rc3_modid, 0, ARENA_GADGET_ARM_MODE_STORE, nop2, 2);
    *(volatile uint8_t *)(rc3_base + 0x00A0F49Cu) = 0;
    snprintf(line, sizeof(line),
             "Arena gadget stream patch: request=%08X register=%08X "
             "arm=%08X.\n",
             (unsigned int)arena_gstream_patch[0],
             (unsigned int)arena_gstream_patch[1],
             (unsigned int)arena_gstream_patch[2]);
    append_log(line);
    if (arena_gstream_patch[0] < 0 || arena_gstream_patch[1] < 0 ||
        arena_gstream_patch[2] < 0) {
        int i;
        for (i = 0; i < 3; ++i)
            if (arena_gstream_patch[i] >= 0)
                taiInjectRelease(arena_gstream_patch[i]);
        arena_gstream_patch[1] = -1;
        arena_gstream_patch[2] = -1;
        arena_gstream_patch[0] = 0x7FFFFFFF;
        return 0;
    }
    return 1;
}

static int arena_plausible_pointer(uintptr_t value) {
    return value >= 0x81000000u && value < 0xA0000000u;
}

/* Returns the gadgets.ps3 slot of class_id, or -1. */
static int arena_gstream_slot(uintptr_t header, unsigned int class_id) {
    int i;
    if (!arena_plausible_pointer(header))
        return -1;
    for (i = 0; i < 0x30; ++i)
        if (*(volatile uint32_t *)(header + 0x240u + i * 4u) == class_id)
            return i;
    return -1;
}

static void log_arena_gstream(const char *phase) {
    uintptr_t stream = rc3_base + ARENA_GSTREAM_OFFSET;
    uintptr_t header = *(volatile uintptr_t *)(stream + 0x44u);
    int slot = arena_gstream_slot(header, ARENA_NATIVE_GUN_CLASS);
    char line[400];

    snprintf(line, sizeof(line),
             "Arena gadget stream %s: w00=%08X w04=%08X w08=%08X "
             "w0C=%08X w10=%08X w14=%08X w30=%08X w34=%08X w38=%08X "
             "w3C=%08X buf40=%08X hdr44=%08X w48=%08X slot=%d "
             "src=%08X size=%08X snd=%08X map18BE=%02X map1851=%02X "
             "sel=%u gun=%u built=%u held=%08X ammo=%u own=%02X.\n",
             phase,
             (unsigned int)*(volatile uint32_t *)(stream + 0x00u),
             (unsigned int)*(volatile uint32_t *)(stream + 0x04u),
             (unsigned int)*(volatile uint32_t *)(stream + 0x08u),
             (unsigned int)*(volatile uint32_t *)(stream + 0x0Cu),
             (unsigned int)*(volatile uint32_t *)(stream + 0x10u),
             (unsigned int)*(volatile uint32_t *)(stream + 0x14u),
             (unsigned int)*(volatile uint32_t *)(stream + 0x30u),
             (unsigned int)*(volatile uint32_t *)(stream + 0x34u),
             (unsigned int)*(volatile uint32_t *)(stream + 0x38u),
             (unsigned int)*(volatile uint32_t *)(stream + 0x3Cu),
             (unsigned int)*(volatile uint32_t *)(stream + 0x40u),
             (unsigned int)header,
             (unsigned int)*(volatile uint32_t *)(stream + 0x48u),
             slot,
             slot >= 0 ? (unsigned int)*(volatile uint32_t *)
                 (header + slot * 4u) : 0u,
             slot >= 0 ? (unsigned int)*(volatile uint32_t *)
                 (header + 0xC0u + slot * 4u) : 0u,
             slot >= 0 ? (unsigned int)*(volatile uint32_t *)
                 (header + 0x180u + slot * 4u) : 0u,
             (unsigned int)*(volatile uint8_t *)
                 (rc3_base + 0x00B8AF90u + ARENA_NATIVE_GUN_CLASS),
             (unsigned int)*(volatile uint8_t *)
                 (rc3_base + 0x00B8AF90u + ARENA_NATIVE_GUN_SHOT_CLASS),
             (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0F4C4u),
             (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0CE88u),
             (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0E0D8u),
             (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0E0B0u),
             (unsigned int)*(volatile uint32_t *)
                 (rc3_base + 0x00A0F900u + ARENA_NATIVE_GUN_GADGET * 4u),
             (unsigned int)*(volatile uint8_t *)
                 (rc3_base + 0x00A0FB70u + ARENA_NATIVE_GUN_GADGET));
    append_log(line);
}

#define ARENA_CLASS_COUNT_OFFSET 0xB8CF90u
#define ARENA_GADGET_TEARDOWN_OFFSET 0x113E8Cu
#define ARENA_GAME_FRAME_OFFSET 0x9644C0u

#include "rc3_arena_weapons.inc"

/* Prepare the native stream/loadout; the owner-frame service performs
 * replacement only after the previous held callback has been destroyed. */
static int load_arena_native_gun(void) {
    return arena_weapon_owned(47u) && arena_weapon_available(47u) && arena_weapon_prepare();
}

/* Put the held gadget away through the native teardown 0x81113E8C so the
 * retained constructor 0x8111FE72 builds `gadget` a couple of frames later. */
static void switch_arena_gadget(unsigned int gadget) {
    if(arena_weapon_definition(gadget)) {
        arena_weapon_select(gadget);
        return;
    }
    arena_weapon_request=arena_weapon_stage=0;
    uint32_t held = *(volatile uint32_t *)(rc3_base + 0x00A0E0B0u);
    char line[160];

    *(volatile uint32_t *)(rc3_base + 0x00A0F4C4u) = gadget;
    __sync_synchronize();
    if (*(volatile uint32_t *)(rc3_base + 0x00A0E0D8u) == gadget)
        return;
    if (held)
        ((void (*)(int, int))
            ((rc3_base + ARENA_GADGET_TEARDOWN_OFFSET) | 1u))(
                0, *(volatile int *)(rc3_base + ARENA_GAME_FRAME_OFFSET) + 2);
    __sync_synchronize();
    snprintf(line, sizeof(line),
             "Arena gadget switch: -> %u (was held=%08X); held now=%08X "
             "built=%u.\n", gadget, (unsigned int)held,
             (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0E0B0u),
             (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0E0D8u));
    append_log(line);
}

/* Change only the verified base N60 definition while the arena owns it.
 * Native HUD, ammo awards and clamps all consume this same halfword. */
static int install_arena_native_gun_capacity(void) {
    uintptr_t main_context;
    uintptr_t definition = rc3_base + 0x00809500u +
                           ARENA_NATIVE_GUN_GADGET * 0xF0u;
    volatile uint16_t *capacity = (volatile uint16_t *)(definition + 0x8Au);
    unsigned int mapped;
    unsigned int oclass;
    unsigned int value;
    char line[192];
    if (arena_native_gun_capacity_failed ||
        arena_match_phase != ARENA_PHASE_RUNNING || arena_target_level < 40 ||
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) != arena_target_level ||
        *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET) != 1 ||
        !*(volatile uintptr_t *)(rc3_base + 0x00A0F470u))
        return 0;
    main_context = *(volatile uintptr_t *)(rc3_data_base +
                                           MAIN_CONTEXT_PTR_DATA_OFFSET);
    if (!main_context || !*(volatile uint8_t *)(main_context + 0xC8u))
        return 0;
    mapped = *(volatile uint8_t *)(rc3_base + 0x00816468u +
                                   ARENA_NATIVE_GUN_GADGET);
    oclass = *(volatile uint16_t *)(definition + 0x10u);
    value = *capacity;
    if (mapped != ARENA_NATIVE_GUN_GADGET || oclass != ARENA_NATIVE_GUN_CLASS ||
        value != (arena_native_gun_capacity_slot ? ARENA_NATIVE_GUN_CAPACITY : 150u)) {
        arena_native_gun_capacity_failed = 1;
        snprintf(line, sizeof(line),
                 "Arena N60 capacity: validation failed map=%u class=%04X max=%u owned=%d; refill disabled.\n",
                 mapped, oclass, value, arena_native_gun_capacity_slot != 0);
        append_log(line);
        return 0;
    }
    if (!arena_native_gun_capacity_slot) {
        arena_native_gun_saved_capacity = *capacity;
        arena_native_gun_capacity_slot = (uintptr_t)capacity;
        *capacity = (uint16_t)ARENA_NATIVE_GUN_CAPACITY;
        __sync_synchronize();
        append_log("Arena N60 capacity: verified gadget47 max150 -> PS3 MP max500.\n");
    }
    return 1;
}

static void release_arena_native_gun_capacity(void) {
    arena_weapons_release();
    if (arena_native_gun_capacity_slot) {
        volatile uint16_t *capacity =
            (volatile uint16_t *)arena_native_gun_capacity_slot;
        /* Restore the owned definition even if the gadget map has changed;
         * do not overwrite a different value installed by another owner. */
        if (*capacity == ARENA_NATIVE_GUN_CAPACITY) {
            *capacity = arena_native_gun_saved_capacity;
            __sync_synchronize();
            append_log("Arena N60 capacity: restored saved campaign maximum.\n");
        } else {
            append_log("Arena N60 capacity: value changed externally; restore skipped.\n");
        }
    }
    arena_native_gun_capacity_slot = 0;
    arena_native_gun_saved_capacity = 0;
    arena_native_gun_capacity_failed = 0;
}

/* Explicit spawn/refill only. Ordinary weapon selection is ammo-neutral,
 * including at zero, so switching away and back cannot create free ammo. */
static int refill_arena_native_gun(const char *reason) {
    return arena_weapon_owned(47u) && arena_weapon_grant(47u,reason);
}

static void equip_arena_native_gun(void) {
    switch_arena_gadget(ARENA_NATIVE_GUN_GADGET);
}

static int arena_weapon_default_loadout(void) {
    unsigned int gadget;
    if(!arena_weapon_prepare())return 0;
    gadget=arena_setup_weapon_enabled(47u)?47u:111u;
    if(!arena_weapon_grant(gadget,"configured initial supply"))return 0;
    return arena_weapon_select(gadget);
}

static int arena_native_gun_loaded(void) {
    return arena_weapon_resident(47u);
}

static int count_patch_start = -1;

static int install_menu_count_patches(SceUID modid, int count) {
    static const uint8_t old_last[4] = {0x5F, 0xF0, 0x02, 0x0A};
    static const uint8_t old_touch[4] = {0xB8, 0xF1, 0x03, 0x0F};
    uint8_t new_last[4] = {0x5F, 0xF0, (uint8_t)(count - 1), 0x0A};
    uint8_t new_touch[4] = {0xB8, 0xF1, (uint8_t)count, 0x0F};

    count_patch_start = injection_count;
    if (add_two_byte_patch(modid, MENU_INIT_COUNT_OFFSET,
                           0x03, 0x2F, (uint8_t)count, 0x2F) < 0 ||
        add_two_byte_patch(modid, MENU_LAYOUT_COUNT_OFFSET,
                           0x03, 0x24, (uint8_t)count, 0x24) < 0 ||
        add_two_byte_patch(modid, MENU_DIVIDER_COUNT_OFFSET,
                           0x02, 0x24, (uint8_t)(count - 1), 0x24) < 0 ||
        add_four_byte_patch(modid, MENU_LAST_INDEX_OFFSET,
                            old_last, new_last) < 0 ||
        add_four_byte_patch(modid, MENU_TOUCH_COUNT_OFFSET,
                            old_touch, new_touch) < 0 ||
        add_two_byte_patch(modid, MENU_DOWN_COUNT_OFFSET,
                           0x03, 0x2A, (uint8_t)count, 0x2A) < 0 ||
        add_two_byte_patch(modid, MENU_DRAW_COUNT_OFFSET,
                           0x03, 0x2C, (uint8_t)count, 0x2C) < 0)
        return -1;
    return 0;
}

static int switch_menu_count(int count) {
    int index;
    if (count_patch_start < 0)
        return -1;
    for (index = injection_count - 1; index >= count_patch_start; --index) {
        if (injections[index] >= 0)
            taiInjectRelease(injections[index]);
        injections[index] = -1;
    }
    injection_count = count_patch_start;
    return install_menu_count_patches(rc3_modid, count);
}

static int title_update_hook(int context) {
    typedef int (*NativeInit)(void);
    typedef void (*NativeCleanup)(void);
    NativeInit native_init =
        (NativeInit)((rc3_base + MENU_NATIVE_INIT_OFFSET) | 1u);
    NativeCleanup native_cleanup =
        (NativeCleanup)((rc3_base + MENU_NATIVE_CLEANUP_OFFSET) | 1u);

    if (lobby_reopen_pending) {
        lobby_reopen_pending = 0;
        native_cleanup();
        lobby_manager_reset();
        lobby_ui_active = 1;
        append_log("LobbyGUI manager: reused loaded native lobby resources.\n");
    } else if (lobby_menu_pending && lobby_screen != 1) {
        lobby_menu_pending = 0;
        native_cleanup();
        initialize_lobby_table();
        if (switch_menu_count(4) < 0) {
            append_log("Native lobby: could not switch renderer to four rows.\n");
            initialize_restored_table();
            if (switch_menu_count(5) == 0) {
                *(volatile int *)(rc3_data_base + MENU_SELECTION_DATA_OFFSET) = 2;
                native_init();
            }
            lobby_screen = 0;
            lobby_menu_active = 0;
        } else {
            *(volatile int *)(rc3_data_base + MENU_SELECTION_DATA_OFFSET) = 0;
            native_init();
            lobby_menu_active = 1;
            lobby_screen = 1;
            append_log("Native lobby: four-row title-context screen initialized.\n");
        }
    } else if (local_menu_pending) {
        local_menu_pending = 0;
        native_cleanup();
        initialize_local_players_table();
        if (switch_menu_count(5) < 0) {
            append_log("Native lobby: could not initialize Local Players screen.\n");
            initialize_lobby_table();
            if (switch_menu_count(4) == 0) {
                *(volatile int *)(rc3_data_base + MENU_SELECTION_DATA_OFFSET) = 0;
                native_init();
                lobby_screen = 1;
                lobby_menu_active = 1;
            } else {
                lobby_screen = 0;
                lobby_menu_active = 0;
            }
        } else {
            *(volatile int *)(rc3_data_base + MENU_SELECTION_DATA_OFFSET) = 0;
            native_init();
            lobby_menu_active = 1;
            lobby_screen = 2;
            append_log("Native lobby: Local Players controller screen initialized.\n");
        }
    } else if (title_menu_pending && lobby_menu_active) {
        title_menu_pending = 0;
        native_cleanup();
        initialize_restored_table();
        if (switch_menu_count(5) == 0) {
            *(volatile int *)(rc3_data_base + MENU_SELECTION_DATA_OFFSET) = 2;
            native_init();
            lobby_menu_active = 0;
            lobby_screen = 0;
            append_log("Native lobby: restored five-row title screen.\n");
        }
    }
    if (lobby_ui_active) {
        /* Re-entry is serviced from this title-update hook.  Do not forward
         * lobby button presses into the retained title controller: its old
         * selection can otherwise open Options or another retail screen. */
        native_lobby_tick();
        return 0;
    }
    {
        int result;
        typedef int (*TitleUpdateFn)(int);
        struct _tai_hook_user *current =
            (struct _tai_hook_user *)title_update_ref;
        struct _tai_hook_user *next =
            (struct _tai_hook_user *)current->next;
        TitleUpdateFn function =
            (TitleUpdateFn)(next ? next->func : current->old);
        result = function(context);
        if (state39_request_pending)
            request_state39_scene();
        return result;
    }
}

static void log_state39_scene_snapshot(const char *tag, uintptr_t result) {
    char line[320];
    snprintf(line, sizeof(line),
             "State39 causal %s: result=%08X current=%d pending=%d flag=%d "
             "cameras=%08X count=%u mobys=%08X..%08X armed=%d complete=%d "
             "arena=%d.\n",
             tag, (unsigned int)result,
             *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET),
             *(volatile int *)(rc3_data_base + FRONTEND_REQUEST_DATA_OFFSET),
             *(volatile int *)(rc3_data_base + FRONTEND_TRANSITION_DATA_OFFSET),
             (unsigned int)*(volatile uintptr_t *)(
                 rc3_base + GAME_CAMERA_TABLE_OFFSET),
             *(volatile unsigned int *)(rc3_base + GAME_CAMERA_COUNT_OFFSET),
             (unsigned int)*(volatile uintptr_t *)(
                 rc3_base + MOBY_ARRAY_BEGIN_OFFSET),
             (unsigned int)*(volatile uintptr_t *)(
                 rc3_base + MOBY_ARRAY_END_OFFSET),
             state39_handoff_armed, state39_completion_seen,
             state39_arena_launch_pending);
    append_log(line);
}

static uintptr_t state39_level_builder_hook(uintptr_t a0, uintptr_t a1,
                                             uintptr_t a2, uintptr_t a3) {
    typedef uintptr_t (*GenericFn)(uintptr_t, uintptr_t, uintptr_t, uintptr_t);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)state39_level_builder_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    GenericFn function = (GenericFn)(next ? next->func : current->old);
    uintptr_t result;
    int trace = state39_handoff_armed && state39_builder_trace_count < 4u;
    if (trace)
        log_state39_scene_snapshot("builder-enter", a0);
    result = function(a0, a1, a2, a3);
    if (state39_handoff_armed &&
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) == 39) {
        uintptr_t camera_table = *(volatile uintptr_t *)(
            rc3_base + GAME_CAMERA_TABLE_OFFSET);
        unsigned int camera_count = *(volatile unsigned int *)(
            rc3_base + GAME_CAMERA_COUNT_OFFSET);
        if (camera_table && camera_count == 8u) {
            state39_saved_camera_table = camera_table;
            state39_saved_camera_count = camera_count;
        }
    }
    if (trace) {
        log_state39_scene_snapshot("builder-exit", result);
        ++state39_builder_trace_count;
    }
    if (state39_world_build_gate_forced) {
        *(volatile uint8_t *)(rc3_base + 0x00A0F4A2u) =
            state39_saved_world_build_gate;
        __sync_synchronize();
        state39_world_build_gate_forced = 0;
        append_log("State39 builder gate: restored after world builder.\n");
    }
    return result;
}

static uintptr_t state39_async_complete_hook(uintptr_t result_code,
                                              uintptr_t context,
                                              uintptr_t a2, uintptr_t a3) {
    typedef uintptr_t (*GenericFn)(uintptr_t, uintptr_t, uintptr_t, uintptr_t);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)state39_async_complete_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    GenericFn function = (GenericFn)(next ? next->func : current->old);
    uintptr_t result;
    int trace = state39_handoff_armed && state39_complete_trace_count < 8u;
    if (trace)
        log_state39_scene_snapshot("async-complete-enter", result_code);
    result = function(result_code, context, a2, a3);
    if (trace) {
        log_state39_scene_snapshot("async-complete-exit", result);
        ++state39_complete_trace_count;
    }
    return result;
}

static uintptr_t frontend_view_bind_hook(uintptr_t slot, uintptr_t a1,
                                         uintptr_t flags_low,
                                         uintptr_t flags_high) {
    typedef uintptr_t (*GenericFn)(uintptr_t, uintptr_t, uintptr_t, uintptr_t);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)frontend_view_bind_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    GenericFn function = (GenericFn)(next ? next->func : current->old);
    uintptr_t result;
    ++main_thread_heartbeat;
    if (state39_handoff_armed && slot == 0x16u &&
        state39_view_trace_count < 12u) {
        char tag[64];
        snprintf(tag, sizeof(tag), "view-16-enter flags=%08X/%08X",
                 (unsigned int)flags_low, (unsigned int)flags_high);
        log_state39_scene_snapshot(tag, a1);
        ++state39_view_trace_count;
    }
    result = function(slot, a1, flags_low, flags_high);
    return result;
}

static uintptr_t continue_frontend_scene_submit(int index, uintptr_t a0,
                                                 uintptr_t a1, uintptr_t a2,
                                                 uintptr_t a3) {
    typedef uintptr_t (*GenericFn)(uintptr_t, uintptr_t, uintptr_t, uintptr_t);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)frontend_scene_submit_refs[index];
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    GenericFn function = (GenericFn)(next ? next->func : current->old);
    ++main_thread_heartbeat;
    return function(a0, a1, a2, a3);
}

/* v77: official lobby background.  The multiplayer lobby shows the same
 * Metropolis panorama as the retained level-39 loading draw 0x811EFDE0, but
 * scrolling the opposite way and more slowly.  0x811EFDE0 cannot be reused
 * directly: it steps its scroll globals by -1.0 and appends the loading
 * fade/logo/spinner.  Reproduce only its two wrapped 2x2 tile copies
 * (0x2D/0x2C over 0x2F/0x2E) using the same native texture lookup
 * 0x810E6C62, quad draw 0x810E7F52 and GS state packers, with opaque alpha so
 * the frontend 3D scene behind it is fully covered.  Drawn at the start of
 * 0x8123CDE8, i.e. inside the frontend view-0x16 pass after the world render
 * and before the retained UI widgets are submitted. */
#define LOBBY_RENDER_STATE_OFFSET          0x009645F8u
#define LOBBY_TEXTURE_OWNER_OFFSET         0x00B53E50u
#define LOBBY_SCREEN_SIZE_OFFSET           0x00A04FC0u
#define LOBBY_TEXTURE_LOOKUP_OFFSET        0x000E6C62u
#define LOBBY_SPRITE_QUAD_OFFSET           0x000E7F52u
#define LOBBY_RENDER_STATE_BIND_OFFSET     0x002009AEu
#define LOBBY_GS_ALPHA_PACK_OFFSET         0x0002328Eu
#define LOBBY_GS_BLEND_PACK_OFFSET         0x000232F6u
#define LOBBY_GS_TEST_PACK_OFFSET          0x00023382u
/* v78: 0x2D..0x2F are another map's art.  The retained arena loading helper
 * 0x811F0C84 selects map_index + 0x1A; Metropolis (4) is image 0x1E, drawn
 * as one quad of 2x screen width scrolling -0.5/frame.  The lobby reverses
 * that and runs slower. */
#define LOBBY_PANORAMA_IMAGE_ID            0x1E
#define LOBBY_PANORAMA_SCROLL_STEP         0.25f
#define LOBBY_PANORAMA_COLOR               0x80696969u

static void lobby_panorama_draw(void) {
    typedef uintptr_t (*TextureLookupFn)(int id);
    typedef void (*SpriteQuadFn)(int u, int v, int du, int dv,
                                 float x, float y, float w, float h,
                                 uint64_t color, uintptr_t texture);
    typedef void (*StateBindFn)(int slot, uint64_t flags);
    typedef uint64_t (*BlendPackFn)(int, int, int, int, int, int);
    typedef uint64_t (*AlphaPackFn)(int, int, int, int, int);
    typedef uint64_t (*TestPackFn)(int, int, int, int, int, int, int, int);
    int current_level =
        *(volatile const int *)(rc3_base + CURRENT_LEVEL_OFFSET);
    uintptr_t owner;
    volatile uint64_t *state;
    uint64_t saved_blend, saved_test, saved_alpha;
    uintptr_t texture;
    int screen_w, screen_h;
    float width, height, span;
    int copy;

    if (!(lobby_ui_active && state39_handoff_armed &&
          state39_completion_seen && !state39_arena_launch_pending &&
          current_level == 39) || lobby_panorama_drawn_this_frame)
        return;
    lobby_panorama_drawn_this_frame = 1;

    screen_w = *(volatile const int *)(rc3_base + LOBBY_SCREEN_SIZE_OFFSET);
    screen_h = *(volatile const int *)(rc3_base + LOBBY_SCREEN_SIZE_OFFSET +
                                       4u);
    owner = *(volatile const uintptr_t *)(rc3_base +
                                          LOBBY_TEXTURE_OWNER_OFFSET);
    if (screen_w <= 0 || screen_w > 4096 || screen_h <= 0 ||
        screen_h > 4096 || !owner ||
        !*(volatile const uintptr_t *)(owner + 0x24u) ||
        !*(volatile const uintptr_t *)(owner + 0x2Cu)) {
        if (!lobby_panorama_draw_logged) {
            char line[160];
            lobby_panorama_draw_logged = 1;
            snprintf(line, sizeof(line),
                     "Lobby panorama: skipped (screen=%dx%d owner=%08X).\n",
                     screen_w, screen_h, (unsigned int)owner);
            append_log(line);
        }
        return;
    }

    texture = ((TextureLookupFn)((rc3_base + LOBBY_TEXTURE_LOOKUP_OFFSET) |
                                 1u))(LOBBY_PANORAMA_IMAGE_ID);
    if (!texture)
        return;

    width = (float)screen_w;
    height = (float)screen_h;
    span = width * 2.0f;
    if (!lobby_panorama_scroll_ready) {
        lobby_panorama_scroll_phase = 0.0f;
        lobby_panorama_scroll_ready = 1;
    } else {
        lobby_panorama_scroll_phase += LOBBY_PANORAMA_SCROLL_STEP;
        if (lobby_panorama_scroll_phase >= span)
            lobby_panorama_scroll_phase -= span;
    }

    state = (volatile uint64_t *)(rc3_base + LOBBY_RENDER_STATE_OFFSET);
    saved_blend = state[0x00u / 8u];
    saved_test = state[0x10u / 8u];
    saved_alpha = state[0x38u / 8u];
    {
        StateBindFn bind = (StateBindFn)
            ((rc3_base + LOBBY_RENDER_STATE_BIND_OFFSET) | 1u);
        bind(6, ((BlendPackFn)((rc3_base + LOBBY_GS_BLEND_PACK_OFFSET) |
                               1u))(1, 1, 0, 0, 0, 0));
        bind(3, ((AlphaPackFn)((rc3_base + LOBBY_GS_ALPHA_PACK_OFFSET) |
                               1u))(0, 1, 0, 1, 0x80));
        bind(0x16, ((TestPackFn)((rc3_base + LOBBY_GS_TEST_PACK_OFFSET) |
                                 1u))(1, 0x4C, 4, 0x5B, 0, 0, 1, 0x58));
    }
    {
        SpriteQuadFn quad = (SpriteQuadFn)
            ((rc3_base + LOBBY_SPRITE_QUAD_OFFSET) | 1u);
        for (copy = 0; copy < 2; ++copy)
            quad(0, 0, 0x100, 0x100,
                 lobby_panorama_scroll_phase - span * (float)(1 - copy), 0.0f,
                 span, height, (uint64_t)LOBBY_PANORAMA_COLOR, texture);
    }
    state[0x00u / 8u] = saved_blend;
    state[0x10u / 8u] = saved_test;
    state[0x38u / 8u] = saved_alpha;

    if (!lobby_panorama_draw_logged) {
        char line[256];
        lobby_panorama_draw_logged = 1;
        snprintf(line, sizeof(line),
                 "Lobby panorama: v78 Metropolis image %02X drawn in "
                 "view-0x16 pass (screen=%dx%d tex=%08X dims=%ux%u "
                 "step=+%d/100 px).\n",
                 LOBBY_PANORAMA_IMAGE_ID, screen_w, screen_h,
                 (unsigned int)texture,
                 (unsigned int)*(volatile const uint16_t *)(texture + 0x18u),
                 (unsigned int)*(volatile const uint16_t *)(texture + 0x1Au),
                 (int)(LOBBY_PANORAMA_SCROLL_STEP * 100.0f));
        append_log(line);
    }
}

#define DEFINE_FRONTEND_SCENE_SUBMIT_HOOK(index)                            \
    static uintptr_t frontend_scene_submit_hook_##index(                    \
        uintptr_t a0, uintptr_t a1, uintptr_t a2, uintptr_t a3) {           \
        if (index == 0)                                                     \
            lobby_panorama_draw();                                          \
        if (state39_handoff_armed &&                                        \
            *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) == 39 &&     \
            state39_scene_submit_counts[index] < 12u) {                     \
            char tag[48];                                                    \
            snprintf(tag, sizeof(tag), "scene-submit-%d", index);          \
            log_state39_scene_snapshot(tag, a0);                             \
            ++state39_scene_submit_counts[index];                            \
        }                                                                    \
        return continue_frontend_scene_submit(index, a0, a1, a2, a3);       \
    }

DEFINE_FRONTEND_SCENE_SUBMIT_HOOK(0)
DEFINE_FRONTEND_SCENE_SUBMIT_HOOK(1)
DEFINE_FRONTEND_SCENE_SUBMIT_HOOK(2)

static void *const frontend_scene_submit_hooks[3] = {
    frontend_scene_submit_hook_0,
    frontend_scene_submit_hook_1,
    frontend_scene_submit_hook_2
};

static const uint32_t frontend_scene_submit_offsets[3] = {
    FRONTEND_SCENE_SUBMIT_0_OFFSET,
    FRONTEND_SCENE_SUBMIT_1_OFFSET,
    FRONTEND_SCENE_SUBMIT_2_OFFSET
};

static int continue_frontend_scene_queue(int index, uintptr_t scheduler,
                                          uintptr_t callback) {
    typedef int (*QueueFn)(uintptr_t, uintptr_t);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)frontend_scene_queue_refs[index];
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    QueueFn function = (QueueFn)(next ? next->func : current->old);
    return function(scheduler, callback);
}

static int frontend_scene_queue_hook_common(int index, uintptr_t scheduler,
                                             uintptr_t callback) {
    uintptr_t owner = scheduler ?
        *(volatile uintptr_t *)(scheduler + 4u) : 0;
    unsigned int count_offset = index ? 0x74u : 0x60u;
    unsigned int before = owner ?
        *(volatile unsigned int *)(owner + count_offset) : 0;
    int result = continue_frontend_scene_queue(index, scheduler, callback);
    if (state39_handoff_armed && state39_scene_queue_counts[index] < 24u) {
        char line[192];
        unsigned int after = owner ?
            *(volatile unsigned int *)(owner + count_offset) : 0;
        snprintf(line, sizeof(line),
                 "State39 queue-%d: owner=%08X callback=%08X "
                 "count=%u->%u result=%d.\n",
                 index, (unsigned int)owner, (unsigned int)callback,
                 before, after, result);
        append_log(line);
        ++state39_scene_queue_counts[index];
    }
    return result;
}

static int frontend_scene_queue_hook_0(uintptr_t scheduler,
                                        uintptr_t callback) {
    return frontend_scene_queue_hook_common(0, scheduler, callback);
}

static int frontend_scene_queue_hook_1(uintptr_t scheduler,
                                        uintptr_t callback) {
    return frontend_scene_queue_hook_common(1, scheduler, callback);
}

static void *const frontend_scene_queue_hooks[2] = {
    frontend_scene_queue_hook_0,
    frontend_scene_queue_hook_1
};

static const uint32_t frontend_scene_queue_offsets[2] = {
    FRONTEND_SCENE_QUEUE_EARLY_OFFSET,
    FRONTEND_SCENE_QUEUE_LATE_OFFSET
};

static void install_combined_state39_trace(void) {
    int index;
    if (state39_level_builder_hook_uid < 0)
        state39_level_builder_hook_uid = taiHookFunctionOffset(
            &state39_level_builder_ref, rc3_modid, 0,
            STATE39_LEVEL_BUILDER_OFFSET, 1, state39_level_builder_hook);
    if (state39_async_complete_hook_uid < 0)
        state39_async_complete_hook_uid = taiHookFunctionOffset(
            &state39_async_complete_ref, rc3_modid, 0,
            STATE39_ASYNC_COMPLETE_OFFSET, 1, state39_async_complete_hook);
    if (frontend_view_bind_hook_uid < 0)
        frontend_view_bind_hook_uid = taiHookFunctionOffset(
            &frontend_view_bind_ref, rc3_modid, 0,
            FRONTEND_VIEW_BIND_OFFSET, 1, frontend_view_bind_hook);
    for (index = 0; index < 3; ++index) {
        if (frontend_scene_submit_hook_uids[index] < 0)
            frontend_scene_submit_hook_uids[index] = taiHookFunctionOffset(
                &frontend_scene_submit_refs[index], rc3_modid, 0,
                frontend_scene_submit_offsets[index], 1,
                frontend_scene_submit_hooks[index]);
    }
    for (index = 0; index < 2; ++index) {
        if (frontend_scene_queue_hook_uids[index] < 0)
            frontend_scene_queue_hook_uids[index] = taiHookFunctionOffset(
                &frontend_scene_queue_refs[index], rc3_modid, 0,
                frontend_scene_queue_offsets[index], 1,
                frontend_scene_queue_hooks[index]);
    }
    append_log("Combined trace: state39 builder/completion/view/scene and "
               "queue-registration probes installed.\n");
}

static int state39_update_hook(int context) {
    typedef int (*State39UpdateFn)(int);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)state39_update_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    State39UpdateFn function =
        (State39UpdateFn)(next ? next->func : current->old);
    if (0 && state39_handoff_armed && state39_resource_trace_count < 16u) {
        volatile const uint32_t *resource_owner =
            (volatile const uint32_t *)(rc3_base + 0x00B59410u);
        char line[256];
        snprintf(line, sizeof(line),
                 "State39 resource pre %u: owner=%08X fields="
                 "%08X/%08X/%08X blob=%08X/%08X/%08X "
                 "current=%d pending=%d transition=%d.\n",
                 state39_resource_trace_count,
                 (unsigned int)(uintptr_t)resource_owner,
                 (unsigned int)resource_owner[0x00u / 4u],
                 (unsigned int)resource_owner[0x04u / 4u],
                 (unsigned int)resource_owner[0x0Cu / 4u],
                 (unsigned int)resource_owner[0x24u / 4u],
                 (unsigned int)resource_owner[0x28u / 4u],
                 (unsigned int)resource_owner[0x2Cu / 4u],
                 *(volatile const int *)(rc3_base + CURRENT_LEVEL_OFFSET),
                 *(volatile const int *)(rc3_data_base +
                                          FRONTEND_REQUEST_DATA_OFFSET),
                 *(volatile const int *)(rc3_data_base +
                                          FRONTEND_TRANSITION_DATA_OFFSET));
        append_log(line);
    }
    int result = function(context);

    if (0 && state39_handoff_armed && state39_resource_trace_count < 16u) {
        volatile const uint32_t *resource_owner =
            (volatile const uint32_t *)(rc3_base + 0x00B59410u);
        char line[256];
        snprintf(line, sizeof(line),
                 "State39 resource post %u: result=%d fields="
                 "%08X/%08X/%08X blob=%08X/%08X/%08X "
                 "current=%d pending=%d transition=%d.\n",
                 state39_resource_trace_count, result,
                 (unsigned int)resource_owner[0x00u / 4u],
                 (unsigned int)resource_owner[0x04u / 4u],
                 (unsigned int)resource_owner[0x0Cu / 4u],
                 (unsigned int)resource_owner[0x24u / 4u],
                 (unsigned int)resource_owner[0x28u / 4u],
                 (unsigned int)resource_owner[0x2Cu / 4u],
                 *(volatile const int *)(rc3_base + CURRENT_LEVEL_OFFSET),
                 *(volatile const int *)(rc3_data_base +
                                          FRONTEND_REQUEST_DATA_OFFSET),
                 *(volatile const int *)(rc3_data_base +
                                          FRONTEND_TRANSITION_DATA_OFFSET));
        append_log(line);
        ++state39_resource_trace_count;
    }

    if (state39_handoff_armed && !state39_completion_seen &&
        !state39_world_loader_requested) {
        volatile const uint32_t *resource_owner =
            (volatile const uint32_t *)(rc3_base + 0x00B59410u);
        int current_level =
            *(volatile const int *)(rc3_base + CURRENT_LEVEL_OFFSET);
        int pending_level = *(volatile const int *)(
            rc3_data_base + FRONTEND_REQUEST_DATA_OFFSET);
        int transition = *(volatile const int *)(
            rc3_data_base + FRONTEND_TRANSITION_DATA_OFFSET);

        if (current_level == 39 && pending_level == 39 && transition == 1 &&
            resource_owner[0x24u / 4u] &&
            resource_owner[0x28u / 4u] &&
            resource_owner[0x2Cu / 4u]) {
            ++state39_resource_ready_frames;
        } else {
            state39_resource_ready_frames = 0;
        }

        /* The stripped dispatcher prepares the resources but omits the
         * common world builder. Also wait for its native callback to finish:
         * 811EFC2E returns nonzero only after the fade AND incoming loader
         * ready byte are complete. Calling the common loader earlier resets
         * stream phase81A03854 and leaves pending=-1, starving that incoming
         * ready byte on a fast cached re-entry. Consume the genuine native
         * completion on this same call, never synthesize it from pointers. */
        if (state39_resource_ready_frames >= 2u && result) {
            typedef void (*CommonLevelLoaderFn)(void);
            CommonLevelLoaderFn common_level_loader =
                (CommonLevelLoaderFn)((rc3_base +
                                       COMMON_LEVEL_LOADER_OFFSET) | 1u);
            /* State 39 is a multiplayer resident world.  The stripped Vita
             * dispatcher leaves both mode bytes cleared, which makes the
             * retained slot initializer dereference the absent campaign hero
             * at slot +0x240.  Restore the PS3 ownership mode before entering
             * any common-loader player/view stages. */
            enforce_multiplayer_context();
            /* v84: 0x8116F716 resets the level stream state machine
             * (0x8116CAC4) and reloads sound.bnk/chunkbank into the bank
             * slots 0x81A01D50.. by overwriting them, leaking the banks the
             * dispatcher already registered.  After Exit the leaked entry
             * aliases the next sound.bnk buffer and the register step fails
             * with 0x108 (duplicate), hanging re-entry in phase 3.  Release
             * the slots first exactly like 0x811EA402 does. */
            if (*(volatile const uint32_t *)(rc3_base + 0x007FA3C0u)) {
                typedef int (*BankUnloadFn)(uint32_t, int);
                BankUnloadFn bank_unload =
                    (BankUnloadFn)((rc3_base + 0x0061B2ECu) | 1u);
                volatile uint32_t *bank_slots =
                    (volatile uint32_t *)(rc3_base + 0x00A01D50u);
                unsigned int released = 0;
                unsigned int index;
                for (index = 0; index < 6u; ++index) {
                    uint32_t handle = bank_slots[index];
                    if (handle && handle != 0xFFFFFFFFu) {
                        bank_unload(handle, 1);
                        ++released;
                    }
                    if (handle) {
                        bank_slots[index] = 0u;
                        *(volatile uint32_t *)(rc3_base + 0x00B53A24u) = 0u;
                    }
                }
                __sync_synchronize();
                if (released) {
                    char bank_line[96];
                    snprintf(bank_line, sizeof(bank_line),
                             "State39 world owner: released %u dispatcher "
                             "sound bank(s) before reload.\n", released);
                    append_log(bank_line);
                }
            }
            state39_world_loader_requested = 1;
            state39_suppress_single_player_stages = 1;
            __sync_synchronize();
            {
                char ready_line[128];
                snprintf(ready_line, sizeof(ready_line),
                         "State39 world owner: native completion=%d input-ready=%d; coherent resources ready, invoking common loader.\n",
                         result, context);
                append_log(ready_line);
            }
            common_level_loader();
            __sync_synchronize();
            state39_suppress_single_player_stages = 0;
            append_log("State39 world owner: retained common loader returned.\n");
        }
    }

    if (state39_handoff_armed && !state39_update_seen) {
        state39_update_seen = 1;
        append_log("State39 diagnostic: native loader update reached.\n");
    }
    if (state39_handoff_armed && result && state39_world_loader_requested &&
        !state39_completion_seen) {
        if (state39_world_build_gate_forced) {
            *(volatile uint8_t *)(rc3_base + 0x00A0F4A2u) =
                state39_saved_world_build_gate;
            __sync_synchronize();
            state39_world_build_gate_forced = 0;
            append_log("State39 builder gate: completion fallback restored gate.\n");
        }
        append_log("State39 diagnostic: native loader signaled completion.\n");
        release_stale_transition_banks("state39 completion", 0);
        if (state39_arena_launch_pending) {
            state39_arena_launch_pending = 0;
            state39_handoff_armed = 0;
            state39_activation_frames = 0;
            lobby_ui_active = 0;
            lobby_scene_ready = 0;
            append_log("State39 handoff: requesting selected arena level.\n");
            request_test_arena();
        } else {
            if (state39_saved_camera_table &&
                state39_saved_camera_count == 8u) {
                *(volatile uintptr_t *)(rc3_base +
                    GAME_CAMERA_TABLE_OFFSET) = state39_saved_camera_table;
                *(volatile unsigned int *)(rc3_base +
                    GAME_CAMERA_COUNT_OFFSET) = state39_saved_camera_count;
                __sync_synchronize();
            }
            /* 0x8123CCD2 is a per-player UI-context initializer, not a
             * frontend callback reset.  Calling it here was unnecessary and
             * hid the retained mode-0x0B presentation path. */
            state39_activation_frames = 30;
            /* This is resource completion, not controller activation.
             * The activation boundary resets the manager after the native
             * dispatcher settles. Resetting here consumed the one-shot
             * arena return intent, then that later reset opened Main. */
            lobby_scene_ready = 1;
            append_log("LobbyGUI manager: waiting to restore the resident "
                       "level-39 marker after dispatcher completion.\n");
            append_log(arena_pause_return_to_create ?
                       "LobbyGUI manager: preserving Create Game destination until controller activation.\n" :
                       "LobbyGUI manager: scheduling screen 0x18 over the retained Metropolis scene.\n");
        }
        __sync_synchronize();
        state39_completion_seen = 1;
    }
    if (state39_handoff_armed && state39_completion_seen &&
        state39_arena_launch_pending) {
        state39_arena_launch_pending = 0;
        state39_handoff_armed = 0;
        state39_activation_frames = 0;
        lobby_ui_active = 0;
        append_log("State39 handoff: requesting selected arena at update boundary.\n");
        request_test_arena();
    }
    /* Returning completion dismisses the loading renderer. A rare native
     * completion before two coherent resource boundaries must wait for our
     * world build; subsequent calls keep polling the original callback. */
    if (state39_handoff_armed && !state39_world_loader_requested)
        return 0;
    return result;
}

/* v86 diagnostic: trace sound-bank registration/unregistration so the
 * re-entry 0x108 failure names the conflicting bank. */
static void bank_list_dump(const char *where) {
    typedef uint32_t (*BankNextFn)(uint32_t);
    BankNextFn bank_next = (BankNextFn)((rc3_base + 0x0061FBE4u) | 1u);
    uint32_t entry = *(volatile const uint32_t *)(rc3_base + 0x0089DDD4u);
    unsigned int index = 0;
    char line[160];
    while (entry && entry != 0xFFFFFFFFu && index < 48u) {
        snprintf(line, sizeof(line),
                 "Bank list (%s) #%u: %08X magic=%08X +14=%08X +20=%08X\n",
                 where, index, (unsigned int)entry,
                 (unsigned int)*(volatile const uint32_t *)entry,
                 (unsigned int)*(volatile const uint32_t *)(entry + 0x14u),
                 (unsigned int)*(volatile const uint32_t *)(entry + 0x20u));
        append_log(line);
        entry = bank_next(entry);
        ++index;
    }
    snprintf(line, sizeof(line), "Bank list (%s): %u entries.\n", where,
             index);
    append_log(line);
}

/* v86: the registered-bank list is snapshotted at the title just before
 * each state-39 request.  After the native level-39 unload anything still
 * registered that was not in that snapshot was leaked by the handoff; its
 * block is freed with the level and the next sound.bnk lands on it, making
 * 0x8162C1E6 fail with 0x108 (duplicate) and hang 0x8116CAC4 phase 3. */
enum { BANK_BASELINE_MAX = 64 };
static uint32_t bank_baseline[BANK_BASELINE_MAX];
static unsigned int bank_baseline_count;
static int bank_baseline_valid;

static void capture_bank_baseline(void) {
    typedef uint32_t (*BankNextFn)(uint32_t);
    BankNextFn bank_next = (BankNextFn)((rc3_base + 0x0061FBE4u) | 1u);
    uint32_t entry = *(volatile const uint32_t *)(rc3_base + 0x0089DDD4u);
    unsigned int count = 0;
    char line[96];
    while (entry && entry != 0xFFFFFFFFu && count < BANK_BASELINE_MAX) {
        bank_baseline[count++] = entry;
        entry = bank_next(entry);
    }
    bank_baseline_count = count;
    bank_baseline_valid = 1;
    snprintf(line, sizeof(line),
             "Bank baseline: %u registered bank(s) at title.\n", count);
    append_log(line);
}

static unsigned int release_leaked_banks(const char *where) {
    typedef uint32_t (*BankNextFn)(uint32_t);
    typedef int (*BankUnloadFn)(uint32_t, int);
    BankNextFn bank_next = (BankNextFn)((rc3_base + 0x0061FBE4u) | 1u);
    BankUnloadFn bank_unload =
        (BankUnloadFn)((rc3_base + 0x0061B2ECu) | 1u);
    uint32_t leaked[16];
    unsigned int leaked_count = 0;
    unsigned int walked = 0;
    unsigned int index;
    uint32_t entry = *(volatile const uint32_t *)(rc3_base + 0x0089DDD4u);
    char line[160];

    if (!bank_baseline_valid)
        return 0;
    while (entry && entry != 0xFFFFFFFFu && walked < 128u) {
        unsigned int known = 0;
        for (index = 0; index < bank_baseline_count; ++index) {
            if (bank_baseline[index] == entry) {
                known = 1;
                break;
            }
        }
        if (!known && leaked_count < 16u)
            leaked[leaked_count++] = entry;
        entry = bank_next(entry);
        ++walked;
    }
    for (index = 0; index < leaked_count; ++index) {
        uint32_t handle = leaked[index];
        uint32_t magic = *(volatile const uint32_t *)handle;
        int released = magic == 0x6B6C4253u;
        snprintf(line, sizeof(line),
                 "Bank leak (%s): %08X magic=%08X +14=%08X%s\n", where,
                 (unsigned int)handle, (unsigned int)magic,
                 (unsigned int)*(volatile const uint32_t *)(handle + 0x14u),
                 released ? " -> released" : " (skipped)");
        append_log(line);
        if (released)
            bank_unload(handle, 1);
    }
    snprintf(line, sizeof(line),
             "Bank leak check (%s): walked=%u baseline=%u leaked=%u.\n",
             where, walked, bank_baseline_count, leaked_count);
    append_log(line);
    return leaked_count;
}

/* v85: loading-screen transition banks (count [0x81FBBBE8], handles
 * [0x81FBBBF8 + i*4], loaded in place by 0x811E9712) are released only by the
 * retail scene tail (0x811E8C84 for 1..n, dispatcher 0x811EAA92 for 0).  The
 * state-39 handoff completes before that tail, so the banks stay registered
 * in [0x8189DDD4] after their level memory is freed.  The next sound.bnk
 * lands on the same address and 0x8162C1E6 rejects it with 0x108, hanging
 * 0x8116CAC4 in phase 3.  Release them while level 39 is still resident. */
static unsigned int release_stale_transition_banks(const char *where,
                                                   int do_release) {
    typedef int (*BankRegisteredFn)(uint32_t);
    typedef int (*BankUnloadFn)(uint32_t, int);
    BankRegisteredFn bank_registered =
        (BankRegisteredFn)((rc3_base + 0x0062C1ACu) | 1u);
    BankUnloadFn bank_unload =
        (BankUnloadFn)((rc3_base + 0x0061B2ECu) | 1u);
    volatile uint32_t *handles =
        (volatile uint32_t *)(rc3_base + 0x00FBBBF8u);
    unsigned int count =
        *(volatile const uint32_t *)(rc3_base + 0x00FBBBE8u);
    unsigned int released = 0;
    unsigned int index;
    char line[160];

    if (count > 10u)
        count = 10u;
    for (index = 0; index < count; ++index) {
        uint32_t handle = handles[index];
        int registered;
        uint32_t magic = 0;
        if (!handle || handle == 0xFFFFFFFFu)
            continue;
        registered = bank_registered(handle);
        if (registered)
            magic = *(volatile const uint32_t *)handle;
        snprintf(line, sizeof(line),
                 "Transition banks (%s): [%u] handle=%08X registered=%d "
                 "magic=%08X%s\n",
                 where, index, (unsigned int)handle, registered,
                 (unsigned int)magic,
                 (do_release && registered && magic == 0x6B6C4253u)
                     ? " -> released" : "");
        append_log(line);
        if (do_release && registered && magic == 0x6B6C4253u) {
            bank_unload(handle, 1);
            handles[index] = 0u;
            ++released;
        }
    }
    __sync_synchronize();
    return released;
}

/* Particle ownership is invalidated on every native allocation, including
 * unrelated effects reusing the same slot. Retire attached particles before
 * their Hero is destroyed; the original allocator/destructor own all memory. */
static uintptr_t nano_particle_allocator_hook(unsigned int type,unsigned int unused) {
    typedef uintptr_t (*AllocateFn)(unsigned int,unsigned int);
    struct _tai_hook_user *current=(struct _tai_hook_user *)nano_particle_allocator_ref;
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    AllocateFn function=(AllocateFn)(next?next->func:current->old);
    uintptr_t particle=function(type,unused);
    arena_nano_particles_allocated(particle);
    return particle;
}
static void nano_moby_destroy_hook(uintptr_t moby) {
    typedef void (*DestroyFn)(uintptr_t);
    struct _tai_hook_user *current=(struct _tai_hook_user *)nano_moby_destroy_ref;
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    DestroyFn function=(DestroyFn)(next?next->func:current->old);
    arena_nano_particles_before_destroy(moby);
    function(moby);
}
static void install_nano_particle_hooks(SceUID modid) {
    static const uint8_t allocator_code[10]={
        0x2D,0xE9,0xF0,0x43,0x81,0xB0,0x4E,0xF2,0x44,0x14};
    static const uint8_t destroy_code[10]={
        0x70,0xB5,0x4F,0xF2,0xA4,0x21,0xC8,0xF2,0xB8,0x11};
    int ready;
    if(nano_particle_allocator_uid<0 &&
       !memcmp((const void *)(rc3_base+0x000B7BFCu),allocator_code,sizeof(allocator_code)))
        nano_particle_allocator_uid=taiHookFunctionOffset(
            &nano_particle_allocator_ref,modid,0,0x000B7BFCu,1,nano_particle_allocator_hook);
    if(nano_moby_destroy_uid<0 &&
       !memcmp((const void *)(rc3_base+MOBY_DESTROY_OFFSET),destroy_code,sizeof(destroy_code)))
        nano_moby_destroy_uid=taiHookFunctionOffset(
            &nano_moby_destroy_ref,modid,0,MOBY_DESTROY_OFFSET,1,nano_moby_destroy_hook);
    ready=nano_particle_allocator_uid>=0 && nano_moby_destroy_uid>=0 &&
          state39_unload_hook_uid>=0;
    arena_nano_particles_enable(ready);
    append_log(ready?"Arena Nanotech: allocation, Hero and unload lifetime hooks ready.\n":
                     "Arena Nanotech: arrival withheld; required lifetime hook unavailable.\n");
}
static void release_nano_particle_hooks(void) {
    /* Retire while both native factories/free and owner memory still exist. */
    arena_nano_particles_enable(0);
    if(nano_moby_destroy_uid>=0) {
        taiHookRelease(nano_moby_destroy_uid,nano_moby_destroy_ref);
        nano_moby_destroy_uid=-1;
    }
    if(nano_particle_allocator_uid>=0) {
        taiHookRelease(nano_particle_allocator_uid,nano_particle_allocator_ref);
        nano_particle_allocator_uid=-1;
    }
}

static void state39_unload_hook(void) {
    typedef void (*LevelUnloadFn)(void);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)state39_unload_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    LevelUnloadFn function =
        (LevelUnloadFn)(next ? next->func : current->old);
    int current_level =
        *(volatile const int *)(rc3_base + CURRENT_LEVEL_OFFSET);
    int requested_level =
        *(volatile const int *)(rc3_data_base +
                                FRONTEND_REQUEST_DATA_OFFSET);

    /* This is the actual destructive boundary reached from 0x811EA890.
     * The earlier caller hook did not observe every state-39 path on
     * hardware.  Veto only the orphaned negative request while our lobby
     * owns a completed/finishing level-39 handoff. */
    if (state39_handoff_armed && !state39_arena_launch_pending &&
        current_level == 39 && requested_level < 0 &&
        *(volatile uintptr_t *)(rc3_base + GAME_CAMERA_TABLE_OFFSET) &&
        *(volatile unsigned int *)(rc3_base + GAME_CAMERA_COUNT_OFFSET) == 8u &&
        *(volatile uintptr_t *)(rc3_base + MOBY_ARRAY_BEGIN_OFFSET) &&
        *(volatile uintptr_t *)(rc3_base + MOBY_ARRAY_BEGIN_OFFSET) ==
            *(volatile uintptr_t *)(rc3_base + MOBY_ARRAY_END_OFFSET)) {
        if (!state39_async_bypass_logged) {
            char line[256];
            uintptr_t game_cameras = *(volatile const uintptr_t *)(
                rc3_base + GAME_CAMERA_TABLE_OFFSET);
            unsigned int game_camera_count = *(volatile const unsigned int *)(
                rc3_base + GAME_CAMERA_COUNT_OFFSET);
            uintptr_t moby_begin = *(volatile const uintptr_t *)(
                rc3_base + MOBY_ARRAY_BEGIN_OFFSET);
            uintptr_t moby_end = *(volatile const uintptr_t *)(
                rc3_base + MOBY_ARRAY_END_OFFSET);
            state39_async_bypass_logged = 1;
            snprintf(line, sizeof(line),
                     "State39 owner: destructive unload veto; completion=%d "
                     "cameras=%08X count=%u mobys=%08X..%08X.\n",
                     state39_completion_seen, (unsigned int)game_cameras,
                     game_camera_count, (unsigned int)moby_begin,
                     (unsigned int)moby_end);
            append_log(line);
        }
        return;
    }
    arena_nano_particles_release();
    if (current_level == 39)
        release_stale_transition_banks("level-39 unload", 1);
    function();
    if (current_level == 39) {
        release_leaked_banks("level-39 unload");
        bank_baseline_valid = 0;
    }
}

static int async_level_transition_hook(void) {
    typedef int (*AsyncLevelTransitionFn)(void);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)async_level_transition_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    AsyncLevelTransitionFn function =
        (AsyncLevelTransitionFn)(next ? next->func : current->old);
    int current_level =
        *(volatile const int *)(rc3_base + CURRENT_LEVEL_OFFSET);
    int requested_level =
        *(volatile const int *)(rc3_data_base +
                                FRONTEND_REQUEST_DATA_OFFSET);

    /* State 39's synchronous loader intentionally leaves pending=-1.  The
     * stripped LobbyGUI owner used to prevent a second general transition
     * poll from treating that sentinel as an unload request.  This veto must
     * be active before the fade callback reports completion: by that point
     * 0x811EA086 may already have freed the resident scene.  Exit and arena
     * launch clear the ownership flags before legitimate teardown. */
    if (state39_handoff_armed && !state39_arena_launch_pending &&
        current_level == 39 && requested_level < 0 &&
        *(volatile uintptr_t *)(rc3_base + GAME_CAMERA_TABLE_OFFSET) &&
        *(volatile unsigned int *)(rc3_base + GAME_CAMERA_COUNT_OFFSET) == 8u &&
        *(volatile uintptr_t *)(rc3_base + MOBY_ARRAY_BEGIN_OFFSET) &&
        *(volatile uintptr_t *)(rc3_base + MOBY_ARRAY_BEGIN_OFFSET) ==
            *(volatile uintptr_t *)(rc3_base + MOBY_ARRAY_END_OFFSET)) {
        if (!state39_async_bypass_logged) {
            char line[256];
            uintptr_t game_cameras = *(volatile const uintptr_t *)(
                rc3_base + GAME_CAMERA_TABLE_OFFSET);
            unsigned int game_camera_count = *(volatile const unsigned int *)(
                rc3_base + GAME_CAMERA_COUNT_OFFSET);
            uintptr_t moby_begin = *(volatile const uintptr_t *)(
                rc3_base + MOBY_ARRAY_BEGIN_OFFSET);
            uintptr_t moby_end = *(volatile const uintptr_t *)(
                rc3_base + MOBY_ARRAY_END_OFFSET);
            state39_async_bypass_logged = 1;
            snprintf(line, sizeof(line),
                     "State39 owner: early pending=-1 unload veto; "
                     "completion=%d cameras=%08X count=%u "
                     "mobys=%08X..%08X.\n",
                     state39_completion_seen, (unsigned int)game_cameras,
                     game_camera_count, (unsigned int)moby_begin,
                     (unsigned int)moby_end);
            append_log(line);
        }
        return 1;
    }
    return function();
}

static int state16_update_hook(int context) {
    typedef int (*State16UpdateFn)(int);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)state16_update_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    State16UpdateFn function =
        (State16UpdateFn)(next ? next->func : current->old);
    int result;

    /* LobbyGUIManagerLite reads the pad independently.  Letting the hidden
     * retail state-16 controller update at the same time forwards the same
     * Cross press to its selected title item (normally Load Game).  Hold that
     * controller in its non-complete state until LobbyGUI explicitly exits. */
    if (lobby_ui_active) {
        native_lobby_tick();
        return 0;
    }

    result = function(context);

    native_lobby_tick();
    return result;
}

static void __attribute__((unused)) native_ui_phase_begin_hook(int phase) {
    typedef void (*UiPhaseBeginFn)(int phase);
    typedef void (*LoadingBackdropFn)(int image_id);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)native_ui_phase_begin_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    UiPhaseBeginFn function =
        (UiPhaseBeginFn)(next ? next->func : current->old);
    int current_level =
        *(volatile const int *)(rc3_base + CURRENT_LEVEL_OFFSET);
    int owns_lobby = lobby_ui_active && state39_handoff_armed &&
        state39_completion_seen && !state39_arena_launch_pending &&
        current_level == 39;

    function(phase);
    if (phase == 1 && owns_lobby && !lobby_panorama_drawn_this_frame) {
        volatile float *scroll_a =
            (volatile float *)(rc3_base + MP_LOADING_SCROLL_A_OFFSET);
        volatile float *scroll_b =
            (volatile float *)(rc3_base + MP_LOADING_SCROLL_B_OFFSET);
        float tile_width =
            *(volatile float *)(rc3_base + MP_LOADING_TILE_WIDTH_OFFSET);

        lobby_panorama_drawn_this_frame = 1;
        /* Keep both retained loading tiles one exact tile-width apart.  The
         * helper subtracts 0.5 before drawing, hence the compensation here. */
        if (lobby_panorama_scroll_ready &&
            tile_width > 1.0f && tile_width < 10000.0f) {
            *scroll_a = lobby_panorama_scroll_phase - tile_width + 0.5f;
            *scroll_b = lobby_panorama_scroll_phase + 0.5f;
        }
        ((LoadingBackdropFn)((rc3_base + MP_LOADING_BACKDROP_OFFSET) | 1u))(
            0x1E);
        tile_width =
            *(volatile float *)(rc3_base + MP_LOADING_TILE_WIDTH_OFFSET);
        if (tile_width > 1.0f && tile_width < 10000.0f) {
            if (!lobby_panorama_scroll_ready) {
                lobby_panorama_scroll_phase = 0.0f;
                lobby_panorama_scroll_ready = 1;
            } else {
                lobby_panorama_scroll_phase += 0.25f;
                if (lobby_panorama_scroll_phase >= tile_width)
                    lobby_panorama_scroll_phase -= tile_width;
            }
        }
        if (!lobby_panorama_draw_logged) {
            lobby_panorama_draw_logged = 1;
            append_log("Lobby panorama: paired Metropolis tiles submitted "
                       "at the beginning of native UI phase 1.\n");
        }
    }
}

static int native_ui_frame_owner_hook(int active) {
    typedef int (*NativeUiFrameOwnerFn)(int active);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)native_ui_frame_owner_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    NativeUiFrameOwnerFn function =
        (NativeUiFrameOwnerFn)(next ? next->func : current->old);
    int result;

    lobby_panorama_drawn_this_frame = 0;
    ++main_thread_heartbeat;

    /* The generic Vita frame path deliberately skips 0x81124126 whenever
     * main_context+0xC8 marks multiplayer active.  PS3 state 39 supplies an
     * alternate owner before binding view 0x16; that owner was stripped from
     * Vita.  Run the retained complete camera/world frame only for a fully
     * loaded, plugin-owned lobby generation, and stop before Exit or an arena
     * handoff so gameplay can resume its native ownership. */
    {
        int current_level =
            *(volatile const int *)(rc3_base + CURRENT_LEVEL_OFFSET);
        int owns_lobby = lobby_ui_active && state39_handoff_armed &&
            state39_completion_seen && !state39_arena_launch_pending &&
            current_level == 39;
        if (owns_lobby) {
            /* v76: v75 called 0x81124126 here and crashed.  Its mode-0 route
             * calls 0x81119880, which dereferences the hero moby global
             * 0x81A0F470 (null in level 39: zero mobys) at 0x811198C2.
             * Every camera mode under 0x81124126 is campaign hero-camera
             * code, so it must not be called for state 39.  Log the camera
             * inputs once instead. */
            if (!lobby_camera_owner_logged) {
                char line[224];
                lobby_camera_owner_logged = 1;
                snprintf(line, sizeof(line),
                         "State39 scene owner: hero-camera frame disabled "
                         "(hero=%08X mode=%02X cam=%08X,%08X,%08X snap=%08X,%08X,%08X).\n",
                         (unsigned int)*(volatile uintptr_t *)(rc3_base + 0x00A0F470u),
                         (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00A0F494u),
                         (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0CF30u),
                         (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0CF34u),
                         (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0CF38u),
                         (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0F190u),
                         (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0F194u),
                         (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0F198u));
                append_log(line);
            }
        } else {
            lobby_camera_owner_logged = 0;
        }
    }
    result = function(active);

    arena_pause_frame();
    arena_weapon_select_frame();
    native_hud_registration_probe();
    arena_health_hud_frame();
    arena_minimap_frame();
    arena_nodes_service();
    arena_siege_hud_service();
    arena_objectives_service();
    fp_look_diagnostic_frame();
    native_lobby_tick();
    lobby_scene_frame_service();
    return result;
}

static void fp_look_diagnostic_frame(void) {
    static int last_level = -2;
    int level = *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET);
    int state = *(volatile int *)(rc3_base + 0x00A0F474u);
    uintptr_t hero = *(volatile uintptr_t *)(rc3_base + 0x00A0F470u);
    volatile uint32_t *block =
        (volatile uint32_t *)(rc3_base + FP_DIAG_BASE_OFFSET);
    volatile uint32_t *view =
        (volatile uint32_t *)(rc3_base + 0x009D49C0u + 0x140u);
    unsigned int index;

    if (level != last_level) {
        last_level = level;
        fp_diag_reports = 0;
        fp_diag_frames = -1;
    }
    if (level == 39 || level < 0 || !hero || fp_diag_reports >= 3 ||
        (state != 1 && state != 29)) {
        fp_diag_frames = -1;
        return;
    }
    if (fp_diag_frames < 0) {
        for (index = 0; index < FP_DIAG_WORDS; ++index)
            fp_diag_snapshot[index] = block[index];
        for (index = 0; index < 16u; ++index)
            fp_diag_view_snapshot[index] = view[index];
        fp_diag_frames = 0;
        return;
    }
    if (++fp_diag_frames < 90)
        return;
    {
        uintptr_t context = *(volatile uintptr_t *)(rc3_data_base +
                                                    MAIN_CONTEXT_PTR_DATA_OFFSET);
        uintptr_t pad = *(volatile uintptr_t *)(rc3_base + 0x00815590u);
        char line[400];
        int length;
        unsigned int changes = 0;

        ++fp_diag_reports;
        snprintf(line, sizeof(line),
                 "FP diag #%d: level=%d mp=%u state=%d view=%u ctl=%u "
                 "F494=%u F495=%u pad0-1C=%08X,%08X,%08X,%08X,%08X,%08X,%08X,%08X.\n",
                 fp_diag_reports, level,
                 context ? (unsigned int)*(volatile uint8_t *)(context + 0xC8u) : 0u,
                 state,
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0E560u),
                 (unsigned int)*(volatile uint8_t *)(rc3_base + 0x0081666Cu),
                 (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00A0F494u),
                 (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00A0F495u),
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0x00u) : 0u,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0x04u) : 0u,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0x08u) : 0u,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0x0Cu) : 0u,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0x10u) : 0u,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0x14u) : 0u,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0x18u) : 0u,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0x1Cu) : 0u);
        append_log(line);
        length = snprintf(line, sizeof(line), "FP diag view:");
        for (index = 0; index < 16u; ++index) {
            uint32_t now = view[index];
            if (now != fp_diag_view_snapshot[index] &&
                length < (int)sizeof(line) - 32)
                length += snprintf(line + length, sizeof(line) - length,
                                   " %03X:%08X>%08X", 0x140u + index * 4u,
                                   (unsigned int)fp_diag_view_snapshot[index],
                                   (unsigned int)now);
        }
        snprintf(line + length, sizeof(line) - length, "\n");
        append_log(line);
        length = snprintf(line, sizeof(line), "FP diag fixed:");
        for (index = 0; index < FP_DIAG_WORDS && changes < 120u; ++index) {
            uint32_t now = block[index];
            if (now == fp_diag_snapshot[index])
                continue;
            ++changes;
            length += snprintf(line + length, sizeof(line) - length,
                               " %04X:%08X>%08X", index * 4u,
                               (unsigned int)fp_diag_snapshot[index],
                               (unsigned int)now);
            if (length > (int)sizeof(line) - 40) {
                snprintf(line + length, sizeof(line) - length, "\n");
                append_log(line);
                length = snprintf(line, sizeof(line), "FP diag fixed:");
            }
        }
        snprintf(line + length, sizeof(line) - length, " (%u)\n", changes);
        append_log(line);
    }
    fp_diag_frames = -1;
}

static void general_game_init_hook(void) {
    typedef void (*GeneralGameInitFn)(void);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)general_game_init_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    GeneralGameInitFn function =
        (GeneralGameInitFn)(next ? next->func : current->old);
    uintptr_t context;
    uintptr_t hero;
    volatile int *presentation =
        (volatile int *)(rc3_base + 0x00B539F4u);
    volatile int *presentation_pending =
        (volatile int *)(rc3_base + PRESENTATION_PENDING_OFFSET);
    char line[144];

    append_log("Arena diagnostic: retained general game initializer entered.\n");
    function();
    append_log("Arena diagnostic: retained general game initializer returned.\n");
    context = *(volatile uintptr_t *)(rc3_data_base +
                                      MAIN_CONTEXT_PTR_DATA_OFFSET);
    hero = *(volatile uintptr_t *)(rc3_base + 0x009D4DC0u);
    if (*(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) ==
            arena_target_level &&
        context && *(volatile uint8_t *)(context + 0xC8u) &&
        *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET) == 1 &&
        hero) {
        int previous = *presentation;
        int previous_pending = *presentation_pending;
        *presentation_pending = 0;
        __sync_synchronize();
        snprintf(line, sizeof(line),
                 "Arena owner: queued presentation handoff current=%d "
                 "pending=%d->0 after retained game initialization.\n",
                 previous, previous_pending);
        append_log(line);
    }
}

static int arena_weapon_moby_class(uintptr_t moby) {
    uintptr_t moby_start =
        *(volatile uintptr_t *)(rc3_base + 0x00B8F2A0u);

    /* Multiplayer Mobys spawned after the temporary hero-table extension
     * live just beyond the restored retail scan end.  They are still normal
     * 0x100-byte Mobys, so accept a tightly bounded dynamic tail here. */
    if (!moby || moby < moby_start || moby - moby_start >= 0x00100000u ||
        ((moby - moby_start) & 0xFFu) != 0)
        return -1;
    return *(volatile int16_t *)(moby + 0xAAu);
}

static void log_arena_weapon_state(const char *phase, uintptr_t hero) {
    uintptr_t hero_state = rc3_base + 0x00A0CEB0u;
    uintptr_t context =
        *(volatile uintptr_t *)(rc3_data_base +
                                MAIN_CONTEXT_PTR_DATA_OFFSET);
    unsigned int wrench_index =
        *(volatile uint8_t *)(rc3_base + 0x00B8AF90u + 0x0047u);
    int wrench_bound_class =
        *(volatile int16_t *)(rc3_base + 0x00B8ADB0u +
                              wrench_index * 2u);
    uintptr_t wrench_model =
        *(volatile uintptr_t *)(rc3_base + 0x00B8A540u +
                                wrench_index * 4u);
    uintptr_t wrench_aux =
        *(volatile uintptr_t *)(rc3_base + 0x00B8A900u +
                                wrench_index * 4u);
    uintptr_t wrench_callback =
        *(volatile uintptr_t *)(rc3_base + 0x00B8CF94u +
                                wrench_index * 4u);
    uintptr_t weapon_moby =
        *(volatile uintptr_t *)(hero_state + 0x1A20u);
    uintptr_t gadget_moby =
        *(volatile uintptr_t *)(hero_state + 0x1A24u);
    uintptr_t effect_moby =
        *(volatile uintptr_t *)(hero_state + 0x1A50u);
    uintptr_t effect_moby_2 =
        *(volatile uintptr_t *)(hero_state + 0x1A58u);
    uintptr_t native_weapon_moby =
        *(volatile uintptr_t *)(hero_state + 0x1200u);
    char line[384];

    snprintf(line, sizeof(line),
             "Arena weapon %s: level=%d mp=%d buttons=%08X hero=%08X "
             "state=%d mode=%u "
             "held18D0=%08X words19E0=%08X,%08X,%08X,%08X "
             "words1A00=%08X,%08X,%08X,%08X,%08X,%08X,%08X,%08X.\n",
             phase,
             *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET),
             context ? *(volatile uint8_t *)(context + 0xC8u) : -1,
             arena_weapon_diag_previous_buttons,
             (unsigned int)hero,
             *(volatile int *)(rc3_base + 0x00A0F474u),
             (unsigned int)*(volatile uint8_t *)
                 (rc3_base + 0x00A0F494u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x18D0u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x19E0u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x19E4u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x19E8u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x19ECu),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x1A00u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x1A04u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x1A08u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x1A0Cu),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x1A10u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x1A14u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x1A18u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x1A1Cu));
    append_log(line);

    if (native_weapon_moby &&
        native_weapon_moby >=
            *(volatile uintptr_t *)(rc3_base + 0x00B8F2A0u) &&
        native_weapon_moby -
            *(volatile uintptr_t *)(rc3_base + 0x00B8F2A0u) < 0x00100000u) {
        uintptr_t active =
            *(volatile uintptr_t *)(rc3_base + 0x00B8F2ACu);
        volatile uintptr_t *special =
            (volatile uintptr_t *)(rc3_base + 0x00BABEACu);
        int active_index = -1;
        int special_index = -1;
        int i;

        for (i = 0; active && i < 512; ++i) {
            if (active == native_weapon_moby) {
                active_index = i;
                break;
            }
            active = *(volatile uintptr_t *)(active + 0x28u);
        }
        for (i = 0; i < 64 && special[i]; ++i) {
            if (special[i] == native_weapon_moby) {
                special_index = i;
                break;
            }
        }
        snprintf(line, sizeof(line),
                 "Arena wrench native object: ptr=%08X class=%04X "
                 "class_data=%08X model=%08X parent=%08X pvar=%08X "
                 "next=%08X update=%08X state=%02X accepted=%02X "
                 "flags=%04X mask=%04X pos=%08X,%08X,%08X "
                 "active_index=%d special_index=%d.\n",
                 (unsigned int)native_weapon_moby,
                 (unsigned int)*(volatile uint16_t *)
                     (native_weapon_moby + 0xAAu),
                 (unsigned int)*(volatile uintptr_t *)
                     (native_weapon_moby + 0x24u),
                 (unsigned int)*(volatile uintptr_t *)
                     (native_weapon_moby + 0x98u),
                 (unsigned int)*(volatile uintptr_t *)
                     (native_weapon_moby + 0xB8u),
                 (unsigned int)*(volatile uintptr_t *)
                     (native_weapon_moby + 0x68u),
                 (unsigned int)*(volatile uintptr_t *)
                     (native_weapon_moby + 0x28u),
                 (unsigned int)*(volatile uintptr_t *)
                     (native_weapon_moby + 0x64u),
                 (unsigned int)*(volatile uint8_t *)
                     (native_weapon_moby + 0x20u),
                 (unsigned int)*(volatile uint8_t *)
                     (native_weapon_moby + 0x31u),
                 (unsigned int)*(volatile uint16_t *)
                     (native_weapon_moby + 0x34u),
                 (unsigned int)*(volatile uint16_t *)
                     (native_weapon_moby + 0x36u),
                 (unsigned int)*(volatile uint32_t *)
                     (native_weapon_moby + 0x10u),
                 (unsigned int)*(volatile uint32_t *)
                     (native_weapon_moby + 0x14u),
                 (unsigned int)*(volatile uint32_t *)
                     (native_weapon_moby + 0x18u),
                 active_index, special_index);
        append_log(line);
    }

    snprintf(line, sizeof(line),
             "Arena weapon %s mobys: main=%08X/%04X gadget=%08X/%04X "
             "effect=%08X/%04X effect2=%08X/%04X "
             "native=%08X/%04X nativeId=%d nativeMode=%d "
             "fields1A84=%08X 1A88=%08X 1AF0=%08X heroSlot=%08X.\n",
             phase,
             (unsigned int)weapon_moby,
             (unsigned int)(arena_weapon_moby_class(weapon_moby) & 0xFFFF),
             (unsigned int)gadget_moby,
             (unsigned int)(arena_weapon_moby_class(gadget_moby) & 0xFFFF),
             (unsigned int)effect_moby,
             (unsigned int)(arena_weapon_moby_class(effect_moby) & 0xFFFF),
             (unsigned int)effect_moby_2,
             (unsigned int)(arena_weapon_moby_class(effect_moby_2) & 0xFFFF),
             (unsigned int)native_weapon_moby,
             (unsigned int)(arena_weapon_moby_class(native_weapon_moby) &
                            0xFFFF),
             *(volatile int *)(rc3_base + 0x00A0E0D8u),
             *(volatile int *)(rc3_base + 0x00A0E0D4u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x1A84u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x1A88u),
             (unsigned int)*(volatile uint32_t *)
                 (hero_state + 0x1AF0u),
             (unsigned int)*(volatile uintptr_t *)
                 (hero_state + 0x25C0u));
    append_log(line);

    snprintf(line, sizeof(line),
             "Arena wrench class: id=0047 index=%02X bound=%04X "
             "model=%08X aux=%08X callback=%08X.\n",
             wrench_index, (unsigned int)(wrench_bound_class & 0xFFFF),
             (unsigned int)wrench_model, (unsigned int)wrench_aux,
             (unsigned int)wrench_callback);
    append_log(line);
}

typedef int (*DamageQueryFn)(uintptr_t, uintptr_t, uintptr_t, uintptr_t,
                             uintptr_t);

/* Arena-only diagnostic on the shared moby damage query.  It is installed
 * once the match is running and released by the common-loader hook. */
static int damage_query_hook(uintptr_t moby, uintptr_t a1, uintptr_t a2,
                             uintptr_t a3, uintptr_t a4) {
    struct _tai_hook_user *current = (struct _tai_hook_user *)damage_query_ref;
    struct _tai_hook_user *next = (struct _tai_hook_user *)current->next;
    DamageQueryFn function = (DamageQueryFn)(next ? next->func : current->old);
    int result = function(moby, a1, a2, a3, a4);
    int16_t oclass;
    int i;

    if (!moby)
        return result;
    oclass = *(volatile int16_t *)(moby + 0xAAu);
    for (i = 0; i < damage_diag_count; ++i)
        if (damage_diag[i].oclass == oclass)
            break;
    if (i == damage_diag_count) {
        if (damage_diag_count >= DAMAGE_DIAG_CLASSES)
            return result;
        damage_diag[i].oclass = oclass;
        damage_diag[i].calls = 0;
        damage_diag[i].hits = 0;
        ++damage_diag_count;
    }
    ++damage_diag[i].calls;
    if (result) {
        if (damage_diag[i].hits < 3) {
            char line[200];
            snprintf(line, sizeof(line),
                     "Damage diag: HIT class=%04X moby=%08X result=%d "
                     "flags34=%04X hero_state=%d gadget=%d.\n",
                     (unsigned int)(uint16_t)oclass, (unsigned int)moby, result,
                     (unsigned int)*(volatile uint16_t *)(moby + 0x34u),
                     *(volatile int *)(rc3_base + 0x00A0F474u),
                     *(volatile int *)(rc3_base + 0x00A0F4C4u));
            append_log(line);
        }
        ++damage_diag[i].hits;
    }
    return result;
}

static void damage_diag_summary(const char *tag) {
    char line[256];
    int i;
    int pos = snprintf(line, sizeof(line), "Damage diag %s (%d classes):",
                       tag, damage_diag_count);
    for (i = 0; i < damage_diag_count; ++i) {
        if (pos > (int)sizeof(line) - 28) {
            append_log(line);
            append_log("\n");
            pos = snprintf(line, sizeof(line), "Damage diag %s cont:", tag);
        }
        pos += snprintf(line + pos, sizeof(line) - pos, " %04X=%u/%u",
                        (unsigned int)(uint16_t)damage_diag[i].oclass,
                        (unsigned int)damage_diag[i].calls,
                        (unsigned int)damage_diag[i].hits);
    }
    append_log(line);
    append_log(".\n");
}

static int arena_wrench_joint_available(uintptr_t descriptor,unsigned int joint) {
    uintptr_t table,record;
    unsigned int bones,count;
    if(!arena_plausible_pointer(descriptor) || descriptor>0x9FFFFFB8u ||
       (descriptor&3u)) return 0;
    bones=*(volatile uint8_t *)(descriptor+0x08u);
    if(joint>=bones) return 0;
    table=*(volatile uintptr_t *)(descriptor+0x1Cu);
    if(!arena_plausible_pointer(table) || (table&3u) ||
       table>0xA0000000u-(joint+2u)*4u) return 0;
    /* Native810B6B78 loads table[joint+1], then reads its dependency count
     * and bone-index bytes before generating the attachment matrix. */
    record=*(volatile uintptr_t *)(table+(joint+1u)*4u);
    if(!arena_plausible_pointer(record) || (record&3u) ||
       record>0xA0000000u-4u-bones) return 0;
    count=*(volatile uint16_t *)record;
    return count>0u && count<=bones;
}

/* The visible18AB child is attached to MP hand29, but the retained0047
 * controller was left at world origin. Native815592D0 derives the melee tip
 * from controller bone1, producing a world-origin-directed sweep. Attach the
 * controller immediately before its own update; keep its render flags/model
 * unchanged and leave thrown/independent states to native code. */
static void arena_wrench_pose_hook(uintptr_t controller) {
    typedef void (*UpdateFn)(uintptr_t);
    typedef void (*AttachFn)(uintptr_t,uintptr_t,int,int);
    struct _tai_hook_user *current=(struct _tai_hook_user *)arena_wrench_pose_ref;
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    UpdateFn function=(UpdateFn)(next?next->func:current->old);
    uintptr_t hero=0,hero_class,controller_class;
    if(arena_match_phase==ARENA_PHASE_RUNNING &&
       arena_owner_chain_valid(0,&hero) && arena_plausible_pointer(controller) &&
       controller==*(volatile uintptr_t *)(rc3_base+0x00A0E0B0u) &&
       *(volatile uint16_t *)(controller+0xAAu)==0x0047u &&
       *(volatile uint8_t *)(controller+0x20u)==0u &&
       *(volatile uintptr_t *)(controller+0xB8u)==hero &&
       !*(volatile uintptr_t *)(controller+0x98u)) {
        hero_class=*(volatile uintptr_t *)(hero+0x24u);
        controller_class=*(volatile uintptr_t *)(controller+0x24u);
        if(arena_wrench_joint_available(hero_class,29u) &&
           arena_wrench_joint_available(controller_class,1u)) {
            uint16_t flags=*(volatile uint16_t *)(controller+0x34u);
            uint32_t before_x=*(volatile uint32_t *)(controller+0x10u);
            uint32_t before_y=*(volatile uint32_t *)(controller+0x14u);
            uint32_t before_z=*(volatile uint32_t *)(controller+0x18u);
            /* This same native attachment accepts class0047 in its dual-
             * wrench path81558378. No cosmetic offset or rotation is applied
             * to the functional controller's native bone1. */
            ((AttachFn)((rc3_base+0x0019ADBAu)|1u))(hero,controller,29,0);
            *(volatile uint16_t *)(controller+0x34u)=flags;
            if(arena_wrench_pose_logs<3u) {
                char line[288];
                ++arena_wrench_pose_logs;
                snprintf(line,sizeof(line),
                    "Arena wrench pose: controller=%08X hero=%08X joint=29 before=%08X,%08X,%08X after=%08X,%08X,%08X flags=%04X model=%08X.\n",
                    (unsigned int)controller,(unsigned int)hero,
                    (unsigned int)before_x,(unsigned int)before_y,(unsigned int)before_z,
                    (unsigned int)*(volatile uint32_t *)(controller+0x10u),
                    (unsigned int)*(volatile uint32_t *)(controller+0x14u),
                    (unsigned int)*(volatile uint32_t *)(controller+0x18u),
                    flags,(unsigned int)*(volatile uintptr_t *)(controller+0x98u));
                append_log(line);
            }
        }
    }
    function(controller);
}

static void arena_damage_service(void) {
    if(arena_wrench_pose_uid==-1) {
        arena_wrench_pose_uid=taiHookFunctionOffset(&arena_wrench_pose_ref,
            rc3_modid,0,0x00558268u,1,arena_wrench_pose_hook);
        append_log(arena_wrench_pose_uid<0?
            "Arena wrench pose: native update hook failed.\n":
            "Arena wrench pose: guarded native update hook installed.\n");
        if(arena_wrench_pose_uid<0) arena_wrench_pose_uid=-2;
    }
    if (!arena_wrench_hit_applied) {
        volatile uint32_t *cb =
            (volatile uint32_t *)(rc3_base + GAME_MODE_WRENCH_HIT_PTR_OFFSET);
        char line[128];
        arena_saved_wrench_hit = *cb;
        *cb = (uint32_t)(rc3_base + 0x00002F7Bu);
        __sync_synchronize();
        arena_wrench_hit_applied = 1;
        snprintf(line, sizeof(line),
                 "Arena wrench hits: callback %08X -> SP %08X.\n",
                 (unsigned int)arena_saved_wrench_hit, (unsigned int)*cb);
        append_log(line);
    }
    if (damage_query_hook_uid < 0) {
        damage_diag_count = 0;
        damage_diag_frames = 0;
        damage_query_hook_uid = taiHookFunctionOffset(
            &damage_query_ref, rc3_modid, 0, DAMAGE_QUERY_OFFSET, 1,
            damage_query_hook);
        append_log(damage_query_hook_uid < 0 ?
                   "Damage diag: hook installation failed.\n" :
                   "Damage diag: arena damage-query hook installed.\n");
        if (damage_query_hook_uid < 0)
            damage_query_hook_uid = -2; /* do not retry every frame */
    }
    install_arena_hud_patch();
    arena_hud_registration_service();
    arena_crate_service();
    if (damage_query_hook_uid >= 0) {
        ++damage_diag_frames;
        if (damage_diag_frames == 300)
            arena_moby_census();
        if (damage_diag_frames == 600 || damage_diag_frames == 900)
            log_arena_hud_gates();
        if (damage_diag_frames == 900 || damage_diag_frames == 3600 ||
            damage_diag_frames == 10800)
            damage_diag_summary(damage_diag_frames == 900 ? "15s" :
                                damage_diag_frames == 3600 ? "60s" : "180s");
    }
}

/* v114: one-shot census of live mobys (static table plus dynamic spawns;
 * a slot is live when +0x20 < 0xFE) grouped by oClass, with the update
 * pointer (+0x64) and OR of flags (+0x34), to see which arena classes run
 * and could reach the damage query 0x811A871C. */
static void arena_moby_census(void) {
    uintptr_t first = *(volatile uintptr_t *)(rc3_base + 0x00B8F2A0u);
    uintptr_t dyn = *(volatile uintptr_t *)(rc3_base + 0x00B8F2A4u);
    uintptr_t cap = *(volatile uintptr_t *)(rc3_base + 0x00B8F2A8u);
    static struct { int16_t oclass; uint16_t count; uint16_t flags; uint32_t update; } cls[96];
    int ncls = 0;
    int total = 0;
    uintptr_t m;
    int i;
    char line[256];
    int pos;

    if (!first || cap <= first || cap - first > 0x00400000u)
        return;
    for (m = first; m < cap; m += 0x100u) {
        int16_t oclass;
        if (*(volatile uint8_t *)(m + 0x20u) >= 0xFEu)
            continue;
        ++total;
        oclass = *(volatile int16_t *)(m + 0xAAu);
        for (i = 0; i < ncls; ++i)
            if (cls[i].oclass == oclass)
                break;
        if (i == ncls) {
            if (ncls >= 96)
                continue;
            cls[i].oclass = oclass;
            cls[i].count = 0;
            cls[i].flags = 0;
            cls[i].update = *(volatile uint32_t *)(m + 0x64u);
            ++ncls;
        }
        ++cls[i].count;
        cls[i].flags |= *(volatile uint16_t *)(m + 0x34u);
    }
    snprintf(line, sizeof(line),
             "Moby census: table %08X..%08X dyn..%08X live=%d classes=%d.\n",
             (unsigned int)first, (unsigned int)dyn, (unsigned int)cap,
             total, ncls);
    append_log(line);
    pos = 0;
    line[0] = 0;
    for (i = 0; i < ncls; ++i) {
        pos += snprintf(line + pos, sizeof(line) - pos,
                        " %04X x%u upd=%08X f=%04X;",
                        (unsigned int)(uint16_t)cls[i].oclass,
                        (unsigned int)cls[i].count,
                        (unsigned int)cls[i].update,
                        (unsigned int)cls[i].flags);
        if (pos > (int)sizeof(line) - 40 || i == ncls - 1) {
            append_log("Moby census:");
            append_log(line);
            append_log("\n");
            pos = 0;
            line[0] = 0;
        }
    }
}

static int is_arena_crate_class(int oclass) {
    return (oclass >= 0x1ABA && oclass <= 0x1AC1) || oclass == 0x1AF2 ||
           oclass == 0x1B09;
}

/* The loader rewires the health record to pvar+30. Do not repair a missing
 * relocation or write into an unrelated object while restoring crate init. */
static uintptr_t arena_crate_health_pvar(uintptr_t m) {
    uintptr_t first = *(volatile uintptr_t *)(rc3_base + 0x00B8F2A0u);
    uintptr_t last = *(volatile uintptr_t *)(rc3_base + 0x00B8F2A4u);
    uintptr_t pvar;
    if (first < 0x80000000u || last > 0xA0000000u || last <= first ||
        last - first > 0x00400000u || ((last - first) & 0xFFu) ||
        m < first || m >= last || ((m - first) & 0xFFu) ||
        !is_arena_crate_class(*(volatile uint16_t *)(m + 0xAAu)) ||
        *(volatile uint8_t *)(m + 0x20u) >= 0x80u ||
        !(*(volatile uint16_t *)(m + 0x34u) & 0x20u))
        return 0;
    pvar = *(volatile uintptr_t *)(m + 0x68u);
    if (pvar < 0x80000000u || pvar > 0xA0000000u - 0x88u ||
        (pvar & 3u) || *(volatile uintptr_t *)pvar != pvar + 0x30u)
        return 0;
    return pvar;
}

static void arena_crate_restore_health(uintptr_t m, uintptr_t pvar) {
    /* PS3 73BD1C (init), 73A110 (respawn), 73BA6C (health flags).
     * These writes occur only at lifecycle transitions, never every frame. */
    *(volatile uint32_t *)(pvar + 0x30u) = 0x3F800000u;
    *(volatile uint16_t *)(pvar + 0x4Eu) |= 1u;
    *(volatile uint16_t *)(m + 0x34u) |= 0x1000u;
}

/* PS3 node capture dispatch04027571 -> retained814EC7E2. Only a crate
 * already owned by this adapter may synchronize its private lifecycle. */
static int arena_crate_node_capture(uintptr_t m, uintptr_t node, int team) {
    uintptr_t pvar, descriptor, model, first, last;
    int i, cls, state;
    if (!rc3_base || arena_match_phase != ARENA_PHASE_RUNNING ||
        arena_target_level != 44 || (team != 0 && team != 1) ||
        arena_crate_count < 0 || arena_crate_count > ARENA_CRATE_MAX)
        return 0;
    pvar = arena_crate_health_pvar(m);
    if (!pvar) return 0;
    first = *(volatile uintptr_t *)(rc3_base + MOBY_ARRAY_BEGIN_OFFSET);
    last = *(volatile uintptr_t *)(rc3_base + MOBY_ARRAY_END_OFFSET);
    if (node < first || node >= last || ((node-first)&255u) ||
        *(volatile uint16_t *)(node+0xAAu) != 0x1A47u ||
        *(volatile uint8_t *)(node+0x20u) != 1u) return 0;
    cls = *(volatile uint16_t *)(m+0xAAu);
    if (cls != 0x1ABB && cls != 0x1ABC && cls != 0x1ABE && cls != 0x1AC0)
        return 0;
    for (i=0; i<arena_crate_count; ++i) if (arena_crates[i].moby==m) break;
    if (i==arena_crate_count) return 0;
    state=arena_crates[i].state;
    if ((state!=1 && state!=2 && state!=4 && state!=6) ||
        *(volatile uint8_t *)(m+0x20u)!=(unsigned int)(state==2?6:state)) return 0;
    descriptor=*(volatile uintptr_t *)(m+0x24u);
    if (!arena_siege_pointer(descriptor,0x48u)) return 0;
    model=*(volatile uintptr_t *)(descriptor+0x10u);
    if (!arena_siege_pointer(model,4u) ||
        *(volatile uint16_t *)(rc3_base+0x004EC7E2u)!=0xE92Du ||
        *(volatile uint16_t *)(rc3_base+0x004EC7E4u)!=0x41F0u) return 0;
    if(!arena_pickup_crate_reset(i,m,pvar))return 0;
    ((void(*)(uintptr_t,int,uintptr_t))((rc3_base+0x004EC7E2u)|1u))(m,team,node);
    if (*(volatile uint8_t *)(m+0x20u)!=1u ||
        *(volatile uintptr_t *)(m+0x68u)!=pvar ||
        *(volatile uintptr_t *)(m+0x98u)!=model ||
        *(volatile uint32_t *)(pvar+0x30u)!=0x3F800000u) return 0;
    arena_crate_restore_health(m,pvar);
    arena_crates[i].state=1;
    arena_crates[i].timer=0;
    arena_crates[i].saved_flags=*(volatile uint16_t *)(m+0x34u);
    arena_crates[i].saved_98=(uint32_t)model;
    /* Availability84 belongs to the authored initializer, not this callback. */
    return 1;
}

static void arena_crate_discover(void) {
    uintptr_t first = *(volatile uintptr_t *)(rc3_base + 0x00B8F2A0u);
    uintptr_t last = *(volatile uintptr_t *)(rc3_base + 0x00B8F2A4u);
    uintptr_t m;
    char line[200];

    arena_crate_count = 0;
    if (first < 0x80000000u || last > 0xA0000000u || last <= first ||
        last - first > 0x00400000u || ((last - first) & 0xFFu))
        return;
    for (m = first; m < last && arena_crate_count < ARENA_CRATE_MAX;
         m += 0x100u) {
        int oclass = *(volatile int16_t *)(m + 0xAAu);
        uintptr_t pvar;
        uint32_t seconds = 0;
        int i;
        if (*(volatile uint8_t *)(m + 0x20u) >= 0xFEu ||
            !is_arena_crate_class(oclass))
            continue;
        pvar = arena_crate_health_pvar(m);
        if (!pvar) {
            snprintf(line, sizeof(line),
                     "Arena crates: class=%04X moby=%08X invalid health relocation; skipped.\n",
                     (unsigned int)oclass, (unsigned int)m);
            append_log(line);
            continue;
        }
        {
            uint32_t v = *(volatile uint32_t *)(pvar + 0x70u);
            if (v >= 1u && v <= 600u)
                seconds = v;
        }
        i = arena_crate_count++;
        arena_crates[i].moby = m;
        arena_crates[i].state = 1;
        arena_crates[i].saved_flags = *(volatile uint16_t *)(m + 0x34u);
        arena_crates[i].saved_98 = *(volatile uint32_t *)(m + 0x98u);
        arena_crates[i].respawn_frames = seconds * 60u;
        arena_crates[i].timer = 0;
        /* PS3 0x73BD34/+0x84: conditionally disabled crates stay hidden;
         * state6 must not start the ordinary broken-crate respawn timer.
         * An eventual objective-owned enable needs its own proved path. */
        if (pvar && !*(volatile uint32_t *)(pvar + 0x84u)) {
            typedef void (*SetStateFn)(uintptr_t, int, int);
            *(volatile uint16_t *)(m + 0x34u) =
                (uint16_t)((arena_crates[i].saved_flags | 0x41u) & ~0x1000u);
            *(volatile uint32_t *)(m + 0x98u) = 0;
            *(volatile uint8_t *)(m + 0xA8u) = 0xFF;
            ((SetStateFn)((rc3_base + MOBY_SET_STATE_OFFSET) | 1u))(m, 6, -1);
            arena_crates[i].state = 6;
            snprintf(line, sizeof(line),
                     "Arena crates: #%d class=%04X authored unavailable; hidden until explicit enable.\n",
                     i, (unsigned int)oclass);
            append_log(line);
        } else {
            typedef void (*SetStateFn)(uintptr_t, int, int);
            arena_crate_restore_health(m, pvar);
            arena_crates[i].saved_flags |= 0x1000u;
            *(volatile uint8_t *)(m + 0xA8u) = 0xFFu;
            ((SetStateFn)((rc3_base + MOBY_SET_STATE_OFFSET) | 1u))(m, 1, -1);
        }
        if (i < 6) {
            snprintf(line, sizeof(line),
                     "Arena crates: #%d moby=%08X class=%04X flags=%04X "
                     "98=%08X a8=%02X pvar=%08X respawn=%us avail84=%u.\n",
                     i, (unsigned int)m, (unsigned int)oclass,
                     (unsigned int)arena_crates[i].saved_flags,
                     (unsigned int)arena_crates[i].saved_98,
                     (unsigned int)*(volatile uint8_t *)(m + 0xA8u),
                     (unsigned int)pvar, (unsigned int)seconds,
                     pvar ? (unsigned int)*(volatile uint32_t *)(pvar + 0x84u) : 0u);
            append_log(line);
        }
    }
    if (arena_crate_count > 0) {
        uintptr_t cls = *(volatile uintptr_t *)(arena_crates[0].moby + 0x24u);
        snprintf(line, sizeof(line),
                 "Arena crates: class data=%08X sounds=%u table=%08X.\n",
                 (unsigned int)cls,
                 cls ? (unsigned int)*(volatile uint8_t *)(cls + 0x0Du) : 0u,
                 cls ? (unsigned int)*(volatile uint32_t *)(cls + 0x28u) : 0u);
        append_log(line);
    }
    snprintf(line, sizeof(line), "Arena crates: adapter owns %d crates.\n",
             arena_crate_count);
    append_log(line);
}

/* The root owns resource loaders, while each context owns a separate dynamic
 * screen queue. Only accept the initialized retail context-0 pointer chain.
 * This helper reads memory; it never lazily initializes UI objects. */
static uintptr_t hud_context_zero(void) {
    uintptr_t manager = *(volatile uintptr_t *)(rc3_base + 0x009A2084u);
    uintptr_t context;
    uintptr_t storage;
    if (manager != rc3_base + 0x009A20C8u)
        return 0;
    context = *(volatile uintptr_t *)manager;
    if (context != rc3_base + 0x00FC4764u)
        return 0;
    storage = *(volatile uintptr_t *)context;
    if (storage != rc3_base + 0x0098D6A8u ||
        *(volatile int *)(storage + 0x1C0u) != 0)
        return 0;
    return context;
}

static void arena_hud_registration_service(void) {
    typedef int (*QueueScreenFn)(uintptr_t context, uintptr_t screen);
    uintptr_t main_context;
    uintptr_t context;
    uintptr_t storage;
    uintptr_t screen = rc3_base + 0x00FC3C18u;
    int free_slot = -1;
    int slot;
    char line[160];

    if (arena_hud_queue_attempted || arena_match_phase != ARENA_PHASE_RUNNING ||
        arena_target_level < 40 ||
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) != arena_target_level ||
        *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET) != 1 ||
        !*(volatile uintptr_t *)(rc3_base + 0x00A0F470u))
        return;
    main_context = *(volatile uintptr_t *)(rc3_data_base +
                                           MAIN_CONTEXT_PTR_DATA_OFFSET);
    if (!main_context || !*(volatile uint8_t *)(main_context + 0xC8u))
        return;
    context = hud_context_zero();
    if (!context || *(volatile uintptr_t *)(screen + 4u) !=
                    ((rc3_base + 0x002117F2u) | 1u))
        return;
    storage = *(volatile uintptr_t *)context;
    for (slot = 0; slot < 16; ++slot) {
        uintptr_t resident = *(volatile uintptr_t *)(storage + 0xDCu + slot * 4u);
        uintptr_t pending = *(volatile uintptr_t *)(storage + 0x11Cu + slot * 4u);
        if (resident == screen || pending == screen) {
            arena_hud_queue_attempted = 1;
            snprintf(line, sizeof(line),
                     "Arena HUD registration: already %s in context0 slot=%d state=%d.\n",
                     resident == screen ? "resident" : "pending", slot,
                     *(volatile int *)screen);
            append_log(line);
            return;
        }
        if (free_slot < 0 && !resident && !pending)
            free_slot = slot;
    }
    /* Native queue requires state zero. A pending removal flag would cause
     * its first free slot to discard the new screen, so defer that case. */
    if (*(volatile int *)screen != 0 ||
        (free_slot >= 0 && *(volatile uint8_t *)(storage + 0x1ACu + free_slot)))
        return;
    arena_hud_queue_attempted = 1;
    if (free_slot < 0) {
        append_log("Arena HUD registration: no free context0 screen slot.\n");
        return;
    }
    /* Explicit context preserves the currently selected view without even
     * temporarily changing it. Creation runs on the next native UI tick,
     * after that tick selects context0 itself. */
    slot = ((QueueScreenFn)((rc3_base + 0x00085928u) | 1u))(context, screen);
    snprintf(line, sizeof(line),
             "Arena HUD registration: queued context0=%08X slot=%d screen=%08X state=%d.\n",
             (unsigned int)context, slot, (unsigned int)screen,
             *(volatile int *)screen);
    append_log(line);
}

/* Bounded, read-only campaign/MP comparison through the existing UI hook.
 * The fixed screen address avoids the lazy constructor in 0x81211412. */
static void native_hud_registration_probe(void) {
    typedef uintptr_t (*LookupFn)(uintptr_t context, uint32_t handle);
    static const uint32_t handles[] = {
        0x20000u, 0x20001u, 0x20002u, 0x20003u, 0x20004u, 0x20005u,
        0x20006u, 0x20007u, 0x20008u, 0x20009u, 0x2000Bu
    };
    uintptr_t context;
    uintptr_t storage;
    uintptr_t manager;
    uintptr_t main_context;
    uintptr_t screen = rc3_base + 0x00FC3C18u;
    int level = *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET);
    int slot;
    unsigned int i;
    char line[320];
    if (level != hud_probe_level) {
        hud_probe_level = level;
        hud_probe_frames = 0;
    }
    if (level < 0 || level == 39 || hud_probe_frames >= 900u ||
        !*(volatile uintptr_t *)(rc3_base + 0x00A0F470u))
        return;
    context = hud_context_zero();
    if (!context)
        return;
    ++hud_probe_frames;
    if (hud_probe_frames != 120u && hud_probe_frames != 600u &&
        hud_probe_frames != 900u)
        return;
    storage = *(volatile uintptr_t *)context;
    manager = *(volatile uintptr_t *)(rc3_base + 0x009A2084u);
    main_context = *(volatile uintptr_t *)(rc3_data_base +
                                           MAIN_CONTEXT_PTR_DATA_OFFSET);
    snprintf(line, sizeof(line),
             "HUD registration probe: level=%d mp=%u players=%d frame=%u selected=%d "
             "context0=%08X storage=%08X screen=%08X state=%d enable=%u group6=%08X.\n",
             level, main_context ? (unsigned int)*(volatile uint8_t *)(main_context + 0xC8u) : 0u,
             *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET), hud_probe_frames,
             *(volatile int *)(manager + 0x14u), (unsigned int)context,
             (unsigned int)storage, (unsigned int)screen, *(volatile int *)screen,
             (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00846070u),
             (unsigned int)*(volatile uintptr_t *)(storage + 0x68u));
    append_log(line);
    for (slot = 0; slot < 16; ++slot) {
        uintptr_t resident = *(volatile uintptr_t *)(storage + 0xDCu + slot * 4u);
        uintptr_t pending = *(volatile uintptr_t *)(storage + 0x11Cu + slot * 4u);
        if (!resident && !pending)
            continue;
        snprintf(line, sizeof(line),
                 "HUD registration slot: %d resident=%08X pending=%08X saved=%08X flags=%u/%u.\n",
                 slot, (unsigned int)resident, (unsigned int)pending,
                 (unsigned int)*(volatile uintptr_t *)(storage + 0x15Cu + slot * 4u),
                 (unsigned int)*(volatile uint8_t *)(storage + 0x19Cu + slot),
                 (unsigned int)*(volatile uint8_t *)(storage + 0x1ACu + slot));
        append_log(line);
    }
    for (i = 0; i < sizeof(handles) / sizeof(handles[0]); ++i) {
        uintptr_t widget = ((LookupFn)((rc3_base + 0x00085A3Eu) | 1u))(context, handles[i]);
        snprintf(line, sizeof(line), "HUD registration widget: %08X=%08X.\n",
                 (unsigned int)handles[i], (unsigned int)widget);
        append_log(line);
    }
}

static void install_arena_hud_patch(void) {
    static const uint8_t old_branch[4] = {0x40, 0xF0, 0xA1, 0x80};
    static const uint8_t nop_w[4] = {0xAF, 0xF3, 0x00, 0x80};
    char line[128];

    if (arena_hud_patch != -1 || rc3_modid < 0)
        return;
    if (memcmp((const void *)(rc3_base + ARENA_HUD_SKIP_BRANCH_OFFSET),
               old_branch, 4) != 0) {
        append_log("Arena HUD: unexpected bytes at 0x81215DA8; patch skipped.\n");
        arena_hud_patch = 0x7FFFFFFF;
        return;
    }
    arena_hud_patch = taiInjectData(rc3_modid, 0, ARENA_HUD_SKIP_BRANCH_OFFSET,
                                    nop_w, 4);
    snprintf(line, sizeof(line),
             "Arena HUD: campaign weapon/ammo HUD feed enabled (inject=%08X).\n",
             (unsigned int)arena_hud_patch);
    append_log(line);
    if (arena_hud_patch < 0)
        arena_hud_patch = 0x7FFFFFFF;
}

static void release_arena_hud_patch(void) {
    if (arena_hud_patch >= 0 && arena_hud_patch != 0x7FFFFFFF)
        taiInjectRelease(arena_hud_patch);
    arena_hud_patch = -1;
    arena_hud_gate_logged = 0;
    /* Registered screens contain only native callbacks. At level load the
     * retail UI initialization clears its context queues/widget maps and
     * rebuilds the HUD screen. Do not run its destructor from module_stop
     * or clear a remembered slot that a new level may already own. */
    arena_hud_queue_attempted = 0;
    hud_probe_frames = 0;
    hud_probe_level = -2;
}

static void log_arena_hud_gates(void) {
    uintptr_t fixed_state = rc3_base + 0x00A0CEB0u;
    char line[224];
    if (arena_hud_gate_logged >= 2)
        return;
    ++arena_hud_gate_logged;
    if (arena_hud_gate_logged == 1) {
        /* State1 receives normal updates/feed; state2 suspends callbacks.
         * Observe the initialized screen without changing either state. */
        uintptr_t screen = rc3_base + 0x00FC3C18u;
        snprintf(line, sizeof(line),
                 "Arena HUD screen: view0=%08X state=%d "
                 "enable846070=%u.\n",
                 (unsigned int)screen, *(volatile int *)screen,
                 (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00846070u));
        append_log(line);
    }
    snprintf(line, sizeof(line),
             "Arena HUD gates: presentation=%d (5 skips) fc4350=%u "
             "held_gadget=%u (0/9 skip) flag25E4=%u qsel14=%08X qsel18=%08X.\n",
             *(volatile int *)(rc3_base + 0x00B539F4u),
             (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00FC4350u),
             (unsigned int)*(volatile uint32_t *)(fixed_state + 0x1228u),
             (unsigned int)*(volatile uint8_t *)(fixed_state + 0x25E4u),
             (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00816508u + 0x14u),
             (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00816508u + 0x18u));
    append_log(line);
    /* v122: read-only widget handle probe through the retained UI manager
     * (0x81085C44) and handle lookup (0x81085A3E); the HUD setters used by
     * the feed silently no-op when the lookup returns null. */
    {
        typedef uintptr_t (*UiMgrFn)(uintptr_t root);
        typedef uintptr_t (*UiLookupFn)(uintptr_t mgr, uint32_t handle);
        /* v123: 0x81085C44 takes the UI root 0x819A2080 in r0 (v122
         * crashed calling it without one). */
        uintptr_t root = rc3_base + 0x009A2080u;
        uintptr_t mgr = 0;
        if (*(volatile uintptr_t *)(root + 4u))
            mgr = ((UiMgrFn)((rc3_base + 0x00085C44u) | 1u))(root);
        UiLookupFn lookup = (UiLookupFn)((rc3_base + 0x00085A3Eu) | 1u);
        int page;
        snprintf(line, sizeof(line), "Arena HUD probe: ui_mgr=%08X.\n",
                 (unsigned int)mgr);
        append_log(line);
        if (!mgr)
            return;
        for (page = 0; page < 8; ++page) {
            int pos = snprintf(line, sizeof(line), "Arena HUD probe page %d:", page);
            int elem;
            for (elem = 0; elem < 12; ++elem) {
                uint32_t handle = ((uint32_t)page << 16) | (uint32_t)elem;
                uintptr_t w = lookup(mgr, handle);
                pos += snprintf(line + pos, sizeof(line) - pos, " %X=%08X",
                                (unsigned int)elem, (unsigned int)w);
            }
            append_log(line);
            append_log(".\n");
        }
    }
}

static void arena_crate_service(void) {
    typedef uintptr_t (*GetHitEventFn)(uintptr_t moby, uint32_t mask, int keep);
    GetHitEventFn get_hit =
        (GetHitEventFn)((rc3_base + GET_HIT_EVENT_OFFSET) | 1u);
    int i;

    if(!arena_pickups_begin_frame())return;
    if (arena_crate_count < 0)
        arena_crate_discover();
    arena_pad_service();
    for (i = 0; i < arena_crate_count; ++i) {
        uintptr_t m = arena_crates[i].moby;
        uintptr_t pvar = arena_crate_health_pvar(m);
        if (!pvar)
            continue;
        if (arena_health_pickup_frame(i,m,pvar))
            continue;
        if (arena_weapon_pickup_frame(i,m,pvar))
            continue;
        if (arena_crates[i].state == 1) {
            uintptr_t hit = get_hit(m, 0x0B030001u, 0);
            /* PS3 state 1 consumes the slot every frame. */
            *(volatile uint8_t *)(m + 0xA8u) = 0xFF;
            if (hit &&
                *(volatile uint32_t *)(hit + 0x24u) != 0x02000000u &&
                *(volatile int32_t *)(hit + 0x2Cu) > 0) {
                char line[200];
                uint16_t flags = *(volatile uint16_t *)(m + 0x34u);
                snprintf(line, sizeof(line),
                         "Arena crates: #%d class=%04X BROKEN type=%08X "
                         "damage=%d attacker=%08X hero=%08X.\n",
                         i, (unsigned int)*(volatile uint16_t *)(m + 0xAAu),
                         (unsigned int)*(volatile uint32_t *)(hit + 0x24u),
                         (int)*(volatile int32_t *)(hit + 0x2Cu),
                         (unsigned int)*(volatile uint32_t *)(hit + 0x20u),
                         (unsigned int)*(volatile uintptr_t *)(rc3_base + 0x00A0F470u));
                append_log(line);
                /* Unsupported items cannot invent a grant or start a
                 * consumed-item timer. Preserve the genuine native hit. */
                {
                    typedef void (*CrateBreakFn)(uintptr_t, uintptr_t, uintptr_t);
                    typedef void (*SetStateFn)(uintptr_t, int, int);
                    ((CrateBreakFn)((rc3_base + CRATE_BREAK_EFFECT_OFFSET) | 1u))(m, 0, hit);
                    ((SetStateFn)((rc3_base + MOBY_SET_STATE_OFFSET) | 1u))(m, 4, -1);
                }
                flags = *(volatile uint16_t *)(m + 0x34u);
                /* PS3 state 2 hide: flags |= 0x41, clear 0x1000, +0x98 = 0. */
                flags = (uint16_t)((flags | 0x41u) & ~0x1000u);
                *(volatile uint16_t *)(m + 0x34u) = flags;
                *(volatile uint32_t *)(m + 0x98u) = 0;
                arena_crates[i].state = 4;
                arena_crates[i].timer = 0;
                snprintf(line,sizeof(line),
                         "Arena crates: #%d class%04X pickup/controller unsupported; no substitute grant or consume timer.\n",
                         i,*(volatile uint16_t *)(m+0xAAu));
                append_log(line);
            }
        }
    }
}

static void release_arena_damage_service(void) {
    if(arena_wrench_pose_uid>=0)
        taiHookRelease(arena_wrench_pose_uid,arena_wrench_pose_ref);
    arena_wrench_pose_uid=-1;
    arena_wrench_pose_logs=0;
    release_arena_native_gun_capacity();
    if (arena_wrench_hit_applied) {
        *(volatile uint32_t *)(rc3_base + GAME_MODE_WRENCH_HIT_PTR_OFFSET) =
            arena_saved_wrench_hit;
        __sync_synchronize();
        arena_wrench_hit_applied = 0;
    }
    if (damage_query_hook_uid >= 0) {
        damage_diag_summary("final");
        taiHookRelease(damage_query_hook_uid, damage_query_ref);
    }
    damage_query_hook_uid = -1;
    arena_pickups_release();
    arena_crate_count = -1;
    release_arena_hud_patch();
}

/* Circle is sampled before the native Hero scan, but may mean Swingshot at
 * a freshly acquired target. Keep this intent on the enclosing frame's stack:
 * no firearm transaction may pre-empt that same frame's native selector. */
typedef struct ArenaCircleFallback {
    uintptr_t code,data,span,hero;
    int hero_frame;
    int pending;
} ArenaCircleFallback;

static int arena_circle_fallback_owner(uintptr_t expected) {
    uintptr_t hero=0;
    if(!arena_weapon_scene() || arena_free_camera_enabled ||
       arena_local_ui_blocks_input() || arena_vehicle_active() || arena_turret_active() ||
       arena_respawn_phase!=ARENA_RESPAWN_ALIVE || arena_respawn_input_quarantine ||
       *(volatile int *)(rc3_base+0x00A0F700u)<=0 ||
       *(volatile int *)(rc3_base+0x00A0F47Cu)==20 ||
       *(volatile int *)(rc3_base+0x00A0F474u)==121 ||
       !arena_owner_chain_valid(0,&hero) || hero!=expected || hero!=arena_sample_hero ||
       hero!=*(volatile uintptr_t *)(rc3_base+0x00A0F470u) ||
       *(volatile uintptr_t *)(rc3_base+0x009D4BD0u)!=rc3_base+0x009D6710u ||
       *(volatile uintptr_t *)(rc3_base+0x009D6780u)!=rc3_base+0x009DE900u)return 0;
    return 1;
}

static void arena_circle_fallback_capture(ArenaCircleFallback *intent,uintptr_t hero,
                                          uint32_t buttons,uint32_t pressed) {
    if(!(pressed&SCE_CTRL_CIRCLE) || (buttons&(SCE_CTRL_SELECT|SCE_CTRL_SQUARE)) ||
       !arena_circle_fallback_owner(hero) || arena_weapon_stage ||
       arena_weapon_supported_selection() || arena_traversal_equipment_pending() ||
       !(arena_weapon_available(47u) || arena_weapon_available(111u)))return;
    intent->code=rc3_base;intent->data=rc3_data_base;intent->hero=hero;
    intent->span=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    intent->hero_frame=arena_hero_frame_calls;intent->pending=1;
}

static void arena_circle_fallback_after_hero(ArenaCircleFallback *intent) {
    uintptr_t pad;
    if(!intent->pending)return;
    intent->pending=0;
    if(!arena_hero_frame_active || intent->code!=rc3_base || intent->data!=rc3_data_base ||
       intent->hero_frame!=arena_hero_frame_calls ||
       intent->span!=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET) ||
       !arena_circle_fallback_owner(intent->hero) || arena_weapon_stage ||
       arena_weapon_supported_selection() || arena_traversal_equipment_pending())return;
    pad=*(volatile uintptr_t *)(rc3_base+0x00815590u);
    if(!arena_siege_pointer(pad,0xC8u) ||
       ((*(volatile uint32_t *)(pad+0xA0u)|*(volatile uint32_t *)(pad+0xA4u))&0x80u))return;
    /* This frame's native scanner/selector has now run. Built/requested11
     * or a genuine native LOS-valid acquisition wins; mere proximity does not.
     * With no acquisition, the ordinary firearm request still reaches the
     * next frame's existing stream service, exactly as the prior poll did. */
    if(!arena_traversal_blocks_gun_fallback())arena_weapon_restore_firearm();
}

static void poll_arena_weapon_diagnostic(uintptr_t hero,ArenaCircleFallback *circle) {
    SceCtrlData pad;

    if (arena_match_phase == ARENA_PHASE_ENDING) return;

    if (!arena_f495_callbacks_applied) {
        volatile uint32_t *getter =
            (volatile uint32_t *)(rc3_base + GAME_MODE_GET_F495_PTR_OFFSET);
        volatile uint32_t *setter =
            (volatile uint32_t *)(rc3_base + GAME_MODE_SET_F495_PTR_OFFSET);
        char line[160];

        arena_saved_f495_getter = *getter;
        arena_saved_f495_setter = *setter;
        *getter = (uint32_t)(rc3_base + 0x00002F57u);
        *setter = (uint32_t)(rc3_base + 0x00002F6Du);
        __sync_synchronize();
        arena_f495_callbacks_applied = 1;
        snprintf(line, sizeof(line),
                 "Arena first person: F495 callbacks %08X/%08X -> SP "
                 "%08X/%08X.\n",
                 (unsigned int)arena_saved_f495_getter,
                 (unsigned int)arena_saved_f495_setter,
                 (unsigned int)*getter, (unsigned int)*setter);
        append_log(line);
    }
    arena_damage_service();
    arena_weapons_service();

    /* Match start: stream and equip an enabled firearm once the wrench stage
     * has settled (phase RUNNING), as PS3 MP spawns with a gun drawn. */
    if (!arena_default_gun_done &&
        arena_match_phase == ARENA_PHASE_RUNNING &&
        ++arena_default_gun_frames >= 30u) {
        if (arena_weapon_default_loadout()) {
            arena_default_gun_done = 1;
            append_log("Arena default loadout: queuing enabled native firearm.\n");
            arena_wrench_selected = 0;
        } else {
            arena_default_gun_frames=0;
            if(arena_default_loadout_failures++<3u)
                append_log("Arena default loadout: native firearms unavailable; "
                           "keeping wrench and retrying without an inventory grant.\n");
        }
    }

    /* Mounted controls belong to the native vehicle controller. Do not
     * replace its held state with a handheld weapon on Circle or Square. */
    if(arena_vehicle_active() || arena_turret_active()) return;
    memset(&pad, 0, sizeof(pad));
    if (sceCtrlPeekBufferPositive(0, &pad, 1) > 0 &&
        arena_local_ui_blocks_input()) {
        arena_weapon_diag_previous_buttons = pad.buttons;
        arena_weapon_diag_last_timestamp = pad.timeStamp;
        return;
    }
    if (sceCtrlPeekBufferPositive(0, &pad, 1) > 0 &&
        pad.timeStamp != arena_weapon_diag_last_timestamp) {
        uint32_t pressed =
            pad.buttons & ~arena_weapon_diag_previous_buttons;

        arena_weapon_diag_last_timestamp = pad.timeStamp;
        arena_weapon_diag_previous_buttons = pad.buttons;
        cycle_arena_wrench_calibration(pad.buttons, pressed);
        if ((pad.buttons & SCE_CTRL_SELECT) && (pressed & SCE_CTRL_CIRCLE)) {
            if (load_arena_native_gun() && refill_arena_native_gun("diagnostic refill"))
                equip_arena_native_gun();
        } else {
            arena_circle_fallback_capture(circle,hero,pad.buttons,pressed);
        }
        if ((pressed & SCE_CTRL_SQUARE) &&
            (arena_weapon_available(47u) || arena_weapon_available(111u)) &&
            *(volatile uint32_t *)(rc3_base + 0x00A0E0D8u) != 9u)
            switch_arena_gadget(9u);
        if (pressed & SCE_CTRL_SQUARE) {
            /* The retained constructor currently reaches gadget 9 through
             * its zero-selection fallback, leaving fixed+0x2614 at zero.
             * Publish the actual requested gadget when Square selects the
             * wrench so the post-attack idle state remains wrench-held until
             * a firearm path selects another gadget. */
            *(volatile uint32_t *)(rc3_base + 0x00A0F4C4u) = 9u;
            arena_wrench_selected = 1;
            arena_layer_log_countdown = 1;
            __sync_synchronize();
            log_arena_weapon_state("square-pre", hero);
            /* The old diagnostic forced state 19 here.  With native 0x0047
             * available, leave Square to the retained Hero dispatcher so it
             * can distinguish ground swings from airborne Hyperstrike. */
        } else if (pressed & (SCE_CTRL_CIRCLE | SCE_CTRL_TRIANGLE)) {
            /* Firing or opening weapon select puts the wrench away. */
            arena_wrench_selected = 0;
            __sync_synchronize();
        }
    }
}

static const signed char arena_wrench_anim_modes[] = { 1, 0, 2, 3, -1 };

/* Build the idx-th proper axis-aligned rotation (signed permutation, det +1);
 * index 0 is identity. */
static void arena_wrench_orientation(unsigned int index, int out[3][3]) {
    static const unsigned char perms[6][3] = {
        {0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}
    };
    static const signed char perm_parity[6] = { 1, -1, -1, 1, 1, -1 };
    unsigned int found = 0;
    unsigned int p, signs, row, col;

    for (p = 0; p < 6u; ++p) {
        for (signs = 0; signs < 8u; ++signs) {
            int det = perm_parity[p];
            for (row = 0; row < 3u; ++row)
                if (signs & (1u << row))
                    det = -det;
            if (det != 1)
                continue;
            if (found++ != index % 24u)
                continue;
            for (row = 0; row < 3u; ++row) {
                for (col = 0; col < 3u; ++col)
                    out[row][col] = 0;
                out[row][perms[p][row]] = (signs & (1u << row)) ? -1 : 1;
            }
            return;
        }
    }
}

static void apply_arena_wrench_orientation(uintptr_t visual,
                                           unsigned int index) {
    int rotation[3][3];
    float rows[3][3];
    unsigned int row, col, axis;

    if (!(index % 24u))
        return;
    arena_wrench_orientation(index, rotation);
    for (row = 0; row < 3u; ++row)
        for (col = 0; col < 3u; ++col)
            rows[row][col] = *(volatile float *)
                (visual + 0xC0u + row * 0x10u + col * 4u);
    for (row = 0; row < 3u; ++row) {
        for (col = 0; col < 3u; ++col) {
            float value = 0.0f;
            for (axis = 0; axis < 3u; ++axis)
                value += (float)rotation[row][axis] * rows[axis][col];
            *(volatile float *)(visual + 0xC0u + row * 0x10u + col * 4u) =
                value;
        }
    }
    /* Rebuild the render matrix exactly as the tail of 0x8119ADBA does. */
    ((void (*)(uintptr_t))((rc3_base + 0x000B4DA4u) | 1u))(visual);
}

static void apply_arena_wrench_offset(uintptr_t visual,
                                      const volatile int *offset) {
    unsigned int axis, col;
    float delta[3] = { 0.0f, 0.0f, 0.0f };

    if (!offset[0] && !offset[1] && !offset[2])
        return;
    for (axis = 0; axis < 3u; ++axis) {
        float basis[3];
        float length_squared = 0.0f;
        float scale;
        if (!offset[axis])
            continue;
        for (col = 0; col < 3u; ++col) {
            basis[col] = *(volatile float *)
                (visual + 0xC0u + axis * 0x10u + col * 4u);
            length_squared += basis[col] * basis[col];
        }
        if (length_squared < 1.0e-8f)
            continue;
        scale = (float)offset[axis] * ARENA_WRENCH_OFFSET_STEP /
            __builtin_sqrtf(length_squared);
        for (col = 0; col < 3u; ++col)
            delta[col] += basis[col] * scale;
    }
    for (col = 0; col < 3u; ++col)
        *(volatile float *)(visual + 0x10u + col * 4u) += delta[col];
}

static int arena_native_gun_held(void) {
    uintptr_t held=*(volatile uintptr_t *)(rc3_base+0x00A0E0B0u);
    unsigned int gadget=*(volatile unsigned int *)(rc3_base+0x00A0E0D8u);
    const ArenaNativeWeapon *w=arena_weapon_definition(gadget);
    return w && held && arena_weapon_resident(gadget) &&
        *(volatile uint16_t *)(held+0xAAu)==w->oclass &&
        *(volatile uintptr_t *)(held+0x64u)==((rc3_base+w->callback)|1u);
}

static void cycle_arena_wrench_calibration(uint32_t buttons,
                                           uint32_t pressed) {
    char line[160];
    int gun = arena_native_gun_held();
    volatile int *offset = gun ? arena_gun_offset : arena_wrench_offset;
    volatile unsigned int *orient =
        gun ? &arena_gun_orient_index : &arena_wrench_orient_index;

    if ((buttons & SCE_CTRL_SELECT) && !(pressed & SCE_CTRL_SELECT)) {
        unsigned int axis = 3u;
        int delta = 0;
        if (pressed & SCE_CTRL_LEFT) { axis = 0u; delta = -1; }
        else if (pressed & SCE_CTRL_RIGHT) { axis = 0u; delta = 1; }
        else if (pressed & SCE_CTRL_LTRIGGER) { axis = 1u; delta = -1; }
        else if (pressed & SCE_CTRL_RTRIGGER) { axis = 1u; delta = 1; }
        else if (pressed & SCE_CTRL_DOWN) { axis = 2u; delta = -1; }
        else if (pressed & SCE_CTRL_UP) { axis = 2u; delta = 1; }
        if (axis < 3u) {
            offset[axis] += delta;
            snprintf(line, sizeof(line),
                     "Arena %s calibration: offset=(%d,%d,%d) x0.01.\n",
                     gun ? "gun" : "wrench",
                     offset[0], offset[1], offset[2]);
            append_log(line);
        }
        return;
    }
    if (!(pressed & SCE_CTRL_SELECT))
        return;
    if ((buttons & SCE_CTRL_LTRIGGER) && (buttons & SCE_CTRL_RTRIGGER)) {
        uintptr_t hero = *(volatile uintptr_t *)(rc3_base + 0x00A0F470u);
        uintptr_t class_data = hero
            ? *(volatile uintptr_t *)(hero + 0x24u) : 0;
        int count = (class_data >= 0x80000000u && class_data < 0xA0000000u)
            ? (int)*(volatile uint8_t *)(class_data + 0x0Cu) : 0;
        int next = arena_anim_preview + 1;
        if (next >= count)
            next = -1;
        arena_anim_preview = next;
        arena_anim_preview_pending = next >= 0;
        snprintf(line, sizeof(line),
                 "Arena anim preview: anim=%d (0x%02X) channels=%d.\n",
                 next, (unsigned int)(next & 0xFF), count);
        append_log(line);
    } else if (buttons & SCE_CTRL_LTRIGGER) {
        int rotation[3][3];
        *orient = (*orient + 1u) % 24u;
        arena_wrench_orientation(*orient, rotation);
        snprintf(line, sizeof(line),
                 "Arena %s calibration: orientation=%u rows="
                 "(%d,%d,%d)(%d,%d,%d)(%d,%d,%d).\n",
                 gun ? "gun" : "wrench", *orient,
                 rotation[0][0], rotation[0][1], rotation[0][2],
                 rotation[1][0], rotation[1][1], rotation[1][2],
                 rotation[2][0], rotation[2][1], rotation[2][2]);
        append_log(line);
    } else if (buttons & SCE_CTRL_RTRIGGER) {
        uintptr_t hero = *(volatile uintptr_t *)(rc3_base + 0x00A0F470u);
        uintptr_t class_data = hero
            ? *(volatile uintptr_t *)(hero + 0x24u) : 0;
        int count = (class_data >= 0x80000000u && class_data < 0xA0000000u)
            ? (int)*(volatile uint8_t *)(class_data + 0x0Cu) : 0;
        /* R+SELECT: jump to the wrench-stance set, then step backwards. */
        int next = arena_anim_preview < 0 ? ARENA_WRENCH_WALK_ANIM
                                          : arena_anim_preview - 1;
        if (next >= count)
            next = -1;
        arena_anim_preview = next;
        arena_anim_preview_pending = next >= 0;
        snprintf(line, sizeof(line),
                 "Arena anim preview: anim=%d (0x%02X) channels=%d.\n",
                 next, (unsigned int)(next & 0xFF), count);
        append_log(line);
    }
}

/* PS3 0x354CD8 visibility idiom: visible = +0x31 1 and flags34 bit0 clear;
 * hidden = +0x31 0 and flags34 bit0 set. */
static void set_arena_wrench_visible(uintptr_t visual, int visible) {
    volatile uint16_t *flags = (volatile uint16_t *)(visual + 0x34u);
    *(volatile uint8_t *)(visual + 0x31u) = visible ? 1u : 0u;
    if (visible)
        *flags = (uint16_t)(*flags & ~1u);
    else
        *flags = (uint16_t)(*flags | 1u);
}

/* The retained constructor spawns the held 0x18BE but, unlike slot 9, never
 * parents it; campaign guns are placed by stages the arena suppresses.  Pin
 * it to the MP skin's right hand (the wrench joint) every frame. */
static void update_arena_native_gun_visual(uintptr_t hero) {
    uintptr_t held = *(volatile uintptr_t *)(rc3_base + 0x00A0E0B0u);
    char line[320];

    if (!hero || !arena_native_gun_held()) {
        arena_gun_visual_last = 0;
        return;
    }
    if(arena_vehicle_active() || arena_turret_active()) {
        set_arena_wrench_visible(held,0);
        if(arena_wrench_visual) set_arena_wrench_visible(arena_wrench_visual,0);
        return;
    }
    ((void (*)(uintptr_t, uintptr_t, int, int))
        ((rc3_base + 0x0019ADBAu) | 1u))(
            hero, held, (int)arena_wrench_joint, 0);
    apply_arena_wrench_orientation(held, arena_gun_orient_index);
    apply_arena_wrench_offset(held, arena_gun_offset);
    set_arena_wrench_visible(held, 1);
    if (arena_wrench_visual)
        set_arena_wrench_visible(arena_wrench_visual, 0);
    /* Slot-0 part of the suppressed stage 0x81113F34 (minus the campaign
     * select handler 0x811132F6): while equipped (E0D4 == 2) advance the
     * ready counter E0D0 that gates firing, drop the draw animation into
     * idle once it finishes, then run the held gadget's own update, which
     * is where campaign guns read the fire button (mask E0C0) and shoot. */
    if (*(volatile uint32_t *)(rc3_base + 0x00A0E0D4u) == 2u) {
        uintptr_t class_data = *(volatile uintptr_t *)(held + 0x24u);
        ++*(volatile uint32_t *)(rc3_base + 0x00A0E0D0u);
        if ((*(volatile uint8_t *)(held + 0x60u) & 2u) &&
            !*(volatile uint8_t *)(held + 0x43u) &&
            arena_plausible_pointer(class_data) &&
            *(volatile uint8_t *)(class_data + 0x0Cu) >= 2u)
            ((void (*)(uintptr_t, int, int, int))
                ((rc3_base + NATIVE_WEAPON_ATTACH_OFFSET) | 1u))(
                    held, 1, 0, 2);
    }
    {
        /* Native 0x81113FE6 skips slot 0's held update in first person
         * (view E560 == 2) for non-wrench gadgets.  No other caller of the
         * held update was found for that case, so the arena keeps updating
         * the gun here (experimental, for first-person aim/fire). */
        uint8_t mode = *(volatile uint8_t *)(held + 0x20u);
        uintptr_t update = *(volatile uintptr_t *)(held + 0x64u);
        if (mode != 0xFEu && mode != 0xFDu && update)
            ((void (*)(uintptr_t))update)(held);
    }
    held = *(volatile uintptr_t *)(rc3_base + 0x00A0E0B0u);
    if (!held || !arena_native_gun_held())
        return;
    if (held != arena_gun_visual_last)
        arena_gun_visual_frames = 0;
    arena_gun_visual_last = held;
    if (arena_gun_visual_frames == 1u || arena_gun_visual_frames == 120u ||
        arena_gun_visual_frames == 600u) {
        snprintf(line, sizeof(line),
                 "Arena gun visual f%u: held=%08X class=%04X built=%u "
                 "data=%08X pos=%08X,%08X,%08X hero=%08X,%08X,%08X "
                 "w20=%08X w30=%08X w34=%08X w38=%08X w60=%08X w64=%08X "
                 "w68=%08X w78=%08X w98=%08X wB8=%08X ammo=%u "
                 "state=%u ready=%u mask=%02X.\n",
                 arena_gun_visual_frames, (unsigned int)held,
                 (unsigned int)(uint16_t)*(volatile int16_t *)(held + 0xAAu),
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0E0D8u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x24u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x10u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x14u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x18u),
                 (unsigned int)*(volatile uint32_t *)(hero + 0x10u),
                 (unsigned int)*(volatile uint32_t *)(hero + 0x14u),
                 (unsigned int)*(volatile uint32_t *)(hero + 0x18u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x20u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x30u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x34u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x38u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x60u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x64u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x68u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x78u),
                 (unsigned int)*(volatile uint32_t *)(held + 0x98u),
                 (unsigned int)*(volatile uint32_t *)(held + 0xB8u),
                 (unsigned int)*(volatile uint32_t *)
                     (rc3_base + 0x00A0F900u +
                         *(volatile unsigned int *)(rc3_base+0x00A0E0D8u)*4u),
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0E0D4u),
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0E0D0u),
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0E0C0u));
        append_log(line);
    }
    ++arena_gun_visual_frames;
}

static void update_arena_hero_layers(uintptr_t hero) {
    uintptr_t pool = rc3_base + 0x00B81880u;
    uintptr_t layers[8];
    unsigned int count = 0;
    uint32_t signature = 0x9E3779B9u;
    uintptr_t layer;
    unsigned int i;
    int force;

    if (!hero)
        return;
    layer = *(volatile uintptr_t *)(hero + 0x50u);
    while (layer && count < 8u) {
        if (layer < pool || layer >= pool + 24u * 0x40u ||
            ((layer - pool) & 0x3Fu))
            break;
        layers[count++] = layer;
        signature = signature * 31u + (uint32_t)layer;
        signature = signature * 31u +
            *(volatile uint16_t *)(layer + 0x00u);
        signature = signature * 31u +
            *(volatile uint8_t *)(layer + 0x23u);
        signature = signature * 31u +
            (*(volatile uint32_t *)(layer + 0x34u) ? 1u : 0u);
        if (arena_layer_mute)
            *(volatile float *)(layer + 0x08u) = 0.0f;
        layer = *(volatile uintptr_t *)(layer + 0x1Cu);
    }
    signature = signature * 31u + (layer ? 0xBADu : 0u);
    signature = signature * 31u +
        *(volatile uint8_t *)(rc3_base + 0x00A0F49Cu);

    force = arena_layer_log_countdown > 0 && --arena_layer_log_countdown == 0;
    if ((force || signature != arena_layer_signature) &&
        arena_layer_log_count < 64u) {
        char line[512];
        int length;

        arena_layer_signature = signature;
        ++arena_layer_log_count;
        length = snprintf(
            line, sizeof(line),
            "Arena Hero layers: n=%u%s mute=%d anim=%02X/%02X hold=%u "
            "holdF4A0=%u weapon=%d/%d gadget=%u slots DD20=%08X DD24=%08X "
            "DD28=%08X DD2C=%08X DD30=%08X E930=%08X E960=%08X E970=%08X "
            "E8C0=%08X",
            count, layer ? "+bad" : "", arena_layer_mute,
            *(volatile uint8_t *)(hero + 0x42u),
            *(volatile uint8_t *)(hero + 0x43u),
            *(volatile uint8_t *)(rc3_base + 0x00A0F49Cu),
            *(volatile uint8_t *)(rc3_base + 0x00A0F4A0u),
            *(volatile int *)(rc3_base + 0x00A0E0D4u),
            *(volatile int *)(rc3_base + 0x00A0E0D8u),
            *(volatile uint32_t *)(rc3_base + 0x00A0F4C4u),
            *(volatile uint32_t *)(rc3_base + 0x00A0DD20u),
            *(volatile uint32_t *)(rc3_base + 0x00A0DD24u),
            *(volatile uint32_t *)(rc3_base + 0x00A0DD28u),
            *(volatile uint32_t *)(rc3_base + 0x00A0DD2Cu),
            *(volatile uint32_t *)(rc3_base + 0x00A0DD30u),
            *(volatile uint32_t *)(rc3_base + 0x00A0E930u),
            *(volatile uint32_t *)(rc3_base + 0x00A0E960u),
            *(volatile uint32_t *)(rc3_base + 0x00A0E970u),
            *(volatile uint32_t *)(rc3_base + 0x00A0E8C0u));
        for (i = 0; i < count && length > 0 &&
                    (unsigned int)length < sizeof(line) - 64u; ++i) {
            uintptr_t entry = layers[i];
            length += snprintf(
                line + length, sizeof(line) - (unsigned int)length,
                " [%08X j=%u st=%02X w=%08X a=%02X/%02X f=%08X]",
                (unsigned int)entry,
                *(volatile uint16_t *)(entry + 0x00u),
                *(volatile uint8_t *)(entry + 0x04u),
                *(volatile uint32_t *)(entry + 0x08u),
                *(volatile uint8_t *)(entry + 0x22u),
                *(volatile uint8_t *)(entry + 0x23u),
                *(volatile uint32_t *)(entry + 0x34u));
        }
        append_log(line);
        append_log(".\n");
    }
}
/* Keep retained Vita 0x0047 as the functional wrench controller, but use the
 * converted PS3 0x18AB class as the callback-inert held visual.  Native 0x0047
 * has a null primary render header and crashes the generic Vita renderer when
 * its stripped retail bangle owner is absent. */
/* PS3 MP (verified in RPCS3): Square draws the wrench and it stays in hand in
 * the wrench stance until Circle fires or a weapon is selected. */
static int arena_wrench_swinging(void) {
    return arena_wrench_selected != 0;
}

static void ensure_arena_wrench_visual(uintptr_t hero, uintptr_t weapon) {
    typedef uintptr_t (*SpawnMobyFn)(int oclass, int pvar_size);
    typedef void (*GenericChildMobyInitFn)(uintptr_t, uintptr_t);
    typedef void (*AttachMobyJointFn)(uintptr_t, uintptr_t, int, int);
    typedef void (*SetMobyAnimationFn)(uintptr_t, int, int);
    volatile uint8_t *class_map =
        (volatile uint8_t *)(rc3_base + 0x00B8AF90u);
    uint8_t index;
    int16_t bound;
    uintptr_t class_data;
    uintptr_t visual;
    char line[320];

    if (!hero || !weapon ||
        *(volatile int16_t *)(weapon + 0xAAu) != 0x0047)
        return;
    class_data = *(volatile uintptr_t *)(weapon + 0x24u);
    if (weapon == *(volatile uintptr_t *)(rc3_base + 0x00A0E0B0u) &&
        hero == *(volatile uintptr_t *)(rc3_base + 0x00A0F470u) &&
        arena_siege_pointer(class_data, 0x50u) &&
        !*(volatile uintptr_t *)class_data) {
        /* Its skeleton drives hits, but renderer8117AFBA requires a mesh.
         * Keep the functional controller updating; only18AB supplies art. */
        set_arena_wrench_visible(weapon, 0);
        if (arena_wrench_render_guard_logs < 3u) {
            ++arena_wrench_render_guard_logs;
            snprintf(line, sizeof(line),
                     "Arena wrench render: withheld meshless controller=%08X "
                     "descriptor=%08X; native update and18AB visual retained.\n",
                     (unsigned int)weapon, (unsigned int)class_data);
            append_log(line);
        }
    }
    if(arena_vehicle_active() || arena_turret_active()) {
        if(arena_wrench_visual) set_arena_wrench_visible(arena_wrench_visual,0);
        return;
    }
    if (arena_wrench_visual) {
        if (*(volatile int16_t *)(arena_wrench_visual + 0xAAu) == 0x18AB) {
            int forced_anim =
                arena_wrench_anim_modes[arena_wrench_anim_mode %
                    (unsigned int)sizeof(arena_wrench_anim_modes)];
            ((AttachMobyJointFn)((rc3_base + 0x0019ADBAu) | 1u))(
                hero, arena_wrench_visual, (int)arena_wrench_joint, 0);
            apply_arena_wrench_orientation(arena_wrench_visual,
                                           arena_wrench_orient_index);
            apply_arena_wrench_offset(arena_wrench_visual,
                                      arena_wrench_offset);
            set_arena_wrench_visible(arena_wrench_visual,
                                     arena_wrench_swinging());
            if(arena_nodes_wrench_visual(hero,weapon,arena_wrench_visual))
                return;
            {
                int hero_state =
                    *(volatile int *)(rc3_base + 0x00A0F474u);
                unsigned int native_anim =
                    *(volatile uint8_t *)(weapon + 0x43u);
                int attack = hero_state == 19 || hero_state == 20 ||
                             hero_state == 21 || hero_state == 34;
                int edge = native_anim != arena_wrench_native_anim_last ||
                           (hero_state == 20 &&
                            hero_state != arena_wrench_hero_state_last);
                uintptr_t visual_class = *(volatile uintptr_t *)
                    (arena_wrench_visual + 0x24u);

                arena_wrench_native_anim_last = native_anim;
                arena_wrench_hero_state_last = hero_state;
                if (!attack) {
                    arena_wrench_mirror_active = 0;
                } else if (edge && native_anim != 0xFFu && visual_class &&
                           native_anim <
                               *(volatile uint8_t *)(visual_class + 0x0Cu) &&
                           *(volatile uintptr_t *)
                               (visual_class + 0x48u + native_anim * 4u)) {
                    ((SetMobyAnimationFn)
                        ((rc3_base + 0x00181242u) | 1u))(
                            arena_wrench_visual, (int)native_anim, 0);
                    arena_wrench_mirror_active = 1;
                    if (arena_wrench_mirror_logs < 24u) {
                        char mirror_line[128];
                        ++arena_wrench_mirror_logs;
                        snprintf(mirror_line, sizeof(mirror_line),
                                 "Arena wrench mirror: state=%d "
                                 "native anim=%u.\n",
                                 hero_state, native_anim);
                        append_log(mirror_line);
                    }
                }
            }
            if (forced_anim >= 0 && !arena_wrench_mirror_active &&
                (*(volatile uint8_t *)(arena_wrench_visual + 0x42u) !=
                     (uint8_t)forced_anim ||
                 *(volatile uint8_t *)(arena_wrench_visual + 0x40u) != 0u)) {
                ((SetMobyAnimationFn)
                    ((rc3_base + 0x00181242u) | 1u))(
                        arena_wrench_visual, forced_anim, 0);
            }
            return;
        }
        arena_wrench_visual = 0;
    }
    if (arena_wrench_visual_attempted)
        return;
    arena_wrench_visual_attempted = 1;

    index = class_map[0x18ABu];
    bound = index == 0xFFu ? -1 :
        *(volatile int16_t *)(rc3_base + 0x00B8ADB0u + index * 2u);
    class_data = index == 0xFFu ? 0 :
        *(volatile uintptr_t *)(rc3_base + 0x00B8A540u + index * 4u);
    snprintf(line, sizeof(line),
             "Arena wrench visual preflight: class=18AB index=%02X "
             "bound=%04X data=%08X native=%08X.\n",
             index, (unsigned int)(bound & 0xFFFF),
             (unsigned int)class_data, (unsigned int)weapon);
    append_log(line);
    if (index == 0xFFu || bound != 0x18AB || !class_data ||
        !*(volatile uintptr_t *)class_data)
        return;

    visual = ((SpawnMobyFn)((rc3_base + 0x001789C4u) | 1u))(0x18AB, 0x80);
    if (!visual) {
        append_log("Arena wrench visual: child 18AB spawn failed.\n");
        return;
    }
    /* The converted class is safe in the ordinary render list.  Parent it to
     * Hero rather than the functional 0x0047 owner and hold a static pose. */
    ((GenericChildMobyInitFn)
        ((rc3_base + GENERIC_CHILD_MOBY_INIT_OFFSET) | 1u))(visual, hero);
    ((SetMobyAnimationFn)((rc3_base + 0x00181242u) | 1u))(visual, 1, 0);
    *(volatile uint16_t *)(visual + 0x34u) |= 0x0010u;
    ((AttachMobyJointFn)((rc3_base + 0x0019ADBAu) | 1u))(
        hero, visual, (int)arena_wrench_joint, 0);
    set_arena_wrench_visible(visual, arena_wrench_swinging());
    /* Do not publish this plugin-owned child in retail's 0x81A0F77C slot;
     * the campaign-only gate would destroy it in the reconstructed arena. */
    arena_wrench_visual = visual;
    __sync_synchronize();
    ((void (*)(uintptr_t))((rc3_base + 0x0017F4FCu) | 1u))(visual);
    snprintf(line, sizeof(line),
             "Arena wrench visual: spawned=%08X class=%04X data=%08X "
             "model=%08X parent=%08X next=%08X flags=%04X mask=%04X "
             "anim=%u frame=%u nextframe=%u speed=%08X.\n",
             (unsigned int)visual,
             (unsigned int)*(volatile uint16_t *)(visual + 0xAAu),
             (unsigned int)*(volatile uintptr_t *)(visual + 0x24u),
             (unsigned int)*(volatile uintptr_t *)(visual + 0x98u),
             (unsigned int)*(volatile uintptr_t *)(visual + 0xB8u),
             (unsigned int)*(volatile uintptr_t *)(visual + 0x28u),
             (unsigned int)*(volatile uint16_t *)(visual + 0x34u),
             (unsigned int)*(volatile uint16_t *)(visual + 0x36u),
             (unsigned int)*(volatile uint8_t *)(visual + 0x42u),
             (unsigned int)*(volatile uint8_t *)(visual + 0x40u),
             (unsigned int)*(volatile uint8_t *)(visual + 0x41u),
             (unsigned int)*(volatile uint32_t *)(visual + 0x4Cu));
    append_log(line);
}

static void log_arena_system_bindings(void) {
    static const uint16_t class_ids[] = {
        0x0047, 0x0259, 0x025F, 0x0260, 0x18AB, 0x106A,
        0x10C2, 0x10C3, 0x10C4,
        0x1388, 0x15EE, 0x1A47, 0x1A63, 0x1ABA, 0x1ABB,
        0x1ABC, 0x1ABD, 0x1AD6, 0x1AF2, 0x1BBD, 0x1C57
    };
    uintptr_t hero_state = rc3_base + 0x00A0CEB0u;
    uintptr_t moby_start =
        *(volatile uintptr_t *)(rc3_base + 0x00B8F2A0u);
    uintptr_t moby_end =
        *(volatile uintptr_t *)(rc3_base + 0x00B8F2A4u);
    char line[256];
    unsigned int i;

    if (arena_system_bindings_logged)
        return;
    arena_system_bindings_logged = 1;
    log_arena_gstream("arena-start");
    snprintf(line, sizeof(line),
             "Arena systems: hero450=%08X hero1200=%08X "
             "moby_table=%08X-%08X.\n",
             (unsigned int)*(volatile uintptr_t *)(hero_state + 0x450u),
             (unsigned int)*(volatile uintptr_t *)(hero_state + 0x1200u),
             (unsigned int)moby_start, (unsigned int)moby_end);
    append_log(line);

    for (i = 0; i < sizeof(class_ids) / sizeof(class_ids[0]); ++i) {
        uint16_t class_id = class_ids[i];
        uint8_t index =
            *(volatile uint8_t *)(rc3_base + 0x00B8AF90u + class_id);
        int16_t bound_class = -1;
        uintptr_t model = 0;
        uintptr_t auxiliary = 0;
        uintptr_t callback = 0;
        uintptr_t first = 0;
        uintptr_t update = 0;
        uintptr_t pvar = 0;
        uintptr_t parent = 0;
        unsigned int count = 0;
        uint8_t state = 0;
        uint16_t mode = 0;
        uintptr_t moby;

        if (index != 0xFFu) {
            bound_class = *(volatile int16_t *)
                (rc3_base + 0x00B8ADB0u + (uintptr_t)index * 2u);
            model = *(volatile uintptr_t *)
                (rc3_base + 0x00B8A540u + (uintptr_t)index * 4u);
            auxiliary = *(volatile uintptr_t *)
                (rc3_base + 0x00B8A900u + (uintptr_t)index * 4u);
            callback = *(volatile uintptr_t *)
                (rc3_base + 0x00B8CF94u + (uintptr_t)index * 4u);
        }
        if (moby_start >= 0x80000000u && moby_end > moby_start &&
            moby_end - moby_start <= 0x01000000u) {
            for (moby = moby_start; moby + 0x100u <= moby_end;
                 moby += 0x100u) {
                if (*(volatile int16_t *)(moby + 0xAAu) !=
                    (int16_t)class_id)
                    continue;
                if (!first)
                    first = moby;
                ++count;
            }
        }
        if (first) {
            state = *(volatile uint8_t *)(first + 0x20u);
            mode = *(volatile uint16_t *)(first + 0x34u);
            update = *(volatile uintptr_t *)(first + 0x64u);
            pvar = *(volatile uintptr_t *)(first + 0x68u);
            parent = *(volatile uintptr_t *)(first + 0xB8u);
        }
        snprintf(line, sizeof(line),
                 "Arena system class=%04X count=%u first=%08X "
                 "state=%02X mode=%04X update=%08X pvar=%08X parent=%08X "
                 "index=%02X bound=%04X model=%08X aux=%08X cb=%08X.\n",
                 class_id, count, (unsigned int)first, state, mode,
                 (unsigned int)update, (unsigned int)pvar,
                 (unsigned int)parent, index,
                 (unsigned int)(bound_class & 0xFFFF),
                 (unsigned int)model, (unsigned int)auxiliary,
                 (unsigned int)callback);
        append_log(line);
    }
}

/* Read-only snapshot used to match the retained Vita player/weapon owner
 * against the PS3 multiplayer constructor and its vtable +0x24 stage.  Do not
 * invoke the candidate here: its required object invariants are not known. */
static void log_arena_player_owner_probe(uintptr_t wrench) {
    uintptr_t slot = rc3_base + 0x009D4B80u;
    uintptr_t record = *(volatile uintptr_t *)(slot + 0x50u);
    uintptr_t player_state =
        record ? *(volatile uintptr_t *)(record + 0x70u) : 0;
    uintptr_t hero_state = rc3_base + 0x00A0CEB0u;
    uintptr_t vtable =
        player_state ? *(volatile uintptr_t *)(player_state + 0x00u) : 0;
    uintptr_t virtual_24 = 0;
    char line[384];

    if (arena_player_owner_probe_logged || !record || !player_state || !wrench)
        return;
    arena_player_owner_probe_logged = 1;
    if (vtable >= rc3_base && vtable + 0x28u < rc3_base + 0x01000000u)
        virtual_24 = *(volatile uintptr_t *)(vtable + 0x24u);

    snprintf(line, sizeof(line),
             "Arena owner probe: record=%08X state=%08X hero=%08X "
             "wrench=%08X vtable=%08X virtual24=%08X.\n",
             (unsigned int)record, (unsigned int)player_state,
             (unsigned int)*(volatile uintptr_t *)(player_state + 0x140u),
             (unsigned int)wrench, (unsigned int)vtable,
             (unsigned int)virtual_24);
    append_log(line);
    snprintf(line, sizeof(line),
             "Arena owner probe state000: %08X %08X %08X %08X %08X %08X "
             "%08X %08X %08X %08X %08X %08X %08X %08X %08X %08X.\n",
             (unsigned int)*(volatile uint32_t *)(player_state + 0x00u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x04u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x08u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x0Cu),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x10u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x14u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x18u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x1Cu),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x20u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x24u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x28u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x2Cu),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x30u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x34u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x38u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x3Cu));
    append_log(line);
    snprintf(line, sizeof(line),
             "Arena owner probe state100: %08X %08X %08X %08X %08X %08X "
             "%08X %08X %08X %08X %08X %08X %08X %08X %08X %08X.\n",
             (unsigned int)*(volatile uint32_t *)(player_state + 0x100u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x104u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x108u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x10Cu),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x110u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x114u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x118u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x11Cu),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x120u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x124u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x128u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x12Cu),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x130u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x134u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x138u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x13Cu));
    append_log(line);
    snprintf(line, sizeof(line),
             "Arena owner probe hero11E0: %08X %08X %08X %08X %08X %08X "
             "%08X %08X %08X %08X %08X %08X %08X %08X %08X %08X.\n",
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x11E0u),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x11E4u),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x11E8u),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x11ECu),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x11F0u),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x11F4u),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x11F8u),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x11FCu),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x1200u),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x1204u),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x1208u),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x120Cu),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x1210u),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x1214u),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x1218u),
             (unsigned int)*(volatile uint32_t *)(hero_state + 0x121Cu));
    append_log(line);
}

static void update_arena_local_teleporter(uintptr_t hero) {
    uintptr_t moby_start =
        *(volatile uintptr_t *)(rc3_base + 0x00B8F2A0u);
    uintptr_t moby_end =
        *(volatile uintptr_t *)(rc3_base + 0x00B8F2A4u);
    uintptr_t pad;
    uintptr_t active_pad = 0;
    uint32_t pressed = 0;
    float hero_x;
    float hero_y;
    float hero_z;
    SceCtrlData controller;

    if (!hero || moby_start < 0x80000000u || moby_end <= moby_start ||
        moby_end - moby_start > 0x01000000u)
        return;

    hero_x = *(volatile float *)(hero + 0x10u);
    hero_y = *(volatile float *)(hero + 0x14u);
    hero_z = *(volatile float *)(hero + 0x18u);
    memset(&controller, 0, sizeof(controller));
    if (!arena_vehicle_active() && !arena_turret_active() &&
        !arena_local_ui_blocks_input() &&
        sceCtrlPeekBufferPositive(0, &controller, 1) > 0 &&
        controller.timeStamp != arena_teleport_last_timestamp) {
        pressed =
            controller.buttons & ~arena_teleport_previous_buttons;
        arena_teleport_last_timestamp = controller.timeStamp;
        arena_teleport_previous_buttons = controller.buttons;
    }
    for (pad = moby_start; pad + 0x100u <= moby_end; pad += 0x100u) {
        float dx;
        float dy;
        float dz;

        if (*(volatile int16_t *)(pad + 0xAAu) != 0x10C3)
            continue;
        dx = hero_x - *(volatile float *)(pad + 0x10u);
        dy = hero_y - *(volatile float *)(pad + 0x14u);
        dz = hero_z - *(volatile float *)(pad + 0x18u);
        if (dx * dx + dy * dy <= 36.0f && dz >= -3.0f && dz <= 6.0f) {
            active_pad = pad;
            break;
        }
    }

    if (!active_pad) {
        arena_teleport_latched = 0;
        return;
    }
    if (arena_teleport_latched || !(pressed & SCE_CTRL_TRIANGLE))
        return;

    {
        uintptr_t pvar =
            *(volatile uintptr_t *)(active_pad + 0x68u);
        uint32_t destination_index;
        uintptr_t destination;
        uintptr_t moby_count = (moby_end - moby_start) >> 8;
        char line[192];

        if (!pvar)
            return;
        destination_index = *(volatile uint32_t *)pvar;
        if (destination_index >= moby_count)
            return;
        destination = moby_start + ((uintptr_t)destination_index << 8);
        if (*(volatile int16_t *)(destination + 0xAAu) != 0x10C3)
            return;

        arena_teleport_latched = 1;
        arena_teleport_target[0] =
            *(volatile float *)(destination + 0x10u);
        arena_teleport_target[1] =
            *(volatile float *)(destination + 0x14u);
        arena_teleport_target[2] =
            *(volatile float *)(destination + 0x18u) + 1.5f;
        arena_teleport_target[3] =
            *(volatile float *)(hero + 0x1Cu);
        {
            /* v119: the base teleporter destination sits far below the
             * main floor.  If it is under the level kill plane
             * [0x81B53E6C], every trip re-enters fall/death state 121.
             * Lower the plane (arena only) below the destination. */
            volatile float *kill_z = (volatile float *)(rc3_base + 0x00B53E6Cu);
            if (arena_teleport_target[2] < *kill_z + 10.0f) {
                char kline[160];
                float old_kill = *kill_z;
                *kill_z = arena_teleport_target[2] - 40.0f;
                arena_kill_z_lowered = 1;
                snprintf(kline, sizeof(kline),
                         "Arena teleporter: destination z=%08X below kill plane "
                         "%08X; kill plane lowered to %08X.\n",
                         float_word(arena_teleport_target[2]),
                         float_word(old_kill), float_word(*kill_z));
                append_log(kline);
            }
        }
        __sync_synchronize();
        arena_teleport_pending = 1;
        ++arena_teleport_count;
        snprintf(line, sizeof(line),
                 "Arena teleporter: interaction=%u source=%08X "
                 "destination=%08X index=%u target=%08X,%08X,%08X; "
                 "controller relocation queued.\n",
                 arena_teleport_count, (unsigned int)active_pad,
                 (unsigned int)destination, destination_index,
                 float_word(arena_teleport_target[0]),
                 float_word(arena_teleport_target[1]),
                 float_word(arena_teleport_target[2]));
        append_log(line);
    }
}

static void initialize_arena_rangers(void) {
    uintptr_t moby_start =
        *(volatile uintptr_t *)(rc3_base + 0x00B8F2A0u);
    uintptr_t moby_end =
        *(volatile uintptr_t *)(rc3_base + 0x00B8F2A4u);
    uintptr_t feet;
    unsigned int found = 0;
    unsigned int initialized = 0;
    unsigned int attached = 0;
    char line[192];

    if (arena_ranger_init_done || moby_start < 0x80000000u ||
        moby_end <= moby_start ||
        moby_end - moby_start > 0x01000000u)
        return;

    for (feet = moby_start; feet + 0x100u <= moby_end; feet += 0x100u) {
        uintptr_t pvar;
        uintptr_t torso;

        if (*(volatile int16_t *)(feet + 0xAAu) != 0x109F)
            continue;
        ++found;
        if (*(volatile uint8_t *)(feet + 0x20u) == 0) {
            ((void (*)(uintptr_t))
                ((rc3_base + RANGER_FEET_INIT_OFFSET) | 1u))(feet);
            ++initialized;
        }
        pvar = *(volatile uintptr_t *)(feet + 0x68u);
        torso = pvar ? *(volatile uintptr_t *)(pvar + 0x270u) : 0;
        if (torso >= moby_start &&
            torso < *(volatile uintptr_t *)(rc3_base + 0x00B8F2A4u) &&
            *(volatile int16_t *)(torso + 0xAAu) == 0x109E)
            ++attached;
    }

    if (!found)
        return;
    arena_ranger_init_done = 1;
    snprintf(line, sizeof(line),
             "Arena rangers: feet=%u initialized=%u attached_torsos=%u "
             "moby_end=%08X.\n",
             found, initialized, attached,
             (unsigned int)*(volatile uintptr_t *)
                 (rc3_base + 0x00B8F2A4u));
    append_log(line);
}

/* The retained Vita Hero reaches state 121 after the authored fall/death
 * animation, but the stripped multiplayer coordinator never schedules the
 * reconstruction. PS3 death3487C0 arms owner+32A from40EAF8; the base
 * delay is1.5s, then373C5C requires Cross. Keep the retained death animation
 * while the plugin owns that missing local wait/prompt/relocation sequence. */
/* Retain the stable initial-ground diagnostic used to distinguish early
 * bootstrap placement from solved contact. Respawn now resolves its selected
 * authored cuboid and floor instead of using this diagnostic capture. */
static float arena_start_position[4];
static int arena_start_position_valid;
/* v120: region-aware kill plane.  The level plane (~305.5) is correct for
 * the main floor but the Siege base floor (~155) lies below it. */
static float arena_kill_z_original;
static int arena_kill_z_captured;
static float arena_last_ground_z;
static int arena_kill_z_lowered;

static int arena_respawn_ui_active(void) {
    return arena_match_phase==ARENA_PHASE_RUNNING &&
        arena_respawn_phase!=ARENA_RESPAWN_ALIVE &&
        *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)==arena_target_level &&
        *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)==0 &&
        arena_owner_chain_valid(0,0);
}

static unsigned int arena_respawn_remaining_frames(void) {
    unsigned int now=(unsigned int)arena_game_update_calls;
    return arena_respawn_phase==ARENA_RESPAWN_DEATH_WAIT &&
        now<arena_respawn_deadline_frame?arena_respawn_deadline_frame-now:0u;
}

/* Original Siege selection: PS3 2D6C78/335EC8. Keep the missing local
 * session's selection private; never publish fabricated network ownership. */
static int arena_respawn_points(uintptr_t markers[8],unsigned int cuboid_ids[8]) {
    static const unsigned int nodes[6]={89,91,92,93,90,94};
    static const unsigned int cuboids[8]={3,51,53,55,9,57,1,0};
    uintptr_t start,end,config,cp,table,lights[2];
    unsigned int count,i;
    if(arena_match_phase!=ARENA_PHASE_RUNNING || arena_target_level!=44 ||
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=44 ||
       *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)!=0)
        return 0;
    start=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_BEGIN_OFFSET);
    end=*(volatile uintptr_t *)(rc3_base+MOBY_ARRAY_END_OFFSET);
    if(!arena_siege_pointer(start,0x100u) || end<=start ||
       end-start>0x00400000u || ((end-start)&0xFFu) ||
       end-start<95u*0x100u || !arena_minimap_lights(lights))return 0;
    config=start+22u*0x100u;
    if(*(volatile uint16_t *)(config+0xAAu)!=0x106Au ||
       *(volatile uint8_t *)(config+0x20u)>=0x80u)return 0;
    cp=*(volatile uintptr_t *)(config+0x68u);
    table=*(volatile uintptr_t *)(rc3_base+0x009D49A8u);
    /* Loader8116BB50..6E publishes the true cuboid count beside its table. */
    count=*(volatile unsigned int *)(rc3_base+0x009D49ACu);
    if(!arena_siege_pointer(cp,0x80u) || count<58u || count>4096u ||
       !arena_siege_pointer(table,count*0x80u))return 0;
    for(i=0;i<8u;++i) {
        unsigned int offset=i<6u?0x20u+i*4u:(i-6u)*4u;
        if(*(volatile unsigned int *)(cp+offset)!=cuboids[i])return 0;
        cuboid_ids[i]=cuboids[i];
        if(i<6u) {
            if(*(volatile unsigned int *)(cp+0x60u+i*4u)!=nodes[i])return 0;
            markers[i]=start+nodes[i]*0x100u;
            if(*(volatile uint16_t *)(markers[i]+0xAAu)!=0x1A47u ||
               *(volatile uint8_t *)(markers[i]+0x20u)>=0x80u)return 0;
        } else markers[i]=lights[i-6u];
    }
    return 1;
}

static int arena_respawn_choice(void) {
    unsigned int team=local_team_index&1u;
    if(arena_respawn_selected_node>=0 && arena_respawn_selected_node<6 &&
       arena_node_team((unsigned int)arena_respawn_selected_node)==(int)team) {
        arena_respawn_selected_base=-1;
        return arena_respawn_selected_node;
    }
    arena_respawn_selected_node=-1;
    /* Authored reciprocal base/light slots prove fixed blue/red roles.
     * Config88/8C is stripped runtime state and must not be trusted. */
    arena_respawn_selected_base=(int)team;
    return 6+(int)team;
}

static void arena_respawn_select(uint32_t buttons) {
    uintptr_t markers[8];unsigned int cuboids[8],i,now;
    float x,y,dx=0.0f,dy=0.0f,best=100000.0f;
    int choice,winner,team=(int)(local_team_index&1u);
    if(!arena_respawn_points(markers,cuboids))return;
    choice=arena_respawn_choice();winner=choice;
    if(!arena_minimap_project(markers[choice],&x,&y))return;
    if(buttons&SCE_CTRL_DOWN)dy=1.0f;
    else if(buttons&SCE_CTRL_UP)dy=-1.0f;
    if(buttons&SCE_CTRL_LEFT)dx=-1.0f;
    else if(buttons&SCE_CTRL_RIGHT)dx=1.0f;
    now=(unsigned int)arena_game_update_calls;
    if((dx==0.0f && dy==0.0f) || now<arena_respawn_select_deadline)return;
    if(dx!=0.0f && dy!=0.0f){dx*=0.7071067811865475f;dy*=0.7071067811865475f;}
    {
        float scale=*(volatile float *)(rc3_base+0x008155B4u);
        unsigned int delay=(scale>0.0f && scale<8.0f)?(unsigned int)(12.5f*scale):12u;
        arena_respawn_select_deadline=now+(delay?delay:1u);
    }
    for(i=0;i<8u;++i) {
        float px,py,vx,vy,dist,dot,angle,score;
        if((int)i==choice || (i<6u?arena_node_team(i)!=team:(int)i!=6+team) ||
           !arena_minimap_project(markers[i],&px,&py))continue;
        vx=px-x;vy=py-y;dist=vx*vx+vy*vy;
        if(dist<=0.0000001f)continue;
        dot=(vx*dx+vy*dy)/__builtin_sqrtf(dist);
        if(dot<=0.0f)continue;
        if(dot>1.0f)dot=1.0f;
        /* Original C44340 acos approximation, positive hemisphere only. */
        angle=__builtin_sqrtf(1.0f-dot)*(1.5707287788391113f+
            dot*(-0.2121143937110901f+dot*(0.07426100224256516f-
            dot*0.018729299306869507f)));
        score=dist*100.0f*(1.0f+100.0f*angle);
        if(score<best){best=score;winner=(int)i;}
    }
    if(winner!=choice) {
        arena_respawn_selected_node=winner<6?winner:-1;
        arena_respawn_selected_base=winner>=6?winner-6:-1;
        if(arena_respawn_select_logs<24u) {
            char line[128];++arena_respawn_select_logs;
            snprintf(line,sizeof(line),"Arena spawn choice: node=%d base=%d cuboid=%u.\n",
                arena_respawn_selected_node,arena_respawn_selected_base,cuboids[winner]);
            append_log(line);
        }
    }
}

static int arena_respawn_prepare(uintptr_t hero) {
    typedef int (*RayFn)(float *,float *,int,uintptr_t,int);
    uintptr_t markers[8],cuboid,hit=rc3_base+0x00B53E80u;
    unsigned int ids[8],i;int choice=-1,reason=0,ray=-1;
    static unsigned int failure_logs;
    float from[4] __attribute__((aligned(16)))={0};
    float to[4] __attribute__((aligned(16)))={0};
    float normal[3]={0},length=0.0f,normal_scale=0.0f;
    arena_respawn_orientation_valid=0;
    if(!arena_respawn_points(markers,ids)){reason=1;goto failed;}
    choice=arena_respawn_choice();
    cuboid=*(volatile uintptr_t *)(rc3_base+0x009D49A8u)+ids[choice]*0x80u;
    for(i=0;i<4u;++i) {
        float pos=*(volatile float *)(cuboid+0x30u+i*4u);
        float ori=*(volatile float *)(cuboid+0x70u+i*4u);
        if(!(pos>-4096.0f && pos<4096.0f && ori>-100.0f && ori<100.0f)){reason=2;goto failed;}
        arena_teleport_target[i]=from[i]=to[i]=pos;
        arena_respawn_orientation[i]=ori;
    }
    /* PS3 336E54: chosen cuboid's up axis, +2 to -30, mask32, ignore
     * own Hero. Place on hit+normal*.075 before the native ground rebuild. */
    for(i=0;i<3u;++i) {
        float axis=*(volatile float *)(cuboid+0x20u+i*4u);
        if(!(axis>-2.0f && axis<2.0f)){reason=3;goto failed;}
        from[i]+=axis*2.0f;to[i]-=axis*30.0f;
    }
    ray=((RayFn)((rc3_base+0x00086A38u)|1u))(from,to,0x32,hero,0);
    if(!ray){reason=4;goto failed;}
    for(i=0;i<3u;++i) {
        float value=*(volatile float *)(hit+0x20u+i*4u);
        normal[i]=*(volatile float *)(hit+0x40u+i*4u);
        if(!(value>-4096.0f && value<4096.0f) ||
           (float_word(normal[i])&0x7F800000u)==0x7F800000u){reason=5;goto failed;}
        if(__builtin_fabsf(normal[i])>normal_scale)
            normal_scale=__builtin_fabsf(normal[i]);
    }
    /* PS3 336F84..337024 normalizes the returned surface normal, which
     * need not be unit length. Native terrain returned Z=4CB06000 here.
     * Divide by its largest component first: squared length stays <=3
     * even for finite values near FLT_MAX. Never square the raw vector.
     * Original zero-normal branch adds zero clearance, not a guessed up. */
    if(normal_scale>0.0f) {
        for(i=0;i<3u;++i) {
            normal[i]/=normal_scale;
            length+=normal[i]*normal[i];
        }
        if(!(length>0.0f && length<=3.0f)){reason=6;goto failed;}
        length=__builtin_sqrtf(length);
        for(i=0;i<3u;++i)normal[i]*=0.075f/length;
    }
    for(i=0;i<3u;++i)arena_teleport_target[i]=
        *(volatile float *)(hit+0x20u+i*4u)+normal[i];
    arena_respawn_orientation_valid=1;
    {
        char line[256];
        snprintf(line,sizeof(line),
            "Arena spawn resolve: node=%d base=%d cuboid=%u XYZ=%08X,%08X,%08X normal_scale=%08X clearance=%08X,%08X,%08X.\n",
            arena_respawn_selected_node,arena_respawn_selected_base,ids[choice],
            float_word(arena_teleport_target[0]),float_word(arena_teleport_target[1]),
            float_word(arena_teleport_target[2]),float_word(normal_scale),
            float_word(normal[0]),float_word(normal[1]),float_word(normal[2]));
        append_log(line);
    }
    return 1;
failed:
    /* One report per refused Cross, bounded over this plugin lifetime.
     * A missed ray leaves global hit data stale; report it only on success. */
    if(failure_logs<16u) {
        char line[384];++failure_logs;
        snprintf(line,sizeof(line),
            "Arena spawn reject: reason=%d choice=%d cuboid=%d ray=%d "
            "from=%08X,%08X,%08X to=%08X,%08X,%08X "
            "hit=%08X,%08X,%08X normal=%08X,%08X,%08X len2=%08X.\n",
            reason,choice,choice>=0?(int)ids[choice]:-1,ray,
            float_word(from[0]),float_word(from[1]),float_word(from[2]),
            float_word(to[0]),float_word(to[1]),float_word(to[2]),
            ray>0?*(volatile uint32_t *)(hit+0x20u):0u,
            ray>0?*(volatile uint32_t *)(hit+0x24u):0u,
            ray>0?*(volatile uint32_t *)(hit+0x28u):0u,
            ray>0?*(volatile uint32_t *)(hit+0x40u):0u,
            ray>0?*(volatile uint32_t *)(hit+0x44u):0u,
            ray>0?*(volatile uint32_t *)(hit+0x48u):0u,float_word(length));
        append_log(line);
    }
    return 0;
}

/* Retained lethal-ground state57: ctor811422BA -> category20, updater
 * 811494FE. State121 is the independently verified fall path. Do not infer
 * a death transition from HP alone or absorb unreviewed death variants. */
static int arena_respawn_native_death_state(unsigned int state, int category) {
    return state == 121u || (state == 57u && category == 20);
}

static int arena_respawn_death_active(unsigned int state) {
    return arena_respawn_native_death_state(state,
        *(volatile int *)(rc3_base+0x00A0F47Cu)) &&
        (state == 121u || *(volatile int *)(rc3_base+0x00A0F700u) <= 0);
}

static void update_arena_respawn(uintptr_t hero) {
    unsigned int state;
    SceCtrlData pad;
    uint32_t pressed=0;

    if (!hero || arena_match_phase != ARENA_PHASE_RUNNING ||
        *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)!=0 ||
        !arena_owner_chain_valid(0,0))
        return;
    state = *(volatile uint8_t *)(rc3_base + 0x00A0F474u);
    memset(&pad,0,sizeof(pad));
    if(sceCtrlPeekBufferPositive(0,&pad,1)>0) {
        pressed=pad.buttons&~arena_respawn_previous_buttons;
        arena_respawn_previous_buttons=pad.buttons;
        if(!(pad.buttons&SCE_CTRL_CROSS))arena_respawn_input_quarantine=0;
    }
    /* This counter belongs to the campaign state121 checkpoint branch
     * 8114CE3E. Cap only while the validated MP coordinator owns death;
     * animation/physics keep running, and no campaign caller is patched. */
    if(state==121u) {
        int limit=((int (*)(int))((rc3_base+0x00689AECu)|1u))(120)-2;
        volatile int *counter=(volatile int *)(rc3_base+0x00A0CEB0u+0x1B8u);
        if(limit>0 && *counter>limit)*counter=limit;
    }
    {
        volatile float *kill_z = (volatile float *)(rc3_base + 0x00B53E6Cu);
        if (!arena_kill_z_captured) {
            arena_kill_z_original = *kill_z;
            arena_kill_z_captured = 1;
            arena_kill_z_lowered = 0;
        }
        /* Grounded locomotion states: idle, walk/run.  Skip while a
         * teleport is queued so the pre-lowered plane survives the trip. */
        if (!arena_teleport_pending &&
            (state == 0u || state == 1u || state == 2u)) {
            float z = *(volatile float *)(hero + 0x18u);
            arena_last_ground_z = z;
            if (z < arena_kill_z_original + 10.0f) {
                float want = z - 40.0f;
                if (!arena_kill_z_lowered || *kill_z > want) {
                    char line[160];
                    *kill_z = want;
                    arena_kill_z_lowered = 1;
                    snprintf(line, sizeof(line),
                             "Arena kill plane: grounded in low region z=%08X; "
                             "plane %08X.\n", float_word(z), float_word(want));
                    append_log(line);
                }
            } else if (arena_kill_z_lowered || *kill_z != arena_kill_z_original) {
                char line[128];
                *kill_z = arena_kill_z_original;
                arena_kill_z_lowered = 0;
                snprintf(line, sizeof(line),
                         "Arena kill plane: back on main level; plane restored "
                         "to %08X.\n", float_word(arena_kill_z_original));
                append_log(line);
            }
        }
    }
    if (!arena_start_position_valid) {
        /* Native81107022 increments36E until a supported ground contact
         * resets it at811076E4. State0 alone also occurs during spawn fall. */
        uintptr_t fixed=rc3_base+0x00A0CEB0u;
        float z=*(volatile float *)(fixed+0x88u);
        int stable=state==0u && arena_respawn_phase==ARENA_RESPAWN_ALIVE &&
            !arena_teleport_pending &&
            *(volatile int16_t *)(fixed+0x36Eu)==0 &&
            *(volatile int *)(rc3_base+0x00A0F700u)>0;
        unsigned int k;
        for(k=0;k<3u;++k) {
            float value=*(volatile float *)(fixed+0x80u+k*4u);
            float delta=value-arena_start_ground_candidate[k];
            if(!(value>-4096.0f && value<4096.0f) ||
               (arena_start_ground_frames && !(delta>-.002f && delta<.002f)))stable=0;
            arena_start_ground_candidate[k]=value;
        }
        if(stable)++arena_start_ground_frames;
        else arena_start_ground_frames=0;
        if(arena_start_ground_frames>=8u &&
           z>(arena_kill_z_captured?arena_kill_z_original:
               *(volatile float *)(rc3_base+0x00B53E6Cu))+2.0f) {
            char line[192];
            for(k=0;k<3u;++k)arena_start_position[k]=arena_start_ground_candidate[k];
            arena_start_position[3]=*(volatile float *)(fixed+0x8Cu);
            arena_start_position_valid=1;
            snprintf(line,sizeof(line),
                "Arena respawn: native ground contact stable8 captured %08X,%08X,%08X.\n",
                float_word(arena_start_position[0]),float_word(arena_start_position[1]),
                float_word(arena_start_position[2]));
            append_log(line);
        }
    }
    if (arena_respawn_phase == ARENA_RESPAWN_RECOVERING) {
        ++arena_respawn_recovery_frames;
        if(arena_respawn_recovery_frames==30u) {
            char line[176];
            snprintf(line,sizeof(line),
                "Arena recovery frame30: state=%u contact=%d Z=%08X up=%08X,%08X,%08X.\n",
                state,*(volatile int16_t *)(rc3_base+0x00A0CEB0u+0x36Eu),
                *(volatile uint32_t *)(hero+0x18u),
                *(volatile uint32_t *)(hero+0xE0u),*(volatile uint32_t *)(hero+0xE4u),
                *(volatile uint32_t *)(hero+0xE8u));
            append_log(line);
        }
        if(arena_respawn_death_active(state)) {
            *(volatile int *)(rc3_base+0x00A0F700u)=0;
            arena_respawn_phase=ARENA_RESPAWN_DEATH_WAIT;
            arena_respawn_deadline_frame=(unsigned int)arena_game_update_calls+
                arena_respawn_duration_frames;
            append_log("Arena respawn: death returned before supported contact; countdown rearmed.\n");
            return;
        }
        /* State0 alone does not prove successful placement. Native support
         * acceptance811076E4 clears this counter; never manufacture contact. */
        if(*(volatile int16_t *)(rc3_base+0x00A0CEB0u+0x36Eu)!=0)return;
        if (!arena_respawn_death_active(state)) {
            char line[128];
            snprintf(line, sizeof(line),
                     "Arena respawn: cycle %u recovered in Hero state %u.\n",
                     arena_respawn_count, state);
            append_log(line);
            /* The completed death/relocation cycle, not a weapon switch,
             * grants the retail MP spawn supply once. Keep held selection. */
            if (arena_native_gun_loaded())
                refill_arena_native_gun("respawn");
            arena_respawn_phase = ARENA_RESPAWN_ALIVE;
        }
        return;
    }
    if (arena_respawn_phase == ARENA_RESPAWN_ALIVE) {
        if (!arena_respawn_death_active(state))
            return;
        /* This is an accepted real native fall/death, not a damage
         * simulation. The retained campaign state121 leaves HP positive;
         * publish the local MP death once so the original health widgets
         * agree with the coordinator. PS3 HUD2D4750 reads actual HP, while
         * damage348828 clamps it to zero; PS3 death348648 alone does not. */
        *(volatile int *)(rc3_base+0x00A0F700u)=0;
        arena_respawn_phase = ARENA_RESPAWN_DEATH_WAIT;
        arena_respawn_duration_frames=(unsigned int)
            ((int (*)(int))((rc3_base+0x00689AECu)|1u))(90);
        if(!arena_respawn_duration_frames)arena_respawn_duration_frames=90u;
        arena_respawn_deadline_frame =
            (unsigned int)arena_game_update_calls + arena_respawn_duration_frames;
        {
            char line[176];
            snprintf(line,sizeof(line),
                "Arena respawn: native death state%u accepted; HP0; "
                "native-scaled1.5s countdown armed; Cross required afterward.\n",state);
            append_log(line);
        }
        return;
    }
    if (arena_respawn_phase == ARENA_RESPAWN_DEATH_WAIT) {
        if (!arena_respawn_death_active(state)) {
            arena_respawn_phase = ARENA_RESPAWN_ALIVE;
            append_log("Arena respawn: native Hero recovered before deadline; "
                       "plugin relocation cancelled.\n");
            return;
        }
        if(arena_pause_blocks_input() || arena_weapon_select_blocks_input())return;
        arena_respawn_select(pad.buttons);
        if(arena_respawn_remaining_frames() || !(pressed&SCE_CTRL_CROSS))return;
        if(!arena_respawn_prepare(hero)) {
            append_log("Arena respawn: selected authored spawn/floor validation failed; no relocation.\n");
            return;
        }
        __sync_synchronize();
        arena_teleport_pending = 1;
        arena_respawn_input_quarantine = 1;
        arena_respawn_phase = ARENA_RESPAWN_RELOCATE;
        append_log("Arena respawn: authored team spawn queued at controller "
                   "boundary.\n");
    }
}

static void general_game_update_hook(int view) {
    typedef void (*GeneralGameUpdateFn)(int view);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)general_game_update_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    GeneralGameUpdateFn function =
        (GeneralGameUpdateFn)(next ? next->func : current->old);
    int verbose = arena_game_update_calls < 6;
    uintptr_t slot = rc3_base + 0x009D4B80u;
    uintptr_t hero = *(volatile uintptr_t *)(slot + 0x240u);
    char line[224];

    if (verbose) {
        snprintf(line, sizeof(line),
                 "Arena game update: enter call=%d view=%d views=%d "
                 "scheduler=%08X game_state=%d hero=%08X "
                 "pos=%08X,%08X,%08X.\n",
                 arena_game_update_calls, view,
                 *(volatile int *)(rc3_base + 0x0081558Cu),
                 (unsigned int)*(volatile uintptr_t *)(rc3_base + 0x009A2084u),
                 *(volatile int *)(rc3_base + 0x00B539F4u),
                 (unsigned int)hero,
                 hero ? (unsigned int)*(volatile uint32_t *)(hero + 0x10u) : 0u,
                 hero ? (unsigned int)*(volatile uint32_t *)(hero + 0x14u) : 0u,
                 hero ? (unsigned int)*(volatile uint32_t *)(hero + 0x18u) : 0u);
        append_log(line);
    }
    function(view);
    if (view == 0) {
        ArenaCircleFallback circle={0};
        uintptr_t context;
        uintptr_t record;
        uintptr_t player_state;
        int hero_frame_ready;

        context = *(volatile uintptr_t *)(rc3_data_base +
                                          MAIN_CONTEXT_PTR_DATA_OFFSET);
        hero = *(volatile uintptr_t *)(slot + 0x240u);
        record = *(volatile uintptr_t *)(slot + 0x50u);
        player_state =
            record ? *(volatile uintptr_t *)(record + 0x70u) : 0;
        if (arena_match_phase == ARENA_PHASE_FRONTEND &&
            *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) ==
                arena_target_level &&
            context && *(volatile uint8_t *)(context + 0xC8u) == 1u &&
            *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET) == 1) {
            arena_match_phase = ARENA_PHASE_LEVEL_READY;
            append_log("Arena phase: LEVEL_READY.\n");
        }
        if (arena_match_phase == ARENA_PHASE_LEVEL_READY &&
            arena_post_slot_hero_positioned &&
            arena_owner_chain_valid(0, 0)) {
            arena_match_phase = ARENA_PHASE_OWNER_BOUND;
            append_log("Arena phase: OWNER_BOUND pointer contract verified.\n");
        }
        if (arena_match_phase == ARENA_PHASE_OWNER_BOUND)
            arena_preflight_retail_wrench();
        if ((arena_match_phase == ARENA_PHASE_OWNER_BOUND ||
             arena_match_phase == ARENA_PHASE_RUNNING) &&
            arena_owner_chain_valid(0, 0))
            arena_music_frame_service();
        hero_frame_ready =
            (arena_match_phase == ARENA_PHASE_OWNER_BOUND ||
             arena_match_phase == ARENA_PHASE_RUNNING) &&
            *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) ==
                arena_target_level &&
            context && *(volatile uint8_t *)(context + 0xC8u) &&
            *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET) == 1 &&
            player_state &&
            *(volatile uintptr_t *)(player_state + 0x140u) == hero &&
            *(volatile uintptr_t *)(rc3_base + 0x00A0F470u) == hero;
        /* Native crank mode5 owns the active camera record while the cached
         * original player state still owns Hero. Never rebind that camera. */
        if(!hero_frame_ready && arena_nodes_owner_valid(&player_state,&hero))
            hero_frame_ready=1;
        if(!hero_frame_ready && arena_turret_owner_valid(&player_state,&hero))
            hero_frame_ready=1;
        if (!hero_frame_ready && arena_game_update_calls < 6) {
            char gate_line[256];
            snprintf(gate_line, sizeof(gate_line),
                     "Arena Hero gate: phase=%d level=%d mp=%u players=%d "
                     "presentation=%d state=%08X state140=%08X hero=%08X "
                     "global=%08X.\n",
                     arena_match_phase,
                     *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET),
                     context ? (unsigned int)*(volatile uint8_t *)(context + 0xC8u) : 0u,
                     *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET),
                     *(volatile int *)(rc3_base + PRESENTATION_CURRENT_OFFSET),
                     (unsigned int)player_state,
                     player_state ?
                         (unsigned int)*(volatile uintptr_t *)(player_state + 0x140u) : 0u,
                     (unsigned int)hero,
                     (unsigned int)*(volatile uintptr_t *)(rc3_base + 0x00A0F470u));
            append_log(gate_line);
        }
        if (hero_frame_ready) {
            if (!arena_pack_state_audit_logged) {
                uintptr_t fixed_state = rc3_base + 0x00A0CEB0u;
                snprintf(line, sizeof(line),
                         "Arena Hero pack/loadout audit: pack=%08X "
                         "companion=%08X pack_state=%08X pack_id=%08X "
                         "selected=%08X held=%08X held_state=%08X "
                         "held_id=%08X.\n",
                         (unsigned int)*(volatile uintptr_t *)
                             (rc3_base + 0x00A0E1A0u),
                         (unsigned int)*(volatile uintptr_t *)
                             (rc3_base + 0x00A0E1A4u),
                         (unsigned int)*(volatile uint32_t *)
                             (rc3_base + 0x00A0E1C4u),
                         (unsigned int)*(volatile uint32_t *)
                             (rc3_base + 0x00A0E1C8u),
                         (unsigned int)*(volatile uint32_t *)
                             (rc3_base + 0x00A0F4C4u),
                         (unsigned int)*(volatile uintptr_t *)
                             (fixed_state + 0x1200u),
                         (unsigned int)*(volatile uint32_t *)
                             (rc3_base + 0x00A0E0D4u),
                         (unsigned int)*(volatile uint32_t *)
                             (rc3_base + 0x00A0E0D8u));
                append_log(line);
                arena_pack_state_audit_logged = 1;
            }
            log_arena_system_bindings();
            initialize_arena_rangers();
            poll_arena_weapon_diagnostic(hero,&circle);
            update_arena_local_teleporter(hero);
            update_arena_respawn(hero);
        }
        if (hero_frame_ready && arena_native_view_reseed_pending) {
            append_log("Arena camera: ignored legacy Hero-to-view reseed; "
                       "native controller owns view coordinates.\n");
            arena_native_view_reseed_pending = 0;
        }
        if (hero_frame_ready && !arena_free_camera_enabled) {
            int node_owned_frame;
            if (arena_hero_frame_calls < 6)
                append_log("Arena Hero owner: entering guarded native frame.\n");
            arena_hero_frame_active = 1;
            arena_traversal_before(rc3_base+0x009D6710u);
            node_owned_frame=arena_nodes_owner_valid(0,0);
            __sync_synchronize();
            ((void (*)(void))((rc3_base + HERO_FRAME_OWNER_OFFSET) | 1u))();
            arena_nodes_after_hero(node_owned_frame);
            __sync_synchronize();
            arena_circle_fallback_after_hero(&circle);
            arena_traversal_after();
            arena_hero_frame_active = 0;
            if (arena_hero_frame_calls < 6)
                append_log("Arena Hero owner: guarded native frame returned.\n");
            ++arena_hero_frame_calls;
            {
                /* State 21/19 (0x8114A16C/0x8114A270) queue a seek to
                 * sub-sequence C24=0x1A via C28 when the thrown wrench has
                 * not returned; 0x81119880 consumes it at the start of the
                 * next frame (0x81124182) and faults at 0x81119AA0 when the
                 * MP skin's current anim has no such sub-record.  Drop the
                 * seek in that case. */
                uintptr_t fixed_state = rc3_base + 0x00A0CEB0u;
                volatile int *seek =
                    (volatile int *)(fixed_state + 0xC28u);
                if (*seek != 0) {
                    uintptr_t cls = *(volatile uintptr_t *)(hero + 0x24u);
                    unsigned int anim = *(volatile uint8_t *)(hero + 0x43u);
                    unsigned int sub = (unsigned int)*(volatile uint8_t *)
                        (fixed_state + 0xC24u);
                    uintptr_t group = arena_plausible_pointer(cls) ?
                        *(volatile uintptr_t *)(cls + 0x48u + anim * 4u) : 0;
                    uintptr_t record = arena_plausible_pointer(group) ?
                        *(volatile uintptr_t *)(group + 0x1Cu + sub * 4u) : 0;
                    if (!arena_plausible_pointer(record)) {
                        *seek = 0;
                        if (arena_anim_seek_guard_logged < 8) {
                            char seek_line[160];
                            ++arena_anim_seek_guard_logged;
                            snprintf(seek_line, sizeof(seek_line),
                                     "Arena anim seek guard: dropped "
                                     "state=%d anim=%02X sub=%u group=%08X "
                                     "record=%08X.\n",
                                     *(volatile int *)(rc3_base + 0x00A0F474u),
                                     anim, sub, (unsigned int)group,
                                     (unsigned int)record);
                            append_log(seek_line);
                        }
                    }
                }
            }
            if (*(volatile int *)(rc3_base + 0x00A0F474u) == 21) {
                /* Crouch-wrench state 21 was blocked before v107; keep a
                 * watchdog so a stuck combo cannot freeze the hero. */
                if (++arena_crouch_throw_frames == 300u) {
                    append_log("Arena Hero: state 21 watchdog forced idle.\n");
                    ((void (*)(int, int))
                        ((rc3_base + 0x00141DA6u) | 1u))(0, 1);
                }
            } else {
                arena_crouch_throw_frames = 0;
            }
            install_arena_trail_patch();
            update_arena_hero_layers(hero);
            if (arena_anim_preview_pending && arena_anim_preview >= 0) {
                arena_anim_preview_pending = 0;
                ((void (*)(int, int, float))
                    ((rc3_base + HERO_ANIMATION_SET_OFFSET) | 1u))(
                        arena_anim_preview, 0, -2.0f);
            } else if (!arena_wrench_selected && arena_anim_preview < 0 &&
                       *(volatile uint8_t *)(hero + 0x43u) ==
                           ARENA_WRENCH_IDLE_ANIM) {
                /* Wrench put away while idling: return to the gun idle. */
                ((void (*)(int, int, float))
                    ((rc3_base + HERO_ANIMATION_SET_OFFSET) | 1u))(
                        0, 0, -2.0f);
            }
            {
                uintptr_t held = *(volatile uintptr_t *)
                    (rc3_base + 0x00A0E0B0u);
                if (held && *(volatile int16_t *)(held + 0xAAu) == 0x0047)
                    ensure_arena_wrench_visual(hero, held);
                update_arena_native_gun_visual(hero);
            }
            if (arena_match_phase == ARENA_PHASE_OWNER_BOUND) {
                uintptr_t fixed_state = rc3_base + 0x00A0CEB0u;
                uintptr_t weapon =
                    *(volatile uintptr_t *)(fixed_state + 0x1200u);
                if (weapon &&
                    *(volatile int16_t *)(weapon + 0xAAu) == 0x0047 &&
                    *(volatile uintptr_t *)(weapon + 0x24u) != 0 &&
                    *(volatile uintptr_t *)(weapon + 0x78u) != 0 &&
                    arena_owner_chain_valid(0, 0)) {
                    char phase_line[224];
                    arena_match_phase = ARENA_PHASE_RUNNING;
                    snprintf(phase_line, sizeof(phase_line),
                             "Arena phase: RUNNING weapon=%08X class=%04X "
                             "data=%08X owner=%08X parent=%08X update=%08X.\n",
                             (unsigned int)weapon,
                             (unsigned int)(uint16_t)
                                 *(volatile int16_t *)(weapon + 0xAAu),
                             (unsigned int)*(volatile uintptr_t *)
                                 (weapon + 0x24u),
                             (unsigned int)*(volatile uintptr_t *)
                                 (weapon + 0x90u),
                             (unsigned int)*(volatile uintptr_t *)
                                 (weapon + 0xB8u),
                             (unsigned int)*(volatile uintptr_t *)
                                 (weapon + 0x78u));
                    append_log(phase_line);
                }
            }
        } else if (hero_frame_ready) {
            ((void (*)(uintptr_t))
                ((rc3_base + 0x000B4C28u) | 1u))(hero);
            ((void (*)(uintptr_t))
                ((rc3_base + 0x000B683Au) | 1u))(hero);
        }
    }
    if(!arena_free_camera_enabled) arena_vehicles_service();
    if(!arena_free_camera_enabled) arena_turrets_service();
    log_arena_hull_draw_traces();
    if (verbose)
        append_log("Arena game update: returned.\n");
    ++arena_game_update_calls;
}

/* The campaign checkpoint request latches F4A2 and writes campaign death
 * counters (8111252C..126BA). The level loop then skips its own clock
 * advancement at 8117007C; no same-world MP respawn clears that latch.
 * Native falling-floor admission at 81115DC0 bypasses the state121 timer
 * cap. Keep the accepted MP death with our existing native-state/countdown
 * coordinator, rather than requesting a campaign world reload. */
/* Only the synchronous native Hero invocation owns these fixed fields.
 * A modal neither creates ownership nor stops its live physics: passive MP
 * surface policy still applies to the same validated Hero while paused. */
static int arena_surface_policy_owner(uintptr_t *hero_out) {
    uintptr_t context,hero=0;
    if(!rc3_base || !rc3_data_base || !arena_hero_frame_active ||
       arena_match_phase!=ARENA_PHASE_RUNNING || arena_target_level!=44 ||
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)!=44 ||
       *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)!=0 ||
       *(volatile int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)!=1 ||
       arena_vehicle_active() || arena_turret_active())return 0;
    context=*(volatile uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET);
    if(!arena_plausible_pointer(context) || context>0x9FFFFF37u ||
       *(volatile uint8_t *)(context+0xC8u)!=1u ||
       !arena_owner_chain_valid(0,&hero) || !arena_plausible_pointer(hero) ||
       hero>0x9FFFFEFFu || hero!=arena_sample_hero ||
       hero!=*(volatile uintptr_t *)(rc3_base+0x00A0F470u))return 0;
    if(hero_out)*hero_out=hero;
    return 1;
}

static void hero_surface_policy_hook(void) {
    typedef void (*SurfacePolicyFn)(void);
    struct _tai_hook_user *current=(struct _tai_hook_user *)hero_surface_policy_ref;
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    SurfacePolicyFn function=(SurfacePolicyFn)(next?next->func:current->old);
    uintptr_t hero=0;
    if(arena_surface_policy_owner(&hero) &&
       *(volatile int16_t *)(rc3_base+0x00A0E320u)==1) {
        volatile int16_t *material=(volatile int16_t *)(rc3_base+0x00A0E320u);
        /* PS3 MP34C9C0 has no material1 campaign damage/reaction. Native
         * -1 takes81111F68's early return after the normal flags reset;
         * there are no nested callbacks on this path. Restore immediately,
         * before the next native ground query. All other materials forward. */
        *material=-1;
        function();
        *material=1;
        if(hero_surface_policy_logs<4u) {
            ++hero_surface_policy_logs;
            append_log("Arena MP surface policy: ignored campaign material1 reaction; classification restored.\n");
        }
        return;
    }
    function();
}

static int arena_death126_normalize_ready(int state,int restart) {
    uintptr_t hero=0,descriptor,group,record;
    unsigned int count;
    if(state!=126 || restart!=1 || !arena_surface_policy_owner(&hero) ||
       *(volatile int *)(rc3_base+0x00A0F700u)!=0)return 0;
    descriptor=*(volatile uintptr_t *)(hero+0x24u);
    if(!arena_plausible_pointer(descriptor) || descriptor>0x9FFFFE57u)return 0;
    count=*(volatile uint8_t *)(descriptor+0xCu);
    /* Native81144A3E/81112234 read +1A8 as animation88 without a count
     * check. MP171C has69 channels; that word is unrelated model data.
     * Select the proven MP death57/channel34 before the126 constructor. */
    if(count<=0x34u || count>0x58u)return 0;
    group=*(volatile uintptr_t *)(descriptor+0x48u+0x34u*4u);
    if(!arena_plausible_pointer(group) || group>0x9FFFFFDFu ||
       !*(volatile uint8_t *)(group+0x10u))return 0;
    record=*(volatile uintptr_t *)(group+0x1Cu);
    return arena_plausible_pointer(record) && record<=0x9FFFFFDFu;
}

static void hero_checkpoint_request_hook(void) {
    typedef void (*CheckpointRequestFn)(void);
    struct _tai_hook_user *current=(struct _tai_hook_user *)hero_checkpoint_request_ref;
    struct _tai_hook_user *next=(struct _tai_hook_user *)current->next;
    CheckpointRequestFn function=(CheckpointRequestFn)(next?next->func:current->old);
    uintptr_t context,hero=0;
    float native_z;
    if(rc3_base && rc3_data_base && arena_hero_frame_active &&
       arena_match_phase==ARENA_PHASE_RUNNING && arena_target_level==44 &&
       *(volatile int *)(rc3_base+CURRENT_LEVEL_OFFSET)==44 &&
       *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)==0 &&
       *(volatile int *)(rc3_base+ACTIVE_PLAYER_COUNT_OFFSET)==1) {
        context=*(volatile uintptr_t *)(rc3_data_base+MAIN_CONTEXT_PTR_DATA_OFFSET);
        native_z=*(volatile float *)(rc3_base+0x00A0CEB0u+0x88u);
        if(arena_plausible_pointer(context) && context<=0x9FFFFF37u &&
           *(volatile uint8_t *)(context+0xC8u)==1u &&
           arena_owner_chain_valid(0,&hero) && hero==arena_sample_hero &&
           (*(volatile int *)(rc3_base+0x00A0F700u)<=0 ||
            *(volatile int *)(rc3_base+0x00A0F474u)==121 ||
            /* 81115190/AA saves exactly1.0; 81115DB2..DC0 requests
             * checkpoint below it, even before state121/HP0 appears. */
            ((float_word(native_z)&0x7F800000u)!=0x7F800000u && native_z<1.0f))) {
            if(hero_checkpoint_request_logs<8u) {
                char line[224];++hero_checkpoint_request_logs;
                snprintf(line,sizeof(line),
                    "Arena death checkpoint: suppressed campaign reload; Hero%08X state%d HP%d frame%u clockGate=%u/%u.\n",
                    (unsigned int)hero,*(volatile int *)(rc3_base+0x00A0F474u),
                    *(volatile int *)(rc3_base+0x00A0F700u),
                    *(volatile unsigned int *)(rc3_base+ARENA_GAME_FRAME_OFFSET),
                    *(volatile uint8_t *)(rc3_base+0x00A0F4A2u),
                    *(volatile unsigned int *)(rc3_base+0x00B53A08u));
                append_log(line);
            }
            return;
        }
    }
    function();
}

static void hero_auxiliary_update_hook(void) {
    typedef void (*HeroAuxiliaryUpdateFn)(void);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)hero_auxiliary_update_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    HeroAuxiliaryUpdateFn function =
        (HeroAuxiliaryUpdateFn)(next ? next->func : current->old);

    if (arena_hero_frame_active) {
        if (!arena_hero_auxiliary_skip_logged) {
            append_log("Arena Hero owner: running retained retail slot-9 "
                       "weapon stage 0x8111FE72 with class 0x0047; unsafe "
                       "remainder of 0x8112068C remains suppressed.\n");
            arena_hero_auxiliary_skip_logged = 1;
        }
        if (arena_wrench_class_ready &&
            arena_match_phase != ARENA_PHASE_ENDING) {
            ((void (*)(void))
                ((rc3_base + HERO_WEAPON_UPDATE_OFFSET) | 1u))();
            arena_traversal_weapon_stage();
        }
        return;
    }
    function();
}

/* Keep malformed stripped-support Mobys from reaching the retained attach
 * routine, while allowing the now-preloaded retail 0x0047 wrench to follow
 * its unmodified native attachment path. */
static void native_weapon_attach_hook(uintptr_t object, int a1, int a2,
                                      int a3) {
    typedef void (*NativeWeaponAttachFn)(uintptr_t, int, int, int);
    typedef void (*GenericChildMobyInitFn)(uintptr_t, uintptr_t);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)native_weapon_attach_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    NativeWeaponAttachFn function =
        (NativeWeaponAttachFn)(next ? next->func : current->old);
    uintptr_t hero = *(volatile uintptr_t *)(rc3_base + 0x00A0F470u);
    uintptr_t context =
        *(volatile uintptr_t *)(rc3_data_base + MAIN_CONTEXT_PTR_DATA_OFFSET);
    int arena_active =
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) ==
            arena_target_level &&
        context && *(volatile uint8_t *)(context + 0xC8u) &&
        *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET) == 1;
    uintptr_t before_model = object
        ? *(volatile uintptr_t *)(object + 0x24u) : 0;
    int16_t before_class = object
        ? *(volatile int16_t *)(object + 0xAAu) : -1;
    uint8_t class_index = object
        ? *(volatile uint8_t *)(object + 0x62u) : 0xFFu;
    uint8_t wrench_index =
        *(volatile uint8_t *)(rc3_base + 0x00B8AF90u + 0x0047u);
    char line[256];

    if (arena_active && object && before_class == 0x0047 &&
        !arena_native_wrench_attach_logged) {
        arena_native_wrench_attach_logged = 1;
        snprintf(line, sizeof(line),
                 "Arena Hero weapon attach: native wrench=%08X index=%02X "
                 "class_data=%08X model=%08X parent=%08X pvar=%08X "
                 "next=%08X flags=%04X mask=%04X args=%d,%d,%d.\n",
                 (unsigned int)object, class_index,
                 (unsigned int)before_model,
                 (unsigned int)*(volatile uintptr_t *)(object + 0x98u),
                 (unsigned int)*(volatile uintptr_t *)(object + 0xB8u),
                 (unsigned int)*(volatile uintptr_t *)(object + 0x68u),
                 (unsigned int)*(volatile uintptr_t *)(object + 0x28u),
                 (unsigned int)*(volatile uint16_t *)(object + 0x34u),
                 (unsigned int)*(volatile uint16_t *)(object + 0x36u),
                 a1, a2, a3);
        append_log(line);
    }

    if (arena_active && object && hero && !before_model &&
        class_index == wrench_index && wrench_index != 0xFFu) {
        GenericChildMobyInitFn initialize_child =
            (GenericChildMobyInitFn)((rc3_base +
                                      GENERIC_CHILD_MOBY_INIT_OFFSET) | 1u);
        initialize_child(object, hero);
        __sync_synchronize();
        snprintf(line, sizeof(line),
                 "Arena Hero weapon attach: call=%u object=%08X index=%02X "
                 "class=%04X->%04X model=%08X->%08X parent=%08X.\n",
                 arena_native_weapon_attach_calls,
                 (unsigned int)object, class_index,
                 (unsigned int)(uint16_t)before_class,
                 (unsigned int)(uint16_t)
                     *(volatile int16_t *)(object + 0xAAu),
                 (unsigned int)before_model,
                 (unsigned int)
                     *(volatile uintptr_t *)(object + 0x24u),
                 (unsigned int)
                     *(volatile uintptr_t *)(object + 0xB8u));
        append_log(line);
    }
    if (arena_active && object && before_class == 0x0047)
        log_arena_player_owner_probe(object);
    ++arena_native_weapon_attach_calls;

    if (arena_active && object && before_class != 0x0047 &&
        !*(volatile uintptr_t *)(object + 0x24u)) {
        if (arena_native_weapon_attach_calls <= 32u) {
            snprintf(line, sizeof(line),
                     "Arena Hero weapon attach: rejected null-model "
                     "object=%08X class=%04X index=%02X args=%d,%d,%d.\n",
                     (unsigned int)object,
                     (unsigned int)(uint16_t)
                         *(volatile int16_t *)(object + 0xAAu),
                     class_index, a1, a2, a3);
            append_log(line);
        }
        return;
    }
    function(object, a1, a2, a3);
}

/* A skipped native attachment can leave one of the stripped multiplayer
 * support Mobys alive with no class/model object at +0x24.  The retained
 * particle owner initializer unconditionally dereferences that field on the
 * next gameplay frame (the observed crash at 0x8117A2F0).  Reject only that
 * malformed arena owner; valid owners and every non-arena call remain native. */
static void particle_owner_init_hook(uintptr_t object, int index,
                                     uintptr_t particle) {
    typedef void (*ParticleOwnerInitFn)(uintptr_t, int, uintptr_t);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)particle_owner_init_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    ParticleOwnerInitFn function =
        (ParticleOwnerInitFn)(next ? next->func : current->old);
    uintptr_t context =
        *(volatile uintptr_t *)(rc3_data_base + MAIN_CONTEXT_PTR_DATA_OFFSET);
    int arena_active =
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) ==
            arena_target_level &&
        context && *(volatile uint8_t *)(context + 0xC8u) &&
        *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET) == 1;

    if (arena_active && object &&
        !*(volatile uintptr_t *)(object + 0x24u)) {
        if (arena_particle_owner_rejects < 12u) {
            char line[192];
            snprintf(line, sizeof(line),
                     "Arena particle owner: rejected null-model object=%08X "
                     "class=%04X index=%d particle=%08X.\n",
                     (unsigned int)object,
                     (unsigned int)(uint16_t)
                         *(volatile int16_t *)(object + 0xAAu),
                     index, (unsigned int)particle);
            append_log(line);
        }
        ++arena_particle_owner_rejects;
        return;
    }
    function(object, index, particle);
}

static void hero_effect_update_hook(void) {
    typedef void (*HeroEffectUpdateFn)(void);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)hero_effect_update_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    HeroEffectUpdateFn function =
        (HeroEffectUpdateFn)(next ? next->func : current->old);

    if (arena_hero_frame_active) {
        if (!arena_hero_effect_skip_logged) {
            append_log("Arena Hero owner: skipped unsafe effect stage "
                       "0x8111B594.\n");
            arena_hero_effect_skip_logged = 1;
        }
        return;
    }
    function();
}

static void log_player_controller_state(const char *phase, uintptr_t record,
                                        uintptr_t player_state) {
    uintptr_t slot = rc3_base + 0x009D4B80u;
    char line[320];

    snprintf(line, sizeof(line),
             "Arena controller %s call=%d record=%08X mode=%08X type=%08X "
             "rec30=%08X,%08X,%08X slot190=%08X,%08X,%08X "
             "state60=%08X,%08X,%08X state70=%08X,%08X,%08X "
             "state80=%08X,%08X,%08X state90=%08X,%08X,%08X.\n",
             phase, player_controller_update_calls, (unsigned int)record,
             (unsigned int)*(volatile uint32_t *)(record + 0x88u),
             (unsigned int)*(volatile uint32_t *)(record + 0x8Cu),
             (unsigned int)*(volatile uint32_t *)(record + 0x30u),
             (unsigned int)*(volatile uint32_t *)(record + 0x34u),
             (unsigned int)*(volatile uint32_t *)(record + 0x38u),
             (unsigned int)*(volatile uint32_t *)(slot + 0x190u),
             (unsigned int)*(volatile uint32_t *)(slot + 0x194u),
             (unsigned int)*(volatile uint32_t *)(slot + 0x198u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x60u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x64u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x68u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x70u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x74u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x78u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x80u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x84u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x88u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x90u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x94u),
             (unsigned int)*(volatile uint32_t *)(player_state + 0x98u));
    append_log(line);
}

/* The retained single-player state machine can request animation/channel
 * combinations that are absent from a multiplayer skin.  0x8110F812 later
 * dereferences both selected animation records without null checks.  Reject
 * only missing records in the active local arena and retain the last valid
 * animation; campaign and lobby calls remain fully native. */
static void hero_animation_set_hook(int animation, int blend, float rate) {
    typedef void (*HeroAnimationSetFn)(int, int, float);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)hero_animation_set_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    HeroAnimationSetFn function =
        (HeroAnimationSetFn)(next ? next->func : current->old);
    uintptr_t context =
        *(volatile uintptr_t *)(rc3_data_base + MAIN_CONTEXT_PTR_DATA_OFFSET);
    uintptr_t hero = *(volatile uintptr_t *)(rc3_base + 0x00A0F470u);
    int arena_active =
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) ==
            arena_target_level &&
        context && *(volatile uint8_t *)(context + 0xC8u) &&
        *(volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET) == 1;

    if (arena_active && arena_animation_trace_calls < 48u) {
        unsigned int state = *(volatile uint8_t *)
            (rc3_base + 0x00A0F474u);
        if (state == 19u || state == 20u) {
            uint32_t rate_bits = 0;
            char line[160];
            memcpy(&rate_bits, &rate, sizeof(rate_bits));
            snprintf(line, sizeof(line),
                     "Arena Hero attack animation: state=%u anim=%d "
                     "blend=%d rate=%08X.\n",
                     state, animation, blend, rate_bits);
            append_log(line);
            ++arena_animation_trace_calls;
        }
    }

    if (arena_active && hero && arena_anim_seen_count < 48u) {
        uint16_t key = (uint16_t)(((*(volatile uint8_t *)
            (rc3_base + 0x00A0F474u)) << 8) | (animation & 0xFF));
        unsigned int i;
        for (i = 0; i < arena_anim_seen_count; ++i)
            if (arena_anim_seen[i] == key)
                break;
        if (i == arena_anim_seen_count) {
            char seen_line[128];
            arena_anim_seen[arena_anim_seen_count++] = key;
            snprintf(seen_line, sizeof(seen_line),
                     "Arena anim request: state=%u anim=%d blend=%d "
                     "wrench=%d.\n",
                     key >> 8, animation, blend, arena_wrench_selected);
            append_log(seen_line);
        }
    }

    if (arena_active && hero && arena_anim_preview >= 0) {
        animation = arena_anim_preview;
        blend = 0;
    } else if (arena_active && hero &&
               ((animation == 0x33 &&
                 *(volatile unsigned int *)(rc3_base + 0x00A0E0D8u) == 47u) ||
                (animation == 0x31 &&
                 *(volatile unsigned int *)(rc3_base + 0x00A0E0D8u) == 111u)) &&
               arena_native_gun_held()) {
        /* 0x8112856A requests the current firearm's def+0x24 SP channel
         * (N60 0x33, Flux 0x31). PS3 MP guns play no base anim on firing. */
        if (!arena_gun_fire_anim_logged) {
            append_log("Arena gun: suppressed owned SP standing fire channel.\n");
            arena_gun_fire_anim_logged = 1;
        }
        return;
    } else if (arena_active && hero) {
        /* The retained SP Hero entry code (tbh 0x81141F3A) requests SP
         * Ratchet channel numbers.  PS3 MP entry 0x36E338 issues the same
         * calls with the MP skin's channels, which differ for these states
         * (state 0x14 = Hyperstrike, PS3 0x370CE0). */
        unsigned int state = *(volatile uint8_t *)
            (rc3_base + 0x00A0F474u);
        if (state == 20u && animation == 0x28)
            animation = 0x27;
        else if (state == 34u && animation == 0x29)
            animation = 0x28;
        else if (state == 25u && animation == 0x24)
            animation = 0x23;
        else if (state == 26u && animation == 0x25)
            animation = 0x24;
        else if (state == 43u && animation == 0x2F)
            animation = 0x2C;
        else if (state == 57u && animation == 0x40 && blend == 0 &&
                 arena_match_phase == ARENA_PHASE_RUNNING &&
                 hero == arena_sample_hero && arena_owner_chain_valid(0,0) &&
                 arena_respawn_death_active(state)) {
            /* Same state57 ctor: PS3 36E884/36E8BC uses MP channel34;
             * Vita811422BA/22F6 uses campaign40. Keep native12-tick blend.
             * The common descriptor/count/record preflight below validates
             * channel34 on this actual skin before the native setter runs. */
            animation = 0x34;
        }
        else if (arena_wrench_selected && arena_wrench_idle_remap &&
                 (animation == 0 ||
                  (animation == 0x0D && state == 0u))) {
            /* 0x0D is also the crouch channel (state 4 entry, and the
             * crouch branch of states 1/29); only the post-Square idle
             * variant in state 0 maps to the wrench idle. */
            animation = ARENA_WRENCH_IDLE_ANIM;
            blend = 0;
        } else if (arena_wrench_selected && state == 2u &&
                   (animation == 3 || animation == 4)) {
            animation = ARENA_WRENCH_RUN_ANIM;
        }
    }

    if (arena_active && hero) {
        uintptr_t class_data = *(volatile uintptr_t *)(hero + 0x24u);
        uint8_t slot0 = *(volatile uint8_t *)(hero + 0x40u);
        uint8_t channel0 = *(volatile uint8_t *)(hero + 0x42u);
        uint8_t slot1 = *(volatile uint8_t *)(hero + 0x41u);
        uint8_t channel1 = *(volatile uint8_t *)(hero + 0x43u);
        uintptr_t group0 = 0;
        uintptr_t group1 = 0;
        uintptr_t requested_group = 0;
        uintptr_t requested_record = 0;
        uintptr_t record0 = 1;
        uintptr_t record1 = 0;
        unsigned int channel_count = 0;
        unsigned int requested_slot_count = 0;

        if (class_data >= 0x80000000u && class_data < 0xA0000000u) {
            channel_count = *(volatile uint8_t *)(class_data + 0x0Cu);
            if (animation >= 0 && (unsigned int)animation < channel_count) {
                requested_group = *(volatile uintptr_t *)
                    (class_data + 0x48u + (uintptr_t)animation * 4u);
                if (requested_group >= 0x80000000u &&
                    requested_group < 0xA0000000u) {
                    requested_slot_count =
                        *(volatile uint8_t *)(requested_group + 0x10u);
                    if (blend >= 0 &&
                        (unsigned int)blend < requested_slot_count)
                        requested_record = *(volatile uintptr_t *)
                            (requested_group + 0x1Cu +
                             (uintptr_t)blend * 4u);
                }
            }
            if (channel0 != 0xFFu) {
                group0 = *(volatile uintptr_t *)
                    (class_data + 0x48u + (uintptr_t)channel0 * 4u);
                record0 = (group0 >= 0x80000000u && group0 < 0xA0000000u)
                    ? *(volatile uintptr_t *)
                        (group0 + 0x1Cu + (uintptr_t)slot0 * 4u)
                    : 0;
            }
            group1 = *(volatile uintptr_t *)
                (class_data + 0x48u + (uintptr_t)channel1 * 4u);
            record1 = (group1 >= 0x80000000u && group1 < 0xA0000000u)
                ? *(volatile uintptr_t *)
                    (group1 + 0x1Cu + (uintptr_t)slot1 * 4u)
                : 0;
        }
        if (!requested_record || !record0 || !record1) {
            if (arena_animation_rejects < 24u) {
                char line[288];
                snprintf(line, sizeof(line),
                         "Arena Hero animation: rejected anim=%d blend=%d "
                         "requested_group=%08X slots=%u record=%08X "
                         "channels=%02X/%02X slots=%02X/%02X "
                         "groups=%08X/%08X records=%08X/%08X.\n",
                         animation, blend, (unsigned int)requested_group,
                         requested_slot_count,
                         (unsigned int)requested_record,
                         channel0, channel1, slot0, slot1,
                         (unsigned int)group0, (unsigned int)group1,
                         (unsigned int)record0, (unsigned int)record1);
                append_log(line);
            }
            ++arena_animation_rejects;
            return;
        }
    }
    function(animation, blend, rate);
}

static void hero_state_transition_hook(int state, int restart) {
    typedef void (*HeroStateTransitionFn)(int state, int restart);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)hero_state_transition_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    HeroStateTransitionFn function =
        (HeroStateTransitionFn)(next ? next->func : current->old);
    uintptr_t context =
        *(volatile uintptr_t *)(rc3_data_base +
                                MAIN_CONTEXT_PTR_DATA_OFFSET);
    int arena_active =
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) ==
            arena_target_level &&
        context && *(volatile uint8_t *)(context + 0xC8u);

    if (arena_active && state != arena_last_hero_transition_state &&
        arena_hero_transition_log_count < 160u) {
        uintptr_t pad = *(volatile uintptr_t *)(rc3_base + 0x00815590u);
        char line[200];
        snprintf(line, sizeof(line),
                 "Arena Hero transition: current=%d requested=%d restart=%d "
                 "frame=%d pad=%08X view=%u ctl=%u F494=%u F495=%u.\n",
                 *(volatile int *)(rc3_base + 0x00A0F474u),
                 state, restart, arena_hero_frame_calls,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0xA0u) : 0,
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0E560u),
                 (unsigned int)*(volatile uint8_t *)(rc3_base + 0x0081666Cu),
                 (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00A0F494u),
                 (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00A0F495u));
        append_log(line);
        arena_last_hero_transition_state = state;
        ++arena_hero_transition_log_count;
    }
    if(arena_death126_normalize_ready(state,restart)) {
        state=57;
        if(hero_death_normalize_logs<4u) {
            ++hero_death_normalize_logs;
            append_log("Arena MP death: unsupported campaign126/channel88 normalized to native57/MP34.\n");
        }
    }
    /* State 1 (L look, update 0x81149B9E) drops to idle after 30 frames
     * even with L held unless F495 is set (0x81149C4C); state 0 then
     * re-enters state 1 six frames later, so the first-person view with the
     * wrench flickers.  Guns avoid it because their updates request 0x1D.
     * Keep state 1 while L is still held. */
    if (arena_active && state == 0 && restart == 0 &&
        *(volatile int *)(rc3_base + 0x00A0F474u) == 1) {
        uintptr_t pad = *(volatile uintptr_t *)(rc3_base + 0x00815590u);
        if (pad && (*(volatile uint32_t *)(pad + 0xA0u) & 0x04u)) {
            if (!arena_look_hold_logged) {
                append_log("Arena Hero: holding state 1 while L is held.\n");
                arena_look_hold_logged = 1;
            }
            return;
        }
    }
    /* 0x81132580 enters the throw state 0x22 whenever F49C (arm mode) is 0.
     * The arena keeps F49C at 0 for the N60 (no class-1 arm layer), so a
     * shot would play the MP skin's throw anim 0x28.  PS3 MP guns play no
     * hero base anim while firing; stay in the current state instead. */
    if (arena_active && state == 34 && arena_native_gun_held()) {
        if (!arena_gun_throw_state_logged) {
            append_log("Arena gun: suppressed throw state 34 for held N60.\n");
            arena_gun_throw_state_logged = 1;
        }
        return;
    }
    /* Native death constructors811422BA (57) and81143FFE (121) put the
     * Hero in category20. Native permission811324A2 rejects relocation's restart2
     * idle request in that category; its explicit restart3 path accepts it.
     * Consume this permission only inside our validated, synchronous respawn
     * relocation. The native state0 constructor owns clearing category20. */
    if(arena_respawn_relocation_transition && arena_active &&
       arena_match_phase==ARENA_PHASE_RUNNING &&
       arena_respawn_phase==ARENA_RESPAWN_RELOCATE &&
       state==0 && restart==2 &&
       arena_respawn_native_death_state(
           *(volatile unsigned int *)(rc3_base+0x00A0F474u),
           *(volatile int *)(rc3_base+0x00A0F47Cu)) &&
       *(volatile int *)(rc3_base+0x00A0F47Cu)==20 &&
       *(volatile int *)(rc3_base+0x00A0F700u)>0 &&
       arena_owner_chain_valid(0,0)) {
        arena_respawn_relocation_transition=0;
        restart=3;
        append_log("Arena respawn: native forced transition releases campaign death category20.\n");
    }
    function(state, restart);
}

/* PS3 358DE8 ends its local relocation with 122340(view,1). The
 * retained equivalent is810D9112. Never copy Hero coordinates into camera
 * interpolation vectors or fixed+90 (orientation) / fixed+40..70 (matrix).
 * Verify its first-free-record selection before letting it reset the view. */
static int arena_relocation_owner_valid(uintptr_t record,uintptr_t state,
                                         uintptr_t *hero_out) {
    uintptr_t live_state,hero,candidate;
    unsigned int i;
    int kind;
    if(arena_match_phase!=ARENA_PHASE_RUNNING ||
       *(volatile int *)(rc3_data_base+FRONTEND_TRANSITION_DATA_OFFSET)!=0 ||
       record!=rc3_base+0x009D6710u || state!=rc3_base+0x009DE900u ||
       !arena_owner_chain_valid(&live_state,&hero) || live_state!=state ||
       *(volatile uintptr_t *)(rc3_base+0x009D4BD0u)!=record)return 0;
    for(i=0;i<48u;++i) {
        candidate=rc3_base+0x009D6500u+i*0xB0u;
        if(*(volatile int16_t *)(candidate+0x86u)==0)break;
    }
    if(i==48u || candidate!=record)return 0;
    kind=*(volatile int16_t *)(record+0x8Cu);
    /* Only the retained ordinary view constructor, never an arbitrary
     * table callback. Table0 is installed by8108F824. */
    if(kind!=0 || *(volatile uintptr_t *)(rc3_base+0x009A8BD4u)!=
                    ((rc3_base+0x000BD398u)|1u))return 0;
    for(i=0;i<3u;++i)
        if(!(arena_teleport_target[i]>-4096.0f &&
             arena_teleport_target[i]<4096.0f))return 0;
    *hero_out=hero;
    return 1;
}

/* Full native relocation81130D8E shares the PS3358DE8 sequence. Its
 * animation rebuild dereferences the current animation's frame records. */
static int arena_relocation_animation_valid(uintptr_t hero) {
    uintptr_t cls=*(volatile uintptr_t *)(hero+0x24u),group,frame;
    unsigned int anim=*(volatile uint8_t *)(hero+0x43u);
    unsigned int current=*(volatile uint8_t *)(hero+0x41u),count,next,i;
    if(!arena_siege_pointer(cls,0x48u+(anim+1u)*4u))return 0;
    /* Native state0 can select idle0/1 depending on the held gadget. */
    for(i=0;i<3u;++i) {
        unsigned int check=i<2u?i:anim;
        group=*(volatile uintptr_t *)(cls+0x48u+check*4u);
        if(!arena_siege_pointer(group,0x20u))return 0;
        count=*(volatile uint8_t *)(group+0x10u);
        if(!count || !arena_siege_pointer(group,0x1Cu+count*4u))return 0;
        if(i==2u && current>=count)return 0;
        next=i==2u?current:0u;
        frame=*(volatile uintptr_t *)(group+0x1Cu+next*4u);
        if(!arena_siege_pointer(frame,8u) ||
           *(volatile int16_t *)(frame+6u)<0 ||
           *(volatile int16_t *)(frame+6u)>=95)return 0;
        if(next+1u<count)++next;
        frame=*(volatile uintptr_t *)(group+0x1Cu+next*4u);
        if(!arena_siege_pointer(frame,8u) ||
           *(volatile int16_t *)(frame+6u)<0 ||
           *(volatile int16_t *)(frame+6u)>=95)return 0;
    }
    return 1;
}

static int apply_pending_arena_teleport(uintptr_t record,
                                        uintptr_t player_state) {
    typedef void (*RelocateFn)(const float *,const float *,int,int);
    int respawning;
    uintptr_t hero;
    float orientation[4];
    unsigned int i;
    if(!arena_teleport_pending || !record || !player_state)return 0;
    respawning=arena_respawn_phase==ARENA_RESPAWN_RELOCATE;
    if(respawning && (!arena_respawn_orientation_valid ||
       (arena_respawn_selected_node>=0 && arena_node_team(
           (unsigned int)arena_respawn_selected_node)!=(int)(local_team_index&1u)))) {
        arena_teleport_pending=0;
        arena_respawn_orientation_valid=0;
        arena_respawn_phase=ARENA_RESPAWN_DEATH_WAIT;
        append_log("Arena respawn: chosen spawn ownership changed before relocation.\n");
        return 0;
    }
    if(!arena_relocation_owner_valid(record,player_state,&hero) ||
       !arena_relocation_animation_valid(hero)) {
        arena_teleport_pending=0;
        if(respawning)arena_respawn_phase=ARENA_RESPAWN_DEATH_WAIT;
        append_log("Arena relocation: native owner/animation preflight rejected; no position writes.\n");
        return 0;
    }
    for(i=0;i<4u;++i) {
        orientation[i]=respawning && arena_respawn_orientation_valid?
            arena_respawn_orientation[i]:*(volatile float *)(rc3_base+0x00A0CF40u+i*4u);
        if(!(orientation[i]>-100.0f && orientation[i]<100.0f))return 0;
    }
    arena_teleport_pending=0;
    if(respawning) {
        *(volatile uint8_t *)(rc3_base+0x00A0F49Eu)=0;
        if(*(volatile int *)(rc3_base+0x00816510u)>0)
            *(volatile int *)(rc3_base+0x00A0F700u)=
                *(volatile int *)(rc3_base+0x00816510u);
    }
    /* Owns position/orientation, velocity/contact reset, ground solve,
     * animation synchronization and camera reset. No duplicate reset or
     * post-update position write. Teleports retain the current Hero state. */
    arena_respawn_relocation_transition=respawning;
    ((RelocateFn)((rc3_base+0x00130D8Eu)|1u))(
        arena_teleport_target,orientation,respawning?0:-1,1);
    arena_respawn_relocation_transition=0;
    arena_respawn_orientation_valid=0;
    arena_controller_position_valid=0;
    if(respawning) {
        if(arena_respawn_native_death_state(
               *(volatile unsigned int *)(rc3_base+0x00A0F474u),
               *(volatile int *)(rc3_base+0x00A0F47Cu))) {
            *(volatile int *)(rc3_base+0x00A0F700u)=0;
            arena_respawn_phase=ARENA_RESPAWN_DEATH_WAIT;
            append_log("Arena respawn: native relocation retained death state; awaiting a fresh Cross request.\n");
        } else {
            arena_respawn_phase=ARENA_RESPAWN_RECOVERING;
            arena_respawn_recovery_frames=0;
            ++arena_respawn_count;
        }
    }
    {
        char line[320];
        snprintf(line,sizeof(line),
            "Arena relocation: native81130D8E respawn=%d targetZ=%08X solvedZ=%08X contact=%d state=%d ori=%08X,%08X,%08X up=%08X,%08X,%08X.\n",
            respawning,float_word(arena_teleport_target[2]),
            *(volatile uint32_t *)(rc3_base+0x00A0CF38u),
            *(volatile int16_t *)(rc3_base+0x00A0CEB0u+0x36Eu),
            *(volatile int *)(rc3_base+0x00A0F474u),
            float_word(orientation[0]),float_word(orientation[1]),float_word(orientation[2]),
            *(volatile uint32_t *)(hero+0xE0u),*(volatile uint32_t *)(hero+0xE4u),
            *(volatile uint32_t *)(hero+0xE8u));
        append_log(line);
    }
    return 1;
}

static void player_controller_update_hook(uintptr_t record) {
    typedef void (*PlayerControllerUpdateFn)(uintptr_t record);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)player_controller_update_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    PlayerControllerUpdateFn function =
        (PlayerControllerUpdateFn)(next ? next->func : current->old);
    uintptr_t player_state =
        record ? *(volatile uintptr_t *)(record + 0x70u) : 0;
    int verbose = player_controller_update_calls < 4 ||
        player_controller_update_calls == 60 ||
        player_controller_update_calls == 120 ||
        player_controller_update_calls == 300;

    if(record == rc3_base + 0x009D6710u) arena_no_pack_service();

    if (player_state &&
        record == rc3_base + 0x009D6710u &&
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) ==
            arena_target_level)
        apply_pending_arena_teleport(record, player_state);
    if (verbose && player_state)
        log_player_controller_state("enter", record, player_state);
    if (verbose && record == rc3_base + 0x009D6710u) {
        uintptr_t pad = *(volatile uintptr_t *)(rc3_base + 0x00815590u);
        char line[320];
        snprintf(line, sizeof(line),
                 "Arena physical input: pad=%08X raw=%08X,%08X "
                 "buttons=%08X,%08X extra=%08X processed=%08X,%08X," 
                 "%08X,%08X,%08X freeze=%u hero_state=%u "
                 "velocity=%08X,%08X,%08X.\n",
                 (unsigned int)pad,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0x08u) : 0,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0x0Cu) : 0,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0xA0u) : 0,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0xA4u) : 0,
                 pad ? (unsigned int)*(volatile uint32_t *)(pad + 0xB0u) : 0,
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0F110u),
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0F114u),
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0F6E8u),
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0F6ECu),
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0F6F0u),
                 (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00A0F49Eu),
                 (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00A0F474u),
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0CFA0u),
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0CFA4u),
                 (unsigned int)*(volatile uint32_t *)(rc3_base + 0x00A0CFA8u));
        append_log(line);
    }
    function(record);
    if (player_state &&
        record == rc3_base + 0x009D6710u &&
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) ==
            arena_target_level) {
        arena_controller_position[0] =
            *(volatile float *)(player_state + 0x60u);
        arena_controller_position[1] =
            *(volatile float *)(player_state + 0x64u);
        arena_controller_position[2] =
            *(volatile float *)(player_state + 0x68u);
        arena_controller_position[3] =
            *(volatile float *)(player_state + 0x6Cu);
        arena_controller_position_valid = 1;

    }
    if (verbose && player_state)
        log_player_controller_state("exit", record, player_state);
    ++player_controller_update_calls;
}

static void gameplay_frame_owner_hook(void) {
    typedef void (*GameplayFrameOwnerFn)(void);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)gameplay_frame_owner_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    GameplayFrameOwnerFn function =
        (GameplayFrameOwnerFn)(next ? next->func : current->old);
    int verbose = arena_frame_owner_calls < 6;
    char line[256];

    if (verbose) {
        uintptr_t context = *(volatile uintptr_t *)(rc3_data_base +
                                                    MAIN_CONTEXT_PTR_DATA_OFFSET);
        snprintf(line, sizeof(line),
                 "Arena frame owner: enter call=%d level=%d mp=%d "
                 "dispatch=%d presentation=%d busy=%u mode=%u views=%d.\n",
                 arena_frame_owner_calls,
                 *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET),
                 context ? *(volatile uint8_t *)(context + 0xC8u) : -1,
                 *(volatile int *)(rc3_base + 0x00B539FCu),
                 *(volatile int *)(rc3_base + 0x00B539F4u),
                 (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00B59409u),
                 (unsigned int)*(volatile uint8_t *)(rc3_base + 0x00A0F494u),
                 *(volatile int *)(rc3_base + 0x0081558Cu));
        append_log(line);
    }
    function();
    arena_sampler_frame();
    if (verbose)
        append_log("Arena frame owner: returned.\n");
    ++arena_frame_owner_calls;
}

static float free_camera_axis(uint8_t value) {
    const int deadzone = 20;
    int centered = (int)value - 128;

    if (centered > deadzone)
        return (float)(centered - deadzone) / 107.0f;
    if (centered < -deadzone)
        return (float)(centered + deadzone) / 108.0f;
    return 0.0f;
}

static void normalize_free_camera_vector(float vector[3]) {
    float length_squared =
        vector[0] * vector[0] +
        vector[1] * vector[1] +
        vector[2] * vector[2];

    if (length_squared > 0.0001f) {
        float inverse_length = 1.0f / __builtin_sqrtf(length_squared);
        vector[0] *= inverse_length;
        vector[1] *= inverse_length;
        vector[2] *= inverse_length;
    }
}

static void render_view_setup_hook(void) {
    typedef void (*RenderViewSetupFn)(void);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)render_view_setup_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    RenderViewSetupFn function =
        (RenderViewSetupFn)(next ? next->func : current->old);

    if (arena_free_camera_initialized &&
        *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) ==
            arena_target_level &&
        *(volatile int *)(rc3_base + PRESENTATION_CURRENT_OFFSET) == 0) {
        uintptr_t view_state = rc3_base + 0x009D49C0u;
        SceCtrlData pad;
        memset(&pad, 0, sizeof(pad));
        if (!arena_local_ui_blocks_input() &&
            sceCtrlPeekBufferPositive(0, &pad, 1) > 0 &&
            pad.timeStamp != arena_free_camera_last_timestamp) {
            uint32_t pressed =
                pad.buttons & ~arena_free_camera_previous_buttons;

            arena_free_camera_last_timestamp = pad.timeStamp;
            arena_free_camera_previous_buttons = pad.buttons;
            if ((pressed & SCE_CTRL_SELECT) &&
                !(pad.buttons & (SCE_CTRL_LTRIGGER | SCE_CTRL_RTRIGGER))) {
                unsigned int component;

                arena_free_camera_enabled = !arena_free_camera_enabled;
                if (arena_free_camera_enabled) {
                    for (component = 0; component < 4u; ++component) {
                        arena_free_camera_position[component] =
                            *(volatile float *)
                                (view_state + 0x140u + component * 4u);
                    }
                    for (component = 0; component < 3u; ++component) {
                        arena_free_camera_forward[component] =
                            *(volatile float *)
                                (view_state + 0x160u + component * 4u);
                        arena_free_camera_right[component] =
                            *(volatile float *)
                                (view_state + 0x170u + component * 4u);
                        arena_free_camera_up[component] =
                            *(volatile float *)
                                (view_state + 0x180u + component * 4u);
                    }
                    normalize_free_camera_vector(arena_free_camera_forward);
                    normalize_free_camera_vector(arena_free_camera_right);
                    normalize_free_camera_vector(arena_free_camera_up);
                } else {
                    arena_native_view_reseed_pending = 1;
                }
                append_log(arena_free_camera_enabled
                    ? "Arena free camera: enabled.\n"
                    : "Arena free camera: disabled; native Hero and view "
                      "active.\n");
            }
            if (arena_free_camera_enabled) {
                float move_right = free_camera_axis(pad.lx);
                float move_forward = -free_camera_axis(pad.ly);
                float look_right = free_camera_axis(pad.rx);
                float look_up = -free_camera_axis(pad.ry);
                const float move_speed = 1.25f;
                const float vertical_speed = 1.0f;
                const float look_speed = 0.025f;

                if (look_right != 0.0f || look_up != 0.0f) {
                    arena_free_camera_forward[0] +=
                        -arena_free_camera_right[0] * look_right * look_speed +
                        arena_free_camera_up[0] * look_up * look_speed;
                    arena_free_camera_forward[1] +=
                        -arena_free_camera_right[1] * look_right * look_speed +
                        arena_free_camera_up[1] * look_up * look_speed;
                    arena_free_camera_forward[2] +=
                        -arena_free_camera_right[2] * look_right * look_speed +
                        arena_free_camera_up[2] * look_up * look_speed;
                    normalize_free_camera_vector(arena_free_camera_forward);
                    arena_free_camera_right[0] =
                        arena_free_camera_forward[1];
                    arena_free_camera_right[1] =
                        -arena_free_camera_forward[0];
                    arena_free_camera_right[2] = 0.0f;
                    normalize_free_camera_vector(arena_free_camera_right);
                    arena_free_camera_up[0] =
                        arena_free_camera_right[1] *
                        arena_free_camera_forward[2];
                    arena_free_camera_up[1] =
                        -arena_free_camera_right[0] *
                        arena_free_camera_forward[2];
                    arena_free_camera_up[2] =
                        arena_free_camera_right[0] *
                            arena_free_camera_forward[1] -
                        arena_free_camera_right[1] *
                            arena_free_camera_forward[0];
                    normalize_free_camera_vector(arena_free_camera_up);
                }
                arena_free_camera_position[0] +=
                    (arena_free_camera_forward[0] * move_forward -
                     arena_free_camera_right[0] * move_right) * move_speed;
                arena_free_camera_position[1] +=
                    (arena_free_camera_forward[1] * move_forward -
                     arena_free_camera_right[1] * move_right) * move_speed;
                arena_free_camera_position[2] +=
                    (arena_free_camera_forward[2] * move_forward -
                     arena_free_camera_right[2] * move_right) * move_speed;
                if (pad.buttons & SCE_CTRL_LTRIGGER)
                    arena_free_camera_position[2] -= vertical_speed;
                if (pad.buttons & SCE_CTRL_RTRIGGER)
                    arena_free_camera_position[2] += vertical_speed;
                if (!arena_free_camera_input_logged &&
                    (move_forward != 0.0f || move_right != 0.0f ||
                     look_right != 0.0f || look_up != 0.0f ||
                     (pad.buttons &
                      (SCE_CTRL_LTRIGGER | SCE_CTRL_RTRIGGER)))) {
                    arena_free_camera_input_logged = 1;
                }
            }
        }
        if (arena_free_camera_enabled) {
            *(volatile float *)(view_state + 0x140u) =
                arena_free_camera_position[0];
            *(volatile float *)(view_state + 0x144u) =
                arena_free_camera_position[1];
            *(volatile float *)(view_state + 0x148u) =
                arena_free_camera_position[2];
            *(volatile float *)(view_state + 0x14Cu) =
                arena_free_camera_position[3];
            *(volatile float *)(view_state + 0x160u) =
                arena_free_camera_forward[0];
            *(volatile float *)(view_state + 0x164u) =
                arena_free_camera_forward[1];
            *(volatile float *)(view_state + 0x168u) =
                arena_free_camera_forward[2];
            *(volatile float *)(view_state + 0x170u) =
                arena_free_camera_right[0];
            *(volatile float *)(view_state + 0x174u) =
                arena_free_camera_right[1];
            *(volatile float *)(view_state + 0x178u) =
                arena_free_camera_right[2];
            *(volatile float *)(view_state + 0x180u) =
                arena_free_camera_up[0];
            *(volatile float *)(view_state + 0x184u) =
                arena_free_camera_up[1];
            *(volatile float *)(view_state + 0x188u) =
                arena_free_camera_up[2];
            __sync_synchronize();
        }
    } else if (!arena_free_camera_initialized &&
               *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET) ==
                   arena_target_level &&
               *(volatile int *)(rc3_base +
                                  PRESENTATION_CURRENT_OFFSET) == 0) {
        uintptr_t view_state = rc3_base + 0x009D49C0u;
        unsigned int component;

        for (component = 0; component < 4u; ++component) {
            arena_free_camera_position[component] =
                arena_free_camera_seed_valid
                    ? arena_free_camera_seed[component]
                    : *(volatile float *)
                        (view_state + 0x140u + component * 4u);
        }
        for (component = 0; component < 3u; ++component) {
            arena_free_camera_forward[component] =
                arena_free_camera_seed_valid
                    ? arena_free_camera_seed_forward[component]
                    : *(volatile float *)
                        (view_state + 0x160u + component * 4u);
            arena_free_camera_right[component] =
                arena_free_camera_seed_valid
                    ? arena_free_camera_seed_right[component]
                    : *(volatile float *)
                        (view_state + 0x170u + component * 4u);
            arena_free_camera_up[component] =
                arena_free_camera_seed_valid
                    ? arena_free_camera_seed_up[component]
                    : *(volatile float *)
                        (view_state + 0x180u + component * 4u);
        }
        normalize_free_camera_vector(arena_free_camera_forward);
        normalize_free_camera_vector(arena_free_camera_right);
        normalize_free_camera_vector(arena_free_camera_up);
        arena_free_camera_initialized = 1;
        append_log("Arena camera: native view active; Select toggles free "
                   "camera (left stick moves, right stick looks, L/R "
                   "descend/ascend).\n");
    }
    function();
}

static void frontend_spaceship_assembly_hook(uintptr_t context) {
    typedef void (*FrontendSpaceshipAssemblyFn)(uintptr_t);
    typedef void (*MobyDestroyFn)(uintptr_t);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)frontend_spaceship_assembly_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    FrontendSpaceshipAssemblyFn function =
        (FrontendSpaceshipAssemblyFn)(next ? next->func : current->old);
    int current_level =
        *(volatile const int *)(rc3_base + CURRENT_LEVEL_OFFSET);
    int pending_level = *(volatile const int *)(
        rc3_data_base + FRONTEND_REQUEST_DATA_OFFSET);

    if (state39_handoff_armed && !state39_completion_seen &&
        state39_world_loader_requested && current_level == 39 &&
        pending_level == 39) {
        volatile uintptr_t *spaceship_objects =
            (volatile uintptr_t *)(rc3_base + 0x00BB1F00u);
        MobyDestroyFn destroy_moby =
            (MobyDestroyFn)((rc3_base + MOBY_DESTROY_OFFSET) | 1u);
        unsigned int index;

        /* Preserve the retained routine's cleanup half, but do not recreate
         * the title-screen spacecraft attachments.  Converted level 39 has
         * no class record for attachment 0x10D4, and the native routine
         * otherwise spawns an unbound Moby and dereferences its null pClass. */
        for (index = 0; index < 20u; ++index) {
            uintptr_t object = spaceship_objects[index];
            if (object)
                destroy_moby(object);
            spaceship_objects[index] = 0;
        }
        if (context)
            *(volatile uint8_t *)(context + 0x30u) = 0xFFu;
        __sync_synchronize();
        if (!state39_spaceship_suppression_logged) {
            state39_spaceship_suppression_logged = 1;
            append_log("State39 world owner: suppressed title-spaceship "
                       "attachment assembly (missing class 0x10D4).\n");
        }
        return;
    }

    function(context);
}

static void common_level_loader_hook(void) {
    typedef void (*CommonLevelLoaderFn)(void);
    typedef uintptr_t (*GetMultiplayerStateFn)(void);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)common_level_loader_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    CommonLevelLoaderFn function =
        (CommonLevelLoaderFn)(next ? next->func : current->old);
    volatile uintptr_t *context_slot =
        (volatile uintptr_t *)(rc3_data_base + MAIN_CONTEXT_PTR_DATA_OFFSET);
    GetMultiplayerStateFn get_multiplayer_state =
        (GetMultiplayerStateFn)((rc3_base +
                                 MULTIPLAYER_STATE_GETTER_OFFSET) | 1u);
    uintptr_t multiplayer_state = get_multiplayer_state();
    volatile int *player_count =
        (volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET);
    char line[224];
    unsigned int mode_c8 = 0;
    unsigned int mode_28c = 0;

    if (*context_slot)
        mode_c8 = *(volatile uint8_t *)(*context_slot + 0xC8u);
    if (multiplayer_state)
        mode_28c = *(volatile uint8_t *)(multiplayer_state + 0x28Cu);
    snprintf(line, sizeof(line),
             "Arena diagnostic: common loader entered; mode=%u/%u active_views=%d.\n",
             mode_c8, mode_28c, *player_count);
    append_log(line);
    arena_pause_release();
    arena_health_hud_release();
    arena_minimap_release();
    release_arena_trail_patch();
    arena_siege_hud_release();
    arena_turrets_release();
    arena_vehicles_release();
    arena_nodes_release();
    arena_objectives_release();
    arena_traversal_release();
    arena_no_pack_release();
    if (arena_f495_callbacks_applied) {
        *(volatile uint32_t *)(rc3_base + GAME_MODE_GET_F495_PTR_OFFSET) =
            arena_saved_f495_getter;
        *(volatile uint32_t *)(rc3_base + GAME_MODE_SET_F495_PTR_OFFSET) =
            arena_saved_f495_setter;
        __sync_synchronize();
        arena_f495_callbacks_applied = 0;
    }
    release_arena_damage_service();
    function();
    append_log("Arena diagnostic: common loader returned.\n");
}

/* This is the asynchronous transition routine selected after SetLevel writes
 * the pending level globals.  It runs before the common level loader, so the
 * snapshot distinguishes a bad request/context from a later resource-owner
 * failure without changing the retail transition sequence. */
static void arena_transition_hook(void) {
    typedef void (*ArenaTransitionFn)(void);
    typedef uintptr_t (*GetMultiplayerStateFn)(void);
    struct _tai_hook_user *current =
        (struct _tai_hook_user *)arena_transition_ref;
    struct _tai_hook_user *next =
        (struct _tai_hook_user *)current->next;
    ArenaTransitionFn function =
        (ArenaTransitionFn)(next ? next->func : current->old);
    volatile int *transition = (volatile int *)(rc3_data_base +
                                                FRONTEND_TRANSITION_DATA_OFFSET);
    volatile int *request = (volatile int *)(rc3_data_base +
                                             FRONTEND_REQUEST_DATA_OFFSET);
    volatile uintptr_t *context_slot =
        (volatile uintptr_t *)(rc3_data_base + MAIN_CONTEXT_PTR_DATA_OFFSET);
    GetMultiplayerStateFn get_multiplayer_state =
        (GetMultiplayerStateFn)((rc3_base +
                                 MULTIPLAYER_STATE_GETTER_OFFSET) | 1u);
    uintptr_t multiplayer_state = get_multiplayer_state();
    volatile int *player_count =
        (volatile int *)(rc3_base + ACTIVE_PLAYER_COUNT_OFFSET);
    volatile uintptr_t *owner_slots =
        (volatile uintptr_t *)(rc3_data_base +
                               TRANSITION_OWNER_SLOTS_DATA_OFFSET);
    char line[192];
    unsigned int mode_c8 = 0;
    unsigned int mode_28c = 0;

    if (*context_slot)
        mode_c8 = *(volatile uint8_t *)(*context_slot + 0xC8u);
    if (multiplayer_state)
        mode_28c = *(volatile uint8_t *)(multiplayer_state + 0x28Cu);
    snprintf(line, sizeof(line),
             "Arena diagnostic: transition entered; pending=%d request=%d mode=%u/%u local_players=%d.\n",
             *transition, *request, mode_c8, mode_28c, *player_count);
    append_log(line);
    snprintf(line, sizeof(line),
             "Arena diagnostic: owner slots=%08lX/%08lX/%08lX/%08lX/%08lX/%08lX.\n",
             (unsigned long)owner_slots[0], (unsigned long)owner_slots[1],
             (unsigned long)owner_slots[2], (unsigned long)owner_slots[3],
             (unsigned long)owner_slots[4], (unsigned long)owner_slots[5]);
    append_log(line);
    function();
    append_log("Arena diagnostic: transition returned.\n");
}
#endif

static void initialize_restored_table(void) {
    restored_menu[0].widget_id = 0x0C;
    restored_menu[0].group_id = 0x0D;
    restored_menu[0].text_id = TEXT_LOAD_GAME;
    restored_menu[0].enabled = 1;
    restored_menu[0].callback =
        (MenuCallback)((rc3_base + CALLBACK_LOAD_GAME_OFFSET) | 1u);

    restored_menu[1].widget_id = 0x0D;
    restored_menu[1].group_id = 0x0D;
    restored_menu[1].text_id = TEXT_NEW_GAME;
    restored_menu[1].enabled = 1;
    restored_menu[1].callback =
        (MenuCallback)((rc3_base + CALLBACK_NEW_GAME_OFFSET) | 1u);

    restored_menu[2].widget_id = 0x0E;
    restored_menu[2].group_id = 0x0D;
    restored_menu[2].text_id = TEXT_MULTIPLAYER;
    restored_menu[2].enabled = 1;
    restored_menu[2].callback = multiplayer_callback;

    restored_menu[3].widget_id = 0x0F;
    restored_menu[3].group_id = 0x0D;
    restored_menu[3].text_id = TEXT_MULTIPLAYER_TUTORIAL;
    restored_menu[3].enabled = 1;
    restored_menu[3].callback = multiplayer_tutorial_callback;

    restored_menu[4].widget_id = 0x10;
    restored_menu[4].group_id = 0x0D;
    restored_menu[4].text_id = TEXT_OPTIONS;
    restored_menu[4].enabled = 1;
    restored_menu[4].callback =
        (MenuCallback)((rc3_base + CALLBACK_OPTIONS_OFFSET) | 1u);
}

static int install_native_menu(SceUID modid) {
    static const uint8_t ref0w[4] = {0x47, 0xF2, 0xA8, 0x75};
    static const uint8_t ref0t[4] = {0xC8, 0xF2, 0x84, 0x15};
    static const uint8_t ref1w[4] = {0x47, 0xF2, 0xA8, 0x71};
    static const uint8_t ref1t[4] = {0xC8, 0xF2, 0x84, 0x11};
    static const uint8_t ref2w[4] = {0x47, 0xF2, 0xA8, 0x72};
    static const uint8_t ref2t[4] = {0xC8, 0xF2, 0x84, 0x12};
    static const uint8_t ref3w[4] = {0x47, 0xF2, 0xA8, 0x70};
    static const uint8_t ref3t[4] = {0xC8, 0xF2, 0x84, 0x10};
    static const uint8_t ref4w[4] = {0x47, 0xF2, 0xA8, 0x76};
    static const uint8_t ref4t[4] = {0xC8, 0xF2, 0x84, 0x16};
#ifndef RC3_LOBBY_TEST
    static const uint8_t old_last[4] = {0x5F, 0xF0, 0x02, 0x0A};
    static const uint8_t new_last[4] = {0x5F, 0xF0, 0x04, 0x0A};
    static const uint8_t old_touch[4] = {0xB8, 0xF1, 0x03, 0x0F};
    static const uint8_t new_touch[4] = {0xB8, 0xF1, 0x05, 0x0F};
#endif
    /* Vita scales the retail frame vertically to 0.47 for three rows.  The
     * PS3 five-row initializer uses 1.0 at this exact point. */
    static const uint8_t old_frame_w[4] = {0x4A, 0xF2, 0xD7, 0x30};
    static const uint8_t new_frame_w[4] = {0x40, 0xF2, 0x00, 0x00};
    static const uint8_t old_frame_t[4] = {0xC3, 0xF6, 0xF0, 0x60};
    static const uint8_t new_frame_t[4] = {0xC3, 0xF6, 0x80, 0x70};
    static const uint8_t old_ornament_y[8] = {
        0xA4, 0x70, 0xBD, 0x3E, /* 0.370 */
        0x86, 0xEB, 0x21, 0x3F  /* 0.6325 */
    };
    static const uint8_t new_ornament_y[8] = {
        0x66, 0x66, 0x66, 0x3E, /* PS3: 0.225 */
        0x9A, 0x99, 0x49, 0x3F  /* PS3: 0.7875 */
    };
    static const uint8_t old_divider_y[8] = {
        0x05, 0x34, 0xF1, 0x3E, /* Vita: 0.4711 */
        0x27, 0x31, 0x08, 0x3F  /* Vita: 0.5320 */
    };
    static const uint8_t new_divider_y[8] = {
        0xE6, 0xAE, 0xC5, 0x3E, /* PS3: 0.3861 */
        0x2F, 0xDD, 0xE4, 0x3E  /* PS3: 0.4470 */
    };
    static const uint8_t old_selector_y[12] = {
        0xAE, 0x47, 0xE1, 0x3E, /* Vita: 0.440 */
        0x12, 0x83, 0x00, 0x3F, /* Vita: 0.502 */
        0x3B, 0xDF, 0x0F, 0x3F  /* Vita: 0.562 */
    };
    static const uint8_t new_selector_y[12] = {
        0x8F, 0xC2, 0xB5, 0x3E, /* PS3: 0.355 */
        0x06, 0x81, 0xD5, 0x3E, /* PS3: 0.417 */
        0x58, 0x39, 0xF4, 0x3E  /* PS3: 0.477 */
    };
    static const uint8_t old_text_pad_w[4] = {0x41, 0xF2, 0x7B, 0x41};
    static const uint8_t new_text_pad_w[4] = {0x40, 0xF2, 0x00, 0x01};
    static const uint8_t old_text_pad_t[4] = {0xC3, 0xF6, 0xAE, 0x51};
    static const uint8_t new_text_pad_t[4] = {0xC0, 0xF2, 0x00, 0x01};
    uintptr_t table_address = (uintptr_t)restored_menu;

#ifdef RC3_LOBBY_TEST
    /* The Vita port retained the PS3 lobby runner, but its two mode stores
     * were changed from multiplayer (1) to single-player (0).  Use the
     * already-live r11 value (1) in place of r10 (0), matching the PS3
     * function without changing either register for the rest of the runner. */
    static const uint8_t old_mode_store_0[4] = {0x80, 0xF8, 0xC8, 0xA0};
    static const uint8_t new_mode_store_0[4] = {0x80, 0xF8, 0xC8, 0xB0};
    static const uint8_t old_mode_store_1[4] = {0x80, 0xF8, 0x8C, 0xA2};
    static const uint8_t new_mode_store_1[4] = {0x80, 0xF8, 0x8C, 0xB2};

    if (add_four_byte_patch(modid, MULTIPLAYER_MODE_STORE_0_OFFSET,
                            old_mode_store_0, new_mode_store_0) < 0 ||
        add_four_byte_patch(modid, MULTIPLAYER_MODE_STORE_1_OFFSET,
                            old_mode_store_1, new_mode_store_1) < 0)
        return -1;

#endif

    if (add_data_patch(modid, FRAME_ORNAMENT_Y_DATA_OFFSET,
                       old_ornament_y, new_ornament_y,
                       sizeof(old_ornament_y)) < 0 ||
        add_data_patch(modid, DIVIDER_Y_DATA_OFFSET,
                       old_divider_y, new_divider_y,
                       sizeof(old_divider_y)) < 0 ||
        add_data_patch(modid, SELECTOR_Y_DATA_OFFSET,
                       old_selector_y, new_selector_y,
                       sizeof(old_selector_y)) < 0 ||
        add_four_byte_patch(modid, MENU_TEXT_Y_PAD_MOVW_OFFSET,
                            old_text_pad_w, new_text_pad_w) < 0 ||
        add_four_byte_patch(modid, MENU_TEXT_Y_PAD_MOVT_OFFSET,
                            old_text_pad_t, new_text_pad_t) < 0)
        return -1;

    if (add_four_byte_patch(modid, MENU_FRAME_SCALE_MOVW_OFFSET,
                            old_frame_w, new_frame_w) < 0 ||
        add_four_byte_patch(modid, MENU_FRAME_SCALE_MOVT_OFFSET,
                            old_frame_t, new_frame_t) < 0)
        return -1;

    if (add_table_reference_patch(modid, MENU_TABLE_REF_0_MOVW, 0, 5,
                                  ref0w, table_address) < 0 ||
        add_table_reference_patch(modid, MENU_TABLE_REF_0_MOVT, 1, 5,
                                  ref0t, table_address) < 0 ||
        add_table_reference_patch(modid, MENU_TABLE_REF_1_MOVW, 0, 1,
                                  ref1w, table_address) < 0 ||
        add_table_reference_patch(modid, MENU_TABLE_REF_1_MOVT, 1, 1,
                                  ref1t, table_address) < 0 ||
        add_table_reference_patch(modid, MENU_TABLE_REF_2_MOVW, 0, 2,
                                  ref2w, table_address) < 0 ||
        add_table_reference_patch(modid, MENU_TABLE_REF_2_MOVT, 1, 2,
                                  ref2t, table_address) < 0 ||
        add_table_reference_patch(modid, MENU_TABLE_REF_3_MOVW, 0, 0,
                                  ref3w, table_address) < 0 ||
        add_table_reference_patch(modid, MENU_TABLE_REF_3_MOVT, 1, 0,
                                  ref3t, table_address) < 0 ||
        add_table_reference_patch(modid, MENU_TABLE_REF_4_MOVW, 0, 6,
                                  ref4w, table_address) < 0 ||
        add_table_reference_patch(modid, MENU_TABLE_REF_4_MOVT, 1, 6,
                                  ref4t, table_address) < 0)
        return -1;

    #ifndef RC3_LOBBY_TEST
    if (add_two_byte_patch(modid, MENU_INIT_COUNT_OFFSET,
                           0x03, 0x2F, 0x05, 0x2F) < 0 ||
        add_two_byte_patch(modid, MENU_LAYOUT_COUNT_OFFSET,
                           0x03, 0x24, 0x05, 0x24) < 0 ||
        add_two_byte_patch(modid, MENU_DIVIDER_COUNT_OFFSET,
                           0x02, 0x24, 0x04, 0x24) < 0 ||
        add_four_byte_patch(modid, MENU_LAST_INDEX_OFFSET,
                            old_last, new_last) < 0 ||
        add_four_byte_patch(modid, MENU_TOUCH_COUNT_OFFSET,
                            old_touch, new_touch) < 0 ||
        add_two_byte_patch(modid, MENU_DOWN_COUNT_OFFSET,
                           0x03, 0x2A, 0x05, 0x2A) < 0 ||
        add_two_byte_patch(modid, MENU_DRAW_COUNT_OFFSET,
                           0x03, 0x2C, 0x05, 0x2C) < 0)
        return -1;
    #else
    if (install_menu_count_patches(modid, 5) < 0)
        return -1;
    #endif

    return 0;
}

static void release_all(void) {
    while (injection_count > 0) {
        --injection_count;
        if (injections[injection_count] >= 0)
            taiInjectRelease(injections[injection_count]);
        injections[injection_count] = -1;
    }
}

int module_start(SceSize argc, const void *args) {
    tai_module_info_t tai_info;
    SceKernelModuleInfo kernel_info;
    const uint8_t *original_table;
    SceUID modid;
    int i;
    (void)argc;
    (void)args;

    for (i = 0; i < (int)(sizeof(injections) / sizeof(injections[0])); ++i)
        injections[i] = -1;

    memset(&tai_info, 0, sizeof(tai_info));
    tai_info.size = sizeof(tai_info);
    if (taiGetModuleInfo(TAI_MAIN_MODULE, &tai_info) < 0)
        return SCE_KERNEL_START_SUCCESS;

    modid = tai_info.modid;
#ifdef RC3_LOBBY_TEST
    rc3_modid = modid;
#endif
    memset(&kernel_info, 0, sizeof(kernel_info));
    kernel_info.size = sizeof(kernel_info);
    if (sceKernelGetModuleInfo(modid, &kernel_info) < 0)
        return SCE_KERNEL_START_SUCCESS;

    if (!kernel_info.segments[0].vaddr || !kernel_info.segments[1].vaddr ||
        kernel_info.segments[0].filesz != RC3_TEXT_FILESZ ||
        kernel_info.segments[0].memsz != RC3_TEXT_MEMSZ ||
        kernel_info.segments[1].filesz != RC3_DATA_FILESZ ||
        kernel_info.segments[1].memsz != RC3_DATA_MEMSZ)
        return SCE_KERNEL_START_SUCCESS;

    rc3_base = (uintptr_t)kernel_info.segments[0].vaddr;
    rc3_data_base = (uintptr_t)kernel_info.segments[1].vaddr;
    original_table = (const uint8_t *)kernel_info.segments[1].vaddr +
                     ORIGINAL_TABLE_DATA_OFFSET;
    if (memcmp(original_table, expected_original_table,
               sizeof(expected_original_table)) != 0) {
        append_log("Native menu: original Vita table validation failed.\n");
        return SCE_KERNEL_START_SUCCESS;
    }

    initialize_restored_table();
    if (install_native_menu(modid) < 0) {
        append_log("Native menu: code validation or injection failed.\n");
        release_all();
        return SCE_KERNEL_START_SUCCESS;
    }

#ifdef RC3_LOBBY_TEST
    if (add_two_byte_patch(modid, HERO_COMPANION_BRANCH_OFFSET,
                           0x74, 0xD1, 0xB9, 0xE0) < 0) {
        append_log("Arena Hero loadout: verified no-pack branch patch failed; "
                   "leaving the native constructor unchanged.\n");
    } else {
        append_log("Arena Hero loadout: native constructor now skips "
                   "Clank/Helipack/Thrusterpack creation.\n");
    }
#endif

#ifdef RC3_LOBBY_TEST
    title_update_hook_uid = taiHookFunctionOffset(
        &title_update_ref, modid, 0, MENU_NATIVE_UPDATE_OFFSET, 1,
        title_update_hook);
    if (title_update_hook_uid < 0) {
        append_log("Native lobby: title update hook failed.\n");
        release_all();
        return SCE_KERNEL_START_SUCCESS;
    }
    state39_update_hook_uid = taiHookFunctionOffset(
        &state39_update_ref, modid, 0, STATE39_NATIVE_UPDATE_OFFSET, 1,
        state39_update_hook);
    if (state39_update_hook_uid < 0) {
        append_log("State39 diagnostic: native update hook failed.\n");
        taiHookRelease(title_update_hook_uid, title_update_ref);
        title_update_hook_uid = -1;
        release_all();
        return SCE_KERNEL_START_SUCCESS;
    }
    state16_update_hook_uid = taiHookFunctionOffset(
        &state16_update_ref, modid, 0, STATE16_NATIVE_UPDATE_OFFSET, 1,
        state16_update_hook);
    if (state16_update_hook_uid < 0) {
        append_log("Native LobbyGUI: state-16 update hook failed.\n");
        taiHookRelease(state39_update_hook_uid, state39_update_ref);
        state39_update_hook_uid = -1;
        taiHookRelease(title_update_hook_uid, title_update_ref);
        title_update_hook_uid = -1;
        release_all();
        return SCE_KERNEL_START_SUCCESS;
    }
    native_ui_frame_owner_hook_uid = taiHookFunctionOffset(
        &native_ui_frame_owner_ref, modid, 0,
        NATIVE_UI_FRAME_OWNER_OFFSET, 1, native_ui_frame_owner_hook);
    if (native_ui_frame_owner_hook_uid < 0) {
        append_log("Native LobbyGUI: global UI frame-owner hook failed.\n");
        taiHookRelease(state16_update_hook_uid, state16_update_ref);
        state16_update_hook_uid = -1;
        taiHookRelease(state39_update_hook_uid, state39_update_ref);
        state39_update_hook_uid = -1;
        taiHookRelease(title_update_hook_uid, title_update_ref);
        title_update_hook_uid = -1;
        release_all();
        return SCE_KERNEL_START_SUCCESS;
    }
    general_game_init_hook_uid = taiHookFunctionOffset(
        &general_game_init_ref, modid, 0, GENERAL_GAME_INIT_OFFSET, 1,
        general_game_init_hook);
    if (general_game_init_hook_uid < 0) {
        append_log("Arena diagnostic: general initializer hook failed.\n");
        taiHookRelease(native_ui_frame_owner_hook_uid,
                       native_ui_frame_owner_ref);
        native_ui_frame_owner_hook_uid = -1;
        taiHookRelease(state16_update_hook_uid, state16_update_ref);
        state16_update_hook_uid = -1;
        taiHookRelease(state39_update_hook_uid, state39_update_ref);
        state39_update_hook_uid = -1;
        taiHookRelease(title_update_hook_uid, title_update_ref);
        title_update_hook_uid = -1;
        release_all();
        return SCE_KERNEL_START_SUCCESS;
    }
    common_level_loader_hook_uid = taiHookFunctionOffset(
        &common_level_loader_ref, modid, 0, COMMON_LEVEL_LOADER_OFFSET, 1,
        common_level_loader_hook);
    if (common_level_loader_hook_uid < 0) {
        append_log("Arena diagnostic: common loader hook failed.\n");
        taiHookRelease(general_game_init_hook_uid, general_game_init_ref);
        general_game_init_hook_uid = -1;
        taiHookRelease(native_ui_frame_owner_hook_uid,
                       native_ui_frame_owner_ref);
        native_ui_frame_owner_hook_uid = -1;
        taiHookRelease(state16_update_hook_uid, state16_update_ref);
        state16_update_hook_uid = -1;
        taiHookRelease(state39_update_hook_uid, state39_update_ref);
        state39_update_hook_uid = -1;
        taiHookRelease(title_update_hook_uid, title_update_ref);
        title_update_hook_uid = -1;
        release_all();
        return SCE_KERNEL_START_SUCCESS;
    }
    frontend_spaceship_assembly_hook_uid = taiHookFunctionOffset(
        &frontend_spaceship_assembly_ref, modid, 0,
        FRONTEND_SPACESHIP_ASSEMBLY_OFFSET, 1,
        frontend_spaceship_assembly_hook);
    if (frontend_spaceship_assembly_hook_uid < 0) {
        append_log("State39 world owner: spaceship suppression hook failed.\n");
        taiHookRelease(common_level_loader_hook_uid,
                       common_level_loader_ref);
        common_level_loader_hook_uid = -1;
        taiHookRelease(general_game_init_hook_uid, general_game_init_ref);
        general_game_init_hook_uid = -1;
        taiHookRelease(native_ui_frame_owner_hook_uid,
                       native_ui_frame_owner_ref);
        native_ui_frame_owner_hook_uid = -1;
        taiHookRelease(state16_update_hook_uid, state16_update_ref);
        state16_update_hook_uid = -1;
        taiHookRelease(state39_update_hook_uid, state39_update_ref);
        state39_update_hook_uid = -1;
        taiHookRelease(title_update_hook_uid, title_update_ref);
        title_update_hook_uid = -1;
        release_all();
        return SCE_KERNEL_START_SUCCESS;
    }
    async_level_transition_hook_uid = taiHookFunctionOffset(
        &async_level_transition_ref, modid, 0,
        ASYNC_LEVEL_TRANSITION_OFFSET, 1, async_level_transition_hook);
    if (async_level_transition_hook_uid < 0) {
        append_log("State39 handoff: async transition hook failed.\n");
        taiHookRelease(frontend_spaceship_assembly_hook_uid,
                       frontend_spaceship_assembly_ref);
        frontend_spaceship_assembly_hook_uid = -1;
        taiHookRelease(common_level_loader_hook_uid,
                       common_level_loader_ref);
        common_level_loader_hook_uid = -1;
        taiHookRelease(general_game_init_hook_uid, general_game_init_ref);
        general_game_init_hook_uid = -1;
        taiHookRelease(native_ui_frame_owner_hook_uid,
                       native_ui_frame_owner_ref);
        native_ui_frame_owner_hook_uid = -1;
        taiHookRelease(state16_update_hook_uid, state16_update_ref);
        state16_update_hook_uid = -1;
        taiHookRelease(state39_update_hook_uid, state39_update_ref);
        state39_update_hook_uid = -1;
        taiHookRelease(title_update_hook_uid, title_update_ref);
        title_update_hook_uid = -1;
        release_all();
        return SCE_KERNEL_START_SUCCESS;
    }
    state39_unload_hook_uid = taiHookFunctionOffset(
        &state39_unload_ref, modid, 0,
        LEVEL_UNLOAD_OFFSET, 1, state39_unload_hook);
    if (state39_unload_hook_uid < 0)
        append_log("State39 handoff: destructive unload hook failed.\n");
    else
        append_log("State39 handoff: destructive unload guard installed.\n");
    install_nano_particle_hooks(modid);
    install_combined_state39_trace();
    install_slot_probes();
    install_lobby_ui();
    append_log("Lobby panorama: v77 reversed Metropolis panorama armed at "
               "0x8123CDE8 (state-39 lobby only).\n");
#endif

    append_log("Native five-entry RC3 retail menu installed.\n");
    return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize argc, const void *args) {
    (void)argc;
    (void)args;
#ifdef RC3_LOBBY_TEST
    release_nano_particle_hooks();
    arena_pause_release();
    arena_health_hud_release();
    arena_minimap_release();
    release_arena_damage_service();
    arena_siege_hud_release();
    arena_turrets_release();
    arena_vehicles_release();
    arena_nodes_release();
    arena_objectives_release();
    arena_traversal_release();
    arena_no_pack_release();
    {
        int index;
        for (index = 1; index >= 0; --index) {
            if (frontend_scene_queue_hook_uids[index] >= 0) {
                taiHookRelease(frontend_scene_queue_hook_uids[index],
                               frontend_scene_queue_refs[index]);
                frontend_scene_queue_hook_uids[index] = -1;
            }
        }
    }
    {
        int index;
        for (index = 2; index >= 0; --index) {
            if (frontend_scene_submit_hook_uids[index] >= 0) {
                taiHookRelease(frontend_scene_submit_hook_uids[index],
                               frontend_scene_submit_refs[index]);
                frontend_scene_submit_hook_uids[index] = -1;
            }
        }
    }
    if (frontend_view_bind_hook_uid >= 0) {
        taiHookRelease(frontend_view_bind_hook_uid, frontend_view_bind_ref);
        frontend_view_bind_hook_uid = -1;
    }
    if (state39_async_complete_hook_uid >= 0) {
        taiHookRelease(state39_async_complete_hook_uid,
                       state39_async_complete_ref);
        state39_async_complete_hook_uid = -1;
    }
    if (state39_level_builder_hook_uid >= 0) {
        taiHookRelease(state39_level_builder_hook_uid,
                       state39_level_builder_ref);
        state39_level_builder_hook_uid = -1;
    }
    release_lobby_ui();
    release_slot_probes();
    release_arena_stage_hooks();
    release_arena_trail_patch();
    if (state39_unload_hook_uid >= 0) {
        taiHookRelease(state39_unload_hook_uid, state39_unload_ref);
        state39_unload_hook_uid = -1;
    }
    if (async_level_transition_hook_uid >= 0) {
        taiHookRelease(async_level_transition_hook_uid,
                       async_level_transition_ref);
        async_level_transition_hook_uid = -1;
    }
    if (allocator_list_next_hook_uid >= 0) {
        taiHookRelease(allocator_list_next_hook_uid,
                       allocator_list_next_ref);
        allocator_list_next_hook_uid = -1;
    }
    if (player_position_setup_hook_uid >= 0) {
        taiHookRelease(player_position_setup_hook_uid,
                       player_position_setup_ref);
        player_position_setup_hook_uid = -1;
    }
    if (player_object_callback_hook_uid >= 0) {
        taiHookRelease(player_object_callback_hook_uid,
                       player_object_callback_ref);
        player_object_callback_hook_uid = -1;
    }
    if (arena_loading_init_hook_uid >= 0) {
        taiHookRelease(arena_loading_init_hook_uid,
                       arena_loading_init_ref);
        arena_loading_init_hook_uid = -1;
    }
    if (arena_loading_composite_hook_uid >= 0) {
        taiHookRelease(arena_loading_composite_hook_uid,
                       arena_loading_composite_ref);
        arena_loading_composite_hook_uid = -1;
    }
    if (gadget_damage_hook_uid >= 0) {
        taiHookRelease(gadget_damage_hook_uid, gadget_damage_ref);
        gadget_damage_hook_uid = -1;
    }
    if (arena_transition_hook_uid >= 0) {
        taiHookRelease(arena_transition_hook_uid, arena_transition_ref);
        arena_transition_hook_uid = -1;
    }
    if (common_level_loader_hook_uid >= 0) {
        taiHookRelease(common_level_loader_hook_uid,
                       common_level_loader_ref);
        common_level_loader_hook_uid = -1;
    }
    if (frontend_spaceship_assembly_hook_uid >= 0) {
        taiHookRelease(frontend_spaceship_assembly_hook_uid,
                       frontend_spaceship_assembly_ref);
        frontend_spaceship_assembly_hook_uid = -1;
    }
    if (general_game_update_hook_uid >= 0) {
        taiHookRelease(general_game_update_hook_uid,
                       general_game_update_ref);
        general_game_update_hook_uid = -1;
    }
    if (player_controller_update_hook_uid >= 0) {
        taiHookRelease(player_controller_update_hook_uid,
                       player_controller_update_ref);
        player_controller_update_hook_uid = -1;
    }
    if (gameplay_frame_owner_hook_uid >= 0) {
        taiHookRelease(gameplay_frame_owner_hook_uid,
                       gameplay_frame_owner_ref);
        gameplay_frame_owner_hook_uid = -1;
    }
    if (moby_draw_builder_hook_uid >= 0) {
        taiHookRelease(moby_draw_builder_hook_uid,
                       moby_draw_builder_ref);
        moby_draw_builder_hook_uid = -1;
    }
    if (render_view_setup_hook_uid >= 0) {
        taiHookRelease(render_view_setup_hook_uid,
                       render_view_setup_ref);
        render_view_setup_hook_uid = -1;
    }
    if (hero_auxiliary_update_hook_uid >= 0) {
        taiHookRelease(hero_auxiliary_update_hook_uid,
                       hero_auxiliary_update_ref);
        hero_auxiliary_update_hook_uid = -1;
    }
    if (hero_effect_update_hook_uid >= 0) {
        taiHookRelease(hero_effect_update_hook_uid,
                       hero_effect_update_ref);
        hero_effect_update_hook_uid = -1;
    }
    if (hero_surface_policy_hook_uid >= 0) {
        taiHookRelease(hero_surface_policy_hook_uid,hero_surface_policy_ref);
        hero_surface_policy_hook_uid=-1;
    }
    if (hero_checkpoint_request_hook_uid >= 0) {
        taiHookRelease(hero_checkpoint_request_hook_uid,
                       hero_checkpoint_request_ref);
        hero_checkpoint_request_hook_uid = -1;
    }
    if (hero_state_transition_hook_uid >= 0) {
        taiHookRelease(hero_state_transition_hook_uid,
                       hero_state_transition_ref);
        hero_state_transition_hook_uid = -1;
    }
    if (hero_animation_set_hook_uid >= 0) {
        taiHookRelease(hero_animation_set_hook_uid,
                       hero_animation_set_ref);
        hero_animation_set_hook_uid = -1;
    }
    if (native_weapon_attach_hook_uid >= 0) {
        taiHookRelease(native_weapon_attach_hook_uid,
                       native_weapon_attach_ref);
        native_weapon_attach_hook_uid = -1;
    }
    if (particle_owner_init_hook_uid >= 0) {
        taiHookRelease(particle_owner_init_hook_uid,
                       particle_owner_init_ref);
        particle_owner_init_hook_uid = -1;
    }
    if (general_game_init_hook_uid >= 0) {
        taiHookRelease(general_game_init_hook_uid, general_game_init_ref);
        general_game_init_hook_uid = -1;
    }
    if (state39_update_hook_uid >= 0) {
        taiHookRelease(state39_update_hook_uid, state39_update_ref);
        state39_update_hook_uid = -1;
    }
    if (state16_update_hook_uid >= 0) {
        taiHookRelease(state16_update_hook_uid, state16_update_ref);
        state16_update_hook_uid = -1;
    }
    if (native_ui_frame_owner_hook_uid >= 0) {
        taiHookRelease(native_ui_frame_owner_hook_uid,
                       native_ui_frame_owner_ref);
        native_ui_frame_owner_hook_uid = -1;
    }
    if (native_ui_phase_begin_hook_uid >= 0) {
        taiHookRelease(native_ui_phase_begin_hook_uid,
                       native_ui_phase_begin_ref);
        native_ui_phase_begin_hook_uid = -1;
    }
    if (title_update_hook_uid >= 0) {
        taiHookRelease(title_update_hook_uid, title_update_ref);
        title_update_hook_uid = -1;
    }
#endif
    release_all();
    return SCE_KERNEL_STOP_SUCCESS;
}

#ifdef RC3_LOBBY_TEST
static void request_state39_scene(void) {
    static int return_wait_logged;
    SetLevelFn set_level =
        (SetLevelFn)((rc3_base + SET_LEVEL_OFFSET) | 1u);
    /* A direct arena SetLevel(39) takes the special 0x811702EE branch:
     * it runs transition cleanup, sets pending=-1, and returns without a
     * fresh level-39 engine read. The next common builder can then relocate
     * the already-mutated arena engine again. Confirmed Quit first uses the
     * existing title-unload path; only its native title-update continuation
     * is allowed to consume this queued request after teardown completes. */
    if (arena_pause_return_to_create &&
        arena_match_phase == ARENA_PHASE_ENDING) {
        uintptr_t main_context = *(volatile uintptr_t *)(
            rc3_data_base + MAIN_CONTEXT_PTR_DATA_OFFSET);
        int current_level = *(volatile int *)(rc3_base + CURRENT_LEVEL_OFFSET);
        int transition = *(volatile int *)(
            rc3_data_base + FRONTEND_TRANSITION_DATA_OFFSET);
        int multiplayer = main_context ?
            *(volatile uint8_t *)(main_context + 0xC8u) : -1;
        if (current_level != -1 || transition != 0 || multiplayer != 0) {
            if (!return_wait_logged) {
                char line[160];
                snprintf(line, sizeof(line),
                         "Arena return: waiting for native title teardown level=%d transition=%d mp=%d.\n",
                         current_level, transition, multiplayer);
                append_log(line);
                return_wait_logged = 1;
            }
            return;
        }
        append_log("Arena return: native title teardown complete; fresh state-39 request allowed.\n");
    }
    return_wait_logged = 0;
    state39_request_pending = 0;
    state39_handoff_armed = 1;
    state39_update_seen = 0;
    state39_completion_seen = 0;
    state39_async_bypass_logged = 0;
    state39_controller_started = 0;
    state39_activation_frames = 0;
    state39_marker_restore_attempted = 0;
    state39_pending_unload_wait_logged = 0;
    state39_builder_trace_count = 0;
    state39_complete_trace_count = 0;
    state39_view_trace_count = 0;
    state39_resource_trace_count = 0;
    state39_resource_ready_frames = 0;
    state39_world_loader_requested = 0;
    state39_saved_camera_table = 0;
    state39_saved_camera_count = 0;
    state39_spaceship_suppression_logged = 0;
    memset(state39_scene_submit_counts, 0,
           sizeof(state39_scene_submit_counts));
    memset(state39_scene_queue_counts, 0,
           sizeof(state39_scene_queue_counts));
    lobby_ui_active = 0;
    lobby_music_started = 0;
    lobby_scene_sample_frames = 0;
    lobby_scene_sample_count = 0;
    lobby_panorama_draw_logged = 0;
    lobby_panorama_scroll_ready = 0;
    lobby_panorama_scroll_phase = 0.0f;
    {
        uintptr_t main_context = *(volatile uintptr_t *)(
            rc3_data_base + MAIN_CONTEXT_PTR_DATA_OFFSET);
        volatile uint8_t *world_build_gate =
            (volatile uint8_t *)(rc3_base + 0x00A0F4A2u);
        uint8_t saved_world_build_gate = *world_build_gate;
        int frontend_mode = *(volatile int *)(
            rc3_base + 0x00B539F4u);
        uint8_t multiplayer = main_context ?
            *(volatile uint8_t *)(main_context + 0xC8u) : 0xFFu;
        char line[192];
        snprintf(line, sizeof(line),
                 "State39 builder gates: main=%08X mp=%u mode=%d "
                 "world=%u.\n",
                 (unsigned int)main_context,
                 (unsigned int)multiplayer, frontend_mode,
                 (unsigned int)saved_world_build_gate);
        append_log(line);
        /* 0x8117015C enters the retained world builder only when
         * this byte is nonzero.  State 39's stripped frontend owner
         * no longer publishes it.  Scope the repair to this single
         * queued request.  The request is consumed on a later frame,
         * so the original byte is restored by the builder hook. */
        if (main_context && multiplayer == 0u &&
            frontend_mode == 0 && !saved_world_build_gate) {
            state39_saved_world_build_gate = saved_world_build_gate;
            state39_world_build_gate_forced = 1;
            *world_build_gate = 1u;
            __sync_synchronize();
            append_log("State39 builder gate: temporary world load enabled.\n");
        }
        /* v80: with ctx+0xC8 == 0 the level-39 loader reaches
         * 0x811E9500 without registering the ship class, reuses the
         * stale ship index [0x81A0388C] from the previous title load
         * and treats class_table[idx] (0x81B8A540) as ship_bodies
         * data.  After Exit that index names a level-39 class and
         * 0x811E9552 faults.  Point it at slot 0xFF, which the u8
         * class map (0xFF == absent) never registers, and keep that
         * slot null so the stale ship patch is skipped. */
        {
            volatile uint32_t *ship_class_index =
                (volatile uint32_t *)(rc3_base + 0x00A0388Cu);
            volatile uint32_t *ship_class_slot =
                (volatile uint32_t *)(rc3_base + 0x00B8A540u +
                                      0xFFu * 4u);
            snprintf(line, sizeof(line),
                     "State39 loader: stale ship class index %u "
                     "(slot FF=%08X) parked at FF.\n",
                     (unsigned int)*ship_class_index,
                     (unsigned int)*ship_class_slot);
            append_log(line);
            *ship_class_slot = 0u;
            *ship_class_index = 0xFFu;
            __sync_synchronize();
        }
        append_log("State39 diagnostic: requesting original Vita loader.\n");
        release_stale_transition_banks("pre-state39 request", 0);
        capture_bank_baseline();
        set_level(39);
    }
    append_log("State39 diagnostic: level request returned.\n");
}
#include "rc3_arena_pause.inc"
#include "rc3_arena_weapon_select.inc"
#include "rc3_arena_health_hud.inc"
#include "rc3_arena_minimap.inc"
#include "rc3_arena_siege_hud.inc"
#include "rc3_arena_objectives.inc"
#include "rc3_arena_nodes.inc"
#include "rc3_arena_traversal.inc"
#include "rc3_arena_no_pack.inc"
#include "rc3_arena_pickups.inc"
#include "rc3_arena_vehicles.inc"
#include "rc3_arena_turrets.inc"
#endif
