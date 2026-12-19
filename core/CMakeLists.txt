find_package(Vulkan REQUIRED)

include(FetchContent)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
)

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${Vulkan_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/external/glm
)

add_executable(mew
    src/main.cpp
    src/Logger.cpp
    src/Clock.cpp
    src/Window.cpp
    src/Input.cpp
    src/VkContext.cpp
    src/Swapchain.cpp
    src/CommandPool.cpp
    src/FrameResources.cpp
    src/Renderer.cpp
    src/Camera2D.cpp
    src/ECS.cpp
    src/resource/Resource.cpp
    src/App.cpp
)

target_link_libraries(mew
    PRIVATE
    Vulkan::Vulkan
    glfw
)

if(MSVC)
    target_compile_options(mew PRIVATE /W4 /WX /permissive-)
else()
    target_compile_options(mew PRIVATE -Wall -Wextra -Werror)
endif()
