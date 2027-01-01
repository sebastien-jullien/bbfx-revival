-- Relève les textes des contenus livrés : effets, scènes, shows, modèles et exemples.
-- read_contents.lua l'écrit dans contents.json. Le contrôle des langues (check.py) compare ce relevé à resources/lang ; l'essai LNG-070 vérifie qu'il est à jour.
local json = {}
local function quote(s)
    return '"' .. s:gsub('[%c"\\]', function(c) return c == "\n" and "\\n" or c == '"' and '\\"' or c == "\\" and "\\\\" or string.format("\\u%04x", c:byte()) end) .. '"'
end

local M = {}

--- Textes d'un script de contenu, dans l'ordre où on les lit.
function M.texts(content)
    local out, seen = {}, {}
    local function keep(text)
        if type(text) == "string" and text:find("%a%a") and not seen[text] then seen[text] = true; out[#out + 1] = text end
    end
    keep(content.about); keep(content.description); keep(content.category)
    for _, step in ipairs(content.guide or {}) do keep(step.title) keep(step.text) end
    local editor = content.extra and content.extra.nodeEditor or {}
    for _, group in ipairs(editor.groups or {}) do
        keep(group.name)
        if group.nodes and group.nodes[1] and editor.comments then keep(editor.comments[group.nodes[1]]) end
    end
    for _, one in ipairs(content.tries or {}) do keep(one.text) end
    local graph = content.graph or content
    for _, node in ipairs(type(graph.nodes) == "table" and graph.nodes or {}) do
        local knobs = type(node) == "table" and node.type == "ControlsNode" and (node.settings or node.params or {}).knobs
        for label in tostring(knobs or ""):gmatch("([^=;]+)=") do keep((label:gsub("^%s+", ""):gsub("%s+$", ""))) end
    end
    return out
end

--- Tous les scripts de contenu livrés, dossier par dossier. `root` : le dépôt ; un dossier de compilation garde parfois d'anciens fichiers.
function M.files(root)
    local out = {}
    for _, place in ipairs({ { "lua/shows", ".lua" }, { "lua/scenes", ".lua" }, { "lua/presets", ".lua" }, { "lua/templates", ".lua" }, { "lua/demos/projects", "_builder.lua" } }) do
        for _, name in ipairs(dbg.list_files(root .. "/" .. place[1], place[2])) do out[#out + 1] = place[1] .. "/" .. name .. place[2] end
    end
    return out
end

--- Les textes de chaque script : { file = "lua/shows/ignition.lua", texts = { … } }.
function M.all(files, root)
    local all = {}
    for _, file in ipairs(files) do
        local ok, content = pcall(dofile, root .. "/" .. file)
        if ok and type(content) == "table" then all[#all + 1] = { file = file, texts = M.texts(content) } end
    end
    return all
end

function M.write(root, path)
    for _, one in ipairs(M.all(M.files(root), root)) do
        local texts = {}
        for _, text in ipairs(one.texts) do texts[#texts + 1] = "  " .. quote(text) end
        json[#json + 1] = " " .. quote(one.file) .. ": [\n" .. table.concat(texts, ",\n") .. "\n ]"
    end
    local out = assert(io.open(path, "wb"))
    out:write("{\n", table.concat(json, ",\n"), "\n}\n")
    out:close()
end

return M
