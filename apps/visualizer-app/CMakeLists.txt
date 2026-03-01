add_executable(visualizer_app WIN32
  src/main.cpp
)

target_compile_features(visualizer_app PRIVATE cxx_std_20)

target_link_libraries(visualizer_app
  PRIVATE
    visualizer_transport
    d3d12
    d3dcompiler
    dxgi
    dxguid
    comctl32
)

if(VISUALIZER_HAS_JUCE)
  target_link_libraries(visualizer_app
    PRIVATE
      juce::juce_audio_utils
      juce::juce_dsp
  )
  target_compile_definitions(visualizer_app PRIVATE VISUALIZER_HAS_JUCE=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
else()
  target_compile_definitions(visualizer_app PRIVATE VISUALIZER_HAS_JUCE=0)
endif()

if(MSVC)
  target_compile_options(visualizer_app PRIVATE /W4 /permissive- /EHsc)
else()
  target_compile_options(visualizer_app PRIVATE -Wall -Wextra -Wpedantic)
endif()
