# EunomiaDB Value Architecture

## Status

Draft

## Overview

The value subsystem provides a unified internal
representation of database values.

## Supported Types

| Type    | Identifier | Representation |
|---------|------------|----------------|
| NULL    | 0          | No payload     |
| INTEGER | 1          | int64_t        |
| REAL    | 2          | double         |
| TEXT    | 3          | Byte sequence  |
| BLOB    | 4          | Byte sequence  |

## Memory Representation

Values use a tagged union.

INTEGER and REAL are stored directly.

TEXT and BLOB use dynamically allocated buffers
managed by the EunomiaDB pointer subsystem.

## Lifecycle

Every value must be initialized before use.

Initialization produces a NULL value.

Destroying a value releases its owned resources
and resets it to NULL.

Initialization must not be repeated on a value
that owns allocated resources.

## Ownership

Each dynamically allocated value has exactly
one owner.

Raw structure assignment is prohibited for
values containing owned resources.

## Copy Semantics

Copy operations perform deep copies.

The source and destination own independent
memory allocations.

## Move Semantics

Move operations transfer ownership without
copying the underlying payload.

The source is reset to NULL.

Existing destination resources are released.

## Borrowed References

Getter functions return borrowed references.

Borrowed references remain valid only while
the owning value remains unchanged and alive.

## Text Representation

TEXT values store an explicit byte length.

An additional terminating NUL byte is allocated.

The terminating byte is not included in the
logical value size.

Embedded NUL bytes are supported.

UTF-8 is the intended text encoding.

## Binary Representation

BLOB values store arbitrary byte sequences.

No text encoding is applied.

## Empty Values

Empty TEXT and BLOB values are distinct from NULL.

## Limitations

- No implicit type conversion
- No UTF-8 validation
- No collation
- No SQL comparison semantics
- No decimal arithmetic
- No reference counting
- No thread safety
- No persistent value encoding yet

## Future Extensions

- Value serialization
- Record encoding
- SQL comparison semantics
- Numeric conversion
- Decimal values
- Date and time values
- Collation