cmake_minimum_required(VERSION 3.16)

# Get the last part of the calling directory
get_filename_component(PROJECT_NAME_FROM_DIR ${CMAKE_CURRENT_SOURCE_DIR} NAME)
string(APPEND EXECUTABLE_NAME "${PROJECT_NAME_FROM_DIR}Sim")

# Set the project name dynamically
project(${PROJECT_NAME_FROM_DIR})

find_package(Geant4 REQUIRED ui_all vis_all)
find_package(ROOT REQUIRED COMPONENTS Core Tree Hist)
find_package(Qt5 COMPONENTS Core Gui Widgets REQUIRED)

include(${Geant4_USE_FILE})
include(${ROOT_USE_FILE})

include_directories(
    ${PROJECT_SOURCE_DIR}/include
    ${Geant4_INCLUDE_DIRS}
    ${ROOT_INCLUDE_DIRS}
)

file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

# Use the dynamically generated executable name
add_executable(${EXECUTABLE_NAME} main.cc ${sources} ${headers})

target_link_libraries(
    ${EXECUTABLE_NAME}
    ${Geant4_LIBRARIES}
    ${ROOT_LIBRARIES}
    Qt5::Core Qt5::Gui Qt5::Widgets
)

# Copy all .mac files from the ./mac directory to the ./build directory
file(GLOB mac_files ${PROJECT_SOURCE_DIR}/mac/*.mac)

# Ensure the build directory exists
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR})

# Add a custom command to copy the .mac files
foreach(mac_file ${mac_files})
    get_filename_component(mac_file_name ${mac_file} NAME)
    add_custom_command(TARGET ${EXECUTABLE_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy ${mac_file} ${CMAKE_BINARY_DIR}/${mac_file_name}
        COMMENT "Copying ${mac_file_name} to build directory"
    )
endforeach()





