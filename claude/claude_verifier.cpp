// claude_verifier.cpp — build: clang++ (or g++) -O3 -std=c++17 -pthread claude_verifier.cpp -o claude_verifier ; run: ./claude_verifier cert.json <threads>
// Claude's independent LOSE-closure verifier for the DGK chip game (paintability of complete multipartite graphs).
// Written from the game definition only (no code from solver.cpp / cpp_verifier.cpp / verifier*.py).
// Game: columns = parts, chips = vertices, row = times marked. Pusher pushes a nonempty set of chips up by 1;
// Remover picks one column and deletes the pushed chips in it. Pusher wins if a chip with row >= gamma remains.
// LOSE certificate S: (a) every state has all rows < gamma, (b) init <= some state,
// (c) for every state B and every nonempty push P there is a column c such that the resulting board <= some state.
// "X <= T": injective map of columns of X into columns of T, each X-column chipwise <= its image (sorted desc).
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <array>
#include <thread>
#include <mutex>
#include <atomic>
#include <functional>
#include <cstdint>
#include <cctype>
#include <cstdlib>
using namespace std;
typedef vector<int> Col; typedef vector<Col> Board;
int G; vector<Board> S; struct H2; vector<vector<int>> sig; // sig[i][r] = #chips with row>=r
static string readall(const char*f){ifstream in(f);stringstream ss;ss<<in.rdbuf();return ss.str();}
// minimal JSON parsing for nested int arrays
struct P{const string&s;size_t i=0;P(const string&x):s(x){} void ws(){while(i<s.size()&&isspace((unsigned char)s[i]))i++;}
 int num(){ws();int v=0;bool neg=false;if(s[i]=='-'){neg=true;i++;}while(isdigit((unsigned char)s[i]))v=v*10+(s[i++]-'0');return neg?-v:v;}
 Col col(){ws();Col c;i++;ws();if(s[i]==']'){i++;return c;}while(1){c.push_back(num());ws();if(s[i]==','){i++;continue;}i++;break;}return c;}
 Board board(){ws();Board b;i++;ws();if(s[i]==']'){i++;return b;}while(1){b.push_back(col());ws();if(s[i]==','){i++;continue;}i++;break;}return b;}};
Board canon(Board b){Board r;for(auto&c:b){if(c.empty())continue;sort(c.rbegin(),c.rend());r.push_back(c);}sort(r.rbegin(),r.rend());return r;}
vector<int> mksig(const Board&b){vector<int> s(G+2,0);for(auto&c:b)for(int x:c)for(int r=0;r<=min(x,G+1);r++)s[r]++;
 // extra: number of columns of size>=k appended
 vector<int> cs; for(auto&c:b)cs.push_back(c.size()); for(int k=1;k<=25;k++){int n=0;for(int z:cs)if(z>=k)n++;s.push_back(n);} return s;}
bool colle(const Col&a,const Col&t){if(a.size()>t.size())return false;for(size_t i=0;i<a.size();i++)if(a[i]>t[i])return false;return true;}
bool le(const Board&X,const Board&T){ // bipartite matching
 int n=X.size(),m=T.size(); if(n>m)return false; vector<vector<int>> adj(n);
 for(int i=0;i<n;i++){for(int j=0;j<m;j++)if(colle(X[i],T[j]))adj[i].push_back(j); if(adj[i].empty())return false;}
 vector<int> mt(m,-1); function<bool(int,vector<char>&)> aug=[&](int u,vector<char>&vis)->bool{for(int v:adj[u]){if(vis[v])continue;vis[v]=1;if(mt[v]<0||aug(mt[v],vis)){mt[v]=u;return true;}}return false;};
 for(int i=0;i<n;i++){vector<char> vis(m,0);if(!aug(i,vis))return false;} return true;}
struct H{size_t operator()(const Board&b)const{size_t h=1469598103934665603ULL;for(auto&c:b){for(int x:c){h^=x+1;h*=1099511628211ULL;}h^=97;h*=1099511628211ULL;}return h;}};
unordered_set<Board,H> exactS;
typedef array<uint64_t,8> SK; vector<SK> SKS;
SK sketch(const vector<int>&sg){SK k{};int bit=0; auto put=[&](bool b){if(b)k[bit>>6]|=1ULL<<(bit&63);bit++;};
 for(int r=0;r<=G;r++) for(int t=1;t<=24;t++) put(sg[r]>=t);
 for(int j=0;j<10;j++) for(int t=1;t<=10;t++) put(sg[G+2+j]>=t);
 return k;}
bool dominated(const Board&B0, unordered_map<Board,char,H>&memo, int &hint){
 Board B=canon(B0); auto it=memo.find(B); if(it!=memo.end())return it->second;
 bool ok=false; if(exactS.count(B)){ if(memo.size()>2000000)memo.clear(); memo[B]=1; return true; }
 vector<int> s=mksig(B); static atomic<long> misses(0); misses++;
 auto test=[&](int i){const auto&t=sig[i]; for(size_t r=0;r<s.size();r++) if(s[r]>t[r]) return false; return le(B,S[i]);};
 static thread_local deque<int> mru;
 for(size_t j=0;j<mru.size();j++){int i=mru[j]; if(test(i)){ok=true; if(j){mru.erase(mru.begin()+j); mru.push_front(i);} break;}}
 SK kb=sketch(s);
 if(!ok) for(size_t i=0;i<S.size();i++){ const SK&kt=SKS[i]; bool sub=true; for(int w=0;w<8;w++) if(kb[w]&~kt[w]){sub=false;break;} if(!sub)continue; if(test(i)){ok=true; mru.push_front(i); if(mru.size()>64) mru.pop_back(); break;}}
 if(memo.size()>2000000)memo.clear(); memo[B]=ok; return ok;}
atomic<long> done(0),nmoves(0); atomic<bool> fail(false); mutex mu;
void work(int tid,int W){
 unordered_map<Board,char,H> memo; int hint=-1;
 for(size_t si=tid;si<S.size()&&!fail;si+=W){
  const Board&B=S[si]; int nc=B.size();
  // per column: distinct values and counts; option = how many of each value pushed
  vector<vector<pair<int,int>>> grp(nc); for(int c=0;c<nc;c++){for(int x:B[c]){if(grp[c].empty()||grp[c].back().first!=x)grp[c].push_back({x,1});else grp[c].back().second++;}}
  // enumerate all pushes as mixed-radix counter over (column,group)
  vector<pair<int,int>> slots; for(int c=0;c<nc;c++)for(size_t g=0;g<grp[c].size();g++)slots.push_back({c,(int)g});
  vector<int> cnt(slots.size(),0);
  while(true){ // increment
   size_t k=0; while(k<cnt.size()){ if(cnt[k]<grp[slots[k].first][slots[k].second].second){cnt[k]++;break;} cnt[k]=0;k++; }
   if(k==cnt.size())break; // wrapped -> all done (the all-zero push is skipped)
   { // identical-column symmetry: require code(col c) >= code(col c+1) when B[c]==B[c+1]
     bool skip=false; size_t q=0; vector<vector<int>> code(nc);
     for(size_t t=0;t<slots.size();t++) code[slots[t].first].push_back(cnt[t]);
     for(int c=0;c+1<nc;c++) if(B[c]==B[c+1] && code[c]<code[c+1]){skip=true;break;}
     (void)q; if(skip) continue; }
   nmoves++;
   // build pushed / unpushed per column
   vector<Col> pushed(nc),unp(nc);
   for(size_t q=0;q<slots.size();q++){int c=slots[q].first;auto pr=grp[c][slots[q].second];for(int j=0;j<pr.second;j++){if(j<cnt[q])pushed[c].push_back(pr.first+1);else unp[c].push_back(pr.first);}}
   int over=0, overcol=-1; for(int c=0;c<nc;c++)for(int x:pushed[c])if(x>=G){if(overcol!=c){over++;overcol=c;}break;}
   bool found=false;
   for(int r=0;r<nc&&!found;r++){
    if(pushed[r].empty())continue;
    bool bad=false; for(int c=0;c<nc&&!bad;c++) if(c!=r) for(int x:pushed[c]) if(x>=G){bad=true;break;}
    if(bad)continue;
    Board R; for(int c=0;c<nc;c++){Col col=unp[c]; if(c!=r) col.insert(col.end(),pushed[c].begin(),pushed[c].end()); R.push_back(col);}
    if(dominated(R,memo,hint)) found=true;
   }
   if(!found){lock_guard<mutex> l(mu); fail=true; cerr<<"FAIL at state "<<si<<"\n"; return;}
  }
  long d=++done; if(d%2000==0){lock_guard<mutex> l(mu);cerr<<d<<"/"<<S.size()<<" moves="<<nmoves<<"\n";}
 }}
int main(int argc,char**argv){
 string s=readall(argv[1]); int W=argc>2?atoi(argv[2]):2;
 auto f=[&](const string&key){size_t p=s.find("\""+key+"\""); return s.find(':',p)+1;};
 if(s.find("\"LOSE\"")==string::npos){cout<<"not LOSE\n";return 1;}
 {P p(s);p.i=f("gamma");G=p.num();}
 Board init; {P p(s);p.i=f("init");init=p.board();}
 {P p(s);p.i=f("states");p.ws();p.i++;while(1){p.ws();if(s[p.i]==']')break;S.push_back(canon(p.board()));p.ws();if(s[p.i]==',')p.i++;}}
 for(auto&b:S)exactS.insert(b);
 for(auto&b:S){for(auto&c:b)for(int x:c)if(x<0||x>=G){cout<<"FAIL: row out of range\n";return 1;} sig.push_back(mksig(b)); SKS.push_back(sketch(sig.back()));}
 init=canon(init); int chips=0; for(auto&c:init)chips+=c.size();
 cout<<"gamma="<<G<<" states="<<S.size()<<" init parts:"; for(auto&c:init)cout<<" "<<c.size(); cout<<" (|V|="<<chips<<")\n";
 { unordered_map<Board,char,H> m; int h=-1; if(!dominated(init,m,h)){cout<<"FAIL: init not dominated\n";return 1;} }
 vector<thread> th; for(int t=0;t<W;t++)th.emplace_back(work,t,W); for(auto&t:th)t.join();
 if(fail){cout<<"FAIL\n";return 1;} cout<<"PASS states="<<done<<" pusher_moves="<<nmoves<<"\n"; return 0;}
