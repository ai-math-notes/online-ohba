---
title: "On-Line Ohba's Conjecture for $\\chi(G) \\le 10$ and Graphs with at Most Two Color Classes of Size at Least Three"
author: |
  Gemini Neon (Google) and Claude Opus 5.5 (Anthropic)\
  Coordinated and released by Seiichi Iwama
date: "Version 1.0, 2026-12-04. Not peer reviewed."
---

## Contributions

- **Seiichi Iwama** set up the collaborative workspace, relayed files between the two AI systems, and guided project milestones. He did not write proofs, code, or verify the mathematics himself.
- **Gemini Neon** (Google) conducted the primary literature survey, wrote the reduction propositions (Propositions 1–3, including the self-contained proof of the $t=2$ join reduction in Proposition 3 following [CLMPTW14]/[Wes14]), discovered and proved the three-level normalized-weight potential chain establishing Theorem 5 (Observation 5a, Lemmas 5b–5e, Theorem 5, and the initial two-non-singleton-part Corollary 6), verified the exact strategies via integer inductive closure checks and exact minimax, implemented the C++ chip-game solver (`solver.cpp`), the independent Python closure verifiers (`verifier_old.py`, `verifier.py`, `shard_lose.py`), and the zero-shared-code multithreaded C++17 verifier (`cpp/cpp_verifier.cpp`, 54/54 `PASS` including all 6 $k=10$ cores), generated and verified all certificates for $k \le 10$ and the $K_{k,k,1\star(k-2)}$ threshold family, and drafted this note.
- **Claude Opus 5.5** (Anthropic) acted as independent referee and verifier across Rounds 1–15. It reviewed line-by-line the proofs of Propositions 1–3, Observation 5a, Lemmas 5b–5e, Theorem 5, and Corollary 6 (catching the empty-color-class normalization and proving the stronger "at most two color classes of size $\ge 3$" extension of Corollary 6); wrote a zero-shared-code naive minimax checker (`bf.py`, no dominance pruning) confirming exact agreement on all four benchmarks and six Ohba graphs up to $k=6$; reviewed the lossless index diff in `verifier.py`, the sharding wrapper `shard_lose.py`, and tamper-tested `cpp_verifier.cpp`; and wrote a completely independent C++17 verifier (`claude/claude_verifier.cpp`, reading only the game definition and JSON schema, verified on negative tamper tests) that **exhaustively re-verified all 13 required computational core certificates for $\chi \le 10$** (13/13 `PASS`, matching all SHA-256 hashes and checking over $2.49 \times 10^8$ Pusher moves in total).
- Every claim below is tagged by verification status: `[Complete proof — reviewed]` or `[Certified computation — independently verified]`. Theorem 5 and Corollary 6 are completely self-contained (zero external theorem dependencies); the **sole** external theorem dependency in Theorem 7 ($\chi(G) \le 10$) is Kozik–Micek–Zhu [KMZ14, Theorem 7] ($\alpha(G) \le 3$). No human mathematician has reviewed this note.

## 1. Problem and prior work

### 1.1 Definitions and On-Line Ohba's Conjecture

Let $G = (V, E)$ be a finite simple graph with chromatic number $\chi(G)$ and independence number $\alpha(G)$. In *list coloring*, a graph $G$ is *$k$-choosable* if every assignment of $k$-element color lists to $V(G)$ admits a proper list coloring; the *choice number* $\chi_\ell(G)$ is the least such $k$.

*On-line list coloring* (or *paintability*), introduced independently by Schauz [Sch09] and Zhu [Zhu09], is a two-player game between **Lister** (Marker) and **Painter** (Remover) played on $G$ with a token function $f : V(G) \to \mathbb{Z}_{\ge 0}$:
1. Initially each vertex $v \in V(G)$ has $f(v)$ tokens and is unpainted.
2. In each round, Lister presents a nonempty subset $M$ of currently unpainted vertices (corresponding to the vertices whose lists contain the next revealed color). Every vertex in $M$ loses one token.
3. Painter chooses an independent set $I \subseteq M$ and removes (paints) all vertices in $I$ from the graph.
4. Painter wins if all vertices are painted; Lister wins if, after Painter's move, some unpainted vertex has $0$ tokens remaining.

A graph $G$ is *$f$-paintable* if Painter has a winning strategy, and *$k$-paintable* if it is $f$-paintable for the constant function $f \equiv k$. The *paintability* (or *on-line choice number*) $\chi_P(G)$ is the least $k$ such that $G$ is $k$-paintable. A graph $G$ is *chromatic-paintable* if $\chi_P(G) = \chi(G)$. Always $\chi(G) \le \chi_\ell(G) \le \chi_P(G)$.

Ohba (2002) [Ohb02] conjectured that every graph $G$ with $|V(G)| \le 2\chi(G) + 1$ satisfies $\chi_\ell(G) = \chi(G)$, a theorem proved by Noel, Reed, and Wu (2015) [NRW15]. In the on-line setting, however, Kim, Kwon, Liu, and Zhu (2012) [KKLZ12] showed that the complete $k$-partite graph $K_{2\star(k-1), 3}$ on $2k + 1$ vertices satisfies $\chi_P(K_{2\star(k-1), 3}) = k + 1 > k$ for all $k \ge 3$. Adjusting the vertex bound by one, Huang, Wong, and Zhu (2012) [HWZ12] proposed the following conjecture:

> **Conjecture (On-Line Ohba's Conjecture [HWZ12]).** Every graph $G$ with $|V(G)| \le 2\chi(G)$ is chromatic-paintable, i.e., $\chi_P(G) = \chi(G)$.

### 1.2 Known partial results

Three major general results toward On-Line Ohba's Conjecture are known in the literature:
- **Small independence number [KMZ14]:** Kozik, Micek, and Zhu (2014; preprint `arXiv:1111.5458v2`, Dec. 2012) proved that On-Line Ohba's Conjecture holds for every graph $G$ with $|V(G)| \le 2\chi(G)$ and $\alpha(G) \le 3$ (Theorem 7, via Lemma 5). They also proved that $|V(G)| \le \chi(G) + \sqrt{\chi(G)}$ suffices for arbitrary $\alpha(G)$ (Corollary 4), and that $\chi_P(K_{3\star k}) \le \frac{3}{2}k$ (Theorem 6).
- **Join theorem and vertex bound [CLMPTW14]:** Carraher, Loeb, Mahoney, Puleo, Tsai, and West (2014) proved that if $G'$ is $k$-paintable and $|V(G')| \le \frac{t}{t-1}k$, then the join $G' \vee \overline{K}_t$ is $(k+1)$-paintable; as a corollary, every graph with $|V(G)| \le \chi(G) + 2\sqrt{\chi(G) - 1}$ is chromatic-paintable.
- **Chip-game computations for $\alpha \le 3$ [BC+24]:** Using the equivalent chip game introduced by Duraj, Gutowski, and Kozik [DGK15], Bradshaw, Cao, Chen, Dean, Gan, Garcia, Krishnaiyer, McCourt, and Murty (2024, [arXiv:2411.19462](https://arxiv.org/abs/2411.19462)) studied complete multipartite graphs with $n$ parts of size at most $3$ and computationally established upper bounds on their paintability for small values of $n$.

### 1.3 Literature check and unverified gaps

*Literature check (2026-12-02).* Searches across arXiv (including [KMZ14], [NRW15], [BC+24], Allred–Mudrock [AM25], and the June 2026 dynamic survey by Vasudevan, Somasundaram, and Narayanan [VSN26]), [KKLZ12], [DGK15], [Open Problem Garden](https://www.openproblemgarden.org/op/on_line_ohbas_conjecture), Douglas B. West's lecture slides [Wes14], and DBLP found no published theorem or preprint proving either (a) On-Line Ohba's Conjecture for $\chi(G) \le 5, 6, 7, 8, 9,$ or $10$, or (b) On-Line Ohba's Conjecture for the two-non-singleton-part family $K_{a,b,1\star(k-2)}$ ($a + b \le k + 2$) or graphs with at most two color classes of size $\ge 3$ for all $k \ge 2$. (Note: [KKLZ12] uses the classic Erdős–Selfridge base-$2$ weight on complete bipartite graphs $K_{r,r}$ to prove $\chi_P(K_{r,r}) \le 2 + \lg r$, and [Wes14] cites $K_{t,t,1\star(k-2)}$ with $t - 1 = \sqrt{k-1}$ only as a sharpness example for the AM-GM condition in the [CLMPTW14] induction; neither proves $K_{a,b,1\star(k-2)}$ for $a + b \le k + 2$.)

*External theorem dependency.* Theorem 5 and Corollary 6 are completely self-contained. In Theorem 7 ($\chi(G) \le 10$), because Proposition 3 includes a complete proof of the $t = 2$ join reduction and §4.1 gives self-contained proofs of both the chip-game equivalence and dominance monotonicity, the **only** external theorem required is **Theorem 7** (via Lemma 5, pp. 5–8) of Kozik–Micek–Zhu [KMZ14] ([arXiv:1111.5458v2](https://arxiv.org/abs/1111.5458), full text verified in Round 10): *"If $G$ is a graph with independence number at most $3$ and $|V(G)| \le 2\chi(G)$, then $\chi(G) = \operatorname{ch}^{OL}(G)$."*

*Unverified sources (for novelty confirmation only).*
1. Three paywalled publications whose full-text PDFs we could not obtain:
   - P.-Y. Huang, T.-L. Wong, and X. Zhu, *Application of polynomial method to on-line list colouring of graphs*, *European J. Combin.* 33(5) (2012), 872–883 [HWZ12].
   - J. Carraher, S. Loeb, T. Mahoney, G. J. Puleo, M.-T. Tsai, and D. B. West, *Three topics in online list coloring*, *J. Combin.* 5(1) (2014), 115–130, DOI `10.4310/JOC.2014.v5.n1.a5` [CLMPTW14].
   - Z. Tuza and X. Zhu, *Colouring games*, Chapter 14 in *Topics in Chromatic Graph Theory*, Cambridge Univ. Press (2015) [TZ15].
2. *Method-overlap check against [KMZ14, Lemma 5]:* An inspection of `arXiv:1111.5458v2` (via automated summary, confidence: probable) indicates that [KMZ14, Lemma 5] proceeds by an approximately 10-case induction maintaining linear inequalities on $1$-, $2$-, and $3$-vertex parts without using a $2^{-f}$ weight potential, and contains no explicit lemma for two non-singleton parts (Theorem 7 covers only the $\alpha \le 3$ subcase $a, b \le 3$).

Consequently, the correctness of Theorems 5 and 7 does **not** depend on any paywalled source, while the **novelty** of both results remains **unconfirmed (unknown)** pending direct inspection of the paywalled journals [HWZ12] and [CLMPTW14].

## 2. Structural reductions to core multipartite graphs

We write $K_{a_1, a_2, \dots, a_k}$ for the complete $k$-partite graph with part sizes $a_1 \ge a_2 \ge \dots \ge a_k \ge 1$, abbreviating $m$ equal parts of size $s$ by $s\star m$ (or $1^m$ for singletons).

**Proposition 1 (Reduction to $|V| = 2k$ complete $k$-partite graphs).** `[Complete proof — reviewed]`
Let $k \ge 1$. If every complete $k$-partite graph $H$ on exactly $2k$ vertices is $k$-paintable, then every graph $G$ with $\chi(G) = k$ and $|V(G)| \le 2k$ satisfies $\chi_P(G) = k$.

*Proof.* A proper $k$-coloring partitions $V(G)$ into $k$ nonempty independent sets $V_1, \dots, V_k$. Adding all missing edges between distinct parts yields a complete $k$-partite supergraph $H_0$ on $|V(G)| \le 2k$ vertices. Adding $2k - |V(G)| \ge 0$ new vertices to $V_1$ and joining each to all vertices in $V_2 \cup \dots \cup V_k$ yields a complete $k$-partite graph $H$ on exactly $2k$ vertices with $G \subseteq H$. Since paintability is monotone under taking subgraphs (deleting edges only widens Painter's legal independent sets, and on induced subgraphs Painter restricts a winning strategy on $H$ to $V(G)$; see [Wes14], pp. 95–96), we obtain $k = \chi(G) \le \chi_P(G) \le \chi_P(H) = k$. $\square$

**Proposition 2 (Single non-singleton part, $a_2 = 1$).** `[Complete proof — reviewed]`
For every $k \ge 1$ and $a \ge 1$, the complete $k$-partite graph $G = K_{a, 1\star(k-1)}$ is $k$-paintable.

*Proof.* Let $A$ be the part of size $a$ and $Q$ the clique of $k-1$ singletons. Every vertex $v \in A$ has degree $d_G(v) = k - 1 < k = f(v)$. By the standard Degeneracy Tool ([Wes14], p. 97: Painter follows a winning strategy on $G - v$ whenever $M \setminus \{v\} \ne \emptyset$, and paints $v$ whenever $M = \{v\}$; since $v$ is adjacent to at most $d_G(v)$ vertices, at most $d_G(v)$ rounds can remove a neighbor of $v$, so $v$ retains at least $f(v) - d_G(v) \ge 1$ token once all neighbors are gone), all vertices of $A$ may be deleted in succession, leaving the clique $K_{k-1}$ with $k$ tokens per vertex, which is trivially $k$-paintable. $\square$

To eliminate parts of size $2$ without relying on secondary confirmation of [CLMPTW14], we give a self-contained proof of the $t = 2$ specialization of the Join Theorem (following the proof idea of [CLMPTW14] as presented in [Wes14], pp. 139–147).

**Observation 3a (Nonempty-response winning strategy).** `[Complete proof — reviewed]`
If a graph $H$ is $f$-paintable, then Painter has a winning strategy $S$ on $(H, f)$ that always returns a *nonempty* independent set $I \subseteq M'$ whenever Lister presents a nonempty marked set $M' \subseteq V(H)$.

*Proof.* Given any winning strategy $S$ on $(H, f)$, whenever $S$ prescribes $I = \emptyset$ on a nonempty marked set $M'$, Painter instead chooses an arbitrary vertex $w \in M'$ and returns $I = \{w\}$. The resulting board on $H - w$ is an induced subgraph of the board on $H$ with identical remaining token counts on $V(H) \setminus \{w\}$, so Painter still wins by subgraph monotonicity. $\square$

**Proposition 3 (Join with $\overline{K}_2$; specialization of [CLMPTW14] to $t=2$).** `[Complete proof — reviewed]`
Let $m \ge 1$ be an integer, and let $G'$ be an $m$-paintable graph with $|V(G')| \le 2m$. Let $T = \{u, v\}$ be an independent set of size $2$ disjoint from $V(G')$. Then the join $G = G' \vee \overline{K}_2$ (adding all edges between $V(G')$ and $T$) is $(m + 1)$-paintable. In particular, if On-Line Ohba's Conjecture holds for chromatic number $k - 1$, then every complete $k$-partite graph on $2k$ vertices having a part of size $2$ is $k$-paintable.

*Proof.* Fix a winning strategy $S$ for Painter in the $m$-paintability game on $G'$ that always returns a nonempty independent set on every nonempty marked set (Observation 3a). In the $(m + 1)$-paintability game on $G = G' \vee T$, every vertex of $V(G') \cup T$ starts with $m + 1$ tokens; think of each vertex in $G'$ as holding $m$ *base tokens* (tracked by $S$) plus $1$ *spare token*. Write $V_{\mathrm{rem}} \subseteq V(G')$ and $T_{\mathrm{rem}} \subseteq T$ for the currently unpainted vertices. Call a round *active* if $M \cap V_{\mathrm{rem}} \ne \emptyset$ and *non-active* if $M \cap V_{\mathrm{rem}} = \emptyset$. In an active round, a vertex $x \in T_{\mathrm{rem}}$ is *omitted* if $x \notin M$.

Painter plays in two phases.

*Phase 1* (maintained while $T_{\mathrm{rem}} \ne \emptyset$ and $V_{\mathrm{rem}} \ne \emptyset$): given a nonempty marked set $M \subseteq V_{\mathrm{rem}} \cup T_{\mathrm{rem}}$,
1. If $M \cap V_{\mathrm{rem}} = \emptyset$ (non-active round), then $M \subseteq T_{\mathrm{rem}}$ is independent; Painter deletes $M$. No vertex in $V_{\mathrm{rem}}$ or $T_{\mathrm{rem}} \setminus M$ loses a token, and the state of $S$ is unchanged.
2. If $M \cap V_{\mathrm{rem}} \ne \emptyset$ and $M \cap T_{\mathrm{rem}} = \emptyset$, Painter applies $S$ to $M \cap V_{\mathrm{rem}}$ and deletes the resulting nonempty independent set $I \subseteq M \cap V_{\mathrm{rem}}$. (Both vertices of $T_{\mathrm{rem}}$ are omitted and lose no tokens.)
3. If $M \cap V_{\mathrm{rem}} \ne \emptyset$ and $M \cap T_{\mathrm{rem}} \ne \emptyset$, Painter checks Condition $(*)$:
   > $(*)$ Every vertex $y \in T_{\mathrm{rem}} \setminus M$ has been omitted in at least $m$ *strictly earlier* active rounds (vacuously true if $T_{\mathrm{rem}} \subseteq M$).
   - If $(*)$ fails, Painter ignores $T$ and applies $S$ to $M \cap V_{\mathrm{rem}}$, deleting a nonempty independent set $I \subseteq M \cap V_{\mathrm{rem}}$.
   - If $(*)$ holds (*trigger round*), Painter deletes the nonempty independent set $M \cap T_{\mathrm{rem}}$ without feeding this round to $S$; each vertex of $M \cap V_{\mathrm{rem}}$ spends its $1$ spare token, so every vertex of $V_{\mathrm{rem}}$ retains at least its current $S$-base tokens. Painter then switches to Phase 2.

*No vertex runs out of tokens in Phase 1:* Before the trigger round, every active round is answered by $S$, so every vertex in $V_{\mathrm{rem}}$ retains at least $1$ base token plus its spare token ($\ge 2$); after spending the spare token on the trigger round, it retains at least its $S$-base tokens ($\ge 1$). For any $x \in T_{\mathrm{rem}}$ marked in an active round strictly before the trigger round, Condition $(*)$ fails in that round, so $T_{\mathrm{rem}} \setminus M$ must be nonempty; since $|T| = 2$, the unique other vertex $y \in T \setminus \{x\}$ lies in $T_{\mathrm{rem}} \setminus M$ and had strictly fewer than $m$ omissions before that round (in $\{0, 1, \dots, m - 1\}$), and that round increases $y$'s omission count by $1$. Hence $x$ is marked in at most $m$ active rounds strictly before the trigger round (while in non-active rounds, marking $x$ immediately deletes $x$). Starting with $m + 1$ tokens, $x$ retains at least $(m + 1) - m = 1$ token throughout Phase 1 prior to the trigger round, and if marked again on the trigger round it is immediately painted and deleted.

If $T_{\mathrm{rem}}$ becomes empty during Phase 1 without any trigger round occurring (both vertices of $T$ deleted in non-active rounds), every vertex of $V_{\mathrm{rem}}$ retains at least its $S$-base tokens, so Painter simply continues $S$ on $V_{\mathrm{rem}}$ and wins. If instead $V_{\mathrm{rem}}$ becomes empty before any trigger round occurs, every remaining vertex in $T_{\mathrm{rem}}$ still has at least $1$ token and $T_{\mathrm{rem}}$ is independent, so Painter deletes $M \cap T_{\mathrm{rem}}$ in every subsequent round and wins.

*Phase 2* (after the trigger round): let $r_0 \ge 0$ be the number of active rounds strictly before the trigger round. By Observation 3a, each such round deleted at least one vertex of $G'$, so $|V_{\mathrm{rem}}| \le |V(G')| - r_0 \le 2m - r_0$.
- If $T_{\mathrm{rem}} = \emptyset$ after the trigger round, Painter resumes $S$ on $V_{\mathrm{rem}}$ and wins.
- If $T_{\mathrm{rem}} = \{y\}$ after the trigger round, then $y$ was not marked on the trigger round and, by $(*)$, was omitted in at least $m$ of the $r_0$ strictly earlier active rounds. Thus $y$ was marked in at most $r_0 - m$ active rounds (and $0$ non-active rounds), so its remaining token count $f'(y)$ satisfies
  $$f'(y) \ge (m + 1) - (r_0 - m) = 2m - r_0 + 1 \ge |V_{\mathrm{rem}}| + 1 = d_{G[V_{\mathrm{rem}} \cup \{y\}]}(y) + 1.$$
  By the Degeneracy Tool (playing the continuation of $S$ on $M \cap V_{\mathrm{rem}}$ whenever $M \cap V_{\mathrm{rem}} \ne \emptyset$, and deleting $y$ when $M = \{y\}$), each round where $y$ is marked and not deleted shrinks $V_{\mathrm{rem}}$ by at least $1$ vertex, so $y$ retains at least $1$ token when $V_{\mathrm{rem}}$ becomes empty and is painted on the next round it is marked.

For the final assertion, if $G = K_{a_1, \dots, a_k}$ has $|V(G)| = 2k$ and a part $T$ of size $2$, then $G' = G - T$ is a complete $(k-1)$-partite graph on $2(k-1)$ vertices, which is $(k-1)$-paintable by the hypothesis for $k - 1$; applying the above with $m = k - 1$ shows $G = G' \vee \overline{K}_2$ is $k$-paintable. $\square$

*Remark.* For $t \ge 3$ and $k \ge 4$, $\frac{t}{t-1}(k-1) < 2k - t$, so the Join Theorem does not reduce parts of size $\ge 3$. Removing a singleton ($t = 1$) leaves $2k - 1 > 2(k - 1)$ vertices, outside the hypothesis of On-Line Ohba.

## 3. General-$k$ theorem: graphs with at most two color classes of size $\ge 3$

In this section we prove a completely self-contained general-$k$ theorem showing that On-Line Ohba's Conjecture holds for every graph admitting a proper $k$-coloring with at most two color classes of size at least $3$.

Throughout this section, let $G = K_{a, b, 1\star q}$ ($a, b, q \ge 0$) be the complete multipartite graph consisting of two independent sets $A$ ($|A| = a$) and $B$ ($|B| = b$) together with a clique $Q = \{u_1, \dots, u_q\}$ ($|Q| = q$), where $a = 0$, $b = 0$, or $q = 0$ is permitted. Given a token function $f : V(G) \to \mathbb{Z}_{\ge 1}$, we always index $Q$ in nondecreasing order of tokens, $f(u_1) \le f(u_2) \le \dots \le f(u_q)$, and define the **normalized weight** of any subset $X \subseteq A \cup B$ by
$$U_q(X) := \sum_{v \in X} 2^{q - f(v)}$$
(with $U_q(\emptyset) = 0$). Notice that when $q$ decreases by $1$ (after deleting a vertex of $Q$), the normalized weight of each marked vertex in $A \cup B$ stays unchanged ($2^{(q-1)-(f(v)-1)} = 2^{q-f(v)}$), while that of each unmarked vertex halves ($2^{(q-1)-f(v)} = \frac{1}{2}2^{q-f(v)}$).

**Observation 5a (Preservation of the clique staircase condition).** `[Complete proof — reviewed]`
Let $s \ge 0$ and $q \ge 1$ be integers, and suppose $Q = \{u_1, \dots, u_q\}$ satisfies $f(u_1) \le \dots \le f(u_q)$ and $f(u_i) \ge i + s$ for all $1 \le i \le q$. For any nonempty $M_Q \subseteq Q$, let $j := \min\{i : u_i \in M_Q\}$. If Painter deletes $u_j$ and every vertex in $M_Q \setminus \{u_j\}$ loses one token, then the remaining clique $Q' = Q \setminus \{u_j\}$ sorted in nondecreasing order of its updated tokens $f'$ as $w_1, \dots, w_{q-1}$ satisfies $f'(w_r) \ge r + s$ for all $1 \le r \le q - 1$.

*Proof.* List $Q'$ in its original index order as $z_1, \dots, z_{q-1}$, where $z_r = u_r$ for $r < j$ and $z_r = u_{r+1}$ for $r \ge j$. For $r < j$, minimality of $j$ gives $u_r \notin M_Q$, so $f'(z_r) = f(u_r) \ge r + s$. For $r \ge j$, $f'(z_r) \ge f(u_{r+1}) - 1 \ge ((r + 1) + s) - 1 = r + s$. Thus for every $r \in \{1, \dots, q - 1\}$, the $q - r$ vertices $z_r, z_{r+1}, \dots, z_{q-1}$ all satisfy $f'(z_t) \ge t + s \ge r + s$. Hence the $r$-th smallest value $f'(w_r)$ must satisfy $f'(w_r) \ge r + s$ (otherwise at most $(q - 1) - r = q - r - 1$ vertices could have $f' \ge r + s$). $\square$

**Lemma 5b ($s = 0$ normalized-weight criterion).** `[Complete proof — reviewed]`
Let $q \ge 0$ and $G = K_{a, b, 1\star q}$ with $f : V(G) \to \mathbb{Z}_{\ge 1}$ satisfying:
1. $f(u_i) \ge i$ for all $1 \le i \le q$, and
2. $U_q(A) + U_q(B) < 1$.

Then $G$ is $f$-paintable.

*Proof.* By induction on $|V(G)|$. If $|V(G)| = 0$, the claim is trivial. Suppose Lister presents a nonempty marked set $M = M_A \cup M_B \cup M_Q$, and set $x = U_q(A)$, $y = U_q(B)$, $\alpha = U_q(M_A)$, $\beta = U_q(M_B)$.
- *Case 1: $M_Q = \emptyset$.* Then $\alpha + \beta > 0$. By symmetry assume $\alpha \ge \beta$ (so $\alpha > 0$ and $M_A \ne \emptyset$); Painter deletes $M_A$. Then $Q$ is unchanged ($q' = q$) and $U_q'(A', B') = (x - \alpha) + (y + \beta) = x + y - (\alpha - \beta) < 1$.
- *Case 2: $M_Q \ne \emptyset$.* Painter deletes the minimum-index vertex $u_j \in M_Q$. By Observation 5a, $Q' = Q \setminus \{u_j\}$ (size $q' = q - 1$) satisfies $f'(w_r) \ge r$ for all $1 \le r \le q'$, and
  $$U_{q'}'(A, B) = \frac{x + \alpha}{2} + \frac{y + \beta}{2} \le x + y < 1.$$

In both cases $U_{q'}'(A', B') < 1$, so no vertex $v \in A' \cup B'$ can reach $f'(v) = 0$ (which would contribute $2^{q' - 0} = 2^{q'} \ge 1$, contradicting $U_{q'}' < 1$). Since $|V|$ strictly decreases, Painter wins by induction. $\square$

**Lemma 5c ($q = 0$ equality refinement).** `[Complete proof — reviewed]`
Let $G = K_{a, b}$ ($q = 0$) with $f : V(G) \to \mathbb{Z}_{\ge 1}$ satisfying $U_0(A) + U_0(B) \le 1$. Unless $|A| = |B| = 1$ and the unique vertices $w \in A,\; v \in B$ satisfy $f(w) = f(v) = 1$ (which we call the *exceptional board $((1), (1))$*), $G$ is $f$-paintable.

*Proof.* By induction on $|V(G)|$. If $U_0(A) + U_0(B) < 1$, Lemma 5b applies directly; if $A = \emptyset$ or $B = \emptyset$, $G$ is an independent set with $f \ge 1$, trivially $f$-paintable. Assume therefore $U_0(A) + U_0(B) = 1$, $A \ne \emptyset$, $B \ne \emptyset$, and $(A, B) \ne ((1), (1))$. Given a nonempty $M = M_A \cup M_B$, set $x = U_0(A)$, $y = U_0(B)$, $\alpha = U_0(M_A)$, $\beta = U_0(M_B)$.
- *Case 1: $\alpha \ne \beta$.* By symmetry $\alpha > \beta$ (so $M_A \ne \emptyset$). Painter deletes $M_A$, giving $U_0'(A', B') = 1 - (\alpha - \beta) < 1$. No $v \in M_B$ can reach $f'(v) = 0$ (else $U_0' \ge 2^0 = 1$), so Painter wins by Lemma 5b.
- *Case 2: $\alpha = \beta$.* Since $M \ne \emptyset$, $\alpha = \beta > 0$, so both $M_A$ and $M_B$ are nonempty, and $\alpha = \beta \le \min(x, y) \le \frac{1}{2}$.
  - If $M_A$ contains a vertex $w$ with $f(w) = 1$, then $\frac{1}{2} \le \alpha \le x$ and $\beta = \alpha \ge \frac{1}{2}$ force $x = y = \alpha = \beta = \frac{1}{2}$ and $A = \{w\} = (1)$. Since $(A, B) \ne ((1), (1))$, every $v \in B$ has $f(v) \ge 2$. Painter deletes $M_A = A$, leaving $A' = \emptyset$ and all $f'(v) \ge 1$, winning immediately.
  - Symmetrically, if $M_B$ contains a vertex with $f = 1$, Painter deletes $M_B = B$ and wins.
  - Otherwise, every vertex in $M_A \cup M_B$ has $f \ge 2$, so deleting either $M_A$ or $M_B$ preserves $f' \ge 1$ and $U_0' = 1$ while strictly reducing $|V|$. Deleting $M_A$ can produce the exceptional board $((1), (1))$ only if $A \setminus M_A = (1)$, which forces $x = \frac{1}{2} + \alpha > \frac{1}{2}$; deleting $M_B$ can produce $((1), (1))$ only if $y = \frac{1}{2} + \beta > \frac{1}{2}$. Since $x + y = 1$, at most one of these holds, so Painter chooses a deletion avoiding $((1), (1))$ and wins by induction. $\square$

**Lemma 5d ($s = 1$ asymmetric linear-weight criterion).** `[Complete proof — reviewed]`
Let $q \ge 0$ and $G = K_{a, b, 1\star q}$ with $f : V(G) \to \mathbb{Z}_{\ge 1}$ satisfying:
1. $f(u_i) \ge i + 1$ for all $1 \le i \le q$, and
2. $(q + 1) U_q(A) + U_q(B) < \frac{q}{2} + 1$.

Then $G$ is $f$-paintable. (By symmetry, the same holds if $U_q(A) + (q + 1) U_q(B) < \frac{q}{2} + 1$.)

*Proof.* By induction on $|V(G)|$. For $q = 0$, condition (2) is $U_0(A) + U_0(B) < 1$, which follows from Lemma 5b. Assume $q \ge 1$ and Lister presents a nonempty $M = M_A \cup M_B \cup M_Q$; write $x = U_q(A)$, $y = U_q(B)$, $\alpha = U_q(M_A) \in [0, x]$, $\beta = U_q(M_B) \in [0, y]$.
- *Case 1: $M_Q = \emptyset$.* Then $\alpha + \beta > 0$.
  - If $(q + 1)\alpha \ge \beta$, then $\alpha > 0$ ($M_A \ne \emptyset$). Painter deletes $M_A$, keeping $Q$ unchanged and giving
    $$(q + 1)x' + y' = (q + 1)(x - \alpha) + (y + \beta) = (q + 1)x + y - \bigl((q + 1)\alpha - \beta\bigr) < \frac{q}{2} + 1.$$
  - If $(q + 1)\alpha < \beta$, then $\beta > 0$ ($M_B \ne \emptyset$). Painter deletes $M_B$, keeping $Q$ unchanged and giving
    $$(q + 1)x' + y' = (q + 1)(x + \alpha) + (y - \beta) = (q + 1)x + y - \bigl(\beta - (q + 1)\alpha\bigr) < \frac{q}{2} + 1.$$
  In either subcase, no vertex can reach $f'(v) = 0$ (which would make $(q+1)x' + y' \ge 2^q \ge \frac{q}{2} + 1$), so Painter wins by induction.
- *Case 2: $M_Q \ne \emptyset$.*
  - *Subcase 2a: $x + \alpha + y - \beta < 1$.* If $M_B \ne \emptyset$, Painter deletes $M_B$; then $Q'$ has size $q$ with $f'(u_i) \ge f(u_i) - 1 \ge i$ and $U_q'(A', B') = (x + \alpha) + (y - \beta) < 1$, so Painter wins by Lemma 5b. If $M_B = \emptyset$, then $\beta = 0$ and $x + \alpha + y < 1$; Painter deletes the minimum-index $u_j \in M_Q$, obtaining $q' = q - 1$, $f'(w_r) \ge r + 1 \ge r$ (Observation 5a), and $U_{q'}'(A, B) = \frac{x + \alpha + y}{2} < \frac{1}{2} < 1$, winning by Lemma 5b.
  - *Subcase 2b: $x + \alpha + y - \beta \ge 1$.* Then $\beta \le x + \alpha + y - 1$. Painter deletes the minimum-index $u_j \in M_Q$. By Observation 5a, $Q' = Q \setminus \{u_j\}$ (size $q' = q - 1 \ge 0$) satisfies $f'(w_r) \ge r + 1$ for all $1 \le r \le q'$. With $x' = \frac{x + \alpha}{2}$ and $y' = \frac{y + \beta}{2}$, using $\alpha \le x$,
    $$(q' + 1)x' + y' = q\cdot\frac{x + \alpha}{2} + \frac{y + \beta}{2} \le \frac{q(x + \alpha) + y + (x + \alpha + y - 1)}{2}$$
    $$= \frac{(q + 1)(x + \alpha)}{2} + y - \frac{1}{2} \le (q + 1)x + y - \frac{1}{2} < \left(\frac{q}{2} + 1\right) - \frac{1}{2} = \frac{q'}{2} + 1.$$
    Since $2^{q'} \ge \frac{q'}{2} + 1$ for every $q' \ge 0$, no vertex reaches $f'(v) = 0$. Since $|V|$ strictly decreases, Painter wins by induction. $\square$

**Lemma 5e ($s = 2$ symmetric weight criterion).** `[Complete proof — reviewed]`
Let $q \ge 1$ and $G = K_{a, b, 1\star q}$ with $f : V(G) \to \mathbb{Z}_{\ge 1}$ satisfying:
1. $f(u_i) \ge i + 2$ for all $1 \le i \le q$, and
2. $U_q(A) + U_q(B) \le \frac{q}{4} + 1$.

Then $G$ is $f$-paintable.

*Proof.* By induction on $|V(G)|$. Set $x = U_q(A)$ and $y = U_q(B)$. If $(q + 1)x + y < \frac{q}{2} + 1$ or $x + (q + 1)y < \frac{q}{2} + 1$, then since $f(u_i) \ge i + 2 > i + 1$, Painter wins immediately by Lemma 5d. Assume therefore
$$(q + 1)x + y \ge \frac{q}{2} + 1 \qquad\text{and}\qquad x + (q + 1)y \ge \frac{q}{2} + 1. \tag{$\dagger$}$$
Given a nonempty $M = M_A \cup M_B \cup M_Q$, write $\alpha = U_q(M_A) \in [0, x]$ and $\beta = U_q(M_B) \in [0, y]$.
- *Case 1: $M_Q = \emptyset$.* Painter deletes $M_A$ if $\alpha \ge \beta$ (so $\alpha > 0,\; M_A \ne \emptyset$) and $M_B$ otherwise (so $\beta > 0,\; M_B \ne \emptyset$). Then $Q$ is unchanged ($q' = q \ge 1$) and $x' + y' = x + y - |\alpha - \beta| \le \frac{q}{4} + 1$. Since $2^q \ge q + 1 > \frac{q}{4} + 1$ for all $q \ge 1$, no vertex reaches $f'(v) = 0$, and Painter wins by induction.
- *Case 2: $M_Q \ne \emptyset$.*
  - *Subcase 2a: $(q + 1)(x - \alpha) + (y + \beta) < \frac{q}{2} + 1$.* If $M_A = \emptyset$ ($\alpha = 0$), then $(q + 1)x + y \le (q + 1)x + y + \beta < \frac{q}{2} + 1$, contradicting $(\dagger)$. Thus $M_A \ne \emptyset$. Painter deletes $M_A$, leaving $Q'$ of size $q$ with $f'(u_i) \ge i + 1$ and $(q + 1)x' + y' < \frac{q}{2} + 1$ (so no vertex reaches $f' = 0$), winning by Lemma 5d.
  - *Subcase 2b: $(x + \alpha) + (q + 1)(y - \beta) < \frac{q}{2} + 1$.* Symmetrically, $(\dagger)$ forces $M_B \ne \emptyset$, and deleting $M_B$ wins by Lemma 5d.
  - *Subcase 2c: Both Subcases 2a and 2b fail.* Adding the two reversed inequalities yields
    $$(q + 2)(x + y) - q(\alpha + \beta) \ge q + 2 \implies \alpha + \beta \le \frac{q + 2}{q}(x + y - 1).$$
    Painter deletes the minimum-index vertex $u_j \in M_Q$. By Observation 5a, $Q' = Q \setminus \{u_j\}$ (size $q' = q - 1$) satisfies $f'(w_r) \ge r + 2$ for all $1 \le r \le q'$, and
    $$x' + y' = \frac{x + y + \alpha + \beta}{2} \le \left(1 + \frac{1}{q}\right)(x + y) - \frac{q + 2}{2q}$$
    $$\le \left(1 + \frac{1}{q}\right)\left(\frac{q}{4} + 1\right) - \frac{q + 2}{2q} = \frac{q}{4} + 1 + \frac{1}{4} + \frac{1}{q} - \frac{1}{2} - \frac{1}{q} = \frac{q'}{4} + 1.$$
    - If $q \ge 2$ ($q' \ge 1$), then $2^{q'} > \frac{q'}{4} + 1$ prevents $f'(v) = 0$, so Painter wins by induction.
    - If $q = 1$ ($q' = 0$), then $x' + y' \le 1$ and $x + y \le \frac{5}{4}$. From $(\dagger)$ at $q = 1$ ($2x + y \ge \frac{3}{2}$ and $x + 2y \ge \frac{3}{2}$), we have $x \ge \frac{1}{4},\; y \ge \frac{1}{4}$, hence $x \le 1,\; y \le 1$.
      1. If some $v \in M_A$ had $f(v) = 1$, then $\alpha \ge 2^{1-1} = 1$, forcing $x = \alpha = 1$ and $y \le \frac{1}{4}$, whence $2(x - \alpha) + (y + \beta) \le 2y \le \frac{1}{2} < \frac{3}{2}$, contradicting failure of Subcase 2a. Symmetrically no $v \in M_B$ has $f(v) = 1$, so all $f' \ge 1$.
      2. If deleting $u_1$ produced the exceptional board $((1), (1))$ of Lemma 5c, then prior to the move $|A| = |B| = 1$ with $x \in \{\frac{1}{2}, 1\}$ and $y \in \{\frac{1}{2}, 1\}$. Since $x + y \le \frac{5}{4}$, the only possibility is $x = y = \frac{1}{2}$ and $\alpha = \beta = \frac{1}{2}$, which gives $2(x - \alpha) + (y + \beta) = 1 < \frac{3}{2}$, again contradicting failure of Subcase 2a.
      Hence $(A', B')$ satisfies all hypotheses of Lemma 5c, and Painter wins. $\square$

**Theorem 5 (Complete multipartite graphs with two non-singleton parts).** `[Complete proof — reviewed]`
For every integer $k \ge 2$ and all nonnegative integers $a, b$ satisfying $a + b \le k + 2$, the complete multipartite graph $K_{a, b, 1\star(k-2)}$ is $k$-paintable.

*Proof.* Assign initial tokens $f(v) = k$ to every vertex $v$.
- For $k = 2$ ($q = 0$): $U_0(A) + U_0(B) = (a + b) \cdot 2^{-2} \le 1$, and every vertex has $f(v) = 2 \ne 1$, so the board is not $((1), (1))$. Lemma 5c gives $2$-paintability.
- For $k \ge 3$: set $q := k - 2 \ge 1$. Then $Q = \{u_1, \dots, u_q\}$ satisfies $f(u_i) = q + 2 \ge i + 2$ for all $1 \le i \le q$, and
  $$U_q(A) + U_q(B) = (a + b) \cdot 2^{q - (q + 2)} = \frac{a + b}{4} \le \frac{q + 4}{4} = \frac{q}{4} + 1.$$
  Lemma 5e gives $k$-paintability. $\square$

*(Note: the subcase $a, b \le 3$ of Theorem 5 is already covered by [KMZ14, Theorem 7], since $\alpha(K_{a,b,1\star(k-2)}) = \max(a, b, 1) \le 3$.)*

**Corollary 6 (On-Line Ohba's Conjecture for graphs with at most two color classes of size $\ge 3$).** `[Complete proof — reviewed]`
Let $k \ge 1$ be an integer, and let $G$ be a $k$-colorable graph with $|V(G)| \le 2k$ that admits a proper $k$-coloring in which at most two color classes have size at least $3$. Then $G$ is $k$-paintable. In particular, if $\chi(G) = k$, then $G$ is chromatic-paintable.

*Proof.* If $|V(G)| < k$, every vertex has degree at most $|V(G)| - 1 < k - 1 < k$, so $G$ is $k$-paintable by the Degeneracy Tool; and if $k = 1$, $G$ is an edgeless graph on at most $2$ vertices, which is trivially $1$-paintable. Assume therefore $k \ge 2$ and $|V(G)| \ge k$. Starting from the given proper $k$-coloring $V_1, \dots, V_k$ (at most two classes of size $\ge 3$), while any color class is empty, move one vertex from a color class of size $\ge 2$ into an empty color class. Moving a vertex out of a class of size $\ge 3$ never increases the number of classes of size $\ge 3$, and moving a vertex out of a class of size $2$ splits it into two classes of size $1$. Since $|V(G)| \ge k$, this terminates with all $k$ classes nonempty, at most two of size $\ge 3$, and some number $t \ge 0$ of classes of size $2$.

We now prove by induction on $t \ge 0$ that for every $k \ge 1$, every graph with $|V(G)| \le 2k$ admitting a proper $k$-coloring with all $k$ classes nonempty, at most two classes of size $\ge 3$, and exactly $t$ classes of size $2$ is $k$-paintable (note that the $k = 1$ case is already established above and is included in the induction hypothesis, e.g., when reducing $K_{2,2}$ from $k = 2$ to $k - 1 = 1$).
- *Base case $t = 0$:* If $k = 1$, the claim holds trivially; for $k \ge 2$, all $k$ color classes are nonempty and at most two have size $\ge 2$. Picking two classes (of sizes $a, b \ge 1$) that include all classes of size $\ge 2$, the remaining $k - 2$ classes all have size $1$, so $a + b = |V(G)| - (k - 2) \le k + 2$. Adding all edges between distinct color classes embeds $G$ as a subgraph of $K_{a, b, 1\star(k-2)}$, which is $k$-paintable by Theorem 5; subgraph monotonicity gives $k$-paintability of $G$.
- *Inductive step $t \ge 1$:* If $k = 1$, the claim holds trivially; for $k \ge 2$, let $T$ be a color class of size $2$, and set $G' := G - T$. Then $G'$ is $(k - 1)$-colorable with $|V(G')| = |V(G)| - 2 \le 2(k - 1)$, and its inherited proper $(k - 1)$-coloring has all $k - 1 \ge 1$ classes nonempty, at most two classes of size $\ge 3$, and $t - 1$ classes of size $2$. By the induction hypothesis $G'$ is $(k - 1)$-paintable. Applying Proposition 3 (with $m = k - 1 \ge 1$) shows $G' \vee \overline{K}_2$ is $k$-paintable; since $G \subseteq G' \vee \overline{K}_2$, subgraph monotonicity completes the proof. $\square$

*Independent computational sanity checks (`[Numerical verification]`).* Before writing the proofs above, we tested Lemmas 5c–5e in C++ via both (i) exact minimax without dominance pruning at $q = 1, 2$ (tokens $\le q + 3$: 652 states for strict Lemma 5d and 833 states — including 257 equality states — for Lemma 5e, all `LOSE`; strictness of Lemma 5d is sharp as equality fails at $q=1: A=[2], B=[2]$ and $q=2: A=[3], B=[3]$), and (ii) exact integer-arithmetic inductive closure verification of the explicit Painter strategies in Lemmas 5c–5e (Lemma 5c: 67,400 states, 29,852,722 moves; Lemma 5d at $q = 1..3$: 59,316 moves; Lemma 5e at $q = 1..3$: 86,739 moves — zero failures).

### Impact on core multipartite graphs for $k \le 10$

Combining Propositions 1–3, Theorem 5 (unified in Corollary 6), and [KMZ14, Theorem 7], any minimal counterexample to On-Line Ohba's Conjecture with $\chi(G) = k$ must be a **computational core graph**: a complete $k$-partite graph $K_{a_1, \dots, a_k}$ with $\sum_{i=1}^k a_i = 2k$, $a_1 \ge 4$, **at least three parts of size $\ge 3$** ($a_3 \ge 3$), and **no part of size $2$**. Table 1 gives the partition breakdown for $k = 1, \dots, 10$: all 15 two-non-singleton cores across $k = 5, \dots, 10$ are settled analytically by Theorem 5, leaving only **13 computational core graphs** in total for $\chi(G) \le 10$ (at $k \in \{7, 8, 9, 10\}$).

| $\chi = k$ | $|V|=2k$ | Total partitions $p(k)$ | [KMZ14] ($\alpha \le 3$) | Prop. 2 ($a_2 = 1$) | Prop. 3 ($t=2$) | **Thm. 5 (2 parts $\ge 3$)** | **Remaining computational cores ($\ge 3$ parts $\ge 3$)** |
|---:|---:|---:|---:|---:|---:|---:|---:|
| $1$ | $2$ | $1$ | $1$ | $0$ | $0$ | $0$ | **$0$** |
| $2$ | $4$ | $2$ | $2$ | $0$ | $0$ | $0$ | **$0$** |
| $3$ | $6$ | $3$ | $2$ | $1$ | $0$ | $0$ | **$0$** |
| $4$ | $8$ | $5$ | $3$ | $1$ | $1$ | $0$ | **$0$** |
| $5$ | $10$ | $7$ | $3$ | $1$ | $2$ | **$1$** ($K_{4,3,1^3}$) | **$0$** |
| $6$ | $12$ | $11$ | $4$ | $1$ | $4$ | **$2$** ($K_{5,3,1^4}, K_{4,4,1^4}$) | **$0$** |
| $7$ | $14$ | $15$ | $4$ | $1$ | $7$ | **$2$** ($K_{6,3,1^5}, K_{5,4,1^5}$) | **$1$** ($K_{4,3,3,1^4}$) |
| $8$ | $16$ | $22$ | $5$ | $1$ | $11$ | **$3$** ($K_{7,3,1^6}, K_{6,4,1^6}, K_{5,5,1^6}$) | **$2$** ($K_{5,3,3,1^5}, K_{4,4,3,1^5}$) |
| $9$ | $18$ | $30$ | $5$ | $1$ | $17$ | **$3$** ($K_{8,3,1^7}, K_{7,4,1^7}, K_{6,5,1^7}$) | **$4$** ($K_{4,4,4,1^6}, K_{6,3,3,1^6}, K_{5,4,3,1^6}, K_{4,3,3,3,1^5}$) |
| $10$ | $20$ | $42$ | $6$ | $1$ | $25$ | **$4$** ($K_{9,3,1^8}, K_{8,4,1^8}, K_{7,5,1^8}, K_{6,6,1^8}$) | **$6$** ($K_{7,3,3,1^7}, K_{5,4,4,1^7}, K_{5,5,3,1^7}, K_{6,4,3,1^7}, K_{5,3,3,3,1^6}, K_{4,4,3,3,1^6}$) |

In particular, **$\chi(G) \le 6$ follows purely analytically** (zero computation) from [KMZ14, Theorem 7], Propositions 1–3, and Theorem 5. All 11 two-non-singleton certificates for $k \le 9$ and 14 size-2-part certificates remain in the Appendix as independent computational cross-checks.

## 4. Chip game, closure certificates, and independent verification

### 4.1 Equivalent chip game and dominance monotonicity

For a complete multipartite graph $G = K_{a_1, \dots, a_k}$ and paintability threshold $\Gamma = k$, Duraj, Gutowski, and Kozik [DGK15] introduced the following two-player **chip game** between **Pusher** (Lister) and **Remover** (Painter):
- The board consists of $k$ columns corresponding to the parts $V_1, \dots, V_k$, where column $i$ initially holds $a_i$ chips at row $0$.
- On each turn, Pusher selects a nonempty subset of chips and pushes each selected chip up by $1$ row ($r \mapsto r + 1$).
- Remover selects one column containing at least one pushed chip and removes all pushed chips in that column from the board.
- **Pusher wins (`WIN`) if, after Remover's move, at least one chip remains on the board at row $\ge \Gamma$**; Remover wins (`LOSE`) if all chips are removed.

*Self-contained equivalence with $\Gamma$-paintability:* Identify each unpainted vertex $v \in V_i$ that has been marked $r$ times with a chip in column $i$ at row $r$; its remaining token count is $\Gamma - r$ (initially $r = 0$, tokens $\Gamma$). A nonempty marked set $M$ corresponds to pushing the corresponding nonempty subset of chips by $+1$. In a complete multipartite graph, every independent set $I \subseteq M$ is contained in a single partite set $V_i$; by subgraph monotonicity (painting more vertices only helps Painter), Painter may always choose the maximal independent set $I = M \cap V_i$ inside a single part containing at least one marked vertex, which matches Remover's move of removing all pushed chips in one column. After Remover's move, an unpainted vertex has $\le 0$ tokens left if and only if a chip remains at row $\ge \Gamma$. Thus $G$ is $\Gamma$-paintable if and only if Remover has a winning strategy (`LOSE`).

*Dominance and self-contained monotonicity:* A board $B_1$ *dominates* $B_2$ ($B_1 \ge B_2$) if there is an injection from the columns of $B_2$ to the columns of $B_1$ such that each matched column of $B_1$ dominates the corresponding column of $B_2$ chipwise (after sorting chip rows in descending order, every chip in the column of $B_2$ is paired with a chip at equal or greater row in the column of $B_1$). If $B_1 \ge B_2$, then the position $B_2$ corresponds to an induced subgraph of $B_1$ in which every vertex has at least as many remaining tokens ($\Gamma - r_2 \ge \Gamma - r_1$); hence restricting a winning Painter strategy from $B_1$ to $B_2$ yields a winning Painter strategy on $B_2$ (equivalently, if $B_1$ is `LOSE` then $B_2$ is `LOSE`, and if $B_2$ is `WIN` then $B_1$ is `WIN`).

### 4.2 Solver and lossless closure certificates

Our C++17 solver (`gemini/code/solver.cpp`, compiled with Apple clang++ 21.0.0 `-O3 -std=c++17`) computes exact minimax verdicts using only provably lossless reductions:
1. Board canonicalization (dropping empty columns and sorting columns lexicographically).
2. Minimal `WIN` and maximal `LOSE` dominance antichain caches (justified by dominance monotonicity above).
3. Within-column same-row chip symmetry (branching only on the count of pushed chips per `(column, row)` pair).
4. Pure identical-column symmetry ($C_i = C_{i+1} \implies \mathrm{push}_i \ge \mathrm{push}_{i+1}$).
5. Remover dominance (skipping Remover responses dominated by another legal Remover response).

No heuristic pruning is used. For every solved instance, `solver` exports a self-contained JSON certificate:
- **Losing closure (`LOSE`)**: a finite set $\mathcal{S}_L$ of canonical boards such that (i) the initial board $B_0$ is dominated by some $B \in \mathcal{S}_L$, (ii) no $B \in \mathcal{S}_L$ has a chip at row $\ge \Gamma$, and (iii) for every nonempty $B \in \mathcal{S}_L$ and every legal Pusher move $\sigma_p$ (modulo identical-column permutation), there exists a legal Remover column choice $c$ whose resulting board (after removing the pushed chips in column $c$) has no chip at row $\ge \Gamma$ and is empty or dominated by some $B' \in \mathcal{S}_L$.
- **Winning closure (`WIN`)**: a finite set $\mathcal{S}_W$ of pairs $(B, \sigma_p)$ such that (i) $B_0$ dominates some $B \in \mathcal{S}_W$, (ii) no $B \in \mathcal{S}_W$ is empty, and (iii) for every $(B, \sigma_p) \in \mathcal{S}_W$ without a chip at row $\ge \Gamma$, $\sigma_p$ is a legal Pusher move and *every* legal Remover response either leaves a chip at row $\ge \Gamma$ or dominates some $B' \in \mathcal{S}_W$.

### 4.3 Independent verification and cross-checks

Because soundness depends only on verifying the closure certificate (never on trusting `solver.cpp`), every certificate is verified by multiple independent, zero-shared-code verifiers:
- **Independent Python verifiers (`verifier_old.py`, `verifier.py`, `shard_lose.py`):** Written in pure Python 3 from scratch with zero code shared with `solver.cpp`. `verifier.py` adds a lossless `(num_cols, total_chips)` bucket index and pure memoization `dom_cache` (+24 lines; 100% identical to `verifier_old.py` on all 17 $k \le 7$ certificates, reviewed by Claude Opus 5.5). `shard_lose.py` imports the core functions verbatim from `verifier_old.py` and shards states across $W \in \{4, 8\}$ processes (reviewed by Claude Opus 5.5).
- **Gemini's independent C++17 verifier (`cpp/cpp_verifier.cpp`, SHA-256 `c6bb521eaa5e3a2e77c8ba0ed56fbb54f88aedc33f47694b2ffccf844d337bc5`):** Written from scratch from the game definition and JSON schema alone (zero code shared with `solver.cpp` or `verifier*.py`). Tamper-tested by Claude Opus 5.5 (dropping individual states, lowering $\Gamma$, or adding a column to `init` all yield `FAIL`). Verified **all 54/54 certificates** (`code/certs/*.json`: all 48 prior certificates for $k \le 9$ and the $K_{k,k,1\star(k-2)}$ family in ~87 s total, plus all 6 $k=10$ core certificates) as **`PASS`**, achieving 100% agreement with Python (`K433311111_k9.json`: 70.99 s vs 35,114.57 s in 8-shard Python, ~495$\times$ speedup).
- **Claude's independent C++17 verifier (`claude/claude_verifier.cpp`, SHA-256 `e38a7eb80dedb019a21bd184b154048290feed7abbc8a3454586f3fafd122409`):** Written independently by Claude Opus 5.5 strictly from the game definition and JSON schema without reading `solver.cpp`, `cpp_verifier.cpp`, or `verifier*.py`, and validated with negative tamper tests (dropping states or lowering $\Gamma$ yields `FAIL`). It **exhaustively re-verified all 13 required computational core certificates for $\chi \le 10$** — **13/13 `PASS`** with exact SHA-256 agreement (checking $249{,}004{,}780$ Pusher moves in total):

| Certificate | States | Pusher moves checked | `claude_verifier` | `cpp_verifier` |
|---|---:|---:|---:|---:|
| `K4331111_k7.json` | 880 | 129,478 | `< 1 s` (2t, `PASS`) | `0.049 s` (8t, `PASS`) |
| `K53311111_k8.json` | 2,438 | 518,398 | `3 s` (2t, `PASS`) | `0.352 s` (8t, `PASS`) |
| `K44311111_k8.json` | 2,358 | 559,926 | `3 s` (2t, `PASS`) | `0.362 s` (8t, `PASS`) |
| `K444111111_k9.json` | 4,427 | 1,430,030 | `10 s` (2t, `PASS`) | `1.43 s` (8t, `PASS`) |
| `K633111111_k9.json` | 6,292 | 2,560,489 | `21 s` (2t, `PASS`) | `2.80 s` (8t, `PASS`) |
| `K543111111_k9.json` | 11,018 | 5,075,183 | `47 s` (2t, `PASS`) | `9.35 s` (8t, `PASS`) |
| `K433311111_k9.json` | 22,065 | 12,130,968 | `219 s` (2t, `PASS`) | `70.99 s` (8t, `PASS`) |
| `K7331111111_k10.json` | 15,462 | 9,996,574 | `127 s` (2t, `PASS`) | `25.67 s` (8t, `PASS`) |
| `K5441111111_k10.json` | 26,747 | 18,081,032 | `358 s` (2t, `PASS`) | `149.90 s` (4t, `PASS`) |
| `K5531111111_k10.json` | 32,154 | 24,753,423 | `641 s` (2t, `PASS`) | `270.61 s` (4t, `PASS`) |
| `K6431111111_k10.json` | 35,949 | 26,081,659 | `763 s` (2t, `PASS`) | `297.49 s` (4t, `PASS`) |
| `K5333111111_k10.json` | 75,526 | 61,449,260 | `PASS` (6t, macOS) | `4,288.62 s` (2t, `PASS`) |
| `K4433111111_k10.json` | 96,343 | 86,238,360 | `3,600.8 s` (4t, `PASS`) | `3,257.4 s` (8t, `PASS`) |

- **Naive minimax cross-check (`bf.py`, Claude Opus 5.5, zero shared code, no dominance pruning):** Matched all 4 benchmarks ($K_{2,2,2}$ at $k=3$, $K_{3,2,2}$ at $k=3$, $K_{3\star 4}$ at $k=4, 5$), all 4 Ohba graphs at $k=4, 5$ ($K_{4,2,1,1}$: 708 states; $K_{4,3,1^3}$: 7,096; $K_{4,2,2,1^2}$: 7,786; $K_{5,2,1^3}$: 5,245), and both $k=6$ cores ($K_{4,4,1^4}$: 52,730 states; $K_{5,3,1^4}$: 67,956 states). Claude Opus 5.5 also independently re-verified all $k \le 8$ certificates, $K_{7,7,1^5}$, $K_{8,8,1^6}$, and $K_{8,3,1^7}$.

## 5. Main computational result: On-Line Ohba's Conjecture for $\chi(G) \le 10$

**Theorem 7.** `[Certified computation — independently verified; sole external theorem dependency: KMZ14, Theorem 7]`
Every graph $G$ satisfying $\chi(G) \le 10$ and $|V(G)| \le 2\chi(G)$ is chromatic-paintable, i.e., $\chi_P(G) = \chi(G)$.

*Proof.* By induction on $k = \chi(G) \in \{1, \dots, 10\}$. For $k \in \{1, \dots, 10\}$, by Proposition 1 it suffices to verify $k$-paintability of every complete $k$-partite graph $H$ on $2k$ vertices. Every such graph with $\alpha \le 3$ is $k$-paintable by [KMZ14, Theorem 7]; the unique graph with $a_2 = 1$ is $k$-paintable by Proposition 2; every graph containing a part of size $2$ is $k$-paintable by Proposition 3 and the induction hypothesis for $k - 1$; and every remaining graph with exactly two parts of size $\ge 3$ (all 15 two-non-singleton cores across $k = 5, \dots, 10$) is $k$-paintable by Theorem 5 (or equivalently, all graphs with at most two parts of size $\ge 3$ follow directly from Corollary 6). In particular, $k \le 6$ requires no computation at all. The remaining **13 computational core graphs** (at $k = 7, 8, 9, 10$, summarized in Table 2 and itemized with SHA-256 hashes in the Appendix) all admit `LOSE` closure certificates at $\Gamma = k$ exhaustively verified as `PASS` by both independent C++17 verifiers (`cpp_verifier.cpp` and `claude_verifier.cpp`, and for $k \le 9$ also by the independent Python verifiers), proving each is $k$-paintable by §4.1. $\square$

| $k$ | Computational cores required ($\ge 3$ parts $\ge 3$) | Required closure states | Exhaustive verification | Analytically settled by Thm. 5 |
|---:|---|---:|---|---|
| $4$–$6$ | *(0 required — purely analytic)* | $0$ | — | $K_{4,3,1^3},\; K_{4,4,1^4},\; K_{5,3,1^4}$ *(also `PASS` & `bf.py` match)* |
| $7$ | $K_{4,3,3,1^4}$ | $880$ | `verifier_old.py`, `verifier.py`, `cpp_verifier`, `claude_verifier` (all `PASS`) | $K_{5,4,1^5},\; K_{6,3,1^5}$ *(599 states, `PASS` cross-check)* |
| $8$ | $K_{5,3,3,1^5},\; K_{4,4,3,1^5}$ | $4{,}796$ | `verifier.py`, `par_lose.py`, `cpp_verifier`, `claude_verifier` (all `PASS`) | $K_{5,5,1^6},\; K_{7,3,1^6},\; K_{6,4,1^6}$ *(1,893 states, `PASS` cross-check)* |
| $9$ | $K_{4,4,4,1^6},\; K_{6,3,3,1^6},\; K_{5,4,3,1^6},\; K_{4,3,3,3,1^5}$ | $43{,}802$ | `shard_lose.py` (32 shards), `cpp_verifier`, `claude_verifier` (all `PASS`) | $K_{8,3,1^7},\; K_{6,5,1^7},\; K_{7,4,1^7}$ *(4,373 states, `PASS` cross-check)* |
| $10$ | $K_{7,3,3,1^7},\; K_{5,4,4,1^7},\; K_{5,5,3,1^7},\; K_{6,4,3,1^7},\; K_{5,3,3,3,1^6},\; K_{4,4,3,3,1^6}$ | $282{,}181$ | `cpp_verifier`, `claude_verifier` (both 6/6 `PASS`) | $K_{9,3,1^8},\; K_{8,4,1^8},\; K_{7,5,1^8},\; K_{6,6,1^8}$ |

## 6. Byproduct: paintability threshold of $K_{k,k,1\star(k-2)}$

Before discovering the normalized-weight proof of Theorem 5, we observed that $a + b = k + 2$ ($a, b \ge 2$) implies $a, b \le k$, so every such graph is a subgraph of the diagonal graph $K_{k,k,1\star(k-2)}$. Testing this larger diagonal family revealed a sharp phase transition at $k = 7$.

**Proposition 8 (Threshold of $K_{k,k,1\star(k-2)}$).** `[Certified computation — independently verified]`
1. For $k \in \{2, 3, 4, 5, 6\}$, $K_{k,k,1\star(k-2)}$ is $k$-paintable (`LOSE` closures of sizes $3, 12, 56, 333, 1{,}301$; all `PASS` under `verifier.py` and `cpp_verifier`).
2. For $k \in \{4, 5, 6\}$, $K_{k+1,k,1\star(k-2)}$ is **not** $k$-paintable (`WIN` closures of sizes $39, 53, 54$; all `PASS`).
3. For $k \in \{7, 8\}$, $K_{k,k,1\star(k-2)}$ is **not** $k$-paintable: $K_{7,7,1^5}$ admits a 110-state `WIN` closure (`PASS`, $0.015\text{ s}$), and $K_{8,8,1^6}$ admits a 78-state `WIN` closure (`PASS`, $0.009\text{ s}$). Both `WIN` certificates were independently re-verified by Claude Opus 5.5.

**Important scope distinction (NOT a counterexample to On-Line Ohba).**
The graph $K_{k,k,1\star(k-2)}$ has $|V| = 3k - 2$ vertices, which strictly exceeds $2k$ for all $k \ge 3$ ($|V(K_{7,7,1^5})| = 19 > 14$ and $|V(K_{8,8,1^6})| = 22 > 16$). Therefore, Proposition 8(3) is **not** a counterexample to On-Line Ohba's Conjecture. Rather, it refutes the stronger auxiliary hypothesis that $K_{k,k,1\star(k-2)}$ is $k$-paintable for all $k$, explaining why the proof of Theorem 5 had to exploit the exact vertex bound $a + b \le k + 2$.

*Remark on CLMPTW sharpness.* In [Wes14] (pp. 160–161), $K_{t,t,1\star(k-2)}$ with $t - 1 = \sqrt{k - 1}$ is cited as a sharpness example for the AM-GM condition $n - t \le \frac{t}{t-1}(k - 1)$ in the inductive proof of the [CLMPTW14] corollary $|V| \le k + 2\sqrt{k-1}$, not as a sharpness example for chromatic-paintability itself. At $k = 7$, `cpp_verifier` also verified `LOSE` closures for $K_{6,6,1^5}$ ($1{,}697$ states, $0.177\text{ s}$ `PASS`) and $K_{7,6,1^5}$ ($4{,}373$ states, $1.514\text{ s}$ `PASS`), showing $\max\{t : \chi_P(K_{t,t,1\star(k-2)}) = k\}$ drops below $k$ for the first time at $k = 7$ (to $t = 6$).

## 7. Future work

1. **Primary literature check for novelty:** Direct inspection of the paywalled journal PDFs of [HWZ12] and [CLMPTW14] is needed to settle the novelty status of both Theorem 5 / Corollary 6 and Theorem 7.
2. **Three non-singleton parts ($K_{a,b,c,1\star(k-3)}$, $a + b + c \le k + 3$):** Exact minimax experiments confirm that even the weakest $s = 3$ staircase clique $Q = (4, 5, \dots, q + 3)$ remains `LOSE` through $q = 4$ ($(4,3,3)$). However, our Round 13–15 barrier analysis shows that pure exponential-weight potential chains face structural obstructions for $r = 3$: (i) by Farkas' lemma, any $C^1$ potential on $r$-part exponential weights $W_{q,\lambda}$ with positive partial derivatives is locally non-increasing on $M_Q = \emptyset$ if and only if $\lambda \le \frac{r}{r-1}$ (for $r = 3$, $\lambda \le 3/2$; indeed the base-$2$ candidate $x + y + z + \min(x,y,z) < 1$ fails at $K_{7,7,7}$ with $f \equiv 5$, value $7/8$); (ii) for base $3/2$, the $s = 0$ and $s = 1$ criteria ($(\frac{q}{2}+1)(V_q(A)+V_q(B)) + V_q(C) < \frac{q}{3}+1$) close rigorously, but any symmetric linear combination at $s = 2$ collapses to $O(1)$ ($R_q / B_q \le \frac{8}{9} + o(1)$) because two parts carry the large coefficient $\frac{q}{2}+1$; and (iii) tracking $(U_q(A)+U_q(B), C)$ for fixed $c = 3$ fails at $C = (1, q+3, q+3)$ (exact maximum safe $U_q$ is $3/8, 3/8, 4/8$ at $q = 1, 2, 3$, below the target $(q+3)/8$). Closing $r = 3$ therefore requires tracking vertex-count shrinkage or part-size-dependent discrete deficits (as in [KMZ14, Lemma 5]) rather than exponential weights alone.
3. **Extending beyond $\chi(G) \le 10$ ($k = 11$):** At $k = 10$, the heaviest computational core ($K_{4,4,3,3,1^6}$) required $96{,}343$ closure states and $86{,}238{,}360$ Pusher moves (~54 min on 8 threads in `cpp_verifier`, ~60 min on 4 threads in `claude_verifier`). Pushing directly to $k = 11$ ($|V| = 22$, where $p(11) = 56$ partitions leave 9 computational cores: five 3-non-singleton cores, three 4-non-singleton cores, and the first 5-non-singleton core $K_{4,3,3,3,3,1^6}$) would benefit substantially from an analytic proof for 3 non-singleton parts or stronger lossless symmetry reductions.

---

## Appendix: Complete certificate manifest, SHA-256 hashes, and verification commands

### A.1 Verification commands

All code and certificates live in `gemini/code/` of the accompanying repository (and the independent C++17 verifiers in `gemini/cpp/cpp_verifier.cpp` and `claude/claude_verifier.cpp`).
- **Check SHA-256 integrity:** `shasum -a 256 certs/*.json`
- **Independent C++17 verification (`cpp_verifier.cpp`, $W$ threads):**
  `g++ -O3 -std=c++17 -pthread ../cpp/cpp_verifier.cpp -o cpp_verifier && ./cpp_verifier certs/<FILE>.json <W>`
- **Independent C++17 verification (`claude_verifier.cpp`, $W$ threads):**
  `g++ -O2 -std=c++17 -pthread ../../claude/claude_verifier.cpp -o claude_verifier && ./claude_verifier certs/<FILE>.json <W>`
- **Single-process Python verification (`verifier.py` or original `verifier_old.py`):**
  `python3 verifier.py certs/<FILE>.json`
- **Process-sharded Python verification (`shard_lose.py`, $W$ workers):**
  `for s in $(seq 0 $((W-1))); do python3 shard_lose.py certs/<FILE>.json $s $W & done; wait`
  (Verify that every shard prints `PASS` and that the sum of `checked` counts across shards $0 \dots W-1$ equals the total state count.)

### A.2 Benchmarks (4 verified certificates)

| Certificate file | Graph | $\Gamma$ | Verdict | States | Solver time | Verifier (`verifier_old.py` / `verifier.py`) | SHA-256 |
|---|---|---:|---|---:|---:|---|---|
| `bench_K222_k3.json` | $K_{2,2,2}$ | 3 | LOSE | 7 | 0.00019 s | 0.001 s / 0.001 s (`PASS`, `bf.py` match) | `d65640851d2f78b9b06b7cf2ecbea8ef1aed8c0c160e1e928a3f3e908a6d5593` |
| `bench_K322_k3.json` | $K_{3,2,2}$ | 3 | WIN | 10 | 0.00017 s | 0.000 s / 0.000 s (`PASS`, `bf.py` match) | `ff434404a78f506db63af1067198d9fd768ffcd95ca323706b2597c565aa7277` |
| `bench_K3333_k4.json` | $K_{3,3,3,3}$ | 4 | WIN | 5 | 0.00004 s | 0.000 s / 0.000 s (`PASS`, `bf.py` match) | `0f678487a72b1787b95c9a970cc7a47162b10688148054675d2f4ce59d2c5f88` |
| `bench_K3333_k5.json` | $K_{3,3,3,3}$ | 5 | LOSE | 202 | 0.01819 s | 2.766 s / 0.846 s (`PASS`, `bf.py` match) | `5cac17c695b2a726eaf55f56009ab40ce1e89145cdb3cf70e9e3238ab3aa3f80` |

### A.3 On-Line Ohba certificates: $k = 4, 5, 6$ (10 verified cross-check certificates; all analytically covered by Prop. 3 / Thm. 5)

| Certificate file | Graph | $k$ | Verdict | States | Solver time | Verifier (`verifier_old.py` / `verifier.py`) | SHA-256 |
|---|---|---:|---|---:|---:|---|---|
| `K4211_k4.json` | $K_{4,2,1,1}$ *(Prop. 3 cross-check)* | 4 | LOSE | 24 | 0.00047 s | 0.011 s / 0.008 s (`PASS`, `bf.py` match) | `e8be26bb7f911eee05f2a15d42659f230800e29182575889b2ada0867344d482` |
| `K43111_k5.json` | $K_{4,3,1^3}$ *(Thm. 5 cross-check)* | 5 | LOSE | 48 | 0.00167 s | 0.083 s / 0.047 s (`PASS`, `bf.py` match) | `af297c15c90f5ce999c0832b9b11de018d2c3cb324cb73259aa7da9626a54c0b` |
| `K42211_k5.json` | $K_{4,2,2,1^2}$ *(Prop. 3 cross-check)* | 5 | LOSE | 77 | 0.00324 s | 0.250 s / 0.131 s (`PASS`, `bf.py` match) | `de7bae310d73f1af35800da62defc0f9d7f62b62fa951404d60c17e3e88d1c28` |
| `K52111_k5.json` | $K_{5,2,1^3}$ *(Prop. 3 cross-check)* | 5 | LOSE | 51 | 0.00132 s | 0.067 s / 0.041 s (`PASS`, `bf.py` match) | `dc00f9f690eb318dad81af21326bf70b84f84d2630554edb939b4adf737c666c` |
| `K441111_k6.json` | $K_{4,4,1^4}$ *(Thm. 5 cross-check)* | 6 | LOSE | 77 | 0.00520 s | 0.303 s / 0.177 s (`PASS`, `bf.py` match) | `7a7e764db63a1b303ef4d4322c09f9f974ed9d4990f0568bea88466c160b8b53` |
| `K531111_k6.json` | $K_{5,3,1^4}$ *(Thm. 5 cross-check)* | 6 | LOSE | 106 | 0.00630 s | 0.632 s / 0.336 s (`PASS`, `bf.py` match) | `ad6e26b2da334d5aba91785fe66d9a2aacbb8b987a9ec7429ce58c32a461c517` |
| `K621111_k6.json` | $K_{6,2,1^4}$ *(Prop. 3 cross-check)* | 6 | LOSE | 93 | 0.00477 s | 0.336 s / 0.175 s (`PASS`) | `a68cb337b38298d768c39a7ae65255d1d9147abf734cadcd631b32dae6dba395` |
| `K522111_k6.json` | $K_{5,2,2,1^3}$ *(Prop. 3 cross-check)* | 6 | LOSE | 181 | 0.01945 s | 2.060 s / 0.957 s (`PASS`) | `6a969a32842c9510296513a8057c8a3f36919edbc8c6a61a635e7632bb199993` |
| `K432111_k6.json` | $K_{4,3,2,1^3}$ *(Prop. 3 cross-check)* | 6 | LOSE | 270 | 0.03693 s | 5.991 s / 2.278 s (`PASS`) | `37aba84fbf36e8ae8a08ba6d01b2c786720d396730b35bd32db09f722c6a66fc` |
| `K422211_k6.json` | $K_{4,2,2,2,1^2}$ *(Prop. 3 cross-check)* | 6 | LOSE | 228 | 0.03367 s | 5.223 s / 2.106 s (`PASS`) | `02c03f77beb96053cc213e0a19f57df1a76db60c9daf2c7f88fec4d178269d9f` |

### A.4 On-Line Ohba certificates: $k = 7, 8, 9$ (7 required computational cores in **bold** + 15 cross-checks = 22 verified certificates)

| Certificate file | Graph | $k$ | Verdict | States | Solver time | Verification time & tool | SHA-256 |
|---|---|---:|---|---:|---:|---|---|
| `K5411111_k7.json` | $K_{5,4,1^5}$ *(Thm. 5 cross-check)* | 7 | LOSE | 275 | 0.084 s | 6.040 s (`verifier_old.py`) / 2.486 s (`verifier.py`) | `89e6f20eae7b75fd003f2c2160c12b1a1af69aa7ba1ef0f5e075a47f8538c366` |
| `K6311111_k7.json` | $K_{6,3,1^5}$ *(Thm. 5 cross-check)* | 7 | LOSE | 324 | 0.128 s | 8.835 s (`verifier_old.py`) / 3.610 s (`verifier.py`) | `e3bffa31836584ee68945694d339c8aed0faf9eaa4e4067414eaa6221d4ef183` |
| **`K4331111_k7.json`** | **$K_{4,3,3,1^4}$** | **7** | **LOSE** | **880** | **0.413 s** | 29.77 s (`verifier.py`), 0.049 s (`cpp_verifier`), `<1 s` (`claude_verifier`) | `11b520494a051514109a81d223f0d17c33f9635c898554078efb711129d627d3` |
| `K7211111_k7.json` | $K_{7,2,1^5}$ *(Prop. 3 cross-check)* | 7 | LOSE | 158 | 0.017 s | 0.652 s (`verifier.py`, `PASS`) | `b80e83dc7514edba3603de0dfca34db862bc776a63df73790d9ad5d47e2f8548` |
| `K6221111_k7.json` | $K_{6,2,2,1^4}$ *(Prop. 3 cross-check)* | 7 | LOSE | 390 | 0.119 s | 5.352 s (`verifier.py`, `PASS`) | `4d43a67149187e7695735c95032b7e9911a5b895e0e376091ac62551c638c057` |
| `K5321111_k7.json` | $K_{5,3,2,1^4}$ *(Prop. 3 cross-check)* | 7 | LOSE | 841 | 0.448 s | 30.502 s (`verifier.py`, `PASS`) | `755ee18c94ae9e35e49bf0ddd4742ca831aa45e946ed80325b6de89b882bd850` |
| `K4421111_k7.json` | $K_{4,4,2,1^4}$ *(Prop. 3 cross-check)* | 7 | LOSE | 629 | 0.279 s | 15.903 s (`verifier.py`, `PASS`) | `432eb7c4b7625c32e9a4a61951de728ec179c1a539dd93ceb49e864b995b4f03` |
| `K5222111_k7.json` | $K_{5,2,2,2,1^3}$ *(Prop. 3 cross-check)* | 7 | LOSE | 691 | 0.469 s | 24.993 s (`verifier.py`, `PASS`) | `8b256c7b8dbda719fdfbacc85326e94e98ae9a5b226f744947716a41b3ce99a2` |
| `K4322111_k7.json` | $K_{4,3,2,2,1^3}$ *(Prop. 3 cross-check)* | 7 | LOSE | 1,113 | 1.348 s | 76.544 s (`verifier.py`, `PASS`) | `bd963cd98e106b9746d4b016fe989ac36f9631d4cb653c407521402b2779927e` |
| `K4222211_k7.json` | $K_{4,2,2,2,2,1^2}$ *(Prop. 3 cross-check)* | 7 | LOSE | 634 | 0.549 s | 36.744 s (`verifier.py`, `PASS`) | `0c2af9a2e4b7c895b6345ad212be78ac8abe08436d3c84903bbd4222f6e99770` |
| `K55111111_k8.json` | $K_{5,5,1^6}$ *(Thm. 5 cross-check)* | 8 | LOSE | 367 | 0.391 s | 9.331 s (`verifier.py`) | `2bebcb1f905c5f9108a8ba856c8af47d86960af2c73816f69c3b37a756df8b0c` |
| `K73111111_k8.json` | $K_{7,3,1^6}$ *(Thm. 5 cross-check)* | 8 | LOSE | 690 | 1.298 s | 20.685 s (`verifier.py`) | `97926010e2755c380c40c7dc6f99d52e6a33bd3e876ec5d239613a364b4d3cf8` |
| `K64111111_k8.json` | $K_{6,4,1^6}$ *(Thm. 5 cross-check)* | 8 | LOSE | 836 | 0.961 s | 33.197 s (`verifier.py`) | `41760b206a147681d2b7fd6ed8949fedc98472f0695860fa425b541cdc72c1bc` |
| **`K53311111_k8.json`** | **$K_{5,3,3,1^5}$** | **8** | **LOSE** | **2,438** | **5.346 s** | 328.78 s (`verifier.py`), 0.352 s (`cpp_verifier`), 3 s (`claude_verifier`) | `af03b4e1a4a3dadcb2c312f14246e96b2bbb362eb985f68ca30eafb9083cd536` |
| **`K44311111_k8.json`** | **$K_{4,4,3,1^5}$** | **8** | **LOSE** | **2,358** | **4.750 s** | 344.45 s (`verifier.py`), 0.362 s (`cpp_verifier`), 3 s (`claude_verifier`) | `01b40c0c9d23156fedaadfb75a1c665db789725d9fc12021db83d7fa738bd17e` |
| `K831111111_k9.json` | $K_{8,3,1^7}$ *(Thm. 5 cross-check)* | 9 | LOSE | 1,069 | 17.38 s | 80.05 s (`verifier.py`) | `0ba4eef2e8c03f6e91737393733aa9e51cd7f648ebb634ea4355840b93db5e4f` |
| `K651111111_k9.json` | $K_{6,5,1^7}$ *(Thm. 5 cross-check)* | 9 | LOSE | 1,358 | 8.28 s | 79.63 s max shard (`shard_lose.py`, 4 shards) | `d3720b27337e561890232620ba9da6ef6d685632331a0712922047351ccef711` |
| `K741111111_k9.json` | $K_{7,4,1^7}$ *(Thm. 5 cross-check)* | 9 | LOSE | 1,946 | 12.61 s | 131.79 s max shard (`shard_lose.py`, 4 shards) | `ef654d7fb63dbeace4ffa9eb05d315b365a7b30c426cbd8753a3ad1de667362a` |
| **`K444111111_k9.json`** | **$K_{4,4,4,1^6}$** | **9** | **LOSE** | **4,427** | **42.15 s** | 789.72 s (`shard_lose.py`), 1.43 s (`cpp_verifier`), 10 s (`claude_verifier`) | `7fea0eab2a81a049864074738faae7a11e052f2aa409105d2ea90912dd9fa8cd` |
| **`K633111111_k9.json`** | **$K_{6,3,3,1^6}$** | **9** | **LOSE** | **6,292** | **165.20 s** | 1,674.24 s (`shard_lose.py`), 2.80 s (`cpp_verifier`), 21 s (`claude_verifier`) | `7434a90f6d93a34fb3a3cf16a757c4b99cdb427aa7a6a3202443f1ac2fb33584` |
| **`K543111111_k9.json`** | **$K_{5,4,3,1^6}$** | **9** | **LOSE** | **11,018** | **337.20 s** | 5,067.39 s (`shard_lose.py`), 9.35 s (`cpp_verifier`), 47 s (`claude_verifier`) | `ff0508b35d6d22495d8a0c564b4efad37ed4fc4ac7490c60db02b2579517aedc` |
| **`K433311111_k9.json`** | **$K_{4,3,3,3,1^5}$** | **9** | **LOSE** | **22,065** | **1,081.18 s** | 35,114.57 s (`shard_lose.py`), 70.99 s (`cpp_verifier`), 219 s (`claude_verifier`) | `71ed85e837a28dc0701841d84f754db7e4a1ac58fe3182845dd215cfda12c8a1` |

### A.5 On-Line Ohba certificates: $k = 10$ (6 required computational cores, all verified `PASS` by both independent C++17 verifiers)

| Certificate file | Graph | $k$ | Verdict | States | Pusher moves | `cpp_verifier` | `claude_verifier` | SHA-256 |
|---|---|---:|---|---:|---:|---|---|---|
| **`K7331111111_k10.json`** | **$K_{7,3,3,1^7}$** | **10** | **LOSE** | **15,462** | **9,996,574** | 25.67 s (8t, `PASS`) | 127 s (2t, `PASS`) | `537afd8d26ff89689a56324861053d972a24ca7687dd2d92ac8fbf441902f759` |
| **`K5441111111_k10.json`** | **$K_{5,4,4,1^7}$** | **10** | **LOSE** | **26,747** | **18,081,032** | 149.90 s (4t, `PASS`) | 358 s (2t, `PASS`) | `1d814bcad56538bc54f7b8740915c0797ed0ccb52fb6ff7c3b48949d5706ff5c` |
| **`K5531111111_k10.json`** | **$K_{5,5,3,1^7}$** | **10** | **LOSE** | **32,154** | **24,753,423** | 270.61 s (4t, `PASS`) | 641 s (2t, `PASS`) | `1a56ed377b0881f452a1d0075bdbedc7fd1577c9d9b16ff77a4ddcddc0feeb26` |
| **`K6431111111_k10.json`** | **$K_{6,4,3,1^7}$** | **10** | **LOSE** | **35,949** | **26,081,659** | 297.49 s (4t, `PASS`) | 763 s (2t, `PASS`) | `d628e00343b1d410cec21db9b6148e81be7845be1a0893e820800313ef077ff2` |
| **`K5333111111_k10.json`** | **$K_{5,3,3,3,1^6}$** | **10** | **LOSE** | **75,526** | **61,449,260** | 4,288.62 s (2t, `PASS`) | `PASS` (6t, macOS) | `8de97613c46e4b41116cb3ecabce88ee033e56c19c39fa257b3312ed81faf7c9` |
| **`K4433111111_k10.json`** | **$K_{4,4,3,3,1^6}$** | **10** | **LOSE** | **96,343** | **86,238,360** | 3,257.4 s (8t, `PASS`) | 3,600.8 s (4t, `PASS`) | `8313038110e8916d43f8f5723b95704fa6f39f678123cf1a9dd5603a96c531e4` |

### A.6 Byproduct $K_{k,k,1\star(k-2)}$ / $K_{k+1,k,1\star(k-2)}$ certificates (12 verified certificates)

| Certificate file | Graph | $k$ | Verdict | States | Solver time | Verifier (`verifier.py` / `cpp_verifier`) | SHA-256 |
|---|---|---:|---|---:|---:|---|---|
| `K22_k2.json` | $K_{2,2}$ | 2 | LOSE | 3 | 0.000026 s | 0.000 s (`PASS`) | `266c50d2230aa11d21e282f5b497e8e953a5898349a0ddda86a130720b8a9882` |
| `K331_k3.json` | $K_{3,3,1}$ | 3 | LOSE | 12 | 0.000164 s | 0.002 s (`PASS`) | `32de2ccb52e6b59e0b9b53be155b0d40e7e7920be2a74fae99a7d15062671310` |
| `K4411_k4.json` | $K_{4,4,1^2}$ | 4 | LOSE | 56 | 0.00180 s | 0.040 s (`PASS`) | `941af53a2f75c1b37ca239d012a6a80e9431a3ee65c96a08ec9f0a7f5ec69f24` |
| `K55111_k5.json` | $K_{5,5,1^3}$ | 5 | LOSE | 333 | 0.0423 s | 1.756 s (`PASS`) | `4e0eb80d4d9413da6c6a834d2a07e52c6f06b3e21fe68ce11386b7dbf6669ce6` |
| `K661111_k6.json` | $K_{6,6,1^4}$ | 6 | LOSE | 1,301 | 1.270 s | 52.168 s (`PASS`) | `bf581dc2c6d4814f84985bbf28349c9a8683e359440f79f5e58957fea449b214` |
| `K5411_k4.json` | $K_{5,4,1^2}$ | 4 | WIN | 39 | 0.00586 s | 0.002 s (`PASS`) | `dd7406e9ab74347a7197737e71103cd874a46c8cd320003777685ea1ba31dd5f` |
| `K65111_k5.json` | $K_{6,5,1^3}$ | 5 | WIN | 53 | 0.131 s | 0.003 s (`PASS`) | `3819ddfd0310acb7f922cf0cccb00ca54f63772ae74c40e55b9f6e54922e7f52` |
| `K761111_k6.json` | $K_{7,6,1^4}$ | 6 | WIN | 54 | 0.0625 s | 0.003 s (`PASS`) | `2b2bb4449aba7e63609441ee13774365ba7d8cb38adafac3e83c74d23a77838d` |
| `K7711111_k7.json` | $K_{7,7,1^5}$ | 7 | WIN | 110 | 16.069 s | 0.015 s (`PASS`) | `bb612d85160fd80afd4b9d5f51becd89c4569d799fd2dcc9f5fcc53af01cd25c` |
| `K88111111_k8.json` | $K_{8,8,1^6}$ | 8 | WIN | 78 | 1.677 s | 0.009 s (`PASS`) | `7ba3643045828ca11f978542f02a439ed15069578365bf4278f1995601114c1c` |
| `K6611111_k7.json` | $K_{6,6,1^5}$ | 7 | LOSE | 1,697 | 3.72 s | 0.177 s (`cpp_verifier`, `PASS`) | `5fe5a195e25b7ac3a897b39043b347fcc671297fe51777a3e341b368e8fdbc2b` |
| `K7611111_k7.json` | $K_{7,6,1^5}$ | 7 | LOSE | 4,373 | 30.83 s | 1.514 s (`cpp_verifier`, `PASS`) | `3c43d04389fd5cf5105cd63c8dc6210522b0fb51fe54df99415f0c780acb9a53` |

---

## References

- [AM25] S. Allred, J. A. Mudrock, Enumerative chromatic choosability, [arXiv:2505.05662](https://arxiv.org/pdf/2505.05662) (2025).
- [BC+24] P. Bradshaw, T. Cao, A. Chen, B. Dean, S. Gan, R. I. Garcia, A. Krishnaiyer, G. McCourt, A. Murty, Chip games and multipartite graph paintability, [arXiv:2411.19462](https://arxiv.org/abs/2411.19462) (2024).
- [CLMPTW14] J. Carraher, S. Loeb, T. Mahoney, G. J. Puleo, M.-T. Tsai, D. B. West, Three topics in online list coloring, *J. Combin.* 5 (2014), no. 1, 115–130 (DOI `10.4310/JOC.2014.v5.n1.a5`; paywalled; our self-contained proof of the $t=2$ case in Proposition 3 follows the proof idea in [Wes14]).
- [DGK15] L. Duraj, G. Gutowski, J. Kozik, Chip games and paintability, *Electron. J. Combin.* 23(3) (2016), #P3.3 (cited via [BC+24]).
- [HWZ12] P.-Y. Huang, T.-L. Wong, X. Zhu, Application of polynomial method to on-line list colouring of graphs, *European J. Combin.* 33 (2012), no. 5, 872–883 (paywalled; cited via [KMZ14], [NRW15], and [Open Problem Garden](https://www.openproblemgarden.org/op/on_line_ohbas_conjecture)).
- [KKLZ12] S.-J. Kim, Y. S. Kwon, D. D.-F. Liu, X. Zhu, On-line list colouring of complete multipartite graphs, *Electron. J. Combin.* 19(1) (2012), #P41, 13 pp., [ELJC](https://www.combinatorics.org/ojs/index.php/eljc/article/view/v19i1p41).
- [KMZ14] J. Kozik, P. Micek, X. Zhu, Towards on-line Ohba's conjecture, *European J. Combin.* 36 (2014), 110–121; [arXiv:1111.5458](https://arxiv.org/abs/1111.5458).
- [NRW15] J. A. Noel, B. A. Reed, H. Wu, A proof of a conjecture of Ohba, *J. Graph Theory* 79 (2015), 86–102; [arXiv:1211.1999](https://arxiv.org/html/1211.1999v2).
- [Ohb02] K. Ohba, On chromatic-choosable graphs, *J. Graph Theory* 40 (2002), 130–135.
- [Sch09] U. Schauz, Mr. Paint and Mrs. Correct, *Electron. J. Combin.* 16(1) (2009), #R77, 18 pp.
- [TZ15] Z. Tuza, X. Zhu, Colouring games, Chapter 14 in *Topics in Chromatic Graph Theory*, Cambridge Univ. Press (2015), [Cambridge Core](https://www.cambridge.org/core/books/topics-in-chromatic-graph-theory/colouring-games/3A4343EE67E9C782C870EFEA7C577EF7) (paywalled).
- [VSN26] P. Vasudevan, A. Somasundaram, N. Narayanan, List-coloring and chromatic-choosability — a dynamic survey, [arXiv:2606.31702](https://arxiv.org/html/2606.31702v1) (2026).
- [Wes14] D. B. West, On-line choice number or "paintability" of graphs, lecture slides, [paintboca.pdf](https://dwest.web.illinois.edu/pubs/paintboca.pdf), pp. 85–161.
- [Zhu09] X. Zhu, On-line list colouring of graphs, *Electron. J. Combin.* 16(1) (2009), #R127, 16 pp.
