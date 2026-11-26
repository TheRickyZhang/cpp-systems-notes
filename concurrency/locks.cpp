// Usage of the RAII lock wrappers; see locks.md.
#include <condition_variable>
#include <map>
#include <mutex>
#include <queue>
#include <shared_mutex>
#include <thread>

std::mutex m;
std::condition_variable cv;
std::queue<int> jobs;

// scoped_lock: hold for the whole scope, nothing else
void push(int job) {
    {
        std::scoped_lock lk(m);
        jobs.push(job);
    }
    cv.notify_one();
}

// scoped_lock, several mutexes: no deadlock even if another thread locks them in the opposite order
struct Account {
    std::mutex m;
    int bal = 0;
};

void transfer(Account& a, Account& b, int amt) {
    std::scoped_lock lk(a.m, b.m);
    a.bal -= amt;
    b.bal += amt;
}

void run(int) {}

// unique_lock: required by condition_variable, then unlock early so slow work runs unlocked
void consume() {
    std::unique_lock lk(m);
    cv.wait(lk, [] { return !jobs.empty(); });   // unlocks while asleep, relocks on wake
    int job = jobs.front();
    jobs.pop();
    lk.unlock();   // owns = false, so the destructor won't unlock again
    run(job);
}

// unique_lock: try once without blocking
bool try_push(int job) {
    std::unique_lock lk(m, std::try_to_lock);
    if (!lk.owns_lock()) return false;
    jobs.push(job);
    return true;
}

// shared_mutex: many readers or one writer
std::shared_mutex sm;
std::map<int, int> table;

int get(int k) {
    std::shared_lock lk(sm);   // lock_shared(): runs alongside other readers
    auto it = table.find(k);
    return it == table.end() ? -1 : it->second;
}

void set(int k, int v) {
    std::unique_lock lk(sm);   // lock(): waits for every reader and writer to leave
    table[k] = v;
}

int main() {
    std::jthread consumer(consume);
    push(1);
    try_push(2);

    Account a, b;
    std::jthread t1([&] { transfer(a, b, 10); });
    std::jthread t2([&] { transfer(b, a, 5); });

    set(1, 42);
    return get(1) == 42 ? 0 : 1;
}
