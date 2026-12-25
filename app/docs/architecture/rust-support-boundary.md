# Rust Support Boundary

The Rust support library is a repository-internal implementation adapter for capabilities provided by Rust libraries. It is not an application policy or runtime subsystem.

## Capability Scope

The support library provides only:

- Image and direct-video embedded metadata parsing.
- Streaming APNG byte decoding and raw subframe metadata.
- Self-contained static SVG parsing and rasterization that satisfies the product's SVG behavior and resource-isolation requirements. The capability does not resolve nested image resources. Each parse or raster operation runs inside a disposable process with a hard address-space ceiling, and the calling runtime reserves that full ceiling plus input and output transfer storage in the shared decoded-memory budget before input-derived work begins. Limit termination is projected as a resource-limit failure rather than crossing the bridge or terminating the application process.
- ZIP archive reading: the entry index from the central directory, entry content by index, and positioned reads of plain stored entries. The capability returns entry names as stored bytes and states whether the archive declares them as UTF-8. The application owns name decoding, media selection, resource admission, and cancellation.
- Desktop thumbnail-cache lookup and installation compatible with the required desktop cache contract.

## Bridge Contract

The CXX bridge exchanges plain values and byte buffers. Capability-local opaque handles are allowed when an operation requires persistent library state, such as APNG stream decoding or an open ZIP archive. Allocation ownership and failure status remain explicit, and opaque handles use generated ownership-safe interfaces.

Rust support must not own product policy, application source identity, scheduling, Qt objects, QML-facing state, or stale-completion acceptance. It does not call back into the application. Rust panics and C++ exceptions must not cross the bridge.
