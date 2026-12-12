# Architecture Index

This directory defines the durable end-state architecture contract for `VideoThumbnailExtraction`. It describes component ownership, dependency direction, lifecycle, trust boundaries, and resource authority rather than implementation progress or verification inventory.

- [Repository Component Boundary](component-boundary.md)
- [Extraction Runtime](extraction-runtime.md)

## Traceability

| Public contract | Primary architecture enforcement |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Request admission, result invariants, and output limits in [Video Thumbnail Extraction](../spec/video-thumbnail-extraction.md) | Public/private header partition and limit authority in [Repository Component Boundary](component-boundary.md), with admission and terminal mapping in [Extraction Runtime](extraction-runtime.md) |
| Source authorization prerequisites, read-only behavior, and excluded identity and cache authority in [Video Thumbnail Extraction](../spec/video-thumbnail-extraction.md#request) | Component ownership in [Repository Component Boundary](component-boundary.md#ownership) and source-resource ownership in [Extraction Runtime](extraction-runtime.md#source-access) |
| Representative-image freedom and absence of frame or timestamp guarantees in [Video Thumbnail Extraction](../spec/video-thumbnail-extraction.md) | Component selection authority and multimedia boundary in [Extraction Runtime](extraction-runtime.md) |
| Exact-once completion, receiver affinity, cancellation suppression, and destruction behavior in [Video Thumbnail Extraction](../spec/video-thumbnail-extraction.md) | Runtime serialization and terminal ordering in [Extraction Runtime](extraction-runtime.md) |
| Typed failure, bounded diagnostics, and monotonic deadline behavior in [Video Thumbnail Extraction](../spec/video-thumbnail-extraction.md#result) and [Asynchronous Operation](../spec/video-thumbnail-extraction.md#asynchronous-operation) | Diagnostic trust and limit authority in [Repository Component Boundary](component-boundary.md#limit-and-diagnostic-authority) and terminal enforcement in [Extraction Runtime](extraction-runtime.md#deadline-failure-and-resource-admission) |
| Repository-internal C++23 include surface and excluded declarations in [Video Thumbnail Extraction](../spec/video-thumbnail-extraction.md) | Target, dependency, and header enforcement in [Repository Component Boundary](component-boundary.md) |
