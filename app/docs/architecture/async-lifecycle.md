# Async Lifecycle

Out-of-order workflows must have one local lifecycle owner. The owner is the only object allowed to accept a completion and publish public state from it.

An operation id, scoped source freshness, demand identity, or opaque public dependency correlation may provide lifecycle identity. The representation is owner-specific, but a completion carries enough evidence for the owner to accept or reject it before mutating authoritative state.

Cancellation is either guaranteed or best-effort. Guaranteed cancellation means no completion callback can run after cancel returns. Best-effort cancellation means the owner invalidates identity and treats any later callback as stale or no-op. Qt and KIO jobs are usually best-effort unless the provider contract explicitly proves otherwise.

Queued QObject-backed delivery remains scoped to a live owner. Captured state must remain lifetime-safe, and owner destruction invalidates the operation, prevents later delivery from dereferencing the destroyed owner or publishing state, and permits owned work and connections to retire safely. The concrete lifetime mechanism is an implementation choice subject to [C++ And Qt Safety](cpp-qt-safety.md).

Worker-thread work and calls into the Rust support library return plain payloads only. Payloads crossing a worker or language boundary must be safe to move to the GUI acceptance path, must not contain QObject pointers, and must not carry an alternate authoritative URL, page, frame, or status beside the owner's current identity.

Cancellation invalidates publication before backend cancellation is attempted. Queued captures and obsolete work are released promptly enough to preserve declared resource bounds; an implementation may remove queued work, mark it skipped before execution, or use another mechanism with the same effect. Work that has already started may finish best-effort, but its completion cannot publish after invalidation. A provider must run its work inside the scheduling, capacity, and cancellation boundary of the runtime that uses it.

Application-controlled opened-collection enumeration observes cancellation within a bounded amount of traversal work and releases its accumulated candidate state instead of continuing an obsolete scan to completion. A supplier operation that cannot be interrupted remains best-effort, but it is surrounded by current-lifecycle checks and cannot become an alternate publication path or exempt subsequent application-controlled traversal from cancellation and resource admission.

Image provider-resource owners schedule preview, decode, and refinement through an owner-controlled execution boundary. Work carries application reuse identity and active public provider-request correlation; the owner records every scheduled unit until completion or invalidation and removes that ownership before publishing its result. Cancellation and close invalidate publication and detach owned work before backend cancellation, so a synchronous or late completion cannot publish and completed task handles do not accumulate for the source lifetime. A completion may populate a compatible bounded cache by reuse identity but may be returned only after the provider accepts current application freshness and the complete request correlation. In-flight sharing and worker start gates are best-effort cancellation tools, not alternate publication authority.

Live ordinary sibling refresh admission bounds queued recomputation state independently of watcher event rate. Repeated watcher events coalesce without accumulating one full-list rebuild per event, obsolete queued work cannot publish, and each accepted refresh projects the latest complete source state available to the navigation owner.

QML may own UI-local timers and physical item transients, but it must not use delayed callbacks to reconcile durable domain state. If a delayed UI callback observes public session state, the session owner must already have published a coherent snapshot for that state. Elapsed-time behavior uses a monotonic clock.
