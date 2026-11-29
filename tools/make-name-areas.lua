-- Writes NameAreas.h: where each name sits within the display of the default
-- names on its panel, read from GUI2D/device_2D.lua, so that the C++ code
-- draws a default exactly where the host draws the name (see
-- NameDefaultsPanel.cpp and docs/adr/0015). Also checks that each display in
-- hdgui_2D.lua has a coordinate system of one unit for five pixels of its area.
--
-- Run from the root of the Rack Extension:
--   luajit tools/make-name-areas.lua               writes NameAreas.h
--   luajit tools/make-name-areas.lua --check       fails if it is out of date
--   luajit tools/make-name-areas.lua --visibility  prints, for every setup
--     state, which name widgets the functions in gui_functions.lua show, in
--     the form tests/NameDefaultsTest --visibility prints what
--     CNameDefaults::IsShown says (tests/run.sh compares the two)

local check = arg[1] == "--check"
local visibility = arg[1] == "--visibility"
-- The setup states, as in Launcher.h: up to clear mode, source picking, then
-- destination picking with a launch button or a scene.
local SETUP_COUNT = 2 + 5 * 64 + 1 + 1 + 64 + 8
local target = "NameAreas.h"

dofile("GUI2D/device_2D.lua")

local problems = 0
local function problem(text)
	problems = problems + 1
	print(text)
end

-- The width and height of a PNG, from its header.
local function image_size(path)
	local file = assert(io.open("GUI2D/" .. path .. ".png", "rb"))
	local header = file:read(24)
	file:close()
	local function number(at)
		local a, b, c, d = header:byte(at, at + 3)
		return ((a * 256 + b) * 256 + c) * 256 + d
	end
	return number(17), number(21)
end

-- The kind and place of a name area, and its track and row or output, from
-- the name of its node; nil for any other node.
local LETTERS = { a = 0, b = 1, c = 2, d = 3, e = 4, f = 5 }
local function front_area(node)
	local track, row = node:match("^track(%d)_clip(%d)_name_edit_value$")
	if track then return "kKind_Clip", "kPlace_Edit", track - 1, row - 1 end
	track, row = node:match("^track(%d)_clip(%d)_name_value$")
	if track then return "kKind_Clip", "kPlace_Launch", track - 1, row - 1 end
	local letter
	track, letter = node:match("^track(%d)_output_(%a)_name_front_value$")
	if track then return "kKind_Output", "kPlace_Edit", track - 1, LETTERS[letter] end
	track = node:match("^track(%d)_name_value$")
	if track then return "kKind_Track", "kPlace_Launch", track - 1, 0 end
	local scene = node:match("^scene(%d)_name_value$")
	if scene then return "kKind_Scene", "kPlace_Launch", 0, scene - 1 end
	return nil
end
local function back_area(node)
	local track, letter = node:match("^track(%d)_output_(%a)_name_value$")
	if track then return "kKind_Output", "kPlace_Back", track - 1, LETTERS[letter] end
	track = node:match("^track(%d)_name_value$")
	if track then return "kKind_Track", "kPlace_Back", track - 1, 0 end
	return nil
end

-- The areas of one panel, in a fixed order, relative to its display.
local function areas(panel, panel_name, classify)
	local display = panel.name_defaults
	local origin = display.offset
	local width, height = display[1].size[1], display[1].size[2]
	local result = {}
	for node, entry in pairs(panel) do
		local kind, place, track, index = classify(node)
		if kind then
			local w, h = image_size(entry[1].path)
			local left, top = entry.offset[1] - origin[1], entry.offset[2] - origin[2]
			if left < 0 or top < 0 or left + w > width or top + h > height then
				problem(panel_name .. ": " .. node .. " lies outside name_defaults")
			end
			table.insert(result, { node = node, kind = kind, place = place, track = track, index = index,
				left = left, top = top, right = left + w, bottom = top + h })
		end
	end
	table.sort(result, function(a, b) return a.node < b.node end)
	return result, width, height
end

local front_areas, front_width, front_height = areas(front, "front", front_area)
local back_areas, back_width, back_height = areas(back, "back", back_area)

-- The displays in hdgui_2D.lua.
-- The visibility function of each name widget, by the node of its area.
local shown_functions = { front = {}, back = {} }
jbox = setmetatable({
	ui_text = function(key) return key end,
}, { __index = function() return function(t) return t end end })
dofile("GUI2D/hdgui_2D.lua")
for _, entry in ipairs({ { "front", front_width, front_height }, { "back", back_width, back_height } }) do
	local panel, width, height = entry[1], entry[2], entry[3]
	local display = nil
	for _, widget in ipairs(_G[panel].widgets) do
		if widget.graphics and widget.graphics.node == "name_defaults" then
			display = widget
		end
	end
	if not display then
		problem(panel .. ": no display for name_defaults in hdgui_2D.lua")
	elseif display.display_width_pixels * 5 ~= width or display.display_height_pixels * 5 ~= height then
		problem(panel .. ": name_defaults is " .. width .. " by " .. height .. " pixels, so its display must be "
			.. width / 5 .. " by " .. height / 5)
	end
end

for _, panel in ipairs({ "front", "back" }) do
	for _, widget in ipairs(_G[panel].widgets) do
		if widget.graphics and widget.value and widget.graphics.node:match("_value$") then
			shown_functions[panel][widget.graphics.node] = widget.visibility and widget.visibility.func or false
		end
	end
end

if visibility then
	dofile("GUI2D/gui_functions.lua")
	for _, entry in ipairs({ { "front", front_areas }, { "back", back_areas } }) do
		for _, a in ipairs(entry[2]) do
			local func = shown_functions[entry[1]][a.node]
			if func == nil then
				problem(entry[1] .. ": no name widget for " .. a.node)
			end
			for setup = 0, SETUP_COUNT - 1 do
				local shown = not func or _G[func]({ setup })
				print(string.format("%s %s %d %d %d %d", a.kind, a.place, a.track, a.index, setup, shown and 1 or 0))
			end
		end
	end
	os.exit(problems == 0 and 0 or 1)
end

local lines = {
	"#pragma once",
	"",
	"// Written by tools/make-name-areas.lua from GUI2D/device_2D.lua; run that",
	"// instead of changing this.",
	"",
	"#include \"NameDefaults.h\"",
	"",
}
local function emit(name, list, width, height)
	table.insert(lines, "const int k" .. name .. "NameAreaCount = " .. #list .. ";")
	table.insert(lines, "const float k" .. name .. "NameDefaultsWidth = " .. width .. ";")
	table.insert(lines, "const float k" .. name .. "NameDefaultsHeight = " .. height .. ";")
	table.insert(lines, "const CNameDefaults::TArea k" .. name .. "NameAreas[k" .. name .. "NameAreaCount] = {")
	for _, a in ipairs(list) do
		table.insert(lines, string.format("\t{ CNameDefaults::%s, CNameDefaults::%s, %d, %d, %d, %d, %d, %d }, // %s",
			a.kind, a.place, a.track, a.index, a.left, a.top, a.right, a.bottom, a.node))
	end
	table.insert(lines, "};")
	table.insert(lines, "")
end
emit("Front", front_areas, front_width, front_height)
emit("Back", back_areas, back_width, back_height)
local text = table.concat(lines, "\n")

if check then
	local file = io.open(target, "rb")
	local current = file and file:read("*a")
	if file then file:close() end
	if current ~= text then
		problem(target .. " is out of date: run luajit tools/make-name-areas.lua")
	end
	print("Name areas: " .. problems .. " problems")
else
	local file = assert(io.open(target, "wb"))
	file:write(text)
	file:close()
	print("Wrote " .. target .. " (" .. #front_areas .. " front, " .. #back_areas .. " back), " .. problems .. " problems")
end
os.exit(problems == 0 and 0 or 1)
