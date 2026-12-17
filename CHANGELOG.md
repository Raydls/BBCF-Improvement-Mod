# Changelog

## v1.500
### Added
- Select broken in Manage replays ticks mistakes such as idle or wrong-character recordings, and leaves odd but successful ones alone.
- Replays are graded good, okay or weak from hits, hits taken, blocks, whiffs and self-learn ratings. Select weak and Merge use the same grade.
- Save changes button in Manage replays.
- Input probe: records what each step of the input chain sees, for tracking down side problems.
- A bot keeps control of its side if the game's CPU tries to input too (experimental).
- Bots no longer taunt, even if a recording did. Turn on Bots may taunt to allow it.
- Versus: a side a bot plays is switched from the game's CPU to a person, so the two don't fight for control.
- Combo timing now settles on what works instead of re-testing bad timings.
- Combo routes accept several buttons, lowercase, and a heat requirement (`@50`). Unreadable lines are reported.
- Match cost in a bot's Stats, to compare how well each side fits situations.
- Recorded combos come first; a route fills in when there's no follow-up or it has missed twice.
- Combo routes: when a starter hits, the bot enters the rest of the route and learns the timing. Ragna comes with starting routes.

### Fixed
- Saving a bot under a new name turned off its learning and combo routes.
- Ticking Combo routes before loading a bot reset its other settings.
- Replay ticks carried over to another bot.
- The same bot on both sides could overwrite its combo timings.

## v1.400
### Added
- Bot stats: round and match win rate, hits, blocks and whiffs, compared with Self-learn on and off.
- Self-learn: a bot rates its own moves from how they turn out and favors what works. Each bot learns separately and can be reset.

## v1.300
### Added
- Proactive %: per bot, makes it walk back and wait less.
- Merge two bots of the same character, keeping the best half of each one's replays.
- Edit a bot's palette, style and sliders from the bot files window.

### Changed
- The bot files window is a compact list that fits small screens.

### Fixed
- Bots finish dashes and other commands instead of breaking off halfway.
- Bots follow through on recorded combos once a hit lands.
- Auto Replay on P1 not working properly in the first match after launch.

## v1.200

### Added
- Bot profiles: a custom palette, default style and guard chance saved with each bot.
- Manage replays: a list with hit counts, Select weak, and delete with confirmation.
- Strict Recording: new recordings skip long idling, close whiffed attacks and what led to getting hit, while keeping projectile and long range play.
- Guard %: a chance for the bot to block a close incoming attack.

### Fixed
- Crashes when saving or loading bots: unsafe background loading, a text overflow with many opponents, and damaged files.
- Saving now keeps a backup (.bak) of the previous file.
- Bot files with empty or broken replays are repaired when loaded.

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
