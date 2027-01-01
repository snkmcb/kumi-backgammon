cmake_minimum_required(VERSION 3.23)
if(NOT WIN32)
    message(FATAL_ERROR "BG_COMPOSITION needs Win32")
endif()
include(FetchContent)
set(KUMIHIMO_BUILD_VULKAN ON)
set(KUMIHIMO_BUILD_AGENT_RPC OFF)
set(KUMIHIMO_BUILD_DEFAULT_FONTS OFF)
set(KUMIHIMO_BUILD_FONTS_BUILTIN OFF)
FetchContent_Declare(kumihimo
    GIT_REPOSITORY https://github.com/animu-sphere/kumihimo.git
    GIT_TAG 2a354a5d019c81770132a2d6f0960b43a7f0bbd4)
FetchContent_MakeAvailable(kumihimo)
enable_language(RC)
add_executable(composition main.cpp controls.rc)
target_compile_features(composition PRIVATE cxx_std_20)
target_compile_definitions(composition PRIVATE VK_USE_PLATFORM_WIN32_KHR NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_link_libraries(composition PRIVATE kumihimo::vulkan user32)
add_custom_target(composition_assets
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:composition>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${KUMIHIMO_VULKAN_PRIMITIVE_SHADERS}
        "$<TARGET_FILE_DIR:composition>/shaders"
    DEPENDS kumihimo_vulkan_shaders VERBATIM)
add_dependencies(composition composition_assets)
