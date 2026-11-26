Problem: We are given currencies and some exchange rates between them. Try to find the best exchange rate between all currencies

Practical notes/observations:

- Ask whether edges are bidirectional; typically not, as there will be some spread in exchange rates so that a -> b -> a will be less than 1.
- We want to find the path with the largest product, which is better represented as the minimum sum of negative logs. The algorithm works either way, but there a few pros/cons for transforming:
  Pros:
  - Able to handle wider ranges where product would overflow
  - Easier to reason about and integrate with existing library impls
  - Faster, deterministic computation IF we convert to fixed-point integers (floating point results may change depending on order, and we no longer need epsilon)
    Cons:
  - Counterintuitively, is less accurate if we hit large numbers at some point in the path, as now we only have the mantissa to represent precision.
- Our solution must consider negative-weight cycles

Single-solution: Bellman-Ford

```cpp
// relax every edge v-1 times
v<double> d(n, 0.0);
d[s] = 1.0;
for(int i = 0; i < n-1; i++) {
  bool changed = false;
  for(auto [u, v, w] : e) {
    if(d[u] + w < d[v]) {
      d[v] = d[u] + w;
      changed = true;
    }
  }
  if(!changed) break;
}
if(d[t] == 0) {
  // not reachable
}
// Do one more relaxation, and any nodes reachable from the nodes we find do improve are exactly the ones with unbounded arbitrage
return exp(-d[t]); // convert from -log space to normal rate
```

All-pairs solution: Floyd-Warshall

```cpp
const double INF = INFINITY;  // true IEEE infinity; don't compile with -ffast-math
const double EPS = 1e-9;      // Important to use epsilon, otherwise we get increasingly imprecise answers

vector<vector<double>> d(n, vector<double>(n, INF));
// [i][j] -> on shortest path from i to j, store the next step after i
vector<vector<int>> next(n, vector<double>(n, -1));

for (int i = 0; i < n; i++) {
  d[i][i] = 0;
  next[i][i] = i;
}
for (auto [u, v, r] : quotes) {
  d[u][v] = min(d[u][v], -log(r));
  next[u][v] = v;
}



for (int k = 0; k < n; k++) {
  if (d[k][k] < -EPS) d[k][k] = -INF;  // profitable loop at k
  for (int i = 0; i < n; i++)
    for (int j = 0; j < n; j++)
      if (d[i][k] < INF && d[k][j] < INF) {  // avoids +inf + -inf = NaN
        double cand = d[i][k] + d[k][k] + d[k][j];
        if (cand < d[i][j] - EPS) {
          d[i][j] = cand;  // must beat by EPS: ties don't compound
          next[i][j] = k;  // just update whenever we improve.
        }
      }
}

// d[i][j] == INF  -> unreachable
// d[i][j] == -INF -> unbounded (arbitrage)
// otherwise       -> rate = exp(-d[i][j])

// Reconstructing best path:
vector<int> path = {s};
int it = s;
while(it != t) {
  it = next[it][t];
  path.push_back(it);
}

// Finding arbitrage cycle: store parent pointers, and anything that improves in round n, walk back parents
```
