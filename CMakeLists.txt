cmake_minimum_required(VERSION 3.23)
project(reakory2 VERSION 0.0.1)

set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (SANS)
  set(CMAKE_CXX_FLAGS -fsanitize=address,undefined)
  set(CMAKE_C_FLAGS -fsanitize=address,undefined)
endif()

if (CMAKE_CXX_COMPILER_ID MATCHES "MSVC") # not sure if this project will build on msvc but regardless, ill set this flags for it just in case
  set(CMAKE_C_FLAGS_RELEASE "/O2 /DNDEBUG" CACHE STRING "" FORCE)
else()
  set(CMAKE_C_FLAGS_RELEASE "-O2 -DNDEBUG" CACHE STRING "" FORCE)
endif()

add_library(renderer_stb_image OBJECT
  src/Renderer/stb_image.h
  src/Renderer/stb_image.c
)
target_include_directories(renderer_stb_image PUBLIC src/Renderer)

set(STRIP_PROGRAM_EXE "")
if (CMAKE_BUILD_TYPE STREQUAL "Release")
  if (CMAKE_CXX_COMPILER_ID MATCHES "MSVC") # not sure if this project will build on msvc but regardless, ill set this flags for it just in case
    set(CMAKE_C_FLAGS_RELEASE "/O2 /DNDEBUG /LTCG /ZI" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS_RELEASE "/O2 /DNDEBUG /LTCG /EHsc /MT /ZI" CACHE STRING "" FORCE)
  else()
    set(static_libcxx "")
    set(dbg_info "")
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU")
      set(static_libcxx "-stdlib=libstdc++ -static-libstdc++")
      set(dbg_info "-g3")
      find_program(STRIP_PROGRAM strip)
      set(STRIP_PROGRAM_EXE "strip${CMAKE_EXECUTABLE_SUFFIX}")
    elseif (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
      set(static_libcxx "-stdlib=libc++ -static-libstdc++")
      set(dbg_info "-g -gmodules")
      find_program(STRIP_PROGRAM llvm-strip)
      set(STRIP_PROGRAM_EXE "llvm-strip${CMAKE_EXECUTABLE_SUFFIX}")
    endif()
    set(CMAKE_C_FLAGS_RELEASE "-O2 -DNDEBUG -flto ${dbg_info}" CACHE STRING "" FORCE)
    set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG -flto ${static_libcxx} ${dbg_info}" CACHE STRING "" FORCE)
    # add_link_options("$<$<CONFIG:RELEASE>:${static_libcxx}>")
  endif()
endif()

include(deps/ext.cmake)
add_subdirectory(src/BuildTools)

if (CMAKE_BUILD_TYPE STREQUAL "Release")
  add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/built_assets/TranslationMessages.h ${CMAKE_CURRENT_BINARY_DIR}/built_assets/TranslationMessages.cpp
    COMMAND translator ${CMAKE_CURRENT_BINARY_DIR}/built_assets/TranslationMessages ${CMAKE_CURRENT_SOURCE_DIR}/assets/translations/pl_PL.json ${CMAKE_CURRENT_SOURCE_DIR}/assets/translations/en_US.json

    DEPENDS
      translator
      assets/translations/pl_PL.json
      assets/translations/en_US.json
    VERBATIM
  )
  add_custom_target(TranslationMessages_file DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/built_assets/TranslationMessages.cpp)
  add_library(TranslationMessages STATIC ${CMAKE_CURRENT_BINARY_DIR}/built_assets/TranslationMessages.cpp)
  add_dependencies(TranslationMessages TranslationMessages_file)
  target_include_directories(TranslationMessages PUBLIC ${CMAKE_CURRENT_BINARY_DIR}/built_assets/)
endif()

bytepack_(
  OUTPUT shaders
  SOURCES
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/text.vs
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/text.fs
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/selection_bb.vs
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/selection_bb.fs
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/simple.vs
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/simple.fs
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/skybox.vs
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/skybox.fs
   # ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/skinless.vs
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/skinning.vs
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/skinning.fs
)

bytepack_(
  OUTPUT staticassets_scene
  SOURCES
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/example/scene.json
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/example/skybox.png
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/example/excel_sheets/data.xlsx
)

imgpack_(
  OUTPUT images
  CHANNELS 4
  FLIP y
  SOURCES
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/images/icons.png
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/images/keybind_icons.png
   ${CMAKE_CURRENT_SOURCE_DIR}/assets/images/placeholder.png
)

bytepack_(
  OUTPUT images_bigger
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/assets/images/scene_new.png
    ${CMAKE_CURRENT_SOURCE_DIR}/assets/images/font.png
)

imgpack_(
  OUTPUT icon_img
  CHANNELS 4
  FLIP n
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/assets/images/icon.png
)

imgpack_(
  OUTPUT placeholder_icon_img
  CHANNELS 4
  FLIP n
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/assets/images/placeholder2.png
)

bytepack_(
  OUTPUT lua_cpml
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/init.lua
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/modules/color.lua
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/modules/constants.lua
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/modules/intersect.lua
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/modules/mat4.lua
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/modules/mesh.lua
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/modules/octree.lua
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/modules/quat.lua
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/modules/simplex.lua
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/modules/utils.lua
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/modules/vec2.lua
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/modules/vec3.lua
)

add_library(pfd OBJECT
  src/Components/pfd/pfd.cpp
  src/Components/pfd/pfd.hpp
  deps/portable-file-dialogs.h
)

target_include_directories(pfd PUBLIC src/Components/pfd PRIVATE deps)

# add_library(formulator OBJECT
#   src/Components/Formulator/Formulator.cpp
#   src/Components/Formulator/Formulator.hpp
#   src/Components/Formulator/Any_and_Pool.hpp
# )
#
# target_include_directories(formulator PUBLIC src/Components/Formulator)

# add_library(imNodedit STATIC
#   src/ImNodedit/ImNodedit.cpp
#   src/ImNodedit/ImNodedit.hpp
# )
#
# target_link_libraries(imNodedit PUBLIC imgui)
# target_include_directories(imNodedit PUBLIC src/ImNodedit)

add_library(pch_core STATIC
  src/precompiled_headers/core.hpp
  src/precompiled_headers/core.cpp
)
target_include_directories(pch_core PUBLIC src/precompiled_headers)
target_precompile_headers(pch_core PUBLIC src/precompiled_headers/core.hpp)

# add_library(allocators STATIC
#   src/Components/Allocators/Arena.cpp
#   src/Components/Allocators/Arena.hpp
# )
# target_include_directories(allocators PUBLIC src/Components/Allocators)
# target_link_libraries(allocators PUBLIC mimalloc-static)

add_library(logging STATIC
  src/Components/Logging/Logging.cpp
  src/Components/Logging/Logging.hpp
)

add_library(Sheet STATIC
  src/Components/Sheet/Sheet.cpp
  src/Components/Sheet/Sheet.hpp
)

target_include_directories(Sheet PUBLIC src/Components/Sheet PRIVATE ${OpenXLSX_INCLUDES})
target_link_libraries(Sheet PUBLIC pch_core PRIVATE OpenXLSX::OpenXLSX)

add_library(translations STATIC
  src/Components/Logging/Translations.cpp
  src/Components/Logging/Translations.hpp
)

target_include_directories(translations PUBLIC src/Components/Logging)
target_link_libraries(translations PUBLIC pch_core yyjson mimalloc-static)
if (CMAKE_BUILD_TYPE STREQUAL "Release")
  target_link_libraries(translations PUBLIC TranslationMessages)
endif()
# target_precompile_headers(translations REUSE_FROM pch_core)

target_include_directories(logging PUBLIC src/Components/Logging)
target_link_libraries(logging PUBLIC translations fmt::fmt)
# target_precompile_headers(logging REUSE_FROM pch_core)
target_precompile_headers(logging PUBLIC src/Components/Logging/Logging.hpp)

target_precompile_headers(translations REUSE_FROM logging)

add_library(fileutils STATIC
  src/Components/FileUtils/FileUtils.cpp
  src/Components/FileUtils/FileUtils.hpp
)
target_include_directories(fileutils PUBLIC
  src/Components/FileUtils
  src/Components
)

add_library(renderer STATIC
  src/Renderer/Renderer.cpp
  src/Renderer/Renderer_impl.cpp
  src/Renderer/Renderer.hpp
  src/Renderer/Renderer_internal.hpp
)
target_include_directories(renderer PUBLIC
  src/Renderer
  src/Components
)
target_link_libraries(renderer
  PRIVATE
  placeholder_icon_img glad imgui
  PUBLIC
  glfw logging fileutils imguizmo renderer_stb_image
)
# target_precompile_headers(renderer REUSE_FROM pch_core)
target_precompile_headers(renderer REUSE_FROM logging)

add_library(renderer_model STATIC
  src/Renderer/Model.cpp
  src/Renderer/Model.hpp
  src/Renderer/AssimpGLMHelpers.hpp
)
target_include_directories(renderer_model PUBLIC
  src/Renderer
  src/Components
)
target_link_libraries(renderer_model PUBLIC glad glm::glm fileutils renderer assimp PRIVATE logging assimp glfw)
target_precompile_headers(renderer_model REUSE_FROM logging)

# add_library(NodeEditor STATIC
#   src/NodeEditor/NodeEditor.cpp
#   src/NodeEditor/NodeEditor.hpp
# )
#
# target_link_libraries(NodeEditor PUBLIC imNodedit formulator)
# target_include_directories(NodeEditor PUBLIC src/NodeEditor)

add_library(Scene_resource_manager STATIC
  src/Scene/ResourceManager.hpp
  src/Scene/ResourceManager.cpp
)
target_include_directories(Scene_resource_manager PUBLIC src/Scene/)
target_link_libraries(Scene_resource_manager PUBLIC logging renderer renderer_model fileutils)
target_precompile_headers(Scene_resource_manager REUSE_FROM logging)

add_library(Scene_object_pool STATIC
  src/Scene/Scene.hpp
  src/Scene/ObjectPool.hpp
  src/Scene/ObjectPool.cpp
)
target_include_directories(Scene_object_pool PUBLIC src/Scene/)
target_link_libraries(Scene_object_pool PUBLIC logging Scene_resource_manager LuaBindings PRIVATE Sheet renderer glad)
target_precompile_headers(Scene_object_pool REUSE_FROM logging)

add_library(LuaBindings STATIC
  src/Components/LuaBindings/LuaBindings.cpp
  src/Components/LuaBindings/LuaBindings.hpp
)
target_include_directories(LuaBindings PUBLIC src/Components/LuaBindings)
target_link_libraries(LuaBindings PUBLIC lua lua_cpml logging)

add_library(Scene STATIC
  src/Scene/Scene.hpp
  src/Scene/Scene.cpp
  src/Scene/LuaAccess.cpp
  src/Scene/Loader.cpp
  # src/Scene/LuaAccess.hpp
)
target_include_directories(Scene PUBLIC src/Scene/)
target_link_libraries(Scene PUBLIC logging renderer renderer_model fileutils glm::glm Scene_resource_manager Scene_object_pool LuaBindings Sheet PRIVATE imgui imguizmo staticassets_scene shaders glad imgui images images_bigger)
target_precompile_headers(Scene REUSE_FROM logging)

bytepack_(
  OUTPUT layout_ini
  SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/assets/imgui.ini
)

bytepack_(
  OUTPUT Licenses
  DIRNAME TRUE
  SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/lua_cmake/lua/LICENSE.txt
    ${bzip2_SOURCE_DIR}/LICENSE
    ${zstd_SOURCE_DIR}/LICENSE
    ${zlib_SOURCE_DIR}/LICENSE
    ${mimalloc_SOURCE_DIR}/LICENSE
    ${fmt_SOURCE_DIR}/LICENSE
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/sqlite3_cmake/src/PUBLIC_DOMAIN.txt
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/yyjson/LICENSE
    ${glm_SOURCE_DIR}/copying.txt
    ${glfw3_SOURCE_DIR}/LICENSE.md
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/glad/LICENSE.txt
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/imgui/LICENSE.txt
    ${imguizmo_SOURCE_DIR}/LICENSE
    ${assimp_SOURCE_DIR}/LICENSE
    ${libzip_SOURCE_DIR}/LICENSE
    ${OpenXLSX_SOURCE_DIR}/LICENSE.md
    ${CMAKE_CURRENT_SOURCE_DIR}/deps/cpml/LICENSE.md
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/FontsAwesome/FontAwesome/LICENSE.txt
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/FontsAwesome/Roboto/OFL.txt
    ${CrashCatch_SOURCE_DIR}/LICENSE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Renderer/FontsAwesome/IconsFontAwesome6/LICENSE.txt
)

add_library(LicenseVersions STATIC
  src/LicenseVersions.cpp
  src/LicenseVersions.hpp
)
target_include_directories(LicenseVersions PUBLIC src)
target_link_libraries(LicenseVersions PRIVATE lua bzip2 libzstd_static zlibstatic sqlite3 yyjson glm::glm glfw glad imgui yyjson)

add_library(App STATIC
  src/App.hpp
  src/App.cpp
  src/App_gui.cpp
  src/App_popups.cpp
)
target_include_directories(App PUBLIC src)
target_link_libraries(App PRIVATE pfd libzip::zip sqlite3 Licenses LicenseVersions CrashCatch PUBLIC Scene icon_img logging renderer imgui fileutils images images_bigger mimalloc-static layout_ini)
target_precompile_headers(App REUSE_FROM logging)
target_compile_definitions(App PUBLIC BOOST_STACKTRACE_LINK=1 BOOST_STACKTRACE_USE_WINDBG=1)

if (CMAKE_BUILD_TYPE STREQUAL "Release")
  set(exe_sources src/main.cpp)
  if (WIN32)

    enable_language(RC)
    include(CMakeDetermineRCCompiler)

    if(MINGW)
        set(CMAKE_RC_COMPILER_INIT windres)
        set(CMAKE_RC_COMPILE_OBJECT "<CMAKE_RC_COMPILER> <FLAGS> -O coff <DEFINES> -I${CMAKE_CURRENT_SOURCE_DIR} -i <SOURCE> -o <OBJECT>")
    endif()

    list(APPEND exe_sources src/app.rc)
    set_property(SOURCE /src/app.rc APPEND PROPERTY OBJECT_DEPENDS
      /assets/images/icon.ico
    )
  endif()
  add_executable(main WIN32 ${exe_sources})
else()
  add_executable(main src/main.cpp)
endif()
target_link_libraries(main PRIVATE App)
# target_include_directories(main PRIVATE src src/Components)
# target_precompile_headers(main REUSE_FROM pch_core)
target_precompile_headers(main REUSE_FROM logging)

if (CMAKE_BUILD_TYPE STREQUAL "Release" AND STRIP_PROGRAM)
  add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/reaktory${CMAKE_EXECUTABLE_SUFFIX}
    COMMAND ${STRIP_PROGRAM_EXE} ${CMAKE_CURRENT_BINARY_DIR}/main${CMAKE_EXECUTABLE_SUFFIX} -o ${CMAKE_CURRENT_BINARY_DIR}/reaktory${CMAKE_EXECUTABLE_SUFFIX}

    DEPENDS
      main
    VERBATIM
  )

  add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/reaktory.debug
    COMMAND ${STRIP_PROGRAM_EXE} --only-keep-debug ${CMAKE_CURRENT_BINARY_DIR}/main${CMAKE_EXECUTABLE_SUFFIX} -o reaktory.debug

    DEPENDS
      main
    VERBATIM
  )

  add_custom_target(dependon_reaktory_debug DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/reaktory.debug)
  add_custom_target(dependon_main_without_symbols DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/reaktory${CMAKE_EXECUTABLE_SUFFIX})
  add_library(dummy OBJECT deps/dummy.c)
  add_dependencies(dummy
    dependon_reaktory_debug
    dependon_main_without_symbols
  )
endif()
