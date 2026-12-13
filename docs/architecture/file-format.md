# EunomiaDB File Format Specification

## Status

Draft

## Format Version

1

## General Specifications

- File extension: .edb
- Byte order: Little Endian
- Page size: 4096 bytes
- File header size: 64 bytes
- Magic number: EUNOMIAD
- Character encoding: UTF-8
- Page identifiers: unsigned 64-bit integers
- Invalid page identifier: UINT64_MAX

## Page Layout

Page 0 is reserved for database metadata.

All subsequent pages are reserved for database
structures and user data.

## File Header

| Offset | Size | Field |
|--------|------|-------|
| 0      | 8    | Magic Number |
| 8      | 4    | Format Version |
| 12     | 4    | Page Size |
| 16     | 8    | Page Count |
| 24     | 8    | Schema Page |
| 32     | 8    | Free Page |
| 40     | 8    | Flags |
| 48     | 16   | Reserved |

## Initialization

A newly created database contains one page.

Page Count is initialized to 1.

Schema Page and Free Page are initialized
to UINT64_MAX.

Flags and reserved bytes are initialized to zero.

## Validation

The database engine must reject:

- Invalid magic numbers
- Unsupported format versions
- Unsupported flags
- Invalid page sizes
- Invalid page counts
- Out-of-range metadata page identifiers
- Inconsistent file sizes
- Non-zero reserved header bytes

## Compatibility

The file format version is independent of
the database engine version.

Native C structures must not be written directly
to persistent storage.

All integer fields must be serialized explicitly.

## Limitations

- Fixed page size
- No checksum
- No write-ahead logging
- No crash recovery
- No concurrent writer support
