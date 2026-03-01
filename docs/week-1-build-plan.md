# Week 1 Build Plan

## Status

- Status: `Active`
- Role: `Runbook`
- Last validated: `2026-02-26`
- Owner: `Project maintainer`
- Source of truth scope: `Immediate implementation tasks for first development week`

## Week 1 Goals

- Create a compiling C++/CMake workspace for app + plugin.
- Render a minimal real-time visual scene in a desktop window.
- Ingest local audio input and compute basic analysis signals.
- Drive one visual parameter from audio envelope.

## Proposed Repository Layout

```text
/
  CMakeLists.txt
  cmake/
  external/
  apps/
    visualizer-app/
      src/
      include/
      CMakeLists.txt
  plugins/
    visualizer-bridge-vst3/
      src/
      include/
      CMakeLists.txt
  shared/
    transport/
      include/
      src/
  tests/
  docs/
```

## Task Breakdown

1. Workspace bootstrap
- Add root `CMakeLists.txt` with app/plugin/shared targets.
- Add `CMakePresets.json` for Debug/Release profiles.
- Decide dependency strategy for JUCE (submodule or local path).

2. Visualizer app skeleton
- Create Win32 app entry and DirectX 12 initialization path.
- Render a clear test scene (color field + one geometry primitive).
- Add frame timing logs and FPS display.

3. Audio ingestion + analysis
- Capture system/default input with JUCE audio device manager.
- Compute per-buffer RMS and peak envelope.
- Add optional FFT magnitude bands (low/mid/high).

4. Audio-reactive mapping
- Map RMS to one visible parameter (scale/intensity/color).
- Add smoothing attack/release controls to avoid flicker.
- Add debug overlay showing signal values.

5. Verification and test checks
- 30-minute runtime stability test at 1440p target.
- Measure frame time variance under continuous playback.
- Confirm no audio callback blocking warnings in logs.

## Daily Plan

1. Day 1: Repo layout + CMake + compile check.
2. Day 2: DirectX 12 window + basic draw path.
3. Day 3: JUCE audio capture + RMS/peak pipeline.
4. Day 4: Connect analysis to render parameter.
5. Day 5: Stabilization pass + docs update + backlog for Week 2.

## Definition Of Done (Week 1)

- App runs on Windows 11 and displays a live scene.
- Audio input changes are visibly reflected in render output.
- Runtime remains stable for extended test session.
- Documentation updated with what was implemented vs deferred.
