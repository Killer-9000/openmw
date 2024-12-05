local input = require('openmw.input')
local ui = require("openmw.ui")
return {

    interfaceName = 'GamepadControls',
    ---
    -- Gamepad control interface
    -- @module GamepadControls
    engineHandlers = {
        onControllerButtonPress = function(id)
            if id == input.CONTROLLER_BUTTON.LeftStick then
                local gamePadActive = input._isGamepadCursorActive()
                local options = {
                    showInDialog = false
                }
                if gamePadActive then
                    ui.showMessage("Gamepad Cursor active", options)
                else
                    ui.showMessage("Gamepad Cursor inactive, Tab mode engaged", options) --temp
                end
                input._setGamepadCursorActive(not gamePadActive)
            end
        end
    },
    interface = {
        --- Interface version
        -- @field [parent=#GamepadControls] #number version
        version = 0,

        --- Checks if the gamepad cursor is active. If it is active, the left stick can move the cursor, and A will be interpreted as a mouse click.
        -- @function [parent=#GamepadControls] isGamepadCursorActive
        -- @return #boolean
        isGamepadCursorActive = function()
            return input._isGamepadCursorActive()
        end,

        --- Sets if the gamepad cursor is active. If it is active, the left stick can move the cursor, and A will be interpreted as a mouse click.
        -- @function [parent=#GamepadControls] setGamepadCursorActive
        -- @param #boolean value
        setGamepadCursorActive = function(state)
            input._setGamepadCursorActive(state)
        end,
    }
}
