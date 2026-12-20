# Changelog

## v1.500

### Added
- Rename and Unload for the bot in each slot, with its name shown.
- Style strength, and Playing as for Random and Auto.
- Rounds won and lost by style in a bot's Stats.
- Combos now have to be real combos. A route is a full combo only when it reaches its last move and lands at least 6 hits (change it with `&N` on a route line). Shorter strings are counted separately, and knockdowns are tracked.
- Jump cancels in routes (`^9`, `^8`, `^7`), so a route can have a ground start, an air extension and an ending. The bot is counted as having jumped once it is airborne with the opponent still caught.
- Default routes for every character are now three-part combos with an air extension and an ending, plus drills (`&0`) that only teach inputs.
- Practice combos (Training): the bot walks up to the dummy, throws starters and runs its routes over and over, and stops when the last 30 tries reach a target.
- Every character comes with starting combo routes. A link can list candidate inputs and the bot learns which one connects, including Distortion Drive finishers.
- Combo routes: when a starter hits, the bot enters the rest of the route and learns which timing connects. Your recorded combo comes first; a route fills in when the recording has no follow-up or has missed twice in a row. Ragna comes with starting routes.
- Routes accept several buttons, lowercase, and a heat requirement such as `@50`. Lines that can't be read are reported in the bot's profile.
- Replays are graded good, okay or weak from hits, hits taken, blocks, whiffs and self-learn ratings. Select weak and Merge use the same grade.
- Select broken in Manage replays ticks mistakes such as idle or wrong-character recordings, and leaves odd but successful ones alone.
- Save changes button in Manage replays.
- Bots no longer taunt, even if a recording did. Turn on Bots may taunt to allow it.

### Changed
- A style now nudges Guard % and Proactive %: Defense and Counter guard more, Aggressive is more proactive.
- Auto only switches style once the health lead has clearly changed.
- Combo timing settles on what works instead of re-testing bad timings.
- Docs: Versus needs two controllers, because the game's CPU interferes with a bot on a side that has none.

### Fixed
- The combo counter treated a string of three normals and one special as a finished combo.
- Combo routes took about 100 attempts to start working. A special input is now judged across every link that lists it, timings start early, and every character gets routes with a special straight off the starter, so it settles within roughly 50. Route files you haven't edited are upgraded.
- Combo routes learned each link separately for every route and picked routes at random, so most attempts were spent re-learning. Routes now share what works and are chosen by how often they finish.
- Styles counted an input with no direction as forward.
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
