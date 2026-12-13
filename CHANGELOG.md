# Changelog

## v1.100

### Added
- Play styles per side: Normal, Random, Auto, Aggressive, Careful, Counter, Zoning, Defense (offline only).
- Auto Replay per side, remembering the last bot for each character (offline only).
- Replaying and Replaying Both buttons in Versus.
- Hotkeys: freeze frame (F6), step frame (F7), reversals on or off (F4).
- "Saved files..." picker for reversal sets.
- Cloud build with GitHub Actions.

### Changed
- Bots saved by auto-record can be picked up by Auto Replay.
- Auto-record no longer learns from a bot's own inputs.

### Fixed
- Two bots no longer share decision state.
- A rounding error could make the AI always pick the first matching move.
- Deleting a single reversal could crash the game.
- "Delete Reversals" left old buffer settings behind.
- A damaged reversal file could crash the game.
- The HUD toggle key setting was ignored.
- Fallback keys for saving and discarding AI data did not match settings.ini.
- Background loads and saves could be silently ignored after the first one.

## v1.000
- KDing0's AI edition, the base of this fork.
