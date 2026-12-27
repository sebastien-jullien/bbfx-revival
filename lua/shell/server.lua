-- shell/server.lua — BBFx v2.6 TCP Shell Server
-- Port of 2006 production server.lua via bbfx.TcpServer C++ backend

require 'helpers'
require 'errorhandler'
require 'logger'

ShellServer = {}
ShellServer.__index = ShellServer

Config = Config or {}
Config.shell = Config.shell or {host = "127.0.0.1", port = 33195, max_clients = 2}

-- Démarre un serveur de commandes. `host` est l'adresse d'écoute : ce PC seulement par
-- défaut. `open()` et `close()` ouvrent et ferment le port ensuite.
function ShellServer:new(config)
    config = config or Config.shell

    local o = {}
    setmetatable(o, ShellServer)
    o._port = config.port or 33195
    o._server = bbfx.TcpServer(o._port, config.max_clients or 2, config.host or "127.0.0.1")
    o:open()

    -- Create LuaAnimationNode to poll each frame
    o._node = bbfx.LuaAnimationNode(UID("shell/"), function(self_node)
        o:_poll()
    end)
    o._node:addInput("dt")

    local animator = bbfx.Animator.instance()
    local tn = bbfx.RootTimeNode.instance()
    animator:addNode(tn)
    animator:addNode(o._node)
    animator:addPort(tn, "dt", o._node, "dt")
    return o
end

-- Ouvre le port. Rend false s'il est déjà pris par un autre programme.
function ShellServer:open()
    local ok = self._server:start()
    if ok then
        Logger.info("[ShellServer] TCP server started on port " .. self._port)
    else
        Logger.error("[ShellServer] port " .. self._port .. " is not available")
    end
    return ok
end

function ShellServer:close()
    if self._server:isRunning() then
        self._server:stop()
        Logger.info("[ShellServer] Stopped")
    end
end

function ShellServer:isOpen()
    return self._server:isRunning()
end

function ShellServer:_poll()
    if not self._server:isRunning() then return end
    local messages = self._server:pollRaw()
    for _, msg in ipairs(messages) do
        local clientId = msg.id
        local expr = msg.text
        if expr ~= "" then
            Logger.info("[ShellServer] Client " .. clientId .. ": " .. expr)
            local ok, result = ErrorHandler.eval(expr)
            if ok then
                self._server:send(clientId, "--> " .. tostring(result))
            else
                self._server:send(clientId, "error: " .. tostring(result))
            end
        end
    end
end

ShellServer.stop = ShellServer.close
