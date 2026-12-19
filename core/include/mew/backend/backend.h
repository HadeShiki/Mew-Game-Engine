#pragma once

#include <cstdint>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float x;
    float y;
    float z;
} BackendVec3;

typedef struct {
    uint32_t index;
    float world_m00;
    float world_m01;
    float world_m02;
    float world_m10;
    float world_m11;
    float world_m12;
    float world_m20;
    float world_m21;
    float world_m22;
    float position_x;
    float position_y;
    float position_z;
} BackendTransformOutput;

void backend_init(uint32_t width, uint32_t height);
uint32_t backend_create_entity(void);
void backend_destroy_entity(uint32_t id);
void backend_set_transform(
    uint32_t id,
    float x, float y, float z,
    float qx, float qy, float qz, float qw,
    float sx, float sy, float sz
);
void backend_set_parent(uint32_t child, uint32_t parent, int parent_valid);
void backend_update(double dt);
uint32_t backend_alive_count(void);
uint32_t backend_get_transform_count(void);
uint32_t backend_copy_transforms(BackendTransformOutput* out, uint32_t max_count);
void backend_shutdown(void);

#ifdef __cplusplus
}
#endif
