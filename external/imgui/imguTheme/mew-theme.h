#pragma once

#include <imgui.h>

namespace mew {

inline void ApplyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowPadding = ImVec2(12.0f, 12.0f);
    style.WindowRounding = 6.0f;
    style.WindowBorderSize = 1.0f;
    style.FramePadding = ImVec2(8.0f, 6.0f);
    style.FrameRounding = 6.0f;
    style.FrameBorderSize = 1.0f;
    style.ItemSpacing = ImVec2(10.0f, 8.0f);
    style.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
    style.IndentSpacing = 22.0f;
    style.ScrollbarSize = 12.0f;
    style.ScrollbarRounding = 4.0f;
    style.GrabMinSize = 12.0f;
    style.GrabRounding = 4.0f;
    style.TabRounding = 4.0f;
    style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
    style.DisplayWindowPadding = ImVec2(20.0f, 20.0f);
    style.DisplaySafeAreaPadding = ImVec2(16.0f, 16.0f);
    style.AntiAliasedLines = true;
    style.AntiAliasedFill = true;
    style.CurveTessellationTol = 1.25f;

    ImVec4* colors = style.Colors;

    colors[ImGuiCol_Text] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.47f, 0.49f, 0.53f, 1.00f);
    colors[ImGuiCol_WindowBg] = ImVec4(0.035f, 0.039f, 0.047f, 0.82f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.055f, 0.063f, 0.075f, 0.62f);
    colors[ImGuiCol_PopupBg] = ImVec4(0.043f, 0.051f, 0.063f, 0.90f);
    colors[ImGuiCol_Border] = ImVec4(1.00f, 1.00f, 1.00f, 0.16f);
    colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.063f, 0.071f, 0.086f, 0.72f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.118f, 0.129f, 0.157f, 0.82f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.157f, 0.173f, 0.204f, 0.90f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.024f, 0.027f, 0.035f, 0.92f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.055f, 0.063f, 0.078f, 0.96f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.016f, 0.020f, 0.027f, 0.72f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.035f, 0.039f, 0.047f, 0.92f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.016f, 0.020f, 0.027f, 0.62f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(1.00f, 1.00f, 1.00f, 0.22f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.36f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.56f);
    colors[ImGuiCol_CheckMark] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(1.00f, 1.00f, 1.00f, 0.42f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.72f);
    colors[ImGuiCol_Button] = ImVec4(0.063f, 0.071f, 0.090f, 0.82f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.145f, 0.161f, 0.196f, 0.92f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.216f, 0.235f, 0.282f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.078f, 0.086f, 0.110f, 0.82f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.145f, 0.161f, 0.196f, 0.92f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.216f, 0.235f, 0.282f, 1.00f);
    colors[ImGuiCol_Separator] = ImVec4(1.00f, 1.00f, 1.00f, 0.10f);
    colors[ImGuiCol_SeparatorHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.22f);
    colors[ImGuiCol_SeparatorActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.36f);
    colors[ImGuiCol_ResizeGrip] = ImVec4(1.00f, 1.00f, 1.00f, 0.12f);
    colors[ImGuiCol_ResizeGripHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.26f);
    colors[ImGuiCol_ResizeGripActive] = ImVec4(1.00f, 1.00f, 1.00f, 0.46f);
    colors[ImGuiCol_Tab] = ImVec4(0.055f, 0.063f, 0.078f, 0.82f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.145f, 0.161f, 0.196f, 0.92f);
    colors[ImGuiCol_TabActive] = ImVec4(0.094f, 0.106f, 0.133f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.035f, 0.039f, 0.047f, 0.72f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.063f, 0.071f, 0.086f, 0.88f);
    colors[ImGuiCol_DockingPreview] = ImVec4(1.00f, 1.00f, 1.00f, 0.18f);
    colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.024f, 0.027f, 0.035f, 1.00f);
    colors[ImGuiCol_PlotLines] = ImVec4(0.749f, 0.765f, 0.800f, 1.00f);
    colors[ImGuiCol_PlotLinesHovered] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_PlotHistogram] = ImVec4(0.749f, 0.765f, 0.800f, 1.00f);
    colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_TableHeaderBg] = ImVec4(0.055f, 0.063f, 0.078f, 0.92f);
    colors[ImGuiCol_TableBorderStrong] = ImVec4(1.00f, 1.00f, 1.00f, 0.16f);
    colors[ImGuiCol_TableBorderLight] = ImVec4(1.00f, 1.00f, 1.00f, 0.08f);
    colors[ImGuiCol_TableRowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.00f, 1.00f, 1.00f, 0.03f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(1.00f, 1.00f, 1.00f, 0.18f);
    colors[ImGuiCol_DragDropTarget] = ImVec4(1.00f, 1.00f, 1.00f, 0.32f);
    colors[ImGuiCol_NavHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.90f);
    colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
    colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.42f);
    colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.52f);
}

}
