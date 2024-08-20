local self = require('openmw.self')
local types = require('openmw.types')
local Actor = types.Actor

local function onUnequip(data)
end

return {
    eventHandlers = {
        Unequip = function(data)
            local equipment = Actor.getEquipment(self)
            for slot, item in pairs(equipment) do
                if item == data.item then
                    equipment[slot] = nil
                end
            end
            Actor.setEquipment(self, equipment)
        end,
    },
}
