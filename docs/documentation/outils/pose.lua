-- pose.lua — place les nœuds du graphe pour une photo lisible.
-- local pose = dofile(dossier .. "/pose.lua")(T, dossier_des_images)
-- pose({ nom = { x, y } }, { "nœud réduit à son titre" }) : enregistre le projet, écrit les places et le rouvre ;
-- à l'ouverture, le Node Editor cadre tous les nœuds.
return function(T, out)
    return function(places, reduced)
        local path = out .. "/pose.bbfx-project"
        dbg.save(path) T.wait(6)
        local lines, id, place = {}, nil, nil
        for read in io.lines(path) do
            local line = read
            id = line:match('^%s*"id": "(.-)"') or id
            if line:find('"position": {', 1, true) then place = places[id] end
            if place then
                -- Un nœud à la place 0,0 passe pour un nœud sans place : tout est décalé de 20.
                line = line:gsub('("x": )[-%d%.e]+', "%1" .. place[1] + 20):gsub('("y": )[-%d%.e]+', "%1" .. place[2] + 20)
                if line:match("^%s*}") then place = nil end
            end
            if reduced and line:find('"collapsed": []', 1, true) then
                line = line:gsub("%[%]", '["' .. table.concat(reduced, '", "') .. '"]')
            end
            lines[#lines + 1] = line
        end
        local file = assert(io.open(path, "w")) file:write(table.concat(lines, "\n")) file:close()
        -- Un projet vide entre les deux : rouvrir par-dessus les mêmes noms de nœuds cache les liens (défaut 124).
        dbg.new() T.wait(30) dbg.load(path) T.wait(90)
        -- Une image posée sur un objet revient quand on rallume son nœud (défaut 123).
        for name in pairs(places) do
            local kind = dbg.node_type(name)
            if kind == "TextureNode" or kind == "MaterialBridgeNode" then
                dbg.set(name, "enabled", 0) T.wait(6) dbg.set(name, "enabled", 1) T.wait(6)
            end
        end
        dbg.toast_clear()
    end
end
