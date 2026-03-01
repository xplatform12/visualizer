# System Architecture

## Status

- Status: `Active`
- Role: `Architecture`
- Last validated: `2026-02-26`
- Owner: `Project maintainer`
- Source of truth scope: `Top-level architecture and component responsibilities`

## Architecture Summary

The system is split into two runtime surfaces:

1. Visualizer Application (desktop)  
2. Audio Capture Endpoint (initially native app capture, later VST3 bridge)

Both feed a real-time processing pipeline that produces modulation signals consumed by a GPU-driven render engine.

## Core Components

- Input Layer
  - Device audio capture
  - File/stream playback input
  - External bridge input (for VST3 audio handoff)
- Signal Analysis Layer
  - RMS/peak envelope
  - Band energy / FFT-derived features
  - Beat/onset hints
- Modulation Layer
  - Normalized control signals
  - Smoothing/decay profiles
  - Routing matrix to visual parameters
- Render Layer
  - Scene graph + effect stack
  - GPU shader pipeline
  - Output compositor/recorder
- Control Layer
  - MIDI/control-surface mapping
  - Preset and scene management

## Data Flow (High Level)

`Audio Source -> Analysis -> Modulation -> Scene Parameters -> GPU Render -> Display/Record`

## Initial Technical Direction

- Desktop app: prioritize Windows-first development.
- Rendering: DirectX 12 first, tuned for RTX-class hardware.
- Audio bridge: local IPC/shared-memory strategy between VST3 and app.
- Timing: monotonic clock alignment for stable sync.
- Reference: see `technical-decisions.md` for locked stack details.

## Key Risks

- Audio-buffer and render-frame clock drift.
- Plugin sandbox/host constraints for interprocess transport.
- Latency spikes under high visual complexity.

## Design Principle

Keep the plugin lightweight and deterministic; place complex visual logic in the main application process.
