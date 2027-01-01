-- extraire.lua — interroge BBFx Studio et écrit tout ce que la documentation doit décrire.
--
-- Usage, depuis le dossier du programme :
--   BBFX_DOC_OUT=<fichier.json> [BBFX_DOC_PART=<partie>] [BBFX_DOC_TYPES=<TypeA,TypeB>] bbfx-studio <chemin>/extraire.lua
--
-- Rien n'est écrit à la main ici : les types de nœuds, leurs entrées, leurs réglages, les
-- presets, les modèles, les démos, les effets, les ressources et les commandes viennent du
-- programme lancé. Le script Python `references.py` en fait ensuite les pages de référence.

local OUT = os.getenv("BBFX_DOC_OUT") or "reference.json"
local ONLY = os.getenv("BBFX_DOC_PART")   -- types, effects, presets, templates, demos, commands ; tout si absent
local WANTED = os.getenv("BBFX_DOC_TYPES")   -- ces nœuds seulement ; fusionner.py garde alors les autres

-- ── Écriture JSON ─────────────────────────────────────────────────────────

local function escape(s)
    return (s:gsub('[%c"\\]', function(c)
        if c == '"' then return '\\"' elseif c == "\\" then return "\\\\"
        elseif c == "\n" then return "\\n" end
        return string.format("\\u%04x", c:byte())
    end))
end

local function encode(v)
    local t = type(v)
    if t == "nil" then return "null" end
    if t == "boolean" then return tostring(v) end
    if t == "number" then
        if v ~= v or v == math.huge or v == -math.huge then return "null" end
        if math.type and math.type(v) == "integer" then return tostring(v) end
        return string.format("%.9g", v)
    end
    if t == "string" then return '"' .. escape(v) .. '"' end
    if t ~= "table" then return '"' .. escape(tostring(v)) .. '"' end
    local parts = {}
    if #v > 0 or next(v) == nil then
        for _, x in ipairs(v) do parts[#parts + 1] = encode(x) end
        return "[" .. table.concat(parts, ",") .. "]"
    end
    local keys = {}
    for k in pairs(v) do keys[#keys + 1] = tostring(k) end
    table.sort(keys)
    for _, k in ipairs(keys) do parts[#parts + 1] = '"' .. escape(k) .. '":' .. encode(v[k]) end
    return "{" .. table.concat(parts, ",") .. "}"
end

-- ── Outils ────────────────────────────────────────────────────────────────

local function wait(n) for _ = 1, n or 1 do coroutine.yield() end end

local function sorted(t)
    local keys = {}
    -- Un type lié (bbfx.Animator, …) n'est pas une table ordinaire : il ne se parcourt pas toujours.
    pcall(function() for k in pairs(t or {}) do keys[#keys + 1] = k end end)
    table.sort(keys, function(a, b) return tostring(a) < tostring(b) end)
    return keys
end

local function list(t)
    local out = {}
    for _, v in ipairs(t or {}) do out[#out + 1] = v end
    return out
end

local function scene_nodes()
    local names = {}
    for _, n in ipairs(bbfx.Animator.instance():getNodeNames()) do
        if n ~= "time" and not n:match("^shell/") and not n:match("^_") then names[#names + 1] = n end
    end
    table.sort(names)
    return names
end

local function links() return list(dbg.graph_links()) end

-- ── Types de nœuds ────────────────────────────────────────────────────────

-- Le catalogue des appareils compte deux mille fiches : seules celles de la maison sont décrites.
local HOUSE = { profile = { "^bbfx/", "^ereimul/" } }
local function choices_of(param)
    local kept = {}
    for _, choice in ipairs(param.choices or {}) do
        local house = not HOUSE[param.name]
        for _, start in ipairs(HOUSE[param.name] or {}) do house = house or choice:match(start) ~= nil end
        if house then kept[#kept + 1] = choice end
    end
    return kept
end

-- Une liste lue dans un autre fil (le catalogue) peut arriver quelques images après le nœud.
local function wait_lists(target)
    for _ = 1, 600 do
        local empty = false
        for _, p in ipairs(dbg.param_defs(target) or {}) do empty = empty or (p.type == "enum" and #p.choices == 0) end
        if not empty then return end
        wait(1)
    end
end

local function read_types()
    local out = {}
    for i, type_name in ipairs(dbg.types()) do
        if WANTED and not ("," .. WANTED .. ","):find("," .. type_name .. ",", 1, true) then goto next_type end
        local name = "doc" .. i
        dbg.clear() wait(3)
        if type_name == "TheoraClipNode" then
            dbg.create_with_param(type_name, name, "filename", "resources/video/bombe_reverse.ogg")
        else
            dbg.create(type_name, name)
        end
        wait(6)
        local target = type_name == "RootTimeNode" and "time" or name
        wait_lists(target)
        local state = dbg.node_state(target) or {}
        local is_link = {}
        for _, port in ipairs(dbg.entity_inputs(target) or {}) do is_link[port] = true end
        local inputs = {}
        for _, port in ipairs(sorted(state.inputs)) do
            local input = { name = port, value = state.inputs[port], link = is_link[port] or false }
            if not input.link and target == name then
                dbg.keyframe(name, port, 0, 0)
                local low, high = dbg.lane_range(name, port)
                input.min, input.max = low, high
            end
            inputs[#inputs + 1] = input
        end
        local params = {}
        for _, p in ipairs(dbg.param_defs(target) or {}) do
            params[#params + 1] = { name = p.name, type = p.type, value = p.value, min = p.min, max = p.max,
                                    choices = choices_of(p), read_only = p.read_only }
        end
        out[#out + 1] = {
            type = type_name, inputs = inputs, outputs = sorted(state.outputs), params = params,
            enabled = state.enabled, auto_links = links(), companions = scene_nodes(),
            error = dbg.node_error(target),
        }
        print("type " .. type_name)
        ::next_type::
    end
    dbg.clear() wait(3)
    return out
end

-- ── Contenus livrés ───────────────────────────────────────────────────────

local function shape()
    local nodes = {}
    for _, n in ipairs(scene_nodes()) do
        local s = dbg.node_state(n) or {}
        nodes[#nodes + 1] = { name = n, type = s.type, inputs = s.inputs or {}, params = s.params or {} }
    end
    return nodes
end

local function read_presets()
    local out = {}
    for _, name in ipairs(dbg.presets()) do
        local file = "lua/presets/" .. name .. ".lua"
        local source = io.open(file)
        if not source then goto next_preset end    -- une scène : lue dans lua/scenes par fusionner.py
        local text = source:read("a") source:close()
        if text:find('require%("show"%)') then goto next_preset end    -- un effet de la galerie : lu dans son code par fusionner.py
        local ok, preset = pcall(dofile, file)
        local entry = { file = name, alias = text:match('return%s+require%(?%s*"presets/([%w_]+)"') }
        if ok and type(preset) == "table" then
            entry.name, entry.category, entry.description = preset.name, preset.category, preset.description
            entry.version, entry.tags = preset.version, list(preset.tags)
            entry.params = {}
            for _, p in ipairs(preset.params or {}) do
                entry.params[#entry.params + 1] = { name = p.name, label = p.label, type = p.type,
                    default = p.default, min = p.min, max = p.max, choices = p.choices and list(p.choices) or nil }
            end
        end
        dbg.clear() wait(2)
        local id = dbg.load_preset(name)
        for _ = 1, 60 do
            wait(1)
            local info = id and dbg.preset_info(id)
            if info and info.state ~= "pending" then break end
        end
        wait(2)
        local info = id and dbg.preset_info(id) or {}
        entry.state, entry.primary, entry.problems = info.state, info.primary, list(info.problems)
        entry.nodes, entry.links = shape(), links()
        out[#out + 1] = entry
        print("preset " .. name .. " " .. tostring(info.state))
        ::next_preset::
    end
    dbg.clear() wait(3)
    return out
end

local function read_scenes(folder, suffix, open)
    local out = {}
    for _, name in ipairs(dbg.list_files(folder, suffix)) do
        local ok, def = pcall(dofile, folder .. "/" .. name .. suffix)
        local entry = { file = name }
        if ok and type(def) == "table" then
            entry.name, entry.bpm, entry.description = def.name, def.bpm, def.description
        end
        dbg.new() wait(3)
        open(name) wait(40)
        entry.nodes, entry.links, entry.tempo = shape(), links(), dbg.tempo()
        entry.problems = list(dbg.load_problems())
        entry.stack = list(dbg.effect_chain())
        entry.chords = dbg.state_json("/chords")
        entry.outputs = dbg.state_json("/outputs")
        entry.triggers = dbg.state_json("/triggers")
        entry.faders = dbg.state_json("/faders")
        out[#out + 1] = entry
        print("scène " .. name .. " : " .. #entry.nodes .. " nœuds")
    end
    dbg.new() wait(3)
    return out
end

local function read_effects()
    local out = {}
    for i, name in ipairs(dbg.effects()) do
        local node = "fx" .. i
        dbg.clear() wait(3)
        dbg.create_with_param("PostProcessNode", node, "compositor", name)
        wait(8)
        local s = dbg.node_state(node) or { inputs = {}, params = {} }
        local settings = {}
        for _, setting in ipairs(dbg.effect_settings(node)) do
            dbg.keyframe(node, setting, 0, s.inputs[setting])     -- à sa valeur : une image clé à 0 élargirait la plage
            local low, high = dbg.lane_range(node, setting)
            settings[#settings + 1] = { name = setting, value = s.inputs[setting], min = low, max = high }
        end
        out[#out + 1] = { name = name, settings = settings, inputs = sorted(s.inputs), error = dbg.node_error(node) }
    end
    dbg.clear() wait(3)
    return out
end

-- ── Commandes ─────────────────────────────────────────────────────────────

local function walk(t, prefix, out, seen, depth)
    if seen[t] or depth > 4 then return end
    seen[t] = true
    for _, k in ipairs(sorted(t)) do
        local v = t[k]
        local key = tostring(k)
        if type(k) == "string" and not key:match("^__") and not key:match("^sol%.") and not key:match("☢") then
            out[#out + 1] = { name = prefix .. key, kind = type(v), value = (type(v) == "number" or type(v) == "string" or type(v) == "boolean") and v or nil }
            if type(v) == "table" then walk(v, prefix .. key .. ".", out, seen, depth + 1) end
        end
    end
end

local function read_commands()
    local out = { dbg = {}, bbfx = {}, globals = {} }
    walk(dbg, "dbg.", out.dbg, {}, 1)
    walk(bbfx, "bbfx.", out.bbfx, {}, 1)
    for _, k in ipairs(sorted(_G)) do out.globals[#out.globals + 1] = { name = k, kind = type(_G[k]) } end
    return out
end

local function read_resources()
    local r = dbg.resources()
    local out = { meshes = sorted(r.meshes), materials = {} }
    for _, name in ipairs(dbg.material_names()) do out.materials[#out.materials + 1] = name end    -- celles que l'Inspector propose
    table.sort(out.materials)
    out.particles = {}
    for _, name in ipairs({ "Example.particle", "Example-Water.particle", "bbfx.particle", "bbfx_extended.particle", "smoke.particle" }) do
        local f = io.open("resources/particles/" .. name)
        if f then
            for line in f:lines() do
                local system = line:match("^particle_system%s+(%S+)")
                if system then out.particles[#out.particles + 1] = { name = system, file = name } end
            end
            f:close()
        end
    end
    return out
end

local function read_plugins()
    local out = {}
    for _, id in ipairs(dbg.plugin_list()) do
        local info = dbg.plugin_info(id)
        out[#out + 1] = { id = id, state = info and info.state, name = info and info.name, version = info and info.version }
    end
    return out
end

-- ── Déroulement ───────────────────────────────────────────────────────────

dofile("lua/demos/demo_studio.lua")
local co = coroutine.create(function()
    wait(10)
    dbg.window_size(960, 600)   -- une petite image suffit et va plus vite
    local data = { version = dbg.version() }
    local parts = {
        { "commands", function() return read_commands() end },
        { "resources", function() return read_resources() end },
        { "plugins", function() return read_plugins() end },
        { "types", function() return read_types() end },
        { "effects", function() return read_effects() end },
        { "presets", function() return read_presets() end },
        { "templates", function() return read_scenes("lua/templates", ".lua", dbg.open_template) end },
        { "demos", function() return read_scenes("lua/demos/projects", "_builder.lua", dbg.open_demo) end },
    }
    for _, part in ipairs(parts) do
        if not ONLY or ONLY:find(part[1], 1, true) then data[part[1]] = part[2]() end
    end
    data.partial = WANTED and true or nil
    local f = assert(io.open(OUT, "wb"))
    f:write(encode(data), "\n") f:close()
    print("=== Results: écrit dans " .. OUT .. " ===")
end)
dbg.each_frame(function()
    local ok, err = coroutine.resume(co)
    if not ok then print("  FAIL: " .. tostring(err)) end
    if not ok or coroutine.status(co) == "dead" then
        dbg.each_frame(nil)
        dbg.quit(ok and 0 or 1)
    end
end)
