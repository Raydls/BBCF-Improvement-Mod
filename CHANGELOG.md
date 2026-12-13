# Changelog

## v1.100

### Added
- Play styles per side: Normal, Random, Auto, Aggressive, Careful, Counter, Zoning, Defense (Training and Versus).
- Auto Replay per side, remembering the last bot for each character (Training and Versus).
- Replaying and Replaying Both buttons in Versus.
- Hotkeys: freeze frame (F6), step frame (F7), reversals on or off (F4).
- "Saved files..." picker for reversal sets.

### Changed
- Bots saved by auto-record can be picked up by Auto Replay.
- Auto-record no longer learns from a bot's own inputs.

### Fixed
- Bots fighting each other could pick up each other's inputs.
- The AI could favor the same move too often.
- Deleting a single reversal could crash the game.
- "Delete Reversals" left old buffer settings behind.
- A damaged reversal file could crash the game.
- The HUD toggle key setting was ignored.
- Background loads and saves could be silently ignored after the first one.

## v1.000
- KDing0's AI edition, the base of this expanded version.
