#pragma once

#include <cstdio>
#include <cstring>
#include "imgui.h"
#include "IrunaHooks.h"

namespace IrunaUI {

enum class Tab {
    Combat,
    Player,
    World,
    Warp
};

inline void ApplyMalcozTheme() {
    ImGuiStyle &style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(10.0f, 10.0f);
    style.FramePadding = ImVec2(8.0f, 5.0f);
    style.ItemSpacing = ImVec2(8.0f, 6.0f);
    style.ChildRounding = 4.0f;
    style.FrameRounding = 3.0f;
    style.WindowRounding = 5.0f;
    style.ScrollbarRounding = 4.0f;
    style.GrabRounding = 3.0f;
    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;

    ImVec4 *colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(0.09f, 0.10f, 0.13f, 0.98f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.12f, 0.13f, 0.17f, 1.00f);
    colors[ImGuiCol_Border] = ImVec4(0.22f, 0.25f, 0.32f, 0.85f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.17f, 0.19f, 0.24f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.23f, 0.27f, 0.35f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.16f, 0.36f, 0.65f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.18f, 0.21f, 0.28f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.24f, 0.34f, 0.50f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.19f, 0.43f, 0.76f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.18f, 0.35f, 0.60f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.24f, 0.46f, 0.78f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.14f, 0.29f, 0.50f, 1.00f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.32f, 0.66f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.27f, 0.56f, 0.92f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.40f, 0.72f, 1.00f, 1.00f);
    colors[ImGuiCol_Text] = ImVec4(0.91f, 0.93f, 0.96f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.55f, 0.59f, 0.66f, 1.00f);
}

inline bool MatchQuery(const char *label, const char *query) {
    if (query == nullptr || query[0] == '\0') {
        return true;
    }
    char lbuf[128];
    char qbuf[128];
    std::snprintf(lbuf, sizeof(lbuf), "%s", label);
    std::snprintf(qbuf, sizeof(qbuf), "%s", query);
    for (char *p = lbuf; *p != '\0'; ++p) {
        if (*p >= 'A' && *p <= 'Z') *p += 32;
    }
    for (char *p = qbuf; *p != '\0'; ++p) {
        if (*p >= 'A' && *p <= 'Z') *p += 32;
    }
    return std::strstr(lbuf, qbuf) != nullptr;
}

inline void Render(bool *open) {
    static Tab activeTab = Tab::Combat;
    static char searchBuf[64] = "";
    static bool themeApplied = false;

    if (!themeApplied) {
        ApplyMalcozTheme();
        themeApplied = true;
    }

    ImGuiIO &io = ImGui::GetIO();
    float winW = (io.DisplaySize.x > 0.0f) ? (io.DisplaySize.x * 0.78f) : 760.0f;
    float winH = (io.DisplaySize.y > 0.0f) ? (io.DisplaySize.y * 0.76f) : 420.0f;
    if (winW < 520.0f) winW = 520.0f;
    if (winH < 300.0f) winH = 300.0f;

    ImGui::SetNextWindowSize(ImVec2(winW, winH), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Malcoz | Iruna Online", open, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }

    float sidebarW = (winW * 0.21f < 130.0f) ? 130.0f : (winW * 0.21f);
    ImGui::BeginChild("Sidebar", ImVec2(sidebarW, 0.0f), true);
    ImGui::TextDisabled("MENU");
    ImGui::Separator();
    if (ImGui::Selectable("Combat", activeTab == Tab::Combat)) activeTab = Tab::Combat;
    if (ImGui::Selectable("Player", activeTab == Tab::Player)) activeTab = Tab::Player;
    if (ImGui::Selectable("World",  activeTab == Tab::World))  activeTab = Tab::World;
    if (ImGui::Selectable("Warp",   activeTab == Tab::Warp))   activeTab = Tab::Warp;
    ImGui::EndChild();

    ImGui::SameLine();

    ImGui::BeginChild("ContentPanel", ImVec2(0.0f, 0.0f), true);
    ImGui::InputTextWithHint("##search_features", "Search features...", searchBuf, sizeof(searchBuf));
    ImGui::Separator();

    ImGui::Columns(2, "MalcozColumns", true);

    if (activeTab == Tab::Combat) {
        if (ImGui::CollapsingHeader("No Delay & Cast", ImGuiTreeNodeFlags_DefaultOpen)) {
            bool v0 = g_noItemDelay.load(std::memory_order_acquire);
            if (MatchQuery("No Item Delay", searchBuf) && ImGui::Checkbox("No Item Delay", &v0)) {
                set_patch_no_item_delay(v0);
            }

            bool v1 = g_noCastTime.load(std::memory_order_acquire);
            if (MatchQuery("No Cast Time", searchBuf) && ImGui::Checkbox("No Cast Time", &v1)) {
                set_patch_no_cast_time(v1);
            }

            bool v2 = g_noSkillDelay.load(std::memory_order_acquire);
            if (MatchQuery("No Skill Delay", searchBuf) && ImGui::Checkbox("No Skill Delay", &v2)) {
                set_patch_no_skill_delay(v2);
            }

            bool v3 = g_noSkillMotion.load(std::memory_order_acquire);
            if (MatchQuery("No Skill Motion", searchBuf) && ImGui::Checkbox("No Skill Motion", &v3)) {
                set_patch_no_skill_motion(v3);
            }
        }

        ImGui::NextColumn();

        if (ImGui::CollapsingHeader("High Risk", ImGuiTreeNodeFlags_DefaultOpen)) {
            int atk = g_monsterAttackRepeat.load(std::memory_order_acquire);
            if (MatchQuery("Multi Atk", searchBuf) && ImGui::SliderInt("Multi Atk", &atk, 1, 100, "%dx")) {
                if (atk < 1) atk = 1;
                if (atk > 100) atk = 100;
                g_monsterAttackRepeat.store(atk, std::memory_order_release);
            }

            int skl = g_skillUseRepeat.load(std::memory_order_acquire);
            if (MatchQuery("Multi Skill", searchBuf) && ImGui::SliderInt("Multi Skill", &skl, 1, 5, "%dx")) {
                if (skl < 1) skl = 1;
                if (skl > 5) skl = 5;
                g_skillUseRepeat.store(skl, std::memory_order_release);
            }
        }
    } else if (activeTab == Tab::Player) {
        if (ImGui::CollapsingHeader("Movement", ImGuiTreeNodeFlags_DefaultOpen)) {
            int spd = g_moveSpeedVal.load(std::memory_order_acquire);
            if (MatchQuery("Move speed", searchBuf) && ImGui::SliderInt("Move speed", &spd, 1, 10, "x%d")) {
                set_move_speed(spd);
            }
        }

        ImGui::NextColumn();

        if (ImGui::CollapsingHeader("Status", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Text("GM Speed Override: %s", g_gmSpeedOverrideEnabled.load() ? "ON" : "OFF");
            ImGui::Text("Player Ptr: 0x%llx",
                          static_cast<unsigned long long>(g_lastPlayerInstance.load()));
        }
    } else if (activeTab == Tab::World) {
        if (ImGui::CollapsingHeader("Collision", ImGuiTreeNodeFlags_DefaultOpen)) {
            bool fly = g_playerIsFly.load(std::memory_order_acquire);
            if (MatchQuery("Walkthrough Wall", searchBuf) && ImGui::Checkbox("Walkthrough Wall", &fly)) {
                set_walkthrough_wall(fly);
            }
        }

        ImGui::NextColumn();

        if (ImGui::CollapsingHeader("Notes", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::TextWrapped("Uses isFly offset 0xB4 synced inside Player_Move.");
        }
    } else if (activeTab == Tab::Warp) {
        if (ImGui::CollapsingHeader("Wind Ark", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (MatchQuery("Wind Ark", searchBuf) &&
                ImGui::Button("Wind Ark (use tp town first)", ImVec2(-1.0f, 0.0f))) {
                call_set_warp(TARGET_WARP8_AREA_ID, TARGET_WARP8_X, TARGET_WARP8_Z);
            }
        }

        ImGui::NextColumn();

        if (ImGui::CollapsingHeader("Boss Area", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (MatchQuery("Wind Ark Boss", searchBuf) &&
                ImGui::Button("Wind Ark Boss", ImVec2(-1.0f, 0.0f))) {
                call_set_warp(TARGET_WARP9_AREA_ID, TARGET_WARP9_X, TARGET_WARP9_Z);
            }
        }
    }

    ImGui::Columns(1);
    ImGui::EndChild();
    ImGui::End();
}

}
