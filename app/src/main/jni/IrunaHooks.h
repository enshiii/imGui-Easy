#pragma once

#include <atomic>
#include <cstdint>
#include "Includes/Dobby/dobby.h"


#define IRUNA_TARGET_LIB "libil2cpp.so"

constexpr uintptr_t PLAYER_IS_FLY_OFFSET   = 0xB4;
constexpr uintptr_t PLAYER_GM_SPEED_OFFSET = 0x258;

constexpr int32_t TARGET_WARP8_AREA_ID = 80000;
constexpr int32_t TARGET_WARP8_X       = 5000;
constexpr int32_t TARGET_WARP8_Z       = 5000;

constexpr int32_t TARGET_WARP9_AREA_ID = 80010;
constexpr int32_t TARGET_WARP9_X       = 5000;
constexpr int32_t TARGET_WARP9_Z       = 5000;

extern std::atomic<bool> g_noItemDelay;
extern std::atomic<bool> g_noCastTime;
extern std::atomic<bool> g_noSkillDelay;
extern std::atomic<bool> g_noSkillMotion;

extern std::atomic<bool> g_playerIsFly;
extern std::atomic<float> g_playerGmSpeed;
extern std::atomic<bool> g_gmSpeedOverrideEnabled;
extern std::atomic<int> g_moveSpeedVal;

extern std::atomic<int> g_monsterAttackRepeat;
extern std::atomic<int> g_skillUseRepeat;

extern std::atomic<uintptr_t> g_lastPlayerInstance;
extern std::atomic<uintptr_t> g_lastWarpInstance;

extern void *(*orig_Player_get_Instance)();
extern void (*orig_Player_Move)(void *instance);
extern void (*orig_setWarp)(void *instance, int areaID, int warpX, int warpZ);
extern void (*orig_MonsterToAttack)(void *instance, int monsterID, int skillID);
extern void (*orig_SkillUse)(void *instance, int16_t skillID, int8_t skillLv, int32_t targetUUID, int8_t targetKind);

bool iruna_hook_function(void *target, void *replace, void **orig);

bool is_valid_ptr(void *instance, uintptr_t &outAddr);
void *resolve_player_instance();
bool apply_player_is_fly(void *instance, bool enable);
bool apply_player_gm_speed(void *instance, float speed);

void set_patch_no_item_delay(bool enable);
void set_patch_no_cast_time(bool enable);
void set_patch_no_skill_delay(bool enable);
void set_patch_no_skill_motion(bool enable);

void set_walkthrough_wall(bool enable);
void set_move_speed(int value);
bool call_set_warp(int32_t areaID, int32_t warpX, int32_t warpZ);

void init_il2cpp_hooks();
