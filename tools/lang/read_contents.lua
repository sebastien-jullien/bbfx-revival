-- Refait contents.json. Depuis le dossier du programme :
--   BBFX_REPO=<dossier du dépôt> bbfx-studio <dépôt>/tools/lang/read_contents.lua
local repo = assert(os.getenv("BBFX_REPO"), "BBFX_REPO manque")
package.path = "lua/?.lua;" .. repo .. "/tools/lang/?.lua;" .. package.path
local contents = require "contents"
contents.write(repo, repo .. "/tools/lang/contents.json")
print("=== Results: contents.json est écrit ===")
dbg.quit(0)
