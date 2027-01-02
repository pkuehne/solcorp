-- Data-driven texture definitions for the core mod.
--
-- Returns an id-keyed map of textures the engine loads (via LuaDataFile) before
-- buildings, so building sprites can be validated against them. How a texture
-- is cut into tiles lives in tilesets.lua, not here (ADR 013).
--
-- `file` is relative to this mod's directory.
return {
	Buildings = { file = "buildings.png" },
	roads_asphalt = { file = "roads_asphalt.png" },
	roads_markings = { file = "roads_markings.png" },
	building_factory = { file = "building_factory.png" },
	building_launchpad = { file = "building_launchpad.png" },
	building_office = { file = "building_office.png" },
	building_storage = { file = "building_storage.png" },
	site_fence = { file = "site_fence.png" },
	site_gate = { file = "site_gate.png" },
}
