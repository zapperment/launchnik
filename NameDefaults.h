#pragma once

// Which default names the display of the default names draws, free of any
// dependency on the Jukebox SDK so that it can be compiled and tested on the
// command line (see tests/).
//
// Vocabulary follows CONTEXT.md: track name, clip name, scene name, CV output
// name, setup state, launch mode, clip editing.
//
// Each name is shown by one text widget of the host, which shows nothing while
// the name is empty; the default that stands in for it then is drawn
// underneath by a display that covers every name of the panel (see
// docs/adr/0007 and docs/adr/0015). Where each name sits is written to
// NameAreas.h by tools/make-name-areas.lua.
class CNameDefaults {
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

	// Which names are empty: what the realtime code writes to the realtime
	// string empty_names for the displays, kEmpty or kSet for each name by
	// number. The displays read this instead of the names themselves, since
	// for a display as large as theirs, every value it lists makes the rack
	// window take noticeably longer to open (see docs/adr/0015).
	public: static const char kEmpty = '1';
	public: static const char kSet = '0';

	// Whether the text widget of a name is shown in a setup state, as written
	// to GUI2D/gui_functions.lua by tools/make-gui-functions.py: on the back
	// panel always; track names and clip names in launch mode, clip picking,
	// clear mode and duplicate mode, and in the editing steps the track name
	// of the launch button being edited and, in the place for the editing
	// steps, its clip name and the CV output names of its track; scene names
	// outside setup mode only.
	public: static bool IsShown(const TArea& iArea, int iSetup);

	// The default that stands in for an empty name: Track 1, Clip 1, Scene 1,
	// CV Out 1A and so on. oName must have room for kDefaultNameSize
	// characters.
	public: static const int kDefaultNameSize = 16;
	public: static void DefaultName(const TArea& iArea, char oName[]);

	// Track names are drawn larger than the other names.
	public: static bool IsLarge(const TArea& iArea) { return iArea.fKind == kKind_Track; }
};
