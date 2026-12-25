# Testability Boundary

Deterministic verification is an architectural constraint for durable policy and lifecycle behavior. Tests may use focused adapters or instrumentation, but verification-only mutation must not create a production path that bypasses canonical ownership. Scheduling, time, directory changes, platform operations, media backends, and rendering completion must be controllable at a boundary that deterministic tests can use.
