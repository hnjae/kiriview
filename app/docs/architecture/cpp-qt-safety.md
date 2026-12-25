# C++ And Qt Safety

## Ownership

Non-QObject heap ownership uses an RAII owner. A QObject must not have both a Qt parent and a competing smart-pointer owner. Raw pointers and references are non-owning, and an observer that can outlive the current call uses a lifetime-aware handle.

## Views And Buffers

Indexing, byte counts, strides, dimensions, and integer conversions are validated before access or allocation. Code must not rely on debug-only assertions to establish release-build memory safety. Representation-changing casts and direct buffer access stay inside codec, rendering, FFI, or external-library adapters.

## QObject And Async Lifetimes

Connections that capture owner state must bind delivery to a lifetime that is invalidated automatically when the owner is destroyed. Other captured objects use value ownership, lifetime-aware observation, or the operation-identity rules from [Async Lifecycle](async-lifecycle.md); durable contextless captures of raw `this` are not allowed.

## Diagnostic Boundaries

- Application logs preserve typed failure category, operation, backend category or code, and bounded opaque correlation needed to distinguish equivalent failures.
- Source URLs, local or remote paths, collection entry names, and backend-authored diagnostic text never enter logs verbatim. Their diagnostic projections exclude credentials and complete locations, neutralize unsafe control content, and enforce a fixed output bound independent of hostile input size.
- Rich failure values may retain source and backend detail inside their owning typed workflow for branching and user-message projection, but log sinks are not trusted storage for those values.
- Application-owned terminal diagnostics preserve record framing, neutralize control and format content, and enforce a fixed encoded-byte bound before writing to the sink. User-facing startup diagnostics may retain a bounded visible path representation when the product contract requires it, but truncation and escaping must remain unambiguous.
