-- demo_network_sync.lua — synchronisation entre deux BBFx
--
-- La scène à synchroniser. Ouvrez-la sur les deux PC, puis Stage > Network : l'un mène, l'autre suit,
-- avec le même mot de passe.

package.path = "lua/?.lua;" .. package.path
if not require 'studio_only' ('demo_network_sync') then return end

print("[demo_network_sync] Open it on both PCs, then Stage > Network: one leads, the other follows.")

dbg.create("LFONode", "lfo")
dbg.create("SceneObjectNode", "sphere")
dbg.set_param("sphere", "mesh_file", "sphere.mesh")
dbg.set("lfo", "frequency", 0.25)
dbg.set("lfo", "amplitude", 30)
dbg.link("lfo", "out", "sphere", "position.y")
