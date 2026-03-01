# Project Vision And Scope

## Status

- Status: `Active`
- Role: `Proposal`
- Last validated: `2026-02-26`
- Owner: `Project maintainer`
- Source of truth scope: `Product goals, non-goals, and target user outcomes`

## Vision

Create an audio-reactive visualizer platform that can turn live or recorded audio into expressive 3D or psychedelic motion graphics in real time.

## Primary Goals

- Accept audio from multiple sources (file input, device input, DAW/plugin pipeline).
- Render synchronized, high-frame-rate visuals suitable for live performance and content capture.
- Provide artist-friendly controls for presets, modulation depth, color systems, and scene transitions.
- Build a VST3 plugin path for DAW integration, with Ableton Live as first-class target.

## Non-Goals (Initial)

- Full DAW replacement or advanced audio editing.
- General-purpose 3D modeling toolchain.
- Cloud-first multi-user collaboration.

## Target Use Cases

- Producer inserts VST3 on a track in Ableton Live and drives visuals in the desktop app.
- Performer maps controls from Push 2/APC40MKII/Pacer to visual parameters.
- Creator records high-quality output video for publishing.

## Success Criteria (Early)

- End-to-end audio-to-visual latency remains acceptable for live use.
- Stable session runtime (no crashes) across extended performance tests.
- Preset switching is reliable during playback.
