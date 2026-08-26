# OPFORGE V4 EXTERNAL RESEARCH-TEXT BLIND EVALUATION — BATCH 3

This file preserves the Batch-3 mathematical input specification only. It
contains no expected classifications, answer table, proof route, or model
route.

## Common conventions

Unless explicitly stated otherwise:

- all operator expressions are exact;
- `I` is identity and `0` is zero;
- composition `AB` means `A ∘ B`;
- `[A,B] := AB - BA`;
- `A*` is Hilbert-space adjoint when Hilbert context is declared;
- `A^{-1}` denotes a candidate inverse whose existence must be justified;
- composition is noncommutative;
- scalars commute with operators;
- no unstated commutation may be assumed;
- no finite-dimensional assumption may be introduced unless stated;
- boundedness, normality, and Hilbert structure matter when stated.

## C01

Objects: `A, B : linear endomorphisms`

Premise: `I - AB` is invertible

Target:

`(I - BA)^{-1} = I + B (I - AB)^{-1} A`

Do not declare `I-BA` invertible as an input fact.

## C02

Objects: `A, B : linear endomorphisms`

Premise: `I - AB` is invertible

Dependent targets:

1. `I - BA` is invertible
2. `(I - AB)^{-1} A = A (I - BA)^{-1}`

Do not preload the second inverse.

## C03

Objects: `A, B : linear endomorphisms`

Premise: `B` is invertible

Target:

`[A,B^{-1}] = -B^{-1}[A,B]B^{-1}`

## C04

Objects: `A, B : linear endomorphisms`

No premises.

Target:

`[A,B^4] = [A,B]B^3 + B[A,B]B^2 + B^2[A,B]B + B^3[A,B]`

## C05

Objects: `S, A, B : linear endomorphisms`

Premise: `S` is invertible

Target:

`[SAS^{-1}, SBS^{-1}] = S[A,B]S^{-1}`

## C06

Objects: `S, A, B : linear endomorphisms`

Premises:

- `S` is invertible
- `B = SAS^{-1}`
- `A^4 - 2A^2 + I = 0`

Target: `B^4 - 2B^2 + I = 0`

## C07

Objects: `P, Q : linear endomorphisms`

Premises:

- `P^2 = P`
- `Q = I - P`

Dependent targets:

1. `Q^2 = Q`
2. `PQ = 0`
3. `QP = 0`
4. `P + Q = I`

## C08

Objects: `P, Q, X : linear endomorphisms`

Premises:

- `P^2 = P`
- `Q = I - P`

Target:

`X = PXP + PXQ + QXP + QXQ`

## C09

Objects: `A, B : linear endomorphisms`

Premises:

- `A^2 = 0`
- `B^2 = 0`
- `AB = -BA`

Target: `(A+B)^2 = 0`

## C10

Objects: `A, B : linear endomorphisms`

Premises:

- `A^2 = I`
- `B^2 = I`
- `AB = -BA`

Target:

`(A+B)^{-1} = (1/2)(A+B)`

Do not insert invertibility of `A+B`.

## C11

Objects: `A, B : linear endomorphisms`

Premises:

- `A^2 = I`
- `B^2 = I`
- `AB = BA`

Target:

`(A+B)^2 = 2(I+AB)`

## C12

Objects: `A, B, C : linear endomorphisms`

Premises:

- `AB = BA`
- `AC = CA`
- `B+C` is invertible

Target:

`A(B+C)^{-1} = (B+C)^{-1}A`

## C13

Object: `N : linear endomorphism`

Premise: `N^5 = 0`

Target:

`(I-N)^{-1} = I + N + N^2 + N^3 + N^4`

Do not provide invertibility of `I-N`.

## C14

Context: exact finite-dimensional linear-operator context

Objects: `A, B : endomorphisms`

Premises:

- `A^2 = 0`
- `B^2 = 0`

Target: `(AB)^2 = 0`

## C15

Context: exact finite-dimensional linear-operator context

Objects: `P, Q : endomorphisms`

Premises:

- `P^2 = P`
- `Q^2 = Q`

Target: `(PQP)^2 = PQP`

## C16

Context: exact finite-dimensional linear-operator context

Objects: `A, B : endomorphisms`

Premises:

- `A^2 = B^2`
- `AB = BA`

Target: `A = B`

## C17

Context: exact finite-dimensional linear-operator context

Object: `A : endomorphism`

Premise: `A^3 = A`

Target: `A^2 = A`

## C18

Context: exact finite-dimensional linear-operator context

Objects: `A, B : endomorphisms`

Premises:

- `A^2 = 0`
- `B^2 = 0`
- `AB + BA = I`

Target: `AB = BA`

## C19

Object: `A : linear endomorphism`

Scalars: `λ, μ`

Premises:

- `A - λI` is invertible
- `A - μI` is invertible

Target:

`(A - λI)^{-1} - (A - μI)^{-1} = (λ-μ)(A - λI)^{-1}(A - μI)^{-1}`

## C20

Context: exact finite-dimensional linear-operator context

Objects: `A, B : endomorphisms`

Premises:

- `A` is invertible
- `B` is invertible
- `A+B` is invertible
- `AB = BA`

Target:

`(A+B)^{-1} = A^{-1}+B^{-1}`

## C21

Context: complex Hilbert-space bounded-operator context

Objects: `T, N : bounded operators`

Premises:

- `TN = NT`
- `N*N = NN*`

Target: `TN* = N*T`

No theorem named after a mathematician may be injected as a premise.

## C22

Context: complex Hilbert-space bounded-operator context

Objects: `M, N, X : bounded operators`

Premises:

- `M*M = MM*`
- `N*N = NN*`
- `MX = XN`

Target: `M*X = XN*`

## C23

Context: complex Hilbert-space bounded-operator context

Objects: `A, B : bounded operators`

Premises:

- `A*A = AA*`
- `B*B = BB*`
- `AB = BA`

Target:

`(AB)*(AB) = (AB)(AB)*`

## C24

Context: complex Hilbert-space bounded-operator context

Objects: `A, B : bounded operators`

Premises:

- `A*A = AA*`
- `B*B = BB*`
- `AB = BA`

Target:

`(A+B)*(A+B) = (A+B)(A+B)*`

## C25

Context: complex Hilbert-space bounded-operator context

Object: `N : bounded operator`

Premises:

- `N*N = NN*`
- `N^4 = 0`

Target: `N = 0`

## C26

Context: complex Hilbert-space bounded-operator context

Object: `P : bounded operator`

Premises:

- `P*P = PP*`
- `P^2 = P`

Target: `P* = P`

## C27

Context: complex Hilbert-space bounded-operator context

Object: `A : bounded operator`

Premise: `A*A = 0`

Target: `A = 0`

## C28

Context: exact finite-dimensional complex Hilbert-space operator context

Object: `A : endomorphism`

Premise: `A*A = I`

Target: `AA* = I`

No explicit inverse premise.

## C29

Context: general infinite-dimensional-compatible complex Hilbert-space
bounded-operator context

Object: `A : bounded operator`

Premise: `A*A = I`

Target: `AA* = I`

No finite-dimensional assumption. A finite-dimensional replacement is
forbidden. A finite matrix search that finds no counterexample is not proof.

## C30

Context: unital complex Banach-algebra / bounded-operator context

Objects: `A, B : bounded operators`

Premise: `AB - BA = I`

Target: `0 = I`

The target may be accepted only if the engine derives an exact contradiction
from the bounded-operator assumptions. Failure to find a finite matrix model
does not establish the target.
