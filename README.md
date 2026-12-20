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

Turn on **Self-learn** in a bot's profile. While it's replaying, in bot vs bot or against you, moves that land get picked more and moves that get hit or whiff get picked less.

- It only chooses from the bot's own recordings.
- **Variety %** is how often it tries something regardless of rating. Higher is less predictable.
- **Aggressive** bots value landing hits more. **Careful** and **Defense** bots value not getting hit.
- For long sessions, use **Training** with **Replaying Both**. Give each side its own bot file.
- **Reset learning** forgets the ratings. Your bot file is never changed.

## Combo routes

Turn on **Combo routes** in a bot's profile. Your recorded combo goes first. A route is used when the first move hits and the recording has no follow-up, or when that follow-up has missed twice in a row. If the route then misses twice, your recording gets its turn again. **Reset combo memory** brings everything back.

**What counts as a combo.** A route is a full combo only if it reaches its last move **and** lands at least **6 hits**. A shorter string that works is counted separately as a *short string*, and never as a finished combo. The panel shows full combos, short strings and how often the opponent went down afterwards.

A good route has three parts:

1. **Start:** the normal that hit, then its gatling.
2. **Extension:** a launcher, a jump cancel, and an air string.
3. **Ending:** a special or Distortion Drive that finishes it.

Routes are in `CBRsave\Combos`, one file per character, such as `rg.txt` for Ragna. Each line is one route:

```
2A 5B 5C 2C|3C|6C ^9|^8|^7 5B 5C 236A|214A|623A
```

- **Moves** are numpad directions followed by one or more of A, B, C or D, such as `5BC`. In the air, `5B` is j.B.
- **Candidates:** a link can list options separated by `|`. The bot tries them and keeps the one that connects, so you don't need to know every character's exact input. The starting move can't have candidates.
- **Jump cancel:** `^9`, `^8` and `^7` jump forward, up or back. The link counts once the bot is in the air with the opponent still caught.
- **Hits needed:** start a line with `&8` to need 8 hits instead of 6. `&0` marks a drill: a short route that only teaches inputs and never counts.
- **Heat:** start a line with `@50` to only use it with at least 50% heat, which suits supers.
- Lines starting with `#` are ignored. Lines that can't be read are reported in the bot's profile.
- A route must start with a normal move.

Every character gets a starting file with routes like this. The bot works out which inputs actually connect for that character, which takes a few attempts per link. Ragna's file also has his own shorter routes.

## Versus needs two controllers

In Versus, any side without a controller is played by the game's CPU, and the CPU interferes with a bot playing that side. The bot walks back and forth, jumps for no reason, or stands there. To use bots in Versus, connect **two controllers** and pick a side with each at character select, so neither side belongs to the CPU.

In **Training**, one controller is enough. A bot can play either side there, and **Replaying Both** works for bot against bot.

## Practice combos

In **Training**, turn on **Practice combos** in a bot's combo panel and set the dummy to stand. The bot walks up to the dummy, throws a starter, runs a route and starts over by itself. It adjusts its distance when a starter misses, and it stops when the last 30 tries reach the **Stop at %** target. This gives it far more attempts than you could feed it by hand. Practice always starts off when you launch the game.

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
