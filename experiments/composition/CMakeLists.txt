cmake_minimum_required(VERSION 3.23)
if(NOT WIN32)
    message(FATAL_ERROR "BG_COMPOSITION needs Win32")
endif()
include(FetchContent)
set(KUMIHIMO_BUILD_VULKAN ON)
set(KUMIHIMO_BUILD_AGENT_RPC OFF)
set(KUMIHIMO_BUILD_DEFAULT_FONTS ON)
set(KUMIHIMO_BUILD_FONTS_BUILTIN ON)
FetchContent_Declare(kumihimo
    GIT_REPOSITORY https://github.com/animu-sphere/kumihimo.git
    GIT_TAG 2a354a5d019c81770132a2d6f0960b43a7f0bbd4)
FetchContent_MakeAvailable(kumihimo)
enable_language(RC)
function(desktop_target name source resources view)
    get_filename_component(view_name "${view}" NAME_WE)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${view}")
    file(READ "${view}" view_source)
    configure_file(view.hpp.in "${view_name}.kumihimo.hpp" @ONLY)

    add_executable(${name} ${source} ${resources} ../../src/platform/resources/icon.rc)
    target_include_directories(${name} PRIVATE ${PROJECT_SOURCE_DIR}/src ${CMAKE_CURRENT_BINARY_DIR})
    target_compile_features(${name} PRIVATE cxx_std_20)
    target_compile_definitions(${name} PRIVATE VK_USE_PLATFORM_WIN32_KHR NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    target_link_libraries(${name} PRIVATE kumihimo::vulkan kumihimo::fonts_builtin kumihimo::default_fonts user32)
    add_custom_target(${name}_assets
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${name}>/shaders"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${KUMIHIMO_VULKAN_PRIMITIVE_SHADERS}
            "$<TARGET_FILE_DIR:${name}>/shaders"
        DEPENDS kumihimo_vulkan_shaders VERBATIM)
    add_dependencies(${name} ${name}_assets)
endfunction()
desktop_target(composition main.cpp controls.rc probe.kumihimo)
desktop_target(classic ../../src/platform/classic.cpp ../../src/platform/controls.rc ../../src/ui/classic.kumihimo)
target_link_libraries(classic PRIVATE backgammon)

if(BUILD_TESTING)
    add_executable(hud_tests ../../tests/hud.cpp)
    target_include_directories(hud_tests PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
    target_compile_definitions(hud_tests PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_compile_options(hud_tests PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)
    target_link_libraries(hud_tests PRIVATE backgammon kumihimo::fonts_builtin kumihimo::default_fonts)
    add_test(NAME desktop.hud COMMAND hud_tests
        "${kumihimo_SOURCE_DIR}/third_party/fonts/noto-sans-jp")
endif()

if(BG_PACKAGE)
    install(CODE [[
        if(NOT CMAKE_INSTALL_CONFIG_NAME STREQUAL "Release")
            message(FATAL_ERROR "Package the Release configuration only")
        endif()
    ]] COMPONENT Game)
    foreach(family inter jetbrains-mono)
        install(FILES "${kumihimo_SOURCE_DIR}/third_party/fonts/${family}/OFL.txt"
            DESTINATION licenses/${family} COMPONENT Game)
    endforeach()
    install(TARGETS classic RUNTIME DESTINATION . COMPONENT Game)
    install(FILES ${KUMIHIMO_VULKAN_PRIMITIVE_SHADERS} DESTINATION shaders COMPONENT Game)
    install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" "${PROJECT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
        "${PROJECT_SOURCE_DIR}/docs/development/PLAY.txt" DESTINATION . COMPONENT Game)
    install(FILES "${kumihimo_SOURCE_DIR}/LICENSE" "${kumihimo_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
        DESTINATION licenses/Kumihimo COMPONENT Game)
endif()
