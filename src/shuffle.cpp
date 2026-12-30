// shuffle.cpp — v2.83 (MamaPeach, for Jim): the shuffle cycle. See shuffle.h
// and Notes/Plans/PLAN_LECTURE_ALEATOIRE.md (sections 3.1 to 3.3).
//
// A track is identified by its index in the copy of the list the state was
// built on (`snap`); two copies of one file are two tracks. When the list is
// edited in place, Sync() maps the old indices onto the new list (common
// prefix and suffix, then the changed middle matched path by path, in order),
// so removed tracks leave the state, added ones go to a random place among
// the tracks not heard yet, and a move changes nothing but the indices.
#include "mediaaccess/shuffle.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <deque>
#include <random>
#include <sstream>
#include <unordered_map>

namespace mediaaccess {
namespace shuffle {
namespace {

enum class Origin { None, Loader, EndOfCycle };

struct State {
    bool synced = false;
    List snap;                  // the list the indices below refer to
    std::vector<int> history;   // heard in this cycle, in the order heard
    int cursor = -1;            // current track's place in history
    std::vector<int> upcoming;  // not heard yet, front first
    std::vector<int> nextCycle; // prepared for Repeat all (empty = none)
    std::vector<int> skipped;   // could not be read in this cycle
    bool ended = false;         // cycle over, playback stopped (repeat off)
    bool currentGone = false;   // current track removed while playing
    Origin stagedOrigin = Origin::None;
    std::vector<int> staged;    // a new cycle waiting for its confirmation
};

State s;
std::mt19937_64 g_rng;
bool g_seeded = false;

std::mt19937_64& Rng() {
    if (!g_seeded) {
        std::random_device rd;
        LARGE_INTEGER qpc{};
        QueryPerformanceCounter(&qpc);
        const uint64_t c = static_cast<uint64_t>(qpc.QuadPart);
        const uint32_t pid = GetCurrentProcessId();
        const unsigned r0 = rd(), r1 = rd(), r2 = rd(), r3 = rd();
        std::seed_seq seq{r0, r1, r2, r3, static_cast<unsigned>(c),
                          static_cast<unsigned>(c >> 32), static_cast<unsigned>(pid)};
        g_rng.seed(seq);
        g_seeded = true;
    }
    return g_rng;
}

int RandomIn(int lo, int hi) {  // inclusive
    std::uniform_int_distribution<int> d(lo, hi);
    return d(Rng());
}

void DropStaged() { s.stagedOrigin = Origin::None; s.staged.clear(); }
bool LoaderStaged() { return s.stagedOrigin == Origin::Loader && !s.staged.empty(); }

void EraseValue(std::vector<int>& v, int x) {
    auto it = std::find(v.begin(), v.end(), x);
    if (it != v.end()) v.erase(it);
}

int Find(const std::vector<int>& v, int x) {
    auto it = std::find(v.begin(), v.end(), x);
    return it == v.end() ? -1 : static_cast<int>(it - v.begin());
}

// All tracks but `avoid`, shuffled; `avoid` (if valid) is put after the first
// place when there are at least two tracks, so a new cycle never starts with
// the song that just played.
std::vector<int> MakeCycle(int n, int avoid) {
    std::vector<int> order;
    order.reserve(n);
    for (int i = 0; i < n; ++i) order.push_back(i);
    std::shuffle(order.begin(), order.end(), Rng());
    if (n >= 2 && avoid >= 0 && order[0] == avoid) {
        std::swap(order[0], order[RandomIn(1, n - 1)]);
    }
    return order;
}

// `order` (a full new cycle, its first track playing) becomes the cycle.
void AdoptOrder(std::vector<int> order) {
    const int n = static_cast<int>(s.snap.size());
    std::vector<char> in(n, 0);
    for (int x : order) in[x] = 1;
    s.skipped.clear();
    for (int i = 0; i < n; ++i) if (!in[i]) s.skipped.push_back(i);
    s.history.assign(1, order[0]);
    s.upcoming.assign(order.begin() + 1, order.end());
    s.cursor = 0;
    s.nextCycle.clear();
    DropStaged();
}

void SwapIdentity(int a, int b) {
    auto fix = [&](std::vector<int>& v) {
        for (int& x : v) { if (x == a) x = b; else if (x == b) x = a; }
    };
    fix(s.history); fix(s.upcoming); fix(s.nextCycle); fix(s.skipped); fix(s.staged);
}

void Reconcile(const List& list, int current) {
    const List& old = s.snap;
    const int n = static_cast<int>(old.size());
    const int m = static_cast<int>(list.size());
    int p = 0;
    while (p < n && p < m && old[p] == list[p]) ++p;
    int q = 0;
    while (q < n - p && q < m - p && old[n - 1 - q] == list[m - 1 - q]) ++q;

    std::vector<int> map(n, -1);
    std::vector<char> claimed(m, 0);
    for (int i = 0; i < p; ++i) { map[i] = i; claimed[i] = 1; }
    for (int i = n - q; i < n; ++i) { map[i] = i - n + m; claimed[i - n + m] = 1; }
    std::unordered_map<std::wstring, std::deque<int>> pool;
    for (int j = p; j < m - q; ++j) pool[list[j]].push_back(j);
    for (int i = p; i < n - q; ++i) {
        auto it = pool.find(old[i]);
        if (it != pool.end() && !it->second.empty()) {
            map[i] = it->second.front();
            claimed[map[i]] = 1;
            it->second.pop_front();
        }
    }

    auto remap = [&](std::vector<int>& v) {
        std::vector<int> out;
        out.reserve(v.size());
        for (int x : v) if (x >= 0 && x < n && map[x] >= 0) out.push_back(map[x]);
        v.swap(out);
    };

    // history and the cursor: the cursor goes to the last surviving entry at
    // or before it; if the current track itself is gone, it recedes one place
    // and `currentGone` says so (Next then gives what followed it).
    {
        std::vector<int> out;
        int kept = 0;
        for (int k = 0; k < static_cast<int>(s.history.size()); ++k) {
            const int y = map[s.history[k]];
            if (y >= 0) { out.push_back(y); if (k <= s.cursor) ++kept; }
            else if (k == s.cursor && !s.currentGone) s.currentGone = true;
        }
        s.history.swap(out);
        s.cursor = kept - 1;
        if (s.history.empty()) s.cursor = -1;
    }
    remap(s.upcoming);
    remap(s.skipped);
    remap(s.nextCycle);
    if (s.stagedOrigin == Origin::EndOfCycle) DropStaged();  // any edit drops it
    if (s.stagedOrigin == Origin::Loader) {
        remap(s.staged);      // its first gone: the next one becomes first
        if (s.staged.empty()) DropStaged();
    }

    // Added tracks: a random place among those not heard yet (and in the
    // prepared cycles, never in first place).
    for (int j = 0; j < m; ++j) {
        if (claimed[j]) continue;
        if (LoaderStaged()) {
            s.staged.insert(s.staged.begin() + RandomIn(1, static_cast<int>(s.staged.size())), j);
            continue;
        }
        s.upcoming.insert(s.upcoming.begin() + RandomIn(0, static_cast<int>(s.upcoming.size())), j);
        if (!s.nextCycle.empty())
            s.nextCycle.insert(s.nextCycle.begin() + RandomIn(1, static_cast<int>(s.nextCycle.size())), j);
    }
    s.snap = list;

    // Copies of one file are interchangeable only here: if the copy the state
    // calls current is not the one the player plays, swap the two.
    if (!s.currentGone && s.cursor >= 0 && current >= 0 && current < m &&
        s.history[s.cursor] != current && list[s.history[s.cursor]] == list[current]) {
        SwapIdentity(s.history[s.cursor], current);
    }
}

void Anchor(int current) {
    const int m = static_cast<int>(s.snap.size());
    if (s.stagedOrigin != Origin::None || s.cursor != -1 || !s.history.empty() ||
        s.currentGone || current < 0 || current >= m) return;
    EraseValue(s.upcoming, current);
    EraseValue(s.skipped, current);
    s.history.assign(1, current);
    s.cursor = 0;
}

void Sync(const List& list, int current) {
    if (!s.synced) {
        StartFrom(list, current);
        return;
    }
    if (list.size() != s.snap.size() || list != s.snap) Reconcile(list, current);
    Anchor(current);
}

void AfterCommit() {
    s.currentGone = false;
    s.ended = false;
    if (s.stagedOrigin == Origin::EndOfCycle) DropStaged();
}

// The general case: X plays now, out of the expected order.
void CommitGeneral(int x) {
    EraseValue(s.upcoming, x);
    EraseValue(s.skipped, x);
    int pos = Find(s.history, x);
    if (pos >= 0) {
        s.history.erase(s.history.begin() + pos);
        if (pos < s.cursor || (pos == s.cursor && s.currentGone)) --s.cursor;
    }
    // Tracks after the cursor (we had gone back) move up just before the
    // track we were on: they stay heard, and Previous comes back to it.
    if (s.cursor + 1 < static_cast<int>(s.history.size())) {
        std::vector<int> tail(s.history.begin() + (s.cursor + 1), s.history.end());
        s.history.erase(s.history.begin() + (s.cursor + 1), s.history.end());
        const int at = s.cursor < 0 ? 0 : s.cursor;
        s.history.insert(s.history.begin() + at, tail.begin(), tail.end());
    }
    s.history.push_back(x);
    s.cursor = static_cast<int>(s.history.size()) - 1;
    s.nextCycle.clear();
}

}  // namespace

void SeedForTests(unsigned long long seed) {
    g_rng.seed(seed);
    g_seeded = true;
}

void Reset() { s = State(); }

void StartFrom(const List& list, int current) {
    s = State();
    s.synced = true;
    s.snap = list;
    const int n = static_cast<int>(list.size());
    if (current >= 0 && current < n) {
        std::vector<int> order = MakeCycle(n, -1);
        EraseValue(order, current);
        s.history.assign(1, current);
        s.cursor = 0;
        s.upcoming = order;
    } else {
        s.upcoming = MakeCycle(n, -1);
    }
}

int NewList(const List& list) {
    s = State();
    s.synced = true;
    s.snap = list;
    s.staged = MakeCycle(static_cast<int>(list.size()), -1);
    if (s.staged.empty()) return -1;
    s.stagedOrigin = Origin::Loader;
    return s.staged[0];
}

int NewListFrom(const List& list, int first) {
    const int n = static_cast<int>(list.size());
    if (first < 0 || first >= n) return NewList(list);
    NewList(list);
    EraseValue(s.staged, first);
    s.staged.insert(s.staged.begin(), first);
    return first;
}

int NewListFromGroup(const List& list, int first, int count) {
    const int n = static_cast<int>(list.size());
    if (first < 0 || first >= n || count <= 0) return NewList(list);
    const int last = std::min(n, first + count);
    s = State();
    s.synced = true;
    s.snap = list;
    std::vector<int> group, rest;
    for (int i = 0; i < n; ++i) ((i >= first && i < last) ? group : rest).push_back(i);
    std::shuffle(group.begin(), group.end(), Rng());
    std::shuffle(rest.begin(), rest.end(), Rng());
    s.staged = group;
    s.staged.insert(s.staged.end(), rest.begin(), rest.end());
    s.stagedOrigin = Origin::Loader;
    return s.staged[0];
}

int PeekNext(const List& list, int current, bool repeatAll) {
    Sync(list, current);
    if (LoaderStaged()) return s.staged[0];                                   // 1
    if (s.stagedOrigin == Origin::EndOfCycle && s.ended && !s.staged.empty())  // 2
        return s.staged[0];
    if (s.cursor + 1 < static_cast<int>(s.history.size()))                     // 3
        return s.history[s.cursor + 1];
    if (!s.upcoming.empty()) return s.upcoming[0];                             // 4
    const int n = static_cast<int>(s.snap.size());
    if (n == 0) return -1;
    const int last = (!s.currentGone && s.cursor >= 0) ? s.history[s.cursor] : -1;
    if (repeatAll) {                                                           // 5
        if (s.nextCycle.empty()) s.nextCycle = MakeCycle(n, last);
        return s.nextCycle.empty() ? -1 : s.nextCycle[0];
    }
    if (s.ended && s.cursor == static_cast<int>(s.history.size()) - 1) {       // 6
        if (s.stagedOrigin != Origin::EndOfCycle || s.staged.empty()) {
            s.staged = MakeCycle(n, last);
            s.stagedOrigin = Origin::EndOfCycle;
        }
        return s.staged[0];
    }
    return -1;
}

int PeekPrev(const List& list, int current) {
    Sync(list, current);
    if (LoaderStaged()) return -1;
    if (s.currentGone) return s.cursor >= 0 ? s.history[s.cursor] : -1;
    return s.cursor >= 1 ? s.history[s.cursor - 1] : -1;
}

int PeekStep(const List& list, int current, int n, bool repeatAll) {
    Sync(list, current);
    if (n == 0) return -1;
    if (LoaderStaged()) return n > 0 ? s.staged[0] : -1;
    if (n < 0) {
        const int k = -n;
        int t;
        if (s.currentGone) {
            if (s.cursor < 0) return -1;
            t = s.cursor - (k - 1);
        } else {
            if (s.cursor <= 0) return -1;
            t = s.cursor - k;
        }
        if (t < 0) t = 0;
        return s.history[t];
    }
    std::vector<int> seq;
    for (int k = s.cursor + 1; k < static_cast<int>(s.history.size()); ++k) seq.push_back(s.history[k]);
    seq.insert(seq.end(), s.upcoming.begin(), s.upcoming.end());
    if (repeatAll && static_cast<int>(seq.size()) < n) {
        if (s.nextCycle.empty() && s.upcoming.empty() && !s.snap.empty()) {
            const int last = (!s.currentGone && s.cursor >= 0) ? s.history[s.cursor] : -1;
            s.nextCycle = MakeCycle(static_cast<int>(s.snap.size()), last);
        }
        if (s.upcoming.empty()) seq.insert(seq.end(), s.nextCycle.begin(), s.nextCycle.end());
    }
    if (seq.empty()) return -1;
    return seq[std::min<size_t>(static_cast<size_t>(n), seq.size()) - 1];
}

bool AtEdge(const List& list, int current, bool forward, bool repeatAll) {
    return forward ? PeekNext(list, current, repeatAll) < 0 : PeekPrev(list, current) < 0;
}

void Commit(const List& list, int x, Intent intent) {
    Sync(list, -1);  // no re-anchoring on the confirmed index: commits are exact
    const int n = static_cast<int>(s.snap.size());
    if (x < 0 || x >= n) return;
    const int hsize = static_cast<int>(s.history.size());
    const bool atEnd = s.cursor == hsize - 1;

    // 1. Adopt the prepared cycle.
    if (LoaderStaged()) {
        EraseValue(s.staged, x);
        EraseValue(s.skipped, x);
        std::vector<int> order = s.staged;
        order.insert(order.begin(), x);
        AdoptOrder(order);  // skipped stays: the complement of the cycle
        AfterCommit();
        return;
    }
    if (s.stagedOrigin == Origin::EndOfCycle && !s.staged.empty() && s.staged[0] == x &&
        (intent == Intent::Next || intent == Intent::NewList)) {
        AdoptOrder(s.staged);
        AfterCommit();
        return;
    }
    // 2. A choice after the end of the cycle starts a new cycle with it.
    if (intent == Intent::Choice && s.ended && atEnd) {
        std::vector<int> order = MakeCycle(n, -1);
        EraseValue(order, x);
        order.insert(order.begin(), x);
        AdoptOrder(order);
        AfterCommit();
        return;
    }
    // 3. Nothing changes: x is exactly the track the state is on.
    if (s.cursor >= 0 && s.cursor < hsize && s.history[s.cursor] == x) {
        AfterCommit();
        return;
    }
    // 4. The expected answer for the intent.
    const int hpos = Find(s.history, x);
    switch (intent) {
    case Intent::Next:
        if (s.cursor + 1 < hsize && s.history[s.cursor + 1] == x) {
            ++s.cursor;
            AfterCommit();
            return;
        }
        if (atEnd && !s.upcoming.empty() && s.upcoming[0] == x) {
            s.upcoming.erase(s.upcoming.begin());
            s.history.push_back(x);
            s.cursor = static_cast<int>(s.history.size()) - 1;
            AfterCommit();
            return;
        }
        // The join (Repeat all): tracks added since nextCycle was prepared are
        // in it too, so adopting it loses nothing.
        if (atEnd && !s.nextCycle.empty() && s.nextCycle[0] == x) {
            AdoptOrder(s.nextCycle);
            AfterCommit();
            return;
        }
        break;
    case Intent::Prev:
        if (hpos >= 0 && hpos < s.cursor) {
            s.cursor = hpos;
            s.nextCycle.clear();
            AfterCommit();
            return;
        }
        break;
    case Intent::Step:
        if (hpos >= 0) {
            s.cursor = hpos;
            s.nextCycle.clear();
            AfterCommit();
            return;
        }
        {
            const int upos = Find(s.upcoming, x);
            if (upos >= 0) {
                s.history.insert(s.history.end(), s.upcoming.begin(), s.upcoming.begin() + upos + 1);
                s.upcoming.erase(s.upcoming.begin(), s.upcoming.begin() + upos + 1);
                s.cursor = static_cast<int>(s.history.size()) - 1;
                s.nextCycle.clear();
                AfterCommit();
                return;
            }
            const int npos = Find(s.nextCycle, x);
            if (npos >= 0 && s.upcoming.empty()) {
                std::vector<int> order = s.nextCycle;
                AdoptOrder(order);
                // the skipped part of the new cycle counts as heard
                s.history.assign(order.begin(), order.begin() + npos + 1);
                s.upcoming.assign(order.begin() + npos + 1, order.end());
                s.cursor = npos;
                AfterCommit();
                return;
            }
        }
        break;
    default:
        break;
    }
    // 5. The general case.
    CommitGeneral(x);
    AfterCommit();
}

void MarkUnplayable(const List& list, int x) {
    Sync(list, -1);
    const int n = static_cast<int>(s.snap.size());
    if (x < 0 || x >= n) return;
    if (s.stagedOrigin != Origin::None) {
        EraseValue(s.staged, x);
        if (s.staged.empty()) DropStaged();
    }
    EraseValue(s.upcoming, x);
    const int pos = Find(s.history, x);
    if (pos >= 0) {
        s.history.erase(s.history.begin() + pos);
        if (pos < s.cursor) {
            --s.cursor;
        } else if (pos == s.cursor) {  // the track the state was on
            --s.cursor;
            s.currentGone = true;
        }
    }
    EraseValue(s.nextCycle, x);
    if (Find(s.skipped, x) < 0) s.skipped.push_back(x);
}

void MarkEnded() { s.ended = true; }
bool Ended() { return s.ended; }
bool HasStaged() { return s.stagedOrigin != Origin::None && !s.staged.empty(); }

std::wstring Save(const List& list) {
    if (!s.synced) return L"";
    Sync(list, -1);
    if (LoaderStaged() || s.currentGone || s.cursor < 0) return L"";
    std::wostringstream o;
    auto put = [&](const std::vector<int>& v) {
        for (size_t i = 0; i < v.size(); ++i) { if (i) o << L','; o << v[i]; }
    };
    o << L"1|" << s.snap.size() << L'|' << s.cursor << L'|' << (s.ended ? 1 : 0) << L'|';
    put(s.history); o << L'|';
    put(s.upcoming); o << L'|';
    put(s.skipped);
    return o.str();
}

namespace {
bool ParseInt(const std::wstring& t, long long& out) {
    if (t.empty() || t.size() > 9) return false;
    long long v = 0;
    for (wchar_t c : t) { if (c < L'0' || c > L'9') return false; v = v * 10 + (c - L'0'); }
    out = v;
    return true;
}
bool ParseList(const std::wstring& t, int n, std::vector<int>& out) {
    out.clear();
    if (t.empty()) return true;
    size_t start = 0;
    while (true) {
        const size_t comma = t.find(L',', start);
        long long v;
        if (!ParseInt(t.substr(start, comma == std::wstring::npos ? std::wstring::npos : comma - start), v)) return false;
        if (v >= n) return false;
        out.push_back(static_cast<int>(v));
        if (comma == std::wstring::npos) break;
        start = comma + 1;
    }
    return true;
}
}  // namespace

bool Load(const List& list, int current, const std::wstring& data) {
    std::vector<std::wstring> f;
    size_t start = 0;
    while (true) {
        const size_t bar = data.find(L'|', start);
        f.push_back(data.substr(start, bar == std::wstring::npos ? std::wstring::npos : bar - start));
        if (bar == std::wstring::npos) break;
        start = bar + 1;
    }
    const int n = static_cast<int>(list.size());
    long long count = 0, cursor = 0, ended = 0;
    std::vector<int> h, u, sk;
    bool ok = f.size() == 7 && f[0] == L"1" && ParseInt(f[1], count) && count == n &&
              ParseInt(f[2], cursor) && ParseInt(f[3], ended) && ended <= 1 &&
              ParseList(f[4], n, h) && ParseList(f[5], n, u) && ParseList(f[6], n, sk) &&
              cursor < static_cast<long long>(h.size()) && current >= 0 && current < n &&
              h[static_cast<size_t>(cursor)] == current;
    if (ok) {
        std::vector<char> seen(n, 0);
        int total = 0;
        for (const auto* v : {&h, &u, &sk})
            for (int x : *v) { if (seen[x]) ok = false; seen[x] = 1; ++total; }
        if (total != n) ok = false;
    }
    if (!ok) {
        StartFrom(list, current);
        return false;
    }
    s = State();
    s.synced = true;
    s.snap = list;
    s.history = h;
    s.upcoming = u;
    s.skipped = sk;
    s.cursor = static_cast<int>(cursor);
    s.ended = ended == 1;
    return true;
}

bool CheckInvariant(const List& list, std::string* why) {
    auto fail = [&](const char* w) { if (why) *why = w; return false; };
    if (!s.synced) return true;
    if (list != s.snap) return fail("list differs from snapshot (call a function first)");
    const int n = static_cast<int>(list.size());
    auto exact = [&](std::initializer_list<const std::vector<int>*> parts) {
        std::vector<char> seen(n, 0);
        int total = 0;
        for (const auto* v : parts)
            for (int x : *v) {
                if (x < 0 || x >= n || seen[x]) return false;
                seen[x] = 1;
                ++total;
            }
        return total == n;
    };
    auto covers = [&](const std::vector<int>& v) {  // no duplicate, v + skipped covers all
        std::vector<char> seen(n, 0);
        for (int x : v) { if (x < 0 || x >= n || seen[x]) return false; seen[x] = 1; }
        for (int x : s.skipped) seen[x] = 1;
        for (char c : seen) if (!c) return false;
        return true;
    };
    if (LoaderStaged()) {
        if (!s.history.empty() || !s.upcoming.empty() || s.cursor != -1) return fail("main state not empty under a loader cycle");
        if (!exact({&s.staged, &s.skipped})) return fail("staged + skipped is not the list");
        return true;
    }
    if (!exact({&s.history, &s.upcoming, &s.skipped})) return fail("history + upcoming + skipped is not the list");
    if (s.cursor < -1 || s.cursor >= static_cast<int>(s.history.size())) return fail("cursor out of bounds");
    if (s.cursor == -1 && !s.currentGone && !s.history.empty()) return fail("cursor -1 with history");
    if (!s.nextCycle.empty() && !covers(s.nextCycle)) return fail("nextCycle is not a cycle");
    if (s.stagedOrigin == Origin::EndOfCycle && !covers(s.staged)) return fail("end-of-cycle staged is not a cycle");
    return true;
}

}  // namespace shuffle
}  // namespace mediaaccess
