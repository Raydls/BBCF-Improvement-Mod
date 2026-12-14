#pragma once
// Self-learning: rates the bot's own recorded moves by how they turn out.
// Ratings live in "<bot>.cbr.learn", so the bot file itself never changes.
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <string>
#include <unordered_map>
#include "Metadata.h"
#include "CbrReplayFile.h"

struct Learner {
	std::unordered_map<unsigned long long, float> scores; // -1 bad to 1 good
	std::deque<std::pair<unsigned long long, long>> recent;
	std::string path;
	bool enabled = false;
	bool exploring = false;
	bool dirty = false;
	int variety = 10; // percent of decisions that ignore the ratings
	int wins = 0, losses = 0;
	long frame = 0, lastSave = 0;
	unsigned long long lastKey = 0;
	bool wasOppHit = false, wasHit = false, wasOppBlock = false, wasBlock = false;
	bool wasAttacking = false, touched = false;

	// Identifies a move by its content, so deleting other replays keeps the ratings
	static unsigned long long key(CbrReplayFile& replay, int caseIndex) {
		CbrCase* c = replay.getCase(caseIndex);
		unsigned long long h = 1469598103934665603ULL;
		auto mix = [&h](int v) { h = (h ^ static_cast<unsigned long long>(v)) * 1099511628211ULL; };
		mix(replay.getInputSize());
		mix(c->getStartingIndex());
		for (int i = c->getStartingIndex(); i <= c->getEndIndex(); ++i) { mix(replay.getInput(i)); }
		return h;
	}

	void roll() { exploring = std::rand() % 100 < (variety < 5 ? 5 : variety); }

	// Extra cost for a candidate: none for proven moves, most for failed ones
	float cost(CbrReplayFile& replay, int caseIndex) {
		if (!enabled || exploring) { return 0; }
		auto found = scores.find(key(replay, caseIndex));
		float score = found == scores.end() ? 0 : found->second;
		return 0.15f * (1 - score);
	}

	void forgetRecent() {
		recent.clear();
		lastKey = 0;
		wasOppHit = wasHit = wasOppBlock = wasBlock = wasAttacking = touched = false;
	}

	// Spread a result over the moves of the last second, newest counting most
	void reward(float amount) {
		for (const auto& move : recent) {
			long age = frame - move.second;
			if (age > 60) { continue; }
			float weight = 0.2f * (1 - age / 75.0f);
			float& score = scores[move.first];
			score += weight * (amount - score);
			dirty = true;
		}
	}

	// Call once per frame. aggression above 1 values landing hits, below 1 values safety.
	void step(Metadata* now, float aggression, CbrReplayFile* replay, int caseIndex) {
		if (!enabled) { return; }
		++frame;
		if (replay && caseIndex >= 0 && caseIndex < replay->getCaseBaseLength()) {
			unsigned long long k = key(*replay, caseIndex);
			if (k != lastKey) {
				lastKey = k;
				recent.push_back({ k, frame });
				if (recent.size() > 16) { recent.pop_front(); }
			}
		}
		bool oppHit = now->getHit()[1], hit = now->getHit()[0];
		bool oppBlock = now->getBlocking()[1], block = now->getBlocking()[0];
		bool attacking = now->getAttack()[0];

		if (attacking && !wasAttacking) { touched = false; }
		if (oppHit || oppBlock) { touched = true; }
		if (oppHit && !wasOppHit) { ++wins; reward(clamp(aggression)); }
		if (hit && !wasHit) { ++losses; reward(clamp(-1 / aggression)); }
		if (oppBlock && !wasOppBlock) { reward(0.2f * aggression); }
		if (block && !wasBlock) { reward(-0.1f); }
		if (!attacking && wasAttacking && !touched) { reward(-0.3f); } // whiff

		wasOppHit = oppHit; wasHit = hit; wasOppBlock = oppBlock; wasBlock = block;
		wasAttacking = attacking;
	}

	static float clamp(float v) { return v > 1 ? 1 : (v < -1 ? -1 : v); }

	void save() {
		if (!dirty || path.empty()) { return; }
		std::string temp = path + ".learn.tmp", target = path + ".learn";
		{
			std::ofstream out(temp);
			out << wins << ' ' << losses << '\n';
			for (const auto& s : scores) { out << s.first << ' ' << s.second << '\n'; }
			if (!out.good()) { return; }
		}
		std::remove(target.c_str());
		std::rename(temp.c_str(), target.c_str());
		dirty = false;
		lastSave = frame;
	}

	void load(const std::string& botPath) {
		save();
		path = botPath;
		scores.clear();
		wins = losses = 0;
		forgetRecent();
		std::ifstream in(path + ".learn");
		if (!(in >> wins >> losses)) { wins = losses = 0; return; }
		unsigned long long k;
		float score;
		while (in >> k >> score) { scores[k] = clamp(score); }
	}

	void reset() {
		scores.clear();
		wins = losses = 0;
		forgetRecent();
		dirty = false;
		if (!path.empty()) { std::remove((path + ".learn").c_str()); }
	}
};
