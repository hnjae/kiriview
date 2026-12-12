# Architecture Index

This directory defines the durable end-state architecture contract for `ImageViewport`. It focuses on boundaries, ownership, invariants, and data flow rather than transient plans, implementation status, or exhaustive verification inventories.

- [Subsystem Boundaries](subsystem-boundaries.md)
- [Provider Protocol](provider-protocol.md)
- [Rendering](rendering.md)
- [Presentation Geometry](presentation-geometry.md)
- [Repository Component Boundary](component-boundary.md)
- [Playback State Machine](playback-state-machine.md)

## Traceability

| Public contract | Primary architecture enforcement |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Atomic target replacement, role ownership, retained display, aggregate status, command results, snapshots, diagnostics, and revisions in [ImageViewport behavior](../spec/image-viewport.md), [API](../spec/image-viewport-api.md), and [state](../spec/image-viewport-state.md) | Engine, item, snapshot, and trust boundaries in [Subsystem Boundaries](subsystem-boundaries.md) |
| Application-owner policy and owner-neutral component entry points in [ImageViewport API](../spec/image-viewport-api.md) | Caller-policy authorization and uniform item admission in [Subsystem Boundaries](subsystem-boundaries.md) |
| Transition policy, presentation commands, spread geometry, coordinate conversion, zoom, pan, and non-positive item geometry in [presentation](../spec/image-viewport-presentation.md), [behavior](../spec/image-viewport.md), [API](../spec/image-viewport-api.md), and [state](../spec/image-viewport-state.md) | Transition reduction and coordinate authority in [Presentation Geometry](presentation-geometry.md), with commit ownership in [Rendering](rendering.md) |
| Complete-spread rendering, retained payload lifetime, quality fallback, and background behavior in [behavior](../spec/image-viewport.md), [presentation](../spec/image-viewport-presentation.md), and [state](../spec/image-viewport-state.md) | Preparation/render boundaries in [Subsystem Boundaries](subsystem-boundaries.md) and render identity, lifetime, and failure rules in [Rendering](rendering.md) |
| Independent per-role playback, autoplay, seeking, looping, stop restoration, and terminal behavior in [behavior](../spec/image-viewport.md), [API](../spec/image-viewport-api.md), and [state](../spec/image-viewport-state.md) | Per-role scheduler ownership in [Subsystem Boundaries](subsystem-boundaries.md) and transitions, request ordering, and timing in [Playback State Machine](playback-state-machine.md) |
| [ImageSequence construction](../spec/image-sequence.md), [provider protocol values](../spec/image-sequence-provider-protocol.md), and [provider adapter](../spec/image-sequence-provider-adapter.md) | Sequence/provider/preparation ownership in [Subsystem Boundaries](subsystem-boundaries.md), session and protocol admission in [Provider Protocol](provider-protocol.md), and payload lifetime in [Rendering](rendering.md) |
| [Repository component boundary and limits](../spec/image-viewport-component-boundary.md) | Header, build-target, dependency, and limit authority in [Repository Component Boundary](component-boundary.md), with geometry limits in [Presentation Geometry](presentation-geometry.md) and untrusted-value admission in [Subsystem Boundaries](subsystem-boundaries.md) and [Provider Protocol](provider-protocol.md) |
