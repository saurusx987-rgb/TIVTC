// Telecine (3:2) cadence detection for TFM's "pattern" option.
#pragma once
#include <vector>

constexpr int PAT_NONE = -1;   // no usable evidence (static or ambiguous frame)
constexpr int PAT_C = 0;       // frame clearly matches c
constexpr int PAT_X = 1;       // frame clearly matches the alternate field (p or n)
constexpr int PAT_MARGIN = 15; // mic difference needed for a frame to vote

// In a c c c X X cycle, is frame n one of the two X frames?
inline bool patternWantsX(int n, int phase) { return (n + phase) % 5 >= 3; }

// votes[k] belongs to frame first + k. Frame "self" never votes for itself.
// Returns the phase 0..4, or -1 if no cadence is evident.
inline int findPatternPhase(const std::vector<int>& votes, int first, int self, double agree)
{
  int best = -1, bestFit = -1, secondFit = -1, bestX = 0, voters = 0;
  for (int phase = 0; phase < 5; ++phase)
  {
    int fit = 0, fitX = 0;
    voters = 0;
    for (int k = 0; k < (int)votes.size(); ++k)
    {
      const int i = first + k;
      if (i == self || votes[k] == PAT_NONE) continue;
      ++voters;
      if ((votes[k] == PAT_X) == patternWantsX(i, phase))
      {
        ++fit;
        if (votes[k] == PAT_X) ++fitX;
      }
    }
    if (fit > bestFit) { secondFit = bestFit; bestFit = fit; best = phase; bestX = fitX; }
    else if (fit > secondFit) secondFit = fit;
  }
  if (voters < 6 || bestX < 2 || bestFit == secondFit || bestFit < agree * voters) return -1;
  return best;
}

constexpr int PAT_REACH = 60; // how far to borrow evidence across scene changes

// look(i) returns something with .vote and .cutAfter (cut between i and i+1).
// 1) Use the current scene if it has 6 or more clear frames.
// 2) Otherwise test the cycle on the nearest clear frames before and after,
//    across cuts. If both sides find a cycle they must agree, and the current
//    scene's clear frames must not contradict it.
template<class Look>
int choosePatternPhase(Look look, int n, int nfrms, int radius, double agree, bool& borrowed)
{
  borrowed = false;
  const int lo = n - radius > 0 ? n - radius : 0;
  const int hi = n + radius < nfrms ? n + radius : nfrms;
  int first = n, last = n;
  while (first > lo && !look(first - 1).cutAfter) --first;
  while (last < hi && !look(last).cutAfter) ++last;

  std::vector<int> local;
  int voters = 0;
  for (int i = first; i <= last; ++i)
  {
    local.push_back(i == n ? PAT_NONE : look(i).vote);
    if (local.back() != PAT_NONE) ++voters;
  }
  if (voters >= 6) return findPatternPhase(local, first, n, agree);

  int side[2] = { -1, -1 }; // before, after
  for (int s = 0; s < 2; ++s)
  {
    const int dir = s == 0 ? -1 : 1;
    std::vector<int> v(1, PAT_NONE); // frame n itself
    int count = 0, countX = 0;
    for (int k = 1; k <= PAT_REACH && (count < 6 || countX < 2); ++k)
    {
      const int i = n + dir * k;
      if (i < 0 || i > nfrms) break;
      const int vote = look(i).vote;
      v.insert(dir < 0 ? v.begin() : v.end(), vote);
      if (vote != PAT_NONE) ++count;
      if (vote == PAT_X) ++countX;
    }
    side[s] = findPatternPhase(v, dir < 0 ? n - (int)v.size() + 1 : n, n, agree);
  }
  if (side[0] >= 0 && side[1] >= 0 && side[0] != side[1]) return -1;
  const int phase = side[0] >= 0 ? side[0] : side[1];
  if (phase < 0) return -1;

  int fit = 0;
  for (int k = 0; k < (int)local.size(); ++k)
    if (local[k] != PAT_NONE && (local[k] == PAT_X) == patternWantsX(first + k, phase)) ++fit;
  if (fit < agree * voters) return -1;
  borrowed = true;
  return phase;
}
