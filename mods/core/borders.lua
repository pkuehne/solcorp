-- Border types for the core mod, keyed by id. Each piece is a tile index into
-- `tileset` (see tilesets.lua).
return {
	chain_link = {
		tileset = "site_fence",
		horizontal = 0,
		vertical = 1,
		top_left = 2,
		top_right = 3,
		bottom_left = 4,
		bottom_right = 5,
		entrance = { connector = "road", tileset = "site_gate" },
	},
}
