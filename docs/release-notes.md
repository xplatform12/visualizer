# Release Notes

## Status

- Status: `Active`
- Role: `Reference`
- Last validated: `2026-02-26`
- Owner: `Project maintainer`
- Source of truth scope: `Chronological record of repo-level documentation and implementation changes`

## 2026-02-26

- Added initial project documentation set under `docs/`:
  - `README.md`
  - `project-vision-and-scope.md`
  - `system-architecture.md`
  - `implementation-roadmap.md`
  - `workstation-and-tools-reference.md`
  - `vst3-audio-bridge-proposal.md`
- Established initial direction for Windows-first real-time visualizer + Ableton/VST3 bridge workflow.
- Added decision lock-in and execution docs based on selected stack:
  - `technical-decisions.md`
  - `week-1-build-plan.md`
- Scaffolded initial codebase at repository root:
  - root `CMakeLists.txt`
  - `CMakePresets.json`
  - `apps/visualizer-app` DirectX 12 app skeleton
  - `shared/transport` placeholder transport library
  - plugin placeholder folder under `plugins/visualizer-bridge-vst3`
- Integrated JUCE into the app build from local path `D:/dev/JUCE`.
- Implemented app-only milestone behavior:
  - default audio input capture via JUCE
  - real-time RMS/peak analysis
  - smoothed audio-reactive visual mapping in DirectX 12 clear color
  - live FPS/RMS/peak display in window title
- Extended audio-reactive analysis and visualization:
  - real-time FFT analysis bands (low/mid/high)
  - RGB mapping driven by RMS + spectral bands
  - current input device name shown in runtime title diagnostics
- Added first non-blank DX12 draw pipeline:
  - HLSL vertex/pixel shader compilation at runtime
  - graphics pipeline state + root signature
  - persistent triangle vertex buffer and draw call each frame
- Verified configure/build succeeds with VS 2022 developer environment:
  - `cmake --preset default`
  - `cmake --build --preset debug`
- Added top menu integration for runtime audio source control:
  - `Settings -> Input Device` dropdown in app menu bar
  - workstation input device scan via JUCE device types
  - runtime device switching from menu selection
- Upgraded visual output to a full-screen audio-reactive fractal shader:
  - switched draw geometry to full-screen triangle
  - replaced flat color shader with fractal iteration in pixel shader
  - mapped RMS/low/mid/high bands to fractal zoom, warp, palette, and intensity
- Tuned fractal rendering for visibility and color cycling:
  - brighter smooth-iteration color model and animated palette
  - higher-contrast background and stronger audio-driven zoom/warp/intensity response
  - full-screen fractal triangle confirmed in shader path
- Added explicit audio-driven fractal camera motion:
  - rotation term in shader constants driven by mid/high bands
  - stronger zoom-in modulation from RMS/intensity
  - UV-space rotation transform applied before fractal iteration
- Added popup `Visualizer Controls` window with live sliders for motion/color pacing:
  - Color Cycle Speed, Rotation Speed, Zoom Amount
  - Audio Influence, RMS/Bass/Mid/Treble Sensitivity, Warp Amount
  - values are applied in real time to fractal shader generation and audio mappings
- Changed zoom control semantics:
  - `Zoom Speed` now controls continuous animated zoom-in rate over time
  - zoom animation is time-driven (persistent) instead of only level-driven amplitude scaling
- Fixed control/zoom regressions:
  - fractal time base now uses app-elapsed time (prevents immediate zoom collapse/flashing)
  - enabled broader common-control class init for trackbar controls
  - added `Settings -> Show Controls` to reopen control popup after hiding/closing

## Version 1 (2026-02-26)

- Declared current desktop visualizer build as `Version 1` baseline.
- Includes:
  - native Windows DX12 app
  - JUCE input-device selection from `Settings -> Input Device`
  - `Settings -> Show Controls` popup with live tuning sliders
  - audio-reactive fractal rendering with color cycling, rotation, and continuous zoom speed control
- Added `Settings -> Animation Type` selector:
  - `Fractal` (existing mode)
  - `Shaded 3D Object` (new GPU-shaded ray-marched 3D mode)
- Animation mode switching is live at runtime and uses the same control popup parameters.
- Implemented on existing DirectX 12 shader path (no separate OpenGL dependency required).
- Extended `Shaded 3D Object` mode with dynamic object system:
  - objects now morph between multiple implicit shapes while moving through the scene
  - camera-proximity respawn behavior: if camera gets too close, that object is replaced
  - random moving objects are generated and animated on GPU
- Added `Object Count` control slider in popup with enforced hard cap (max 24 objects).
- Added fractal-field deformation to moving 3D objects:
  - per-object SDF now displaced by animated FBM/noise field
  - deformation responds to bass/mid/treble intensity
  - objects morph continuously while moving, producing organic surface changes
