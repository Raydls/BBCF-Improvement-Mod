#pragma once
// Play styles. The bot can only do what is in its recorded data, so a style
// works by making recorded moves that don't fit it less likely to be chosen.
#include <cstdlib>
#include <string>
#include "Metadata.h"
#include "CbrReplayFile.h"

namespace Personality {
	enum Style { Normal = 0, Random, Auto, Aggressive, Careful, Counter, Zoning, Defense };
	const char* const comboItems = "Normal\0Random\0Auto\0Aggressive\0Careful\0Counter\0Zoning\0Defense\0";
	const int farDistance = 460000; // about half a screen

	inline const char* styleName(int style) {
		static const char* const names[] = { "Normal", "Random", "Auto", "Aggressive", "Careful", "Counter", "Zoning", "Defense" };
		return style >= 0 && style <= Defense ? names[style] : "Normal";
	}

	// Turns Random and Auto into the style to use right now. Auto only switches back
	// once the lead has clearly changed, so it doesn't flip at the edge.
	inline int resolve(int style, int rolled, Metadata* now, int* autoState = nullptr) {
		if (style == Random) { return rolled; }
		if (style == Auto) {
			int lead = now->healthMeter[0] - now->healthMeter[1];
			int state = autoState ? *autoState : Normal;
			if (state == Aggressive && lead > -1000) { state = Normal; }
			if (state == Careful && lead < 1000) { state = Normal; }
			if (state == Normal) {
				if (lead < -2000) { state = Aggressive; }
				else if (lead > 2000) { state = Careful; }
			}
			if (autoState) { *autoState = state; }
			return state;
		}
		return style;
	}

	// A style also nudges the sliders, so Defense guards more and Aggressive is more proactive
	inline int guardBonus(int style) {
		return style == Defense ? 30 : style == Counter ? 15 : style == Careful ? 10 : 0;
	}
	inline int driveBonus(int style) { return style == Aggressive ? 30 : 0; }
	inline int clampPercent(int value) { return value < 0 ? 0 : (value > 100 ? 100 : value); }

	// Extra cost for passive play: walking back, standing still, plain walking
	inline float passiveCost(int drive, Metadata* now, CbrReplayFile& replay, int caseIndex) {
		if (drive <= 0 || now->getHit()[0] || now->getHit()[1] || now->getAttack()[1]) { return 0; }
		CbrCase* c = replay.getCase(caseIndex);
		Metadata* then = c->getMetadata();
		const std::string action = then->getCurrentAction()[0];
		bool active = then->getAttack()[0] || then->getAir()[0]
			|| action == "CmnActFDash" || action == "CmnActAirFDash";
		int frames = 0, back = 0, idle = 0;
		for (int i = c->getStartingIndex(); i <= c->getEndIndex(); ++i) {
			int input = replay.getInput(i);
			int direction = input % 16;
			if (then->getFacing()) {
				if (direction % 3 == 0) { direction -= 2; }
				else if (direction % 3 == 1) { direction += 2; }
			}
			if ((input & 240) != 0 || direction >= 7) { active = true; }
			if (direction % 3 == 1) { ++back; }
			if (input == 5) { ++idle; }
			++frames;
		}
		if (frames == 0) { return 0; }
		float cost = 0.6f * back / frames + 0.2f * idle / frames + (active ? 0 : 0.2f);
		return cost * 0.4f * drive / 100;
	}

	// Extra cost for picking this case. Never negative.
	inline float styleCost(int style, Metadata* now, CbrReplayFile& replay, int caseIndex) {
		if (style == Normal) { return 0; }
		// Leave combos and getting hit to the recorded data
		if (now->getHit()[0] || now->getHit()[1]) { return 0; }

		CbrCase* c = replay.getCase(caseIndex);
		Metadata* then = c->getMetadata();
		int frames = 0, forward = 0, back = 0;
		bool attack = then->getAttack()[0];
		for (int i = c->getStartingIndex(); i <= c->getEndIndex(); ++i) {
			int input = replay.getInput(i);
			int direction = input % 16;
			if (then->getFacing()) {
				if (direction % 3 == 0) { direction -= 2; }
				else if (direction % 3 == 1) { direction += 2; }
			}
			// 0 means no direction was held, which isn't forward
			bool isForward = direction != 0 && direction % 3 == 0;
			bool isBack = direction % 3 == 1;
			bool barrier = isBack && (input & 48) == 48;
			if ((input & 240) != 0 && !barrier) { attack = true; }
			if (isForward) { ++forward; }
			if (isBack) { ++back; }
			++frames;
		}
		if (frames == 0) { return 0; }
		float fwd = static_cast<float>(forward) / frames;
		float bwd = static_cast<float>(back) / frames;
		bool isFar = std::abs(then->getPosX()[0] - then->getPosX()[1]) > farDistance;
		bool threatened = now->getAttack()[1];

		float cost = 0;
		switch (style) {
		case Aggressive: cost = (attack ? 0 : 0.6f) + 0.4f * bwd; break;
		case Careful: cost = (attack && !isFar ? 0.5f : 0) + 0.4f * fwd; break;
		case Counter:
			if (threatened) { cost = attack ? 0 : 0.6f; }
			else { cost = (attack ? 0.5f : 0) + 0.3f * fwd; }
			break;
		case Zoning:
			cost = 0.5f * fwd;
			if (attack && !isFar) { cost += 0.4f; }
			if (!attack && isFar) { cost += 0.2f; }
			break;
		case Defense:
			cost = (attack ? 0.6f : 0) + 0.3f * fwd;
			if (threatened) { cost += 0.3f * (1 - bwd); }
			break;
		}
		if (cost > 1) { cost = 1; }
		return cost * 0.35f;
	}

	inline float penalty(int style, int drive, int strength, Metadata* now, CbrReplayFile& replay, int caseIndex) {
		float cost = styleCost(style, now, replay, caseIndex) * strength / 100.0f;
		// The patient styles are meant to hang back
		if (style == Normal || style == Aggressive) {
			cost += passiveCost(drive, now, replay, caseIndex);
		}
		return cost;
	}
}
