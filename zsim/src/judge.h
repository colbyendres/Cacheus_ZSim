#ifndef JUDGE_H_
#define JUDGE_H_

#include <algorithm>
#include <random>
#include <list>
#include <stdint.h>
#include "galloc.h"

enum JudgeScheme {
    LRU,
    LFU,
    RANDOM,
    LRU_SR,
    LFU_CR,
};

class Judge {
   protected:
    uint32_t numLines;
    std::list<uint32_t> history;
    uint32_t* scores;

   public:
    Judge(uint32_t lines) : numLines(lines) {
        scores = gm_calloc<uint32_t>(numLines);
    }

    virtual ~Judge();

    // Update scores based upon cache hit
    virtual void updateOnHit(const uint32_t id) = 0;

    // Update history upon eviction
    // History list is ordered by MRU and can be no longer than half the size of the cache
    virtual void updateHistory(const uint32_t victim);

    // Suggest a line to be evicted from the cache
    // This should be overriden by each subclass
    template <typename C>
    uint32_t findVictim(C cands) {
        uint32_t bestCand = 0;
        uint32_t bestScore = -1;  // uint32_t max
        for (auto ci = cands.begin(); ci != cands.end(); ci.inc()) {
            if (scores[*ci] <= bestScore) {
                bestCand = *ci;
                bestScore = scores[*ci];
            }
        }
        return bestCand;
    }

    // Test if a given line is in the eviction history
    virtual bool inHistory(const uint32_t id);
};

class LRUJudge : public Judge {
   private:
    uint32_t timestamp = 0;

   public:
    LRUJudge(uint32_t lines) : Judge(lines) {}

    void updateOnHit(const uint32_t id) override {
        scores[id] = timestamp++;
    }

    template <typename C>
    uint32_t findVictim(C cands) {
        uint32_t bestCand = 0;
        uint32_t bestScore = -1;  // uint32_t max
        for (auto ci = cands.begin(); ci != cands.end(); ci.inc()) {
            if (scores[*ci] <= bestScore) {
                bestCand = *ci;
                bestScore = scores[*ci];
            }
        }
        return bestCand;
    }
};

class LFUJudge : public Judge {
   public:
    LFUJudge(uint32_t lines) : Judge(lines) {}

    void updateOnHit(const uint32_t id) override {
        scores[id]++;
    }

    template <typename C>
    uint32_t findVictim(C cands) {
        uint32_t bestCand = 0;
        uint32_t bestScore = -1;  // uint32_t max
        for (auto ci = cands.begin(); ci != cands.end(); ci.inc()) {
            if (scores[*ci] <= bestScore) {
                bestCand = *ci;
                bestScore = scores[*ci];
            }
        }
        return bestCand;  
    }
};

class RandomJudge : public Judge {
   public:
    RandomJudge(uint32_t lines) : Judge(lines) {}

    void updateOnHit(const uint32_t id) override {}

    // Pick a random element from cands
    // We can't query the size of cands or use array indices
    // Opt for reservoir sampling instead
    template <typename C>
    uint32_t findVictim(C cands) {
        int victim = 0;
        int i = 1;
        for (auto ci = cands.begin(); ci != cands.end(); ci.inc()) {
            if (rand() % i++ == 0) {
                victim = *ci;
            }
        }
        return victim;
    }
};

class LRUScanResistant : public Judge {
    private:
     uint32_t timestamp = 0;
     uint32_t* accessCount;  // This tracks the number of accesses to prevent scan pollution, the important upgrade
 
    public:
     LRUScanResistant(uint32_t lines) : Judge(lines) {
         accessCount = gm_calloc<uint32_t>(numLines);
     }
 
     ~LRUScanResistant() {
         gm_free(accessCount);
     }
 
     void updateOnHit(const uint32_t id) override {
         accessCount[id]++;
         // Only update timestamp if accessed at least twice to resist scans
         if (accessCount[id] >= 2) {
             scores[id] = timestamp++;
         } else {
             scores[id] = 0;  // Items with single access have lowest priority
         }
     }
 
     template <typename C>
     uint32_t findVictim(C cands) { //LOW SCORES CHOSEN
         uint32_t bestCand = 0;
         uint32_t bestScore = -1; 
         for (auto ci = cands.begin(); ci != cands.end(); ci.inc()) { 
             if (scores[*ci] <= bestScore) {
                 bestCand = *ci;
                 bestScore = scores[*ci];
             }
         }
         // Reset access count for evicted item
         accessCount[bestCand] = 0;
         return bestCand;
     }
};
 
class LFUChurnResistant : public Judge {
    private:
     uint32_t timestamp = 0;
     static const uint32_t AGE_INTERVAL = 1000;  // Age scores every 1000 hits. This defines how often (1000 hits) to age the scores.
     uint32_t* lastAccess;  // Tracks last time it was accessed
 
    public:
     LFUChurnResistant(uint32_t lines) : Judge(lines) {
         lastAccess = gm_calloc<uint32_t>(numLines);
     }
 
     ~LFUChurnResistant() {
         gm_free(lastAccess);
     }
 
     void updateOnHit(const uint32_t id) override {
         scores[id]++;
         lastAccess[id] = timestamp;
         // Periodically age scores to prevent churn
         if (timestamp % AGE_INTERVAL == 0) {
             for (uint32_t i = 0; i < numLines; i++) {
                 if (timestamp - lastAccess[i] >= AGE_INTERVAL) { //If it hasnt been accessed past 1000 hits
                     scores[i] = scores[i] / 2;  // Half the score
                 }
             }
         }
         timestamp++;
     }
 
     template <typename C>
     uint32_t findVictim(C cands) { //LOW SCORES CHOSEN
         uint32_t bestCand = 0;
         uint32_t bestScore = -1; 
         for (auto ci = cands.begin(); ci != cands.end(); ci.inc()) {
             if (scores[*ci] <= bestScore) {
                 bestCand = *ci;
                 bestScore = scores[*ci];
             }
         }
         // Reset score and last access for evicted item back to 0
         scores[bestCand] = 0;
         lastAccess[bestCand] = 0;
         return bestCand;
     }
};
 
#endif
