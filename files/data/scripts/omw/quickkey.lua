local self = require("openmw.self")
local types = require("openmw.types")
local core = require("openmw.core")
local ui = require("openmw.ui")
local debug = require("openmw.debug")
local animation = require("openmw.animation")

local quickKeyType = {
    Item = 0,
    Magic = 1,
    MagicItem = 2,
    Unassigned = 3,
    HandToHand = 4
}

local attackOrSpell = {
    handtohand = true,
    crossbow = true,
    bowandarrow = true,
    throwweapon = true,
    weapononehand = true,
    weapontwohand = true,
    weapontwowide = true,
    pickprobe = true,
    spellcast = true
}

local activated = nil
local queue = nil

local function applyQueue(fn)
    queue = {
        fn = fn,
        skipFrame = 2
    }
end

local function isReturnNeeded()
    local isDead = types.Actor.isDead(self)
    local paralyzeMag = types.Actor.activeEffects(self):getEffect(core.magic.EFFECT_TYPE.Paralyze).magnitude
    local isParalyzed = paralyzeMag > 0 and not debug.isGodMode()
    return isDead or isParalyzed
end

local function isDelayNeeded()
    local group = animation.getActiveGroup(self, animation.BONE_GROUP.Torso)
    return attackOrSpell[group] or group:find("hit") or group:find("knockdown") or group:find("knockout")
end

local function activateQuickKey(item, index, name, id, quickkeytype)
    if isReturnNeeded() then
        return
    elseif isDelayNeeded() then
        activated = {item, index, name, id, quickkeytype}
        return
    else
        activated = nil
    end

    if quickkeytype == quickKeyType.Item or quickkeytype == quickKeyType.MagicItem then
        local obj
        local inventory = types.Actor.inventory(self):getAll()

        for _, it in pairs(inventory) do
            if item == it then
                obj = it
                break
            end
        end

        if not obj or not obj:isValid() or obj.count < 1 then
            ui.showMessage(core.getGMST("sQuickMenu5") .. " " .. name)
            return
        end

        local showBrokenMessage = true
        local objCondition = types.Item.itemData(obj).condition
        if objCondition and objCondition <= 0 then
            for _, it in pairs(types.Actor.getEquipment(self)) do
                if it.recordId == obj.recordId then
                    showBrokenMessage = false
                    break
                end
            end
            if showBrokenMessage then
                ui.showMessage(core.getGMST("sInventoryMessage1"))
            end
            return
        end

        if not types.Actor.hasEquipped(self, obj) then
            core.sendGlobalEvent(
                "UseItem",
                {
                    object = obj,
                    actor = self.object,
                    force = false,
                    useType = "QuickKey"
                }
            )
        end

        if quickkeytype == quickKeyType.Item then
            applyQueue(
                function()
                    local eq = types.Actor.getEquipment(self)
                    if eq[types.Actor.EQUIPMENT_SLOT.CarriedRight] == obj then
                        types.Actor.setStance(self, types.Actor.STANCE.Weapon)
                    end
                end
            )
        elseif quickkeytype == quickKeyType.MagicItem then
            applyQueue(
                function()
                    if types.Actor.hasEquipped(self, obj) then
                        types.Actor.setSelectedEnchantedItem(self, obj)
                        types.Actor.setStance(self, types.Actor.STANCE.Spell)
                    end
                end
            )
        end
    elseif quickkeytype == quickKeyType.Magic then
        local selfSpells = types.Actor.spells(self)
        local spellRec = core.magic.spells.records[id]
        if not selfSpells[id] then
            ui.showMessage(core.getGMST("sQuickMenu5") .. " " .. spellRec.name)
            return
        end
        if not types.Actor.getSelectedSpell(self) then
            types.Actor.clearSelectedCastable(self)
        end
        types.Actor.setSelectedSpell(self, spellRec)
        types.Actor.setStance(self, types.Actor.STANCE.Spell)
    elseif quickkeytype == quickKeyType.HandToHand then
        local eq = types.Actor.getEquipment(self)
        eq[types.Actor.EQUIPMENT_SLOT.CarriedRight] = nil
        types.Actor.setEquipment(self, eq)
        types.Actor.setStance(self, types.Actor.STANCE.Weapon)
    end
end

local function onUpdate(dt)
    if activated then
        activateQuickKey(table.unpack(activated))
    end
    if queue then
        if queue.skipFrame > 0 then
            queue.skipFrame = queue.skipFrame - 1
        else
            queue.fn()
            queue = nil
        end
    end
end

return {
    engineHandlers = {
        _onActivateQuickKey = activateQuickKey,
        onUpdate = onUpdate
    }
}
