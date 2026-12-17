# EunomiaDB Record Page Architecture

## Status

Draft

## Overview

The record page subsystem provides physical storage
for variable-length encoded database records.

Record pages use a slotted page architecture.

## Page Specifications

- Page size: 4096 bytes
- Header size: 16 bytes
- Slot size: 4 bytes
- Byte order: Little-endian
- Allocation strategy: Append-only

## Page Header

| Offset | Size | Field          | Type     |
|--------|------|----------------|----------|
| 0      | 4    | Magic          | Bytes    |
| 4      | 2    | Format Version | uint16_t |
| 6      | 2    | Slot Count     | uint16_t |
| 8      | 2    | Free Start     | uint16_t |
| 10     | 2    | Free End       | uint16_t |
| 12     | 4    | Flags          | uint32_t |

Magic: EDRP

Format Version: 1

## Slot Format

| Offset | Size | Field         | Type     |
|--------|------|---------------|----------|
| 0      | 2    | Record Offset | uint16_t |
| 2      | 2    | Record Length | uint16_t |

## Physical Layout

The slot directory grows from the beginning
of the page toward the end.

Record payloads grow from the end of the page
toward the beginning.

## Free Space

Free Space = Free End - Free Start

Insertion requires sufficient space for both
the encoded record and its slot entry.

## Record Identification

Records are identified by a zero-based slot ID
within their containing page.

## Ownership

Record pages do not retain references to
inserted record objects.

Retrieved records are newly allocated objects.

The caller is responsible for destroying them.

## Persistence

The record page subsystem operates on
in-memory page buffers.

Physical persistence is handled by the pager.

## Validation

Validation includes:

- Magic identifier
- Format version
- Supported flags
- Slot directory boundaries
- Free space boundaries
- Record boundaries
- Record allocation continuity
- Encoded record length consistency

Full payload decoding is performed during
record retrieval.

## Future Extensions

- Record deletion
- Record updates
- Slot reuse
- Page compaction
- Overflow pages
- Checksums
- Transaction support