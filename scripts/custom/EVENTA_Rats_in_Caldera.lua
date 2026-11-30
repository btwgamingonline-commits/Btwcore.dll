-- RC103 compatibility: the supplied EVENTA script became CombinedEvents.lua.
-- Both names must resolve to ONE scheduler through Lua's require cache.
-- Keep this file as a bridge for old server boot files, never the old body.
return require("custom.CombinedEvents")
