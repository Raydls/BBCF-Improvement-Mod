#pragma once
// Self-learning: rates the bot's own recorded moves by how they turn out.
// Ratings live in "<bot>.cbr.learn", so the bot file itself never changes.
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <sstream>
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
	// Plays worth noting: hits after the opponent's attack ended, hits on an airborne or downed
	// opponent, attacks survived by blocking, hits that followed a successful approach, and idling
	int punishes = 0, antiAirs = 0, defended = 0, approaches = 0, okizeme = 0, stalls = 0;
	// Projectile hits, throws landed, distance held (zoners), and combos worth a third of the health bar
	int shots = 0, throws = 0, spaced = 0, bigCombos = 0;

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
		if (shots + throws + spaced + bigCombos > 0) {
			out.push_back("  Projectile hits " + std::to_string(shots) + ", throws " + std::to_string(throws));
			out.push_back("  Distance held " + std::to_string(spaced) + ", big combos " + std::to_string(bigCombos));
		}
		if (punishes + antiAirs + defended + approaches + okizeme > 0) {
			out.push_back("Plays");
			out.push_back("  Punishes " + std::to_string(punishes) + ", anti-airs " + std::to_string(antiAirs));
			out.push_back("  Attacks survived " + std::to_string(defended) + ", approaches landed " + std::to_string(approaches));
			out.push_back("  Wake-up hits " + std::to_string(okizeme) + ", stalled " + std::to_string(stalls));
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
				in.clear();
				token.clear();
				in >> token;
			}
			if (token == "plays") {
				in >> punishes >> antiAirs >> defended >> approaches >> okizeme >> stalls;
				if (!in) { punishes = antiAirs = defended = approaches = okizeme = stalls = 0; }
				// Newer files carry four more
				in >> shots >> throws >> spaced >> bigCombos;
				if (!in) { shots = throws = spaced = bigCombos = 0; }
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
		out << "plays " << punishes << ' ' << antiAirs << ' ' << defended << ' ' << approaches << ' ' << okizeme << ' ' << stalls << ' '
			<< shots << ' ' << throws << ' ' << spaced << ' ' << bigCombos << '\n';
	}
};

// How a bot plays decides what its results are worth: a zoner doesn't want to close the distance,
// a rushdown character does. Auto works it out from the bot's own recordings.
namespace Role {
	enum { Auto = 0, Balanced, Rushdown, Zoner, Grappler };
	const char* const comboItems = "Auto\0Balanced\0Rushdown\0Zoner\0Grappler\0";
	inline const char* name(int role) {
		static const char* const names[] = { "Auto", "Balanced", "Rushdown", "Zoner", "Grappler" };
		return role >= 0 && role <= Grappler ? names[role] : "Balanced";
	}
}

struct RoleGuess {
	int role = Role::Balanced;
	int closePercent = 0, rangedPercent = 0, throwPercent = 0;
};

inline bool nameHas(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }

inline RoleGuess guessRole(std::vector<CbrReplayFile>& replays) {
	long frames = 0, closeFrames = 0, attacks = 0, ranged = 0, throwsSeen = 0;
	for (auto& replay : replays) {
		for (int i = 0; i < replay.getCaseBaseLength(); ++i) {
			CbrCase* c = replay.getCase(i);
			Metadata* m = c->getMetadata();
			int length = c->getEndIndex() - c->getStartingIndex() + 1;
			int gap = std::abs(m->getPosX()[0] - m->getPosX()[1]);
			frames += length;
			if (gap < 150000) { closeFrames += length; }
			if (!m->getAttack()[0]) { continue; }
			++attacks;
			std::string action = m->getCurrentAction()[0];
			if (nameHas(action, "Throw")) { ++throwsSeen; }
			// A projectile out, a shot, or an attack thrown from far away
			if (!m->getHelpers()[0].empty() || nameHas(action, "Shot") || gap >= 320000) { ++ranged; }
		}
	}
	RoleGuess guess;
	if (frames == 0 || attacks == 0) { return guess; }
	guess.closePercent = static_cast<int>(closeFrames * 100 / frames);
	guess.rangedPercent = static_cast<int>(ranged * 100 / attacks);
	guess.throwPercent = static_cast<int>(throwsSeen * 100 / attacks);
	if (guess.rangedPercent >= 30 && guess.closePercent < 50) { guess.role = Role::Zoner; }
	else if (guess.throwPercent >= 15) { guess.role = Role::Grappler; }
	else if (guess.closePercent >= 60 && guess.rangedPercent < 15) { guess.role = Role::Rushdown; }
	return guess;
}

struct Learner {
	// A decision the bot made, kept so a result can be credited to it
	struct Decision { unsigned long long key, situationKey; long frame; };

	BotStats stats;
	bool readOnly = false; // the other side owns this bot's files
	int role = Role::Auto; // the setting, and what Auto decided from the recordings
	RoleGuess guess;
	// Ratings from -1 (bad) to 1 (good). A move has a general rating, and one for each situation it was used in.
	std::unordered_map<unsigned long long, float> scores;
	std::unordered_map<unsigned long long, int> counts; // how often each situation rating was updated
	std::deque<Decision> recent;
	std::string path;
	bool enabled = false;
	bool exploring = false;
	bool dirty = false;
	int variety = 10; // percent of decisions that ignore the ratings
	int wins = 0, losses = 0;
	long frame = 0, lastSave = 0;
	unsigned long long lastKey = 0;
	int situation = 0; // see step()
	bool wasOppHit = false, wasHit = false, wasOppBlock = false, wasBlock = false;
	bool wasAttacking = false, touched = false, wasOppAttacking = false;
	long defenseFrom = 0;     // when the opponent's latest attack started
	long oppAttackEnded = 0;  // when it ended
	long blockedAt = 0;       // a block waiting to be judged
	long approachFrame = 0;   // when the bot last closed the distance
	long lastEvent = 0;       // last hit, block or whiff, to notice idling
	long pendingWhiff = 0;    // an attack that ended far away or with a projectile out, still being judged
	long farSince = 0;        // how long the bot has held its distance
	long comboStart = 0, takenStart = 0;
	int comboOppHp = 0, takenSelfHp = 0, lastOppHp = 10000, lastSelfHp = 10000;
	int lastBand = 0;

	int effectiveRole() const { return role == Role::Auto ? guess.role : role; }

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

	// The same move in a different situation is a different rating
	static unsigned long long situational(unsigned long long k, int situation) {
		return k ^ ((static_cast<unsigned long long>(situation) + 1) * 0x9E3779B97F4A7C15ULL);
	}

	void roll() { exploring = std::rand() % 100 < (variety < 5 ? 5 : variety); }

	// Extra cost for a candidate: none for proven moves, most for failed ones. The rating for the
	// situation we're in counts for more the more results it has behind it.
	float cost(CbrReplayFile& replay, int caseIndex) {
		if (!enabled || exploring) { return 0; }
		unsigned long long k = key(replay, caseIndex);
		auto general = scores.find(k);
		float score = general == scores.end() ? 0 : general->second;
		unsigned long long sk = situational(k, situation);
		auto here = scores.find(sk);
		auto seen = counts.find(sk);
		if (here != scores.end() && seen != counts.end()) {
			float weight = seen->second / (seen->second + 3.0f);
			score = general == scores.end() ? here->second : (1 - weight) * score + weight * here->second;
		}
		return 0.15f * (1 - score);
	}

	void forgetRecent() {
		recent.clear();
		lastKey = 0;
		wasOppHit = wasHit = wasOppBlock = wasBlock = wasAttacking = touched = wasOppAttacking = false;
		defenseFrom = oppAttackEnded = blockedAt = approachFrame = pendingWhiff = farSince = comboStart = takenStart = 0;
		lastEvent = frame;
	}

	// Spread a result over the decisions made since a given frame, newest counting most
	void rewardSince(float amount, long since, int window = 60) {
		for (const auto& move : recent) {
			long age = frame - move.frame;
			if (age > window || move.frame < since) { continue; }
			float weight = 0.2f * (1 - age / (window + 15.0f));
			float& score = scores[move.key];
			score += weight * (amount - score);
			float& here = scores[move.situationKey];
			here += weight * (amount - here);
			++counts[move.situationKey];
			dirty = true;
		}
	}
	void reward(float amount) { rewardSince(amount, 0, 60); }

	// What a whole combo was worth, by the health it took. About 1500 is an ordinary hit or two.
	static float damageBonus(int damage) {
		float v = (damage - 1500) / 4000.0f;
		return v < -0.2f ? -0.2f : (v > 0.6f ? 0.6f : v);
	}

	// Call once per frame. aggression above 1 values landing hits, below 1 values safety.
	void step(Metadata* now, float aggression, CbrReplayFile* replay, int caseIndex) {
		++frame;
		bool oppHit = now->getHit()[1], hit = now->getHit()[0];
		bool oppBlock = now->getBlocking()[1], block = now->getBlocking()[0];
		bool attacking = now->getAttack()[0], oppAttacking = now->getAttack()[1];
		bool oppAir = now->getAir()[1], selfAir = now->getAir()[0], oppDown = now->getWakeup()[1];
		bool shotOut = !now->getHelpers()[0].empty();
		std::string action = now->getCurrentAction()[0];
		int myRole = effectiveRole();
		int oppHp = now->healthMeter[1], selfHp = now->healthMeter[0];

		// The situation: how far apart, what the opponent is doing, and whether we're airborne
		int gap = std::abs(now->getPosX()[0] - now->getPosX()[1]);
		int band = gap < 150000 ? 0 : (gap < 320000 ? 1 : 2);
		int opponentState = oppDown ? 3 : oppAir ? 2 : oppAttacking ? 1 : oppBlock ? 4 : 0;
		situation = band + 3 * opponentState + 15 * (selfAir ? 1 : 0);

		if (enabled && replay && caseIndex >= 0 && caseIndex < replay->getCaseBaseLength()) {
			unsigned long long k = key(*replay, caseIndex);
			if (k != lastKey) {
				lastKey = k;
				recent.push_back({ k, situational(k, situation), frame });
				if (recent.size() > 24) { recent.pop_front(); }
			}
		}

		if (oppAttacking && !wasOppAttacking) { defenseFrom = frame; }
		if (!oppAttacking && wasOppAttacking) { oppAttackEnded = frame; }
		// Closing the distance without being hit counts as an approach
		if (band < lastBand && !hit) { approachFrame = frame; }
		lastBand = band;

		if (attacking && !wasAttacking) { touched = false; }
		if (oppHit || oppBlock) { touched = true; }
		BotStats::Record& record = stats.record[enabled];

		if (oppHit && !wasOppHit) {
			++record.hits;
			lastEvent = frame;
			dirty = true;
			comboStart = frame;
			comboOppHp = lastOppHp;
			bool punish = oppAttackEnded > 0 && frame - oppAttackEnded <= 45;
			bool approach = approachFrame > 0 && frame - approachFrame <= 90;
			bool shot = shotOut || nameHas(action, "Shot");
			bool thrown = nameHas(action, "Throw");
			if (punish) { ++stats.punishes; }
			if (oppAir) { ++stats.antiAirs; }
			if (oppDown) { ++stats.okizeme; }
			if (approach) { ++stats.approaches; }
			if (shot) { ++stats.shots; }
			if (thrown) { ++stats.throws; }
			if (enabled) {
				++wins;
				reward(clamp(aggression));
				if (punish) { rewardSince(0.4f, 0); }
				if (oppAir) { rewardSince(0.4f, 0); }
				if (oppDown) { rewardSince(0.3f, 0); }
				// A zoner doesn't want to close in, so only the others are paid for approaching
				if (approach && myRole != Role::Zoner) {
					rewardSince((myRole == Role::Rushdown ? 0.45f : 0.35f), approachFrame - 30, 120);
				}
				if (shot && myRole == Role::Zoner) { rewardSince(0.3f, 0); }
				if (thrown && myRole == Role::Grappler) { rewardSince(0.3f, 0, 90); }
			}
			if (approach) { approachFrame = 0; }
		}
		// The opponent is free again, so the combo is over: its damage says how good it was
		if (!oppHit && wasOppHit && comboStart > 0) {
			int damage = comboOppHp - oppHp;
			if (damage > 0) {
				if (damage >= 3500) { ++stats.bigCombos; }
				if (enabled) { rewardSince(damageBonus(damage), comboStart - 30, 240); }
				dirty = true;
			}
			comboStart = 0;
		}
		if (hit && !wasHit) {
			++record.taken;
			lastEvent = frame;
			dirty = true;
			blockedAt = 0; // an attack that gets through isn't a defense
			takenStart = frame;
			takenSelfHp = lastSelfHp;
			if (enabled) {
				++losses;
				reward(clamp(-1 / aggression));
				// What was chosen once the opponent's attack began is what failed to deal with it
				if (defenseFrom > 0 && frame - defenseFrom <= 40) { rewardSince(-0.3f, defenseFrom); }
			}
			approachFrame = 0;
		}
		if (!hit && wasHit && takenStart > 0) {
			int damage = takenSelfHp - selfHp;
			if (damage > 1500 && enabled) { rewardSince(-damageBonus(damage), takenStart - 30, 240); }
			takenStart = 0;
		}
		if (oppBlock && !wasOppBlock) { lastEvent = frame; if (enabled) { reward(0.2f * aggression); } }
		if (block && !wasBlock) {
			++record.blocks;
			lastEvent = frame;
			blockedAt = frame;
			dirty = true;
		}
		// A block with no hit in the next 40 frames was a successful defense
		if (blockedAt > 0 && frame - blockedAt > 40) {
			++stats.defended;
			dirty = true;
			if (enabled) { rewardSince(0.3f, defenseFrom > 0 && blockedAt - defenseFrom <= 90 ? defenseFrom : blockedAt - 20, 90); }
			blockedAt = 0;
		}
		// An attack that ended without touching. From far away, or with a projectile still out,
		// it may yet connect, so it gets a few seconds before it counts as a whiff.
		if (!attacking && wasAttacking && !touched) {
			if (shotOut || gap >= 320000) { pendingWhiff = frame; }
			else {
				++record.whiffs;
				lastEvent = frame;
				dirty = true;
				if (enabled) { reward(-0.3f); }
			}
		}
		if (pendingWhiff > 0) {
			if (oppHit || oppBlock) { pendingWhiff = 0; }
			else if (frame - pendingWhiff > 90 && !shotOut) {
				++record.whiffs;
				lastEvent = frame;
				dirty = true;
				if (enabled) { reward(-0.3f); }
				pendingWhiff = 0;
			}
		}
		// Staying out of reach without being hit is what a zoner is after
		if (band == 2 && !hit && !oppHit) {
			if (farSince == 0) { farSince = frame; }
			else if (frame - farSince > 150) {
				if (myRole == Role::Zoner) {
					++stats.spaced;
					dirty = true;
					if (enabled) { rewardSince(0.1f, farSince, 150); }
				}
				farSince = frame;
			}
		}
		else { farSince = 0; }
		// Five seconds of nothing while not under pressure. A zoner is allowed to wait.
		if (myRole != Role::Zoner && frame - lastEvent > 300 && !oppAttacking && band >= 1 && now->getNeutral()[0]) {
			++stats.stalls;
			lastEvent = frame;
			dirty = true;
			if (enabled) { rewardSince(-0.1f, 0, 400); } // the decision may be many seconds old
		}

		wasOppHit = oppHit; wasHit = hit; wasOppBlock = oppBlock; wasBlock = block;
		wasAttacking = attacking; wasOppAttacking = oppAttacking;
		lastOppHp = oppHp; lastSelfHp = selfHp;
	}

	static float clamp(float v) { return v > 1 ? 1 : (v < -1 ? -1 : v); }

	void save() {
		if (!dirty || path.empty() || readOnly) { return; }
		stats.save(path);
		std::string temp = path + ".learn.tmp", target = path + ".learn";
		{
			std::ofstream out(temp);
			out << wins << ' ' << losses << '\n';
			for (const auto& s : scores) {
				auto seen = counts.find(s.first);
				// Situation ratings are only kept once they have more than one result behind them
				if (seen != counts.end() && seen->second < 2) { continue; }
				out << s.first << ' ' << s.second;
				if (seen != counts.end()) { out << ' ' << seen->second; }
				out << '\n';
			}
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
		counts.clear();
		wins = losses = 0;
		forgetRecent();
		std::ifstream in(path + ".learn");
		if (!(in >> wins >> losses)) { wins = losses = 0; return; }
		std::string line;
		std::getline(in, line); // the rest of the first line
		while (std::getline(in, line)) {
			std::istringstream fields(line);
			unsigned long long k;
			float score;
			int seen = 0;
			if (!(fields >> k >> score)) { continue; }
			scores[k] = clamp(score);
			// Files from before situations existed have no count, and they are all general ratings
			if (fields >> seen) { counts[k] = seen; }
		}
	}

	void reset() {
		scores.clear();
		counts.clear();
		wins = losses = 0;
		forgetRecent();
		dirty = true; // keeps any stats not yet saved
		if (!path.empty()) { std::remove((path + ".learn").c_str()); }
	}
};
