#ifndef OBFUSCATE
#define OBFUSCATE(data) (data)
#endif
#ifndef OBFUSCATE_KEY
#define OBFUSCATE_KEY(data, key) (data)
#endif

#include "IrunaHooks.h"
#include "And64InlineHook/And64InlineHook.hpp"
#include "Includes/Logger.h"
#include <cstring>

extern uintptr_t getAbsoluteAddress(const char *libraryName, uintptr_t relativeAddr);

std::atomic<bool> g_noItemDelay{false};
std::atomic<bool> g_noCastTime{false};
std::atomic<bool> g_noSkillDelay{false};
std::atomic<bool> g_noSkillMotion{false};

std::atomic<bool> g_playerIsFly{false};
std::atomic<float> g_playerGmSpeed{1.0f};
std::atomic<bool> g_gmSpeedOverrideEnabled{false};
std::atomic<int> g_moveSpeedVal{0};

std::atomic<int> g_monsterAttackRepeat{1};
std::atomic<int> g_skillUseRepeat{1};

std::atomic<uintptr_t> g_lastPlayerInstance{0};
std::atomic<uintptr_t> g_lastWarpInstance{0};

void *(*orig_Player_get_Instance)() = nullptr;
void (*orig_Player_Move)(void *instance) = nullptr;
void (*orig_setWarp)(void *instance, int areaID, int warpX, int warpZ) = nullptr;
void (*orig_MonsterToAttack)(void *instance, int monsterID, int skillID) = nullptr;
void (*orig_SkillUse)(void *instance, int16_t skillID, int8_t skillLv, int32_t targetUUID, int8_t targetKind) = nullptr;

namespace {
constexpr uintptr_t OFFSET_PLAYER_GET_INSTANCE = 0;
constexpr uintptr_t OFFSET_PLAYER_MOVE         = 0;
constexpr uintptr_t OFFSET_SET_WARP            = 0;
constexpr uintptr_t OFFSET_MONSTER_TO_ATTACK   = 0;
constexpr uintptr_t OFFSET_SKILL_USE           = 0;

constexpr const char *TARGET_LIB = "libil2cpp.so";
} // namespace

void init_il2cpp_hooks() {
    LOGI("IRUNA_MOD: init_il2cpp_hooks skipped (smoke test, offsets=0)");
}

bool call_set_warp(int32_t areaID, int32_t warpX, int32_t warpZ) {
    (void)areaID;
    (void)warpX;
    (void)warpZ;
    LOGW("IRUNA_MOD: call_set_warp disabled during smoke test");
    return false;
}

void trigger_player_move() {
    LOGW("IRUNA_MOD: trigger_player_move disabled during smoke test");
}

void trigger_monster_attack(int monsterID, int skillID) {
    (void)monsterID;
    (void)skillID;
    LOGW("IRUNA_MOD: trigger_monster_attack disabled during smoke test");
}

void trigger_skill_use(int16_t skillID, int8_t skillLv, int32_t targetUUID, int8_t targetKind) {
    (void)skillID;
    (void)skillLv;
    (void)targetUUID;
    (void)targetKind;
    LOGW("IRUNA_MOD: trigger_skill_use disabled during smoke test");
}

void set_patch_no_item_delay(bool enabled) {
    g_noItemDelay.store(enabled, std::memory_order_release);
}

void set_patch_no_cast_time(bool enabled) {
    g_noCastTime.store(enabled, std::memory_order_release);
}

void set_patch_no_skill_delay(bool enabled) {
    g_noSkillDelay.store(enabled, std::memory_order_release);
}

void set_patch_no_skill_motion(bool enabled) {
    g_noSkillMotion.store(enabled, std::memory_order_release);
}

void set_walkthrough_wall(bool enabled) {
    g_playerIsFly.store(enabled, std::memory_order_release);
}

void set_move_speed(int speed) {
    g_moveSpeedVal.store(speed, std::memory_order_release);
}
