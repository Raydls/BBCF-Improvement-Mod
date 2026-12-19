#pragma once
// Combo routes: once a route's first move hits, the bot enters the rest itself.
// It tries different timings for each link and keeps the ones that connect.
#include <cctype>
#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

struct ComboRunner {
	// Practice: walks up to the dummy, throws a starter, runs a route, and starts over
	struct Drill {
		int range = 150000; // how close to stand before throwing a starter
		int settle = 0, wait = 0;
		std::vector<int> queue;
		int attemptsAtThrow = -1;
		int thrown = 0, landed = 0, whiffed = 0;
		bool throwing = false;

		void reset() { queue.clear(); settle = wait = 0; attemptsAtThrow = -1; throwing = false; }

		// True while the drill is driving the bot
		bool step(const std::vector<std::string>& starters, bool selfFree, bool selfBusy, bool oppFree,
			int distance, bool facingLeft, int routeAttempts, int& input) {
			if (selfBusy) { reset(); return false; } // hurt or blocking: the normal logic takes over
			if (!queue.empty()) {
				input = queue.front();
				queue.erase(queue.begin());
				if (facingLeft) { input = mirror(input); }
				return true;
			}
			input = 5;
			if (!selfFree) { return true; } // still recovering
			if (throwing) {
				// The starter is over. If no route began, it missed, so stand closer next time.
				throwing = false;
				if (routeAttempts == attemptsAtThrow) { ++whiffed; range = range > 72000 ? range - 12000 : 60000; }
				else { ++landed; range = range < 199500 ? range + 500 : 200000; }
				settle = 0;
			}
			if (!oppFree && wait < 240) { ++wait; return true; }
			wait = 0;
			if (settle < 20) { ++settle; return true; }
			if (distance > range) { input = facingLeft ? 4 : 6; return true; }
			if (starters.empty()) { return false; }
			queue = frames(starters[std::rand() % starters.size()]);
			attemptsAtThrow = routeAttempts;
			throwing = true;
			++thrown;
			return true;
		}
	};
	Drill drill;
	bool practice = false;      // set from the menu, Training only
	int practiceTarget = 90;    // stop once the last 30 tries reach this percent
	bool practiceDone = false;
	std::vector<char> recent;   // the last 30 finished tries, 1 for a full combo

	void noteResult(bool finished) {
		recent.push_back(finished ? 1 : 0);
		if (recent.size() > 30) { recent.erase(recent.begin()); }
		if (practice && recent.size() >= 30 && recentPercent() >= practiceTarget) { practiceDone = true; }
	}
	int recentPercent() const {
		if (recent.empty()) { return 0; }
		int good = 0;
		for (char r : recent) { good += r; }
		return good * 100 / static_cast<int>(recent.size());
	}

	// The normals the routes start with
	std::vector<std::string> starters() const {
		std::vector<std::string> out;
		for (const auto& route : routes) {
			if (route.size() > 1 && std::find(out.begin(), out.end(), route[0]) == out.end()) { out.push_back(route[0]); }
		}
		return out;
	}

	bool drive(bool selfFree, bool selfBusy, bool oppFree, int distance, bool facingLeft, int& input) {
		if (!practice || !enabled) { drill.reset(); return false; }
		if (route >= 0 || watching) { return false; }
		return drill.step(starters(), selfFree, selfBusy, oppFree, distance, facingLeft, attempts, input);
	}

	struct Tally { int tries = 0, good = 0; };
	std::vector<std::vector<std::string>> routes;
	std::vector<int> needsHeat; // percent of heat a route needs, per route
	std::vector<std::string> skipped; // lines that couldn't be read
	std::map<std::string, Tally> tallies; // route|step|delay
	std::string path;
	bool enabled = false, dirty = false;
	bool readOnly = false; // the other side owns this bot's files
	int attempts = 0, completed = 0;
	// Misses in a row for a recorded follow-up, and for the route standing in for it
	struct Memory { int follow = 0, route = 0; };
	std::map<unsigned long long, Memory> memory;
	unsigned long long followKey = 0; // the follow-up being watched or replaced
	bool watching = false;
	int watchAge = 0;

	// the combo in progress
	int route = -1, step = 0, delay = 0, waiting = 0, age = 0;
	int curAlt = 0; // which candidate of the current link is being tried
	std::vector<int> queue;
	std::string lastAction;
	bool mirrored = false;

	// "214A" -> the directions and button for each frame, as seen facing right.
	// Several buttons can follow the motion, such as 5BC.
	static std::vector<int> frames(std::string move) {
		std::vector<int> out;
		for (char& c : move) { c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
		size_t split = move.find_first_of("ABCD");
		if (split == std::string::npos || split == 0) { return out; }
		int button = 0;
		for (size_t i = split; i < move.size(); ++i) {
			if (move[i] == 'A') { button |= 16; }
			else if (move[i] == 'B') { button |= 32; }
			else if (move[i] == 'C') { button |= 64; }
			else if (move[i] == 'D') { button |= 128; }
			else { return std::vector<int>(); }
		}
		std::string motion = move.substr(0, split);
		for (char c : motion) {
			if (c < '1' || c > '9') { return std::vector<int>(); }
		}
		for (size_t i = 0; i + 1 < motion.size(); ++i) {
			out.push_back(motion[i] - '0');
			out.push_back(motion[i] - '0');
		}
		int last = motion.back() - '0';
		out.push_back(last); // button released, so the press registers
		out.push_back(last + button);
		out.push_back(last + button);
		return out;
	}

	// A link can list candidates, such as 236A|214A|623A. The bot finds which one connects.
	static std::vector<std::string> alternatives(const std::string& token) {
		std::vector<std::string> out;
		std::string part;
		std::istringstream stream(token);
		while (std::getline(stream, part, '|')) { out.push_back(part); }
		return out;
	}

	static int mirror(int input) {
		int direction = input % 16;
		if (direction % 3 == 0) { input -= 2; }
		else if (direction % 3 == 1) { input += 2; }
		return input;
	}

	// What works after a move is the same whichever route it appears in, so routes share it
	std::string tallyKey(int alt, int candidate) const {
		std::string key = routes[route][step - 1] + ">" + routes[route][step] + "|";
		if (alt > 0) { key += "a" + std::to_string(alt) + ":"; }
		return key + std::to_string(candidate);
	}

	// Whether a candidate is a real move for this character, wherever it is used
	std::string altKey(int alt) const {
		return "A:" + routes[route][step] + "|" + std::to_string(alt);
	}

	std::string routeName(int index) const {
		std::string name = "R:";
		for (const auto& move : routes[index]) { name += move + ","; }
		return name;
	}

	// Routes that finish more often are used more. Untried ones count as even odds.
	int pickRoute(const std::vector<int>& matches) {
		if (std::rand() % 100 < 15) { return matches[std::rand() % matches.size()]; }
		int best = matches[0];
		float bestRate = -1;
		for (int index : matches) {
			Tally t = tallies[routeName(index)];
			float rate = (t.good + 1.0f) / (t.tries + 2.0f) + (std::rand() % 100) / 10000.0f;
			if (rate > bestRate) { bestRate = rate; best = index; }
		}
		return best;
	}

	// The routes tried so far, best first, for the menu
	std::vector<std::string> summary(size_t most) const {
		std::vector<std::pair<float, std::string>> ranked;
		for (int i = 0; i < static_cast<int>(routes.size()); ++i) {
			auto found = tallies.find(routeName(i));
			if (found == tallies.end() || found->second.tries == 0) { continue; }
			std::string text;
			for (const auto& move : routes[i]) { text += move + " "; }
			int pct = found->second.good * 100 / found->second.tries;
			ranked.push_back({ -static_cast<float>(pct), text + " " + std::to_string(found->second.good) + "/" + std::to_string(found->second.tries) });
		}
		std::sort(ranked.begin(), ranked.end());
		std::vector<std::string> out;
		for (const auto& r : ranked) { if (out.size() < most) { out.push_back(r.second); } }
		return out;
	}

	// Candidates are judged across every link that lists them, timings per link. Early timings
	// come first because a cancel works as soon as the hit lands.
	void pickLink(int& alt, int& pickedDelay) {
		static const int early[] = { 1, 2, 3, 5, 7, 10 };
		int alts = static_cast<int>(alternatives(routes[route][step]).size());
		std::vector<int> tries(alts, 0), good(alts, 0);
		bool proven = false;
		for (int a = 0; a < alts; ++a) {
			auto found = tallies.find(altKey(a));
			if (found == tallies.end()) { continue; }
			tries[a] = found->second.tries;
			good[a] = found->second.good;
			if (tries[a] >= 2 && good[a] >= 1) { proven = true; }
		}
		int least = 0;
		for (int a = 1; a < alts; ++a) { if (tries[a] < tries[least]) { least = a; } }

		alt = 0;
		if (alts > 1) {
			if ((!proven && tries[least] < 2) || std::rand() % 100 < 6) {
				alt = least; // not known yet, or a re-test now and then
			}
			else {
				float bestRate = -1;
				for (int a = 0; a < alts; ++a) {
					// Earlier candidates are the more common inputs, so they win ties
					float rate = (good[a] + 1.0f) / (tries[a] + 2.0f) - 0.0005f * a;
					if (rate > bestRate) { bestRate = rate; alt = a; }
				}
			}
		}

		int total = 0;
		for (int d = 0; d <= 24; ++d) {
			auto found = tallies.find(tallyKey(alt, d));
			if (found != tallies.end()) { total += found->second.tries; }
		}
		if (total < 6) {
			pickedDelay = early[std::rand() % 6];
			return;
		}
		int best = 1;
		float bestRate = -1;
		for (int d = 0; d <= 24; ++d) {
			auto found = tallies.find(tallyKey(alt, d));
			if (found == tallies.end() || found->second.tries == 0) { continue; }
			// A little in favor of earlier timings, which are less likely to drop
			float rate = (found->second.good + 1.0f) / (found->second.tries + 2.0f) - 0.002f * d;
			if (rate > bestRate) { bestRate = rate; best = d; }
		}
		int chance = bestRate >= 0.85f ? 3 : 12;
		if (std::rand() % 100 < chance) {
			static const int offsets[] = { -2, -1, 1, 2 };
			best += offsets[std::rand() % 4];
			if (best < 0) { best = 0; }
			if (best > 24) { best = 24; }
		}
		pickedDelay = best;
	}

	void abort() { route = -1; queue.clear(); watching = false; followKey = 0; }

	// Two route misses in a row and the recording gets its turn again
	void routeResult(bool hit) {
		if (!followKey) { return; }
		Memory& m = memory[followKey];
		if (hit) { m.route = 0; }
		else if (++m.route >= 2) { m = Memory(); }
		dirty = true;
	}

	// Did the recorded combo connect? One success clears its misses.
	void watch(bool newHit, bool selfHit, bool opponentHit, const std::string& action) {
		++watchAge;
		if (newHit && action != lastAction) {
			memory[followKey].follow = 0;
			dirty = true;
			watching = false;
		}
		else if (selfHit) {
			watching = false; // interrupted, so it says nothing about the combo
		}
		else if (watchAge > 60 || (watchAge > 8 && !opponentHit)) {
			++memory[followKey].follow;
			dirty = true;
			watching = false;
		}
	}

	void forget() {
		abort();
		tallies.clear();
		memory.clear();
		attempts = completed = 0;
		dirty = true;
	}

	void finishLink(bool hit) {
		Tally& t = tallies[tallyKey(curAlt, delay)];
		++t.tries;
		if (hit) { ++t.good; }
		Tally& a = tallies[altKey(curAlt)];
		++a.tries;
		if (hit) { ++a.good; }
		dirty = true;
	}

	void nextLink() {
		pickLink(curAlt, delay);
		waiting = delay;
		age = 0;
		queue.clear();
	}

	// Call once per frame. Returns true while the combo controls the bot.
	// recorded identifies the recording's own follow-up to this hit, or 0 if it has none.
	bool update(bool newHit, bool selfHit, bool opponentHit, const std::string& action, bool facingLeft,
		unsigned long long recorded, int heat, int& input) {
		if (!enabled) { abort(); return false; }
		if (route < 0) {
			if (watching) {
				watch(newHit, selfHit, opponentHit, action);
				return false;
			}
			if (!newHit || selfHit) { return false; }
			std::vector<int> matches;
			for (int i = 0; i < static_cast<int>(routes.size()); ++i) {
				if (routes[i].size() > 1 && action == "NmlAtk" + routes[i][0] && heat >= needsHeat[i] * 100) { matches.push_back(i); }
			}
			if (matches.empty()) { return false; }
			// Your recorded combo goes first until it has missed twice in a row
			followKey = recorded;
			if (recorded && memory[recorded].follow < 2) {
				watching = true;
				watchAge = 0;
				lastAction = action;
				return false;
			}
			route = pickRoute(matches);
			mirrored = facingLeft;
			lastAction = action;
			step = 1;
			++attempts;
			++tallies[routeName(route)].tries;
			dirty = true;
			nextLink();
			input = 5;
			return true;
		}

		++age;
		// A new move connecting means the link worked
		if (newHit && action != lastAction && age > delay) {
			finishLink(true);
			lastAction = action;
			if (++step >= static_cast<int>(routes[route].size())) {
				++completed;
				noteResult(true);
				++tallies[routeName(route)].good;
				routeResult(true);
				abort();
				return false;
			}
			nextLink();
			input = 5;
			return true;
		}
		if (selfHit || age > delay + 60 || (age > delay + 8 && !opponentHit)) {
			if (!selfHit) { finishLink(false); routeResult(false); noteResult(false); }
			abort();
			return false;
		}
		input = 5;
		if (waiting > 0) {
			--waiting;
		}
		else {
			if (queue.empty() && age <= delay + 1) { queue = frames(alternatives(routes[route][step])[curAlt]); }
			if (!queue.empty()) {
				input = queue.front();
				queue.erase(queue.begin());
				if (mirrored) { input = mirror(input); }
			}
		}
		return true;
	}

	void addRoute(std::string line) {
		for (char& c : line) { if (c == ',' || c == '>' || c == '\r') { c = ' '; } }
		std::istringstream words(line);
		std::vector<std::string> moves;
		std::string move;
		int heat = 0;
		bool readable = true;
		while (words >> move) {
			if (move[0] == '#') { return; }
			if (move[0] == '@') { heat = std::atoi(move.c_str() + 1); continue; }
			auto options = alternatives(move);
			// The starter is the normal that hit, so it can't have candidates
			if (options.empty() || (moves.empty() && options.size() > 1)) { readable = false; break; }
			for (const auto& option : options) {
				if (frames(option).empty()) { readable = false; }
			}
			if (!readable) { break; }
			for (char& c : move) { c = static_cast<char>(std::toupper(static_cast<unsigned char>(c))); }
			moves.push_back(move);
		}
		if (!readable || moves.size() < 2) {
			if (!line.empty() && line.find_first_not_of(' ') != std::string::npos) { skipped.push_back(line); }
			return;
		}
		routes.push_back(moves);
		needsHeat.push_back(heat);
	}

	void save() {
		if (!dirty || path.empty() || readOnly) { return; }
		std::ofstream out(path + ".combo");
		out << attempts << ' ' << completed << '\n';
		for (const auto& t : tallies) {
			if (t.second.tries > 0) { out << t.first << ' ' << t.second.tries << ' ' << t.second.good << '\n'; }
		}
		for (const auto& m : memory) {
			if (m.second.follow || m.second.route) { out << '@' << m.first << ' ' << m.second.follow << ' ' << m.second.route << '\n'; }
		}
		dirty = false;
	}

	// routeFile is shared by every bot of the character; learned timings belong to the bot
	void load(const std::string& botPath, const std::string& routeFile, const std::vector<std::string>& defaults,
		const std::vector<std::string>& previousDefaults = {}) {
		save();
		abort();
		path = botPath;
		routes.clear();
		needsHeat.clear();
		skipped.clear();
		tallies.clear();
		memory.clear();
		attempts = completed = 0;

		std::vector<std::string> existing;
		{
			std::ifstream current(routeFile);
			std::string text;
			while (std::getline(current, text)) {
				if (!text.empty() && text.back() == '\r') { text.pop_back(); }
				existing.push_back(text);
			}
		}
		// A file still holding Ragna's first four routes is upgraded; anything you edited stays
		// An older default file you never edited is replaced with the current defaults
		bool untouched = !defaults.empty() && (existing == oldRagnaRoutes()
			|| (!previousDefaults.empty() && existing == previousDefaults));
		if ((existing.empty() || untouched) && !defaults.empty()) {
			std::ofstream out(routeFile);
			for (const auto& line : defaults) { out << line << '\n'; }
		}
		std::ifstream in(routeFile);
		std::string line;
		while (std::getline(in, line)) { addRoute(line); }

		std::ifstream learned(path + ".combo");
		if (!(learned >> attempts >> completed)) { attempts = completed = 0; return; }
		std::string key;
		Tally t;
		while (learned >> key >> t.tries >> t.good) {
			if (key[0] == '@') {
				Memory& m = memory[std::strtoull(key.c_str() + 1, nullptr, 10)];
				m.follow = t.tries;
				m.route = t.good;
			}
			else { tallies[key] = t; }
		}
	}

	// Routes every character starts with. Special and super inputs differ per character,
	// so each link lists the usual candidates and the bot learns which one connects.
	static std::vector<std::string> defaultRoutes(const std::string& character, bool direct = true) {
		if (character.empty()) { return {}; }
		const std::string special = "236A|236B|236C|214A|214B|214C|623A|623B|623C|214D|236D|623D";
		const std::string super = "236236D|214214D|632146D|623623D|2141236D";
		std::vector<std::string> lines = {
			"# Starter normals into a special. Candidates are separated by |",
		};
		if (direct) {
			// A special straight off the starter gets tested on every hit, so it's learned faster
			for (const char* starter : { "5B", "2A", "5A", "2B" }) { lines.push_back(std::string(starter) + " " + special); }
		}
		for (const auto& line : std::vector<std::string>{
			"2A 5B 5C " + special,
			"5B 5C " + special,
			"5A 5B 5C " + special,
			"2B 5B 5C " + special,
			"5B 5C 2C|6C|3C " + special,
			"# Finishers with a Distortion Drive, only with at least 50% heat",
			"@50 5B 5C " + super,
			"@50 2A 5B 5C 2C|6C|3C " + super,
		}) { lines.push_back(line); }
		if (character == "rg") {
			lines.push_back("# Ragna specific");
			for (const auto& line : oldRagnaRoutes()) { lines.push_back(line); }
		}
		return lines;
	}

	static std::vector<std::string> oldRagnaRoutes() {
		return { "5B 5C 214A 214D", "2A 5B 5C 214A 214D", "5B 5C 6A 214B", "5B 5C 2D 623D" };
	}
};
