# 顶层 CMake：把 Bluepad32 和它依赖的 BTstack 挂进工程。
# 两个都是组件形式，路径指向 bluepad32/（git clone --recursive 放在本目录下）。
# 注意 BTstack 的 esp32 port 必须在 project() 之前 include，顺序换了会找不到组件。
cmake_minimum_required(VERSION 3.22)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

set(BLUEPAD32_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/bluepad32)
set(ENV{BTSTACK_ROOT} ${BLUEPAD32_ROOT}/external/btstack)

set(EXTRA_COMPONENT_DIRS ${BLUEPAD32_ROOT}/src/components)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
include($ENV{BTSTACK_ROOT}/port/esp32/components/btstack/cmake/BTstack_project.cmake)

project(esp32c3XBOX)
