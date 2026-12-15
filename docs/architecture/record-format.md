# EunomiaDB Record Binary Format

## Status

Draft

## Overview

The record codec converts logical records into
a portable binary representation.

The format is independent of physical page
allocation and table schemas.

## Byte Order

All multibyte integer fields use little-endian
byte order.

## Record Header

The record header occupies 8 bytes.

| Offset | Size | Field        | Type     |
|--------|------|--------------|----------|
| 0      | 4    | Record Size  | uint32_t |
| 4      | 2    | Column Count | uint16_t |
| 6      | 2    | Flags        | uint16_t |

Record Size includes both the header and payload.

## Record Payload

The payload consists of sequentially encoded
database values.

Each value is encoded using the existing
EunomiaDB value binary format.

No alignment padding is inserted between values.

## Column Count

Minimum column count: 0

Maximum column count: 1024

## Record Flags

All flags must be zero in the current format.

Nonzero flags are reserved for future extensions.

## Encoding

The required buffer size is calculated before
encoding begins.

The encoder does not allocate the output buffer.

## Decoding

The decoder creates a new record instance.

Decoded values are transferred into the record
using move semantics.

Partial records are destroyed if decoding fails.

The caller owns the decoded record.

## Sequential Records

Multiple records may be stored consecutively
within a binary buffer.

The consumed byte count identifies the beginning
of the next record.

## Validation

The decoder checks:

- Minimum header size
- Declared record size
- Column count boundaries
- Supported record flags
- Individual value encoding
- Exact payload consumption

## Limitations

- No record identifier
- No checksum
- No compression
- No schema enforcement
- No physical page allocation
- No overflow page support

## Future Extensions

- Slotted page integration
- Record identifiers
- Record checksums
- Overflow records
- Record compression