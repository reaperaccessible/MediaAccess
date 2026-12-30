#pragma once
// shuffle.h — v2.83 (MamaPeach, for Jim): the shuffle cycle.
//
// Pure: no BASS, no window. The player never decides the shuffle order
// itself: it asks what comes next (Peek*, which change nothing except
// preparing the next cycle once), then says what really became the current
// track (ShuffleCommit). See Notes/Plans/PLAN_LECTURE_ALEATOIRE.md.
//
// Every call runs on the UI thread (NextTrack via WM_COMMAND, the crossfade
// via its timer and messages): no lock.
//
// Every function that takes the list first compares it with the copy the
// state was built on; if the list was edited in place (add, remove, move,
// paste) the state is reconciled before anything else. A list that is
// REPLACED must be announced by its loader (ShuffleNewList...): the module
// never relies on a comparison to recognise a new list.
#include <string>
#include <vector>

namespace mediaaccess {
namespace shuffle {

using List = std::vector<std::wstring>;

enum class Intent { Next, Prev, Step, Choice, NewList };

// The generator is seeded once from std::random_device, the performance
// counter and the process id. Tests impose a seed.
void SeedForTests(unsigned long long seed);

// Shuffle off: forget everything.
void Reset();

// Shuffle switched on while `current` plays (or -1): a new cycle that starts
// with `current`; any prepared cycle is dropped.
void StartFrom(const List& list, int current);

// Loaders that replace the list. They empty the old list's state and prepare
// the new cycle (adopted by the next confirmation, whatever it is). They
// return the first track to play.
int NewList(const List& list);                        // first track at random
int NewListFrom(const List& list, int first);         // this track first
int NewListFromGroup(const List& list, int first, int count);  // one of these first, then the rest of them, then the others

// Questions. -1 = nothing there.
int PeekNext(const List& list, int current, bool repeatAll);
int PeekPrev(const List& list, int current);
int PeekStep(const List& list, int current, int n, bool repeatAll);  // n > 0 forward, n < 0 back
bool AtEdge(const List& list, int current, bool forward, bool repeatAll);

// `index` really became the current track.
void Commit(const List& list, int index, Intent intent);

// The load of `index` failed: it is set aside for this cycle.
void MarkUnplayable(const List& list, int index);

// The cycle ended and playback stopped (repeat off).
void MarkEnded();
bool Ended();

// "Remember playback state". Save returns "" when there is nothing worth
// keeping. Load returns false (and starts a new cycle from `current`) at the
// slightest mismatch.
std::wstring Save(const List& list);
bool Load(const List& list, int current, const std::wstring& data);

// For the tests.
bool CheckInvariant(const List& list, std::string* why);
bool HasStaged();

}  // namespace shuffle
}  // namespace mediaaccess
