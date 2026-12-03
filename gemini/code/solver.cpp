// Chip-game exact solver for complete multipartite graph paintability.
// Equivalent to On-Line List Coloring on K_{a_1, ..., a_m} via Duraj-Gutowski-Kozik (2015)
// and Bradshaw et al. (arXiv:2411.19462, 2024).
//
// Pruning used (ONLY mathematically lossless reductions):
//   1. Board canonicalization: drop removed chips (-1) and empty columns; sort columns descending.
//   2. Dominance partial order (Bradshaw et al. Prop. 2.11): antichain caches for WIN and LOSE.
//   3. Within-column same-row chip symmetry: chips in the same row of a column are identical.
//   4. Identical-column symmetry removal: for identical columns C_i = C_{i+1}, only consider
//      move vectors with move_i >= move_{i+1} lexicographically.
//   5. Remover dominance (Bradshaw et al. Def. 2.16 / Prop. 2.11): skip Remover response B_i
//      if another response B_j satisfies B_i >= B_j.
//
// Outputs a JSON certificate (winning closure S_W or losing closure S_L) for independent verification.

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

using Col = std::vector<int8_t>;   // sorted descending, entries in [0, Gamma]
using Board = std::vector<Col>;    // non-empty cols, sorted descending

struct ColMove {
    // Sorted descending list of chip indices (or counts per distinct row) pushed.
    // We store the pushed chip row values (sorted descending) directly!
    std::vector<int8_t> pushed_rows;
    Col after_push;   // column state if Remover does NOT pick this column
    Col after_remove; // column state if Remover DOES pick this column (may be empty)

    bool operator==(const ColMove& o) const { return pushed_rows == o.pushed_rows; }
    bool operator<(const ColMove& o) const { return pushed_rows < o.pushed_rows; }
    bool operator>=(const ColMove& o) const { return !(pushed_rows < o.pushed_rows); }
};

static inline bool col_dom(const Col& a, const Col& b) {
    if (a.size() < b.size()) return false;
    for (size_t i = 0; i < b.size(); ++i) {
        if (a[i] < b[i]) return false;
    }
    return true;
}

// Check if board A dominates board B (A >= B): injective matching from B's columns to A's columns
// such that A[match[j]] >= B[j]. Since |A|, |B| <= 8, simple backtracking with bitmask is tiny and exact.
static bool match_dfs(size_t j, const Board& A, const Board& B, uint32_t used) {
    if (j == B.size()) return true;
    for (size_t i = 0; i < A.size(); ++i) {
        if (!(used & (1u << i)) && col_dom(A[i], B[j])) {
            if (match_dfs(j + 1, A, B, used | (1u << i))) return true;
        }
    }
    return false;
}

static bool board_dom(const Board& A, const Board& B) {
    if (A.size() < B.size()) return false;
    if (B.empty()) return true;
    // Quick necessary check: total chips and max row
    int sumA = 0, sumB = 0;
    int8_t maxA = -1, maxB = -1;
    for (const auto& c : A) { sumA += (int)c.size(); if (c[0] > maxA) maxA = c[0]; }
    for (const auto& c : B) { sumB += (int)c.size(); if (c[0] > maxB) maxB = c[0]; }
    if (sumA < sumB || maxA < maxB) return false;
    return match_dfs(0, A, B, 0);
}

static void canonicalize(Board& b) {
    b.erase(std::remove_if(b.begin(), b.end(), [](const Col& c) { return c.empty(); }), b.end());
    std::sort(b.begin(), b.end(), std::greater<Col>());
}

static std::string board_key(const Board& b) {
    std::string s;
    for (size_t i = 0; i < b.size(); ++i) {
        if (i) s.push_back('|');
        for (int8_t r : b[i]) s.push_back(static_cast<char>('0' + r));
    }
    return s;
}

// Generate all distinct subsets of chips to push in a single column (same-row chips indistinguishable).
static std::vector<ColMove> gen_col_moves(const Col& c) {
    // Group by distinct row values (c is sorted descending)
    std::vector<std::pair<int8_t, int>> groups;
    for (int8_t r : c) {
        if (!groups.empty() && groups.back().first == r) groups.back().second++;
        else groups.push_back({r, 1});
    }
    std::vector<ColMove> res;
    std::vector<int> counts(groups.size(), 0);

    auto rec = [&](auto&& self, size_t idx) -> void {
        if (idx == groups.size()) {
            ColMove m;
            for (size_t g = 0; g < groups.size(); ++g) {
                int8_t r = groups[g].first;
                int tot = groups[g].second;
                int p = counts[g];
                for (int k = 0; k < p; ++k) {
                    m.pushed_rows.push_back(r);
                    m.after_push.push_back(r + 1);
                }
                for (int k = 0; k < tot - p; ++k) {
                    m.after_push.push_back(r);
                    m.after_remove.push_back(r);
                }
            }
            std::sort(m.after_push.begin(), m.after_push.end(), std::greater<int8_t>());
            std::sort(m.after_remove.begin(), m.after_remove.end(), std::greater<int8_t>());
            res.push_back(std::move(m));
            return;
        }
        for (int p = 0; p <= groups[idx].second; ++p) {
            counts[idx] = p;
            self(self, idx + 1);
        }
    };
    rec(rec, 0);
    // Order: put non-empty larger pushes first for faster WIN discovery
    std::sort(res.begin(), res.end(), [](const ColMove& a, const ColMove& b) {
        if (a.pushed_rows.size() != b.pushed_rows.size())
            return a.pushed_rows.size() > b.pushed_rows.size();
        return a.pushed_rows > b.pushed_rows;
    });
    return res;
}

class ChipSolver {
public:
    int gamma;
    uint64_t nodes_visited = 0;
    uint64_t win_hits = 0;
    uint64_t lose_hits = 0;

    // Buckets by number of columns for fast dominance queries
    std::vector<Board> win_antichain;
    std::vector<Board> lose_antichain;

    // Exact memoization + witness recording
    std::unordered_map<std::string, int> exact_memo; // 1 = WIN, 0 = LOSE
    std::unordered_map<std::string, std::vector<std::vector<int8_t>>> win_witness;
    std::unordered_map<std::string, Board> key_to_board;

    explicit ChipSolver(int g) : gamma(g) {}

    bool is_terminal_win(const Board& b) const {
        for (const auto& c : b) {
            if (!c.empty() && c[0] >= gamma) return true;
        }
        return false;
    }

    bool dominated_by_win(const Board& b) const {
        // Is there W in win_antichain such that b >= W?
        for (const auto& w : win_antichain) {
            if (board_dom(b, w)) return true;
        }
        return false;
    }

    bool dominates_lose(const Board& b) const {
        // Is there L in lose_antichain such that L >= b?
        for (const auto& l : lose_antichain) {
            if (board_dom(l, b)) return true;
        }
        return false;
    }

    void add_win(const Board& b, const std::vector<std::vector<int8_t>>& move) {
        // Keep win_antichain minimal (remove any w that dominates b)
        win_antichain.erase(
            std::remove_if(win_antichain.begin(), win_antichain.end(),
                           [&](const Board& w) { return board_dom(w, b); }),
            win_antichain.end());
        win_antichain.push_back(b);
        std::string k = board_key(b);
        exact_memo[k] = 1;
        win_witness[k] = move;
        key_to_board[k] = b;
    }

    void add_lose(const Board& b) {
        // Keep lose_antichain maximal (remove any l dominated by b)
        lose_antichain.erase(
            std::remove_if(lose_antichain.begin(), lose_antichain.end(),
                           [&](const Board& l) { return board_dom(b, l); }),
            lose_antichain.end());
        lose_antichain.push_back(b);
        std::string k = board_key(b);
        exact_memo[k] = 0;
        key_to_board[k] = b;
    }

    bool solve(const Board& b) {
        if (is_terminal_win(b)) return true;
        if (b.empty()) return false;

        std::string k = board_key(b);
        auto it = exact_memo.find(k);
        if (it != exact_memo.end()) return it->second == 1;

        if (dominated_by_win(b)) { win_hits++; return true; }
        if (dominates_lose(b)) { lose_hits++; return false; }

        nodes_visited++;
        size_t n = b.size();
        std::vector<std::vector<ColMove>> col_moves(n);
        for (size_t i = 0; i < n; ++i) col_moves[i] = gen_col_moves(b[i]);

        std::vector<size_t> chosen(n, 0);
        bool found_win = false;
        std::vector<std::vector<int8_t>> best_move;

        auto dfs_moves = [&](auto&& self, size_t idx, bool any_pushed) -> void {
            if (found_win) return;
            if (idx == n) {
                if (!any_pushed) return;

                // Construct all Remover responses (one per column where something was pushed,
                // plus note: Remover picking an unpushed column leaves after_push unchanged,
                // which is always dominated by picking any pushed column).
                std::vector<Board> responses;
                responses.reserve(n);
                for (size_t r = 0; r < n; ++r) {
                    if (col_moves[r][chosen[r]].pushed_rows.empty()) continue;
                    Board nb;
                    nb.reserve(n);
                    for (size_t c = 0; c < n; ++c) {
                        const Col& col_res = (c == r) ? col_moves[c][chosen[c]].after_remove
                                                      : col_moves[c][chosen[c]].after_push;
                        if (!col_res.empty()) nb.push_back(col_res);
                    }
                    canonicalize(nb);
                    if (is_terminal_win(nb)) continue; // Pusher wins on this response
                    responses.push_back(std::move(nb));
                }

                // Quick check: if any response is empty or already known LOSE, this move fails immediately
                for (const auto& nb : responses) {
                    if (nb.empty()) return;
                    if (dominates_lose(nb)) { lose_hits++; return; }
                }

                // Remover dominance pruning (Bradshaw et al. Def 2.16 / Prop 2.11):
                // if nb_i >= nb_j, Remover never picks nb_i.
                std::vector<Board> min_responses;
                for (size_t i = 0; i < responses.size(); ++i) {
                    bool dominated = false;
                    for (size_t j = 0; j < responses.size(); ++j) {
                        if (i == j) continue;
                        if (board_dom(responses[i], responses[j])) {
                            if (!board_dom(responses[j], responses[i]) || j < i) {
                                dominated = true;
                                break;
                            }
                        }
                    }
                    if (!dominated) min_responses.push_back(responses[i]);
                }

                // Check all minimal Remover responses; Pusher wins iff ALL are WIN
                bool all_win = true;
                for (const auto& nb : min_responses) {
                    if (!solve(nb)) {
                        all_win = false;
                        break;
                    }
                }
                if (all_win) {
                    found_win = true;
                    best_move.resize(n);
                    for (size_t c = 0; c < n; ++c) {
                        best_move[c] = col_moves[c][chosen[c]].pushed_rows;
                    }
                }
                return;
            }

            // Identical-column symmetry removal:
            // If b[idx] == b[idx - 1], require chosen[idx] >= chosen[idx - 1]
            // (since col_moves[idx] == col_moves[idx - 1], this picks one canonical representative).
            size_t start_m = (idx > 0 && b[idx] == b[idx - 1]) ? chosen[idx - 1] : 0;
            for (size_t m = start_m; m < col_moves[idx].size(); ++m) {
                chosen[idx] = m;
                bool pushed_now = any_pushed || !col_moves[idx][m].pushed_rows.empty();
                self(self, idx + 1, pushed_now);
                if (found_win) return;
            }
        };

        dfs_moves(dfs_moves, 0, false);

        if (found_win) {
            add_win(b, best_move);
            return true;
        } else {
            add_lose(b);
            return false;
        }
    }

    void write_json_board(std::ostream& os, const Board& b) const {
        os << "[";
        for (size_t i = 0; i < b.size(); ++i) {
            if (i) os << ",";
            os << "[";
            for (size_t j = 0; j < b[i].size(); ++j) {
                if (j) os << ",";
                os << (int)b[i][j];
            }
            os << "]";
        }
        os << "]";
    }

    // Export a self-contained winning closure starting from init_board
    size_t export_win_closure(const Board& init_board, const std::string& path) const {
        // Collect all reachable states in the winning strategy tree
        std::vector<Board> closure;
        std::unordered_map<std::string, bool> seen;
        std::vector<Board> queue = {init_board};
        seen[board_key(init_board)] = true;

        std::ofstream os(path);
        os << "{\n  \"result\": \"WIN\",\n  \"gamma\": " << gamma << ",\n  \"init\": ";
        write_json_board(os, init_board);
        os << ",\n  \"states\": [\n";

        bool first_entry = true;
        size_t head = 0;
        while (head < queue.size()) {
            Board cur = queue[head++];
            if (is_terminal_win(cur)) {
                if (!first_entry) os << ",\n";
                first_entry = false;
                os << "    {\"board\": ";
                write_json_board(os, cur);
                os << ", \"move\": null}";
                closure.push_back(cur);
                continue;
            }
            // Find a state W in win_witness such that cur >= W (exact match first)
            std::string k = board_key(cur);
            const Board* witness_board = nullptr;
            const std::vector<std::vector<int8_t>>* witness_move = nullptr;
            auto it = win_witness.find(k);
            if (it != win_witness.end()) {
                witness_board = &cur;
                witness_move = &it->second;
            } else {
                // cur was pruned by dominance against some W in win_antichain;
                // we should add W to the closure instead, because verifier checks cur >= W!
                // Wait: if cur is already dominated by W in win_antichain, we only need W in S_W!
                // Here cur was only queued if not already dominated, except init_board.
                for (const auto& w : win_antichain) {
                    if (board_dom(cur, w)) {
                        std::string wk = board_key(w);
                        witness_board = &w;
                        witness_move = &win_witness.at(wk);
                        break;
                    }
                }
            }
            if (!witness_board || !witness_move) {
                std::cerr << "ERROR: missing witness for board " << k << "\n";
                exit(1);
            }

            // Record witness_board (which equals cur when cur is in win_witness)
            if (!first_entry) os << ",\n";
            first_entry = false;
            os << "    {\"board\": ";
            write_json_board(os, *witness_board);
            os << ", \"move\": [";
            for (size_t i = 0; i < witness_move->size(); ++i) {
                if (i) os << ",";
                os << "[";
                for (size_t j = 0; j < (*witness_move)[i].size(); ++j) {
                    if (j) os << ",";
                    os << (int)(*witness_move)[i][j];
                }
                os << "]";
            }
            os << "]}";
            closure.push_back(*witness_board);

            // Enqueue all Remover responses (actually their dominating witness in win_antichain!)
            const Board& wb = *witness_board;
            const auto& wm = *witness_move;
            for (size_t r = 0; r < wb.size(); ++r) {
                Board nb;
                for (size_t c = 0; c < wb.size(); ++c) {
                    // Apply wm[c] to wb[c]
                    Col col_out;
                    // Count how many of each row are pushed
                    std::unordered_map<int8_t, int> push_cnt;
                    for (int8_t rv : wm[c]) push_cnt[rv]++;
                    for (int8_t rv : wb[c]) {
                        if (push_cnt[rv] > 0) {
                            push_cnt[rv]--;
                            if (c != r) col_out.push_back(rv + 1);
                        } else {
                            col_out.push_back(rv);
                        }
                    }
                    std::sort(col_out.begin(), col_out.end(), std::greater<int8_t>());
                    if (!col_out.empty()) nb.push_back(std::move(col_out));
                }
                canonicalize(nb);
                if (is_terminal_win(nb)) continue;
                // Map nb to a minimal witness W in win_antichain with nb >= W
                const Board* target = nullptr;
                std::string nbk = board_key(nb);
                if (win_witness.count(nbk)) {
                    target = &key_to_board.at(nbk);
                } else {
                    for (const auto& w : win_antichain) {
                        if (board_dom(nb, w)) { target = &w; break; }
                    }
                }
                if (!target) {
                    std::cerr << "ERROR: response not dominated by win_antichain\n";
                    exit(1);
                }
                std::string tk = board_key(*target);
                if (!seen[tk]) {
                    seen[tk] = true;
                    queue.push_back(*target);
                }
            }
        }
        os << "\n  ]\n}\n";
        return closure.size();
    }

    size_t export_lose_closure(const Board& init_board, const std::string& path) const {
        std::ofstream os(path);
        os << "{\n  \"result\": \"LOSE\",\n  \"gamma\": " << gamma << ",\n  \"init\": ";
        write_json_board(os, init_board);
        os << ",\n  \"states\": [\n";
        for (size_t i = 0; i < lose_antichain.size(); ++i) {
            if (i) os << ",\n";
            os << "    ";
            write_json_board(os, lose_antichain[i]);
        }
        os << "\n  ]\n}\n";
        return lose_antichain.size();
    }
};

int main(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "Usage: " << argv[0] << " <gamma> <cert_out.json> <a1> <a2> ... <am>\n";
        return 1;
    }
    int gamma = std::stoi(argv[1]);
    std::string cert_path = argv[2];
    Board init_board;
    for (int i = 3; i < argc; ++i) {
        int a = std::stoi(argv[i]);
        if (a > 0) init_board.push_back(Col(a, 0));
    }
    canonicalize(init_board);

    auto t0 = std::chrono::steady_clock::now();
    ChipSolver solver(gamma);
    bool win = solver.solve(init_board);
    auto t1 = std::chrono::steady_clock::now();
    double secs = std::chrono::duration<double>(t1 - t0).count();

    size_t closure_size = win ? solver.export_win_closure(init_board, cert_path)
                              : solver.export_lose_closure(init_board, cert_path);

    std::cout << "RESULT=" << (win ? "WIN" : "LOSE")
              << " CLOSURE=" << closure_size
              << " NODES=" << solver.nodes_visited
              << " WIN_CACHE=" << solver.win_antichain.size()
              << " LOSE_CACHE=" << solver.lose_antichain.size()
              << " TIME=" << secs << "s\n";
    return 0;
}
