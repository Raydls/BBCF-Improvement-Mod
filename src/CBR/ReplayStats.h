#pragma once
// One way of judging a recording, shared by Manage replays, Select weak and Merge.
// Counted the same way as the bot stats: hits, hits taken, blocks and whiffs.
// Round results don't count, since a good replay can still be a lost round.
#include <cstdlib>
#include <string>
#include "Learning.h"

struct ReplayStats {
	int hits = 0, taken = 0, blocks = 0, whiffs = 0, frames = 0;
	int rated = 0;
	int cases = 0;
	int idleFrames = 0;     // nothing pressed
	int longestHold = 0;    // same direction held with no button
	std::string character;  // who the replay was recorded with
	float ratingSum = 0; // from self-learning

	// -1 to 1. The +2 stops a single lucky hit from ranking as perfect.
	float quality() const {
		float events = static_cast<float>(hits + taken + blocks + whiffs);
		float result = (hits - taken + 0.5f * blocks - 0.5f * whiffs) / (events + 2);
		if (rated > 0) { result = 0.75f * result + 0.25f * (ratingSum / rated); }
		return result;
	}
	bool weak() const { return quality() < -0.05f; }

	// Reasons a recording is likely a mistake. Deliberately picky: anything that
	// hit a few times, or that grades well, is left alone however odd it looks.
	std::string problem(const std::string& botCharacter) const {
		if (!botCharacter.empty() && !character.empty() && character != botCharacter) { return "other character"; }
		if (cases < 3 || frames < 120) { return "too short"; }
		bool proven = hits >= 5 || quality() > 0.25f;
		if (proven) { return ""; }
		if (frames > 600 && idleFrames * 10 > frames * 6) { return "mostly idle"; }
		if (longestHold > 360) { return "stuck holding"; }
		if (frames > 900 && hits + taken + blocks + whiffs == 0) { return "nothing happened"; }
		return "";
	}
	const char* grade() const { return weak() ? "weak" : (quality() > 0.25f ? "good" : "okay"); }

	static ReplayStats of(CbrReplayFile& replay, const Learner* learner) {
		ReplayStats out;
		out.character = replay.getCharNames()[0];
		out.cases = replay.getCaseBaseLength();
		int hold = 0, heldInput = -1;
		for (int i = 0; i < replay.getInputSize(); ++i) {
			int input = replay.getInput(i);
			if (input == 5 || input == 0) { ++out.idleFrames; }
			// A direction on its own, held for a long time
			if (input < 16 && input != 5 && input != 0 && input == heldInput) { ++hold; }
			else { hold = 0; }
			heldInput = input;
			if (hold > out.longestHold) { out.longestHold = hold; }
		}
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
