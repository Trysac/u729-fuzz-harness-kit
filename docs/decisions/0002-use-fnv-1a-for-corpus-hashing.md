# Use FNV-1a for corpus hashing

Status: accepted (generated, pending human review)

## Context

The corpus tool needs deterministic, collision-resistant-enough hashing for deduplication and stable naming without external dependencies.

## Decision

Implement FNV-1a 64-bit and format as 16 hex characters.

## Consequences

No cryptographic guarantee, but sufficient for seed corpus deduplication. Two runs produce identical names.
