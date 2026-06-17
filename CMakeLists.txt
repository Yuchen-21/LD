cmake_minimum_required(VERSION 3.16)
project(track_veh_adapter)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

include_directories(${CMAKE_SOURCE_DIR}/include)

find_package(Threads REQUIRED)

include(CheckIncludeFiles)
check_include_files("linux/can.h" HAVE_LINUX_CAN_H)
check_include_files("sys/socket.h" HAVE_SYS_SOCKET_H)

if(NOT HAVE_LINUX_CAN_H OR NOT HAVE_SYS_SOCKET_H)
    message(FATAL_ERROR "Linux SocketCAN headers not found. This project requires Linux with CAN support.")
endif()

set(SOURCES
    src/CANInterface.cpp
    src/ControlManager.cpp
    src/FeedbackProcessor.cpp
    src/ProtocolParser.cpp
)

set(HEADERS
    include/CANInterface.h
    include/ControlManager.h
    include/FeedbackProcessor.h
    include/ProtocolParser.h
    include/DataStructures.h
    include/SystemConfig.h
    include/Log.h
)

add_library(TrackedVehicleCAN STATIC ${SOURCES} ${HEADERS})
target_link_libraries(TrackedVehicleCAN Threads::Threads)

if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
    set(_ARCH_CONFIG_AUTO "arm64")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64)$")
    set(_ARCH_CONFIG_AUTO "x86_64")
else()
    set(_ARCH_CONFIG_AUTO "${CMAKE_SYSTEM_PROCESSOR}")
endif()
set(ARCH_CONFIG "${_ARCH_CONFIG_AUTO}" CACHE STRING "Target architecture for zy_interface/lib lookup" FORCE)

set(ZY_INTERFACE_ROOT "" CACHE PATH "Path to zy_interface_lib root (contains include/ and lib/)")
if(ZY_INTERFACE_ROOT STREQUAL "")
    get_filename_component(ZY_INTERFACE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../interface/zy_interface_lib" ABSOLUTE)
endif()

if(NOT EXISTS "${ZY_INTERFACE_ROOT}/include")
    message(FATAL_ERROR "ZY_INTERFACE_ROOT does not contain include/: ${ZY_INTERFACE_ROOT}")
endif()

set(_ZY_LIB_DIRS
    "${ZY_INTERFACE_ROOT}/lib/${ARCH_CONFIG}"
    "${ZY_INTERFACE_ROOT}/output/${ARCH_CONFIG}"
    "${ZY_INTERFACE_ROOT}/build"
    "${CMAKE_CURRENT_SOURCE_DIR}/../shared/3rd_library/lib/${ARCH_CONFIG}"
)

find_library(ZY_INTERFACE_LIB NAMES zy_interface PATHS ${_ZY_LIB_DIRS} NO_DEFAULT_PATH)
find_library(LCM_LIB NAMES lcm PATHS ${_ZY_LIB_DIRS} NO_DEFAULT_PATH)

if(NOT ZY_INTERFACE_LIB OR NOT LCM_LIB)
    message(FATAL_ERROR "LCM/zy_interface libs not found for ARCH_CONFIG=${ARCH_CONFIG}. Set ZY_INTERFACE_ROOT or ARCH_CONFIG.")
endif()

add_executable(tracked_lcm_node
    src/tracked_lcm_node.cpp
)
target_include_directories(tracked_lcm_node PRIVATE "${ZY_INTERFACE_ROOT}/include")
target_link_libraries(tracked_lcm_node
    TrackedVehicleCAN
    Threads::Threads
    ${ZY_INTERFACE_LIB}
    ${LCM_LIB}
)

add_executable(tracked_lcm_request_tester
    test/tracked_lcm_request_tester.cpp
)
target_include_directories(tracked_lcm_request_tester PRIVATE "${ZY_INTERFACE_ROOT}/include")
target_link_libraries(tracked_lcm_request_tester
    Threads::Threads
    ${ZY_INTERFACE_LIB}
    ${LCM_LIB}
)

add_executable(tracked_vehicle_control
    src/main.cpp
)
target_link_libraries(tracked_vehicle_control
    TrackedVehicleCAN
    Threads::Threads
)

install(TARGETS TrackedVehicleCAN tracked_lcm_node tracked_lcm_request_tester tracked_vehicle_control
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(FILES ${HEADERS}
    DESTINATION include/TrackedVehicleCAN
)
