# Probabilistic ZIP Thumbnail Identity

## Context

The desktop thumbnail cache needs an identity for each image entry of an opened ZIP archive. A payload digest identifies the content reliably, but KiriView must read and decompress the entry to compute the digest. That work is the cost a cache hit is meant to avoid.

A ZIP record already states the CRC32 and the uncompressed byte size of its entry. KiriView can read both values without reading the entry. The pair is not unique: two different images can have the same CRC32 and the same size.

## Decision

The persistent thumbnail cache identity of an image entry in an opened ZIP archive is its CRC32 and uncompressed byte size only. Archive location, entry path, timestamps, and a payload digest are not part of the identity.

KiriView accepts the risk that a cache lookup returns a stale or unrelated preview for such an entry.

Entries in TAR, 7z, and RAR archives have no persistent identity and no generated thumbnail. TAR records hold no content checksum. 7z and RAR records hold one, but libarchive does not expose it.

## Consequences

Cache lookup needs no entry bytes. Entries with the same CRC32 and size share one cached thumbnail across archives and sessions, so a moved, renamed, or copied archive reuses its thumbnails.

A collision can show the wrong preview in the thumbnail strip. The effect stops there, because [Thumbnail Source Adapters](../architecture/thumbnail-source-adapters.md#cache-and-provider-boundary) forbids any use of this identity for navigation, displayed media bytes, deletion, or session identity.

Reconsider the exclusion of the other formats if their supplier exposes a content checksum without decompression.
