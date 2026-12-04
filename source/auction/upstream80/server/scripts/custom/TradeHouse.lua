-- Compatibility entry point: replaces the old handler registration.
local cfg=require('custom.btwAuctionConfig')
disallowedDropCells=cfg.disallowedDropCells
return require('custom.btwAuction')
