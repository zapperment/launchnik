-- Checks the host's limits on names, which the build does not: a property
-- name may have at most 34 characters, a Remote item's internal name fewer
-- than 64, its short name at most 8 and its shortest name at most 4. Recon
-- refuses a device that breaks them, with an assertion or a "damaged format"
-- error, when it is put into the rack.
--
-- Run from the root of the Rack Extension: luajit tools/check-names.lua
--
-- With --name-tags, prints instead the number and the tag of every track,
-- clip, scene and CV output name, numbered as in Names.h, in the form
-- tests/NamesTest --name-tags prints them; with --field-tags, the tags of the
-- names the name field is bound to, in order, as tests/NamesTest
-- --field-tags prints them (tests/run.sh compares both).

jbox = setmetatable({ ui_text = function(key) return key end }, {
	__index = function() return function(value) return value end end,
})
dofile("motherboard_def.lua")
dofile("Resources/English/texts.lua")

if arg[1] == "--field-tags" then
	local properties = custom_properties.document_owner.properties
	dofile("GUI2D/hdgui_2D.lua")
	-- The back panel's name field is bound to a scratch string instead.
	for _, panel in ipairs({ "front" }) do
		for _, widget in ipairs(_G[panel].widgets) do
			if widget.graphics and widget.graphics.node == "name_field" then
				for index, path in ipairs(widget.values) do
					local name = path:match("^/custom_properties/(.+)$")
					print(string.format("%s %d %d", panel, index - 1, properties[name].property_tag))
				end
			end
		end
	end
	os.exit(0)
end

if arg[1] == "--name-tags" then
	local properties = custom_properties.document_owner.properties
	local names = {}
	for track = 1, 8 do
		table.insert(names, "track" .. track .. "_name")
	end
	for track = 1, 8 do
		for row = 1, 8 do
			table.insert(names, "track" .. track .. "_clip" .. row .. "_name")
		end
	end
	for scene = 1, 8 do
		table.insert(names, "scene" .. scene .. "_name")
	end
	for track = 1, 8 do
		for _, letter in ipairs({ "a", "b", "c", "d", "e", "f" }) do
			table.insert(names, "track" .. track .. "_output_" .. letter .. "_name")
		end
	end
	for number, name in ipairs(names) do
		print(string.format("%d %d", number - 1, properties[name].property_tag))
	end
	os.exit(0)
end

local problems = 0
local function problem(text)
	problems = problems + 1
	print(text)
end

for _, owner in ipairs({ "document_owner", "rt_owner" }) do
	for name in pairs(custom_properties[owner].properties) do
		if #name > 34 then
			problem("property name longer than 34 characters: " .. name)
		end
	end
end
for _, item in pairs(remote_implementation_chart) do
	local short, shortest = texts[item.short_ui_name], texts[item.shortest_ui_name]
	if #item.internal_name >= 64 then
		problem("Remote internal name of 64 characters or more: " .. item.internal_name)
	end
	if not short or #short > 8 then
		problem("Remote short name missing or longer than 8 characters: " .. item.internal_name)
	end
	if not shortest or #shortest > 4 then
		problem("Remote shortest name missing or longer than 4 characters: " .. item.internal_name)
	end
end

print("Names: " .. problems .. " problems")
os.exit(problems == 0 and 0 or 1)
