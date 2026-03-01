cmake_minimum_required(VERSION 3.10)
project(ThomsonParabola LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt5 COMPONENTS Widgets DataVisualization REQUIRED)
find_package(ROOT REQUIRED)

add_executable(ThomsonParabola ThomsonParabola.cc)
target_link_libraries(ThomsonParabola PRIVATE Qt5::Widgets Qt5::DataVisualization ${ROOT_LIBRARIES})
target_include_directories(ThomsonParabola PRIVATE ${ROOT_INCLUDE_DIRS})
target_compile_definitions(ThomsonParabola PRIVATE ${ROOT_DEFINITIONS})
