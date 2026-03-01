# Audio Visualizer Project Docs

## Status

- Status: `Active`
- Role: `Primary runbook`
- Last validated: `2026-02-26`
- Owner: `Project maintainer`
- Source of truth scope: `Documentation index and navigation for this project`

## Overview

This project aims to build a real-time application that takes audio input and renders 3D and psychedelic-style visuals.

Long-term, the system should include a VST3 plugin that can be inserted on an Ableton Live track, capture track audio, and expose that captured stream to the main visualizer application as a source.

## Documentation Index

- [project-vision-and-scope.md](./project-vision-and-scope.md) - Product direction, goals, and boundaries.
- [system-architecture.md](./system-architecture.md) - Initial architecture and key technical decisions.
- [implementation-roadmap.md](./implementation-roadmap.md) - Phase-based delivery plan.
- [technical-decisions.md](./technical-decisions.md) - Confirmed stack and platform decisions.
- [week-1-build-plan.md](./week-1-build-plan.md) - Immediate implementation tasks for first week.
- [workstation-and-tools-reference.md](./workstation-and-tools-reference.md) - Current hardware/software environment.
- [vst3-audio-bridge-proposal.md](./vst3-audio-bridge-proposal.md) - Proposed plugin-to-app audio transport model.
- [release-notes.md](./release-notes.md) - Change log for documentation and implementation milestones.

## Working Agreements

- Keep detailed guidance in focused docs listed above.
- Update the most specific doc first when project details change.
- Add/update an entry in `docs/release-notes.md` for each push to `origin`.

## Current State

- Repository contains documentation seed only.
- No implementation code committed yet.
- First implementation focus is establishing a stable low-latency audio ingestion path and a minimal visual render loop.
