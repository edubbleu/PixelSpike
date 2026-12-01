# PixelSpike

When a foe near you uses a skill on your list, PixelSpike targets that foe and presses your answer.

It reads Guild Wars' own data straight from the running game. There is nothing to mark on the screen and nothing to set up besides your skill list:

- **Foes:** it sees every foe near you and the skill each one is using, not only your target.
- **Your skill bar:** it knows your 8 skills and which are recharged.
- **Your target:** it presses the game's next-foe key (Tab) until the right foe is targeted.
- **Flags:** it can pick up a flag lying right next to you (see "Picking up flags").

PixelSpike only reads the game. It never changes the game's memory. It presses keys the same way a keyboard does.

## Starting

1. Start Guild Wars, then double-click `PixelSpike.exe` (either order works).
2. The top line of the window says what PixelSpike is doing, or why it's waiting.

Keep the `data` folder next to `PixelSpike.exe`. It holds every Guild Wars skill's number, name, icon, costs and description.

## The window

- **Title bar:** drag it to move the window. The frame is glass in the colour you choose in Settings. The **gear** opens the Settings page (see "The Settings page" below). The **_** button minimizes PixelSpike to the taskbar, like any Windows program, and it keeps working while minimized. Drag the grip in the bottom right corner to resize the window: text and buttons keep their size, and the lists get more or fewer rows and wider or narrower columns. It goes down to 460 x 640; in a small window the Equipped tab shows smaller icons with names on one line. PixelSpike opens where you last left it, at the size you last gave it.
- **Top line:** for example "Watching 5 foes (3 in range)", "In a town or outpost" or "Guild Wars isn't running".
- **Your skill bar:** your 8 skills as the game reports them, with their keys underneath. A skill turns dark while it recharges. If this row matches your game, PixelSpike is reading the game correctly. While you are setting keys, click these icons to pick them (see "Setting keys" below).
- **Pause:** stops and starts PixelSpike. **2 on the number pad** (Num2) does the same (low beep = paused, high beep = running). Num Lock must be on.
- **Delay** and **Miss:** a random wait before each answer, and a share of answers pressed too late on purpose. See "Delay and misses" below.
- **Equipped tab:** your loadout at a glance. See "The Equipped tab" below. PixelSpike opens on this tab (Settings can change that).
- **My list tab:** the foe skills to react to, grouped by priority, your saved lists, and the newest lines of the log.
- **Encyclopedia tab:** the most used skills of each profession, to look up and add to your list.

## The Settings page

Click the **gear** in the title bar. Settings takes over the whole window; **Back**, the gear again or **Esc** returns to the tab you were on. Everything takes effect at once and is saved in `PixelSpike.ini`. In a short window the page scrolls with the mouse wheel.

- **Appearance**
  - **Glass colour:** 12 ready-made colours (point at one to see its name), or **Any colour...** for Windows' colour picker. Every colour in the window follows it. Amethyst is the default.
  - **Intensity:** how strong the glass colour is (0 to 100).
  - **Opacity:** how solid the whole window is, from 40 to 100 %. Below 100 you see the game through it.
- **Reacting**
  - **Range:** only foes this close are reacted to (100 to 5000; 1248 is spell range).
  - **Key hold:** how long each key is held down (10 to 500 ms).
- **Keys:** click a button, then press the new key. **Esc** leaves it as it was.
  - **Pause key:** pauses and resumes PixelSpike (Num2 by default).
  - **Next foe key:** your game's "target next foe" key (Tab by default).
- **Pick up:** see "Picking up flags" below.
- **Other**
  - **Beep on pause and resume:** low beep = paused, high beep = running.
  - **Open on:** the tab PixelSpike opens on: Equipped, My list, Encyclopedia, or the tab used last.
- **Reset to defaults:** click it twice. It puts back everything on this page. Your lists, Delay and Miss aren't touched.

## Picking up flags

A flag lying on the ground within the distance you set is picked up by itself. Set it up on the Settings page, under **Pick up**:

- **Pick up flags:** on or off.
- **Within:** how close the flag must be, from 1 to 8 m (2 m to start). The game measures in its own units: 1 m is about 39 of them.
- **Item - Nearest**, **Item - Next** and **Attack/Interact:** your game's keys for these (Options > Controls). They start as `;`, `[` and Space.

What it does:

1. It presses **Item - Nearest**, then **Item - Next** until the flag is selected.
2. It presses **Attack/Interact**, and your character picks the flag up. This happens even in the middle of a cast, and before any interrupt.
3. Afterwards it targets the foe you had again (with the next-foe key), unless an interrupt comes up first.

It goes as fast as the game allows. While a flag is near, PixelSpike looks at the game every millisecond, its keys don't wait to come back up before it carries on, and Attack/Interact goes down the moment the game shows the flag selected. What's left (about 0.1 s) is the game server confirming the pickup.

It leaves a flag alone:

- **While you carry something already** (a flag is carried instead of your weapon).
- **When you dropped it yourself,** until you've moved out of range of it and come back. So you can drop it and fight where you stand. A flag that fell because you died doesn't count: it's picked up once you're back up and within range. A flag you drop with **F3** doesn't count either: it's picked up again at once.
- **For 3 seconds after it couldn't get it,** so keys are never pressed over and over.

Each step is written in the log, for example "A flag 1.0 m away: picking it up." and "Picked up the flag (94 ms)."

## Your skill list

The **My list** tab shows your skills grouped by priority (see "Priorities" below), as a **List** or as a **Board**: pick one with the two buttons next to the Add a skill box. PixelSpike remembers which you used.

- **List:** a group for each priority (Rez, High, Medium, Low, then the skills without a priority), with a line for each skill: its tick box (on / off), icon, name, priority and keys. Each group's name says how full it is, like "High 4/5". Click a group's name to fold it away. Click a column's name to sort the skills inside each group by it (Priority turns the groups' order round).
- **Board:** a row for each priority with a slot for every skill it can hold (a free slot shows as a faint outline), then the **bench**: the skills without a priority. Each skill shows its icon, its name and its keys on the icon's corner.

**Add a skill:** type 2 or more letters of a foe's skill in the **Add a skill** box and pick it from the list that opens (click, or arrow keys and **Enter**). Then choose its keys (see "Setting keys" below). Then give it a priority: a skill isn't reacted to until it has one.

**Selecting:** click a skill to select it. Hold **Ctrl** or **Shift** and click to select several, or press **Ctrl+A** for all. Click empty space (or press **Esc**) to select none.

**Right-click a skill** for its menu: its priority, **Set keys...**, **Clear keys** (it's then only shown in the log), **Switch off / on** (it keeps its priority) and **Delete**. With several skills selected, the menu works on all of them.

You can also:

- **Reset a row:** click the small **Reset** button under a row's name (Board) or at the right end of a group's name line (List), then click it again when it says **Sure?**. Every skill in that priority loses its priority and moves to the bench (Board) or "No priority" (List), keeping its keys. A click anywhere else on the list, or waiting 5 seconds, cancels the first click. A row with no skills has no Reset button.
- **Tick or untick** a skill (the list) to switch it on or off without losing its priority.
- **Double-click** a skill, or select skills and press **Enter**, to set their keys.
- **Delete** skills: select them and click **Delete** twice (or press the **Delete** key twice).
- **Edit the file:** the list is a plain text file (see "Saved lists" below). It can be opened in Notepad from the folder, and PixelSpike picks up the changes when it's saved.

With several keys, PixelSpike presses the first one whose skill is recharged. If none is recharged, it presses nothing and says so in the log.

The keys are key numbers, so check them after you change your skill bar.

A "?" icon means the name isn't a Guild Wars skill, so it can never match.

## Setting keys

There is one way to give skills their keys, on the **Equipped** and **My list** tabs: **Set keys for selected**.

1. Click **Set keys for selected** (on My list it starts with the skills you have selected). It turns into **Confirm**, and **Cancel** shows next to it. You can also start by clicking a skill on the Equipped tab, by double-clicking one on My list, or by adding a skill.
2. **Click the skills** to give keys to. Each gets a gold tick; click it again to take it away. Clicking a row's or group's name picks the whole row, and **Ctrl+A** picks everything.
3. **Choose the keys:** press them on the keyboard, or **click your skills on the skill bar** at the top of the window (each one you click gets a gold edge and a number for its turn; click it again to take it away).
4. Click **Confirm** (or press **Enter**). The keys replace the keys those skills had. **Cancel** (or **Esc**) leaves everything as it was.

Confirm needs at least one skill and one key. To take a skill's keys away, use **Clear keys** in its right-click menu.

## Priorities

Every skill on your list has a priority tier: **Rez**, **High**, **Medium**, **Low** or **None**.

- **Setting it:** on the My list tab, any of these:
  - **Click a skill's priority** (the coloured label on its line in the List) and pick one from the menu. A full tier can't be picked, and Rez only for resurrection skills; the menu says why.
  - **Right-click** a skill and pick one at the top of its menu.
  - **Drag** skills onto another group (the List) or row (the Board). **Drop a skill onto a skill of a full tier to swap the two.**
  - On the Board, select skills, then **click a row's name or a free slot** to move them there.
  - Press **1** (Rez), **2** (High), **3** (Medium), **4** (Low) or **0** (none) for the selected skills.
- **Rez:** the top tier, answered before everything else. It is for resurrection skills only and holds 2. These count as resurrection skills: Resurrection Signet, Resurrect, Rebirth, Restore Life, Vengeance, Light of Dwayna, Unyielding Aura, Flesh of My Flesh, Resurrection Chant, Renew Life, Death Pact Signet, Signet of Return and Sunspear Rebirth Signet. Any other skill is refused.
- **5 skills per tier:** High, Medium and Low hold 5 skills each, so with Rez 17 skills can be reacted to. When a tier is full, swap a skill into it (see above) or move one out of it first.
- **None means not reacted to:** a skill without a priority stays on the list, written dimmer, and PixelSpike ignores it.
- **What the tiers do:** when several foes use listed skills at the same moment, the highest tier is answered first. If a higher-tier skill starts while PixelSpike is still targeting the foe of a lower one, it switches to the higher one.
- **Inside one tier:** the foe you already target wins, then the nearest foe.

In the list's file a priority is written in front of the skill, like `(high) Backfire = 1, 2` or `(rez) Resurrection Signet = 1`.

## The Equipped tab

The **Equipped** tab shows your finished loadout and nothing else: one row per tier (Rez, High, Medium, Low) with a slot for every skill the tier can hold.

- **A filled slot** shows the skill's icon, its name and the keys that answer it. "no key" means it is only shown in the log.
- **A free slot** is a faint outline, so you see at a glance how much room each tier has. The top line says how many of the 17 are equipped.
- **A darkened skill** is switched off (unticked on My list). It keeps its slot but isn't reacted to.
- **Click a skill**, or **Set keys for selected**, to set keys (see "Setting keys" above).

Priorities aren't changed here. Add skills and set priorities on the My list tab.
## Delay and misses

So that answers don't always land at the same point of a foe's skill:

- **Delay:** type a minimum and a maximum in milliseconds, like `150` and `400`. Each time a foe starts a listed skill, PixelSpike picks a random wait between them (more often near the middle than at the ends) and presses only after it. If the foe isn't your target, the next-foe presses start straight away, so targeting happens during the wait. Leave both empty for no wait.
- **The delay doesn't look at how long the skill takes.** A skill that ends before the wait is over is missed (the log says "it ended during the delay" and it counts as Missed). Keep the maximum below the cast time of the fastest skill you want to catch.
- **Miss:** type a share, like `10`. About that many answers in 100 are pressed too late on purpose: the foe is targeted as usual, but the key is pressed just after its skill has ended. They're counted as **Late** next to the log, not as misses. **Rez skills are never missed on purpose.**

Both apply to every saved list. They are saved as `DelayMin`, `DelayMax` and `MissPercent` in `PixelSpike.ini`.

## Saved lists

You can keep several skill lists, for example one per build, and switch between them in the **List** box.

- **Save as:** type a name in the List box and click **Save as**. This saves a copy of the loaded list under that name and loads it.
- **Switch:** pick a list in the List box.
- **Delete list:** click it twice to delete the loaded list. The Default list can't be deleted.

Every change goes straight into the loaded list. There is no separate save step.

The Default list is `PixelSpike skills.txt`. Every other list is a text file of the same kind in the `lists` folder.

## The encyclopedia

The **Encyclopedia** tab lists the 20 most used skills of each profession (from `data\top20_skills.csv`), with how often each one is used.

- **Search:** type in the search box. Every word you type must appear in the skill's name, type, profession, attribute, campaign or description. For example, `interrupt mesmer` finds Mesmer skills that mention interrupting.
- **Narrow it down:** pick a profession or a kind of skill next to the search box. The kinds are **Spells** (every sort of spell), **Attacks**, **Signets**, **Glyphs**, **Skills** (plain skills, chants, echoes, forms, preparations, rituals and traps) and **Other** (shouts and stances).
- **Sort:** click a column's name (Skill, Rank, Profession, Used in builds) to sort by it. Click again for the other way round, and a third time for the usual order.
- **Details:** click a skill to see its type, profession, attribute, campaign, costs, cast and recharge times and description. It also says whether the skill is on your list. Elite skills are written in gold.
- **Add to my list:** select one or several skills (Ctrl or Shift and click) and click **Add to my list**, or double-click a skill. They go into the loaded list. Then press the keys the new skills should use, and **Enter**.

## What it reacts to

A foe's skill is answered when all of these are true:

- The skill is on your list, ticked, and has a priority (Rez, High, Medium or Low).
- The foe is computer-controlled, alive and within spell range (1248; change **Range** in Settings).
- Guild Wars is the window in front, so keys never go into another program.
- Your character is alive and you're in an area with foes.

Each use of a skill is answered once. With several at the same moment, the highest priority goes first. If the foe isn't your target, PixelSpike presses the next-foe key until it is. If the skill ends first, it stops and presses nothing.

**Your target changes when PixelSpike reacts.** Pause with **Num2** before typing in chat, because Tab and number keys would go into the chat box.


## If it isn't working

Look at the top line of the window first. It names the reason.

- **"Guild Wars isn't running":** start the game. PixelSpike connects by itself within 2 seconds.
- **"Can't read Guild Wars":** the line under it says why. If the game runs as administrator, right-click `PixelSpike.exe` and choose *Run as administrator*.
- **It says the game version isn't recognised:** Guild Wars was updated and PixelSpike needs an update. Send `PixelSpike log.txt`.
- **"Guild Wars isn't the window in front":** click on the game.
- **It says "pressed" in the log, but nothing happens in the game:** the game is probably running as administrator. Start PixelSpike as administrator too.
- **It presses the wrong skill:** check the keys in the Press column against your skill bar. The keys are your skill bar keys. If yours aren't 1 to 8, change `Keys=` under `[SkillBar]` in `PixelSpike.ini`.
- **"couldn't reach that foe with Tab":** the game's next-foe key didn't get to that foe. Check that **Next foe key** in Settings shows your game's key.
- **"Couldn't select the flag":** check that **Item - Nearest** and **Item - Next** in Settings match your game's keys.

Everything PixelSpike does is saved with the time in `PixelSpike log.txt`.

## The settings file

Everything is in `PixelSpike.ini`. The Settings page sets most of it, but you can also edit the file: save it while PixelSpike is running and the change takes effect.

| Setting | Where | What it does |
|---|---|---|
| `HoldMs` | `[General]` | How long each key is held down (default 50 ms). |
| `Beep` | `[General]` | Beep on pause (low) and resume (high): 1 = yes, 0 = no. |
| `OpenOn` | `[General]` | The tab PixelSpike opens on: `Equipped`, `My list`, `Encyclopedia` or `Last`. (`LastTab` is written by PixelSpike itself.) |
| `GlassColor` | `[Look]` | The glass colour as RRGGBB, like `9650D7` (Amethyst). |
| `Intensity`, `Opacity` | `[Look]` | How strong the glass colour is (0 to 100) and how solid the window is (40 to 100). |
| `Flags` | `[Pickup]` | Pick up flags: 1 = on, 0 = off. |
| `Distance` | `[Pickup]` | How close a flag must be, in metres (1 to 8, default 2). |
| `NearestItemKey`, `NextItemKey`, `InteractKey` | `[Pickup]` | Your game's "Item - Nearest", "Item - Next" and "Attack/Interact" keys (default `;`, `[` and Space). |
| `Pause` | `[Hotkeys]` | The pause key (default Num2, which is 2 on the number pad). |
| `List` | `[General]` | The saved list that's loaded. Empty means the Default list. The List box sets this. |
| `NextFoeKey` | `[Game]` | The game's "target next foe" key (default Tab). |
| `Range` | `[Game]` | Only foes this close are reacted to (default 1248, spell range). |
| `DelayMin`, `DelayMax` | `[Game]` | The random wait before each answer, in milliseconds. Empty means no wait. |
| `MissPercent` | `[Game]` | How many answers in 100 are pressed too late on purpose. Empty means none. Never a Rez skill. |
| `Keys` | `[SkillBar]` | The keys of your 8 skill slots, left to right (default 1 to 8). Only set here, not on the Settings page. |
| `X`, `Y`, `Width`, `Height` | `[Window]` | Where the window was last left and how big it was. PixelSpike writes these itself. Delete them to go back to the usual size. |

## Rules warning

Reading the game's memory and pressing keys for you is against ArenaNet's rules for third-party programs, even for accessibility, and an account can be banned for it. PixelSpike is built for fights against any enemy foe in the game.

## The old version

The earlier screen-reading version (marking boxes, build profiles, setup guide) is kept in the `old screen-reading version` folder.

## Building it yourself

Run `build.bat`. It needs `g++` (installed with `winget install BrechtSanders.WinLibs.POSIX.UCRT`). Only `PixelSpike.cpp` is compiled; it includes the `.h` files. The top of `PixelSpike.cpp` lists what each file does.

`item_test.h` is only used by a test copy that writes down every item near you (built with `-DITEM_TEST`); the normal build leaves it out. The app icon is Shatter Enchantment (`icon.jpg` and `PixelSpike.ico`). The `theme` folder holds the old Guild Wars frame pictures, which aren't used any more.
