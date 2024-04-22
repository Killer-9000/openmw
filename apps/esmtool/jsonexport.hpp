#ifndef OPENMW_ESMTOOL_JSONEXPORT_HPP
#define OPENMW_ESMTOOL_JSONEXPORT_HPP

#include <components/esm/records.hpp>
#include <components/esm3/loadtes3.hpp>
#include <components/esm3/variant.hpp>
#include <components/misc/strings/format.hpp>

#include "labels.hpp"
#include "nlohmannjson.hpp"
#include "util.hpp"

namespace nlohmann
{
    template <>
    struct adl_serializer<ESM::Header>
    {
        static void to_json(json& j, const ESM::Header& obj)
        {
            j["type"] = obj.mData.type;
            j["version"] = Misc::StringUtils::format("%.1f", obj.mData.version.f);
            j["formatVersion"] = obj.mFormatVersion;
            j["author"] = obj.mData.author;
            j["description"] = obj.mData.desc;
            j["recordCount"] = obj.mData.records;

            j["masters"] = json::array();
            for (const auto& master : obj.mMaster)
            {
                j["masters"].push_back({ { "name", master.name }, { "size", master.size } });
            }
        }

        static void from_json(const json& j, ESM::Header& obj)
        {
            // obj = ESM::Header();
        }
    };

    template <>
    struct adl_serializer<ESM::Variant>
    {
        static void to_json(json& j, const ESM::Variant& obj)
        {
            switch (obj.getType())
            {
                case ESM::VT_Unknown:
                    j["type"] = "unknown";
                    j["value"] = nullptr;
                    break;

                case ESM::VT_None:
                    j["type"] = "none";
                    j["value"] = nullptr;
                    break;

                case ESM::VT_Short:
                    j["type"] = "short";
                    j["value"] = obj.getInteger();
                    break;

                case ESM::VT_Int:
                    j["type"] = "int";
                    j["value"] = obj.getInteger();
                    break;

                case ESM::VT_Long:
                    j["type"] = "long";
                    j["value"] = obj.getInteger();
                    break;

                case ESM::VT_Float:
                    j["type"] = "float";
                    j["value"] = obj.getFloat();
                    break;

                case ESM::VT_String:
                    j["type"] = "string";
                    j["value"] = obj.getString();
                    break;
            }
        }

        static void from_json(const json& j, ESM::Variant& obj)
        {
            // obj = ESM::Variant();
        }
    };

    template <>
    struct adl_serializer<ESM::Activator>
    {
        static void to_json(json& j, const ESM::Activator& obj) { j = json{ { "name", "ESM::Activator" } }; }

        static void from_json(const json& j, ESM::Activator& obj)
        {
            // obj = ESM::Activator();
        }
    };

    template <>
    struct adl_serializer<ESM::Potion>
    {
        static void to_json(json& j, const ESM::Potion& obj) { j = json{ { "name", "ESM::Potion" } }; }

        static void from_json(const json& j, ESM::Potion& obj)
        {
            // obj = ESM::Potion();
        }
    };

    template <>
    struct adl_serializer<ESM::Apparatus>
    {
        static void to_json(json& j, const ESM::Apparatus& obj) { j = json{ { "name", "ESM::Apparatus" } }; }

        static void from_json(const json& j, ESM::Apparatus& obj)
        {
            // obj = ESM::Apparatus();
        }
    };

    template <>
    struct adl_serializer<ESM::Armor>
    {
        static void to_json(json& j, const ESM::Armor& obj) { j = json{ { "name", "ESM::Armor" } }; }

        static void from_json(const json& j, ESM::Armor& obj)
        {
            // obj = ESM::Armor();
        }
    };

    template <>
    struct adl_serializer<ESM::BodyPart>
    {
        static void to_json(json& j, const ESM::BodyPart& obj) { j = json{ { "name", "ESM::BodyPart" } }; }

        static void from_json(const json& j, ESM::BodyPart& obj)
        {
            // obj = ESM::BodyPart();
        }
    };

    template <>
    struct adl_serializer<ESM::Book>
    {
        static void to_json(json& j, const ESM::Book& obj)
        {
            j["name"] = obj.mName;
            j["model"] = obj.mModel;
            j["icon"] = obj.mIcon;

            if (!obj.mScript.empty())
            {
                j["script"] = obj.mScript.getRefIdString();
            }

            if (!obj.mEnchant.empty())
            {
                j["enchantment"] = obj.mEnchant.getRefIdString();
            }

            j["weight"] = obj.mData.mWeight;
            j["value"] = obj.mData.mValue;
            j["scroll"] = obj.mData.mIsScroll != 0;
            j["enchantmentPoints"] = obj.mData.mEnchant;
            j["text"] = obj.mText;

            if (obj.mData.mSkillId != -1)
            {
                j["skillId"] = obj.mData.mSkillId;
                j["skillName"] = skillLabel(obj.mData.mSkillId);
            }
        }

        static void from_json(const json& j, ESM::Book& obj)
        {
            // obj = ESM::Book();
        }
    };

    template <>
    struct adl_serializer<ESM::BirthSign>
    {
        static void to_json(json& j, const ESM::BirthSign& obj) { j = json{ { "name", "ESM::BirthSign" } }; }

        static void from_json(const json& j, ESM::BirthSign& obj)
        {
            // obj = ESM::BirthSign();
        }
    };

    template <>
    struct adl_serializer<ESM::Cell>
    {
        static void to_json(json& j, const ESM::Cell& obj) { j = json{ { "name", "ESM::Cell" } }; }

        static void from_json(const json& j, ESM::Cell& obj)
        {
            // obj = ESM::Cell();
        }
    };

    template <>
    struct adl_serializer<ESM::Class>
    {
        static void to_json(json& j, const ESM::Class& obj) { j = json{ { "name", "ESM::Class" } }; }

        static void from_json(const json& j, ESM::Class& obj)
        {
            // obj = ESM::Class();
        }
    };

    template <>
    struct adl_serializer<ESM::Clothing>
    {
        static void to_json(json& j, const ESM::Clothing& obj) { j = json{ { "name", "ESM::Clothing" } }; }

        static void from_json(const json& j, ESM::Clothing& obj)
        {
            // obj = ESM::Clothing();
        }
    };

    template <>
    struct adl_serializer<ESM::Container>
    {
        static void to_json(json& j, const ESM::Container& obj) { j = json{ { "name", "ESM::Container" } }; }

        static void from_json(const json& j, ESM::Container& obj)
        {
            // obj = ESM::Container();
        }
    };

    template <>
    struct adl_serializer<ESM::Creature>
    {
        static void to_json(json& j, const ESM::Creature& obj) { j = json{ { "name", "ESM::Creature" } }; }

        static void from_json(const json& j, ESM::Creature& obj)
        {
            // obj = ESM::Creature();
        }
    };

    template <>
    struct adl_serializer<ESM::Dialogue>
    {
        static void to_json(json& j, const ESM::Dialogue& obj) { j = json{ { "name", "ESM::Dialogue" } }; }

        static void from_json(const json& j, ESM::Dialogue& obj)
        {
            // obj = ESM::Dialogue();
        }
    };

    template <>
    struct adl_serializer<ESM::Door>
    {
        static void to_json(json& j, const ESM::Door& obj) { j = json{ { "name", "ESM::Door" } }; }

        static void from_json(const json& j, ESM::Door& obj)
        {
            // obj = ESM::Door();
        }
    };

    template <>
    struct adl_serializer<ESM::Enchantment>
    {
        static void to_json(json& j, const ESM::Enchantment& obj) { j = json{ { "name", "ESM::Enchantment" } }; }

        static void from_json(const json& j, ESM::Enchantment& obj)
        {
            // obj = ESM::Enchantment();
        }
    };

    template <>
    struct adl_serializer<ESM::Faction>
    {
        static void to_json(json& j, const ESM::Faction& obj) { j = json{ { "name", "ESM::Faction" } }; }

        static void from_json(const json& j, ESM::Faction& obj)
        {
            // obj = ESM::Faction();
        }
    };

    template <>
    struct adl_serializer<ESM::Global>
    {
        static void to_json(json& j, const ESM::Global& obj) { j = obj.mValue; }

        static void from_json(const json& j, ESM::Global& obj)
        {
            // obj = ESM::Global();
        }
    };

    template <>
    struct adl_serializer<ESM::GameSetting>
    {
        static void to_json(json& j, const ESM::GameSetting& obj) { j = obj.mValue; }

        static void from_json(const json& j, ESM::GameSetting& obj)
        {
            // obj = ESM::GameSetting();
        }
    };

    template <>
    struct adl_serializer<ESM::DialInfo>
    {
        static void to_json(json& j, const ESM::DialInfo& obj) { j = json{ { "name", "ESM::DialInfo" } }; }

        static void from_json(const json& j, ESM::DialInfo& obj)
        {
            // obj = ESM::DialInfo();
        }
    };

    template <>
    struct adl_serializer<ESM::Ingredient>
    {
        static void to_json(json& j, const ESM::Ingredient& obj) { j = json{ { "name", "ESM::Ingredient" } }; }

        static void from_json(const json& j, ESM::Ingredient& obj)
        {
            // obj = ESM::Ingredient();
        }
    };

    template <>
    struct adl_serializer<ESM::Land>
    {
        static void to_json(json& j, const ESM::Land& obj) { j = json{ { "name", "ESM::Land" } }; }

        static void from_json(const json& j, ESM::Land& obj)
        {
            // obj = ESM::Land();
        }
    };

    template <>
    struct adl_serializer<ESM::ItemLevList>
    {
        static void to_json(json& j, const ESM::ItemLevList& obj) { j = json{ { "name", "ESM::ItemLevList" } }; }

        static void from_json(const json& j, ESM::ItemLevList& obj)
        {
            // obj = ESM::ItemLevList();
        }
    };

    template <>
    struct adl_serializer<ESM::CreatureLevList>
    {
        static void to_json(json& j, const ESM::CreatureLevList& obj)
        {
            j = json{ { "name", "ESM::CreatureLevList" } };
        }

        static void from_json(const json& j, ESM::CreatureLevList& obj)
        {
            // obj = ESM::CreatureLevList();
        }
    };

    template <>
    struct adl_serializer<ESM::Light>
    {
        static void to_json(json& j, const ESM::Light& obj) { j = json{ { "name", "ESM::Light" } }; }

        static void from_json(const json& j, ESM::Light& obj)
        {
            // obj = ESM::Light();
        }
    };

    template <>
    struct adl_serializer<ESM::Lockpick>
    {
        static void to_json(json& j, const ESM::Lockpick& obj) { j = json{ { "name", "ESM::Lockpick" } }; }

        static void from_json(const json& j, ESM::Lockpick& obj)
        {
            // obj = ESM::Lockpick();
        }
    };

    template <>
    struct adl_serializer<ESM::LandTexture>
    {
        static void to_json(json& j, const ESM::LandTexture& obj) { j = json{ { "name", "ESM::LandTexture" } }; }

        static void from_json(const json& j, ESM::LandTexture& obj)
        {
            // obj = ESM::LandTexture();
        }
    };

    template <>
    struct adl_serializer<ESM::Miscellaneous>
    {
        static void to_json(json& j, const ESM::Miscellaneous& obj) { j = json{ { "name", "ESM::Miscellaneous" } }; }

        static void from_json(const json& j, ESM::Miscellaneous& obj)
        {
            // obj = ESM::Miscellaneous();
        }
    };

    template <>
    struct adl_serializer<ESM::MagicEffect>
    {
        static void to_json(json& j, const ESM::MagicEffect& obj) { j = json{ { "name", "ESM::MagicEffect" } }; }

        static void from_json(const json& j, ESM::MagicEffect& obj)
        {
            // obj = ESM::MagicEffect();
        }
    };

    template <>
    struct adl_serializer<ESM::NPC>
    {
        static void to_json(json& j, const ESM::NPC& obj) { j = json{ { "name", "ESM::NPC" } }; }

        static void from_json(const json& j, ESM::NPC& obj)
        {
            // obj = ESM::NPC();
        }
    };

    template <>
    struct adl_serializer<ESM::Pathgrid>
    {
        static void to_json(json& j, const ESM::Pathgrid& obj) { j = json{ { "name", "ESM::Pathgrid" } }; }

        static void from_json(const json& j, ESM::Pathgrid& obj)
        {
            // obj = ESM::Pathgrid();
        }
    };

    template <>
    struct adl_serializer<ESM::Probe>
    {
        static void to_json(json& j, const ESM::Probe& obj) { j = json{ { "name", "ESM::Probe" } }; }

        static void from_json(const json& j, ESM::Probe& obj)
        {
            // obj = ESM::Probe();
        }
    };

    template <>
    struct adl_serializer<ESM::Race>
    {
        static void to_json(json& j, const ESM::Race& obj) { j = json{ { "name", "ESM::Race" } }; }

        static void from_json(const json& j, ESM::Race& obj)
        {
            // obj = ESM::Race();
        }
    };

    template <>
    struct adl_serializer<ESM::Region>
    {
        static void to_json(json& j, const ESM::Region& obj) { j = json{ { "name", "ESM::Region" } }; }

        static void from_json(const json& j, ESM::Region& obj)
        {
            // obj = ESM::Region();
        }
    };

    template <>
    struct adl_serializer<ESM::Repair>
    {
        static void to_json(json& j, const ESM::Repair& obj) { j = json{ { "name", "ESM::Repair" } }; }

        static void from_json(const json& j, ESM::Repair& obj)
        {
            // obj = ESM::Repair();
        }
    };

    template <>
    struct adl_serializer<ESM::StartScript>
    {
        static void to_json(json& j, const ESM::StartScript& obj) { j = json{ { "name", "ESM::StartScript" } }; }

        static void from_json(const json& j, ESM::StartScript& obj)
        {
            // obj = ESM::StartScript();
        }
    };

    template <>
    struct adl_serializer<ESM::Script>
    {
        static void to_json(json& j, const ESM::Script& obj) { j = json{ { "name", "ESM::Script" } }; }

        static void from_json(const json& j, ESM::Script& obj)
        {
            // obj = ESM::Script();
        }
    };

    template <>
    struct adl_serializer<ESM::Skill>
    {
        static void to_json(json& j, const ESM::Skill& obj) { j = json{ { "name", "ESM::Skill" } }; }

        static void from_json(const json& j, ESM::Skill& obj)
        {
            // obj = ESM::Skill();
        }
    };

    template <>
    struct adl_serializer<ESM::SoundGenerator>
    {
        static void to_json(json& j, const ESM::SoundGenerator& obj) { j = json{ { "name", "ESM::SoundGenerator" } }; }

        static void from_json(const json& j, ESM::SoundGenerator& obj)
        {
            // obj = ESM::SoundGenerator();
        }
    };

    template <>
    struct adl_serializer<ESM::Sound>
    {
        static void to_json(json& j, const ESM::Sound& obj) { j = json{ { "name", "ESM::Sound" } }; }

        static void from_json(const json& j, ESM::Sound& obj)
        {
            // obj = ESM::Sound();
        }
    };

    template <>
    struct adl_serializer<ESM::Spell>
    {
        static void to_json(json& j, const ESM::Spell& obj)
        {
            j["name"] = obj.mName;
            j["type"] = obj.mData.mType;
            j["typeString"] = spellTypeLabel(obj.mData.mType);
            j["cost"] = obj.mData.mCost;
            j["flags"] = EsmTool::getSpellFlags(obj.mData.mFlags);

            j["effects"] = json::array();
            for (const auto& effect : obj.mEffects.mList)
            {
                json e;
                e["effectId"] = effect.mData.mEffectID;
                e["effectName"] = magicEffectLabel(effect.mData.mEffectID);
                if (effect.mData.mAttribute != -1)
                {
                    e["attributeId"] = effect.mData.mAttribute;
                    e["attributeName"] = attributeLabel(effect.mData.mAttribute);
                }
                if (effect.mData.mSkill != -1)
                {
                    e["skillId"] = effect.mData.mSkill;
                    e["skillName"] = skillLabel(effect.mData.mSkill);
                }
                e["range"] = effect.mData.mRange;
                e["rangeLabel"] = rangeTypeLabel(effect.mData.mRange);
                e["area"] = effect.mData.mArea;
                e["duration"] = effect.mData.mDuration;
                e["magnitudeMin"] = effect.mData.mMagnMin;
                e["magnitudeMax"] = effect.mData.mMagnMax;
                j["effects"].push_back(e);
            }
        }

        static void from_json(const json& j, ESM::Spell& obj)
        {
            // obj = ESM::Spell();
        }
    };

    template <>
    struct adl_serializer<ESM::Static>
    {
        static void to_json(json& j, const ESM::Static& obj)
        {
            j["id"] = obj.mId.getRefIdString();
            j["model"] = obj.mModel;
        }

        static void from_json(const json& j, ESM::Static& obj)
        {
            // obj = ESM::Static();
        }
    };

    template <>
    struct adl_serializer<ESM::Weapon>
    {
        static void to_json(json& j, const ESM::Weapon& obj) { j = json{ { "name", "ESM::Weapon" } }; }

        static void from_json(const json& j, ESM::Weapon& obj)
        {
            // obj = ESM::Weapon();
        }
    };

    template <>
    struct adl_serializer<EsmTool::CellState>
    {
        static void to_json(json& j, const EsmTool::CellState& obj) { j = json{ { "name", "ESM::CellState" } }; }

        static void from_json(const json& j, EsmTool::CellState& obj)
        {
            // obj = ESM::CellState();
        }
    };
}

#endif
