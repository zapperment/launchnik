#pragma once

// Which names the display of the names of a panel draws, where, and what a
// click on one does, free of any dependency on the Jukebox SDK so that it can
// be compiled and tested on the command line (see tests/).
//
// Vocabulary follows CONTEXT.md: track name, clip name, scene name, CV output
// name, name field, setup state, launch mode, clip editing.
//
// Every name of a panel is drawn by one display that covers all of them, the
// default in place of an empty one (see docs/adr/0007). A click on a name
// selects it, and the name field of the panel, one text widget of the host,
// then edits it (see docs/adr/0015): on the front panel bound to every name,
// on the back panel to a scratch string, which is written to the selected
// name on the next click on the back panel's names. Where each name and
// the name field sit is written to NameAreas.h by tools/make-name-areas.lua.
class CNames {
	public: enum TKind { kKind_Track, kKind_Clip, kKind_Scene, kKind_Output };
	// Where a name sits: on the front panel above the launch buttons, as in
	// launch mode; on the front panel where the editing steps show it; or on
	// the back panel.
	public: enum TPlace { kPlace_Launch, kPlace_Edit, kPlace_Back };

	// The area of one name, in pixels of the panel, relative to the display.
	// fIndex is the row of a clip name and the number of a scene name or a
	// CV output name, fTrack the track, all counted from 0.
	public: struct TArea {
		TKind fKind;
		TPlace fPlace;
		int fTrack;
		int fIndex;
		int fLeft;
		int fTop;
		int fRight;
		int fBottom;
	};

	// A rectangle in pixels of the panel, relative to the display.
	public: struct TRect {
		int fLeft;
		int fTop;
		int fRight;
		int fBottom;
	};

	// Every name has a number, from 0: the track names, the clip names of each
	// track in turn, the scene names, then the CV output names of each track
	// in turn.
	public: static const int kNameCount = 8 + 64 + 8 + 48;
	public: static int NameNumber(const TArea& iArea);
	public: static int TrackNameNumber(int iTrack);
	// iButton is a launch button's index, as in Launcher.h.
	public: static int ClipNameNumber(int iButton);
	public: static int SceneNameNumber(int iScene);
	public: static int OutputNameNumber(int iTrack, int iOutput);

	// The property tag of a name, as in motherboard_def.lua, and the other way
	// round, -1 for a tag that is not a name's.
	public: static int NameTag(int iNumber);
	public: static int NameNumberOfTag(int iTag);

	// Whether a name is shown in a setup state: on the back panel always;
	// track names and clip names in launch mode, clip picking, clear mode and
	// duplicate mode, and in the editing steps the track name of the launch
	// button being edited and, in the place for the editing steps, its clip
	// name and the CV output names of its track; scene names outside setup
	// mode only.
	public: static bool IsShown(const TArea& iArea, int iSetup);

	// The shown name whose area holds a point, in pixels of the panel
	// relative to the display, or nullptr.
	public: static const TArea* AreaAt(const TArea iAreas[], int iCount, int iSetup, float iX, float iY);

	// Which name field is open, if any, and which name it edits, by number.
	// The name is kept while the field is closed.
	public: enum TField { kField_None, kField_Front, kField_Back };
	public: struct TSelection {
		TField fField;
		int fName;
	};
	// What a click on the display of the names of a panel does: on a name,
	// selects it and opens the panel's name field, or closes the field if it
	// is already open for that name; anywhere else, closes it.
	public: static TSelection Click(const TSelection& iSelection, TField iPanel, const TArea* iArea);
	// Whether a name is drawn in the colour of the selection on a panel.
	public: static bool IsSelected(const TSelection& iSelection, TField iPanel, const TArea& iArea);
	public: static bool IsSelected(const TSelection& iSelection, TField iPanel, int iName);

	// The default that stands in for an empty name: Track 1, Clip 1, Scene 1,
	// CV Out 1A and so on. oName must have room for kDefaultNameSize
	// characters.
	public: static const int kDefaultNameSize = 16;
	public: static void DefaultName(const TArea& iArea, char oName[]);

	// What an open name field says while the name is empty, for name number
	// iName: "Double-click to set track name" and so on.
	public: static const char* FieldHint(int iName);

	// Track names are drawn larger than the other names.
	public: static bool IsLarge(const TArea& iArea) { return iArea.fKind == kKind_Track; }
};
