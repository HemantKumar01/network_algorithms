// ls_multithread.cpp
#include <bits/stdc++.h>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
using namespace std;

const int INF = 1e9;
using Clock = chrono::steady_clock;

// Link State Packet (LSP) message carried between nodes
struct LSP
{
  int origin;                   // who created this LSP
  int seqno;                    // sequence number (monotonic per origin)
  vector<pair<int, int>> links; // list of neighbor:weight for origin
};

// Message wrapper including who sent it (for flood loop prevention)
struct LSPMsg
{
  LSP lsp;
  int from; // neighbor who sent this message (index)
};

struct IncomingQueue
{
  deque<LSPMsg> q;
  mutex m;
  condition_variable cv;
  void push(const LSPMsg &msg)
  {
    {
      lock_guard<mutex> lk(m);
      q.push_back(msg);
    }
    cv.notify_one();
  }
  bool wait_pop_all(vector<LSPMsg> &out, chrono::milliseconds timeout)
  {
    unique_lock<mutex> lk(m);
    if (q.empty())
    {
      if (cv.wait_for(lk, timeout) == cv_status::timeout && q.empty())
      {
        return false;
      }
    }
    while (!q.empty())
    {
      out.push_back(q.front());
      q.pop_front();
    }
    return true;
  }
};

int main()
{
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  // Read input
  int N;
  if (!(cin >> N))
  {
    cerr << "Failed to read N\n";
    return 1;
  }
  string line;
  getline(cin, line); // consume newline

  vector<vector<pair<int, int>>> adj(N); // adjacency parsed from input (may be asymmetric)
  for (int i = 0; i < N; ++i)
  {
    if (!getline(cin, line))
      line = "";
    stringstream ss(line);
    string token;
    while (ss >> token)
    {
      // token format: neighbor:weight
      auto pos = token.find(':');
      if (pos == string::npos)
        continue;
      int nb = stoi(token.substr(0, pos));
      int w = stoi(token.substr(pos + 1));
      if (nb >= 0 && nb < N)
        adj[i].push_back({nb, w});
    }
  }

  // Make adjacency symmetric (undirected) - if reverse edge missing, add it
  for (int u = 0; u < N; ++u)
  {
    for (auto [v, w] : adj[u])
    {
      bool found = false;
      for (auto [x, wx] : adj[v])
        if (x == u)
        {
          found = true;
          break;
        }
      if (!found)
        adj[v].push_back({u, w});
    }
  }

  // Shared queues (one per node)
  vector<IncomingQueue> inqueues(N);

  // Per-node LSDB: map origin -> LSP (stored locally in each node thread)
  // We'll also keep a "seen_seqno" map to detect newer LSPs.
  struct RoutingTable
  {
    vector<int> dist;
    vector<int> next_hop;
  };

  vector<RoutingTable> final_tables(N);
  vector<mutex> final_mutex(N);

  // Last activity timestamp (ms) for termination detection
  atomic<long long> last_update_ms(Clock::now().time_since_epoch() / chrono::milliseconds(1));
  atomic<bool> done_flag(false);

  // Helper: current time in ms
  auto now_ms = []() -> long long
  {
    return chrono::duration_cast<chrono::milliseconds>(Clock::now().time_since_epoch()).count();
  };

  // Node thread body
  vector<thread> threads;
  threads.reserve(N);

  for (int i = 0; i < N; ++i)
  {
    threads.emplace_back([i, &adj, &inqueues, &last_update_ms, &done_flag, &final_tables, &final_mutex, &now_ms]()
                         {
            // Local LSDB and seen seqnos
            unordered_map<int, LSP> lsdb;           // origin -> LSP
            unordered_map<int,int> seen_seqno;      // origin -> highest seqno seen

            // Local routing table
            vector<int> dist_local;
            vector<int> next_local;

            auto recompute_routing = [&]() {
                // Build global graph from LSDB (undirected) into adjacency map
                vector<vector<pair<int,int>>> graph;
                graph.assign(seen_seqno.size()? *max_element(seen_seqno.begin(), seen_seqno.end(),
                    [](auto &a, auto &b){ return a.first < b.first; }).first + 1 : 0, {});
                // But above is messy; simpler: graph size = N (we already know N via "adj" but can't access N directly)
                // We'll infer N from original adj size:
            };

            // We'll capture N this way:
            int Nloc = (int)adj.size();
            dist_local.assign(Nloc, INF);
            next_local.assign(Nloc, -1);

            // Helper to run Dijkstra on the graph reconstructed from LSDB entries
            auto run_dijkstra = [&](int self_node) {
                // Reconstruct graph of size Nloc and fill with INF
                vector<vector<pair<int,int>>> graph(Nloc);
                // For every stored LSP in lsdb, add its links
                for (auto &kv : lsdb) {
                    int origin = kv.first;
                    const LSP &l = kv.second;
                    for (auto &p : l.links) {
                        int nb = p.first, w = p.second;
                        if (origin >= 0 && origin < Nloc && nb >= 0 && nb < Nloc) {
                            graph[origin].push_back({nb,w});
                        }
                    }
                }
                // It might be that some nodes haven't been heard from yet; but adj info may help.
                // Also include original adjacency (to guard missing LSPs) by using local adjacency
                // (This ensures full connectivity if some LSPs are missing).
                for (int u = 0; u < Nloc; ++u) {
                    for (auto &p : adj[u]) {
                        int v = p.first, w = p.second;
                        graph[u].push_back({v,w});
                    }
                }

                // Dijkstra from self_node
                vector<int> dist(Nloc, INF);
                vector<int> prev(Nloc, -1);
                dist[self_node] = 0;
                using PI = pair<int,int>;
                priority_queue<PI, vector<PI>, greater<PI>> pq;
                pq.push({0, self_node});
                while (!pq.empty()) {
                    auto [d,u] = pq.top(); pq.pop();
                    if (d != dist[u]) continue;
                    for (auto &ed : graph[u]) {
                        int v = ed.first, w = ed.second;
                        if (dist[u] + w < dist[v]) {
                            dist[v] = dist[u] + w;
                            prev[v] = u;
                            pq.push({dist[v], v});
                        }
                    }
                }
                // Build next_hop: for each destination, follow prev back to immediate neighbor
                vector<int> next(Nloc, -1);
                for (int dest = 0; dest < Nloc; ++dest) {
                    if (dest == self_node) { next[dest] = self_node; continue; }
                    if (dist[dest] >= INF) continue;
                    // backtrack one step
                    int cur = dest;
                    int prev_node = prev[cur];
                    if (prev_node == -1) {
                        // unreachable
                        continue;
                    }
                    // walk back to find neighbor adjacent to self_node
                    while (prev_node != -1 && prev_node != self_node) {
                        cur = prev_node;
                        prev_node = prev[cur];
                    }
                    if (prev_node == -1) {
                        // direct neighbor?
                        // if prev[cur] == -1 and cur != self_node, maybe direct link existed; set next hop = cur
                        // else unreachable
                        if (prev[cur] == -1 && cur != self_node) next[dest] = cur;
                        else next[dest] = -1;
                    } else {
                        // prev_node == self_node, so cur is next hop
                        next[dest] = cur;
                    }
                }
                return pair<vector<int>, vector<int>>(dist, next);
            };

            // Originate initial LSP with seqno=1 (include local adjacency)
            LSP mylsp;
            mylsp.origin = i;
            mylsp.seqno = 1;
            mylsp.links = adj[i]; // send known neighbors (from parsed adjacency)
            // Store own LSP into LSDB and seen_seqno
            lsdb[i] = mylsp;
            seen_seqno[i] = 1;

            // Flood initial LSP to neighbors
            for (auto &p : adj[i]) {
                int nb = p.first;
                LSPMsg m{mylsp, i};
                inqueues[nb].push(m);
            }
            // Record activity
            last_update_ms.store(now_ms());

            // Immediately compute routing based on LSDB (currently only own LSP + adj)
            {
                auto [dtable, ntable] = run_dijkstra(i);
                dist_local = move(dtable);
                next_local = move(ntable);
                // snapshot
                {
                    lock_guard<mutex> lk(final_mutex[i]);
                    final_tables[i].dist = dist_local;
                    final_tables[i].next_hop = next_local;
                }
            }

            // Processing loop
            vector<LSPMsg> msgs;
            while (!done_flag.load(std::memory_order_relaxed)) {
                msgs.clear();
                bool got = inqueues[i].wait_pop_all(msgs, chrono::milliseconds(200));
                if (!got) continue;
                bool lsdb_changed = false;
                for (auto &mm : msgs) {
                    LSP &incoming = const_cast<LSP&>(mm.lsp); // mm.lsp is fine
                    int origin = incoming.origin;
                    int seq = incoming.seqno;
                    // Check seqno: if we haven't seen origin or this seq > seen, accept and forward
                    if (!seen_seqno.count(origin) || seq > seen_seqno[origin]) {
                        // Accept (store)
                        lsdb[origin] = incoming;
                        seen_seqno[origin] = seq;
                        lsdb_changed = true;
                        // Flood to neighbors except the one we heard from
                        for (auto &p : adj[i]) {
                            int nb = p.first;
                            if (nb == mm.from) continue; // don't send back to where it came from
                            LSPMsg out{incoming, i};
                            inqueues[nb].push(out);
                        }
                    }
                    // else ignore (old or duplicate LSP)
                }
                if (lsdb_changed) {
                    last_update_ms.store(now_ms());
                    // recompute routing table
                    auto [dtable, ntable] = run_dijkstra(i);
                    bool changed = false;
                    if (dtable.size() != dist_local.size()) changed = true;
                    else {
                        for (int k = 0; k < (int)dtable.size(); ++k)
                            if (dtable[k] != dist_local[k] || ntable[k] != next_local[k]) { changed = true; break; }
                    }
                    if (changed) {
                        dist_local = move(dtable);
                        next_local = move(ntable);
                        // snapshot for final printing
                        {
                            lock_guard<mutex> lk(final_mutex[i]);
                            final_tables[i].dist = dist_local;
                            final_tables[i].next_hop = next_local;
                        }
                        last_update_ms.store(now_ms());
                    }
                }
            } // end while

            // final snapshot on exit
            {
                lock_guard<mutex> lk(final_mutex[i]);
                final_tables[i].dist = dist_local;
                final_tables[i].next_hop = next_local;
            } });
  } // launched all nodes

  // Controller: wait until quiescent (no updates for QUIET_MS)
  const int QUIET_MS = 600;
  while (true)
  {
    this_thread::sleep_for(chrono::milliseconds(100));
    long long now = now_ms();
    long long last = last_update_ms.load();
    if (now - last > QUIET_MS)
      break;
  }

  // signal done and wake nodes
  done_flag.store(true);
  for (int i = 0; i < (int)inqueues.size(); ++i)
  {
    inqueues[i].cv.notify_all();
  }
  // join threads
  for (auto &t : threads)
    if (t.joinable())
      t.join();

  // Print final routing tables
  cout << "Final routing tables after Link-State convergence:\n\n";
  int Nout = (int)adj.size();
  for (int u = 0; u < Nout; ++u)
  {
    lock_guard<mutex> lk(final_mutex[u]);
    cout << "Node " << u << ":\n";
    cout << " dest\tcost\tnext_hop\n";
    auto &ft = final_tables[u];
    // handle uninitialized table size
    if (ft.dist.empty())
    {
      // initialize INF entries for completeness
      for (int d = 0; d < Nout; ++d)
      {
        cout << "  " << d << "\tINF\t-\n";
      }
    }
    else
    {
      for (int d = 0; d < Nout; ++d)
      {
        cout << "  " << d << "\t";
        if (d >= (int)ft.dist.size() || ft.dist[d] >= INF / 2)
          cout << "INF\t";
        else
          cout << ft.dist[d] << "\t";
        if (d >= (int)ft.next_hop.size() || ft.next_hop[d] == -1)
          cout << "-\n";
        else
          cout << ft.next_hop[d] << "\n";
      }
    }
    cout << "\n";
  }

  return 0;
}
