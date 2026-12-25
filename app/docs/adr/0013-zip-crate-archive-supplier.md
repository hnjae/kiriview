# Zip Crate Archive Supplier

Status: Partially superseded by [ADR 0014](0014-libarchive-tar-and-7z-supplier.md), which moves TAR and 7z from KArchive to libarchive.

## Context

CBZ and ZIP are the most common comic archive formats, and users keep them on network storage where each read costs a round trip or a disk seek. KArchive's `KZip` visits the local header of every entry when it opens an archive, although the central directory at the end of the file already lists all entries.

A measurement on 2026-12-25 compared both suppliers on archives of 1 MiB uncompressed pages on a local disk, with other work running on the machine:

| Pages | `KZip` open | `zip` 9.10.1 open |
| ----- | ----------- | ----------------- |
| 300 | 63 to 94 ms | 0.5 to 0.9 ms |
| 3000 | 664 to 777 ms | 2.7 to 3.5 ms |

For the 3000-page archive, `KZip` issued 3047 reads and `zip` issued 223. The time to read one page was similar. Network storage was not measured.

## Decision

The Rust support library reads ZIP and CBZ archives through the `zip` crate. KArchive remains the supplier for TAR and 7z, and libarchive remains the supplier for RAR.

The `zip` crate is built with Deflate support only.

The bridge returns entry names as stored bytes. C++ decodes the names with Qt and follows the same encoding choice as `KZip`, because the `zip:` URLs that KiriView gives to KDE applications select an entry by the name that `KZip` decodes. KiriView selects entries by their archive index, not by name.

An entry whose content does not match its CRC32 is still returned, because a damaged image can show most of its picture.

## Rejected Alternatives

- Keeping `KZip`: its public interface has no way to skip the local headers.
- Replacing the TAR and 7z supplier as well: TAR has no central index to benefit from, and the 7z gain does not justify another dependency.
- The entry names that the `zip` crate decodes: the crate assumes CP437 for every name that the archive does not declare as UTF-8, which garbles CP949 and CP932 names.

## Consequences

The number of reads needed to open a ZIP archive depends on the size of the central directory instead of the number of entries.

KiriView maintains the locale-to-code-page table itself. If `KZip` changes its table, a test that compares both fails.

The supplier parses the complete central directory before KiriView can apply its collection-enumeration limits. The risk accepted in [ADR 0011](0011-karchive-supplier-resource-boundary.md) therefore also applies to the `zip` crate.
