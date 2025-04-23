#ifndef CACHEUS_REPL_H_
#define CACHEUS_REPL_H_

#include "judge.h"
#include "repl_policies.h"

class CacheusReplPolicy : public ReplPolicy {
   protected:
    uint32_t numLines;  // lines in cache
    Judge* A;
    Judge* B;
    float lr;  // learning rate
    float prev_lr = 0; // NOTE: What should this be initialized to?
    uint32_t hits = 0;  // hits per interval
    uint32_t prev_hits = 0;
    uint8_t restart_count = 0;  // times hit rate deteriorates
    float w_a;                  // weight associated with judge A
    float w_b;
    std::mt19937 gen;  // RNG for picking judges if opinions differ
    std::uniform_real_distribution<> sampler;
    uint32_t timestep = 1;  // timesteps since last LR update

   public:
    CacheusReplPolicy(uint32_t lines, JudgeScheme a, JudgeScheme b, float l = 0.01) : numLines(lines), lr(l), gen(std::random_device{}()), sampler(0, 1) {
        A = getJudgeFromEnum(a, numLines);
        B = getJudgeFromEnum(b, numLines);
        w_a = 0.5;
        w_b = 0.5;
    }

    ~CacheusReplPolicy() {
        delete A;
        delete B;
    }

    // Cache hit
    void update(uint32_t id, const MemReq* req) {
        A->updateOnHit(id);
        B->updateOnHit(id);
        if (timestep >= numLines) {
            updateLR();
        }
        timestep++;
    }

    // Cache miss, insert new line?
    void replaced(uint32_t id) {
        updateWeights(id);
        if (timestep >= numLines) {
            updateLR();
        }
        timestep++;
    }

    // Rank candidates for replacement
    template <typename C>
    inline uint32_t rank(const MemReq* req, C cands) {
        uint32_t candA = A->findVictim(cands);
        uint32_t candB = B->findVictim(cands);

        if (candA == candB) {  // Judges agree, don't modify state
            return candA;
        }

        if (sampler(gen) <= w_a) {  // Take A's advice
            A->updateHistory(candA);
            return candA;
        } else {  // Take B's advice
            B->updateHistory(candB);
            return candB;
        }
    }

    DECL_RANK_BINDINGS;

   private:
    // Determine which Judge subclass to use from enum
    Judge* getJudgeFromEnum(const JudgeScheme p, uint32_t lines) {
        switch (p) {
            case JudgeScheme::LRU:
                return new LRUJudge(lines);
            case JudgeScheme::LFU:
                return new LFUJudge(lines);
            case JudgeScheme::RANDOM:
                return new RandomJudge(lines);
            default:
                throw std::runtime_error("Unrecognized scheme");
        }
    }

    // Update learning rate after preset amount of iterations
    void updateLR() {
        float delta_lr = lr - prev_lr;
        if (delta_lr != 0) {
            // 1 if sign(delta_lr) = sign(delta_hr), -1 else
            // We can't compute delta_hr directly due to underflow
            int sign = std::signbit(delta_lr) == (prev_hits >= hits) ? 1 : -1;
            prev_lr = lr;
            lr = std::max(lr + sign * std::fabs(lr * delta_lr), 0.001f);
            restart_count = 0;
        } else {
            if (hits == 0 || prev_hits >= hits) {  // performance degradation
                restart_count++;
            }
            if (restart_count >= 10) {  // performance is bad, reset learning rate
                lr = sampler(gen);      // pick LR in (0, 1)
                prev_lr = lr;
                restart_count = 0;
            }
        }
        // Reset timestep
        prev_hits = hits;
        hits = 0;
        timestep = 0;
    }

    // Update weights after cache miss
    // I suspect this will be a bottleneck, since the history is implemented as a list
    void updateWeights(const uint32_t id) {
        if (A->inHistory(id)) {
            w_a *= std::exp(-lr);
        }
        if (B->inHistory(id)) {
            w_b *= std::exp(-lr);
        }
        // Normalize to ensure w_a + w_b = 1
        w_a = w_a / (w_a + w_b);
        w_b = 1 - w_a;
    }
};
#endif  // end header guard
