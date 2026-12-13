# EunomiaDB Pager Architecture

## Status

Draft

## Overview

The pager provides page-based access to the
underlying database storage.

Higher-level components must access database
pages through the pager instead of calculating
physical file offsets directly.

## Page Specifications

- Page size: 4096 bytes
- Page identifier: uint64_t
- Metadata page: Page 0
- First data page: Page 1
- Allocation strategy: Append-only

## Physical Addressing

File Offset = Page ID * Page Size

Page offsets must remain within the supported
signed 64-bit storage offset range.

## Ownership

The database owns:

- Storage instance
- File header
- Pager instance

The pager borrows references to the storage
instance and file header.

The pager must be destroyed before its
dependencies.

## Page Allocation

1. Validate pager state.
2. Calculate the next page identifier.
3. Validate the physical offset.
4. Initialize the page with zero bytes.
5. Append the page to storage.
6. Flush storage buffers.
7. Update the persistent file header.
8. Flush storage buffers.
9. Update the in-memory file header.

## Metadata Protection

Page 0 must not be accessed through normal
pager read and write operations.

## Error Handling

The pager rejects invalid page identifiers,
invalid arguments and unsupported offsets.

After a write or flush failure, the pager
enters a failed state.

Further page operations are rejected.

## Limitations

- No page cache
- No LRU replacement
- No free-page reuse
- No write-ahead logging
- No atomic page allocation
- No crash recovery
- No concurrent access support
- No guaranteed physical disk synchronization

## Future Extensions

- Page cache
- Dirty-page management
- Free-page management
- Page checksums
- Write-ahead logging
- Transaction management
- Page pinning
- Reference counting