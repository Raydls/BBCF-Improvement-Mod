#pragma once
// Combo routes: once a route's first move hits, the bot enters the rest itself.
// It tries different timings for each link and keeps the ones that connect.
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

struct ComboRunner {
	struct Tally { int tries = 0, good = 0; };
	std::vector<std::vector<std::string>> routes;
	std::map<std::string, Tally> tallies; // route|step|delay
	std::string path;
	bool enabled = false, dirty = false;
	bool readOnly = false; // the other side owns this bot's files
	int attempts = 0, completed = 0;

	// the combo in progress
	int route = -1, step = 0, delay = 0, waiting = 0, age = 0;
	std::vector<int> queue;
	std::string lastAction;
	bool mirrored = false;

	// "214A" -> the directions and button for each frame, as seen facing right
	static std::vector<int> frames(const std::string& move) {
		std::vector<int> out;
		if (move.size() < 2) { return out; }
		int button = 0;
		char letter = move.back();
		if (letter == 'A') { button = 16; }
		else if (letter == 'B') { button = 32; }
		else if (letter == 'C') { button = 64; }
		else if (letter == 'D') { button = 128; }
		else { return out; }
		std::string motion = move.substr(0, move.size() - 1);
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

	static int mirror(int input) {
		int direction = input % 16;
		if (direction % 3 == 0) { input -= 2; }
		else if (direction % 3 == 1) { input += 2; }
		return input;
	}

	std::string tallyKey(int candidate) const {
		std::string name;
		for (const auto& move : routes[route]) { name += move + ","; }
		return name + "|" + std::to_string(step) + "|" + std::to_string(candidate);
	}

	// Mostly the best timing so far, sometimes another one
	int pickDelay() {
		static const int options[] = { 1, 5, 9, 13, 17, 22 };
		if (std::rand() % 100 < 20) { return options[std::rand() % 6]; }
		int best = options[0];
		float bestRate = -1;
		for (int option : options) {
			Tally t = tallies[tallyKey(option)];
			float rate = (t.good + 1.0f) / (t.tries + 2.0f) + (std::rand() % 100) / 10000.0f;
			if (rate > bestRate) { bestRate = rate; best = option; }
		}
		return best;
	}

	void abort() { route = -1; queue.clear(); }

	void finishLink(bool hit) {
		Tally& t = tallies[tallyKey(delay)];
		++t.tries;
		if (hit) { ++t.good; }
		dirty = true;
	}

	void nextLink() {
		delay = pickDelay();
		waiting = delay;
		age = 0;
		queue.clear();
	}

	// Call once per frame. Returns true while the combo controls the bot.
	bool update(bool newHit, bool selfHit, bool opponentHit, const std::string& action, bool facingLeft, int& input) {
		if (!enabled) { abort(); return false; }
		if (route < 0) {
			if (!newHit || selfHit) { return false; }
			std::vector<int> matches;
			for (int i = 0; i < static_cast<int>(routes.size()); ++i) {
				if (routes[i].size() > 1 && action == "NmlAtk" + routes[i][0]) { matches.push_back(i); }
			}
			if (matches.empty()) { return false; }
			route = matches[std::rand() % matches.size()];
			mirrored = facingLeft;
			lastAction = action;
			step = 1;
			++attempts;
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
				abort();
				return false;
			}
			nextLink();
			input = 5;
			return true;
		}
		if (selfHit || age > delay + 60 || (age > delay + 8 && !opponentHit)) {
			if (!selfHit) { finishLink(false); }
			abort();
			return false;
		}
		input = 5;
		if (waiting > 0) {
			--waiting;
		}
		else {
			if (queue.empty() && age <= delay + 1) { queue = frames(routes[route][step]); }
			if (!queue.empty()) {
				input = queue.front();
				queue.erase(queue.begin());
				if (mirrored) { input = mirror(input); }
			}
		}
		return true;
	}

	void addRoute(const std::string& line) {
		std::istringstream words(line);
		std::vector<std::string> moves;
		std::string move;
		while (words >> move) {
			if (frames(move).empty()) { return; } // skip lines that can't be entered
			moves.push_back(move);
		}
		if (moves.size() > 1) { routes.push_back(moves); }
	}

	void save() {
		if (!dirty || path.empty() || readOnly) { return; }
		std::ofstream out(path + ".combo");
		out << attempts << ' ' << completed << '\n';
		for (const auto& t : tallies) {
			if (t.second.tries > 0) { out << t.first << ' ' << t.second.tries << ' ' << t.second.good << '\n'; }
		}
		dirty = false;
	}

	// routeFile is shared by every bot of the character; learned timings belong to the bot
	void load(const std::string& botPath, const std::string& routeFile, const std::vector<std::string>& defaults) {
		save();
		abort();
		path = botPath;
		routes.clear();
		tallies.clear();
		attempts = completed = 0;

		std::ifstream in(routeFile);
		if (!in && !defaults.empty()) {
			std::ofstream out(routeFile);
			for (const auto& line : defaults) { out << line << '\n'; addRoute(line); }
		}
		std::string line;
		while (std::getline(in, line)) { addRoute(line); }

		std::ifstream learned(path + ".combo");
		if (!(learned >> attempts >> completed)) { attempts = completed = 0; return; }
		std::string key;
		Tally t;
		while (learned >> key >> t.tries >> t.good) { tallies[key] = t; }
	}

	static std::vector<std::string> defaultRoutes(const std::string& character) {
		if (character == "rg") {
			return { "5B 5C 214A 214D", "2A 5B 5C 214A 214D", "5B 5C 6A 214B", "5B 5C 2D 623D" };
		}
		return {};
	}
};
