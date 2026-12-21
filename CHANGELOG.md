# Changelog

## v1.500

### Added
- Self-learning rates moves per situation (distance, what the opponent is doing, air or ground) as well as overall.
- Self-learning knows what kind of character it is playing: Role (Auto, Balanced, Rushdown, Zoner, Grappler), worked out from the bot's recordings or set by hand. A zoner is rewarded for projectile hits and for holding its distance instead of closing in, and a grappler for throws.
- Self-learning judges a whole combo by the health it took, and a hit taken by the health it cost.
- Self-learning rewards defense: blocking an attack without being hit afterwards, and blames what was chosen once an attack got through.
- Self-learning rewards punishing after the opponent's attack ends, anti-airs, hits on a downed opponent and approaches that lead to a hit, and gently discourages standing around.
- A bot's Stats list punishes, anti-airs, attacks survived, approaches and wake-up hits.
- Rename and Unload for the bot in each slot, with its name shown.
- Style strength, and Playing as for Random and Auto.
- Rounds won and lost by style in a bot's Stats.
- Replays are graded good, okay or weak from hits, hits taken, blocks, whiffs and self-learn ratings. Select weak and Merge use the same grade.
- Select broken in Manage replays ticks mistakes such as idle or wrong-character recordings, and leaves odd but successful ones alone.
- Save changes button in Manage replays.
- Bots no longer taunt, even if a recording did. Turn on Bots may taunt to allow it.

### Changed
- A style now nudges Guard % and Proactive %: Defense and Counter guard more, Aggressive is more proactive.
- Auto only switches style once the health lead has clearly changed.
- A block no longer counts against the move that was playing.
- Docs: Versus needs two controllers, because the game's CPU interferes with a bot on a side that has none.

### Fixed
- Self-learning counted a projectile still in flight as a whiff.
- Styles counted an input with no direction as forward.
- Saving a bot under a new name turned off its learning.
- Replay ticks carried over to another bot.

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
