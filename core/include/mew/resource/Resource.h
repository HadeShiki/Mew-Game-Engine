#pragma once

#include "mew/core/Types.h"

#include <string>
#include <string_view>
#include <unordered_map>

struct Texture {
    u32 id = 0;
    i32 width = 0;
    i32 height = 0;
};

struct Shader {
    u32 id = 0;
};

struct Font {
    u32 id = 0;
};

class ResourceLoader {
public:
    static Texture loadTexture(std::string_view path);
    static Shader loadShader(std::string_view vertPath, std::string_view fragPath);
    static Font loadFont(std::string_view path, f32 size);

private:
    ResourceLoader() = delete;
};
