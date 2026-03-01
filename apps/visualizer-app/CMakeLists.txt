add_executable(visualizer_app WIN32
  src/main.cpp
)

target_compile_features(visualizer_app PRIVATE cxx_std_20)

if(MSVC AND VISUALIZER_PORTABLE_WINDOWS_BUILD)
  set_property(TARGET visualizer_app PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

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

if(WIN32 AND VISUALIZER_PORTABLE_WINDOWS_BUILD)
  set(visualizer_portable_dir "$<TARGET_FILE_DIR:visualizer_app>/portable")
  set(visualizer_d3dcompiler_dll "$ENV{SystemRoot}/System32/d3dcompiler_47.dll")

  add_custom_command(TARGET visualizer_app POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${visualizer_portable_dir}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:visualizer_app>" "${visualizer_portable_dir}/"
  )

  if(EXISTS "${visualizer_d3dcompiler_dll}")
    add_custom_command(TARGET visualizer_app POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different "${visualizer_d3dcompiler_dll}" "${visualizer_portable_dir}/"
    )
  endif()
endif()