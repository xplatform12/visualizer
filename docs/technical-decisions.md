# Technical Decisions

## Status

- Status: `Active`
- Role: `Architecture`
- Last validated: `2026-02-26`
- Owner: `Project maintainer`
- Source of truth scope: `Chosen stack and implementation constraints for v1`

## Confirmed Decisions

- Priority: `Live performance stability/latency`
- Main app type: `Native desktop`
- Stack: `Option 1 (Performance-first native stack)`
- Target output: `1440p60`
- VST3 scope (first plugin): `Audio pass-through + send-to-app only`
- Platform scope: `Windows-first`

## Chosen Stack

- Language/tooling: `C++20 + CMake`
- Build flow: `Ninja + MSVC toolchain`
- Visual renderer: `DirectX 12` raw API for first implementation on Windows
- Audio + plugin framework: `JUCE` (desktop audio plumbing + VST3 plugin)
- JUCE path (local): `D:/dev/JUCE`
- DSP features: `JUCE DSP` for early RMS/envelope/FFT features
- IPC bridge: `Shared memory ring buffer` (audio plane) + `Named pipe` (control plane)

## Rationale

- DirectX 12 matches Windows-first scope and RTX 3080 target hardware.
- JUCE gives the fastest path to VST3 on Windows while keeping audio code cohesive.
- Shared memory ring buffers minimize latency and reduce audio-thread blocking risk.
- Limiting plugin v1 to pass-through + publish keeps the plugin deterministic.
- Avoiding Unity/Unreal for v1 keeps latency, timing, and IPC behavior under direct control.

## Deferred Decisions

- Cross-platform renderer abstraction (evaluate after Windows baseline is stable).
- Multi-instance routing model across multiple plugin instances.
- Advanced visual editor UX and preset exchange format.
