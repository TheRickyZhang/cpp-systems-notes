

# Statement
Implement a set class that supports insert, erase, and get random element in O(1) average time:

Sampling requires random access, so we must use an array somewhere.
So we basically want a set, but also have an array with the values as well; that is similar idea to the sparse set, but backed by a map because the values are unbounded.

We can just use the set as our source of truth for prescence.

```cpp
#include <random>
#include <unordered_map>
#include <vector>

std::mt19937 gen(random_device{}());

struct RandomizedSet { 
  unordered_map<int, int> pos;
  vector<int> dense;

  void insert(int x) {
    if(contains(x)) return;
    pos[x] = dense.size();
    dense.push_back(x);
  }

  void erase(int x) {
    if(!contains(x)) return;
    int i = pos[x];
    pos.erase(x);
    if(i != dense.size() - 1) {
      pos[dense.back()] = i;
      swap(dense[i], dense.back());
    }
    dense.pop_back();
  }

  bool contains(int x) {
    return pos.contains(x);
  }

  int getRand() {
    return dense[uniform_int_distribution<size_t>{0, dense.size() - 1}(gen)];
  }

};
```


