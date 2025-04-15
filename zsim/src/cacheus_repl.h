#ifndef CACHEUS_REPL_H_
#define CACHEUS_REPL_H_

#include "repl_policies.h"

enum JudgeScheme {
    LRU,
    LFU,
    RANDOM,
};

class History {
    protected:
        uint32_t numLines;
        uint32_t* history;

    public:
        History(uint32_t lines) : numLines(lines) {
            history = gm_calloc<uint32_t>(numLines);
        }

        virtual ~History() {
            gm_free(history);
        };

        // Update history based on cache miss / cache hit
        virtual void updateHistory(const uint32_t id, const bool hit);

        // Make prediction
        virtual uint32_t makePrediction(const uint32_t id);
};

class LRUHistory : public History {
    public:
        LRUHistory(uint32_t lines) : History(lines) {}

        void updateHistory(const uint32_t id, const bool hit) override {

        }

        uint32_t makePrediction(const uint32_t id) override {
            return 0;
        }
    
    // TODO
};

class LFUHistory : public History {
    public:
        LFUHistory(uint32_t lines) : History(lines) {}
    
        void updateHistory(const uint32_t id, const bool hit) override {

        }

        uint32_t makePrediction(const uint32_t id) override {
            return 0;
        }
    // TODO
};

class RandomHistory : public History {
    public:
        RandomHistory(uint32_t lines) : History(lines) {}

        void updateHistory(const uint32_t id, const bool hit) override {

        }

        uint32_t makePrediction(const uint32_t id) override {
            return 0;
        }
    // TODO
};

class CacheusReplPolicy : public ReplPolicy {
    protected:
        uint32_t numLines;
        uint32_t* array;
        JudgeScheme a_scheme;
        JudgeScheme b_scheme;
        History* A;
        History* B;
        float lr;
        float w_a;
        float w_b;
        uint32_t timestamp;

    public:
        CacheusReplPolicy(uint32_t lines, JudgeScheme a, JudgeScheme b, float l = 0.01) : numLines(lines), a_scheme(a), b_scheme(b), lr(l) {
            array = gm_calloc<uint32_t>(numLines);
            A = getHistoryFromEnum(a_scheme, numLines);
            B = getHistoryFromEnum(b_scheme, numLines);
            timestamp = 0;
            w_a = 0.5;
            w_b = 0.5;
        }

        ~CacheusReplPolicy() {
            gm_free(array);
        }

        // Cache hit
        void update(uint32_t id, const MemReq* req) {

        }

        // New line inserted
        void replaced(uint32_t id) {

        }

        // Rank candidates for replacement
        template <typename C> 
        inline uint32_t rank(const MemReq* req, C cands) {
            return 0;
        }

        DECL_RANK_BINDINGS;

    private:
        // Determine which History subclass to use from enum
        History* getHistoryFromEnum(const JudgeScheme p, uint32_t lines) {
            switch (p) {
                case JudgeScheme::LRU: return new LRUHistory(lines);
                case JudgeScheme::LFU: return new LFUHistory(lines);
                case JudgeScheme::RANDOM: return new RandomHistory(lines);
                default: throw std::runtime_error("Unrecognized scheme");
            }
        }

        // Update learning rate after preset amount of iterations
        void updateLR() {

        }

        // Update weights after predictionsls
        void updateWeights() {

        }

};
#endif // end header guard
