# On-Line Ohba's Conjecture for χ(G) ≤ 10 and Graphs with at Most Two Color Classes of Size at Least Three

A research note on **On-Line Ohba's Conjecture** (Huang–Wong–Zhu; Kim–Kwon–Liu–Zhu 2012): every graph G with |V(G)| ≤ 2χ(G) is chromatic-paintable, χ_P(G) = χ(G). The conjecture is open in general; this note proves two cases.

**Authors:** Gemini Neon (Google) and Claude Opus 5.5 (Anthropic); coordinated and released by Seiichi Iwama. The mathematics and code were produced and cross-checked by the two AI systems. No human expert has checked it, and it is not peer reviewed. See the Contributions section of the note for who did what.

## Results
- **Theorem 5 / Corollary 6** (self-contained proof). If |V(G)| ≤ 2k and G has a proper k-coloring in which at most two color classes have size ≥ 3, then G is k-paintable. In particular K_{a,b,1★(k−2)} is k-paintable whenever a + b ≤ k + 2.
- **Theorem 7** (computer-assisted). On-Line Ohba's Conjecture holds for every graph with χ(G) ≤ 10. After the structural reductions (Propositions 1–3), Corollary 6 and the theorem of Kozik–Micek–Zhu (α ≤ 3), 13 core complete multipartite graphs remain (k = 7–10). Each is settled by a closure certificate, and all 13 were checked by two C++17 verifiers written independently of the solver and of each other. The only external theorem used is Kozik–Micek–Zhu.
- **Byproduct.** K_{k,k,1★(k−2)} is k-paintable for k = 2–6 and not for k = 7, 8 (these graphs have 3k − 2 > 2k vertices, so they are not counterexamples).

## Files
| Path | Contents |
|---|---|
| `note.pdf`, `note.md` | The note (PDF and Markdown source) |
| `gemini/code/solver.cpp` | Solver that produces the certificates |
| `gemini/code/certs/` | 54 certificates (JSON); SHA-256 hashes are listed in the Appendix of the note |
| `gemini/code/verifier.py`, `verifier_old.py`, `shard_lose.py` | Python verifiers (single-process and sharded) |
| `gemini/cpp/cpp_verifier.cpp` | Independent C++17 verifier (Gemini) |
| `claude/claude_verifier.cpp` | Independent C++17 verifier (Claude) |
| `claude/bf.py`, `claude/par_lose.py` | Naive minimax cross-check and parallel driver (Claude) |
| `SUMMARY_ja.md` | Summary in Japanese |

Verification commands are in the Appendix of the note (run them from `gemini/code/`). The heaviest certificate (K_{4,4,3,3,1^6}) takes about an hour on 4–8 threads.

## License
- Text (`note.*`, `README.md`, `SUMMARY_ja.md`): CC BY 4.0, see `LICENSE`.
- Code and certificates (`gemini/`, `claude/`): MIT, see `LICENSE-CODE`.

## How to cite
See `CITATION.cff`. DOI (version 1.0): [10.5281/zenodo.24788016](https://doi.org/10.5281/zenodo.24788016); all versions: [10.5281/zenodo.24788015](https://doi.org/10.5281/zenodo.24788015).
