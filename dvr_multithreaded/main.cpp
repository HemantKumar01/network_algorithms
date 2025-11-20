// g++ -std=c++17 -O2 -pthread dv_multithread.cpp -o dv_multithread
// ./dv_multithread
// # then paste input, e.g. the 5-node example:
// # 5
// # 1 2
// # 0 3
// # 0 4
// # 1
// # 2

#include <bits/stdc++.h>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
using namespace std;

const int INF = 1e9;
using Clock = chrono::steady_clock;

struct UpdateMsg
{
  int from;
  vector<int> dist; // distances from 'from' to all nodes
};

struct IncomingQueue
{
  deque<UpdateMsg> q;
  mutex m;
  condition_variable cv;
  void push(UpdateMsg &&msg)
  {
    {
      lock_guard<mutex> lk(m);
      q.emplace_back(std::move(msg));
    }
    cv.notify_one();
  }
  // wait for message with timeout; returns false if timed out and no messages
  bool wait_pop_all(vector<UpdateMsg> &out, chrono::milliseconds timeout)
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
      out.push_back(std::move(q.front()));
      q.pop_front();
    }
    return true;
  }
};

int main()
{
  ios::sync_with_stdio(false);
  cin.tie(nullptr);

  // --- Read input ---
  int N;
  if (!(cin >> N))
  {
    cerr << "Failed to read N\n";
    return 1;
  }
  string line;
  getline(cin, line); // consume endline

  vector<vector<int>> adj(N);
  for (int i = 0; i < N; ++i)
  {
    if (!getline(cin, line))
      line = "";
    // trim
    stringstream ss(line);
    int nb;
    while (ss >> nb)
    {
      if (nb >= 0 && nb < N)
        adj[i].push_back(nb);
    }
  }

  // Optional quick validation: ensure adjacency is symmetric (undirected)
  for (int u = 0; u < N; ++u)
  {
    for (int v : adj[u])
    {
      if (find(adj[v].begin(), adj[v].end(), u) == adj[v].end())
      {
        // add the reverse if missing
        adj[v].push_back(u);
      }
    }
  }

  // --- Shared structures ---
  vector<IncomingQueue> inqueues(N);

  // routing tables for printing at the end (protected by mutex)
  vector<vector<int>> final_dist(N, vector<int>(N, INF));
  vector<vector<int>> final_next(N, vector<int>(N, -1));
  vector<mutex> final_mutex(N);

  // per-node routing table state (local to node thread)
  struct NodeState
  {
    vector<int> dist;
    vector<int> next_hop;
  };

  vector<NodeState> nodeStates(N);

  // initialize nodes: distance to self = 0, to direct neighbors = 1
  for (int i = 0; i < N; ++i)
  {
    nodeStates[i].dist.assign(N, INF);
    nodeStates[i].next_hop.assign(N, -1);
    nodeStates[i].dist[i] = 0;
    nodeStates[i].next_hop[i] = i;
    for (int nb : adj[i])
    {
      // direct neighbor cost = 1
      if (nodeStates[i].dist[nb] > 1)
      {
        nodeStates[i].dist[nb] = 1;
        nodeStates[i].next_hop[nb] = nb;
      }
    }
    // also store initial into final_ copy for safety (will be rewritten after stabilization)
    {
      lock_guard<mutex> lk(final_mutex[i]);
      final_dist[i] = nodeStates[i].dist;
      final_next[i] = nodeStates[i].next_hop;
    }
  }

  atomic<long long> last_update_ms(Clock::now().time_since_epoch() / chrono::milliseconds(1));
  atomic<bool> done_flag(false);

  // Function to send current routing table of node 'u' to neighbors
  auto send_table = [&](int u)
  {
    UpdateMsg m;
    m.from = u;
    m.dist = nodeStates[u].dist;
    for (int nb : adj[u])
    {
      // push to neighbor's incoming queue
      inqueues[nb].push(std::move(m));
      // Note: move invalidates m.dist; we must recreate for each neighbor
      m.dist = nodeStates[u].dist; // copy back
    }
  };

  // Launch node threads
  vector<thread> threads;
  threads.reserve(N);
  for (int i = 0; i < N; ++i)
  {
    threads.emplace_back([i, &adj, &inqueues, &nodeStates, &last_update_ms, &done_flag, &final_dist, &final_next, &final_mutex, &send_table]()
                         {
            // Each node: process incoming updates and update its own routing table
            // Initially, send own table to neighbors (bootstrapping)
            {
                UpdateMsg init;
                init.from = i;
                init.dist = nodeStates[i].dist;
                for (int nb : adj[i]) {
                    inqueues[nb].push(UpdateMsg{init.from, init.dist});
                }
            }

            // Work loop
            vector<UpdateMsg> msgs;
            while (!done_flag.load(std::memory_order_relaxed)) {
                msgs.clear();
                bool received = inqueues[i].wait_pop_all(msgs, chrono::milliseconds(200));
                if (!received) {
                    // timed out, check done_flag and continue
                    continue;
                }
                bool changed = false;
                for (auto &um : msgs) {
                    int neighbor = um.from;
                    if (neighbor < 0 || neighbor >= (int)nodeStates.size()) continue;
                    int cost_to_neighbor = nodeStates[i].dist[neighbor];
                    // If we don't have a route to neighbor, but neighbor is directly adjacent
                    // In this implementation direct neighbors already have cost 1 set; this check is just safety
                    if (cost_to_neighbor == INF) {
                        // neighbor is directly connected, cost 1
                        if (find(adj[i].begin(), adj[i].end(), neighbor) != adj[i].end())
                            cost_to_neighbor = 1;
                        else
                            continue; // ignore update from non-adjacent (should not happen)
                    }
                    // For each destination d, see if route via neighbor improves
                    for (int d = 0; d < (int)um.dist.size(); ++d) {
                        if (um.dist[d] == INF) continue;
                        int via_cost = cost_to_neighbor + um.dist[d];
                        if (via_cost < nodeStates[i].dist[d]) {
                            nodeStates[i].dist[d] = via_cost;
                            // set next hop: if neighbor is a direct neighbor, next hop is neighbor
                            if (nodeStates[i].next_hop[d] == -1 || nodeStates[i].next_hop[d] != neighbor) {
                                // If dest is neighbor itself, next hop is neighbor. Otherwise, next hop is neighbor
                                nodeStates[i].next_hop[d] = neighbor;
                            }
                            changed = true;
                        }
                    }
                } // processed all messages

                if (changed) {
                    // update global timestamp
                    long long now = chrono::duration_cast<chrono::milliseconds>(Clock::now().time_since_epoch()).count();
                    last_update_ms.store(now, std::memory_order_relaxed);

                    // push updated routing table to neighbors
                    UpdateMsg msg;
                    msg.from = i;
                    msg.dist = nodeStates[i].dist;
                    for (int nb : adj[i]) {
                        inqueues[nb].push(UpdateMsg{msg.from, msg.dist});
                    }

                    // also snapshot the latest table to final storage
                    {
                        lock_guard<mutex> lk(final_mutex[i]);
                        final_dist[i] = nodeStates[i].dist;
                        final_next[i] = nodeStates[i].next_hop;
                    }
                }
            } // while not done

            // before exiting, snapshot final table
            {
                lock_guard<mutex> lk(final_mutex[i]);
                final_dist[i] = nodeStates[i].dist;
                final_next[i] = nodeStates[i].next_hop;
            } });
  }

  // Controller: wait until network is quiescent (no updates for some inactivity period)
  const int QUIET_MS = 600; // if no updates for 600 ms, assume converged
  while (true)
  {
    this_thread::sleep_for(chrono::milliseconds(100));
    long long now = chrono::duration_cast<chrono::milliseconds>(Clock::now().time_since_epoch()).count();
    long long last = last_update_ms.load();
    if (now - last > QUIET_MS)
      break;
  }

  // signal done and wake up all node threads
  done_flag.store(true);
  for (int i = 0; i < N; ++i)
  {
    // notify each queue to wake up the thread if it's waiting
    inqueues[i].cv.notify_all();
  }

  // join threads
  for (auto &t : threads)
    if (t.joinable())
      t.join();

  // --- Print final routing tables ---
  cout << "Final routing tables after distance-vector convergence:\n\n";
  for (int u = 0; u < N; ++u)
  {
    lock_guard<mutex> lk(final_mutex[u]);
    cout << "Node " << u << ":\n";
    cout << " dest\tcost\tnext_hop\n";
    for (int d = 0; d < N; ++d)
    {
      cout << "  " << d << "\t";
      if (final_dist[u][d] >= INF / 2)
        cout << "INF\t";
      else
        cout << final_dist[u][d] << "\t";
      if (final_next[u][d] == -1)
        cout << "-\n";
      else
        cout << final_next[u][d] << "\n";
    }
    cout << "\n";
  }

  return 0;
}
