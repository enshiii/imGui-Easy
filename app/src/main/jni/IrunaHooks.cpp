#include "IrunaHooks.h"
#include "And64InlineHook/And64InlineHook.hpp"
#include "Includes/Logger.h"

#ifndef OBFUSCATE
#define OBFUSCATE(data) (data)
#endif
#ifndef OBFUSCATE_KEY
#define OBFUSCATE_KEY(data, key) (data)
#endif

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
constexpr uintptr_t OFFSET_PLAYER_GET_INSTANCE = 0x21B6B58;
constexpr uintptr_t OFFSET_PLAYER_MOVE         = 0x21AFD50;
constexpr uintptr_t OFFSET_SET_WARP            = 0x28D42C4;
constexpr uintptr_t OFFSET_MONSTER_TO_ATTACK   = 0x208C8B4;
constexpr uintptr_t OFFSET_SKILL_USE           = 0x208CBFC;


void *hook_Player_get_Instance() {
    void *inst = orig_Player_get_Instance ? orig_Player_get_Instance() : nullptr;
    uintptr_t addr = 0;
    if (is_valid_ptr(inst, addr)) {
        g_lastPlayerInstance.store(addr, std::memory_order_release);
    }
    return inst;
}

void hook_Player_Move(void *instance) {
    uintptr_t addr = 0;
    if (is_valid_ptr(instance, addr)) {
        g_lastPlayerInstance.store(addr, std::memory_order_release);
        apply_player_is_fly(instance, g_playerIsFly.load(std::memory_order_acquire));
        if (g_gmSpeedOverrideEnabled.load(std::memory_order_acquire)) {
            apply_player_gm_speed(instance, g_playerGmSpeed.load(std::memory_order_acquire));
        }
    }
    if (orig_Player_Move) {
        orig_Player_Move(instance);
    }
}

void hook_setWarp(void *instance, int areaID, int warpX, int warpZ) {
    uintptr_t addr = 0;
    if (is_valid_ptr(instance, addr)) {
        g_lastWarpInstance.store(addr, std::memory_order_release);
    }
    if (orig_setWarp) {
        orig_setWarp(instance, areaID, warpX, warpZ);
    }
}

void hook_MonsterToAttack(void *instance, int monsterID, int skillID) {
    int repeat = g_monsterAttackRepeat.load(std::memory_order_acquire);
    if (repeat < 1) repeat = 1;
    if (repeat > 8) repeat = 8;
    for (int i = 0; i < repeat; ++i) {
        if (orig_MonsterToAttack) {
            orig_MonsterToAttack(instance, monsterID, skillID);
        }
    }
}

void hook_SkillUse(void *instance, int16_t skillID, int8_t skillLv, int32_t targetUUID, int8_t targetKind) {
    int repeat = g_skillUseRepeat.load(std::memory_order_acquire);
    if (repeat < 1) repeat = 1;
    if (repeat > 8) repeat = 8;
    for (int i = 0; i < repeat; ++i) {
        if (orig_SkillUse) {
            orig_SkillUse(instance, skillID, skillLv, targetUUID, targetKind);
        }
    }
}

void hook_offset(uintptr_t offset, void *replace, void **orig) {
    if (offset == 0) return;
    uintptr_t target = getAbsoluteAddress(IRUNA_TARGET_LIB, offset);
    if (target != 0) {
        iruna_hook_function(reinterpret_cast<void *>(target), replace, orig);
    }
}
}

bool iruna_hook_function(void *target, void *replace, void **orig) {
#if defined(__aarch64__)
    if (target == nullptr || replace == nullptr) {
        return false;
    }
    A64HookFunction(target, replace, orig);
    return orig == nullptr || *orig != nullptr;
#else
    (void)target;
    (void)replace;
    (void)orig;
    return false;
#endif
}

bool is_valid_ptr(void *instance, uintptr_t &outAddr) {
    uintptr_t addr = reinterpret_cast<uintptr_t>(instance);
    if (addr < 0x10000ULL || (addr & 0x7ULL) != 0) {
        outAddr = 0;
        return false;
    }
    outAddr = addr;
    return true;
}

void *resolve_player_instance() {
    uintptr_t cached = g_lastPlayerInstance.load(std::memory_order_acquire);
    void *inst = reinterpret_cast<void *>(cached);
    uintptr_t addr = 0;
    if (is_valid_ptr(inst, addr)) {
        return inst;
    }
    if (orig_Player_get_Instance) {
        inst = orig_Player_get_Instance();
        if (is_valid_ptr(inst, addr)) {
            g_lastPlayerInstance.store(addr, std::memory_order_release);
            return inst;
        }
    }
    return nullptr;
}

bool apply_player_is_fly(void *instance, bool enable) {
    uintptr_t addr = 0;
    if (!is_valid_ptr(instance, addr)) {
        return false;
    }
    auto *flag = reinterpret_cast<bool *>(addr + PLAYER_IS_FLY_OFFSET);
    *flag = enable;
    return true;
}

bool apply_player_gm_speed(void *instance, float speed) {
    uintptr_t addr = 0;
    if (!is_valid_ptr(instance, addr)) {
        return false;
    }
    auto *val = reinterpret_cast<float *>(addr + PLAYER_GM_SPEED_OFFSET);
    *val = speed;
    return true;
}

void set_patch_no_item_delay(bool enable) {
    g_noItemDelay.store(enable, std::memory_order_release);
}

void set_patch_no_cast_time(bool enable) {
    g_noCastTime.store(enable, std::memory_order_release);
}

void set_patch_no_skill_delay(bool enable) {
    g_noSkillDelay.store(enable, std::memory_order_release);
}

void set_patch_no_skill_motion(bool enable) {
    g_noSkillMotion.store(enable, std::memory_order_release);
}

void set_walkthrough_wall(bool enable) {
    g_playerIsFly.store(enable, std::memory_order_release);
    apply_player_is_fly(resolve_player_instance(), enable);
}

void set_move_speed(int value) {
    g_moveSpeedVal.store(value, std::memory_order_release);
    float speed = static_cast<float>(value);
    g_playerGmSpeed.store(speed, std::memory_order_release);
    g_gmSpeedOverrideEnabled.store(value > 0, std::memory_order_release);
    if (value > 0) {
        apply_player_gm_speed(resolve_player_instance(), speed);
    }
}

bool call_set_warp(int32_t areaID, int32_t warpX, int32_t warpZ) {
    void *inst = reinterpret_cast<void *>(g_lastWarpInstance.load(std::memory_order_acquire));
    uintptr_t addr = 0;
    if (!is_valid_ptr(inst, addr)) {
        inst = resolve_player_instance();
        if (!is_valid_ptr(inst, addr)) {
            return false;
        }
    }
    if (!orig_setWarp) {
        uintptr_t fnAddr = getAbsoluteAddress(IRUNA_TARGET_LIB, OFFSET_SET_WARP);
        if (fnAddr == 0) {
            return false;
        }
        orig_setWarp = reinterpret_cast<void (*)(void *, int, int, int)>(fnAddr);
    }
    orig_setWarp(inst, areaID, warpX, warpZ);
    return true;
}

void init_il2cpp_hooks() {
    hook_offset(OFFSET_PLAYER_GET_INSTANCE, reinterpret_cast<void *>(hook_Player_get_Instance),
                reinterpret_cast<void **>(&orig_Player_get_Instance));
    hook_offset(OFFSET_PLAYER_MOVE, reinterpret_cast<void *>(hook_Player_Move),
                reinterpret_cast<void **>(&orig_Player_Move));
    hook_offset(OFFSET_SET_WARP, reinterpret_cast<void *>(hook_setWarp),
                reinterpret_cast<void **>(&orig_setWarp));
    hook_offset(OFFSET_MONSTER_TO_ATTACK, reinterpret_cast<void *>(hook_MonsterToAttack),
                reinterpret_cast<void **>(&orig_MonsterToAttack));
    hook_offset(OFFSET_SKILL_USE, reinterpret_cast<void *>(hook_SkillUse),
                reinterpret_cast<void **>(&orig_SkillUse));
}
