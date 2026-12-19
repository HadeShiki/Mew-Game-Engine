#include "ImGuizmo.h"

#include <cmath>
#include <algorithm>

namespace ImGuizmo {

static const float ZPI = 3.14159265358979323846f;
static const float ZTWO_PI = ZPI * 2.0f;
static const float ZHALF_PI = ZPI / 2.0f;
static const float ZQUARTER_PI = ZPI / 4.0f;

static inline float Clamp(float value, float min, float max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

static inline float Saturate(float value) {
    return Clamp(value, 0.0f, 1.0f);
}

struct Mat4 {
    float m[16];

    float& operator[](int i) { return m[i]; }
    const float& operator[](int i) const { return m[i]; }
};

static inline Mat4 Identity() {
    Mat4 m;
    for (int i = 0; i < 16; ++i) m.m[i] = 0.0f;
    m.m[0] = 1.0f; m.m[5] = 1.0f; m.m[10] = 1.0f; m.m[15] = 1.0f;
    return m;
}

static inline Mat4 Multiply(const Mat4& a, const Mat4& b) {
    Mat4 r;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            r.m[i * 4 + j] = a.m[i * 4 + 0] * b.m[0 * 4 + j] +
                             a.m[i * 4 + 1] * b.m[1 * 4 + j] +
                             a.m[i * 4 + 2] * b.m[2 * 4 + j] +
                             a.m[i * 4 + 3] * b.m[3 * 4 + j];
        }
    }
    return r;
}

static inline Mat4 Translation(float x, float y, float z) {
    Mat4 m = Identity();
    m.m[12] = x; m.m[13] = y; m.m[14] = z;
    return m;
}

static inline Mat4 Scale(float x, float y, float z) {
    Mat4 m = Identity();
    m.m[0] = x; m.m[5] = y; m.m[10] = z;
    return m;
}

static inline Mat4 RotationX(float angle) {
    Mat4 m = Identity();
    float c = cosf(angle), s = sinf(angle);
    m.m[5] = c; m.m[6] = -s; m.m[9] = s; m.m[10] = c;
    return m;
}

static inline Mat4 RotationY(float angle) {
    Mat4 m = Identity();
    float c = cosf(angle), s = sinf(angle);
    m.m[0] = c; m.m[2] = s; m.m[8] = -s; m.m[10] = c;
    return m;
}

static inline Mat4 RotationZ(float angle) {
    Mat4 m = Identity();
    float c = cosf(angle), s = sinf(angle);
    m.m[0] = c; m.m[1] = -s; m.m[4] = s; m.m[5] = c;
    return m;
}

static inline Mat4 Rotation(float angle, float x, float y, float z) {
    float c = cosf(angle), s = sinf(angle);
    float t = 1.0f - c;
    Mat4 m;
    m.m[0]  = c + x * x * t;
    m.m[1]  = x * y * t - z * s;
    m.m[2]  = x * z * t + y * s;
    m.m[3]  = 0.0f;
    m.m[4]  = y * x * t + z * s;
    m.m[5]  = c + y * y * t;
    m.m[6]  = y * z * t - x * s;
    m.m[7]  = 0.0f;
    m.m[8]  = z * x * t - y * s;
    m.m[9]  = z * y * t + x * s;
    m.m[10] = c + z * z * t;
    m.m[11] = 0.0f;
    m.m[12] = 0.0f; m.m[13] = 0.0f; m.m[14] = 0.0f; m.m[15] = 1.0f;
    return m;
}

struct Vec3 {
    float x, y, z;

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(float s) const { return {x / s, y / s, z / s}; }
};

static inline float Dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline Vec3 Cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

static inline float Length(const Vec3& v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

static inline Vec3 Normalize(const Vec3& v) {
    float l = Length(v);
    if (l < 1e-6f) return {0.0f, 0.0f, 0.0f};
    return v * (1.0f / l);
}

static inline void Mat4ToFloat(const Mat4& m, float* out) {
    for (int i = 0; i < 16; ++i) out[i] = m.m[i];
}

static inline Mat4 FloatToMat4(const float* in) {
    Mat4 m;
    for (int i = 0; i < 16; ++i) m.m[i] = in[i];
    return m;
}

static inline Mat4 Inverse(const Mat4& m) {
    Mat4 inv;
    float det = 0.0f;
    for (int i = 0; i < 4; ++i) {
        det += m.m[i] * (m.m[5 + ((i + 1) % 4)] * m.m[10 + ((i + 2) % 4)] * m.m[15 + ((i + 3) % 4)] +
                         m.m[9 + ((i + 1) % 4)] * m.m[13 + ((i + 2) % 4)] * m.m[1 + ((i + 3) % 4)] +
                         m.m[13 + ((i + 1) % 4)] * m.m[1 + ((i + 2) % 4)] * m.m[9 + ((i + 3) % 4)] -
                         m.m[13 + ((i + 1) % 4)] * m.m[10 + ((i + 2) % 4)] * m.m[1 + ((i + 3) % 4)] -
                         m.m[9 + ((i + 1) % 4)] * m.m[5 + ((i + 2) % 4)] * m.m[15 + ((i + 3) % 4)] -
                         m.m[5 + ((i + 1) % 4)] * m.m[13 + ((i + 2) % 4)] * m.m[9 + ((i + 3) % 4)]);
    }
    if (fabsf(det) < 1e-6f) return Identity();
    float invDet = 1.0f / det;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            int i1 = (i + 1) % 4, i2 = (i + 2) % 4, i3 = (i + 3) % 4;
            int j1 = (j + 1) % 4, j2 = (j + 2) % 4, j3 = (j + 3) % 4;
            inv.m[i * 4 + j] = invDet * (
                m.m[j1 * 4 + i1] * m.m[j2 * 4 + i2] * m.m[j3 * 4 + i3] +
                m.m[j2 * 4 + i2] * m.m[j3 * 4 + i3] * m.m[j1 * 4 + i1] +
                m.m[j3 * 4 + i3] * m.m[j1 * 4 + i1] * m.m[j2 * 4 + i2] -
                m.m[j3 * 4 + i3] * m.m[j2 * 4 + i2] * m.m[j1 * 4 + i1] -
                m.m[j2 * 4 + i2] * m.m[j1 * 4 + i1] * m.m[j3 * 4 + i3] -
                m.m[j1 * 4 + i1] * m.m[j3 * 4 + i3] * m.m[j2 * 4 + i2]
            );
        }
    }
    return inv;
}

static inline Mat4 Transpose(const Mat4& m) {
    Mat4 r;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            r.m[i * 4 + j] = m.m[j * 4 + i];
    return r;
}

static ImDrawList* GDrawList = nullptr;
static float GRect[4] = {0, 0, 0, 0};
static bool GOrthographic = false;
static Mat4 GViewMatrix, GProjectionMatrix, GModelMatrix;
static Mat4 GViewMatrixInverse, GProjectionMatrixInverse, GModelMatrixInverse;

static int GOperation = TRANSLATE;
static int GMode = LOCAL;

static float GTranslation[3] = {0, 0, 0};
static float GRotation[3] = {0, 0, 0};
static float GScale[3] = {1, 1, 1};

static float GTranslationDelta[3] = {0, 0, 0};
static float GRotationDelta[3] = {0, 0, 0};
static float GScaleDelta[3] = {1, 1, 1};

static bool GIsUsing = false;
static int GAxis = -1;
static int GAxisPicked = -1;
static float GMouseX = 0, GMouseY = 0;
static float GStartMouseX = 0, GStartMouseY = 0;
static Mat4 GStartModelMatrix;
static float GStartTranslation[3] = {0, 0, 0};
static float GStartRotation[3] = {0, 0, 0};
static float GStartScale[3] = {1, 1, 1};

static inline Vec3 GetScreenPos(const Vec3& worldPos) {
    float clip[4] = {
        worldPos.x * GProjectionMatrix.m[0] + worldPos.y * GProjectionMatrix.m[4] + worldPos.z * GProjectionMatrix.m[8] + GProjectionMatrix.m[12],
        worldPos.x * GProjectionMatrix.m[1] + worldPos.y * GProjectionMatrix.m[5] + worldPos.z * GProjectionMatrix.m[9] + GProjectionMatrix.m[13],
        worldPos.x * GProjectionMatrix.m[2] + worldPos.y * GProjectionMatrix.m[6] + worldPos.z * GProjectionMatrix.m[10] + GProjectionMatrix.m[14],
        worldPos.x * GProjectionMatrix.m[3] + worldPos.y * GProjectionMatrix.m[7] + worldPos.z * GProjectionMatrix.m[11] + GProjectionMatrix.m[15]
    };
    if (fabsf(clip[3]) < 1e-6f) return {0, 0, 0};
    float invW = 1.0f / clip[3];
    Vec3 ndc{clip[0] * invW, clip[1] * invW, clip[2] * invW};
    return {
        GRect[0] + (ndc.x + 1.0f) * 0.5f * GRect[2],
        GRect[1] + (1.0f - (ndc.y + 1.0f) * 0.5f) * GRect[3],
        ndc.z
    };
}

static inline Vec3 GetWorldPos(float screenX, float screenY, float depth) {
    float ndcX = (2.0f * (screenX - GRect[0]) / GRect[2] - 1.0f);
    float ndcY = (1.0f - 2.0f * (screenY - GRect[1]) / GRect[3]);
    float clip[4] = {ndcX, ndcY, depth, 1.0f};
    Mat4 invProj = GProjectionMatrixInverse;
    Mat4 invView = GViewMatrixInverse;
    Mat4 invVP = Multiply(invProj, invView);
    Vec3 eye{
        clip[0] * invVP.m[0] + clip[1] * invVP.m[4] + clip[2] * invVP.m[8] + clip[3] * invVP.m[12],
        clip[0] * invVP.m[1] + clip[1] * invVP.m[5] + clip[2] * invVP.m[9] + clip[3] * invVP.m[13],
        clip[0] * invVP.m[2] + clip[1] * invVP.m[6] + clip[2] * invVP.m[10] + clip[3] * invVP.m[14]
    };
    float w = clip[0] * invVP.m[3] + clip[1] * invVP.m[7] + clip[2] * invVP.m[11] + clip[3] * invVP.m[15];
    if (fabsf(w) < 1e-6f) return {0, 0, 0};
    return eye * (1.0f / w);
}

static inline int GetAxis(const Vec3& dir, const Vec3& origin, const Vec3& rayOrigin, const Vec3& rayDir) {
    Vec3 normal = Normalize(dir);
    float denom = Dot(rayDir, normal);
    if (fabsf(denom) < 1e-6f) return -1;
    Vec3 diff = origin - rayOrigin;
    float t = Dot(diff, normal) / denom;
    if (t < 0.0f) return -1;
    Vec3 point = rayOrigin + rayDir * t;
    Vec3 diff2 = point - origin;
    float dist = Length(diff2);
    return (dist < 0.1f) ? 1 : -1;
}

static void DrawGizmo(float* matrix) {
    Mat4 model = FloatToMat4(matrix);
    Vec3 translation{model.m[12], model.m[13], model.m[14]};
    Vec3 screen = GetScreenPos(translation);
    ImDrawList* dl = GDrawList;
    ImU32 colorX = IM_COL32(255, 0, 0, 255);
    ImU32 colorY = IM_COL32(0, 255, 0, 255);
    ImU32 colorZ = IM_COL32(0, 0, 255, 255);
    ImU32 colorCenter = IM_COL32(255, 255, 255, 255);

    dl->AddCircleFilled(ImVec2(screen.x, screen.y), 6.0f, colorCenter);

    Vec3 xAxis{model.m[0], model.m[4], model.m[8]};
    Vec3 yAxis{model.m[1], model.m[5], model.m[9]};
    Vec3 zAxis{model.m[2], model.m[6], model.m[10]};

    xAxis = Normalize(xAxis) * 0.15f;
    yAxis = Normalize(yAxis) * 0.15f;
    zAxis = Normalize(zAxis) * 0.15f;

    Vec3 tipX = translation + xAxis;
    Vec3 tipY = translation + yAxis;
    Vec3 tipZ = translation + zAxis;

    Vec3 sx = GetScreenPos(tipX);
    Vec3 sy = GetScreenPos(tipY);
    Vec3 sz = GetScreenPos(tipZ);

    dl->AddLine(ImVec2(screen.x, screen.y), ImVec2(sx.x, sx.y), colorX, 3.0f);
    dl->AddLine(ImVec2(screen.x, screen.y), ImVec2(sy.x, sy.y), colorY, 3.0f);
    dl->AddLine(ImVec2(screen.x, screen.y), ImVec2(sz.x, sz.y), colorZ, 3.0f);

    dl->AddCircleFilled(ImVec2(sx.x, sx.y), 5.0f, colorX);
    dl->AddCircleFilled(ImVec2(sy.x, sy.y), 5.0f, colorY);
    dl->AddCircleFilled(ImVec2(sz.x, sz.y), 5.0f, colorZ);

    char buf[64];
    snprintf(buf, sizeof(buf), "%.2f, %.2f, %.2f", translation.x, translation.y, translation.z);
    dl->AddText(ImVec2(screen.x + 10, screen.y + 10), colorCenter, buf);
}

void SetDrawList(ImDrawList* draw_list) { GDrawList = draw_list; }
void SetRect(float x, float y, float width, float height) {
    GRect[0] = x; GRect[1] = y; GRect[2] = width; GRect[3] = height;
}
void SetOrthographic(bool b) { GOrthographic = b; }
void SetViewMatrix(float* view) { GViewMatrix = FloatToMat4(view); GViewMatrixInverse = Inverse(GViewMatrix); }
void SetProjectionMatrix(float* projection) { GProjectionMatrix = FloatToMat4(projection); GProjectionMatrixInverse = Inverse(GProjectionMatrix); }
void SetModelMatrix(float* model) { GModelMatrix = FloatToMat4(model); GModelMatrixInverse = Inverse(GModelMatrix); }

bool DecomposeMatrixToComponents(const float* matrix, float* translation, float* rotation, float* scale) {
    Mat4 m = FloatToMat4(matrix);
    translation[0] = m.m[12]; translation[1] = m.m[13]; translation[2] = m.m[14];

    Vec3 sx{m.m[0], m.m[1], m.m[2]};
    Vec3 sy{m.m[4], m.m[5], m.m[6]};
    Vec3 sz{m.m[8], m.m[9], m.m[10]};

    scale[0] = Length(sx); scale[1] = Length(sy); scale[2] = Length(sz);

    if (scale[0] < 1e-6f) scale[0] = 1.0f;
    if (scale[1] < 1e-6f) scale[1] = 1.0f;
    if (scale[2] < 1e-6f) scale[2] = 1.0f;

    sx = Normalize(sx); sy = Normalize(sy); sz = Normalize(sz);

    float m00 = sx.x, m01 = sx.y, m02 = sx.z;
    float m10 = sy.x, m11 = sy.y, m12 = sy.z;
    float m20 = sz.x, m21 = sz.y, m22 = sz.z;
    (void)m20; (void)m10; (void)m11; (void)m21;

    float rotX = atan2f(-m12, m22);
    float rotY = atan2f(m02, sqrtf(m12 * m12 + m22 * m22));
    float rotZ = atan2f(-m01, m00);

    rotation[0] = rotX * 57.2957795f;
    rotation[1] = rotY * 57.2957795f;
    rotation[2] = rotZ * 57.2957795f;
    return true;
}

void RecomposeMatrixFromComponents(const float* translation, const float* rotation, const float* scale, float* matrix) {
    float rx = rotation[0] / 57.2957795f;
    float ry = rotation[1] / 57.2957795f;
    float rz = rotation[2] / 57.2957795f;

    Mat4 tx = Translation(translation[0], translation[1], translation[2]);
    Mat4 rxm = RotationX(rx);
    Mat4 rym = RotationY(ry);
    Mat4 rzm = RotationZ(rz);
    Mat4 sm = Scale(scale[0], scale[1], scale[2]);

    Mat4 rot = Multiply(Multiply(rxm, rym), rzm);
    Mat4 scaled = Multiply(rot, sm);
    Mat4 result = Multiply(tx, scaled);
    Mat4ToFloat(result, matrix);
}

void ViewManipulate(float* view, float length, ImVec2 position, ImVec2 size, ImU32 backgroundColor) {
    (void)view; (void)length; (void)position; (void)size; (void)backgroundColor;
}

void Manipulate(float* view, float* projection, OPERATION operation, MODE mode, float* matrix, float* delta, float* snap, float* localBounds, float* boundsSnap) {
    (void)view; (void)projection; (void)operation; (void)mode; (void)matrix; (void)delta; (void)snap; (void)localBounds; (void)boundsSnap;

    SetViewMatrix(view);
    SetProjectionMatrix(projection);
    SetModelMatrix(matrix);

    ImGuiIO& io = ImGui::GetIO();
    GMouseX = io.MousePos.x;
    GMouseY = io.MousePos.y;

    bool clicked = io.MouseClicked[0];
    bool released = io.MouseReleased[0];

    if (clicked && !GIsUsing) {
        GIsUsing = true;
        GStartMouseX = GMouseX;
        GStartMouseY = GMouseY;
        GStartModelMatrix = GModelMatrix;
        DecomposeMatrixToComponents(matrix, GStartTranslation, GStartRotation, GStartScale);
        GAxis = GAxisPicked;
    }

    if (GIsUsing) {
        float dx = GMouseX - GStartMouseX;
        float dy = GMouseY - GStartMouseY;

        if (operation == TRANSLATE) {
            float t[3] = {GStartTranslation[0], GStartTranslation[1], GStartTranslation[2]};
            float scale = 0.01f * Length(Vec3{t[0], t[1], t[2]});
            if (scale < 0.001f) scale = 0.001f;

            if (GAxis == 0) t[0] += dx * scale;
            else if (GAxis == 1) t[1] -= dy * scale;
            else if (GAxis == 2) t[2] += dx * scale;

            if (snap) {
                t[0] = roundf(t[0] / snap[0]) * snap[0];
                t[1] = roundf(t[1] / snap[1]) * snap[1];
                t[2] = roundf(t[2] / snap[2]) * snap[2];
            }

            if (delta) {
                delta[0] = t[0] - GStartTranslation[0];
                delta[1] = t[1] - GStartTranslation[1];
                delta[2] = t[2] - GStartTranslation[2];
            }

            RecomposeMatrixFromComponents(t, GStartRotation, GStartScale, matrix);
        } else if (operation == ROTATE) {
            float r[3] = {GStartRotation[0], GStartRotation[1], GStartRotation[2]};
            float speed = 0.5f;

            if (GAxis == 0) r[0] += dy * speed;
            else if (GAxis == 1) r[1] += dx * speed;
            else if (GAxis == 2) r[2] += dx * speed;

            if (snap) {
                r[0] = roundf(r[0] / snap[0]) * snap[0];
                r[1] = roundf(r[1] / snap[1]) * snap[1];
                r[2] = roundf(r[2] / snap[2]) * snap[2];
            }

            if (delta) {
                delta[0] = r[0] - GStartRotation[0];
                delta[1] = r[1] - GStartRotation[1];
                delta[2] = r[2] - GStartRotation[2];
            }

            RecomposeMatrixFromComponents(GStartTranslation, r, GStartScale, matrix);
        } else if (operation == SCALE) {
            float s[3] = {GStartScale[0], GStartScale[1], GStartScale[2]};
            float factor = 1.0f + dx * 0.01f;
            if (GAxis >= 0 && GAxis <= 2) {
                s[GAxis] *= factor;
                if (s[GAxis] < 0.001f) s[GAxis] = 0.001f;
            } else {
                s[0] *= factor; s[1] *= factor; s[2] *= factor;
                if (s[0] < 0.001f) { s[0] = 0.001f; s[1] = 0.001f; s[2] = 0.001f; }
            }

            if (delta) {
                delta[0] = s[0] - GStartScale[0];
                delta[1] = s[1] - GStartScale[1];
                delta[2] = s[2] - GStartScale[2];
            }

            RecomposeMatrixFromComponents(GStartTranslation, GStartRotation, s, matrix);
        }
    }

    if (released && GIsUsing) {
        GIsUsing = false;
        GAxis = -1;
    }

    if (matrix) {
        DrawGizmo(matrix);
    }
}

}
