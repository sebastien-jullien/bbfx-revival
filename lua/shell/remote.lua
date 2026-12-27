-- shell/remote.lua — ce qu'un autre PC peut demander quand l'accès complet ne lui est pas donné.
--
-- Une liste de commandes permises, et rien d'autre : ni fichier, ni programme, ni code gardé dans le
-- projet. Une commande qui dure est interrompue, pour que le spectacle continue.

local Remote = {}

local allowed = {
    dbg = {
        "help", "version", "fps", "list", "links", "types", "presets", "inspect", "get", "set", "set_param", "get_param", "param_defs",
        "create", "delete", "link", "unlink", "rename", "set_enabled", "is_enabled", "node_error", "node_state", "preset", "undo", "redo",
        "selected", "select", "clear_selection", "tempo", "playhead", "seek", "timeline_paused", "performance_mode", "panic_all",
        "fader", "fader_get", "fader_assign", "trigger_fire", "trigger_page", "trigger_active", "chord_active", "crossfade_set", "crossfade_auto",
        "crossfade_pos", "scene_list", "scene_show", "scene_mix", "score_section", "score_text", "shot_play", "free_camera", "mood", "moods",
        "look", "get_look", "effects", "effect_settings", "postprocess_add", "postprocess_clear", "postprocess_enable", "postprocess_list",
        "postprocess_param", "postprocess_remove", "effect_chain", "music_info", "music_position", "music_play", "music_pause", "perf_report",
    },
    bbfx = {
        music = { "isReady", "isAnalyzed", "getError", "play", "pause", "stop", "isPlaying", "seek", "getPosition", "setVolume", "getVolume", "getMap" },
        score = { "section", "jump", "text" },
        scene = { "activate", "transition", "current" },
        tempo = { "getBPM", "getBeat", "getBeatPhase" },
    },
}

-- Un texte qui désigne un endroit du disque ou du réseau n'est pas un nom.
local function is_path(text)
    return text:find("\\", 1, true) or text:find("..", 1, true) or text:find("^%s*/") or text:find("^%s*%a:") or text:find("^%s*%a+://")
end

local function checked(name, call)
    return function(...)
        for i = 1, select("#", ...) do
            local value = select(i, ...)
            if type(value) == "string" and is_path(value) then error(name .. ": a place on the disk is not accepted from another PC", 2) end
            if type(value) == "function" or type(value) == "table" then error(name .. ": only numbers, texts and yes or no are accepted from another PC", 2) end
        end
        return call(...)
    end
end

local function pick(from, names, prefix)
    local out = {}
    for _, name in ipairs(names) do
        if type(from[name]) == "function" then out[name] = checked(prefix .. name, from[name]) end
    end
    return out
end

local function copy(library, without)
    local out = {}
    for name, value in pairs(library) do
        if name ~= without then out[name] = value end
    end
    return out
end

local function environment()
    local bbfx_part = { version = bbfx.version }
    for space, names in pairs(allowed.bbfx) do
        bbfx_part[space] = pick(bbfx[space] or {}, names, "bbfx." .. space .. ".")
    end
    local env = {
        dbg = pick(dbg or {}, allowed.dbg, "dbg."), bbfx = bbfx_part,
        math = copy(math), string = copy(string, "dump"), table = copy(table), utf8 = copy(utf8),
        tostring = tostring, tonumber = tonumber, type = type, ipairs = ipairs, pairs = pairs, next = next, select = select, error = error,
    }
    -- Un nœud qui contient du code ferait tout ce que cette liste refuse.
    for _, name in ipairs({ "create", "set_param" }) do
        local call = env.dbg[name]
        env.dbg[name] = call and function(first, second, ...)
            local kind = name == "create" and first or second
            if tostring(kind):find("Lua", 1, true) or tostring(kind) == "source" then error("code inside a node is not accepted from another PC", 2) end
            return call(first, second, ...)
        end
    end
    env._G = env
    return env
end

-- Une table de réponse se lit en une ligne.
local function text_of(value, depth)
    if type(value) ~= "table" then return tostring(value) end
    if depth > 3 then return "{...}" end
    local keys = {}
    for key in pairs(value) do keys[#keys + 1] = key end
    table.sort(keys, function(a, b)
        if type(a) == type(b) and (type(a) == "number" or type(a) == "string") then return a < b end
        return type(a) == "number"
    end)
    local parts = {}
    for i, key in ipairs(keys) do
        if i > 200 then parts[#parts + 1] = "..." break end
        parts[#parts + 1] = (type(key) == "number" and "" or tostring(key) .. "=") .. text_of(value[key], depth + 1)
    end
    return "{" .. table.concat(parts, ", ") .. "}"
end

-- Rend la réponse à renvoyer. `limited` : l'autre PC n'a pas l'accès complet.
function Remote.run(expression, limited)
    if not limited then
        local ok, result = ErrorHandler.eval(expression)
        return (ok and "--> " or "error: ") .. tostring(result)
    end
    local env = environment()
    local call, why = load("return " .. expression, "=remote", "t", env)
    if not call then call, why = load(expression, "=remote", "t", env) end
    if not call then return "error: " .. tostring(why) end
    local ok, result = pcall(call)      -- le Studio arrête ce qui dure (CommandPort)
    return ok and "--> " .. text_of(result, 1) or "error: " .. tostring(result)
end

return Remote
