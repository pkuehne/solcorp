-- Data-driven tileset definitions for the core mod.
--
-- Returns an id-keyed map of tilesets, each cutting a texture from textures.lua
-- into equal tiles numbered row-major from 0 (ADR 013). `tile_size` sets both
-- dimensions; `tile_width` / `tile_height` can be given for non-square tiles.
return {
	roads_asphalt = { texture = "roads_asphalt", tile_size = 32 },
	roads_markings = { texture = "roads_markings", tile_size = 32 },
	buildings = { texture = "Buildings", tile_size = 32 },
	factory = { texture = "building_factory", tile_size = 32 },
	launchpad = { texture = "building_launchpad", tile_size = 32 },
	office = { texture = "building_office", tile_size = 32 },
	storage = { texture = "building_storage", tile_size = 32 },
	site_fence = { texture = "site_fence", tile_size = 32 },
	site_gate = { texture = "site_gate", tile_size = 32 },
}
