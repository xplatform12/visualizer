add_library(visualizer_transport STATIC
  src/transport_buffer.cpp
)

target_include_directories(visualizer_transport
  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(visualizer_transport PUBLIC cxx_std_20)
