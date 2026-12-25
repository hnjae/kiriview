# Libarchive TAR And 7z Supplier

## Context

KArchive decompresses a complete 7z archive into memory when KiriView reads the first entry. That work happens inside the supplier, before any application limit applies.

A measurement on 2026-12-25 used 300 JPEG pages (244 MB) on a local disk and libarchive 3.8.10:

| 7z layout | Supplier | First page | Next page | Jump to the middle | Peak memory |
| --------- | -------- | ---------- | --------- | ------------------ | ----------- |
| One solid block | KArchive | 7.5 s | 0 s | 0 s | 1005 MB |
| One solid block | libarchive | 0.02 s | 0.02 s | 3.2 s | 46 MB |
| One solid block | `sevenz-rust2` 0.30.0, one thread | 0.03 s | 0.1 s | 4.4 s | 44 MB |
| One block per file | KArchive | 5.2 s | 0 s | 0 s | 276 MB |
| One block per file | libarchive | 0.02 s | 0.02 s | 2.4 s | 15 MB |
| One block per file | `sevenz-rust2` 0.30.0, one thread | 0.03 s | 0.03 s | 0.03 s | 5 MB |

A 0.7 MB 7z archive that expands to 3 GB terminated a KArchive test process that had a 2 GB address-space limit. The other two libraries read the archive under the same limit.

All ten 7z codec and filter combinations that KArchive read in the test were also readable with libarchive. A TAR archive with the same pages opened in about 260 ms with KArchive and in 2.4 ms with libarchive.

## Decision

Libarchive is the opened-collection media entry supplier for TAR, 7z, and RAR. The `zip` crate remains the supplier for ZIP. The application does not use KArchive; tests use it to write sample archives and to compare ZIP entry names.

TAR archives follow the sequential reader rules that [ADR 0001](0001-single-open-media-entry-source.md) defines for libarchive. KiriView does not play video entries of TAR archives.

## Rejected Alternatives

- Keeping KArchive for 7z: an archive that a user downloads can exhaust memory and terminate the application.
- `sevenz-rust2`: its public interface decodes a solid block from the start for each page, so the last page of the solid sample took 8.8 s. It also adds a dependency for a rarely used format.
- Keeping KArchive for TAR only: it would keep a third supplier and its adapter for one format.
- Playing TAR video entries by file offset: the offset is not valid for compressed or sparse entries, and the use case does not justify the extra path.

## Consequences

The first page of a 7z archive appears without waiting for the complete archive, and memory use no longer grows with the size of the archive.

A backward or distant page change in a 7z archive replays the archive from its start and can take seconds. In a TAR archive, the replay reads only the entry headers, but each header can cost a round trip on network storage. Network storage was not measured.

Libarchive must build its complete reader state from the archive header before KiriView can apply its collection-enumeration limits, so the risk accepted in [ADR 0011](0011-karchive-supplier-resource-boundary.md) remains for that work.
