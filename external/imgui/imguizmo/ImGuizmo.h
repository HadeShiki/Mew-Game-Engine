#pragma once

#include <imgui.h>

namespace ImGuizmo {

enum OPERATION {
    TRANSLATE,
    ROTATE,
    SCALE,
    BOUNDS
};

enum MODE {
    LOCAL,
    WORLD
};

void SetDrawList(ImDrawList* draw_list);
void SetRect(float x, float y, float width, float height);
void SetOrthographic(bool b);
void SetViewMatrix(float* view);
void SetProjectionMatrix(float* projection);
void SetModelMatrix(float* model);

void Manipulate(float* view, float* projection, OPERATION operation, MODE mode, float* matrix, float* delta = NULL, float* snap = NULL, float* localBounds = NULL, float* boundsSnap = NULL);
bool DecomposeMatrixToComponents(const float* matrix, float* translation, float* rotation, float* scale);
void RecomposeMatrixFromComponents(const float* translation, const float* rotation, const float* scale, float* matrix);

void ViewManipulate(float* view, float length, ImVec2 position, ImVec2 size, ImU32 backgroundColor);

}
