# Source Key Contract

Top-level route keys normalize `QUrl` path segments, preserve query and fragment components, and compare fully encoded identity strings. They do not case-fold and do not resolve symlinks, aliases, shortcuts, or platform filesystem equivalences.

Local file keys additionally clean local path syntax and make relative local paths absolute for identity only. The public source URL projection remains the requested URL rather than the identity URL.

Direct-media scope identity contains the normalized current and parent identities plus owner-issued freshness evidence. The current and parent identities use the navigation URL and parent location sealed into the active navigation-source snapshot before applying source-key normalization. Only an authenticated platform restoration fact, such as an exact document-portal host-path or archive-service mapping, may replace the requested URL when those identities are formed; ordinary or unverifiable file metadata cannot grant a different scope identity. Platform probes for document-portal host paths and platform archive-entry restoration are source-entry adapter work performed once per accepted source snapshot; source-key construction and equality consume that snapshot and never trigger platform probes. Replacing or discarding the active source snapshot is the invalidation boundary for both positive and negative platform facts.

Direct-media freshness changes only when the effective current key or parent scope key changes. Resolving pending direct-image confirmation to an equivalent displayed URL is a phase change under the same freshness evidence.
