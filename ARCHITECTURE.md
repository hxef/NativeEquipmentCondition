# How the plugin is put together

Native Equipment Condition is one DLL that gives Fallout 4 weapons and armor a
condition that wears down with use. It patches about 120 places in the
engine's code, reads what the load order says about weapons, armor, recipes,
perks and leveled lists, and draws its readouts into Fallout 4's own menus. It
ships no ESP and no assets, only the DLL, `NEC.ini` in `NEC/Config`, 1 language
file per language in `NEC/Translations`, a page for the Mod Configuration Menu,
the Papyrus API script `NEC.pex` for other mods, and `README.txt` and
`NEC_Papyrus_API.txt` in `NEC/Docs`.

Read `src/Features.cpp` next. It lists every feature in the order it runs.
Then read the header of whichever feature you are here for. Every header opens
with what the game does there and what the plugin does about it.

## Layers

```
src/Core/       plumbing every layer may use
src/Condition/  what condition is, and what putting it right costs
src/Gameplay/   hooks that change play
src/UI/         what is drawn into Fallout 4's own menus
src/Papyrus/    the script NEC that other mods call, bound to the engine's script VM
```

A file includes only from its own layer and the layers above it in that list.
`src/main.cpp`, `src/Session.cpp` and `src/Features.cpp` sit outside the ladder
and are the only files that know every feature. Every include is written from
`src`, so a file says `#include "UI/Repair/Workbench/Cost.h"` wherever it is.

Code the plugins of hxef share comes from Hxef Core, the submodule
`lib/hxefcore`, included as `hxef/...`: the start, the patching and its
report, the settings and the 2 ini files, the language files, the logs, the
MCM page, the menu movies and the reading of the lists of forms a mod ships
in a folder under NEC, such as Exclude (`hxef/ListFiles.h`). `src/main.cpp`
hands it NEC's Options through `hxef::Run`. NEC calls the library's code by
the library's names, such as `hxef::Flash::Member`, and a NEC header whose
namespace also holds NEC's own code, such as `Core/TraceLog/TraceLog.h`,
brings in the library's names one by one.
NEC also defines the tables and hooks Hxef Core asks a plugin for, each by its
full name, such as `hxef::Settings::Gates()`, beside the NEC code it answers
from. Where NEC's own table has another shape, `Core/Reshaped.h` builds the
library's from it while compiling.

## Files

```
src/
  main.cpp                   the entry point, the Options NEC hands Hxef Core, and NEC's work at each message, load and movie
  Session.h/.cpp             forgetting the last game and measuring the load order again, at a load, a new game or the main menu
  Features.cpp               every feature, in the order it runs
  pch.h                      what every file includes first

  Core/
    BenchRow.h/.cpp          the row a workbench's item list has highlighted, for the repair and the SCRAP button
    ItemCards.h/.cpp         asking the Pip-Boy to rebuild its item cards
    ListFolders.h            the 5 folders whose .ini files NEC reads as lists, and all 5 for the main MCM page's line
    LogFiles/
      LogFiles.h             NEC.log and the other logs, from Hxef Core, and their sizes
    OtherSide.h/.cpp         the inventory the open container or barter screen lists beside the player's, and its lists built again
    Parts.h/.cpp             every part another mod can take from NEC, and what each setting works through
    Pieces.h/.cpp            the pieces of every part
    PieceRows.h              what each piece needs and the part it belongs to, for Pieces.cpp, Places.cpp and Parts.cpp
    Places.cpp               which pieces each patched place is, and the places a recheck lets wait for their menu
    Refs.h                   the container a reference sits in, which more than 1 of NEC's files asks
    Reshaped.h               a table of NEC's in the shape Hxef Core reads it, built while compiling
    ScriptEvents.h/.cpp      the events other mods' scripts hear, as every place that changes an item notes them, and the gate of a save load
    Settings/
      Settings.h             every setting, read from NEC.ini by Hxef Core, and a change kept in NEC_custom.ini or a preset's file
      Cnd.h                  the CND stepper of each place and the Gate a feature's row turns on with, which Settings.h includes
      Features.h             the settings under [Features], which Settings.h includes
      Line.cpp               every switch and number in NEC.ini's order, which Hxef Core writes NEC.log's Settings line from
      Hooks.cpp              the master switch and the lists of settings, for Hxef Core
      Tuning.h               the settings under [Balance], which Settings.h includes
      Hud.h                  the settings under [HUD], which Settings.h includes
    Text/
      Text.h/.cpp            the plugin's own sentences, 1 function each, and the MCM page's lines Hxef Core asks for
      Lines.h                what the files here and in Names and Menu share, and the keys the build writes from en.ini
      Repair.h/.cpp          the repair question and the bench's sentences, which Text.h includes
      Trader.cpp             what a trader says about a repair, in the barter screen's word for caps
      Tips.cpp               the loading screen's tips
      Names/
        Names.h              the names of every part and piece, what a setting's sentence says in place of a piece's name, and the words of the places no mod takes, each also in Hxef Core's shape
        Names.cpp            those tables for Hxef Core
      Menu/
        MenuSwitches.cpp     the MCM page's switches: help, and the bug report logs switch's name
        MenuWear.cpp         the MCM page's wear speeds, yours, NPCs' and automatic weapons': names and help
        MenuNumbers.cpp      the MCM page's other Balance numbers: names and help
        MenuHudLog.cpp       the MCM page's HUD settings: names and help, and the HUD bar sliders' default
        MenuButtons.h/.cpp   the UI page's Reset UI settings: its name and help, and its box's body
    TraceLog/
      TraceLog.h             the trace logs, for lines that arrive in floods, from Hxef Core, and which file a line goes to
      Words.h/.cpp           how a line names an actor, a form and a damage type, which TraceLog.h includes

  Condition/
    Condition.h/.cpp         the reading, its bounds, the share a stat keeps, what takes part, the write
    Crew.h/.cpp              the share of the NPC rates the player's companions' and settlers' gear wears at
    Equipped.h/.cpp          what an actor holds and has on, and writing to the copy in use
    Excluded.h/.cpp          the weapons and armor a patch's file in NEC/Exclude tells NEC to leave alone
    WearList/
      WearList.h/.cpp        the wear and damage a file in NEC/Wear sets by weapon, weapon mod or keyword
      Table.h                what the files set, for this folder
      Pick.cpp               the lines that count for 1 copy of a weapon
    UniqueID.h/.cpp          the number that names 1 stack inside a container to a script
    Materials/
      Materials.h/.cpp       what an item is built from, the mod recipe index and the ordinary make
      Index.h                the index, for this folder
      Bill.cpp               the bill of parts and the order it is charged in
      Components.cpp         which component prices a form, a junk item by its own Components list
      Loose.h/.cpp           the mods a copy hands back as loose mods, as a mod swap at the bench does
      Scrap.cpp              the scrap recipes the bench reads and the lists they name, read at Load, again at every save load, new game and coc from the main menu, and where a script can add to one
      Yield.h/.cpp           how many of a component a worn copy's scrap count goes in as, and what a spare is worth
    Repair.h/.cpp            what a worn item owes, and the card percent a repair slider counts from
    WeaponWear/
      WeaponWear.h/.cpp      which weapons take part, wearing the copy in hand
      Rate.h/.cpp            how fast a weapon wears
      DamageKinds.h/.cpp     the ordinary weapon of each damage type
      Sources.h/.cpp         the trace log's list of where each weapon keeps its damage
      Copy.h                 wearing the copy in hand, the write the player's wear and an NPC's share
      Theirs.cpp             an NPC's weapon wear, which never waits for their inventory
    ArmorWear/
      ArmorWear.h/.cpp       which armor takes part, wearing a piece somebody has on
      Mods.h/.cpp            which armor mods add protection, an effect or a bonus, the first row to load
      Skins.h/.cpp           which pieces the game wears as a race's or a character's skin, measured with the mods
      Rate.h/.cpp            how fast a piece of armor wears
      Health.h/.cpp          how much longer a copy lasts for the mods that change its Health
    CraftingPerks/
      CraftingPerks.h/.cpp   the perk behind an item, the player's rank in it
      Ladder.h/.cpp          walking a perk's ring of ranks
      Perks.h/.cpp           what every recipe says about perks: the gates, the fallbacks and the perk page lines
      Recipes.h/.cpp         which perks a recipe needs and what its mod reaches, a weapon's kind
      Description.h/.cpp     the lines every rank of a crafting perk and of Scrapper grows on the perk page
    Provenance/
      Provenance.h/.cpp      where an item came from and who carries it
      Supply.h/.cpp          walking the leveled lists, where each one sits
      Care.h/.cpp            what a character is issued, where they sit
      Area.h/.cpp            where a place sits, from what its containers and characters start with
      Rank.h                 where a measurement sits against the rest

  Gameplay/
    ArmorEvents.h/.cpp       wear on the armor a blow lands on, on anybody
    ArmorRating.h/.cpp       a worn piece of armor protects less
    CritMeter.h/.cpp         fewer criticals from a worn weapon
    BrokenEquip.h/.cpp       a broken item comes off and stays off until repaired
    ItemValue.h/.cpp         a worn item is worth less
    InHand.h/.cpp            the condition of the weapon in the player's hands, measured once a frame
    Jam.h/.cpp               a worn gun can jam, and the reload call
    FireRate/
      FireRate.h/.cpp        a worn automatic weapon fires slower
      Cuts.h/.cpp            a worn blade's held attack cuts less often
    FoodSpoil/
      FoodSpoil.h/.cpp       food that spoils with time, its 4 parts, and food carried before it was on
      Food.h                 what the folder's files share
      Kinds.h/.cpp           each food's kind from the game data: raw, crop, cooked or never spoils
      FoodList.cpp           the kinds a mod gives its own food, from NEC/Food, and every food as a line of that list
      FridgeList.cpp         the containers that keep food as a fridge does, from NEC/Fridge
      FoodLog.cpp            NEC.food.log: the settings in force, what each .ini list does, and every food's kind
      Fridge.cpp             food going into or out of a fridge keeps its days spent at the fridge speed
      FridgeSwitch.cpp       a script's fridge switch on 1 container, and whether a container is a fridge now
      Stamp.h/.cpp           the day food started to spoil, how fresh it is, found food's start, and the door that stamps it
      Order.cpp              the stack closest to spoiling first, or the freshest, as Food stacks says
      Lines.cpp              a line of its own in the menus for each 0.1% of CND, as Food stacks says
      NameTag.cpp            a name tag that only repeats the food's name comes off, so its stacks show as 1
      Eat.cpp                spoiled food heals a tenth, nothing in Survival, and gives more rads
      Rads.cpp               the rads spoiled food adds, through the food's own rads effect
      Hunger.cpp             spoiled food fills a tenth of the hunger in Survival
      Sickness.cpp           spoiled food makes you sick 5 times as often in Survival
      Cook.cpp               cooking and chemistry stations leave spoiled food out and take fresh pieces only
      Fertilizer.cpp         a chemistry station's Fertilizer row turns 10 spoiled food into 1 Fertilizer
      Bodies.cpp             food on the dead starts to spoil
      Sweep.cpp              food whose time ran out turns spoiled, name tags come off and lines follow as a menu opens
    Aim/
      Aim.h                  a worn gun is less accurate and carries its damage less far
      Accuracy.cpp           every shot's spread, the crosshair and the VATS hit chance
      Range.cpp              how soon a ranged hit's damage falls off
    HealthDamage/
      HealthDamage.h/.cpp    the feature and its install
      Hooks.h                what the folder's files share
      Curve.h                the damage line
      Trace.h/.cpp           telling a repeated reading from a new one, and the wear list line a damage floor comes from
      Combat.cpp             the blow: physical damage, damage types
      Effect.cpp             the object effects a blow or a shot casts
      Blast.cpp              an explosion: its damage and its object effect
      Card.cpp               the item card's damage
    Scrapping/
      Scrapping.h/.cpp       worn gear scraps into fewer components, and the count the 2 places share
      Bench.cpp              the bench's SCRAP list, scaled by the copy the yes takes
      Workshop.cpp           workshop mode's scrap lists, scaled by the object scrapped
    SpawnCondition/
      SpawnCondition.h/.cpp  the roll at the door of every inventory
      Band.h/.cpp            the roll, either side of an item's middle or in a trader's band
      Fill.h/.cpp            a list filled from a container's record, its plain lines and its stock record
      Food.h/.cpp            found food's starting freshness
      Guards.h/.cpp          what marks a save being applied, a game recording no change, a console command, a script's gift and a restock, the folder's scope, and what the player carries
      Handover.h/.cpp        an item changing hands, SpawnDupe's copies and the item a station makes
      Look.cpp               the first look at loot lying in the world, rolled as the player's pickup would roll it
      LooseItem.cpp          a trader's loose item, 1 roll for the copy on the barter screen and the item in the world
      Owners.h/.cpp          who a stack goes to, and which of them get it at full condition
      Roll.h/.cpp            a stack's first condition, and splitting a stack that arrived several at once
      Trace.h/.cpp           what the trace log is told about a stack
      World.h/.cpp           loot lying in the world, marked when the game makes it and rolled by its first holder
    WeaponEvents/
      WeaponEvents.h/.cpp    the fire call and the shot sink
      Hits.h/.cpp            the hit sink, and what a blow was

  UI/
    LoadingTips.h/.cpp       the plugin's own tips on the loading screen
    InspectPrice.h/.cpp      the price on the inspect screen at a trader
    FridgeIcon.h/.cpp        the fridge icon the quick container and the item card share, made and sized to a line of text
    PerkChart.h/.cpp         every line of a perk's description on the level up perk chart
    Roles/
      Roles.h/.cpp           the tests every part shares: on screen, a part's box, a point to and from the stage, the found, noted and missing lines, a movie's name and a box in a line
      Conventions.h          the method and member names some menu movies share beyond the vanilla ones
      Bars.h/.cpp            every button hint list a menu draws
      Columns.h/.cpp         the list columns a menu movie lets mods add, and a card row added to them
      Card.h/.cpp            the item card and its CND row
      Hud.h/.cpp             the ammo counter, its divider, numbers and colour, the parts beside it, where a quick container row's name starts and ends
      ContainerName.h/.cpp   the container's name at the top of the quick container
      QuickRow.h/.cpp        what stands at a quick container row's right edge, where its CND goes
      TraderSide.h/.cpp      the trader's side of the barter screen, the bracket around their list, its title, what it draws and what the screen draws beside it
      Rollover.h/.cpp        the pickup prompt: the name and the button hints under it
      PerkCard.h/.cpp        the perk chart's card and the field its description prints in
      Boxes.h/.cpp           the parts of the bench's confirmation box, where the bench's button bar starts, and whether the barter screen's quantity box is open
    Mcm/
      Bridge.h               what NEC's own files here share
      Hides.h                the hidden switches that hide rows while a setting makes them moot
      FollowUps.cpp          what the game keeps worked out from a setting, done again a frame after a change
      HudBar.cpp             the HUD bar sliders: the bar's place in HUD units from the screen's top left, with the screen as their range
      Buttons.cpp            the Reset UI settings button and the box it opens
      Answers.cpp            NEC's own rows for Hxef Core: the hides, the HUD bar sliders and what a change sets going
      UiPage.cpp             the settings of the UI page, which Reset UI settings puts back to their defaults
    Hud/
      HudParts/
        HudParts.h/.cpp      what the HUD readouts share
        Readout.h/.cpp       the readout itself, a bar, the penalty mark and the word CND
        Percent.cpp          the texts a readout writes in place of its bar at Percent
        Draw.cpp             the boxes and text fields a readout is built from
      HudCondition/
        HudCondition.h/.cpp          the Weapon CND bar by the ammo counter: the movie
        Frame.h/.cpp                 the frame listener, which follows the counter, draws the bar's level and fades it
        Listener.h                   the frame listener's class, which Frame.cpp and Layout.cpp share
        Layout.cpp                   the frame listener laying the bar out at its spot and size and placing it on screen
        Spot.h/.cpp                  where the bar and its word go, the divider's place or the nearest free spot, the NEC.log line, and the bar at its size
        Boxes.h/.cpp                 the boxes that search works with: what the HUD shows by the counter, the bar's box, what a box covers and the places to try beside it
        Place.h/.cpp                 where the readout sits in the counter's parent, by the counter or standing alone from the screen's top left corner, moved by fHudBarX and fHudBarY and held whole on screen, and that place kept for the MCM page
        Table.h/.cpp                 at Percent, CND over the line and the percent under it, and the line box that runs the line on
      PowerArmorCondition/
        PowerArmorCondition.h/.cpp   the frame listener and the movie
        Dash.h/.cpp                  finding the dash through its own camera
        Layout.h/.cpp                laying the bar out in the movie
        Lines.h/.cpp                 at Percent, CND over the percent right of the dash's ammo box
      PickupBar/
        PickupBar.h/.cpp             the Pickup CND bar under the name in the pickup prompt: its install and the movie
        Look.h/.cpp                  the item the prompt stands for, as the game builds it, and its roll on the first look
        Bar.h/.cpp                   the bar in the HUD's prompt, or the percent at Percent
        Names.h/.cpp                 whether the prompt names the item NEC read
      QuickContainer/
        QuickContainer.h/.cpp        the feature: its install and the movie
        Rows.h/.cpp                  the rows as the game builds them
        Meters.h/.cpp                the meters on the HUD's rows
        RowLayout.h/.cpp             how a row fits its name, icons and meter
        RowPlace.cpp                 where a row's CND stands, and its number at Percent
        Draw.h/.cpp                  how one meter or number looks
        FridgeIcon.h/.cpp            the icon beside a fridge's name
    Inventory/
      Pipboy.h/.cpp          a worn out item's or spoiled food's name faded in the Pip-Boy, and each entry's wear rate
      PaperDoll/
        PaperDoll.h/.cpp     the feature, a CND bar over each region of the apparel tab's paper doll
        Regions.h/.cpp       the lowest condition worn over each region, read through the task queue
        Room.h/.cpp          where each bar sits and how far it may grow before it meets the figure or a tab name, and each bar's state and layout
        Numbers.h/.cpp       at Percent, CND and the percent over each region, all at 1 size that fits
      ItemCard/
        ItemCard.h/.cpp      the feature: its install and the movies
        Cards.h              what the folder's files share
        Hooks.cpp            the CND row
        Food.cpp             the CND row on food, 0 once spoiled
        Rate.cpp             the fire rate a card prints, and the sort's note of each stack
        Aim.cpp              the accuracy and range a card prints, and the sort by accuracy
        Raise.cpp            moving the row up past Damage
        FridgeIcon.cpp       the icon on the CND row of food in a fridge
        ConditionBar.cpp     at Item card CND Bar, the framed bar in the number's place
        WearRate.cpp         the wear rate beside the condition on the CND row
        WearRateForms.h/.cpp fitting the wear rate into the row or the cell beside it
        Effects.cpp          what spoiled food gives, on its card, the HP bar and STAT Effects
        PowerArmor.cpp       a power armor piece's Health shown as CND, by its switch
        Column.cpp           the CND row's own column in a UI replacer's item lists, by its switch
    Repair/
      SelectedItem.h/.cpp    the item highlighted in a menu's list
      Restore.h/.cpp         writing a repair onto one copy of an item
      RepairPrompt.h/.cpp    asking how far to bring a worn item back
      Gains.h/.cpp           what a repair adds to the card's damage or resistances by type
      ConsoleRepair.h/.cpp   setting the weapon in hand or the armor worn from the console
      ConfirmScroll.h/.cpp   the box the bench puts up, grown and scrolled
      Columns/               the repair boxes' rows in columns: the cells measured, the rows fitted to the box's room and sent as html
      Workbench/             repairing at the weapon and armor benches and from the Pip-Boy's inspect screen
      VendorRepair/          paying a trader to repair weapons, armor or clothing, their stock, the trader list from NEC/Traders and the sign under their caps, above their list or left of it

  Papyrus/
    Papyrus.h                the script NEC that other mods call
    Natives.h                every function of NEC.psc that NEC.dll answers, as the script VM calls it
    Items.h/.cpp             finding the item a script names again at every call, GetHolder, GetBase, GetCount
    Handles.cpp              GetItems, GetEquippedWeapon, GetWornItem, GetWornItems
    Numbering.h/.cpp         numbering a stack for its handle
    Writer.cpp               SetCondition, Damage, Repair, Wear and RollCondition, through 1 writer
    Readers.cpp              IsTracked, WhyNotTracked, GetCondition, IsBroken and IsUnrolled
    Curves.cpp               the shares and the jam chance NEC applies at a condition, and the wear of 1 use
    Repair.cpp               the bench's bill, its free mend and supplies only points, the mod lock, the perk discount, scrap, spares, a trader's limit and price
    Food.cpp                 a food's kind, days, freshness and fridge, and setting it fresh or spoiled
    Events.h/.cpp            the task that runs what a write leaves and hands the waiting events to the scripts registered for them
    Works.cpp                what a write leaves for that task: the item cards, the armor rating, putting a broken weapon away
    Pack.h/.cpp              an event's arguments packed as exactly the types its callback declares
    Log.h/.cpp               NEC.papyrus.log: each script VM built, the scripts each event reached first, and the errors in a script's calls
    Register.cpp             the bind, which F4SE runs each time the game builds its script VM
    Waiting.h/.cpp           a call that finds an inventory locked, run again at the VM's next update
    Version.cpp              GetVersion, GetVersionString, and NEC.pex's version checked against NEC.dll's
    Settings.cpp             IsFeatureOn, IsFeatureTakenOver and the settings by their MCM ids
```

The words themselves are in `publish/Translations`, 1 file per language, and
the files under `Text/` hold keys, not words. Each build writes
`Core/Text/Keys.h` from `en.ini` into the build folder and checks the other
files, and the language files NEC ships are each NEC's file with Hxef Core's
lines of the same language after it, see `lib/hxefcore/xmake/texts.lua`.

The script's source is `publish/Scripts/Source/User/NEC.psc.in`, and its
comments are the API's document. Each build writes `NEC.psc` from it with the
version and compiles `NEC.pex` from that, see `xmake/papyrus.lua`. `xmake
apidoc` writes the document from those comments into
`publish/NEC_Papyrus_API.txt` and `publish/nexusmods/article_api.bbcode`, and
`xmake release` stops when either differs from a fresh run, see
`xmake/apidoc.lua`. The copy after each build and the steps of `xmake
release` every plugin of hxef shares are Hxef Core's,
`lib/hxefcore/xmake/deploy.lua` and `release.lua`, and `xmake.lua` keeps what
goes into which folder.

A feature that has grown past one pair of files has a folder named after its
namespace: the feature's own header and source, a private header for what the
files share, and one file per job.

## How it runs

A feature is a namespace with up to 4 entry points, see `hxef/Feature.h`,
and one row in `src/Features.cpp`. Hxef Core walks the rows, see
`hxef::Run`:

1. **Install**, once, after every plugin has loaded and before any game
   thread runs. Code is patched. No game data exists yet.
2. **Load**, every time game data has loaded: as the game starts, and again
   after every full reset, which is the game deleting every form and loading
   every file again after a prompt about changed DLC, Creations or a save's
   load order. Everything measured from the load order is measured here first,
   and a patch's list in `Data/F4SE/Plugins/NEC/Exclude` is read, which takes
   the items it names out of everything NEC does, see
   `src/Condition/Excluded.h`.
   Just before it, Hxef Core reads the player's language file, see
   `src/Core/Text/Text.h`.
3. **Unload**, just before a full reset deletes every form, in reverse order,
   so a feature lets go before anything it read from does.
4. **OnMovieLoaded**, for every menu movie the game loads, through Hxef
   Core's 1 doorway, with NEC's own work for each movie before and after it
   in `src/main.cpp`.

The script VM comes apart at every full reset, so the Papyrus layer binds its
functions each time F4SE asks and keeps no VM. A function reads NEC's live
values at every call and keeps nothing for the next. An item function holds
the item's inventory as a writer while it reads or writes, and what may not
run under that lock goes as 1 task on F4SE's queue. A place that changes an
item notes its event in `src/Core/ScriptEvents`, and that task hands it on,
so no script runs inside NEC.

Outside the 4 steps, `src/Session.cpp` drops what play remembers of the last
game, the gun that jammed, the fire speeds, the weapon in hand, the HUD's last
reading and the NPC wear still waiting for a busy inventory, when a save
loads, a new game begins or the main menu opens. As a save loads, a new game
begins or a coc from the main menu leaves its loading screen, it also
measures again what a DLL mod can change after game data loads, in an order
its comments explain. Every loading screen reads the scrap lists again as it
closes, for an item a script added to one. Once a save has loaded with Worn
loot on, it sets the weapons and armor the player carries with no condition
to full.

Every row runs at every step whatever its switch or CND stepper says. Its
hooks ask it on every call and leave the game as it is while it is off. Every
hook does the same while bNecOn is off, see `src/Core/Settings/Hooks.cpp`. A
row whose switch or stepper is left to another mod is not installed and adds
nothing to a movie, see `hxef/Feature.h`. Every setting is read once, as the game starts, see
`src/Core/Settings/Settings.h`, and the MCM page changes any of them on the spot, see
`hxef/Mcm.h`.

Every place NEC patches belongs to a part, see `src/Core/Parts.h`, the name
NEC.log and the MCM page use. Where another DLL patches a place too, NEC
shares it when it can. When it cannot, NEC leaves that place to the DLL, and
NEC.log and the MCM page name each piece that goes off with it. NEC reads
every place back as the game runs and never writes game code after it
installs, see `hxef/Patch/Patch.h`.

Weapons and armor are the 2 kinds of item that wear. Each kind is a folder
under `src/Condition/`, one case in `Condition::WhyNoCondition`, a start in
`Condition::Start`, a reader in `src/Condition/Equipped.h`, and its own
Gameplay features, each a row in `src/Features.cpp`. The item cards, the
Pip-Boy and the quick container read `Condition::Tenths`, the CND bars fill to
`Condition::CardWhole`, a scrap yield counts from `Condition::Percent`, and
none of them ask what kind of item it is. The repairs and the roll at the door
ask it only where weapons and armor part ways, and a sentence that has to name
the kind asks `Condition::KindOf`. Another kind would be the same again.
