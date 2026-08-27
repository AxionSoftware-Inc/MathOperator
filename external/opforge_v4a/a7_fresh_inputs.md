# V4-A A7 fresh blind batch — input specification

This fixture was authored after the A7 implementation work. It contains
premises, targets, and declared regimes only. Expected classifications are
stored separately for the evaluator and are not input to the production V4-A
library.

## F01 — five-factor normal product

Space `H`; operators `A,B,C,D,E : H -> H`; Hilbert-space regime.

For each `X` in `{A,B,C,D,E}`, premise `X* X = X X*`.
For every distinct pair, premise `XY = YX`.

Target: `(ABCDE)* (ABCDE) = (ABCDE) (ABCDE)*`.

## F02 — degree-ten polynomial through a similarity chain

Space `H`; operators `A,B,C,S,R : H -> H`.
`S` and `R` are invertible.

Premises:

- `B = S A S^{-1}`;
- `C = R B R^{-1}`;
- `A^10 - 5A^8 + 3A^6 - 2A^4 + A^2 - I = 0`.

Target: `C^10 - 5C^8 + 3C^6 - 2C^4 + C^2 - I = 0`.

## F03 — inverse of a four-component sum

Space `H`; operators `A,B,C,D,E : H -> H`.
`B+C+D+E` is invertible.

Premises: `AB=BA`, `AC=CA`, `AD=DA`, `AE=EA`.

Target: `A(B+C+D+E)^{-1} = (B+C+D+E)^{-1}A`.

## F04 — divisible nilpotent power

Space `H`; operator `N : H -> H`; Hilbert-space regime.

Premises: `N*N = NN*` and `N^15 = 0`.

Target: `N^3 = 0`.

## F05 — non-divisible nilpotent control

Space `H`; operator `N : H -> H`; Hilbert-space regime.

Premises: `N*N = NN*` and `N^10 = 0`.

Target: `N^3 = 0`.

## F06 — missing invertibility control

Space `H`; operators `A,B,C,D,E : H -> H`.

Premises: `AB=BA`, `AC=CA`, `AD=DA`, `AE=EA`.

Target: `A(B+C+D+E)^{-1} = (B+C+D+E)^{-1}A`.

## F07 — incompatible finite-dimensional regime control

Space `H`; operators `A,B : H -> H`.

Premises: `AB=I`.
The declared finite-dimensional side condition is explicitly incompatible.

Target: `BA=I`.

## F08 — incompatible Hilbert regime control

Space `H`; operators `A,B : H -> H`.
The declared Hilbert-space side condition is explicitly incompatible.

Premises: `A*A=AA*`, `B*B=BB*`, and `AB=BA`.

Target: `(AB)* = AB`.

## F09 — similarity of a composite core

Space `H`; operators `A,B,C,S : H -> H`; `S` is invertible.

Premises:

- `C = S (AB) S^{-1}`;
- `(AB)^4 - 2(AB)^2 + I = 0`.

Target: `C^4 - 2C^2 + I = 0`.

## F10 — exact finite falsification control

Space `H` has dimension `2`; operator `A : H -> H`.

Premise: `A^2 = 0`.

Target: `A = I`.
