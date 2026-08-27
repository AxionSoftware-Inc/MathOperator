# OPFORGE V4-A post-freeze unseen blind batch 6 input specification

This input-only specification was authored after the A11.3 preserved-rerun
gate. It contains typed terms, premises, regimes, and bounded model policies;
it does not contain expected classifications, engine outputs, or solution
labels. The evaluator-only classifications are stored in a separate file and
are not read by the runner or by `v4a/src`.

## Cases

| Case | Input specification |
| --- | --- |
| PF01 | Over `H -> H` on `Q`, operators `A,B,C,D`. Premises `AB=BA`, `AC=CA`, `AD=DA`. Target: `A(B+C+D)=(B+C+D)A`. |
| PF02 | Over `H -> H` on `Q`, operators `A,B,C,D`. Premises `AB=BA`, `AC=CA`, `AD=DA`; `B+C+D` is invertible. Target: `A(B+C+D)^(-1)=(B+C+D)^(-1)A`. |
| PF03 | Over `H -> H` on `Q`, operators `A,B,C,S,R`; `S,R` are invertible. Premises `B=SAS^(-1)`, `C=RBR^(-1)`, and `A^6-2A^4+7A^2-I=0`. Target: `C^6-2C^4+7C^2-I=0`. |
| PF04 | Over `H -> H` on `Q`, operator `S`; `S` is invertible. Target: `(S^(-1))*=(S*)^(-1)`. |
| PF05 | Over `H -> H` on `Q`, operators `A,B`; `B` is invertible. Premise `AB=BA`. Target: `AB^(-1)=B^(-1)A`. |
| PF06 | Hilbert-space regime, operator `N:H->H`. Premises `N*N=NN*` and `N^2=N`. Target: `N*=N`. |
| PF07 | Hilbert-space regime, operators `A,B,C:H->H`. Each is normal, and every pair commutes. Target: `(ABC)*(ABC)=(ABC)(ABC)*`. |
| PF08 | Hilbert-space regime, operator `N:H->H`. Premises `N*N=NN*` and `N^18=0`. Target: `N^6=0`. |
| PF09 | Over `H -> H` on `Q`, dimension 3, projection family. Target: `P=0`. |
| PF10 | Over `H -> H` on `Q`, dimension 3, nilpotent family with at most 2 nonzero entries. Premise `N^3=0`. Target: `N^2=0`. |
| PF11 | Over `H -> H` on `Q`, dimension 2, dense family, global model bound 10000. Premise `AB=0`. Target: `BA=0`. |
| PF12 | Over `H -> H` on `Q`, operators `A,B`. Premise `AB=BA`, with no invertibility fact. Target: `AB^(-1)=B^(-1)A`. |

All finite searches use exact rational entries from the engine’s declared
entry domain and are interpreted only relative to the policy recorded in the
runner. No case-specific rule is added to production reasoning.
