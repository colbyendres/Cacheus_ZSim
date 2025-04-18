#include "judge.h"

Judge::~Judge() {
	gm_free(scores);
}

void Judge::updateHistory(const uint32_t victim) {
	if (history.size() >= numLines / 2) {
		history.pop_back();
	}
	history.push_front(victim);
}

bool Judge::inHistory(const uint32_t id) {
	return std::find(history.begin(), history.end(), id) != history.end();
}


