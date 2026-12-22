Native Equipment Condition (NEC)
================================

Born as a concept in 2019, it quickly outgrew what the Creation Kit and
Papyrus could reach, so I took the standalone DLL route and built it around
one idea: weapon and armor condition that looks like it was always in the
base game.

Fallout 4 shipped a fairly deep crafting system, with scrap, components and
weapon mods, and still left out repair, a missed chance if there ever was one.
Wear and repair add another layer to the game economy, giving all that junk and
those caps a real use, and they go hand in hand with Survival, where every
bullet and every scrap already counts.

In 2026, the game finally got the condition system it should've shipped with,
one that looks like part of the game itself and not a mod bolted on as an
afterthought. No feature creep, no bloat. It just works™, except this time it
actually does.

DOES WHAT, EXACTLY?
Your weapons and armor wear down as you use them, the way they did in
Fallout 3 and New Vegas. Worn weapons and armor lose effectiveness and sell
for less. Keep them in shape at a workbench with a few supplies, plus
components for deeper wear, or with a spare of the same weapon or armor, or
pay a trader in caps.

Worn gear can't be modded until it is repaired to full, so swapping in cheap
mods can't cut the repair bill. The "Workbench modifications from" slider in
MCM eases this or turns it off.

Done natively, in one F4SE plugin: no ESP and no new assets besides an
optional MCM page and a Papyrus API script for modders. It reads
weapons, armor, recipes, perks, leveled lists and game settings from your load
order as the game loads, for easier compatibility with other mods, including
ones that add new gear.

WEAR AND TEAR
Weapons:
* Your weapon wears with every shot you fire and every melee hit you land, and
  harder with a bash or a power attack. Weapons that hit harder wear faster per
  shot, and ones built from pricier components wear slower. Fast automatics
  like the Minigun wear less per shot, as if they fired at an ordinary
  automatic's pace.
* A worn weapon does less damage, yours and NPCs' alike, down to 66% at 0
  condition.
* Worn guns lose accuracy and range, and worn automatic weapons fire slower,
  each down to 75% at 0 condition.
* A worn weapon fills the VATS critical meter slower, down to 50% of its rate
  at 0 condition, like in Fallout 3, where worn weapons landed fewer critical
  hits.
* Your worn guns can jam, starting at 50% condition. "Jams start at" and
  "Jam chance at 0 condition" in MCM set where they start and how often.
* Your weapon is unequipped automatically when it breaks, and can't be
  equipped again until it is repaired.
* NPC weapons wear too, by default a third as fast as yours. A weapon worn out
  to 0 stays in their hands.

Armor and clothing:
* Every hit that lands wears the armor and clothing on the limb it struck,
  yours and NPCs' alike. Explosions wear every piece, and pieces that cover no
  limb, like a mask or a super mutant's armor, share each hit between them.
* Worn armor protects less, yours and NPCs' alike, down to 66% at 0 condition.
* Armor mods that change a piece's Health, by a multiplier or a flat amount,
  make it wear slower or faster by the same share.
* A broken piece stays on and keeps its bonuses, like a +1 to a stat or a
  legendary effect, until you take it off. After that it can't be equipped
  again until it is repaired.
* Apparel with no protection, no bonus and no slot for a mod that adds one,
  like a wedding ring or a surgical mask, wears like armor. With "Plain
  apparel never wears" switched on in MCM, it never wears and shows no CND.
* Power armor wears and is repaired at the power armor station as it always
  was, but a damaged piece sells for less, and so does a drained fusion core.

All gear:
* Price drops faster than condition, on the Fallout 3 and New Vegas curve. An
  item at half condition is worth 35% of its full price, whether you buy it or
  sell it.
* Worn gear scraps into fewer components at a workbench and in workshop mode,
  down to 1 component for a broken item, its most common one.
* The weapons and armor that companions and other essential NPCs come with
  never wear on them, since some of it can never be handed to you to repair.
  Once an item has passed through your hands, it wears like any other item you
  own, on you or on them.

LOOT WITH A HISTORY
* Weapons and armor turn up already worn. Each gets its condition the first
  time it lands in an inventory: an NPC's, a container's, a trader's stock, or
  yours when you pick up one outside a container. That happens only once, so
  its condition is never rerolled, no matter who carries it or where it gets
  dropped.
* The condition is a roll, weighted by where the item came from and who
  carried it. A raider's pipe gun has seen better days, while a well equipped
  faction like the Brotherhood or the Gunners keeps its gear in better shape.
  Gear outside containers, on shelves, tables and the ground, lands at around
  35 to 80%, depending on how well stocked its area is.
* Most quest rewards arrive new, and so does everything companions and other
  essential NPCs start with.
* Legendary gear you find in chests or buy from traders arrives new.
  Legendaries dropped by enemies still turn up worn.
* About 1 item in 100 ignores all that, so a raider can drop a pristine rifle,
  and a Courser a beaten one.

REPAIR AT THE WORKBENCH
* At the weapon or armor workbench, select a worn item and press REPAIR (C on
  the keyboard or the left bumper on a pad), while RENAME keeps its own key.
  Under a UI mod whose button bar cannot show C, REPAIR and MEND stay on T.
  Choose how far to repair it in steps of 10%, and pay in supplies, plus the
  components it is built from for deeper wear.
  Beside each step the box shows what it adds to the item's damage or
  resistances by type, and the box of spares does the same for each spare, in
  columns unless "Repair rows in columns" is off. Gear with no scrap recipe,
  like Grognak's Axe, costs what gear of its kind most often scraps into, and
  wears at the same rate. Short of components, you get the power armor
  station's list of what the repair takes, with the ones you lack faded.
* Carrying a spare of the same item? USE A SPARE in the repair box takes it
  apart for the repair. The more its scrap is worth, the more condition it
  restores, and the components left over go to your inventory. "Spare worth"
  sets how much condition a spare restores, but you never get back more
  components than it holds. Rank 1 of the Scrapper perk also counts a spare's
  uncommon components, rank 2 its rare ones, and Far Harbor's rank 3 counts
  more of the uncommon ones.
* "Keep spare mods" in MCM hands back the mods of a spare that a repair does
  not need as loose mods. By default you pick from a list which ones the
  repair uses up. You can pick the ones to keep instead, let the cheapest or
  priciest be used up first, or turn it Off to use up the whole spare.
* "Pip-Boy repairs" in MCM, off by default, lets you repair from the Pip-Boy
  as in Fallout 3 and New Vegas. Inspect a worn weapon or armor piece and
  press REPAIR to use up a spare, or to repair it as at a workbench.
* Barely worn gear, from 97.5%, gets a MEND button instead, which fixes it on
  the spot for free. The 97.5% is the "Free mend from" setting. 100 turns MEND
  off, and 0 mends everything for free.
* Crafting perks like Gun Nut, Science!, Blacksmith and Armorer make repairs
  take fewer components, down to half at the top rank. The perk behind most of
  an item's components sets the discount, and each rank's description says how
  much. The perks count too when a skill mod like Classic NV Skill System
  grants them from your skills.
* Every repair also takes supplies (oil and cloth for a gun or a powered melee
  weapon such as the Ripper or a Heated Super Sledge, adhesive for other melee
  weapons, and adhesive and cloth for armor and clothing). From 87.5% that is
  all it takes. MEND, a spare and a trader take none, and "Servicing supplies"
  at 0 turns them off.
* When a repair takes components, the repair lock asks for the crafting perk
  rank the gear's mods need. Gear whose mods ask Gun Nut 3 repairs from 25%
  with Gun Nut 2, from 50% with Gun Nut 1 and from 75% with no rank. Most gear
  on standard parts repairs at any rank, and a spare or a trader repairs
  anything. "Lock repairs" turns it off or asks every item for the last rank.
* A repair earns the same XP as crafting a mod from those components.
* With "Workbench repair cost" at 0, every repair is free and done on the
  spot, broken gear included.

REPAIR AT A TRADER
* Out of spare components? Gun shops, armorers and clothiers repair their kind
  of gear for caps. Those caps stay in the trader's till, ready to buy the loot
  you haul in next.
* On the barter screen, a sign shows how far a trader repairs weapons, armor and
  clothing.
* To repair, select a worn item on your side and click REPAIR, or press C on the
  keyboard or the left bumper on a pad. Each step shows its price and what it
  adds to the item's damage or resistances.
* How far a trader repairs a kind of gear depends on what they restock. The more
  different guns, armor or clothing, the further they repair that kind. Only the
  best stocked shops repair to 100%. A new settlement weapon stand stops at 30%,
  Lucas Miller's armor caravan climbs from 40% to 70% as you level up, and
  Ronnie Shaw's fully upgraded store reaches 90%.
* A kind that is only a small share of a trader's stock is repaired less far, or
  not at all. Ammunition, grenades and mines count on the guns' side.
* Traders also sell a kind of gear in better shape the further they repair it.
  It sells at 30% to 50% condition where they repair it to 30% or not at all,
  and at 85% to 100% in the best shops. Apparel with no protection, no bonus
  and no slot for a mod that adds one sells new.
* Traders from other mods work the same way.

SEE IT AT A GLANCE
* CND on the item cards, with the worn damage, resistances, fire rate,
  accuracy and range.
* Beside CND, how fast the item wears or spoils, x1.0 for an ordinary item of
  its kind. While you try a mod at a workbench, marks beside it show that the
  mod makes the item wear slower or faster, as on Weight.
* CND bars on the HUD ammo counter, the power armor dash, the pickup prompt and
  the Pip-Boy apparel figure, and meters for condition and a food's freshness
  on the quick container's stacks. When you set "Weapon penalties start at" or
  "Armor penalties start at" from 0.01 to 0.99 in MCM, the bars by the ammo
  counter, on the dash and on the apparel figure mark that point with 2 small
  notches, as in New Vegas. Each of these places and the item cards can show
  CND as a bar, a percent or not at all, and each HUD bar has its own place and
  size in MCM.
* Broken items fade out in the Pip-Boy lists.

MAKE IT YOURS
* With MCM, every setting changes on the spot. The main page shows NEC's
  version, "All NEC features", the presets, "Lock settings", Log, any part
  another mod took over and how many .ini lists NEC read. The Weapons, Armor,
  Loot, Repairs, UI and Little extras pages hold the rest, where you switch
  features off or tune wear, penalties, loot condition, prices and repair
  costs.
* Without MCM, NEC.ini in Data\F4SE\Plugins\NEC\Config explains every setting.
  Copy a line into NEC_custom.ini beside it, under the same section heading,
  change the value and restart the game.
* Either way your changes go in NEC_custom.ini, or into the presets' Custom
  folder while a preset other than Default is picked, and NEC.ini stays as it
  ships. The mod comes without a NEC_custom.ini, so an update never wipes your
  settings. With Mod Organizer 2, keep NEC_custom.ini and the Custom folder in
  their own mod or in overwrite.
* Presets. The "Preset" row on NEC's main MCM page picks a preset, a set of the
  gameplay settings. Default is NEC.ini's values. Casual makes gear wear half
  as fast and repairs cost half. Hardcore makes gear wear 1.5 times as fast and
  repairs cost more, and a repair that takes components asks crafting perk
  ranks. New Vegas repairs from a spare in the Pip-Boy and none at the
  workbench, as Fallout: New Vegas did. Your changes to Default, a shipped or a
  downloaded preset show as (Custom) and are kept for it alone, so picking
  another never loses them, and "Reset preset" drops them. "Save as new preset"
  makes a preset of your own to share, and "Delete preset" removes it.
  "Reset preset" and "Delete preset" ask first. A preset changes only gameplay.
  The UI page, the settings on other pages that only change what a menu shows,
  the 2 price switches on the Loot page, "All NEC features" and the log stay as
  you set them. Presets you download go in
  Data\F4SE\Plugins\NEC\Config\MCM_Presets, and a preset you save goes in its
  Custom folder.
* "Lock settings" on NEC's main MCM page locks every setting but the 3 under
  Log, so you cannot ease one when the game gets hard. "All NEC features" and
  the presets are out of reach too. To unlock, set bLockSettings=0 in
  NEC_custom.ini and restart the game.

LITTLE EXTRAS
* Food spoiling, off until you switch it on, makes food you or a companion
  carry, and food on the dead, spoil over game days, slower in coolers and
  unbroken fridges, marked with a frost icon, as in Fallout 76. Fresh pieces of
  a food share 1 stack, which shows and eats the piece closest to spoiling
  first. "Food stacks" on MCM's UI page can put the freshest on top or give
  each 0.1% of CND a stack of its own. Spoiled food is its own stack at 0
  condition, and its card shows its own healing and rads.
  Eating it heals only 10% as much and gives more rads, which Lead Belly cuts
  as it cuts the food's own. In Survival it heals nothing and fills hunger or
  thirst only a tenth as much as the fresh food would. Survival has a minimum
  that every meal fills, and spoiled food still gets that minimum. In Survival,
  spoiled food is 5 times as likely to make you sick as the fresh food. Food
  that never makes you sick, such as cooked food, takes the smallest chance any
  food in your load order has. Cooking stations won't take it, and a chemistry
  station turns it into Fertilizer. With worn loot on, food you find is already
  partly spoiled, while food you buy, cook, harvest or get as a reward starts
  fresh. NEC.food.log, beside NEC.log, shows the food settings in force, what
  each food and fridge file does, and every food with the kind NEC gave it.
* MCM's Little extras page turns food spoiling on and sets how long raw and
  cooked food stay fresh, how much coolers and fridges slow it down, how much
  spoiled food makes 1 Fertilizer, its healing outside Survival, its hunger in
  Survival, its extra rads and its sickness in Survival.
* 7 loading screen tips on wear, repairs, broken gear, jams, loot and food
  spoiling, in the vanilla style and as likely to show as any ordinary
  loading screen. A tip about a feature you switch off never shows.
* Vanilla fix: the inspect screen at a trader shows the right price for the
  side the item is on.
* Vanilla fix: a workbench confirmation box with a long list of components
  shows more rows and scrolls with the mouse wheel, the arrow keys, the D-pad
  and W and S.
* A console command for testing: "srm" repairs the weapon in hand, sets its
  condition or shows what makes its wear rate.

    srm              the weapon in hand back to full
    srm 25           the weapon in hand to 25%, any number from 0 to 100
    srm wearinfo     its wear rate and the numbers behind it
    srm armor        the same for every piece you have on that wears,
                     also srm 25 armor and srm wearinfo armor

  "srm wearinfo" and "srm wearinfo armor" print lines like these, and the
  numbers after the colon multiply to the rate on the item card:

    Wears x2.1: damage 18 against 25 (x0.7), build x1.48, automatic x1.00,
    suppressor x1.00, wear list x2.00
    Leather Chest Piece wears x0.6: build x0.40, Health x1.00, wear list x1.50

  damage is the weapon's damage against an ordinary weapon of its damage
  type. build is below 1 for gear made from pricier components. wear list is
  its number from the wear list. automatic, suppressor and Health stay at 1
  unless the weapon fires automatic or has a suppressor, or the piece's mods
  change its Health.

COMPATIBILITY
* Runs on Fallout 4 1.11.240 (AE) and 1.10.163 (OG).
* No ESP, so it takes no plugin slot.
* Works with UI replacers like FallUI and DEF_UI. FallUI's item lists get a
  CND column. The Weapon CND bar finds a free spot by the ammo counter on any
  HUD layout and stays on screen at any resolution. A part NEC can't find is
  skipped and named in NEC.log or the bug report logs, while wear, damage and
  prices work as ever.
* NEC works alongside other DLL mods that change the same things. When one
  takes over one of NEC's features, NEC lets it, and NEC's main MCM page and
  NEC.log name that mod and what is off.
* NEC uses 2 vanilla extra data types the game saves itself. ExtraHealth,
  which vanilla's Papyrus function GetItemHealthPercent reads, holds
  condition, on food too. ExtraTimeLeft holds a food's start day and a
  container's fridge switch. Mods that also write them can conflict.
* The plugin's own text comes in every language the game ships in. The rest is
  vanilla text. Every language but English was translated by AI, not
  by a person, so some lines may read a little off. To fix a line or add a
  language, edit or copy a file in Data\F4SE\Plugins\NEC\Translations, as
  en.ini there explains. For Simplified Chinese, copy zhhans.ini over cn.ini.
* Item stats, recipes, leveled lists and NPC outfits that a DLL mod like RobCo
  Patcher changes as the game starts count in wear, repair costs and loot
  condition, since NEC reads them again at every save load and new game.
* Both vanilla fixes under Little extras can be switched off, for a load order
  where another mod already fixes them.

EXCLUSION LIST
To have NEC leave some weapons or armor alone, such as gear with a condition
of its own, list them in a file in Data\F4SE\Plugins\NEC\Exclude, 1 item a
line: the plugin that adds the item, a bar, and the item's form ID from
FO4Edit. The plugin name already says where the item comes from, so the load
order digits can be left out, and 0x and leading zeros are optional.

  ; MyExclusions.ini
  Gas Masks of the Wasteland.esp|002672    ; M17 Gas Mask, no load order
  Gas Masks of the Wasteland.esp|35A7      ; PMK-1 Gas Mask, no leading zeros
  Gas Masks of the Wasteland.esp|0x000F99  ; GP-5 Gas Mask, with 0x
  Gas Masks of the Wasteland.esp|0100928E  ; PPM-88 Gas Mask, whole FO4Edit ID
  ccbgsfo4116-heavyflamer.esl|809          ; Heavy Incinerator, light plugin
  ccbgsfo4116-heavyflamer.esl|FE000809     ; the same, whole FO4Edit ID

For a light plugin (.esl or ESL flagged), write the last 3 digits or the whole
ID, since those are the only digits that count.

NEC.log lists what each file leaves alone and any line it skips. Repair
broken gear before you list it, since the game won't let you put on an item
at 0 condition. NEC ships Exclude\NEC_Example.ini, an example that changes
nothing as it is.

FOOD AND FRIDGE LISTS
Food spoiling sorts every food in your load order into 4 kinds from the game
data: raw, crop, cooked and never spoils. For a mod whose food it sorts wrong,
copy the food's line from NEC.food.log into a file in
Data\F4SE\Plugins\NEC\Food and change its kind. List a mod's fridges and
coolers in Data\F4SE\Plugins\NEC\Fridge by the container's base form, as
FO4Edit shows it. Both take the exclusion list's line form.

NEC sorts a food by the first rule that fits. A drink never spoils. Food a
cooking station recipe makes is cooked. Food harvested from a plant, or with
the FruitOrVegetable keyword, is a crop. Food with one of Survival's disease
risk keywords is raw. Everything else, such as canned and boxed food, never
spoils. A line you add overrides these rules.

  ; Food\MyFood.ini
  MyFoodMod.esp|000801 = raw
  MyFoodMod.esp|000802 = never spoils

  ; Fridge\MyKitchen.ini
  MyKitchenMod.esp|000803    ; MyKitchen_Freezer01

NEC.food.log lists what each file sets and any line it skips, and NEC.log
names a skipped line too. NEC ships Fridge\NEC_Default.ini with the vanilla
coolers and unbroken fridges.
Food\NEC_Example.ini and Fridge\NEC_Example.ini are examples that change
nothing as they are.

A mod can switch fridge cooling on and off for any single container, such
as while it has power, through SetFridge in NEC's Papyrus API.

TRADER LIST
To set by hand how far a trader repairs a kind of gear, add a line to a file in
Data\F4SE\Plugins\NEC\Traders.

  ; Traders\MyTraders.ini
  Fallout4.esm|002CB9 = armor none    ; Arturo Rodriguez repairs no armor
  Fallout4.esm|1679CE = armor 90      ; Lucas Miller's caravan, armor to 90%
  Fallout4.esm|10C03F = weapons 50    ; every settlement weapon store, to 50%

A line names a trader, a kind of gear (weapons, armor or clothing) and how far
they repair it, from 30 to 100 in steps of 10. More kinds of the same trader can
follow in that line, split by commas, as in "weapons 100, armor none". "none"
means they don't repair that kind. "measured" leaves it to NEC, as if there were
no line, which exempts 1 trader from their faction's line.

The ID can be the trader's ref ID, their base ID or the form ID of the faction
they trade under, which covers a whole caravan or every store of a kind. The ref
ID beats the base ID, which beats the faction. The fastest way to get a ref ID
is to click the trader in the console. To get all 3, turn on "Bug report logs"
and trade with them. NEC.ui.trace.log then lists all 3 in this form. A ref ID
that starts with FF belongs to an NPC the game created during play, such as a
spawned settler. NEC skips such a line, because that ID is stored in the save
(in another save, or after that NPC is removed, it can point to a different
NPC). Use their base ID or faction instead.

NEC.log lists what each file sets and any line it skips. NEC ships
Traders\NEC_Example.ini, an example that changes nothing as it is.

WEAR LIST
To set how fast a weapon or a piece of armor wears or how much damage or
protection it keeps when worn, add a line to a file in
Data\F4SE\Plugins\NEC\Wear. A line names a weapon, a piece of armor or
clothing, a mod for either or a keyword, such as WeaponTypeMelee1H for every
one handed melee weapon or WeaponTypeLaser for every laser weapon.

  ; Wear\MyWeapons.ini
  ; The Baseball Bat hits for 30% at 0 condition.
  Fallout4.esm|08E736 = damage 0.3            ; Baseball Bat
  ; A 10mm with this receiver wears 1.2 times as fast.
  Fallout4.esm|148338 = wear 1.2              ; a 10mm receiver
  ; Ballistic weapons wear 0.8 times as fast and hit for 90% at 0 condition.
  Fallout4.esm|092A86 = wear 0.8 damage 0.9   ; WeaponTypeBallistic keyword
  ; The Combat Armor Chest Piece wears 1.5 times as fast and gives half its
  ; protection at 0 condition.
  Fallout4.esm|11D3C3 = wear 1.5 protection 0.5   ; Combat Armor Chest Piece

A line holds wear, damage, protection or a mix, each followed by its number.
wear is a multiplier for how fast it wears, from 0 to 10, where 1 is normal.
damage is the share of its full damage the weapon still does at 0 condition,
from 0 to 1. "Damage at
0 condition" sets it for every other weapon. An armor line holds protection in
place of damage, the share of its protection the piece still gives at 0
condition, and "Protection at 0 condition" sets it for every other piece. Each
comes from the item's own line, else from a line for 1 of its keywords. A mod's
line multiplies the wear, up to 10 in all, and its damage or protection beats a
keyword's. The first line read counts. NEC leaves power armor pieces to
vanilla's own wear, so a line for one is skipped.

NEC.log lists what each file sets and any line it skips. NEC ships
Wear\NEC_Example.ini, an example that changes nothing as it is.

REQUIREMENTS
* Fallout 4 1.11.240 (AE) or 1.10.163 (OG)
* Fallout 4 Script Extender (F4SE), version 0.7.9 on AE or 0.6.23 on OG
  https://www.nexusmods.com/fallout4/mods/42147
* Address Library for F4SE Plugins
  https://www.nexusmods.com/fallout4/mods/47327
* Optional: Mod Configuration Menu, version 1.39 on OG
  https://www.nexusmods.com/fallout4/mods/21497

INSTALLATION
Install with your mod manager, or copy the F4SE, MCM and Scripts folders into
Fallout 4's Data folder. Launch the game through F4SE.

NEC.pdb, beside NEC.dll, is only there for crash logs. The game itself never
uses it. If the game ever crashes, a crash logger like Addictol can read it to
point at the exact line of NEC's code involved, which makes a bug report much
easier to fix. You can delete it without changing anything in play, but then a
crash log can only say that NEC was involved, not where. Addictol is on Nexus
Mods:
  https://www.nexusmods.com/fallout4/mods/84214

Installing it to a playthrough in progress? What you carry and store stays at
100%. NEC rolls an item when the game first spawns it, so loot spawned before
you install or update NEC, or while Worn loot (bSpawnCondition) is off, comes
out at 100% the first time it changes hands. Places you haven't visited yet,
new loot and trader restocks roll as usual.

UNINSTALLING
Repair anything broken first, at a workbench, at a trader or, for gear you
still have on, with "srm" in the console. Fallout 4 still has the rule from
Fallout 3 and New Vegas that an item at 0 condition can't be equipped, and
once NEC is gone nothing in the game can repair it, so it stays unusable.

After that, removing the mod is safe. It has no ESP and keeps no save data of
its own. NEC keeps each item's condition in its health, one of the small tags,
called extra data, that Fallout 4 already saves on an item, like its custom
name. Power armor pieces use health too. Food keeps the day it started to spoil
in another such tag. These tags are all that stays in your save. On anything
but power armor the game ignores them for damage, protection and price, so what
is left behind does nothing there, except that identical items at different
conditions stay in separate stacks in your inventory.

To stop NEC without quitting, turn off "All NEC features" on its main MCM page.
NEC then changes nothing until you turn it back on. Your weapons and armor keep
their condition, broken ones too, so repair them first. Food keeps aging, so it
spoils on its usual day once NEC is on again. Loot that spawns while NEC is off
stays at 100%.

A save made without any mod calling NEC's Papyrus API holds no trace of it.
Once a mod that uses NEC's Papyrus API has run in your save, keep NEC installed
for that playthrough. Without it that mod's calls fail on every load, and
taking that mod's plugin, its ESP, ESM or ESL, out of a running playthrough is
never safe.

FOUND A BUG?
If a feature seems to do nothing, another DLL mod may have taken it over. Load
a save, then look at NEC's main page in MCM. It names that mod.

For anything else, share NEC's logs:
1. Turn on the full logs:
   * With MCM: on NEC's main page, under Log, set "Log detail" to debug and
     switch "Bug report logs" on.
   * Without MCM: add these lines to NEC_custom.ini in
     Data\F4SE\Plugins\NEC\Config, then restart the game:
       [Log]
       sLogLevel=debug
       bTraceLogs=true
2. Play until the bug happens again.
3. Open the folder Documents\My Games\Fallout4\F4SE\NEC and share these
   files:
   * NEC.log, NEC.trace.log, NEC.ui.trace.log, NEC.npc.trace.log and
     NEC.food.trace.log, and NEC.food.log with food spoiling on.
   * NEC.papyrus.log and NEC.papyrus.trace.log, for a problem with a mod
     that uses NEC's Papyrus API.
   * If the game crashed and you started it again, also the files with a
     1 in the name, like NEC.1.log. They are from the game that crashed.
     NEC keeps the game before this way, more with Log files kept in MCM,
     and a higher number is older.
   * The crash log, if the game crashed, like
     crash-2026-10-01-21-15-31.log from Addictol, 1 folder up in
     Documents\My Games\Fallout4\F4SE
4. Say what you did right before it went wrong, and post it all on the Bugs
   tab of the mod's Nexus Mods page or as an issue on GitHub (link below).
5. Switch the full logs off again. They get big fast.

PAPYRUS API
* NEC ships a Papyrus script that your mod can call to read and change the
  condition of any weapon, armor or food, read the repair costs and the
  curves, and hear when condition changes, an item breaks, a gun jams or food
  spoils.
* Every function is global, so a call reads NEC.GetCondition(akItem), and it
  works the same on OG and AE.
* NEC_Papyrus_API.txt in Data\F4SE\Plugins\NEC\Docs, beside this readme,
  lists every function and event with some examples, the same text as the
  Papyrus API article on the mod's Nexus Mods page.
* Compile against NEC.psc in Data\Scripts\Source\User, and never ship NEC.pex
  or NEC.psc with your mod.

SOURCE CODE
NEC is open source under the GPL 3.0 license. Browse the code, report a bug or
send a fix on GitHub:
  https://github.com/hxef/NativeEquipmentCondition
The license is in LICENSE and EXCEPTIONS, beside this readme.

CREDITS
* The F4SE Team, for the Fallout 4 Script Extender.
* Ryan (Ryan-rsm-McKenzie), for CommonLibF4 and the Address Library for F4SE
  Plugins.
* shad0wshayd3, qudix and every contributor to libxse's CommonLibF4, the fork
  NEC is built on.
* The F4MCM authors, for the Mod Configuration Menu.
