local types = require('openmw.types')
local Item = types.Item
local Actor = types.Actor

local function onModifyItemCondition(data)
    local itemData = Item.itemData(data.item)
    itemData.condition = math.min(data.item.type.record(data.item).health, math.max(0, itemData.condition + data.amount))

    -- Force unequip broken items
    if data.actor and itemData.condition <= 0 then
        data.actor:sendEvent('Unequip', {item = data.item})
    end
end

return {
    eventHandlers = {
        ModifyItemCondition = onModifyItemCondition,
    },
}
