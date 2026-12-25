# State Ownership

## Contract

Every workflow value has one canonical owner. Another layer may receive a readonly observation, derived projection, command result, or completion fact, but it must not store a second mutable authority. Production code changes the value only through that owner: a facade must not expose a public mutator, a writable QML property, or another API that bypasses the owner.

When a public value has mode-specific ownership, only the active mode owns that value. Inactive mode state is a cache, projection, or restoration point. Transition code must synchronize the next active owner before exposing the mode change.

## Candidate Snapshot Boundary

A candidate snapshot is a coherent immutable view of the accepted rows and position facts for one active navigation source. It carries source identity and enough owner-issued freshness evidence for consumers to reject stale work and decide whether row-derived results remain reusable.

The snapshot owner accepts a complete row set for a source. Consumers may derive projections, thumbnail rows, predecode windows, deletion fallbacks, and foreground opened-collection loads from that view, but they must not keep a mutable row list as independent navigation state.

The document session owns ordinary direct-media candidate snapshots for the active direct-media scope. Its freshness evidence distinguishes a source-scope replacement from a position change within an unchanged accepted row set so sibling discovery and row-derived work are neither accepted stale nor invalidated unnecessarily.
