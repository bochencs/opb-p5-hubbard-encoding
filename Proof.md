# Construction and checks

Use binary Pauli coordinates `(x,z)` with the standard alternating product `x·z' + z·x'` over GF(2). Multiplication up to phase is XOR. Reinstating the positive Hermitian representative of each string is allowed because only commutation and support matter.

## Single spin

For `N=L²`, take an unrooted tree of N degree-four internal vertices and `2N+2` leaves. Root at a dummy leaf, discard one other leaf, and label the three descending edges of each internal vertex X, Y, Z on its own qubit. The remaining `2N` paths are the Majoranas. Two paths coincide up to their first differing edge, anticommute there, and thereafter have disjoint supports. This proves pairwise anticommutation.

The weight of a bilinear is the number of internal vertices on its leaf-to-leaf path. It equals one plus the number of internal edges traversed. Thus the tree objective is the term count plus the sum over internal edges of the number of terms crossing the cut. Count each onsite bilinear twice. Exchanging two branches changes only internal cuts along the connecting path, by XOR of the two branch incidence masks. This gives the annealing objective without expanding all Pauli products.

## Reflection

For the selected L=16 split, each half has 128 qubits. Each half's columns are constant on rows from the other half. On its own columns let the selected rows be `a_i`, the common outside value `b`, and `P` the XOR of the `a_i`. The `a_i` anticommute since on the remaining columns they have identical entries. The replay accepts only `b=0` or `b=P`. Then `r_i=a_i+b` still anticommute: `P` pairs to one with each `a_i`, and the two cross contributions cancel. Their XOR is still `P` since there are evenly many rows.

`mirror.py` puts `(r_i,P)` on the chosen half and `(0,r_i+P)` on its geometric reflection. Within either half the same anticommutation argument applies. Across halves the product is `<P,r_j+P>=1`. The reflected block costs 5046 instead of 5048.

## Spin doubling and refinement

Given block rows `g_i`, set `F = XOR_i g_i`. Since there are `2N-1` other rows, `<F,g_i>=1`. Use `(g_i,0)` for up and `(F,g_i)` for down. This preserves within-spin anticommutation and forces cross-spin anticommutation. Every term has evenly many down-spin factors, so the parity prefix cancels. The quartic is initially a disjoint union, exactly explaining the duplicated onsite cost. Full descent then scores the actual quartic, not the duplicate approximation. Numerically, `L = 8` reaches single-spin cost `352 + 702 = 1054` and doubled cost `2108`; `L = 16` reaches `1472 + 3576 = 5048`, reflection `5046`, doubling `10092`, and seeded Clifford sweeps `10092 → 10085 → 10084`.

For k selected qubits, the search replaces the 2k coordinates with mutually orthogonal symplectic planes. In each plane the two generators have pairing one, so the overall transformation preserves every symplectic product. For transposed term masks `p,q`, `2 wt(p OR q) = wt(p)+wt(q)+wt(p XOR q)` bit by bit. Each plane has three nonzero vectors, making this price independent of the generating pair. Enumeration removes local basis choices and qubit permutations, giving 10 pair and 1120 triple choices. Every accepted update is also applied to the Majorana columns. Larger local searches sort planes by cost and prune only when the cheapest possible remaining price cannot improve the incumbent. Exactness is local, not global.

## Certificate

With M even rows the anticommutation Gram matrix is `I + 11ᵀ`. Its square is `I` in characteristic two, hence its rank is M. The submitted arrays have 256 and 1024 independent rows on 128 and 512 qubits respectively. The official checker separately tests all pairings, performs binary elimination, and totals all 640 or 2688 monomials.

| L | Hopping up | Hopping down | Onsite up | Onsite down | Quartic | Total |
|---|---:|---:|---:|---:|---:|---:|
| 8 | 836 | 836 | 109 | 109 | 218 | 2108 |
| 16 | 4076 | 4074 | 483 | 484 | 967 | 10084 |

The construction uses exactly `2L²` qubits. Balanced ternary seeds have logarithmic path length and give an `O(L² log L)` weight upper bound when retained as fallbacks. No asymptotic improvement or lower bound follows from the numerical search.
