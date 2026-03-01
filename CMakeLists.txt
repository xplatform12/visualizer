cmake_minimum_required(VERSION 3.26)

project(visualizer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(VISUALIZER_BUILD_APP "Build desktop visualizer app" ON)
option(VISUALIZER_BUILD_PLUGIN "Build VST3 bridge plugin" OFF)
option(VISUALIZER_PORTABLE_WINDOWS_BUILD "Statically link MSVC runtime and bundle redistributable DLLs" ON)

set(VISUALIZER_JUCE_PATH "D:/dev/JUCE" CACHE PATH "Path to JUCE checkout")
set(VISUALIZER_HAS_JUCE OFF)

if(EXISTS "${VISUALIZER_JUCE_PATH}/CMakeLists.txt")
  message(STATUS "JUCE path found at: ${VISUALIZER_JUCE_PATH}")
  add_subdirectory("${VISUALIZER_JUCE_PATH}" "${CMAKE_BINARY_DIR}/_deps/JUCE" EXCLUDE_FROM_ALL)
  set(VISUALIZER_HAS_JUCE ON)
else()
  message(WARNING "JUCE path not found at ${VISUALIZER_JUCE_PATH}. App build can proceed; JUCE targets are disabled until path is valid.")
endif()

add_subdirectory(shared/transport)

if(VISUALIZER_BUILD_APP)
  add_subdirectory(apps/visualizer-app)
endif()

if(VISUALIZER_BUILD_PLUGIN)
  message(WARNING "Plugin target scaffolding is deferred. Set VISUALIZER_BUILD_PLUGIN=OFF for now.")
endif()