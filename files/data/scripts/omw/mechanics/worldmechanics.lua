local types = require('openmw.types')
local core = require('openmw.core')
local I = require("openmw.interfaces")

local bookActivationOverridden = false

local function searchRandom(store, id)
    local validItems = {}
    local idLower = id:lower()
    local idLength = #idLower
    for _, value in pairs(store) do
        if value.id:sub( 1, idLength) == idLower then
            table.insert(validItems, value.id)
        end
    end
    return validItems[math.random(1, #validItems)]
end

local function overrideBookActivation(object, actor)
    if bookActivationOverridden or actor.type ~= types.Player then
        return
    end
    if types.NPC.isWerewolf(actor) then
        actor:sendEvent('ShowMessage', core.getGMST("sWerewolfRefusal"))
        local sound = searchRandom(core.sound.records, "WolfItem")
        actor:sendEvent('PlaySound', sound)
        return false
    end
    local mode = 'Book'
    if types.Book.records[object.recordId].isScroll then
        mode = 'Scroll'
    end
    actor:sendEvent('SetUiMode', { mode = mode, target = object })
    return false
end

I.Activation.addHandlerForType(types.Book, overrideBookActivation)

return {
    interfaceName = 'WorldMechanics',
    ---
    -- World Mechanics interface
    -- @module WorldMechanics
    -- @usage require('openmw.interfaces').WorldMechanics
    interface = {
        --- Interface version
        -- @field [parent=#WorldMechanics] #number version
        version = 0,
        --- When set to true then books and scrolls will be activated as any normal item when activated.
        -- @function [parent=#Controls] setBookActivationOverridden
        -- @param #boolean value
        setBookActivationOverridden = function(state)
            bookActivationOverridden = state
        end,
        --- Returns true if book activation is overridden.
        -- @function [parent=#Controls] isBookActivationOverridden
        -- @return #boolean
        isBookActivationOverridden = function()
            return bookActivationOverridden
        end,
    }
}
