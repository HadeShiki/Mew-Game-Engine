#pragma once

#include <imgui.h>

namespace mew {

inline void ApplyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowPadding = ImVec2(12.0f, 12.0f);
    style.WindowRounding = 14.0f;
    style.WindowBorderSize = 1.0f;
    style.FramePadding = ImVec2(8.0f, 6.0f);
    style.FrameRounding = 10.0f;
    style.FrameBorderSize = 1.0f;
    style.ItemSpacing = ImVec2(10.0f, 8.0f);
    style.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
    style.IndentSpacing = 22.0f;
    style.ScrollbarSize = 12.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabMinSize = 12.0f;
    style.GrabRounding = 8.0f;
    style.TabRounding = 8.0f;
    style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
    style.DisplayWindowPadding = ImVec2(20.0f, 20.0f);
    style.DisplaySafeAreaPadding = ImVec2(16.0f, 16.0f);
    style.AntiAliasedLines = true;
    style.AntiAliasedFill = true;
    style.CurveTessellationTol = 1.25f;

    ImVec4* colors = style.Colors;

    colors[ImGuiCol_Text] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.60f, 0.60f, 0.62f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.04f, 0.05f, 0.07f, 0.78f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.06f, 0.07f, 0.10f, 0.60f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.05f, 0.06f, 0.09f, 0.88f);
    colors[ImGuiCol_Border] = ImVec4(1.00f, 1.00f, 1.00f, 0.18f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.10f, 0.11f, 0.14f, 0.70f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.18f, 0.19f, 0.24f, 0.80f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.22f, 0.24f, 0.30f, 0.90f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.03f, 0.04f, 0.06f, 0.90f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.08f, 0.09f, 0.12f, 0.95f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.02f, 0.03f, 0.05f, 0.70f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.04f, 0.05f, 0.07f, 0.90f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.02f, 0.03f, 0.05f, 0.60f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(1.00f, 1.00f, 1.00f, 0.25f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.40f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.60f);
    colors[ImGuiCol_CheckMark] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(1.00f, 1.00f, 1.00f, 0.45f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.75f);
    colors[ImGuiCol_Button] = ImVec4(0.10f, 0.11f, 0.15f, 0.80f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.22f, 0.24f, 0.30f, 0.90f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.30f, 0.32f, 0.38f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.12f, 0.13f, 0.17f, 0.80f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.20f, 0.22f, 0.28f, 0.90f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.28f, 0.30f, 0.36f, 1.00f);
    colors[ImGuiCol_Separator] = ImVec4(1.00f, 1.00f, 1.00f, 0.12f);
    colors[ImGuiCol_SeparatorHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.25f);
    colors[ImGuiCol_SeparatorActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.40f);
    colors[ImGuiCol_ResizeGrip] = ImVec4(1.00f, 1.00f, 1.00f, 0.15f);
    colors[ImGuiCol_ResizeGripHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.30f);
    colors[ImGuiCol_ResizeGripActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.50f);
    colors[ImGuiCol_Tab] = ImVec4(0.08f, 0.09f, 0.12f, 0.80f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.20f, 0.22f, 0.28f, 0.90f);
    colors[ImGuiCol_TabActive] = ImVec4(0.14f, 0.16f, 0.20f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.05f, 0.06f, 0.08f, 0.70f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.10f, 0.11f, 0.14f, 0.90f);
    colors[ImGuiCol_DockingPreview] = ImVec4(1.00f, 1.00f, 1.00f, 0.20f);
    colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.02f, 0.03f, 0.05f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(1.00f, 1.00f, 1.00f, 0.90f);
    colors[ImGuiCol_PlotLinesHovered] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_PlotHistogram] = ImVec4(1.00f, 1.00f, 1.00f, 0.90f);
    colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.08f, 0.09f, 0.12f, 0.90f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(1.00f, 1.00f, 1.00f, 0.18f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(1.00f, 1.00f, 1.00f, 0.10f);
    colors[ImGuiCol_TableRowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.00f, 1.00f, 1.00f, 0.04f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(1.00f, 1.00f, 1.00f, 0.20f);
    colors[ImGuiCol_DragDropTarget] = ImVec4(1.00f, 1.00f, 1.00f, 0.35f);
    colors[ImGuiCol_NavHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.90f);
    colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
    colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.40f);
    colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.50f);
}

}
