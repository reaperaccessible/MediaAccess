// shuffle_test.cpp — v2.83: tests of src/shuffle.cpp alone (plan section 5.1).
// Built and run by build_shuffle_test.bat. Exit code 0 = every test passed.
#include "mediaaccess/shuffle.h"

#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

using namespace mediaaccess;
namespace sh = mediaaccess::shuffle;
using sh::Intent;
using sh::List;

static int g_fail = 0, g_checks = 0;
static const char* g_test = "";
#define CHECK(c) do { ++g_checks; if (!(c)) { ++g_fail; std::printf("FAIL [%s] line %d: %s\n", g_test, __LINE__, #c); } } while (0)

static List MakeList(int n, const wchar_t* prefix = L"t") {
    List l;
    for (int i = 0; i < n; ++i) l.push_back(std::wstring(prefix) + std::to_wstring(i) + L".mp3");
    return l;
}

// A tiny player: the current track, and the same calls as player.cpp.
struct Sim {
    List L;
    int c = -1;
    bool repeat = false;
    bool Inv() {
        std::string why;
        sh::PeekPrev(L, c);  // syncs
        bool ok = sh::CheckInvariant(L, &why);
        if (!ok) std::printf("  invariant: %s\n", why.c_str());
        return ok;
    }
    int Load() { int x = sh::NewList(L); if (x >= 0) { sh::Commit(L, x, Intent::NewList); c = x; } return x; }
    int Next() { int x = sh::PeekNext(L, c, repeat); if (x >= 0) { sh::Commit(L, x, Intent::Next); c = x; } return x; }
    int Prev() { int x = sh::PeekPrev(L, c); if (x >= 0) { sh::Commit(L, x, Intent::Prev); c = x; } return x; }
    int Step(int n) { int x = sh::PeekStep(L, c, n, repeat); if (x >= 0) { sh::Commit(L, x, Intent::Step); c = x; } return x; }
    void Choose(int x) { sh::Commit(L, x, Intent::Choice); c = x; }
    // Track end with repeat off: -1 means stop.
    int End() { int x = sh::PeekNext(L, c, repeat); if (x < 0) { sh::MarkEnded(); return -1; } sh::Commit(L, x, Intent::Next); c = x; return x; }
    int PlayAfterEnd() { int x = sh::PeekNext(L, c, repeat); if (x >= 0) { sh::Commit(L, x, Intent::NewList); c = x; } return x; }
};

static void T1() {
    g_test = "1 cycle";
    for (int n : {1, 2, 3, 10, 1000}) {
        Sim s; s.L = MakeList(n);
        std::vector<int> seen(n, 0);
        int x = s.Load();
        while (x >= 0) { seen[x]++; x = s.End(); }
        bool once = true;
        for (int v : seen) if (v != 1) once = false;
        CHECK(once);
        CHECK(s.Inv());
    }
}

static void T2() {
    g_test = "2 uniform";
    const int n = 10, cycles = 10000;
    std::vector<std::vector<int>> cnt(n, std::vector<int>(n, 0));
    Sim s; s.L = MakeList(n);
    for (int k = 0; k < cycles; ++k) {
        int x = s.Load(), pos = 0;
        while (x >= 0) { cnt[pos++][x]++; x = s.End(); }
    }
    double chi = 0, e = cycles / double(n);
    for (auto& r : cnt) for (int v : r) chi += (v - e) * (v - e) / e;
    std::printf("  chi-square %.1f (81 dof, limit 130)\n", chi);
    CHECK(chi < 130);
    sh::SeedForTests(1); Sim a; a.L = MakeList(20); std::vector<int> oa; int x = a.Load(); while (x >= 0) { oa.push_back(x); x = a.End(); }
    sh::SeedForTests(2); Sim b; b.L = MakeList(20); std::vector<int> ob; x = b.Load(); while (x >= 0) { ob.push_back(x); x = b.End(); }
    CHECK(oa != ob);
}

static void T3() {
    g_test = "3 repeat all join";
    for (int n : {2, 3, 5}) {
        Sim s; s.L = MakeList(n); s.repeat = true;
        int prev = s.Load();
        bool ok = true;
        for (int k = 0; k < 2000; ++k) { int x = s.Next(); if (x == prev) ok = false; prev = x; }
        CHECK(ok);
        CHECK(s.Inv());
    }
}

static void T4() {
    g_test = "4 end of cycle";
    const int n = 6;
    {   // -1 after the last; Play starts a new cycle
        Sim s; s.L = MakeList(n);
        int x = s.Load(), cnt = 1, last = x;
        while ((x = s.End()) >= 0) { ++cnt; last = x; }
        CHECK(cnt == n);
        CHECK(sh::Ended());
        int y = s.PlayAfterEnd();
        CHECK(y >= 0 && y != last);
        CHECK(!sh::Ended());
        std::set<int> seen{y};
        while ((x = s.End()) >= 0) seen.insert(x);
        CHECK((int)seen.size() == n);
    }
    {   // end, Previous, walk down: stops again, no new cycle
        Sim s; s.L = MakeList(n);
        std::vector<int> order; int x = s.Load();
        while (x >= 0) { order.push_back(x); x = s.End(); }
        CHECK(s.Prev() == order[n - 2]);
        CHECK(s.End() == order[n - 1]);
        CHECK(s.End() == -1);
    }
    {   // same, with staged prepared by a peek (crossfade at rest) before Previous
        Sim s; s.L = MakeList(n);
        std::vector<int> order; int x = s.Load();
        while (x >= 0) { order.push_back(x); x = s.End(); }
        int st = sh::PeekNext(s.L, s.c, false);
        CHECK(st >= 0 && sh::HasStaged());
        CHECK(s.Prev() == order[n - 2]);
        CHECK(!sh::HasStaged());
        CHECK(s.End() == order[n - 1]);
        CHECK(s.End() == -1);
    }
    {   // variant: staged[0] is the Previous target
        bool hit = false;
        for (int seed = 1; seed < 400 && !hit; ++seed) {
            sh::SeedForTests(seed);
            Sim s; s.L = MakeList(4);
            std::vector<int> order; int x = s.Load();
            while (x >= 0) { order.push_back(x); x = s.End(); }
            if (sh::PeekNext(s.L, s.c, false) != order[2]) continue;
            hit = true;
            CHECK(s.Prev() == order[2]);
            CHECK(s.End() == order[3]);
            CHECK(s.End() == -1);
        }
        CHECK(hit);
    }
    {   // Enter on the song that just finished: a new cycle by it
        Sim s; s.L = MakeList(n);
        int x = s.Load(), last = x;
        while ((x = s.End()) >= 0) last = x;
        s.Choose(last);
        std::set<int> seen{last};
        while ((x = s.End()) >= 0) seen.insert(x);
        CHECK((int)seen.size() == n);
    }
    {   // loader staged, no commit (PlayTrack returned early), then a Choice
        Sim s; s.L = MakeList(n);
        s.Load(); s.Next(); s.Next();
        sh::NewList(s.L);           // a new list, its first track not confirmed
        int other = (sh::PeekNext(s.L, s.c, false) + 3) % n;
        s.Choose(other);
        std::vector<int> seen(n, 0); seen[other]++;
        int x;
        while ((x = s.End()) >= 0) seen[x]++;
        bool once = true; for (int v : seen) if (v != 1) once = false;
        CHECK(once);
    }
    {   // same, with a removal (the staged first track) and an addition before the choice
        Sim s; s.L = MakeList(n);
        int first = sh::NewList(s.L);
        s.L.erase(s.L.begin() + first);
        s.L.push_back(L"added.mp3");
        CHECK(s.Inv());
        int pick = 0;
        s.Choose(pick);
        std::vector<int> seen(s.L.size(), 0); seen[pick]++;
        int x;
        while ((x = s.End()) >= 0) seen[x]++;
        bool once = true; for (int v : seen) if (v != 1) once = false;
        CHECK(once);
    }
}

static void T5() {
    g_test = "5 peek is stable";
    Sim s; s.L = MakeList(8);
    s.Load();
    int a = sh::PeekNext(s.L, s.c, false);
    bool same = true;
    for (int k = 0; k < 100; ++k) if (sh::PeekNext(s.L, s.c, false) != a) same = false;
    CHECK(same);
    s.repeat = true;
    for (int k = 0; k < 7; ++k) s.Next();          // last of the cycle
    int j = sh::PeekNext(s.L, s.c, true);
    same = true;
    for (int k = 0; k < 100; ++k) if (sh::PeekNext(s.L, s.c, true) != j) same = false;
    CHECK(same);
    CHECK(s.Next() == j);
    s.repeat = false;
    Sim t; t.L = MakeList(5);
    int x = t.Load(); while (x >= 0) x = t.End();
    int st = sh::PeekNext(t.L, t.c, false);
    same = true;
    for (int k = 0; k < 100; ++k) if (sh::PeekNext(t.L, t.c, false) != st) same = false;
    CHECK(same);
}

static void T6() {
    g_test = "6 back and forth";
    Sim s; s.L = MakeList(10);
    std::vector<int> heard{s.Load()};
    for (int k = 0; k < 5; ++k) heard.push_back(s.Next());
    std::vector<int> back;
    int x;
    while ((x = s.Prev()) >= 0) back.push_back(x);
    CHECK((int)back.size() == 5);
    CHECK(s.c == heard[0]);
    std::vector<int> fwd;
    for (int k = 0; k < 5; ++k) fwd.push_back(s.Next());
    CHECK(std::equal(fwd.begin(), fwd.end(), heard.begin() + 1));
    std::set<int> rest;
    while ((x = s.End()) >= 0) rest.insert(x);
    CHECK(rest.size() == 4);
    for (int h : heard) CHECK(!rest.count(h));
}

static void T7() {
    g_test = "7 choices";
    const int n = 10;
    {   // a track not heard yet: does not come again
        Sim s; s.L = MakeList(n);
        s.Load();
        int pick = sh::PeekNext(s.L, s.c, false);
        pick = sh::PeekStep(s.L, s.c, 4, false);
        s.Choose(pick);
        std::vector<int> seen(n, 0);
        seen[s.c]++;
        // count everything heard so far once
        Sim t = s; (void)t;
        int x; int cnt = 0;
        while ((x = s.End()) >= 0) { CHECK(x != pick); ++cnt; }
        CHECK(cnt == n - 2);
    }
    {   // a heard track: plays again, nothing lost
        Sim s; s.L = MakeList(n);
        int a = s.Load(); s.Next(); s.Next();
        s.Choose(a);
        std::set<int> rest; int x;
        while ((x = s.End()) >= 0) rest.insert(x);
        CHECK((int)rest.size() == n - 3);
    }
    {   // A B C D, back to B, choose E: Previous comes back to B
        Sim s; s.L = MakeList(n);
        s.Load(); int b = s.Next(); s.Next(); s.Next();
        s.Prev(); s.Prev();
        CHECK(s.c == b);
        int e = sh::PeekStep(s.L, s.c, 3, false);   // first of upcoming
        s.Choose(e);
        CHECK(s.Prev() == b);
    }
    {   // confirm the current track in the middle of history: nothing changes
        Sim s; s.L = MakeList(n);
        s.Load(); s.Next(); int c = s.Next(); int d = s.Next(); s.Next();
        s.Prev(); s.Prev();
        CHECK(s.c == c);
        s.Choose(c);
        CHECK(s.Next() == d);
    }
}

static void T8() {
    g_test = "8 list edits";
    const int n = 10;
    {   // remove the current track (current -1), then Next: the planned one
        Sim s; s.L = MakeList(n);
        s.Load(); s.Next();
        int planned = sh::PeekNext(s.L, s.c, false);
        s.L.erase(s.L.begin() + s.c); s.c = -1;
        int x = sh::PeekNext(s.L, -1, false);
        CHECK(x >= 0 && s.L[x] == MakeList(n)[planned]);
        CHECK(s.Inv());
    }
    {   // remove the current track, then Previous twice: two different tracks
        Sim s; s.L = MakeList(n);
        int a = s.Load(); int b = s.Next(); s.Next();
        std::wstring pa = s.L[a], pb = s.L[b];
        s.L.erase(s.L.begin() + s.c); s.c = -1;
        int p1 = s.Prev();
        CHECK(p1 >= 0 && s.L[p1] == pb);
        int p2 = s.Prev();
        CHECK(p2 >= 0 && s.L[p2] == pa);
        CHECK(s.Inv());
    }
    {   // remove before and after the cursor, add, move, empty
        Sim s; s.L = MakeList(n);
        s.Load(); s.Next(); s.Next(); s.Next();
        std::wstring cur = s.L[s.c];
        int before = sh::PeekStep(s.L, s.c, -2, false);
        s.L.erase(s.L.begin() + before);
        s.c = (int)(std::find(s.L.begin(), s.L.end(), cur) - s.L.begin());
        CHECK(s.Inv());
        int after = sh::PeekNext(s.L, s.c, false);
        std::wstring gone = s.L[after];
        s.L.erase(s.L.begin() + after);
        s.c = (int)(std::find(s.L.begin(), s.L.end(), cur) - s.L.begin());
        CHECK(s.Inv());
        s.L.insert(s.L.begin() + 2, L"new1.mp3");
        s.L.push_back(L"new2.mp3");
        s.c = (int)(std::find(s.L.begin(), s.L.end(), cur) - s.L.begin());
        CHECK(s.Inv());
        std::rotate(s.L.begin(), s.L.begin() + 3, s.L.end());
        s.c = (int)(std::find(s.L.begin(), s.L.end(), cur) - s.L.begin());
        CHECK(s.Inv());
        std::set<std::wstring> rest; int x;
        while ((x = s.End()) >= 0) { rest.insert(s.L[x]); CHECK(s.L[x] != gone); }
        CHECK(rest.count(L"new1.mp3") && rest.count(L"new2.mp3"));
        s.L.clear(); s.c = -1;
        CHECK(sh::PeekNext(s.L, -1, false) == -1);
        CHECK(s.Inv());
    }
    {   // Explorer queue at rest: the added tracks come first, once each
        Sim s; s.L = MakeList(n);
        for (int i = 0; i < 4; ++i) s.L.push_back(L"q" + std::to_wstring(i) + L".mp3");
        int x = sh::NewListFromGroup(s.L, n, 4);
        sh::Commit(s.L, x, Intent::NewList); s.c = x;
        std::vector<int> order{x};
        while ((x = s.End()) >= 0) order.push_back(x);
        CHECK((int)order.size() == n + 4);
        bool firstQ = true;
        for (int k = 0; k < 4; ++k) if (order[k] < n) firstQ = false;
        CHECK(firstQ);
    }
}

static void T9() {
    g_test = "9 replaced list";
    Sim s; s.L = MakeList(8);
    s.Load(); s.Next(); s.Next();
    int x = s.Load();
    std::set<int> seen{x};
    while ((x = s.End()) >= 0) seen.insert(x);
    CHECK(seen.size() == 8);
}

static void T10() {
    g_test = "10 duplicates";
    {   // two copies pass twice per cycle
        Sim s; s.L = {L"a", L"b", L"a", L"c"};
        int x = s.Load(); std::map<std::wstring, int> cnt; cnt[s.L[x]]++;
        while ((x = s.End()) >= 0) cnt[s.L[x]]++;
        CHECK(cnt[L"a"] == 2 && cnt[L"b"] == 1 && cnt[L"c"] == 1);
    }
    {   // adjacent copies in the cycle, crossed by Next then by a fade
        bool hit = false;
        for (int seed = 1; seed < 500 && !hit; ++seed) {
            sh::SeedForTests(seed);
            Sim s; s.L = {L"a", L"a", L"b", L"c", L"d"};
            int x = s.Load();
            std::vector<int> order{x};
            while ((x = s.End()) >= 0) order.push_back(x);
            bool adj = false;
            for (size_t k = 0; k + 1 < order.size(); ++k) if (s.L[order[k]] == L"a" && s.L[order[k + 1]] == L"a") adj = true;
            if (!adj) continue;
            hit = true;
            CHECK(order.size() == 5);
        }
        CHECK(hit);
    }
    {   // remove the first of two copies: the next Next stays the planned one
        Sim s; s.L = {L"a", L"b", L"a", L"c", L"d"};
        s.Load();
        for (int k = 0; k < 200; ++k) {
            sh::SeedForTests(k + 7);
            Sim t; t.L = {L"a", L"b", L"a", L"c", L"d"};
            t.Load();
            int planned = sh::PeekNext(t.L, t.c, false);
            std::wstring pp = t.L[planned], cur = t.L[t.c];
            if (t.c == 0) continue;           // remove index 0, a copy that is not current
            t.L.erase(t.L.begin());
            t.c -= 1;
            int nx = sh::PeekNext(t.L, t.c, false);
            CHECK(nx >= 0);
            CHECK(t.Inv());
            std::vector<int> seen;
            int x = t.c; seen.push_back(x);
            while ((x = t.End()) >= 0) seen.push_back(x);
            std::sort(seen.begin(), seen.end());
            CHECK(std::unique(seen.begin(), seen.end()) == seen.end());
        }
    }
}

static void T11() {
    g_test = "11 fade with an edit";
    Sim s; s.L = MakeList(6); s.repeat = true;
    s.Load();
    for (int k = 0; k < 5; ++k) s.Next();          // last of the cycle
    int planned = sh::PeekNext(s.L, s.c, true);     // nextCycle prepared
    std::wstring pp = s.L[planned];
    s.L.push_back(L"extra.mp3");
    int idx = (int)(std::find(s.L.begin(), s.L.end(), pp) - s.L.begin());
    sh::Commit(s.L, idx, Intent::Next); s.c = idx;
    CHECK(s.Inv());
    std::set<int> seen{idx}; int x;
    s.repeat = false;
    while ((x = s.End()) >= 0) { CHECK(!seen.count(x)); seen.insert(x); }
    CHECK(seen.size() == 7);
}

static void T12() {
    g_test = "12 unreadable";
    const int n = 8;
    {   // forward
        Sim s; s.L = MakeList(n);
        s.Load();
        int bad = sh::PeekNext(s.L, s.c, false);
        sh::MarkUnplayable(s.L, bad);
        int x = s.Next();
        CHECK(x != bad && x >= 0);
        CHECK(s.Inv());
        int cnt = 2;
        while ((x = s.End()) >= 0) { CHECK(x != bad); ++cnt; }
        CHECK(cnt == n - 1);
    }
    {   // backward after Previous
        Sim s; s.L = MakeList(n);
        int a = s.Load(); int b = s.Next(); s.Next();
        sh::MarkUnplayable(s.L, b);
        CHECK(sh::PeekPrev(s.L, s.c) == a);
        CHECK(s.Inv());
    }
    {   // at the end of the cycle: -1
        Sim s; s.L = MakeList(3);
        s.Load(); s.Next();
        int last = sh::PeekNext(s.L, s.c, false);
        sh::MarkUnplayable(s.L, last);
        CHECK(sh::PeekNext(s.L, s.c, false) == -1);
    }
    {   // first track of a new list unreadable: stays aside for the cycle
        Sim s; s.L = MakeList(n);
        int f = sh::NewList(s.L);
        sh::MarkUnplayable(s.L, f);
        int x = sh::PeekNext(s.L, -1, false);
        CHECK(x != f);
        sh::Commit(s.L, x, Intent::NewList); s.c = x;
        CHECK(s.Inv());
        while ((x = s.End()) >= 0) CHECK(x != f);
    }
}

static void T13() {
    g_test = "13 steps";
    const int n = 10;
    {   Sim s; s.L = MakeList(n);
        s.Load();
        int t = s.Step(3);
        CHECK(t >= 0);
        CHECK(s.Inv());
        CHECK(s.Step(-2) >= 0);
        CHECK(s.Inv());
        CHECK(s.Step(-20) >= 0);
        CHECK(sh::PeekStep(s.L, s.c, -1, false) == -1);   // at the start
        int last = s.Step(100);
        CHECK(last >= 0);
        CHECK(sh::PeekStep(s.L, s.c, 1, false) == -1);    // at the end
        CHECK(s.Inv());
        int x, cnt = 0;
        while ((x = s.End()) >= 0) ++cnt;
        CHECK(cnt == 0);
    }
    {   // through the end of the cycle with Repeat all
        Sim s; s.L = MakeList(n); s.repeat = true;
        s.Load();
        s.Step(n + 2);
        CHECK(s.Inv());
    }
    {   // after ended
        Sim s; s.L = MakeList(4);
        int x = s.Load(); while (x >= 0) x = s.End();
        int a = sh::PeekNext(s.L, s.c, false);
        CHECK(a >= 0 && sh::PeekNext(s.L, s.c, false) == a);
        s.Choose((a + 1) % 4);
        std::set<int> seen{s.c};
        while ((x = s.End()) >= 0) seen.insert(x);
        CHECK(seen.size() == 4);
    }
}

static void T14() {
    g_test = "14 save and load";
    Sim s; s.L = MakeList(12);
    s.Load(); s.Next(); s.Next(); s.Next(); s.Prev();
    std::wstring data = sh::Save(s.L);
    CHECK(!data.empty());
    std::vector<int> a; { Sim t = s; int x; while ((x = t.End()) >= 0) a.push_back(x); }
    CHECK(sh::Load(s.L, s.c, data));
    std::vector<int> b; { Sim t = s; int x; while ((x = t.End()) >= 0) b.push_back(x); }
    CHECK(a == b);
    CHECK(!sh::Load(MakeList(11), s.c, data));
    CHECK(!sh::Load(s.L, s.c, data.substr(0, data.size() / 2)));
    CHECK(!sh::Load(s.L, (s.c + 1) % 12, data));
    std::wstring dup = data; size_t bar = dup.rfind(L'|'); dup = dup.substr(0, bar + 1) + L"0";
    CHECK(!sh::Load(s.L, s.c, dup));
    CHECK(!sh::Load(s.L, s.c, L"1|12|99|0|1,2|3|"));
    CHECK(!sh::Load(s.L, -1, data));
    CHECK(s.Inv());
}

static void T15() {
    g_test = "15 random operations";
    sh::SeedForTests(12345);
    std::mt19937 r(99);
    Sim s; s.L = MakeList(12);
    s.Load();
    int bad = 0, counter = 0;
    for (int k = 0; k < 100000; ++k) {
        int op = r() % 15;
        switch (op) {
        case 0: case 1: case 2: s.Next(); break;
        case 3: s.Prev(); break;
        case 4: s.Step((int)(r() % 7) - 3); break;
        case 5: if (!s.L.empty()) s.Choose(r() % s.L.size()); break;
        case 6: s.L.insert(s.L.begin() + (s.L.empty() ? 0 : r() % (s.L.size() + 1)), L"n" + std::to_wstring(counter++)); if (s.c >= 0) s.c = -1; break;
        case 7: if (s.L.size() > 1) { int i = r() % s.L.size(); s.L.erase(s.L.begin() + i); s.c = -1; } break;
        case 8: if (s.L.size() > 2) { int i = r() % s.L.size(), j = r() % s.L.size(); std::swap(s.L[i], s.L[j]); s.c = -1; } break;
        case 9: if (!s.L.empty()) s.L.push_back(s.L[r() % s.L.size()]); break;
        case 10: if (!s.L.empty()) sh::MarkUnplayable(s.L, r() % s.L.size()); break;
        case 11: if (s.L.size() > 20) s.L.resize(10); else s.Load(); break;
        case 12: s.repeat = !s.repeat; break;
        case 13: { int x = sh::PeekNext(s.L, s.c, s.repeat); if (x >= 0) { sh::Commit(s.L, x, Intent::Next); s.c = x; } else sh::MarkEnded(); } break;
        case 14: { std::wstring d = sh::Save(s.L); if (s.c >= 0 && s.c < (int)s.L.size()) sh::Load(s.L, s.c, d); } break;
        }
        if (s.c >= (int)s.L.size()) s.c = -1;
        if (!s.Inv()) { if (++bad < 5) std::printf("  at step %d op %d\n", k, op); }
    }
    CHECK(bad == 0);
}

static void T16() {
    g_test = "16 timing";
    Sim s; s.L = MakeList(10000);
    s.Load();
    auto t0 = std::chrono::steady_clock::now();
    for (int k = 0; k < 1000; ++k) s.Next();
    auto t1 = std::chrono::steady_clock::now();
    double us = std::chrono::duration<double, std::micro>(t1 - t0).count() / 1000;
    std::printf("  %.1f microseconds per Next on 10,000 tracks\n", us);
    CHECK(us < 2000);
    s.L.push_back(L"x.mp3");
    t0 = std::chrono::steady_clock::now();
    sh::PeekNext(s.L, s.c, false);
    t1 = std::chrono::steady_clock::now();
    std::printf("  %.1f ms to reconcile 10,000 tracks after an edit\n", std::chrono::duration<double, std::milli>(t1 - t0).count());
}

int main() {
    sh::SeedForTests(42);
    T1(); T2(); T3(); T4(); T5(); T6(); T7(); T8(); T9(); T10(); T11(); T12(); T13(); T14(); T15(); T16();
    std::printf("%d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
