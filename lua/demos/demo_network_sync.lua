-- demo_network_sync.lua — synchronisation entre deux BBFx
--
-- La synchronisation entre deux BBFx revient dans la version 3.6, avec un mot de passe.
-- Cette démo affiche en attendant la scène qu'elle servira à synchroniser.

package.path = "lua/?.lua;" .. package.path
if not require 'studio_only' ('demo_network_sync') then return end

print("[demo_network_sync] La synchronisation entre deux BBFx est reportée à la version 3.6.")

dbg.create("LFONode", "lfo")
dbg.create("SceneObjectNode", "sphere")
dbg.set_param("sphere", "mesh_file", "sphere.mesh")
dbg.set("lfo", "frequency", 0.25)
dbg.set("lfo", "amplitude", 30)
dbg.link("lfo", "out", "sphere", "position.y")
