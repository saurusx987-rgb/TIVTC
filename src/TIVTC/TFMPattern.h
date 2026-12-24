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
