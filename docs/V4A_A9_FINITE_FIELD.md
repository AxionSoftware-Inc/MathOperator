# V4-A A9.2 finite-field exact backend

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Scope

A9.2 adds a separate prime-field backend for exact finite-dimensional model
evaluation. The existing rational backend remains unchanged and continues to
serve the prior V4-A callers.

The backend includes:

- validated prime fields `F_p`;
- normalized exact field elements with modular addition, subtraction,
  multiplication, and inversion;
- field-tagged matrices with exact addition, multiplication, transpose,
  scalar multiplication, and Gaussian elimination over `F_p`;
- field-sensitive declaration/assignment validation;
- evaluation of scalar literals, rational literals whose denominator is
  invertible in the field, and the operator constructors already supported by
  the model evaluator;
- modulus- and value-bound evaluation traces with independent replay.

## Trust boundary

Every finite-field operator declaration must use the field label matching the
model modulus, for example `F5`. Assignments must be complete, contain no
undeclared symbols, use the same field, and have the shape dictated by the
typed domain/codomain. A denominator that is zero modulo `p` is invalid.

An invalid evaluation trace is diagnostic output only; replay refuses it as
exact evidence. Changing the modulus, assignment, term, or result changes a
replay digest or exact result and is rejected.

## Tests and gate

`v4a/tests/a9_finite_field_tests.cpp` covers prime validation, modular scalar
arithmetic, matrix inverse, cross-field rejection, field-sensitive operator
evaluation, rational literal conversion, zero denominators, and evaluation
trace tamper controls.

- A9.2 isolated target: 1/1;
- complete V4-A Release CTest after registration: 27/27;
- sanitizer target: 1/1.

The next step is A9.3: algebraic-complex scalar support where transpose-only
evaluation is insufficient for adjoint and spectral reasoning.

