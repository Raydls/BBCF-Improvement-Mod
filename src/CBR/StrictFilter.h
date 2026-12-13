#pragma once
// Strict recording: drops weak parts of a new recording so bots don't learn them.
// Only the moments the bot can choose from are removed; inputs keep their positions.
#include <cstdlib>
#include <vector>
#include "Metadata.h"
#include "CbrCase.h"

namespace StrictFilter {
	inline bool& enabled() { static bool value = false; return value; }

	// Your own projectiles, traps or summons are active
	inline bool usingProjectile(Metadata* m) {
		return !m->getHelpers()[0].empty();
	}

	inline void apply(std::vector<CbrCase>& cases, const std::vector<int>& input) {
		const int count = static_cast<int>(cases.size());
		if (count == 0) { return; }
		std::vector<bool> keep(count, true);
		auto start = [&](int i) { return cases[i].getStartingIndex(); };

		// 1. Standing around doing nothing for more than 4 seconds
		int i = 0;
		while (i < count) {
			int j = i;
			int frames = 0;
			while (j < count) {
				bool idle = !usingProjectile(cases[j].getMetadata());
				for (int f = start(j); idle && f <= cases[j].getEndIndex() && f < static_cast<int>(input.size()); ++f) {
					if (input[f] != 5) { idle = false; break; }
				}
				if (!idle) { break; }
				frames += cases[j].getEndIndex() - start(j) + 1;
				++j;
			}
			if (frames > 240) {
				for (int k = i; k < j; ++k) { keep[k] = false; }
			}
			i = j > i ? j : i + 1;
		}

		// 2. Close range attacks that touched nothing. Far ones are kept as zoning.
		i = 0;
		while (i < count) {
			if (cases[i].getMetadata()->getNeutral()[0]) { ++i; continue; }
			int j = i;
			bool attacked = false;
			while (j < count && !cases[j].getMetadata()->getNeutral()[0]) {
				attacked = attacked || cases[j].getMetadata()->getAttack()[0];
				++j;
			}
			Metadata* first = cases[i].getMetadata();
			bool close = std::abs(first->getPosX()[0] - first->getPosX()[1]) < 460000;
			if (attacked && close) {
				bool contact = false;
				// Look a second past the move so late hits and projectiles count
				for (int k = i; k < count && start(k) <= start(j - 1) + 60; ++k) {
					Metadata* m = cases[k].getMetadata();
					// Projectile play is kept even when it misses
					if (usingProjectile(m) || m->getHit()[1] || m->getBlocking()[1]) { contact = true; break; }
				}
				if (!contact) {
					for (int k = i; k < j; ++k) { keep[k] = false; }
				}
			}
			i = j;
		}

		// 3. What was done just before getting hit
		for (int hit = 1; hit < count; ++hit) {
			if (!cases[hit].getMetadata()->getHit()[0] || cases[hit - 1].getMetadata()->getHit()[0]) { continue; }
			for (int k = hit - 1; k >= 0 && start(k) >= start(hit) - 40; --k) {
				Metadata* m = cases[k].getMetadata();
				bool zoning = usingProjectile(m) ||
					(m->getAttack()[0] && std::abs(m->getPosX()[0] - m->getPosX()[1]) >= 460000);
				if (!zoning && !m->getBlocking()[0] && !m->getHit()[0]) { keep[k] = false; }
			}
		}

		std::vector<CbrCase> result;
		for (int k = 0; k < count; ++k) {
			if (!keep[k]) { continue; }
			// Don't force a sequence to continue across a removed part
			if (cases[k].getInputBufferSequence() && (k + 1 >= count || !keep[k + 1])) {
				cases[k].setInputBufferSequence(false);
			}
			result.push_back(cases[k]);
		}
		cases.swap(result);
	}
}
