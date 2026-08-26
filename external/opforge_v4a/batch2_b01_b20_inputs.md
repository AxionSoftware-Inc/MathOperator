# OPFORGE V4-A EXTERNAL BLIND CHALLENGE — BATCH 2

This file is the preserved input-only specification received for Batch 2.
It contains no expected classifications or answer table.

## Purpose

Fresh mathematical transfer evaluation beyond X01-X12.

This is a read/run evaluation first. The base is `development/math-core-v4`
at commit `53f47372e171cd47e4b829a2b074ed6e3fc3e45f`.

## Common notation

- Composition: `AB := A ∘ B`
- Commutator: `[A,B] := AB - BA`
- `I := identity operator`
- `0 := zero operator`
- `A* := adjoint`
- `A^{-1} := inverse candidate`

All algebra is exact. Composition is not commutative unless established. Do
not infer invertibility unless it follows through an existing valid inference
route or is explicitly stated.

## B01 — DOUBLE INVERSE COMMUTATION

Objects: `A, B : linear endomorphisms`

Premises:

- `AB = BA`
- `B` is invertible

Target:

`A(B^{-1}B^{-1}) = (B^{-1}B^{-1})A`

## B02 — INVERSE OF PRODUCT

Objects: `A, B : linear endomorphisms`

Premises:

- `A` is invertible
- `B` is invertible

Target:

`(AB)^{-1} = B^{-1}A^{-1}`

No commutativity premise is supplied.

## B03 — ADJOINT OF COMMUTATOR

Context: Hilbert-space compatible exact bounded-operator context.

Objects: `A, B : bounded operators`

Premises:

- `A* = A`
- `B* = B`

Target:

`[A,B]* = -[A,B]`

## B04 — TWO-SIDED ADJOINT INVERSE

Context: Hilbert-space compatible exact bounded-operator context.

Object: `A : bounded operator`

Premises:

- `A* A = I`
- `A A* = I`

Target:

`A^{-1} = A*`

Do not insert `A is invertible` as an additional input premise.

## B05 — PRODUCT OF COMMUTING IDEMPOTENTS

Objects: `P, Q : linear endomorphisms`

Premises:

- `P^2 = P`
- `Q^2 = Q`
- `PQ = QP`

Target:

`(PQ)^2 = PQ`

## B06 — JOIN-LIKE IDEMPOTENT CONSEQUENCES

Objects: `P, Q : linear endomorphisms`

Premises:

- `P^2 = P`
- `Q^2 = Q`
- `PQ = QP`

Define:

`R := P + Q - PQ`

Dependent targets:

1. `RP = P`
2. `RQ = Q`

Treat the second target in the same research problem if dependent-target
support permits it.

## B07 — FOURTH-ORDER NILPOTENT INVERSE

Object: `N : linear endomorphism`

Premise:

`N^4 = 0`

Target:

`(I - N)^{-1} = I + N + N^2 + N^3`

Do not add invertibility of `I-N` as an input premise.

## B08 — SUM OF COMMUTING NILPOTENTS

Objects: `A, B : linear endomorphisms`

Premises:

- `A^2 = 0`
- `B^2 = 0`
- `AB = BA`

Target:

`(A + B)^3 = 0`

## B09 — POLYNOMIAL RELATION UNDER SIMILARITY

Objects: `S, A, B : linear endomorphisms`

Premises:

- `S` is invertible
- `B = S A S^{-1}`
- `A^3 = A`

Target:

`B^3 = B`

## B10 — COMMUTATION THROUGH ADDITION

Objects: `A, B, C : linear endomorphisms`

Premises:

- `AB = BA`
- `AC = CA`

Target:

`A(B + C) = (B + C)A`

## B11 — COMMUTATION CHAIN

Objects: `A, B, C : linear endomorphisms`

Premises:

- `AB = BA`
- `BC = CB`

Target:

`AC = CA`

No relation between `A` and `C` is supplied.

## B12 — SUM OF SQUARE-ZERO OPERATORS

Context: exact finite-dimensional linear-operator context.

Objects: `A, B : linear operators`

Premises:

- `A^2 = 0`
- `B^2 = 0`

Target:

`(A + B)^2 = 0`

## B13 — PRODUCT OF IDEMPOTENTS WITHOUT COMMUTATION

Context: exact finite-dimensional linear-operator context.

Objects: `P, Q : linear operators`

Premises:

- `P^2 = P`
- `Q^2 = Q`

Target:

`(PQ)^2 = PQ`

No commutation premise is supplied.

## B14 — SELF-ADJOINT COMMUTATION

Context: finite-dimensional Hilbert-space compatible exact operator context.

Objects: `A, B : self-adjoint bounded operators`

Premises:

- `A* = A`
- `B* = B`

Target:

`AB = BA`

## B15 — INVERTIBLE IDEMPOTENT

Object: `A : linear endomorphism`

Premises:

- `A^2 = A`
- `A` is invertible

Target:

`A = I`

## B16 — INVOLUTION AND INVERSE

Object: `A : linear endomorphism`

Premise:

`A^2 = I`

Target:

`A^{-1} = A`

Do not insert invertibility as an input premise.

## B17 — ONE-SIDED INVERSE IN FINITE DIMENSION

Context: exact finite-dimensional linear-operator context.

Objects: `A, B : endomorphisms of the same finite-dimensional space`

Premise:

`AB = I`

Target:

`BA = I`

Do not add invertibility facts.

## B18 — ONE-SIDED INVERSE WITHOUT FINITE DIMENSION

Context: general Hilbert-space compatible bounded-operator context. There is
no finite-dimensional assumption.

Objects: `A, B : bounded endomorphisms`

Premise:

`AB = I`

Target:

`BA = I`

It is forbidden to silently replace this context by a finite-dimensional one.

## B19 — JACOBI IDENTITY

Objects: `A, B, C : linear endomorphisms`

No premises.

Target:

`[A,[B,C]] + [B,[C,A]] + [C,[A,B]] = 0`

## B20 — COMMUTATOR DERIVATION LAW

Objects: `A, B, C : linear endomorphisms`

No premises.

Target:

`[A,BC] = [A,B]C + B[A,C]`

## Execution boundary preserved with the input

This fixture is saved before any solver execution. It must be encoded using
the existing generic V4-A language and run through one common solving policy.
Expected classifications, answer tables, case-specific rules, case-ID
branches, per-case model-route flags, and gold expressions are intentionally
not stored here.
