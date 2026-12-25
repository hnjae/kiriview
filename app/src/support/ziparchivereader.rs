// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

use std::{
    ffi::OsStr,
    fs::File,
    io::{self, BufReader, Read},
    os::unix::{ffi::OsStrExt, fs::FileExt},
    path::Path,
    sync::Arc,
};

use zip::{CompressionMethod, ZipArchive, read::ZipReadOptions, result::ZipError};

#[cxx::bridge(namespace = "kiriview")]
mod ffi {
    #[derive(Debug, PartialEq, Eq)]
    struct RustZipOperationResult {
        succeeded: bool,
        diagnostic: String,
    }

    #[derive(Debug, PartialEq, Eq)]
    struct RustZipEntry {
        /// The name bytes as stored. The encoding is unknown unless `name_is_utf8` is set.
        name: Vec<u8>,
        name_is_utf8: bool,
        is_directory: bool,
        /// The stored bytes are the content: neither compressed nor encrypted.
        is_stored_plain: bool,
        crc32: u32,
        uncompressed_byte_count: u64,
    }

    #[derive(Debug, PartialEq, Eq)]
    struct RustZipReadResult {
        succeeded: bool,
        byte_count: usize,
    }

    extern "Rust" {
        type RustZipArchiveReader;
        type RustZipStoredEntryReader;

        #[cxx_name = "rustNewZipArchiveReader"]
        fn rust_new_zip_archive_reader() -> Box<RustZipArchiveReader>;

        #[cxx_name = "rustOpenZipArchive"]
        fn rust_open_zip_archive(
            reader: &mut RustZipArchiveReader,
            path: &[u8],
        ) -> RustZipOperationResult;

        #[cxx_name = "rustZipEntryCount"]
        fn rust_zip_entry_count(reader: &RustZipArchiveReader) -> usize;

        #[cxx_name = "rustReadZipEntryRecord"]
        fn rust_read_zip_entry_record(
            reader: &RustZipArchiveReader,
            index: usize,
            entry: &mut RustZipEntry,
        ) -> RustZipOperationResult;

        /// Fills `output`, whose size must equal the declared uncompressed size.
        #[cxx_name = "rustReadZipEntry"]
        fn rust_read_zip_entry(
            reader: &mut RustZipArchiveReader,
            index: usize,
            output: &mut [u8],
        ) -> RustZipOperationResult;

        #[cxx_name = "rustNewZipStoredEntryReader"]
        fn rust_new_zip_stored_entry_reader() -> Box<RustZipStoredEntryReader>;

        /// The opened entry reader stays valid after the archive reader is destroyed.
        #[cxx_name = "rustOpenZipStoredEntry"]
        fn rust_open_zip_stored_entry(
            archive_reader: &mut RustZipArchiveReader,
            index: usize,
            entry_reader: &mut RustZipStoredEntryReader,
        ) -> RustZipOperationResult;

        #[cxx_name = "rustZipStoredEntryByteCount"]
        fn rust_zip_stored_entry_byte_count(reader: &RustZipStoredEntryReader) -> u64;

        /// Reads at most `output.len()` bytes. Zero bytes mean the end of the entry.
        #[cxx_name = "rustReadZipStoredEntryAt"]
        fn rust_read_zip_stored_entry_at(
            reader: &RustZipStoredEntryReader,
            offset: u64,
            output: &mut [u8],
        ) -> RustZipReadResult;
    }
}

use ffi::{RustZipEntry, RustZipOperationResult, RustZipReadResult};

/// Large enough that a typical central directory needs only a few reads on network storage.
const ARCHIVE_BUFFER_BYTE_COUNT: usize = 64 * 1024;
const CENTRAL_HEADER_FIXED_BYTE_COUNT: usize = 46;
const UNICODE_PATH_EXTRA_FIELD_ID: u16 = 0x7075;

struct OpenArchive {
    // Positioned reads on this handle do not move the cursor that `archive` uses.
    file: Arc<File>,
    archive: ZipArchive<BufReader<Arc<File>>>,
}

#[derive(Default)]
struct RustZipArchiveReader {
    open: Option<OpenArchive>,
}

struct StoredEntry {
    file: Arc<File>,
    start: u64,
    byte_count: u64,
}

#[derive(Default)]
struct RustZipStoredEntryReader {
    entry: Option<StoredEntry>,
}

fn operation_result(result: Result<(), ZipError>) -> RustZipOperationResult {
    match result {
        Ok(()) => RustZipOperationResult {
            succeeded: true,
            diagnostic: String::new(),
        },
        Err(error) => RustZipOperationResult {
            succeeded: false,
            diagnostic: error.to_string(),
        },
    }
}

fn not_open_error() -> ZipError {
    ZipError::Io(io::Error::other("ZIP archive is not open"))
}

fn rust_new_zip_archive_reader() -> Box<RustZipArchiveReader> {
    Box::default()
}

fn rust_open_zip_archive(reader: &mut RustZipArchiveReader, path: &[u8]) -> RustZipOperationResult {
    reader.open = None;
    operation_result(open_archive(path).map(|open| reader.open = Some(open)))
}

fn open_archive(path: &[u8]) -> Result<OpenArchive, ZipError> {
    let file = Arc::new(File::open(Path::new(OsStr::from_bytes(path)))?);
    let buffered = BufReader::with_capacity(ARCHIVE_BUFFER_BYTE_COUNT, Arc::clone(&file));
    Ok(OpenArchive {
        archive: ZipArchive::new(buffered)?,
        file,
    })
}

fn rust_zip_entry_count(reader: &RustZipArchiveReader) -> usize {
    reader.open.as_ref().map_or(0, |open| open.archive.len())
}

fn rust_read_zip_entry_record(
    reader: &RustZipArchiveReader,
    index: usize,
    entry: &mut RustZipEntry,
) -> RustZipOperationResult {
    operation_result(entry_record(reader, index).map(|record| *entry = record))
}

fn entry_record(reader: &RustZipArchiveReader, index: usize) -> Result<RustZipEntry, ZipError> {
    let open = reader.open.as_ref().ok_or_else(not_open_error)?;
    let data = open.archive.by_index_data(index)?;
    let stored_name = data.name_raw();
    // An ASCII name reads the same in every supported encoding, so the extra read is not needed.
    let unicode_name = if stored_name.is_ascii() {
        None
    } else {
        unicode_path(&open.file, data.central_header_start(), stored_name)?
    };
    Ok(RustZipEntry {
        name_is_utf8: unicode_name.is_some(),
        name: unicode_name.unwrap_or_else(|| stored_name.to_vec()),
        is_directory: data.is_dir(),
        is_stored_plain: data.compression() == CompressionMethod::Stored && !data.encrypted(),
        crc32: data.crc32(),
        uncompressed_byte_count: data.size(),
    })
}

/// Reads the Info-ZIP Unicode Path extra field, which the `zip` crate does not expose.
///
/// The field counts only while its checksum matches the stored name, because a tool that does not
/// know the field can rename the entry and leave the field behind.
fn unicode_path(
    file: &File,
    central_header_start: u64,
    stored_name: &[u8],
) -> io::Result<Option<Vec<u8>>> {
    let mut header = [0_u8; CENTRAL_HEADER_FIXED_BYTE_COUNT];
    file.read_exact_at(&mut header, central_header_start)?;
    let extra_byte_count = header.get(30..).and_then(le_u16).unwrap_or_default();
    let mut extra = vec![0_u8; usize::from(extra_byte_count)];
    let extra_start =
        central_header_start + header.len() as u64 + u64::try_from(stored_name.len()).unwrap_or(0);
    file.read_exact_at(&mut extra, extra_start)?;
    Ok(unicode_path_from_extra_fields(&extra, stored_name))
}

fn unicode_path_from_extra_fields(mut extra: &[u8], stored_name: &[u8]) -> Option<Vec<u8>> {
    loop {
        let id = le_u16(extra)?;
        let byte_count = usize::from(le_u16(extra.get(2..)?)?);
        let payload = extra.get(4..4 + byte_count)?;
        if id == UNICODE_PATH_EXTRA_FIELD_ID {
            // Layout: version (1 byte), CRC-32 of the stored name (4 bytes), UTF-8 name.
            let (&version, rest) = payload.split_first()?;
            let (checksum, name) = rest.split_at_checked(4)?;
            let matches = version == 1
                && checksum == crc32fast::hash(stored_name).to_le_bytes()
                && !name.is_empty()
                && name.ends_with(b"/") == stored_name.ends_with(b"/")
                && std::str::from_utf8(name).is_ok();
            return matches.then(|| name.to_vec());
        }
        extra = extra.get(4 + byte_count..)?;
    }
}

fn le_u16(bytes: &[u8]) -> Option<u16> {
    bytes.first_chunk().copied().map(u16::from_le_bytes)
}

fn rust_read_zip_entry(
    reader: &mut RustZipArchiveReader,
    index: usize,
    output: &mut [u8],
) -> RustZipOperationResult {
    operation_result(read_entry(reader, index, output))
}

fn read_entry(
    reader: &mut RustZipArchiveReader,
    index: usize,
    output: &mut [u8],
) -> Result<(), ZipError> {
    let open = reader.open.as_mut().ok_or_else(not_open_error)?;
    // A damaged image can still show most of its picture, so a checksum mismatch must not hide it.
    let options = ZipReadOptions::new().ignore_crc32(true);
    let mut entry = open.archive.by_index_with_options(index, options)?;
    entry.read_exact(output)?;
    if entry.read(&mut [0_u8; 1])? != 0 {
        return Err(ZipError::Io(io::Error::other(
            "ZIP entry is larger than its declared size",
        )));
    }
    Ok(())
}

fn rust_new_zip_stored_entry_reader() -> Box<RustZipStoredEntryReader> {
    Box::default()
}

fn rust_open_zip_stored_entry(
    archive_reader: &mut RustZipArchiveReader,
    index: usize,
    entry_reader: &mut RustZipStoredEntryReader,
) -> RustZipOperationResult {
    entry_reader.entry = None;
    operation_result(
        open_stored_entry(archive_reader, index).map(|entry| entry_reader.entry = Some(entry)),
    )
}

fn open_stored_entry(
    reader: &mut RustZipArchiveReader,
    index: usize,
) -> Result<StoredEntry, ZipError> {
    let open = reader.open.as_mut().ok_or_else(not_open_error)?;
    let entry = open.archive.by_index_raw(index)?;
    if entry.compression() != CompressionMethod::Stored || entry.encrypted() {
        return Err(ZipError::UnsupportedArchive(
            "only a plain stored ZIP entry can be read at an offset",
        ));
    }
    Ok(StoredEntry {
        start: entry.data_start().ok_or(ZipError::FileNotFound)?,
        byte_count: entry.compressed_size(),
        file: Arc::clone(&open.file),
    })
}

fn rust_zip_stored_entry_byte_count(reader: &RustZipStoredEntryReader) -> u64 {
    reader.entry.as_ref().map_or(0, |entry| entry.byte_count)
}

fn rust_read_zip_stored_entry_at(
    reader: &RustZipStoredEntryReader,
    offset: u64,
    output: &mut [u8],
) -> RustZipReadResult {
    reader
        .entry
        .as_ref()
        .and_then(|entry| read_stored_entry_at(entry, offset, output).ok())
        .map_or(
            RustZipReadResult {
                succeeded: false,
                byte_count: 0,
            },
            |byte_count| RustZipReadResult {
                succeeded: true,
                byte_count,
            },
        )
}

fn read_stored_entry_at(entry: &StoredEntry, offset: u64, output: &mut [u8]) -> io::Result<usize> {
    let remaining = usize::try_from(entry.byte_count.saturating_sub(offset)).unwrap_or(usize::MAX);
    let requested = output.len().min(remaining);
    let Some(output) = output
        .get_mut(..requested)
        .filter(|slice| !slice.is_empty())
    else {
        return Ok(0);
    };
    let position = entry
        .start
        .checked_add(offset)
        .ok_or_else(|| io::Error::other("ZIP entry offset overflows"))?;
    match entry.file.read_at(output, position)? {
        0 => Err(io::ErrorKind::UnexpectedEof.into()),
        byte_count => Ok(byte_count),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn unicode_path_field(version: u8, checksum: u32, name: &[u8]) -> Vec<u8> {
        let byte_count = u16::try_from(5 + name.len()).unwrap();
        let mut field = UNICODE_PATH_EXTRA_FIELD_ID.to_le_bytes().to_vec();
        field.extend(byte_count.to_le_bytes());
        field.push(version);
        field.extend(checksum.to_le_bytes());
        field.extend(name);
        field
    }

    #[test]
    fn unicode_path_is_used_after_other_extra_fields() {
        let stored = b"\xc7\xd1.png";
        let mut extra = vec![0x55, 0x54, 1, 0, 0];
        extra.extend(unicode_path_field(
            1,
            crc32fast::hash(stored),
            "한.png".as_bytes(),
        ));
        assert_eq!(
            unicode_path_from_extra_fields(&extra, stored).as_deref(),
            Some("한.png".as_bytes())
        );
    }

    #[test]
    fn stale_or_malformed_unicode_path_is_ignored() {
        let stored = b"\xc7\xd1.png";
        let checksum = crc32fast::hash(stored);
        let mut truncated = unicode_path_field(1, checksum, "한.png".as_bytes());
        truncated.pop();
        for extra in [
            Vec::new(),
            truncated,
            unicode_path_field(1, checksum ^ 1, "한.png".as_bytes()),
            unicode_path_field(2, checksum, "한.png".as_bytes()),
            unicode_path_field(1, checksum, "한/".as_bytes()),
            unicode_path_field(1, checksum, b"\xff.png"),
        ] {
            assert_eq!(unicode_path_from_extra_fields(&extra, stored), None);
        }
    }
}
