cmake_minimum_required(VERSION 3.20)
project(KbMap VERSION 1.0.0)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set macOS deployment target
set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0")

# Find required frameworks
find_library(IOKIT_FRAMEWORK IOKit REQUIRED)
find_library(COREFOUNDATION_FRAMEWORK CoreFoundation REQUIRED)
find_library(COREGRAPHICS_FRAMEWORK CoreGraphics REQUIRED)

# Shared library for common functionality
add_library(kbmap_common STATIC
    src/device_manager.cpp
    src/key_mapper.cpp
    src/virtual_device.cpp
)

target_include_directories(kbmap_common PRIVATE src)
target_link_libraries(kbmap_common 
    ${IOKIT_FRAMEWORK}
    ${COREFOUNDATION_FRAMEWORK}
    ${COREGRAPHICS_FRAMEWORK}
)

# Daemon executable
add_executable(kbmap-daemon
    src/daemon_main.cpp
)

target_include_directories(kbmap-daemon PRIVATE src)
target_link_libraries(kbmap-daemon kbmap_common)

# Agent executable  
add_executable(kbmap-agent
    src/agent_main.cpp
)

target_include_directories(kbmap-agent PRIVATE src)
target_link_libraries(kbmap-agent kbmap_common)

# Compiler flags for all targets
target_compile_options(kbmap_common PRIVATE
    -Wall
    -Wextra
    -O2
    -g
)

target_compile_options(kbmap-daemon PRIVATE
    -Wall
    -Wextra
    -O2
    -g
)

target_compile_options(kbmap-agent PRIVATE
    -Wall
    -Wextra
    -O2
    -g
)

# Install rules (handled by Makefile, not CMake)
install(TARGETS kbmap-daemon kbmap-agent
    RUNTIME DESTINATION /usr/local/bin
)

install(FILES config/keymap.json
    DESTINATION /usr/local/etc/kbmap/
)

install(FILES config/com.kbmap.daemon.plist
    DESTINATION /Library/LaunchDaemons/
)

install(FILES config/com.kbmap.agent.plist
    DESTINATION /Library/LaunchAgents/
)