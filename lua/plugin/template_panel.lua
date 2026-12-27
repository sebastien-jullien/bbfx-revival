-- Plugin template: a window of its own. Requires the `ui` permission.
-- The Studio closes it when the plugin is disabled.

local level, clicks = 0.5, 0

return {
    onEnable = function()
        bbfx.ui.registerPanel("My Plugin Panel", function()
            local ui = bbfx.ui
            ui.text("Hello from my plugin!")
            local changed, value = ui.sliderFloat("Value", level, 0, 1)
            if changed then level = value end
            if ui.button("Click me!") then clicks = clicks + 1 end
            ui.text(string.format("Clicks: %d", clicks))
        end)
    end,
}
