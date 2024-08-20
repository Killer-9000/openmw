local storage = require('openmw.storage')
local I = require('openmw.interfaces')

local combatGroup = 'SettingsOMWCombat'

if I.Settings then
    if I.Settings.registerPage then
        -- Can only register pages from the player script
        I.Settings.registerPage({
          key = 'OMWCombat',
          l10n = 'OMWCombat',
          name = 'Combat',
          description = 'combatSettingsPageDescription',
        })
    else
        -- Register settings from the global script as they must be accessible to all actors
        local function boolSetting(key, default)
            return {
                key = key,
                renderer = 'checkbox',
                name = key,
                description = key..'Description',
                default = default,
            }
        end

        local function floatSetting(key, default)
            return {
                key = key,
                renderer = 'number',
                name = key,
                description = key..'Description',
                default = default,
            }
        end

        I.Settings.registerGroup({
            key = combatGroup,
            page = 'OMWCombat',
            l10n = 'OMWCombat',
            name = 'combatSettings',
            permanentStorage = true,
            order = 0,
            settings = {
                boolSetting('unarmedCreatureAttacksDamageArmor', false),
            },
        })
    end
end

local settings = {
    combat = storage.globalSection(combatGroup),
}

return settings
