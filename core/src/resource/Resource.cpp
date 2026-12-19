#include "mew/resource/Resource.h"

Texture ResourceLoader::loadTexture(std::string_view) {
    return Texture{};
}

Shader ResourceLoader::loadShader(std::string_view, std::string_view) {
    return Shader{};
}

Font ResourceLoader::loadFont(std::string_view, f32) {
    return Font{};
}
