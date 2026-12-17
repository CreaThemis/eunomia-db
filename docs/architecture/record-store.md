# EunomiaDB Record Store Architecture

## Status

Draft

## Overview

The record store subsystem provides persistent
record management across multiple database pages.

The record store operates above the pager and
record page subsystems.

## Storage Model

- Heap storage
- Fixed-size pages
- Variable-length records
- Append-only page allocation
- Linear free-space search

All data pages are currently treated as record pages.

## Record Identification

A record identifier consists of:

| Field   | Type     |
|---------|----------|
| Page ID | uint64_t |
| Slot ID | uint16_t |

Slot identifiers are zero-based.

Record identifiers remain valid across database
reopening under the current append-only model.

Native record identifier structures must not be
written directly to persistent storage.

## Ownership

The database owns the record store instance.

The record store borrows the pager instance.

The record store must be destroyed before the pager.

Inserted record objects remain owned by the caller.

Retrieved records are newly allocated objects
owned by the caller.

## Record Insertion

1. Validate the record and arguments.
2. Calculate the encoded record size.
3. Reject oversized records.
4. Search existing record pages.
5. Check available free space.
6. Allocate a new page if necessary.
7. Insert the encoded record.
8. Write the modified page through the pager.
9. Return the record identifier.

## Record Retrieval

1. Validate the record identifier.
2. Read the containing page.
3. Validate the slot identifier.
4. Decode the stored record.
5. Transfer ownership to the caller.

## Record Counting

The total record count is calculated by scanning
all data pages and summing their slot counts.

No persistent record counter is maintained.

## Persistence

Record pages are written through the pager.

The record store maintains no independent
persistent metadata.

Existing records can be retrieved after reopening
the database using their original identifiers.

Explicit flushing is delegated to the pager.

## Complexity

| Operation | Complexity |
|-----------|------------|
| Insertion | O(P)       |
| Retrieval | O(1)       |
| Counting  | O(P)       |

P represents the number of data pages.

The complexity excludes record encoding,
decoding and page validation costs.

## Limitations

- No record deletion
- No record updates
- No table isolation
- No schema enforcement
- No free-space index
- No overflow records
- No page cache
- No transaction support
- No atomic page allocation and insertion
- No crash recovery
- No concurrent access guarantees

## Future Extensions

- Table-specific page management
- Page type identification
- Free-space management
- Record iteration
- Record deletion and updates
- Overflow pages
- B+Tree integration
- Write-ahead logging
- Transaction management