# BBCF AI Improvement Mod: Expanded

An expanded version of [KDing0's AI Improvement Mod](https://github.com/KDing0/BBCF-Improvement-Mod) for BlazBlue Centralfiction. The AI learns by copying recorded play, and you can fight it or make bots fight each other.

See [CHANGELOG.md](CHANGELOG.md) for what's new.

## Install

1. Download the zip from the [Releases page](https://github.com/Raydls/BBCF-Improvement-Mod/releases) and extract it.
2. Back up any `dinput8.dll`, `settings.ini` and `palettes.ini` already in your game folder.
3. Copy the files next to `BBCF.exe`. Keep your old `settings.ini` if you changed it.
4. Start the game and press **F1**.

## Hotkeys

| Key | Action | Where |
|---|---|---|
| F1 | Mod menu | Anywhere |
| F2 | Online window | Anywhere |
| F3 | Hide or show the HUD | Matches |
| F4 | Reversals on or off | Training |
| F6 | Freeze or unfreeze | Training, Versus, Replay |
| F7 | Step one frame while frozen (hold to repeat) | Training, Versus, Replay |
| F8 | Save auto-recorded AI data | Outside a match |
| F9 | Discard auto-recorded AI data | Anywhere |

You can change keys (F1 to F9) in `settings.ini`.

## Make your first bot

1. Start **Training** and press **F1**, then open **CBR AI**.
2. Under Player 1, press **Record**, play for a few minutes, then press **Record** again.
3. Check that **Replays** went up.
4. Type a name in **Player Name** and press **Save**.

The bot only knows what you showed it. Record different situations: approaching, defending, waking up and punishing.

## Learning from matches

In the menu outside a match:

- **Auto Record Myself** and **Auto Record Opponents** learn from the matches you play.
- **Auto Saving In Lobby** saves what was recorded when you leave the match.
- **Auto Upload Own Data** sends your data to the community server. It is on by default, so **untick it if you don't want to share your data**.

## Fight a bot, or make bots fight

1. Start **Training** or **Versus** (Versus needs two controllers) and open **CBR AI**.
2. Under the side you want the bot on, press **Load** and pick its data.
3. Press **Replaying**. Use **Replaying Both** for bot against bot.

**Auto Replay** does this for you each match, using the last bot you loaded or saved for that character. It replaces unsaved AI data on that side, so save first. For two different bots of the same character, load one on each side.

## Play styles

Pick a **Style** for each side (Training and Versus). A style makes moves that don't fit it less likely. It can't invent moves the bot never recorded.

| Style | What it favors |
|---|---|
| Normal | Plain imitation |
| Aggressive | Attacking, not backing off. More proactive. |
| Careful | Not rushing in or swinging up close. A little more guarding. |
| Counter | Waiting, then attacking when attacked. More guarding. |
| Zoning | Attacking from range |
| Defense | Blocking and holding back. Much more guarding. |
| Auto | Aggressive when behind on health, Careful when ahead, with a buffer so it doesn't flip |
| Random | One of the five fighting styles, rerolled when the bot resets |

- **Style strength** sets how much the style counts. Lower is subtler.
- A style also nudges the **Guard %** and **Proactive %** sliders, so Defense guards more and Aggressive is more proactive.
- With Random or Auto, the line **Playing as** shows the style in use right now.
- A bot's **Stats** list rounds won and lost for each style it has used.

## The bot in each slot

Each side shows the bot's name with **Rename** and **Unload**. Rename moves all of the bot's files and settings to the new name. Unload empties the slot, keeps what the bot learned, and turns off Auto Replay for that side so it doesn't come back next match.

## Bot profiles

Open **Bot profile** under a side and pick a custom **Palette** and **Guard %**; the **Style** list is next to it. Changes save automatically for that bot, so two bots of the same character keep their own settings.

**Proactive %** (50 by default) makes the bot walk back and wait less, in the Normal and Aggressive styles.

**Guard %** is how often the bot blocks a close attack. It guards high against air attacks and low otherwise, so ground overheads and throws still work on it. Projectiles rely on its recorded data.

In the bot files window, open a bot's line and press **Profile** to edit the same settings without loading it.

## Merging bots

In the bot files window, open two bots of the same character, tick **Merge** on both, type a new name and press **Merge into new bot**. It keeps the half of each bot's replays with the best hit record. The originals aren't changed.

## Self-learning

Turn on **Self-learn** in a bot's profile. While it's replaying, in bot vs bot or against you, it rates each of its own recorded moves by how they turn out, and favors what works. It only chooses from the bot's own recordings.

- **Situations:** a move is rated in general and also for the situation it was used in: how far apart you were, what the opponent was doing, and whether it was in the air. A move can be good up close and bad from far away.
- **Defense:** blocking an attack and not being hit afterwards counts as a success. If an attack gets through, the moves chosen once it began take the blame.
- **Punishing:** a hit soon after the opponent's attack ended, a hit on an airborne opponent (an anti-air), and a hit on a downed opponent all earn extra credit.
- **Movement:** closing the distance and then landing a hit rewards the approach. Standing around for five seconds without pressure is gently discouraged.
- **Role** says how the bot plays, which decides what its results are worth. **Auto** works it out from how the bot was recorded: mostly close range is *rushdown*, lots of projectiles and distance is a *zoner*, lots of throws is a *grappler*. Set it yourself if the guess is wrong, since special grabs can't always be told apart. A zoner isn't paid for closing in or punished for waiting, and is rewarded for projectile hits and for holding its distance. A rushdown character is paid more for approaching, and a grappler for landing throws.
- **Damage counts:** a whole combo is judged by the health it took, so a long combo is worth more than a single poke.
- **Projectiles:** an attack that ends far away, or with a projectile still out, gets a few seconds to connect before it counts as a whiff.
- **Variety %** is how often it tries something regardless of rating. Higher is less predictable.
- **Aggressive** bots value landing hits more. **Careful** and **Defense** bots value not getting hit.
- A bot's **Stats** list these plays, so you can see what it's picking up.
- For long sessions, use **Training** with **Replaying Both**. Give each side its own bot file.
- **Reset learning** forgets the ratings. Your bot file is never changed.

## Versus needs two controllers

In Versus, any side without a controller is played by the game's CPU, and the CPU interferes with a bot playing that side. The bot walks back and forth, jumps for no reason, or stands there. To use bots in Versus, connect **two controllers** and pick a side with each at character select, so neither side belongs to the CPU.

In **Training**, one controller is enough. A bot can play either side there, and **Replaying Both** works for bot against bot.

## Bot stats

Open **Stats** in a bot's profile to see rounds and matches won, hits landed and taken, blocks, whiffs and the last 20 rounds. Results with Self-learn on and off are listed separately. Stats count while the bot is replaying; rounds and matches count in Versus only.

## Better data

- **Strict Recording** (in the menu outside a match) skips idling over 4 seconds, close attacks that touch nothing, and what you did just before getting hit. Projectile, trap and summon play is kept, as are long range attacks. It only affects new recordings.
- **Manage replays** lists each recording. Each one is graded **good**, **okay** or **weak** from hits, hits taken, blocks, whiffs and self-learn ratings. Losing the round doesn't count. **Select weak** ticks the weak ones. **Select broken** ticks recordings marked with `!`: another character's data, too short, mostly idle, a direction held for ages, or a long recording where nothing happened. It's picky, and anything that landed hits is left alone. Delete them, then press **Save changes**.

## Reversals (Training)

Open **Reversal Actions**, record one or more actions, then turn on **Reversal Active** (or press F4). Save a set by name, and use **Saved files...** then **Load Rev** to get it back.

## Troubleshooting

- **Bot doesn't move:** check that **Replays** is above 0 on that side and **Replaying** is on.
- **Bot plays badly on one side in Versus:** that side probably has no controller. See *Versus needs two controllers*.
- **"No saved bot yet":** load or save a bot for that character once.
- **Styles feel the same:** the bot needs more varied data.
- **Game won't start:** put your backed-up `dinput8.dll` back and open an issue.

## Credits

- **KDing0**: AI edition and the case-based AI this expanded version builds on
- **KoviDomi**: the original BBCF Improvement Mod
- **libreofficecalc (Microsoft Excel)**, **Neptune**, **Rouzel**, **Dormin**, **NeoStrayCat**, **PC_volt** and the BlazBlue PC community
- **Atom0s** for the DirectX 9 hooking article and **Durante** for the dsfix source
- **Dear ImGui**, **Boost**, **cpp-httplib** and **OpenSSL**
- **Raydls**: this expanded version, its direction and testing
- Code and documentation for this expansion were written with help from **Claude** (Anthropic)

Licensed under GPL-3.0. See [LICENSE](LICENSE).

## Legal
```
BBCF Improvement Mod is NOT associated with Arc System Works or any of its partners / affiliates.
BBCF Improvement Mod is NOT intended for malicious use.
BBCF Improvement Mod is NOT intended to give players unfair advantages in online matches.
BBCF Improvement Mod is NOT intended to unlock unreleased / unpurchased contents of the game.
BBCF Improvement Mod should only be used on the official version that you legally purchased and own.

Use BBCF Improvement Mod at your own risk.
I, KDing, am not responsible for what happens while using BBCF Improvement Mod. You take full reponsibility for any outcome that happens to you while using this application.
```
