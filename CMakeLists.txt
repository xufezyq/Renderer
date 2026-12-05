cmake_minimum_required(VERSION 3.15)
project(FortuneRenderer LANGUAGES CXX)
 
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
 
# 项目本身的源文件：
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/source/*.cpp"
    "${CMAKE_SOURCE_DIR}/source/*.h"
    "${CMAKE_SOURCE_DIR}/source/*.hpp"
)

set(SCENE_NAMES
    refraction.xml
    scene.xml
    cornell_box.xml
    cornell_box_color_bleeding.xml
    cornell_box_glass.xml
    cornell_box_metal.xml
    cornell_box_all.xml
    cornell_box_directional.xml
    cornell_box_point.xml
    cornell_box_spot.xml
    dust2.xml
    dust2_model.xml
    dust2_model_mirror.xml
    dust2_model_glass.xml
    dust2_model_all.xml
    dust2_model_directional.xml
    dust2_model_point.xml
    dust2_model_spot.xml)
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/scenes")
foreach(scene_name IN LISTS SCENE_NAMES)
    list(APPEND SCENE_FILES "${CMAKE_SOURCE_DIR}/scenes/${scene_name}")
    configure_file(
        "${CMAKE_SOURCE_DIR}/scenes/${scene_name}"
        "${CMAKE_CURRENT_BINARY_DIR}/scenes/${scene_name}"
        COPYONLY)
endforeach()

add_executable(FortuneRenderer ${APP_SOURCES})
target_sources(FortuneRenderer PRIVATE
    ${SCENE_FILES})
source_group("scenes" FILES ${SCENE_FILES})
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT FortuneRenderer)

# Keep symbols available when debugging the Release configuration in Visual Studio.
if (MSVC)
    target_compile_options(FortuneRenderer PRIVATE /utf-8)
    target_compile_options(FortuneRenderer PRIVATE $<$<CONFIG:Release>:/Zi>)
    target_link_options(FortuneRenderer PRIVATE $<$<CONFIG:Release>:/DEBUG:FULL>)
endif()
 
# 头文件附加目录：minifb/include 和 glm
target_include_directories(FortuneRenderer PRIVATE
    "${CMAKE_SOURCE_DIR}/minifb/include"
    "${CMAKE_SOURCE_DIR}/glm"
)
 
# 添加 minifb 到构建项目：
add_subdirectory(minifb)

target_link_libraries(FortuneRenderer PRIVATE minifb)

enable_testing()
add_executable(SphereTests tests/SphereTests.cpp source/Sphere.cpp)
target_include_directories(SphereTests PRIVATE
    "${CMAKE_SOURCE_DIR}/source"
    "${CMAKE_SOURCE_DIR}/glm"
)
if (MSVC)
    target_compile_options(SphereTests PRIVATE /utf-8)
endif()
add_test(NAME SphereTests COMMAND SphereTests)

add_executable(DiskTests tests/DiskTests.cpp source/Disk.cpp)
target_include_directories(DiskTests PRIVATE
    "${CMAKE_SOURCE_DIR}/source"
    "${CMAKE_SOURCE_DIR}/glm"
)
if (MSVC)
    target_compile_options(DiskTests PRIVATE /utf-8)
endif()
add_test(NAME DiskTests COMMAND DiskTests)

add_executable(TriangleTests tests/TriangleTests.cpp source/Triangle.cpp)
target_include_directories(TriangleTests PRIVATE
    "${CMAKE_SOURCE_DIR}/source"
    "${CMAKE_SOURCE_DIR}/glm"
)
if (MSVC)
    target_compile_options(TriangleTests PRIVATE /utf-8)
endif()
add_test(NAME TriangleTests COMMAND TriangleTests)

add_executable(RenderTimingTests tests/RenderTimingTests.cpp source/RenderTiming.cpp)
target_include_directories(RenderTimingTests PRIVATE "${CMAKE_SOURCE_DIR}/source")
if (MSVC)
    target_compile_options(RenderTimingTests PRIVATE /utf-8)
endif()
add_test(NAME RenderTimingTests COMMAND RenderTimingTests)

add_executable(PrimitiveTests tests/PrimitiveTests.cpp)
target_include_directories(PrimitiveTests PRIVATE
    "${CMAKE_SOURCE_DIR}/source"
    "${CMAKE_SOURCE_DIR}/glm"
)
if (MSVC)
    target_compile_options(PrimitiveTests PRIVATE /utf-8)
endif()
add_test(NAME PrimitiveTests COMMAND PrimitiveTests)

add_executable(LightTests
    tests/LightTests.cpp
    source/Light.cpp
)
target_include_directories(LightTests PRIVATE
    "${CMAKE_SOURCE_DIR}/source"
    "${CMAKE_SOURCE_DIR}/glm"
)
if (MSVC)
    target_compile_options(LightTests PRIVATE /utf-8)
endif()
add_test(NAME LightTests COMMAND LightTests)

add_executable(MaterialTests
    tests/MaterialTests.cpp
    source/Disk.cpp
    source/Light.cpp
    source/Material.cpp
    source/Scene.cpp
    source/SceneObject.cpp
    source/Sphere.cpp
    source/Triangle.cpp
)
target_include_directories(MaterialTests PRIVATE
    "${CMAKE_SOURCE_DIR}/source"
    "${CMAKE_SOURCE_DIR}/glm"
)
if (MSVC)
    target_compile_options(MaterialTests PRIVATE /utf-8)
endif()
add_test(NAME MaterialTests COMMAND MaterialTests)

add_executable(SceneTests
    tests/SceneTests.cpp
    source/Disk.cpp
    source/Light.cpp
    source/Material.cpp
    source/Scene.cpp
    source/SceneObject.cpp
    source/Sphere.cpp
    source/Triangle.cpp
)
target_include_directories(SceneTests PRIVATE
    "${CMAKE_SOURCE_DIR}/source"
    "${CMAKE_SOURCE_DIR}/glm"
)
if (MSVC)
    target_compile_options(SceneTests PRIVATE /utf-8)
endif()
add_test(NAME SceneTests COMMAND SceneTests)

add_executable(RendererTests
    tests/RendererTests.cpp
    source/Camera.cpp
    source/Disk.cpp
    source/Light.cpp
    source/Material.cpp
    source/RenderTiming.cpp
    source/Renderer.cpp
    source/Scene.cpp
    source/SceneObject.cpp
    source/Sphere.cpp
    source/Triangle.cpp
)
target_include_directories(RendererTests PRIVATE
    "${CMAKE_SOURCE_DIR}/source"
    "${CMAKE_SOURCE_DIR}/glm"
    "${CMAKE_SOURCE_DIR}/minifb/include"
)
target_link_libraries(RendererTests PRIVATE minifb)
if (MSVC)
    target_compile_options(RendererTests PRIVATE /utf-8)
endif()
add_test(NAME RendererTests COMMAND RendererTests)

configure_file("${CMAKE_SOURCE_DIR}/tests/ShadowScene.xml" "${CMAKE_CURRENT_BINARY_DIR}/ShadowScene.xml" COPYONLY)
add_custom_command(TARGET RendererTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/ShadowScene.xml" "$<TARGET_FILE_DIR:RendererTests>/ShadowScene.xml")
configure_file("${CMAKE_SOURCE_DIR}/tests/DirectionalShadowScene.xml" "${CMAKE_CURRENT_BINARY_DIR}/DirectionalShadowScene.xml" COPYONLY)
add_custom_command(TARGET RendererTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/DirectionalShadowScene.xml" "$<TARGET_FILE_DIR:RendererTests>/DirectionalShadowScene.xml")
configure_file("${CMAKE_SOURCE_DIR}/tests/DirectLightingScene.xml" "${CMAKE_CURRENT_BINARY_DIR}/DirectLightingScene.xml" COPYONLY)
add_custom_command(TARGET RendererTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/DirectLightingScene.xml" "$<TARGET_FILE_DIR:RendererTests>/DirectLightingScene.xml")
configure_file("${CMAKE_SOURCE_DIR}/tests/IndirectLightingScene.xml" "${CMAKE_CURRENT_BINARY_DIR}/IndirectLightingScene.xml" COPYONLY)
configure_file("${CMAKE_SOURCE_DIR}/tests/RefractedIndirectScene.xml" "${CMAKE_CURRENT_BINARY_DIR}/RefractedIndirectScene.xml" COPYONLY)
add_custom_command(TARGET RendererTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/RefractedIndirectScene.xml" "$<TARGET_FILE_DIR:RendererTests>/RefractedIndirectScene.xml")
add_custom_command(TARGET RendererTests POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_BINARY_DIR}/IndirectLightingScene.xml" "$<TARGET_FILE_DIR:RendererTests>/IndirectLightingScene.xml")

foreach(target FortuneRenderer MaterialTests SceneTests RendererTests)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${target}>/scenes")
    foreach(scene_name IN LISTS SCENE_NAMES)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_BINARY_DIR}/scenes/${scene_name}"
                "$<TARGET_FILE_DIR:${target}>/scenes/${scene_name}")
    endforeach()
endforeach()

if (WIN32)

# 链接库：
target_link_libraries(FortuneRenderer PRIVATE
    opengl32
    winmm
    kernel32
    user32
    gdi32
    winspool
    shell32
    ole32
    oleaut32
    uuid
    comdlg32
    advapi32)

endif()
