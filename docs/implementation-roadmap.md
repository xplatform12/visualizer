# Implementation Roadmap

## Status

- Status: `Active`
- Role: `Proposal`
- Last validated: `2026-02-26`
- Owner: `Project maintainer`
- Source of truth scope: `Phased delivery plan and milestone targets`

## Current Progress (2026-02-26)

Completed in-repo scaffolding and first runnable app milestone:

- C++20/CMake workspace with Ninja preset.
- Windows DirectX 12 desktop app target.
- JUCE-based default audio input capture.
- RMS/peak analysis mapped to real-time visual output.
- FFT low/mid/high band analysis mapped to RGB modulation.
- Runtime title diagnostics for FPS, levels, and active input device.

## Phase 0: Foundation

- Establish project structure, build tooling, and CI basics.
- Implement audio device/file input into a minimal analysis pipeline.
- Render a basic 3D scene with clear audio-reactive parameter mapping.

Exit criteria:

- Real-time visualization from local audio input is stable.

## Phase 1: Visual Engine Core

- Add configurable shader/effect stack.
- Implement preset system and parameter interpolation.
- Add performance instrumentation (frame time, dropped frames, analysis timing).

Exit criteria:

- Repeatable preset behavior under sustained runtime tests.

## Phase 2: Ableton Workflow Integration

- Define transport contract for DAW-origin audio.
- Build first VST3 prototype for track capture.
- Bridge plugin output into app input routing.

Exit criteria:

- Audio from an Ableton Live 12.2.7 track drives visuals in near real time.

## Phase 3: Performance Controls

- Integrate MIDI/control mappings for Push 2, APC40MKII, and Pacer.
- Add scene switching and macro controls.
- Harden startup/recovery behavior for live sets.

Exit criteria:

- Live set workflow can be rehearsed end-to-end without manual recovery steps.

## Phase 4: Capture and Distribution

- Add high-quality output recording/export options.
- Optimize presets and performance profiles.
- Prepare packaging and documentation for repeatable installation.

Exit criteria:

- Usable alpha release for internal performance/testing.
