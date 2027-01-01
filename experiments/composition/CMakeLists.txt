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
function(desktop_target name source resources)
    add_executable(${name} ${source} ${resources})
    target_include_directories(${name} PRIVATE ${PROJECT_SOURCE_DIR}/src)
    target_compile_features(${name} PRIVATE cxx_std_20)
    target_compile_definitions(${name} PRIVATE VK_USE_PLATFORM_WIN32_KHR NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    target_link_libraries(${name} PRIVATE kumihimo::vulkan user32)
    add_custom_target(${name}_assets
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${name}>/shaders"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${KUMIHIMO_VULKAN_PRIMITIVE_SHADERS}
            "$<TARGET_FILE_DIR:${name}>/shaders"
        DEPENDS kumihimo_vulkan_shaders VERBATIM)
    add_dependencies(${name} ${name}_assets)
endfunction()
desktop_target(composition main.cpp controls.rc)
desktop_target(classic ../../src/platform/classic.cpp ../../src/platform/controls.rc)
target_link_libraries(classic PRIVATE backgammon)
