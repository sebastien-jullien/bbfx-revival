-- textureset.lua — le « Texture Set » de 2006 : deux images qui défilent l'une sur l'autre, mêlées par un masque.
-- Dans le Studio, les nœuds TextureSetNode et TextureBlendNode font la même chose.

require 'helpers'

-- ── Une liste de couples d'images, qu'on parcourt ──

TextureCycle = {}
TextureCycle.__index = TextureCycle

--- textures : couples { gray = image, color = image, factor = nombre, rotate = vrai ou faux }.
function TextureCycle:new(textures)
    return setmetatable({ textures = textures or {}, currentIndex = 1 }, self)
end

function TextureCycle:next()
    if #self.textures == 0 then return nil end
    self.currentIndex = (self.currentIndex % #self.textures) + 1
    return self.textures[self.currentIndex]
end

function TextureCycle:prev()
    if #self.textures == 0 then return nil end
    self.currentIndex = ((self.currentIndex - 2) % #self.textures) + 1
    return self.textures[self.currentIndex]
end

function TextureCycle:current()
    return self.textures[self.currentIndex]
end

-- ── Le mélange, posé sur un objet ──

TextureSet = {}
TextureSet.__index = TextureSet

--- settings : `uscroll` et `vscroll`, vitesse des images en largeurs et en hauteurs par seconde ; `rspeed`, tours par
--- seconde des couples qui tournent ; `sweep`, image du masque ; `vsweep`, sa vitesse.
--- cycle : un TextureCycle. object : l'objet d'object.lua à habiller.
function TextureSet:new(settings, cycle, object)
    return setmetatable({ settings = settings or {}, cycle = cycle or TextureCycle:new(), object = object, active = false }, self)
end

--- Donne au mélange le couple choisi et ses vitesses ; éteint, il reste immobile.
function TextureSet:show()
    local pair = self.cycle:current()
    if not self.mix or not pair then return end
    local s = self.settings
    self.mix:setPictures(pair.gray, pair.color, s.sweep or "gradient.png")
    local turn = pair.rotate and (s.rspeed or 0) * 2 * math.pi or 0
    local speeds = { scroll_u_a_speed = s.uscroll, scroll_u_b_speed = s.uscroll, scroll_v_a_speed = s.vscroll, scroll_v_b_speed = s.vscroll,
                     rotate_a_speed = turn, rotate_b_speed = -turn, mask_offset_v_speed = s.vsweep }
    for _, port in ipairs({ "scroll_u_a_speed", "scroll_u_b_speed", "scroll_v_a_speed", "scroll_v_b_speed", "rotate_a_speed", "rotate_b_speed",
                            "mask_offset_v_speed" }) do
        self.mix:getInput(port):setValue(self.active and speeds[port] or 0)
    end
    self.mix:getInput("factor"):setValue(pair.factor or -0.7)      -- négatif : la seconde image va dans l'autre sens
end

function TextureSet:on()
    self.active = true
    if not self.mix then
        local animator, clock = bbfx.Animator.instance(), bbfx.RootTimeNode.instance()
        self.mix = bbfx.TextureBlendNode(UID("textureset/"))
        animator:addNode(self.mix)
        animator:addPort(clock, "dt", self.mix, "dt")
    end
    self:show()
    self.mix:update()
    if self.object then self.object.movable:setMaterialName(self.mix:getMaterialName()) end
end

function TextureSet:off()
    self.active = false
    self:show()
end

function TextureSet:next()
    local pair = self.cycle:next()
    self:show()
    return pair
end

function TextureSet:prev()
    local pair = self.cycle:prev()
    self:show()
    return pair
end

--- Lie deux jeux : `swap` passe de l'un à l'autre.
function TextureSet:setSwap(other)
    self._swap, other._swap = other, self
end

--- Éteint ce jeu, allume son pendant, et le rend.
function TextureSet:swap()
    if not self._swap then return self end
    self:off()
    self._swap:on()
    return self._swap
end
