# BBCF Improvement Mod: AI edition (offline fork)

A fork of [KDing0's AI edition](https://github.com/KDing0/BBCF-Improvement-Mod) of the BBCF Improvement Mod, focused on **offline play**, including on Android with Bannerlator. The AI learns by copying recorded play, and you can fight it or make bots fight each other.

See [CHANGELOG.md](CHANGELOG.md) for what's new.

## Install

1. Download the zip from the [Releases page](https://github.com/Raydls/BBCF-Improvement-Mod/releases) and extract it.
2. Back up any `dinput8.dll`, `settings.ini` and `palettes.ini` already in your game folder.
3. Copy the files next to `BBCF.exe`. Keep your old `settings.ini` if you changed it.
4. Start the game and press **F1**.

**Bannerlator / Winlator:** if the menu doesn't appear, set the `dinput8` DLL override to `native, builtin`. Map the F-keys below to on-screen or controller buttons.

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
4. Type a name in **Player Name** and press **Save**. Files go in the `CBRsave` folder.

The bot only knows what you showed it. Record different situations: approaching, defending, waking up and punishing.

## Learning from matches

In the menu outside a match:

- **Auto Record Myself** and **Auto Record Opponents** learn from the matches you play. Very short recordings (under 600 frames, about 10 seconds) are skipped.
- **Auto Saving In Lobby** saves what was recorded when you leave the match.
- **Auto Upload Own Data** sends your data to the community server. It is on by default, so **untick it if you want to stay offline**.

## Fight a bot, or make bots fight

1. Start **Training** or **Versus** and open **CBR AI**.
2. Under the side you want the bot on, press **Load** and pick its data.
3. Press **Replaying**. Use **Replaying Both** for bot against bot.

**Auto Replay** does this for you each match, using the last bot you loaded or saved for that character. It replaces unsaved AI data on that side, so save first. For two different bots of the same character, load one on each side.

For a tournament, you run the bracket yourself: load a bot on each side, play the match and note the winner.

## Play styles (offline only)

Pick a **Style** for each side. A style makes moves that don't fit it less likely. It can't invent moves the bot never recorded.

| Style | What it favors |
|---|---|
| Normal | Plain imitation |
| Aggressive | Attacking, not backing off |
| Careful | Not rushing in or swinging up close |
| Counter | Waiting, then attacking when attacked |
| Zoning | Attacking from range |
| Defense | Blocking and holding back |
| Auto | Aggressive when behind on health, Careful when ahead |
| Random | One of the five fighting styles, rerolled when the bot resets |

## Reversals (Training)

Open **Reversal Actions**, record one or more actions, then turn on **Reversal Active** (or press F4). Save a set by name, and use **Saved files...** then **Load Rev** to get it back.

## Troubleshooting

- **Bot doesn't move:** check that **Replays** is above 0 on that side and **Replaying** is on.
- **"No saved bot yet":** load or save a bot for that character once.
- **Styles feel the same:** the bot needs more varied data.
- **Game won't start:** put your backed-up `dinput8.dll` back and open an issue.

## Building

Push to your fork and run **Build mod** under **Actions**. To publish a release, push a tag starting with `v`; the workflow creates a draft release for you to check and publish.

## Credits

- **KDing0**: AI edition and the case-based AI this fork builds on
- **KoviDomi**: the original BBCF Improvement Mod
- **libreofficecalc (Microsoft Excel)**, **Neptune**, **Rouzel**, **Dormin**, **NeoStrayCat**, **PC_volt** and the BlazBlue PC community
- **Atom0s** for the DirectX 9 hooking article and **Durante** for the dsfix source
- **Dear ImGui**, **Boost**, **cpp-httplib** and **OpenSSL**
- **Raydls**: this fork, its direction and testing
- Code and documentation for this fork were written with help from **Claude** (Anthropic)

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
