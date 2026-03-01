# VST3 Audio Bridge Proposal

## Status

- Status: `Active`
- Role: `Proposal`
- Last validated: `2026-02-26`
- Owner: `Project maintainer`
- Source of truth scope: `Proposed transport between VST3 plugin output and visualizer app input`

## Objective

Enable a VST3 plugin instance on an Ableton track to publish audio data that the desktop visualizer can subscribe to as a named source.

## Proposed Model

- Plugin responsibilities:
  - Capture per-buffer audio samples from host callback.
  - Push compact transport frames to a local bridge.
  - Expose instance metadata (track/session/source ID).
- App responsibilities:
  - Discover available plugin sources.
  - Select and monitor source health.
  - Feed bridge data into analysis pipeline with timing compensation.

## Transport Candidates

1. Shared memory ring buffer + lightweight signaling (preferred for latency).
2. Named pipes for control plane + shared memory for audio plane.
3. Local UDP loopback (fallback for prototyping, less ideal for jitter).

## Timing Strategy

- Plugin emits frame counters/timestamps with each audio block.
- App performs drift detection and bounded resampling/alignment.
- Visual modulation uses smoothed timing to avoid frame jitter artifacts.

## Reliability Requirements

- Non-blocking write path in plugin audio thread.
- Backpressure policy that drops oldest blocks instead of blocking host.
- Reconnect behavior if app restarts while plugin remains loaded.

## Open Decisions

- Single-plugin-to-single-app session model vs multi-session router.
- Channel layout contract (mono/stereo/multichannel normalization).
- Security and namespace rules for local source discovery.
