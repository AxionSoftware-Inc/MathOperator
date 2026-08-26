# OpForge External Blind Challenge X01-X12 — Input Specification

This file contains the durable external input specification only. It contains
no expected classifications, gold answers, evaluator thresholds, or observed
engine outcomes.

## Common semantics

Unless a problem says otherwise:

- operators are exact symbolic linear endomorphisms on a common space;
- composition `AB` means `A ∘ B`;
- `I` is identity;
- equality is exact symbolic equality;
- `[A,B] := AB - BA`;
- no numerical approximation is allowed;
- no undeclared commutativity may be assumed.

## X01

Objects: `A, B, C : linear operators`

Premises:

- `AB = BA`
- `AC = CA`

Target: `A(BC) = (BC)A`

## X02

Objects: `A, B : linear operators`

Premises:

- `AB = BA`
- `B` is invertible

Target: `A B^{-1} = B^{-1} A`

## X03

Context: Hilbert-space compatible exact operator context

Objects: `A, B : bounded operators`

Premises:

- `A* = A`
- `B* = B`
- `AB = BA`

Target: `(AB)* = AB`

## X04

Context: Hilbert-space compatible exact operator context

Object: `A : invertible bounded operator`

Target: `(A^{-1})* = (A*)^{-1}`

## X05

Objects: `P, Q : linear operators`

Premises:

- `P^2 = P`
- `Q^2 = Q`
- `PQ = QP`

Define: `R := P + Q - PQ`

Target: `R^2 = R`

## X06

Objects: `A, B, C : linear operators`

Premises:

- `AB - BA = C`
- `AC = CA`

Target: `A B^2 - B^2 A = C B + B C`

## X07

Object: `N : linear operator`

Premise: `N^3 = 0`

Target: `(I - N)^{-1} = I + N + N^2`

The engine must establish any required inverse relation exactly. Do not insert
invertibility of `(I-N)` as an extra premise.

## X08

Objects: `S, A, B : linear operators`

Premises:

- `S` is invertible
- `B = S A S^{-1}`
- `A^2 = 0`

Target: `B^2 = 0`

## X09

Object: `A : linear operator`

Premise: `A^2 = I`

Target: `A = I`

If the target is not implied, the engine may falsify only through its normal
accepted exact-counterexample path. Do not add dimensions or concrete matrices
unless the existing exact counterexample mechanism legitimately introduces a
compatible model.

## X10

Context: exact finite-dimensional linear-operator context

Objects: `A, B : linear operators`

Premise: `AB = 0`

Target: `BA = 0`

If falsifying, require a replay-valid exact model satisfying the premise and
violating the target.

## X11

Context: Hilbert-space compatible exact operator context

Objects: `A, B : bounded operators`

Premises:

- `A* = A`
- `B* = B`

Target: `(AB)* = AB`

No commutativity premise is given. Do not silently infer `AB = BA`.

## X12

Objects: `A, B : invertible linear operators`

Premise: `AB = BA`

Targets:

1. `A^{-1} B^{-1} = B^{-1} A^{-1}`
2. `(AB)^{-1} = A^{-1} B^{-1}`

Treat this as one research problem with two dependent target obligations if
the representation supports that natively. If not, report that representation
limitation instead of silently splitting the scientific claim.
