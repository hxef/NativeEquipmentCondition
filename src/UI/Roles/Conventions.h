#pragma once

// Method and member names some menu movies answer beyond the vanilla ones.
// The one place for them, so a movie with a bar or list columns of its own
// costs a row here and nothing in a feature. Each is a method or a member,
// never a mod's name. Private to this folder.
namespace Roles::Conventions
{
	struct Bar
	{
		const char* hints;   // returns the bar's list of hints
		const char* redraw;  // draws the bar again after a change
	};

	inline constexpr Bar BARS[]{
		{ "getButtonHints", "redraw" },  // seen on FallUI Inventory 2.2.1's button bar
	};

	// A movie's mode member whose setter also has its list columns scanned
	// again at the next list update. The movie's own press asks for that
	// scan before it calls code's repair. Vanilla's mode is private, so it
	// answers nothing here.
	inline constexpr const char* RESCAN_MODES[]{
		"eMode",  // seen on FallUI Workbench 1.4.1's bench
	};

	// A movie class whose 1 shared object holds list columns of their own.
	// The lists call a hook for every stack to fill their cells, and such a
	// column skips the pick that keeps only the 3 columns most stacks have.
	// A key equal to a card row's text also takes that row out of the pick,
	// so the row never gets 2 columns.
	struct OwnColumns
	{
		const char* core;        // the class, whose static getter makes the shared object on first use
		const char* instance;    // that getter
		const char* columns;     // the shared object's list of own columns
		const char* column;      // the class of 1 column, made from its label, key and width
		const char* key;         // a column's key, also its cell's key in each stack's cells
		const char* addHook;     // the shared object's method taking a hook's name, function and owner
		const char* removeHook;  // the method taking the same 3 to drop it again
		const char* hook;        // the hook the lists call with each stack, its cells and its other rows
		const char* cell;        // what starts the cell key of a picked row's column, before the row's text
		const char* sort;        // what ends a cell key to give the value the lists sort by
		const char* ready;       // the settings class's flag, true once its settings have loaded
		const char* place[2];    // the settings class's number for the menu it runs in, then that number in the Pip-Boy
		const char* fonts[3];    // the settings' section of font sizes, then the Pip-Boy's size, then the other menus'
		const char* remade;      // a stage event after which the shared object may be a new one
	};

	// A movie class whose static settings name the item card rows that get a
	// list column each, as 1 comma list. Read anew at every list build.
	struct Columns
	{
		const char* settings;  // the class that holds the movie's settings
		const char* list[3];   // its members down to the comma list of card rows that get a column each
		const char* loaded;    // runs a function once those settings have loaded
		OwnColumns  own;       // the same movie's own columns, which copy the cells the comma list makes
	};

	// Seen on FallUI Inventory 2.2.1's and FallUI Workbench 1.4.1's lists.
	// PipboyChangeEvent is vanilla's Pip-Boy event.
	inline constexpr Columns COLUMNS[]{
		{ "M8r.Mods", { "config", "Columns", "sColumnsForceKeysToOwnCol" }, "addOnConfigLoaded",
			{ "M8r.Framework.ItemCard.ItemCardFwCore", "instance", "fallUIColumns", "M8r.Model.Column", "key", "registerHook",
				"unregisterHook", "COLUMN_PROVIDER", "x-", "-sort", "configLoaded", { "targetEnvironment", "ENVIRONMENT_PIPBOY_MENU" },
				{ "Interface", "iFontSizePipboy", "iFontSizeContainer" }, "PipboyChangeEvent" } },
	};

	// A perk list a level up menu fills itself, 1 row per perk rank. The list
	// sends its event after its pick moved, and the menu prints the picked
	// row's words as the event bubbles back up to it.
	struct PerkList
	{
		const char* moved;        // the event the list sends after its pick moved
		const char* rows;         // the list's array of rows
		const char* form;         // a row's rank as its form ID, a number
		const char* description;  // a row's words, which the menu prints as plain text
	};

	// Seen on LevelUpMenuEx's perk list. BSScrollingList::selectionChange
	// and entryList are vanilla's list event and rows.
	inline constexpr PerkList PERK_LISTS[]{
		{ "BSScrollingList::selectionChange", "entryList", "formid", "description" },
	};

	// The message box mod in hxef/Box.h is FallUI's Confirm Boxes. DEF_UI's
	// box has no style, so it is left as it is.
}
