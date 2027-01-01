-- helpers.lua — BBFx v2.3 utility functions

-- UID generator for unique scene node names
local uid_counter = 0
function UID(prefix)
    uid_counter = uid_counter + 1
    return (prefix or "uid/") .. uid_counter
end

-- curry function for Note.Action
function curry(f, ...)
    local args = table.pack(...)
    return function(...)      -- comptés par `n` : un argument absent garde sa place
        local all, more = table.move(args, 1, args.n, 1, {}), table.pack(...)
        table.move(more, 1, more.n, args.n + 1, all)
        return f(table.unpack(all, 1, args.n + more.n))
    end
end

-- Global convenience accessors (set after Engine init)
function bbfx_globals()
    scene = bbfx.Engine.instance():getSceneManager()
    engine = bbfx.Engine.instance()
    renderWindow = engine:getRenderWindow()
    keyboard = bbfx.InputManager.instance():getKeyboard()
end
