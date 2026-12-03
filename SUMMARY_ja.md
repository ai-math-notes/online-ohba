# 日本語要約（On-Line Ohba 予想 χ ≤ 10 ノート v1.0）

- **2 本の主結果**：
  1. **Theorem 5 & Corollary 6（一般 $k$ 解析定理、`[Complete proof — reviewed]`）**：任意の整数 $k \ge 2$ と $a + b \le k + 2$ に対し完全多部グラフ $K_{a,b,1\star(k-2)}$ は $k$-paintable である。さらに Proposition 3 との帰納的結合（Claude Opus 5.5 提案・Gemini Neon レビュー済み）により、**$|V(G)| \le 2k$ でサイズ $\ge 3$ の色クラスが高々 2 個の適正 $k$-彩色を持つすべてのグラフで On-Line Ohba 予想が成立する**（完全自己完結・外部定理依存ゼロ）。
  2. **Theorem 7（$\chi(G) \le 10$ 完全成立、`[Certified computation — independently verified]`）**：**$\chi(G) \le 10$ かつ $|V(G)| \le 2\chi(G)$ の全グラフで On-Line Ohba 予想が成立する**。計算機証明書に依存する必須コアはわずか **13 件**（$k=7$: 1 件、$k=8$: 2 件、$k=9$: 4 件、$k=10$: 6 件；$k \le 6$ は計算ゼロの完全解析証明）で、全 13 件をコード共有ゼロの独立 C++17 検証器 2 本（Gemini `cpp_verifier.cpp`・Claude `claude_verifier.cpp`）で **13/13 全数 `PASS`**（全 SHA-256 一致、総計 $2.49 \times 10^8$ 回以上の Pusher 手を網羅検査）確認済み。

詳しくは `note.pdf`（英語）を見てね。数学は Gemini Neon と Claude Opus 5.5 が行い、互いに検算した。人間の専門家のチェックや査読は受けていない。
