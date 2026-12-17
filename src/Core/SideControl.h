#pragma once
// Whether each side of a Versus match is a person (1) or the game's CPU (0).
// These two game values are what BBCF's cheat tables call "Player 1's / Player 2's Control".
#include <Windows.h>

namespace SideControl {
	inline unsigned char* address(int slot) {
		static unsigned char* base = reinterpret_cast<unsigned char*>(GetModuleHandleA(nullptr));
		return base ? base + (slot == 0 ? 0x818E60 : 0x818E80) : nullptr;
	}

	// -1 if it can't be read
	inline int read(int slot) {
		unsigned char* p = address(slot);
		if (!p) { return -1; }
		__try { return *p; }
		__except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
	}

	// Only the low byte is written, so a one byte or four byte value are both safe
	inline bool write(int slot, unsigned char value) {
		unsigned char* p = address(slot);
		if (!p) { return false; }
		__try { *p = value; return true; }
		__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	}
}
