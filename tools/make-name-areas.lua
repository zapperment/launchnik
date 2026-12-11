-- Writes NameAreas.h: where each name, and on the front panel the name field,
-- sit within the display of the names on their panel, read from GUI2D/device_2D.lua, so that
-- the C++ code draws a name exactly where it belongs and knows which name a
-- click is on (see NamesPanel.cpp and docs/adr/0015). Also writes
-- SetupWordPlaces.h: where each word of the setup labels and captions stands
-- within the display that draws them (see LabelsPanel.cpp and
-- docs/adr/0016). Checks that each of these displays in hdgui_2D.lua has a
-- coordinate system of one unit for five pixels of its area.
--
-- Run from the root of the Rack Extension:
--   luajit tools/make-name-areas.lua           writes NameAreas.h and SetupWordPlaces.h
--   luajit tools/make-name-areas.lua --check   fails if either is out of date

local check = arg[1] == "--check"

dofile("GUI2D/device_2D.lua")

local problems = 0
local function problem(text)
	problems = problems + 1
	print(text)
end

-- The kind and place of a name area, and its track and row or output, from
-- its name; nil for any other.
local LETTERS = { a = 0, b = 1, c = 2, d = 3, e = 4, f = 5 }
local function front_area(name)
	local track, row = name:match("^track(%d)_clip(%d)_name_edit$")
	if track then return "kKind_Clip", "kPlace_Edit", track - 1, row - 1 end
	track, row = name:match("^track(%d)_clip(%d)_name$")
	if track then return "kKind_Clip", "kPlace_Launch", track - 1, row - 1 end
	local letter
	track, letter = name:match("^track(%d)_output_(%a)_name_front$")
	if track then return "kKind_Output", "kPlace_Edit", track - 1, LETTERS[letter] end
	track = name:match("^track(%d)_name$")
	if track then return "kKind_Track", "kPlace_Launch", track - 1, 0 end
	local scene = name:match("^scene(%d)_name$")
	if scene then return "kKind_Scene", "kPlace_Launch", 0, scene - 1 end
	return nil
end
local function back_area(name)
	local track, letter = name:match("^track(%d)_output_(%a)_name$")
	if track then return "kKind_Output", "kPlace_Back", track - 1, LETTERS[letter] end
	track = name:match("^track(%d)_name$")
	if track then return "kKind_Track", "kPlace_Back", track - 1, 0 end
	return nil
end

-- A rectangle of the panel relative to the display it lies in, whose top-left
-- corner is origin.
local function relative(panel_name, what, origin, width, height, left, top, w, h)
	local x, y = left - origin[1], top - origin[2]
	if x < 0 or y < 0 or x + w > width or y + h > height then
		problem(panel_name .. ": " .. what .. " lies outside its display")
	end
	return x, y, x + w, y + h
end

-- The areas of one panel, in a fixed order, and its name field, relative to
-- its display.
local function areas(panel, panel_name, classify)
	local display = panel.names
	local origin = display.offset
	local width, height = display[1].size[1], display[1].size[2]
	local result = {}
	for name, area in pairs(name_areas[panel]) do
		local kind, place, track, index = classify(name)
		if kind then
			local left, top, right, bottom = relative(panel_name, name, origin, width, height, area[1], area[2], area[3], area[4])
			table.insert(result, { name = name, kind = kind, place = place, track = track, index = index,
				left = left, top = top, right = right, bottom = bottom })
		else
			problem(panel_name .. ": " .. name .. " is no name area")
		end
	end
	table.sort(result, function(a, b) return a.name < b.name end)
	local field = panel.name_field
	if not field then
		return result, width, height, nil
	end
	local file = assert(io.open("GUI2D/" .. field[1].path .. ".png", "rb"))
	local header = file:read(24)
	file:close()
	local function number(at)
		local a, b, c, d = header:byte(at, at + 3)
		return ((a * 256 + b) * 256 + c) * 256 + d
	end
	local left, top, right, bottom = relative(panel_name, "name_field", origin, width, height,
		field.offset[1], field.offset[2], number(17), number(21))
	return result, width, height, { left, top, right, bottom }
end

-- The display of the setup labels and captions; hdgui_2D.lua below replaces
-- the global front.
local setup_display = front.setup_labels
local setup_width, setup_height = setup_display[1].size[1], setup_display[1].size[2]

local front_areas, front_width, front_height, front_field = areas(front, "front", front_area)
local back_areas, back_width, back_height, back_field = areas(back, "back", back_area)

-- The displays in hdgui_2D.lua.
jbox = setmetatable({
	ui_text = function(key) return key end,
}, { __index = function() return function(t) return t end end })
dofile("GUI2D/hdgui_2D.lua")
for _, entry in ipairs({
	{ "front", "names", front_width, front_height },
	{ "back", "names", back_width, back_height },
	{ "front", "setup_labels", setup_width, setup_height },
}) do
	local panel, node, width, height = entry[1], entry[2], entry[3], entry[4]
	local display = nil
	for _, widget in ipairs(_G[panel].widgets) do
		if widget.graphics and widget.graphics.node == node then
			display = widget
		end
	end
	if not display then
		problem(panel .. ": no display for " .. node .. " in hdgui_2D.lua")
	elseif display.display_width_pixels * 5 ~= width or display.display_height_pixels * 5 ~= height then
		problem(panel .. ": " .. node .. " is " .. width .. " by " .. height .. " pixels, so its display must be "
			.. width / 5 .. " by " .. height / 5)
	end
end

local lines = {
	"#pragma once",
	"",
	"// Written by tools/make-name-areas.lua from GUI2D/device_2D.lua; run that",
	"// instead of changing this.",
	"",
	"#include \"Names.h\"",
	"",
}
local function emit(name, list, width, height, field)
	table.insert(lines, "const int k" .. name .. "NameAreaCount = " .. #list .. ";")
	table.insert(lines, "const float k" .. name .. "NamesWidth = " .. width .. ";")
	table.insert(lines, "const float k" .. name .. "NamesHeight = " .. height .. ";")
	table.insert(lines, "const CNames::TArea k" .. name .. "NameAreas[k" .. name .. "NameAreaCount] = {")
	for _, a in ipairs(list) do
		table.insert(lines, string.format("\t{ CNames::%s, CNames::%s, %d, %d, %d, %d, %d, %d }, // %s",
			a.kind, a.place, a.track, a.index, a.left, a.top, a.right, a.bottom, a.name))
	end
	table.insert(lines, "};")
	if field then
		table.insert(lines, string.format("const CNames::TRect k%sNameField = { %d, %d, %d, %d };",
			name, field[1], field[2], field[3], field[4]))
	end
	table.insert(lines, "")
end
emit("Front", front_areas, front_width, front_height, front_field)
emit("Back", back_areas, back_width, back_height, back_field)

-- The words of the setup labels and captions, in the order of the strip.
local word_lines = {
	"#pragma once",
	"",
	"// Written by tools/make-name-areas.lua from GUI2D/device_2D.lua; run that",
	"// instead of changing this.",
	"",
	"#include \"Labels.h\"",
	"",
	"// The top-left corner of each word's frame within the display of the setup",
	"// labels, in pixels of the panel, in the order of CLabels::kSetupWord*.",
	"const int kSetupWordPlaceCount = " .. #setup_label_words .. ";",
	"const CLabels::TPlace kSetupWordPlaces[kSetupWordPlaceCount] = {",
}
for _, word in ipairs(setup_label_words) do
	local left, top = relative("front", word.name, setup_display.offset, setup_width, setup_height,
		word[1], word[2], 300, 30)
	table.insert(word_lines, string.format("\t{ %d, %d }, // %s", left, top, word.name))
end
table.insert(word_lines, "};")
table.insert(word_lines, "")

local files = {
	{ "NameAreas.h", table.concat(lines, "\n"), #front_areas .. " front, " .. #back_areas .. " back" },
	{ "SetupWordPlaces.h", table.concat(word_lines, "\n"), #setup_label_words .. " words" },
}
for _, entry in ipairs(files) do
	local target, text, summary = entry[1], entry[2], entry[3]
	if check then
		local file = io.open(target, "rb")
		local current = file and file:read("*a")
		if file then file:close() end
		if current ~= text then
			problem(target .. " is out of date: run luajit tools/make-name-areas.lua")
		end
	else
		local file = assert(io.open(target, "wb"))
		file:write(text)
		file:close()
		print("Wrote " .. target .. " (" .. summary .. ")")
	end
end
print("Name areas and setup words: " .. problems .. " problems")
os.exit(problems == 0 and 0 or 1)
