# EunomiaDB Record Architecture

## Status

Draft

## Overview

The record subsystem provides an internal
representation of a database row.

A record consists of an ordered collection
of independently managed database values.

The record subsystem is independent of
table schemas and physical storage.

## Record Structure

A record contains:

- Column count
- Pointer manager ownership object
- Contiguous value array

The internal structure is opaque.

## Column Management

- Zero-based column indexing
- Minimum column count: 0
- Maximum column count: 1024
- Newly created columns contain NULL
- All supported value types are permitted

## Memory Ownership

The record owns its value array through
the EunomiaDB pointer subsystem.

Each value independently owns its
dynamically allocated payload.

Destroying a record releases all values
and the underlying value array.

## Copy Semantics

Record copying performs a deep copy.

The destination does not share owned
payloads with the source.

Allocation failures during preparation
leave the destination unchanged.

## Move Semantics

Record moving transfers ownership of
the entire value array.

The source becomes an empty record
after a successful move.

Self-move operations are permitted.

## Borrowed References

Column access returns a read-only
borrowed reference.

Borrowed references must not be destroyed
or modified by the caller.

Borrowed references must not be retained
across record mutation, resizing,
ownership transfer, or destruction.

## Resize Semantics

Increasing the column count preserves
existing values and initializes new
columns to NULL.

Decreasing the column count preserves
the remaining prefix of values and
releases removed values.

Resize operations prepare a temporary
record before replacing the original.

## Validation

Record validation checks:

- Column count boundaries
- Pointer ownership consistency
- Allocation size consistency
- Individual value validity

## Limitations

- No schema enforcement
- No column names
- No record identifiers
- No physical page representation
- No concurrent access guarantees
- No reference counting

## Future Extensions

- Record binary codec
- Record identifiers
- Schema validation
- Slotted pages
- Overflow pages
- Record comparison
- Record iteration