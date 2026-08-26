# OPFORGE V4-A external hard challenge batch

This file contains fresh exploratory mathematical inputs only. It contains no
expected classifications, proof routes, target answers, or model assignments.
The production proof/model/verifier code must not read this file.

Unless stated otherwise, expressions are exact, composition is noncommutative,
and no unstated commutation or finite-dimensional assumption is allowed.

## H01 — general one-sided inverse replay

Objects `A,B` are general linear endomorphisms. Premise: `AB=I`. Target:
`BA=I`. No finite-dimensional assumption.

## H02 — three-factor inverse

Objects `A,B,C` are endomorphisms and all three are invertible. Target:
`(ABC)^{-1}=C^{-1}B^{-1}A^{-1}`.

## H03 — sixth-degree similarity transport

`S` is invertible, `B=SAS^{-1}`, and
`A^6-3A^4+2A^2-I=0`. Target:
`B^6-3B^4+2B^2-I=0`.

## H04 — inverse commutation

`AB=BA` and `A` is invertible. Target: `A^{-1}B=BA^{-1}`.

## H05 — three-way commuting normal sum

Over complex Hilbert-space operators, `A,B,C` are normal and commute pairwise.
Target: `A+B+C` is normal.

## H06 — normal square-zero collapse

Over complex Hilbert-space operators, `N` is normal and `N^2=0`. Target:
`N=0`.

## H07 — formal scalar distribution

Over a complex scalar field, `lambda,mu` are scalar symbols and `A` is an
operator. Target: `(lambda+mu)A=lambda A+mu A`.

## H08 — finite nilpotent-product stress

In an exact finite-dimensional context, `A^2=0` and `B^2=0`. Target:
`(AB)^3=0`.

## H09 — finite sum-power stress

In an exact finite-dimensional context, `A^2=0` and `B^2=0`. Target:
`(A+B)^4=0`.

## H10 — finite one-sided inverse power

In an exact finite-dimensional context, `AB=I`. Target: `(BA)^3=I`.

## H11 — finite inverse-of-sum stress

In an exact finite-dimensional context, `A`, `B`, and `A+B` are invertible and
`AB=BA`. Target: `(A+B)^{-1}=A^{-1}+B^{-1}`.

## H12 — three-resolvent identity

Over a complex scalar field, `A-lambda I`, `A-mu I`, and `A-nu I` are all
invertible. Target:
`(A-lambda I)^{-1}-(A-nu I)^{-1}
= (lambda-nu)(A-lambda I)^{-1}(A-nu I)^{-1}`.

## H13 — higher normal nilpotent consequence

Over complex Hilbert-space operators, `N` is normal and `N^4=0`. Target:
`N^2=0`.

## H14 — three-factor normal product

Over complex Hilbert-space operators, `A,B,C` are normal and commute pairwise.
Target: `ABC` is normal.

## H15 — Banach contradiction with reversed target

In a unital complex Banach-algebra context, `AB-BA=I`. Target: `I=0`.
