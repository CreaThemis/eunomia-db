# EunomiaDB Value Binary Format

## Status

Draft

## Overview

The value codec converts internal database values
into a platform-independent binary representation.

The binary representation does not contain
native pointers or structure padding.

## Byte Order

All multibyte numeric fields use little-endian
byte order.

## Type Identifiers

| Type    | Identifier |
|---------|------------|
| NULL    | 0x00       |
| INTEGER | 0x01       |
| REAL    | 0x02       |
| TEXT    | 0x03       |
| BLOB    | 0x04       |

## NULL Format

| Offset | Size | Description |
|--------|------|-------------|
| 0      | 1    | Type tag    |

Total size: 1 byte.

## INTEGER Format

| Offset | Size | Description    |
|--------|------|----------------|
| 0      | 1    | Type tag       |
| 1      | 8    | Signed integer |

Integers use a signed 64-bit two's complement
binary representation.

Total size: 9 bytes.

## REAL Format

| Offset | Size | Description |
|--------|------|-------------|
| 0      | 1    | Type tag    |
| 1      | 8    | Binary64    |

REAL values use IEEE 754 binary64 representation.

Unsupported floating-point representations
must be rejected.

Total size: 9 bytes.

## TEXT and BLOB Format

| Offset | Size | Description    |
|--------|------|----------------|
| 0      | 1    | Type tag       |
| 1      | 4    | Payload length |
| 5      | N    | Payload        |

Payload length is an unsigned 32-bit integer.

TEXT does not store its terminating NUL byte.

Embedded NUL bytes are preserved.

Empty TEXT and BLOB values remain distinct
from NULL.

## Sequential Encoding

Multiple encoded values may be stored
consecutively in a single buffer.

Encoding reports the number of bytes written.

Decoding reports the number of bytes consumed.

## Ownership

Decoding creates an independently owned value.

Temporary resources are released on failure.

Successful decoding transfers ownership to
the destination value.

The destination must be initialized before use.

Input and output buffers must not overlap
the value object or its owned payload during
encoding.

## Validation

The decoder must reject:

- Unknown type identifiers
- Truncated headers
- Truncated numeric payloads
- Invalid payload lengths
- Unsupported REAL representations

The decoder must validate payload boundaries
before allocating memory.

## Limitations

- No compression
- No checksum
- No variable-length integer encoding
- No UTF-8 validation
- No record-level encoding
- No overflow-page support
- No configurable allocation limit

The maximum representable variable payload
length is UINT32_MAX bytes.

Actual supported payload sizes depend on
available memory and platform size limits.

## Future Extensions

- Record binary format
- Null bitmap
- Variable-length integer encoding
- Overflow pages
- Record checksums
- Configurable resource limits