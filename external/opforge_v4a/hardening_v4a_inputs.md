# V4-A hardening batch — fresh documented problems

This batch is authored for the post-freeze hardening branch. It is an
external input specification only: it contains typed mathematical premises,
targets, and declared regimes, but no expected classifications or solution
hints. The production-linked runner must receive these problems without
reading evaluator data.

## Algebraic normalization and congruence

1. Prove scalar additivity over an operator: `(λ + μ)A = λA + μA`.
2. Prove scalar distribution over an operator sum: `λ(A + B) = λA + λB`.
3. Prove reversal of adjoint over a composition: `(AB)* = B*A*`.
4. Prove commutator additivity in the second argument:
   `[A, B + C] = [A, B] + [A, C]`.
5. Prove involution of the adjoint: `(A*)* = A`.
6. Given the equality `A = B`, prove `A* = B*` by premise-directed
   congruence.
7. Given the equality `A = B`, prove `A⁻¹ = B⁻¹` by premise-directed
   congruence. No invertibility fact is supplied because this is a formal
   equality-rewrite test, not an inverse-existence claim.
8. Given the equality `A = B`, prove `(A⁻¹)* = (B⁻¹)*` through two nested
   term constructors.
9. Given `A = B + C`, prove `AD = BD + CD` by structural substitution and
   composition distributivity.
10. Given explicit invertibility of `A` and `B`, prove
    `(AB)⁻¹ = B⁻¹A⁻¹`.

## Semantic and side-condition reasoning

11. In a finite-dimensional endomorphism space, given `AB = I`, prove
    `BA = I`.
12. In a Hilbert space, given that `A` is normal and idempotent, prove
    `A* = A`.
13. In a Hilbert space, given normality of `A` and `B` and `AB = BA`, prove
    that `A + B` is normal.
14. Given that `A` commutes with each of `B,C,D,E,F` and that
    `B+C+D+E+F` is invertible, prove that `A` commutes with its inverse.
15. With no premise about `A`, prove `A* = A`. This is a missing-evidence
    control and must remain unresolved.
16. Given a normal nilpotent operator but an explicitly incompatible
    Hilbert regime, prove that it is zero. The incompatible regime must block
    the result.

## Exact finite-model reasoning

17. In the declared two-dimensional projection family, test the claim
    `P² = 0` and return an exact replayable counterexample if one exists.
18. In the declared three-dimensional one-entry sparse family, given
    `AB = 0`, test the claim `BA = 0` and return an exact replayable
    counterexample if one exists.

The batch deliberately mixes valid proofs, exact falsifications, and honest
unresolved/blocked states. A result is accepted only when its proof or exact
counterexample evidence replays independently.
