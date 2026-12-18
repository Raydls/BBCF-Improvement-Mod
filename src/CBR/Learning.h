#pragma once
// Self-learning: rates the bot's own recorded moves by how they turn out.
// Ratings live in "<bot>.cbr.learn", so the bot file itself never changes.
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>
#include "Metadata.h"
#include "CbrReplayFile.h"

// Results of a bot's fights, kept separately for Self-learn off [0] and on [1]
struct BotStats {
	struct Record {
		int roundsWon = 0, roundsLost = 0, matchesWon = 0, matchesLost = 0;
		int hits = 0, taken = 0, blocks = 0, whiffs = 0;
	};
	Record record[2];
	std::string recent; // latest rounds, W or L
	int styleWon[8] = {}, styleLost[8] = {}; // rounds by the style in use, see Personality::Style

	void addRound(bool learning, bool won, int style = 0) {
		if (style >= 0 && style < 8) { (won ? styleWon[style] : styleLost[style])++; }
		(won ? record[learning].roundsWon : record[learning].roundsLost)++;
		recent += won ? 'W' : 'L';
		if (recent.size() > 20) { recent.erase(0, recent.size() - 20); }
	}

	static std::string ratio(const char* label, int won, int lost) {
		char text[64];
		int total = won + lost;
		std::snprintf(text, sizeof(text), "%s %d-%d (%d%%)", label, won, lost, total ? won * 100 / total : 0);
		return text;
	}

	std::vector<std::string> lines() const {
		std::vector<std::string> out;
		for (int on = 1; on >= 0; --on) {
			const Record& r = record[on];
			if (r.roundsWon + r.roundsLost + r.hits + r.taken + r.blocks + r.whiffs == 0) { continue; }
			out.push_back(on ? "Self-learn ON" : "Self-learn OFF");
			out.push_back(ratio("  Rounds", r.roundsWon, r.roundsLost));
			out.push_back(ratio("  Matches", r.matchesWon, r.matchesLost));
			out.push_back(ratio("  Hits / taken", r.hits, r.taken));
			int attacks = r.blocks + r.taken;
			out.push_back("  Blocks " + std::to_string(r.blocks) + " (" + std::to_string(attacks ? r.blocks * 100 / attacks : 0) + "% of attacks)");
			out.push_back("  Whiffs " + std::to_string(r.whiffs));
		}
		static const char* const styleNames[] = { "Normal", "Random", "Auto", "Aggressive", "Careful", "Counter", "Zoning", "Defense" };
		bool anyStyle = false;
		for (int s = 0; s < 8; ++s) {
			if (styleWon[s] + styleLost[s] == 0) { continue; }
			if (!anyStyle) { out.push_back("Rounds by style"); anyStyle = true; }
			out.push_back(ratio((std::string("  ") + styleNames[s]).c_str(), styleWon[s], styleLost[s]));
		}
		if (!recent.empty()) {
			int won = 0;
			for (char c : recent) { won += c == 'W'; }
			out.push_back("Last " + std::to_string(recent.size()) + " rounds: " + std::to_string(won * 100 / static_cast<int>(recent.size())) + "% won");
		}
		if (out.empty()) { out.push_back("No fights recorded yet"); }
		return out;
	}

	void load(const std::string& botPath) {
		*this = BotStats();
		std::ifstream in(botPath + ".stats");
		for (Record& r : record) {
			in >> r.roundsWon >> r.roundsLost >> r.matchesWon >> r.matchesLost >> r.hits >> r.taken >> r.blocks >> r.whiffs;
		}
		if (!in) { *this = BotStats(); return; }
		// "-" stands in for an empty list so the next entry can't be mistaken for it
		std::string token;
		if (in >> token) {
			if (token != "styles") {
				recent = token == "-" ? "" : token;
				token.clear();
				in >> token;
			}
			if (token == "styles") {
				for (int s = 0; s < 8; ++s) { in >> styleWon[s] >> styleLost[s]; }
				if (!in) { for (int s = 0; s < 8; ++s) { styleWon[s] = styleLost[s] = 0; } }
			}
		}
	}

	void save(const std::string& botPath) const {
		std::ofstream out(botPath + ".stats");
		for (const Record& r : record) {
			out << r.roundsWon << ' ' << r.roundsLost << ' ' << r.matchesWon << ' ' << r.matchesLost << ' '
				<< r.hits << ' ' << r.taken << ' ' << r.blocks << ' ' << r.whiffs << '\n';
		}
		out << (recent.empty() ? "-" : recent) << '\n';
		out << "styles";
		for (int s = 0; s < 8; ++s) { out << ' ' << styleWon[s] << ' ' << styleLost[s]; }
		out << '\n';
	}
};

struct Learner {
	BotStats stats;
	bool readOnly = false; // the other side owns this bot's files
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
		++frame;
		if (enabled && replay && caseIndex >= 0 && caseIndex < replay->getCaseBaseLength()) {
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
		BotStats::Record& record = stats.record[enabled];
		if (oppHit && !wasOppHit) { ++record.hits; dirty = true; if (enabled) { ++wins; reward(clamp(aggression)); } }
		if (hit && !wasHit) { ++record.taken; dirty = true; if (enabled) { ++losses; reward(clamp(-1 / aggression)); } }
		if (oppBlock && !wasOppBlock) { reward(0.2f * aggression); }
		if (block && !wasBlock) { ++record.blocks; dirty = true; reward(-0.1f); }
		if (!attacking && wasAttacking && !touched) { ++record.whiffs; dirty = true; reward(-0.3f); }

		wasOppHit = oppHit; wasHit = hit; wasOppBlock = oppBlock; wasBlock = block;
		wasAttacking = attacking;
	}

	static float clamp(float v) { return v > 1 ? 1 : (v < -1 ? -1 : v); }

	void save() {
		if (!dirty || path.empty() || readOnly) { return; }
		stats.save(path);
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
		stats.load(path);
		dirty = false;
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
		dirty = true; // keeps any stats not yet saved
		if (!path.empty()) { std::remove((path + ".learn").c_str()); }
	}
};
