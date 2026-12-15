#pragma once
// One way of judging a recording, shared by Manage replays, Select weak and Merge.
// Counted the same way as the bot stats: hits, hits taken, blocks and whiffs.
// Round results don't count, since a good replay can still be a lost round.
#include <cstdlib>
#include "Learning.h"

struct ReplayStats {
	int hits = 0, taken = 0, blocks = 0, whiffs = 0, frames = 0;
	int rated = 0;
	float ratingSum = 0; // from self-learning

	// -1 to 1. The +2 stops a single lucky hit from ranking as perfect.
	float quality() const {
		float events = static_cast<float>(hits + taken + blocks + whiffs);
		float result = (hits - taken + 0.5f * blocks - 0.5f * whiffs) / (events + 2);
		if (rated > 0) { result = 0.75f * result + 0.25f * (ratingSum / rated); }
		return result;
	}
	bool weak() const { return quality() < -0.05f; }
	const char* grade() const { return weak() ? "weak" : (quality() > 0.25f ? "good" : "okay"); }

	static ReplayStats of(CbrReplayFile& replay, const Learner* learner) {
		ReplayStats out;
		bool wasOppHit = false, wasHit = false, wasBlock = false, wasAttacking = false;
		bool touched = false, ranged = false;
		for (int i = 0; i < replay.getCaseBaseLength(); ++i) {
			CbrCase* c = replay.getCase(i);
			Metadata* m = c->getMetadata();
			out.frames = c->getEndIndex();
			bool oppHit = m->getHit()[1], hit = m->getHit()[0], block = m->getBlocking()[0];
			bool attacking = m->getAttack()[0];

			if (attacking && !wasAttacking) { touched = false; ranged = false; }
			if (oppHit || m->getBlocking()[1]) { touched = true; }
			// Missing on purpose from far away or with a projectile isn't a whiff
			if (attacking && (!m->getHelpers()[0].empty()
				|| std::abs(m->getPosX()[0] - m->getPosX()[1]) >= 460000)) { ranged = true; }

			if (oppHit && !wasOppHit) { ++out.hits; }
			if (hit && !wasHit) { ++out.taken; }
			if (block && !wasBlock) { ++out.blocks; }
			if (!attacking && wasAttacking && !touched && !ranged) { ++out.whiffs; }
			wasOppHit = oppHit; wasHit = hit; wasBlock = block; wasAttacking = attacking;

			if (learner) {
				auto found = learner->scores.find(Learner::key(replay, i));
				if (found != learner->scores.end()) { out.ratingSum += found->second; ++out.rated; }
			}
		}
		return out;
	}
};
