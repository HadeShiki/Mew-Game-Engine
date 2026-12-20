find_package(Vulkan REQUIRED)

include(FetchContent)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.5.1
)

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/backend/src
    ${CMAKE_SOURCE_DIR}/external
    ${Vulkan_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/external/glm
    ${CMAKE_SOURCE_DIR}/external/vma
    ${CMAKE_SOURCE_DIR}/external/imgui
    ${IMGUI_SRC}
    ${IMGUI_BACKENDS}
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
    src/Camera3D.cpp
    src/ECS.cpp
    src/resource/Resource.cpp
    src/App.cpp
    src/ui/EditorUI.cpp

    ${IMGUI_SRC}/imgui.cpp
    ${IMGUI_SRC}/imgui_demo.cpp
    ${IMGUI_SRC}/imgui_draw.cpp
    ${IMGUI_SRC}/imgui_tables.cpp
    ${IMGUI_SRC}/imgui_widgets.cpp
    ${IMGUI_SRC}/imgui_spectrum.cpp

    ${IMGUI_BACKENDS}/imgui_impl_glfw.cpp
    ${IMGUI_BACKENDS}/imgui_impl_vulkan.cpp

    ${CMAKE_SOURCE_DIR}/external/imgui/imguizmo/ImGuizmo.cpp
    ${CMAKE_SOURCE_DIR}/external/imgui/imguizmoQuat/imGuIZMOquat.cpp

    ${CMAKE_SOURCE_DIR}/external/vma/vma_wrapper.cpp
)

target_link_libraries(mew
    PRIVATE
    Vulkan::Vulkan
    glfw
    ${RUST_LIB_FILE}
)

target_compile_definitions(mew PRIVATE IMGUI_DEFINE_MATH_OPERATORS)

if(MSVC)
    target_compile_options(mew PRIVATE /W4 /WX /permissive-)
    set_source_files_properties(
        ${CMAKE_SOURCE_DIR}/external/imgui/imguizmoQuat/imGuIZMOquat.cpp
        PROPERTIES COMPILE_OPTIONS "/w"
    )
else()
    target_compile_options(mew PRIVATE -Wall -Wextra -Werror)
    set_source_files_properties(
        ${CMAKE_SOURCE_DIR}/external/imgui/imguizmoQuat/imGuIZMOquat.cpp
        PROPERTIES COMPILE_OPTIONS "-w"
    )
endif()

# Copy Rust DLL next to executable on Windows
if(MSVC)
    add_custom_command(TARGET mew POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/backend/target/release/backend.dll
            $<TARGET_FILE_DIR:mew>
        COMMENT "Copying Rust backend DLL"
    )
endif()
