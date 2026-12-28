cmake_minimum_required(VERSION 3.20)
project(3dmaster LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 自动处理 Qt 元对象系统 (MOC, UIC, RCC)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# 依赖 Qt6 模块
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGL OpenGLWidgets)

# 官方 Seer-sdk 接口定义 (契约层)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../Seer-sdk/CMakeLists.txt")
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../Seer-sdk" "${CMAKE_CURRENT_BINARY_DIR}/Seer-sdk")
    set(SEER_SDK_HEADER "${CMAKE_CURRENT_SOURCE_DIR}/../Seer-sdk/seer/viewerbase.h")
else()
    include(FetchContent)
    FetchContent_Declare(SeerSdk
        GIT_REPOSITORY https://github.com/ccseer/Seer-sdk.git
        GIT_TAG        e3057e702a29bb0e35378e59f62415787902c093
    )
    FetchContent_MakeAvailable(SeerSdk)
    set(SEER_SDK_HEADER "${seersdk_SOURCE_DIR}/seer/viewerbase.h")
endif()

include_directories(include)

set(SOURCES
    src/plugin_entry.cpp
    src/master_viewer.cpp
)

set(HEADERS
    include/master_viewer.h
    "${SEER_SDK_HEADER}"
)

# 共享核心 (3dmaster-core, git submodule at repo-root core/): 解析器/模型数据/GL 渲染/侧边栏/i18n 的唯一真相源
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../occt/inc")
    set(OCCT_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../occt/inc")
else()
    message(WARNING
        "OCCT not found at '${CMAKE_CURRENT_SOURCE_DIR}/../occt/inc'. "
        "Building a mesh-only configuration without STEP/IGES/glTF support. "
        "Place OCCT 8.0.0 at <repo>/occt (with inc/) for a full plugin build.")
    set(3DMASTER_CORE_DISABLE_OCCT ON CACHE BOOL "" FORCE)
endif()
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../core" "${CMAKE_CURRENT_BINARY_DIR}/3dmaster_core")

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../occt/inc")
set(OCCT_LIBRARIES
    TKDESTEP
    TKDEIGES
    TKDEGLTF
    TKDE
    TKRWMesh
    TKXCAF
    TKLCAF
    TKCAF
    TKService
    TKXSBase
    TKMesh
    TKBRep
    TKTopAlgo
    TKG3d
    TKG2d
    TKMath
    TKernel
    TKGeomBase
    TKGeomAlgo
    TKShHealing
)
add_library(3dmaster SHARED ${SOURCES} ${HEADERS})

target_include_directories(3dmaster PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../occt/inc")
target_link_directories(3dmaster PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../occt/win64/vc14/lib")

target_link_libraries(3dmaster PRIVATE
    SeerSdk::SeerSdk
    3dmaster_core
    Qt6::Core Qt6::Gui
    Qt6::Core Qt6::GuiPrivate
    Qt6::GuiPrivate
    Qt6::Gui
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    ${OCCT_LIBRARIES}
)

if(MSVC)
    target_compile_options(3dmaster PRIVATE /utf-8)
endif()

if(WIN32)
    target_link_libraries(3dmaster PRIVATE opengl32)
endif()

# 输出重命名为 3dmaster.dll
set_target_properties(3dmaster PROPERTIES
    OUTPUT_NAME "3dmaster"
    PREFIX ""
)

# 自动复制 plugin.json 与 3dmaster.ini 到输出目录，并同步 3dmaster.dll 到根目录
add_custom_command(TARGET 3dmaster POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/plugin.json"
        "$<TARGET_FILE_DIR:3dmaster>/plugin.json"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/3dmaster.ini"
        "$<TARGET_FILE_DIR:3dmaster>/3dmaster.ini"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:3dmaster>"
        "${CMAKE_CURRENT_SOURCE_DIR}/3dmaster.dll" || ${CMAKE_COMMAND} -E echo "[Notice] 3dmaster.dll locked by active Seer process. Close Seer to update root DLL."
)

# 仿真测试宿主程序 (完全遵循 Seer 官方契约测试)
add_executable(test_host test/test_host.cpp "${SEER_SDK_HEADER}")
target_link_libraries(test_host PRIVATE
    3dmaster
    SeerSdk::SeerSdk
    Qt6::Core Qt6::Gui
    Qt6::Gui
    Qt6::Widgets
    Qt6::OpenGLWidgets
)

# 验证 OCCT STEP 离散化解析独立执行程序
add_executable(test_occt_step test/test_occt_step.cpp)
if(MSVC)
    target_compile_options(test_occt_step PRIVATE /utf-8)
endif()
target_include_directories(test_occt_step PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../occt/inc")
target_link_directories(test_occt_step PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../occt/win64/vc14/lib")
target_link_libraries(test_occt_step PRIVATE
    TKDESTEP
    TKXCAF
    TKLCAF
    TKCAF
    TKXSBase
    TKMesh
    TKBRep
    TKTopAlgo
    TKG3d
    TKG2d
    TKMath
    TKernel
    TKGeomBase
    TKGeomAlgo
    TKShHealing
)

add_executable(test_gltf test/test_gltf.cpp)
target_include_directories(test_gltf PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../occt/inc")
target_link_directories(test_gltf PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../occt/win64/vc14/lib")
target_link_libraries(test_gltf PRIVATE
    TKDEGLTF
    TKDE
    TKRWMesh
    TKXCAF
    TKLCAF
    TKBRep
    TKTopAlgo
    TKG3d
    TKMath
    TKernel
    TKService
)

else()

add_library(3dmaster SHARED ${SOURCES} ${HEADERS})
target_compile_definitions(3dmaster PRIVATE DISABLE_OCCT_FOR_TESTING)

target_link_libraries(3dmaster PRIVATE
    SeerSdk::SeerSdk
    3dmaster_core
    Qt6::Core Qt6::Gui
    Qt6::Core Qt6::GuiPrivate
    Qt6::GuiPrivate
    Qt6::Gui
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
)

if(MSVC)
    target_compile_options(3dmaster PRIVATE /utf-8)
endif()

if(WIN32)
    target_link_libraries(3dmaster PRIVATE opengl32)
endif()

set_target_properties(3dmaster PROPERTIES
    OUTPUT_NAME "3dmaster"
    PREFIX ""
)

add_custom_command(TARGET 3dmaster POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/plugin.json"
        "$<TARGET_FILE_DIR:3dmaster>/plugin.json"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/3dmaster.ini"
        "$<TARGET_FILE_DIR:3dmaster>/3dmaster.ini"
)

endif()

add_executable(test_3mf test/test_3mf.cpp)
target_link_libraries(test_3mf PRIVATE
    Qt6::Core Qt6::CorePrivate
    Qt6::Gui Qt6::GuiPrivate
)



add_executable(test_ui_smoke test/test_ui_smoke.cpp)
target_link_libraries(test_ui_smoke PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
)

add_executable(test_robustness test/test_robustness.cpp)
target_link_libraries(test_robustness PRIVATE 3dmaster_core)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../occt/inc")
    target_include_directories(test_robustness PRIVATE "${OCCT_INCLUDE_DIR}")
    target_link_directories(test_robustness PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../occt/win64/vc14/lib")
    target_link_libraries(test_robustness PRIVATE ${OCCT_LIBRARIES})
endif()


include(CTest)
if(BUILD_TESTING)
    add_test(NAME seer_mesh_validation COMMAND test_robustness)
    set_tests_properties(seer_mesh_validation PROPERTIES TIMEOUT 30)
    add_executable(test_viewer_lifecycle test/test_viewer_lifecycle.cpp "${SEER_SDK_HEADER}")
    target_link_libraries(test_viewer_lifecycle PRIVATE SeerSdk::SeerSdk Qt6::OpenGLWidgets)
    add_dependencies(test_viewer_lifecycle 3dmaster)
    add_test(NAME seer_viewer_lifecycle
        COMMAND test_viewer_lifecycle "$<TARGET_FILE:3dmaster>"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_models/cube_ascii.stl")
    set_tests_properties(seer_viewer_lifecycle PROPERTIES TIMEOUT 20
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
