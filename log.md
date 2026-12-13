# Search log — 2026-12-13, Asia/Shanghai

- 20:35 — Generated spin-blocked row-major JW in temporary storage. The unmodified checker confirmed 2720 and 19264, records version `649e7db404ac`.
- 20:36–20:40 — Searched individual spin trees using strip and recursive square orders, path exchanges, repeated cooling and localized reheating. Retained the 1054-weight L=8 single-spin tree checkpoint (`seed8.txt`). The first combined checker run gave 2108 and 10100, already below both built-in records.
- 20:41–20:47 — Longer independent starts reached 5048 on L=16 (seed 25). Retained this tree. Reflected its cheaper half to get 5046. Full two-spin pair/triple sweeps, with no spin restriction, reduced 10092 to 10084.
- 20:48–21:03 — Tried thermal Clifford moves with rollback, four-quadrant starts, exact four- and five-qubit neighborhood searches, nonlocal four-Majorana transvections, and 500 L=8 half recombinations. No block below 1054 at L=8. Further L=16 single-block refinement repeatedly gave 5042.
- 21:04–21:07 — Replaced library-dependent sweep shuffling in replay with explicit seeded swaps. Generated both files again and compared them byte for byte with a direct replay. Checked 1030 connected six-qubit groups of the retained L=8 tree; no strict decrease. The official checker confirmed 2108 and 10084, L3, score 35.275.

Tools: Python standard library and Apple clang++.
