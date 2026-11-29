-- Whether the name field of a panel is shown (see docs/adr/0015). values[1] is
-- name_field: 0 while no name is selected, 1 while one of the front panel is,
-- 2 while one of the back panel is (CNames::TField).

function is_front_name_field_shown(values)
	return values[1] == 1
end

function is_back_name_field_shown(values)
	return values[1] == 2
end
