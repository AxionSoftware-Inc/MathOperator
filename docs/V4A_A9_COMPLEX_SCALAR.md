# V4-A A9.3 exact complex scalar backend

**Status:** complete

**Branch:** `development/math-core-v4-remediation`

## Scope

A9.3 adds an exact Gaussian-rational complex backend for `C`-typed model
evaluation. A complex scalar is stored as a pair of exact `Rational` values
`(a,b)` representing `a + bi`; no floating-point or `std::complex<double>`
promotion is used.

The backend supports exact scalar arithmetic, conjugation, inversion,
complex matrix addition/multiplication, scalar multiplication, inverse, and
conjugate-transpose. It evaluates the existing operator term constructors
through a separate `ComplexModel` and `ComplexEvaluationTrace` path.

## Field and evidence boundary

Complex declarations accept only operator types tagged `C`. Assignments must
be complete and must match every declared domain/codomain dimension. A
matrix’s conjugate entry is part of its exact canonical representation, so
changing an imaginary component, model, term, or result invalidates trace
replay. Singular matrices and invalid evaluation results are not replayable
evidence.

The rational `Q` backend remains unchanged. This backend is intentionally
limited to rational real and imaginary components; broader algebraic-number
extensions remain outside A9.3.

## Tests and gate

`v4a/tests/a9_complex_scalar_tests.cpp` covers exact `i^2`, conjugation,
complex inverse, conjugate-transpose, complex matrix inverse, typed operator
evaluation, scalar multiplication, rational scalar literals, wrong-field
rejection, and trace tamper controls.

- A9.3 isolated target: 1/1;
- complete V4-A Release CTest after registration: 28/28;
- sanitizer target: 1/1.

The next step is A9.4: sparse finite matrix model families and bounded,
auditable search growth.

