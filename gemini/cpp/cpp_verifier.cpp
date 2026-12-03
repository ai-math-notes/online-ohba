// Standalone, zero-shared-code C++17 verifier for On-Line Ohba chip-game
// LOSE and WIN closure certificates.
// Written strictly from the mathematical specification of the chip game
// (Duraj-Gutowski-Kozik 2015 / Bradshaw et al. 2024) and the JSON schema.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace std;

using Col = vector<int>;       // sorted descending chip rows
using Board = vector<Col>;     // non-empty cols, sorted lexicographically descending

struct BoardMeta {
    Board b;
    int num_cols = 0;
    int total_chips = 0;
    int max_row = -1;
};

static Board canonicalize(Board b) {
    Board res;
    res.reserve(b.size());
    for (auto& c : b) {
        if (!c.empty()) {
            sort(c.begin(), c.end(), greater<int>());
            res.push_back(std::move(c));
        }
    }
    sort(res.begin(), res.end(), greater<Col>());
    return res;
}

static BoardMeta make_meta(const Board& raw) {
    BoardMeta m;
    m.b = canonicalize(raw);
    m.num_cols = (int)m.b.size();
    for (const auto& c : m.b) {
        m.total_chips += (int)c.size();
        if (!c.empty() && c[0] > m.max_row) m.max_row = c[0];
    }
    return m;
}

static bool has_row_ge(const Board& b, int gamma) {
    for (const auto& c : b) {
        if (!c.empty() && c[0] >= gamma) return true;
    }
    return false;
}

// Column domination: a dominates b iff |a| >= |b| and a[i] >= b[i] for all i < |b|
// (both sorted descending).
static inline bool col_dominates(const Col& a, const Col& b) {
    if (a.size() < b.size()) return false;
    for (size_t i = 0; i < b.size(); ++i) {
        if (a[i] < b[i]) return false;
    }
    return true;
}

// Board domination: A dominates B iff there is an injection f: [0..|B|-1] -> [0..|A|-1]
// with col_dominates(A[f(j)], B[j]) for all j.
static bool board_dominates(const BoardMeta& A, const BoardMeta& B) {
    if (B.num_cols == 0) return true;
    if (A.num_cols < B.num_cols) return false;
    if (A.total_chips < B.total_chips) return false;
    if (A.max_row < B.max_row) return false;

    int nB = B.num_cols;
    int nA = A.num_cols;
    // Build adjacency bitmask (nA <= 64 always; fallback to vector if ever larger)
    // Use Kuhn's augmenting path DFS
    int matchA[64];
    for (int i = 0; i < nA; ++i) matchA[i] = -1;

    // Quick necessary check: every col in B must have at least one dominating col in A
    uint64_t adj[64];
    for (int j = 0; j < nB; ++j) {
        uint64_t mask = 0;
        for (int i = 0; i < nA; ++i) {
            if (col_dominates(A.b[i], B.b[j])) mask |= (1ULL << i);
        }
        if (mask == 0) return false;
        adj[j] = mask;
    }

    function<bool(int, uint64_t&)> dfs = [&](int u, uint64_t& vis) -> bool {
        uint64_t m = adj[u] & ~vis;
        while (m) {
            int v = __builtin_ctzll(m);
            m &= m - 1;
            vis |= (1ULL << v);
            if (matchA[v] == -1 || dfs(matchA[v], vis)) {
                matchA[v] = u;
                return true;
            }
        }
        return false;
    };

    for (int j = 0; j < nB; ++j) {
        uint64_t vis = 0;
        if (!dfs(j, vis)) return false;
    }
    return true;
}

// Apply Pusher move `push` (same length as `b`, each push[i] is sub-multiset of b[i])
// and Remover choice `rem_col` (push[rem_col] must be non-empty).
static Board apply_move(const Board& b, const vector<Col>& push, int rem_col) {
    Board next_b;
    next_b.reserve(b.size());
    for (size_t i = 0; i < b.size(); ++i) {
        const Col& orig = b[i];
        const Col& p = push[i];
        // Build unmarked chips by multiset subtraction (both sorted descending)
        Col nc;
        nc.reserve(orig.size());
        size_t pi = 0;
        for (size_t oi = 0; oi < orig.size(); ++oi) {
            if (pi < p.size() && orig[oi] == p[pi]) {
                // This chip is pushed
                if ((int)i != rem_col) {
                    nc.push_back(orig[oi] + 1);
                }
                ++pi;
            } else {
                nc.push_back(orig[oi]);
            }
        }
        if (!nc.empty()) {
            sort(nc.begin(), nc.end(), greater<int>());
            next_b.push_back(std::move(nc));
        }
    }
    sort(next_b.begin(), next_b.end(), greater<Col>());
    return next_b;
}

// Generate all distinct sub-multisets of a single descending-sorted column `col`.
// Each sub-multiset is sorted descending.
static vector<Col> all_col_pushes(const Col& col) {
    vector<pair<int, int>> groups;
    for (int r : col) {
        if (!groups.empty() && groups.back().first == r) groups.back().second++;
        else groups.push_back({r, 1});
    }
    vector<Col> out;
    Col cur;
    function<void(size_t)> dfs = [&](size_t idx) {
        if (idx == groups.size()) {
            out.push_back(cur);
            return;
        }
        int val = groups[idx].first;
        int cnt = groups[idx].second;
        for (int k = 0; k <= cnt; ++k) {
            for (int i = 0; i < k; ++i) cur.push_back(val);
            dfs(idx + 1);
            for (int i = 0; i < k; ++i) cur.pop_back();
        }
    };
    dfs(0);
    // Sort pushes descending so index ordering reflects lexicographical order
    sort(out.begin(), out.end(), greater<Col>());
    return out;
}

// Minimal strict JSON parser tailored to our certificate schema
struct JsonParser {
    const string& s;
    size_t pos = 0;
    JsonParser(const string& str) : s(str) {}

    void skip_ws() {
        while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\n' || s[pos] == '\r' || s[pos] == '\t'))
            ++pos;
    }
    void expect(char c) {
        skip_ws();
        if (pos >= s.size() || s[pos] != c) {
            cerr << "JSON parse error: expected '" << c << "' at pos " << pos << endl;
            exit(2);
        }
        ++pos;
    }
    string parse_string() {
        expect('"');
        string out;
        while (pos < s.size() && s[pos] != '"') {
            if (s[pos] == '\\' && pos + 1 < s.size()) ++pos;
            out.push_back(s[pos++]);
        }
        expect('"');
        return out;
    }
    int parse_int() {
        skip_ws();
        bool neg = false;
        if (pos < s.size() && s[pos] == '-') { neg = true; ++pos; }
        int val = 0;
        while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') {
            val = val * 10 + (s[pos++] - '0');
        }
        return neg ? -val : val;
    }
    Col parse_int_array() {
        expect('[');
        Col res;
        skip_ws();
        if (pos < s.size() && s[pos] == ']') { ++pos; return res; }
        while (true) {
            res.push_back(parse_int());
            skip_ws();
            if (pos < s.size() && s[pos] == ',') { ++pos; continue; }
            break;
        }
        expect(']');
        return res;
    }
    Board parse_board() {
        expect('[');
        Board res;
        skip_ws();
        if (pos < s.size() && s[pos] == ']') { ++pos; return res; }
        while (true) {
            res.push_back(parse_int_array());
            skip_ws();
            if (pos < s.size() && s[pos] == ',') { ++pos; continue; }
            break;
        }
        expect(']');
        return res;
    }
};

struct WinEntry {
    Board raw_board;
    vector<Col> raw_move;
    BoardMeta meta;
};

struct Certificate {
    string result;
    int gamma = 0;
    Board init;
    vector<Board> lose_states;
    vector<WinEntry> win_states;
};

static Certificate load_certificate(const string& path) {
    ifstream ifs(path);
    if (!ifs) {
        cerr << "Cannot open file: " << path << endl;
        exit(2);
    }
    stringstream ss;
    ss << ifs.rdbuf();
    string content = ss.str();
    JsonParser p(content);
    Certificate cert;
    p.expect('{');
    while (true) {
        p.skip_ws();
        if (p.pos < content.size() && content[p.pos] == '}') { ++p.pos; break; }
        string key = p.parse_string();
        p.expect(':');
        if (key == "result") {
            cert.result = p.parse_string();
        } else if (key == "gamma") {
            cert.gamma = p.parse_int();
        } else if (key == "init") {
            cert.init = p.parse_board();
        } else if (key == "states") {
            p.expect('[');
            p.skip_ws();
            if (p.pos < content.size() && content[p.pos] == ']') {
                ++p.pos;
            } else {
                while (true) {
                    p.skip_ws();
                    if (content[p.pos] == '[') {
                        cert.lose_states.push_back(p.parse_board());
                    } else if (content[p.pos] == '{') {
                        WinEntry we;
                        p.expect('{');
                        while (true) {
                            p.skip_ws();
                            if (content[p.pos] == '}') { ++p.pos; break; }
                            string wk = p.parse_string();
                            p.expect(':');
                            if (wk == "board") we.raw_board = p.parse_board();
                            else if (wk == "move") we.raw_move = p.parse_board();
                            p.skip_ws();
                            if (content[p.pos] == ',') ++p.pos;
                        }
                        we.meta = make_meta(we.raw_board);
                        cert.win_states.push_back(std::move(we));
                    }
                    p.skip_ws();
                    if (p.pos < content.size() && content[p.pos] == ',') { ++p.pos; continue; }
                    break;
                }
                p.expect(']');
            }
        } else {
            // Skip unknown field if any (none expected in schema)
            cerr << "Unexpected JSON key: " << key << endl;
            exit(2);
        }
        p.skip_ws();
        if (p.pos < content.size() && content[p.pos] == ',') ++p.pos;
    }
    return cert;
}

struct BoardHash {
    size_t operator()(const Board& b) const {
        uint64_t h = 1469598103934665603ULL;
        for (const auto& c : b) {
            h ^= 0x9e3779b97f4a7c15ULL;
            h *= 1099511628211ULL;
            for (int r : c) {
                h ^= (uint64_t)(r + 17);
                h *= 1099511628211ULL;
            }
        }
        return (size_t)h;
    }
};

// Bucket index by (num_cols, total_chips) for lossless acceleration
struct LoseIndex {
    vector<BoardMeta> states;
    unordered_set<Board, BoardHash> exact_set;
    int max_cols = 0;
    int max_chips = 0;
    // buckets[c][ch] = indices into states
    vector<vector<vector<int>>> buckets;

    void build(const vector<Board>& raw_states) {
        states.reserve(raw_states.size());
        for (const auto& rb : raw_states) {
            BoardMeta m = make_meta(rb);
            if (m.num_cols > max_cols) max_cols = m.num_cols;
            if (m.total_chips > max_chips) max_chips = m.total_chips;
            exact_set.insert(m.b);
            states.push_back(std::move(m));
        }
        buckets.assign(max_cols + 1, vector<vector<int>>(max_chips + 1));
        for (int i = 0; i < (int)states.size(); ++i) {
            buckets[states[i].num_cols][states[i].total_chips].push_back(i);
        }
    }

    bool is_dominated_by_any(const BoardMeta& B) const {
        if (B.num_cols == 0) return true;
        if (exact_set.find(B.b) != exact_set.end()) return true;
        if (B.num_cols > max_cols || B.total_chips > max_chips) return false;
        for (int c = B.num_cols; c <= max_cols; ++c) {
            for (int ch = B.total_chips; ch <= max_chips; ++ch) {
                const auto& vec = buckets[c][ch];
                for (int idx : vec) {
                    if (board_dominates(states[idx], B)) return true;
                }
            }
        }
        return false;
    }
};

static bool verify_lose(const Certificate& cert, int num_threads, string& err_msg) {
    LoseIndex idx;
    idx.build(cert.lose_states);

    // (ii) No state has chip at row >= gamma
    for (size_t i = 0; i < idx.states.size(); ++i) {
        if (has_row_ge(idx.states[i].b, cert.gamma)) {
            err_msg = "State " + to_string(i) + " has chip at row >= gamma";
            return false;
        }
    }

    // (i) init is dominated by some state in S_L
    BoardMeta init_meta = make_meta(cert.init);
    if (!idx.is_dominated_by_any(init_meta)) {
        err_msg = "Initial board is not dominated by any state in LOSE closure";
        return false;
    }

    // (iii) Exhaustively check all legal Pusher moves for every state
    int n_states = (int)idx.states.size();
    atomic<int> next_idx(0);
    atomic<bool> failed(false);
    atomic<int> checked_count(0);
    mutex err_mtx;

    auto worker = [&]() {
        // Per-thread lossless memo cache for is_dominated_by_any
        unordered_map<Board, bool, BoardHash> dom_cache;
        dom_cache.reserve(1 << 16);
        const size_t CACHE_CAP = 500000;

        auto check_dom = [&](const Board& nb) -> bool {
            if (nb.empty()) return true;
            auto it = dom_cache.find(nb);
            if (it != dom_cache.end()) return it->second;
            BoardMeta bm = make_meta(nb);
            bool res = idx.is_dominated_by_any(bm);
            if (dom_cache.size() >= CACHE_CAP) dom_cache.clear();
            dom_cache.emplace(nb, res);
            return res;
        };

        while (!failed.load(memory_order_relaxed)) {
            int si = next_idx.fetch_add(1);
            if (si >= n_states) break;
            const Board& B = idx.states[si].b;
            if (B.empty()) {
                checked_count.fetch_add(1, memory_order_relaxed);
                continue;
            }
            int m = (int)B.size();
            vector<vector<Col>> col_pushes(m);
            for (int c = 0; c < m; ++c) col_pushes[c] = all_col_pushes(B[c]);

            vector<Col> cur_push(m);
            vector<int> cur_idx(m, 0);
            bool state_ok = true;

            function<void(int, bool)> dfs = [&](int c, bool any_pushed) {
                if (!state_ok || failed.load(memory_order_relaxed)) return;
                if (c == m) {
                    if (!any_pushed) return;
                    bool saved = false;
                    for (int rem = 0; rem < m; ++rem) {
                        if (cur_push[rem].empty()) continue;
                        Board nb = apply_move(B, cur_push, rem);
                        if (has_row_ge(nb, cert.gamma)) continue;
                        if (check_dom(nb)) {
                            saved = true;
                            break;
                        }
                    }
                    if (!saved) {
                        state_ok = false;
                        failed.store(true);
                        lock_guard<mutex> lk(err_mtx);
                        if (err_msg.empty()) {
                            err_msg = "State " + to_string(si) + " has an undefended Pusher move";
                        }
                    }
                    return;
                }
                // Pure identical-column symmetry: if B[c] == B[c-1], enforce push_idx[c] >= push_idx[c-1]
                // (since col_pushes is sorted descending, index >= means push <= lexicographically)
                int start_i = 0;
                if (c > 0 && B[c] == B[c - 1]) start_i = cur_idx[c - 1];
                for (int pi = start_i; pi < (int)col_pushes[c].size(); ++pi) {
                    cur_idx[c] = pi;
                    cur_push[c] = col_pushes[c][pi];
                    dfs(c + 1, any_pushed || !cur_push[c].empty());
                    if (!state_ok) return;
                }
            };
            dfs(0, false);
            if (state_ok) checked_count.fetch_add(1, memory_order_relaxed);
        }
    };

    int nt = max(1, min(num_threads, n_states));
    vector<thread> threads;
    for (int t = 0; t < nt; ++t) threads.emplace_back(worker);
    for (auto& th : threads) th.join();

    if (failed.load()) return false;
    if (checked_count.load() != n_states) {
        err_msg = "Checked count mismatch";
        return false;
    }
    return true;
}

static bool is_submultiset(Col orig, Col sub) {
    sort(orig.begin(), orig.end(), greater<int>());
    sort(sub.begin(), sub.end(), greater<int>());
    size_t si = 0;
    for (size_t oi = 0; oi < orig.size() && si < sub.size(); ++oi) {
        if (orig[oi] == sub[si]) ++si;
    }
    return si == sub.size();
}

static bool verify_win(const Certificate& cert, string& err_msg) {
    const auto& ws = cert.win_states;
    // (ii) No state in S_W is empty
    for (size_t i = 0; i < ws.size(); ++i) {
        if (ws[i].meta.num_cols == 0) {
            err_msg = "WIN state " + to_string(i) + " is empty";
            return false;
        }
    }
    // (i) init dominates some state in S_W
    BoardMeta init_meta = make_meta(cert.init);
    bool init_ok = false;
    for (const auto& e : ws) {
        if (board_dominates(init_meta, e.meta)) { init_ok = true; break; }
    }
    if (!init_ok) {
        err_msg = "Initial board does not dominate any state in WIN closure";
        return false;
    }
    // (iii) For each state without row >= gamma, move is legal non-empty and every Remover response wins
    for (size_t i = 0; i < ws.size(); ++i) {
        const auto& e = ws[i];
        if (has_row_ge(e.meta.b, cert.gamma)) continue;
        if (e.raw_board.size() != e.raw_move.size()) {
            err_msg = "WIN state " + to_string(i) + ": move column count mismatch";
            return false;
        }
        bool any_pushed = false;
        Board rb = e.raw_board;
        vector<Col> rm = e.raw_move;
        for (size_t c = 0; c < rb.size(); ++c) {
            sort(rb[c].begin(), rb[c].end(), greater<int>());
            sort(rm[c].begin(), rm[c].end(), greater<int>());
            if (!is_submultiset(rb[c], rm[c])) {
                err_msg = "WIN state " + to_string(i) + ": illegal push in col " + to_string(c);
                return false;
            }
            if (!rm[c].empty()) any_pushed = true;
        }
        if (!any_pushed) {
            err_msg = "WIN state " + to_string(i) + ": empty Pusher move";
            return false;
        }
        for (size_t rem = 0; rem < rb.size(); ++rem) {
            if (rm[rem].empty()) continue;
            Board nb = apply_move(rb, rm, (int)rem);
            if (has_row_ge(nb, cert.gamma)) continue;
            BoardMeta nbm = make_meta(nb);
            bool dom_any = false;
            for (const auto& t : ws) {
                if (board_dominates(nbm, t.meta)) { dom_any = true; break; }
            }
            if (!dom_any) {
                err_msg = "WIN state " + to_string(i) + ": Remover col " + to_string(rem) + " escapes closure";
                return false;
            }
        }
    }
    return true;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        cerr << "Usage: " << argv[0] << " <cert.json> [threads]" << endl;
        return 2;
    }
    string path = argv[1];
    int threads = (argc >= 3) ? stoi(argv[2]) : (int)thread::hardware_concurrency();
    if (threads <= 0) threads = 4;

    auto t0 = chrono::steady_clock::now();
    Certificate cert = load_certificate(path);
    string err;
    bool ok = false;
    size_t n_states = 0;
    if (cert.result == "LOSE") {
        n_states = cert.lose_states.size();
        ok = verify_lose(cert, threads, err);
    } else if (cert.result == "WIN") {
        n_states = cert.win_states.size();
        ok = verify_win(cert, err);
    } else {
        err = "Unknown result type: " + cert.result;
    }
    auto t1 = chrono::steady_clock::now();
    double sec = chrono::duration<double>(t1 - t0).count();

    cout << (ok ? "PASS" : "FAIL")
         << " | " << cert.result
         << " | gamma=" << cert.gamma
         << " | states=" << n_states
         << " | time=" << sec << "s"
         << " | file=" << path;
    if (!ok) cout << " | err=" << err;
    cout << endl;
    return ok ? 0 : 1;
}
