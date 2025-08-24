#include "weatherbindings.hpp"

#include <type_traits>

#include <osg/Vec4f>

#include <components/esm3/loadregn.hpp>
#include <components/lua/util.hpp>
#include <components/misc/color.hpp>
#include <components/misc/finitevalues.hpp>
#include <components/misc/resourcehelpers.hpp>
#include <components/resource/resourcesystem.hpp>

#include "../mwbase/environment.hpp"
#include "../mwbase/world.hpp"
#include "../mwworld/cellstore.hpp"
#include "../mwworld/esmstore.hpp"
#include "../mwworld/scene.hpp"
#include "../mwworld/weather.hpp"

#include "context.hpp"
#include "object.hpp"

namespace
{
    class WeatherStore
    {
    public:
        const MWWorld::Weather* get(size_t index) const
        {
            return MWBase::Environment::get().getWorld()->getWeather(index);
        }
        const MWWorld::Weather* get(const ESM::RefId& id) const
        {
            return MWBase::Environment::get().getWorld()->getWeather(id);
        }
        size_t size() const { return MWBase::Environment::get().getWorld()->getAllWeather().size(); }
    };

    template <class Cell>
    bool hasWeather(const Cell& cell, bool requireExterior)
    {
        if (requireExterior && !cell.mStore->isQuasiExterior() && !cell.mStore->isExterior())
            return false;
        return MWBase::Environment::get().getWorldScene()->isCellActive(*cell.mStore);
    }

    template <class Getter>
    auto overloadForActiveCell(Getter&& getter, bool requireExterior = true)
    {
        using Result = std::invoke_result_t<Getter>;
        return sol::overload(
            [=](const MWLua::GCell& cell) -> Result {
                if (!hasWeather(cell, requireExterior))
                    return Result{};
                return getter();
            },
            [=](const MWLua::LCell& cell) -> Result {
                if (!hasWeather(cell, requireExterior))
                    return Result{};
                return getter();
            });
    }

    template <class T>
    using WeatherGetter = T (MWBase::World::*)() const;

    template <class T>
    auto overloadWeatherGetter(WeatherGetter<T> getter)
    {
        return overloadForActiveCell([=]() -> std::optional<T> {
            const MWBase::World& world = *MWBase::Environment::get().getWorld();
            return (world.*getter)();
        });
    }
}

namespace MWLua
{
    sol::table initCoreWeatherBindings(const Context& context)
    {
        using Misc::FiniteFloat;
        using Misc::FiniteVec3f;

        sol::state_view lua = context.sol();
        sol::table api(lua, sol::create);

        auto vfs = MWBase::Environment::get().getResourceSystem()->getVFS();
        auto weatherT = lua.new_usertype<MWWorld::Weather>("Weather");
        weatherT[sol::meta_function::to_string]
            = [](const MWWorld::Weather& w) -> std::string { return "Weather[" + w.mName + "]"; };
        weatherT["name"]
            = sol::readonly_property([](const MWWorld::Weather& w) -> std::string_view { return w.mName; });
        weatherT["scriptId"] = sol::readonly_property([](const MWWorld::Weather& w) { return w.mScriptId; });
        weatherT["recordId"] = sol::readonly_property([](const MWWorld::Weather& w) { return w.mId.serializeText(); });
        weatherT["thunderSoundID"] = sol::readonly_property([lua](const MWWorld::Weather& w) {
            sol::table result(lua, sol::create);
            for (const auto& soundId : w.mThunderSoundID)
                result.add(soundId.serializeText());
            return result;
        });

        weatherT["windSpeed"] = sol::property([](const MWWorld::Weather& w) { return w.mWindSpeed; },
            [](MWWorld::Weather& w, const FiniteFloat windSpeed) { w.mWindSpeed = windSpeed; });
        weatherT["cloudSpeed"] = sol::property([](const MWWorld::Weather& w) { return w.mCloudSpeed; },
            [](MWWorld::Weather& w, const FiniteFloat cloudSpeed) { w.mCloudSpeed = cloudSpeed; });
        weatherT["cloudTexture"] = sol::property(
            [vfs](
                const MWWorld::Weather& w) { return Misc::ResourceHelpers::correctTexturePath(w.mCloudTexture, vfs); },
            [](MWWorld::Weather& w, std::string_view cloudTexture) { w.mCloudTexture = cloudTexture; });
        weatherT["cloudsMaximumPercent"]
            = sol::property([](const MWWorld::Weather& w) { return w.mCloudsMaximumPercent; },
                [](MWWorld::Weather& w, const FiniteFloat cloudsMaximumPercent) {
                    w.mCloudsMaximumPercent = cloudsMaximumPercent;
                });
        weatherT["isStorm"] = sol::property([](const MWWorld::Weather& w) { return w.mIsStorm; },
            [](MWWorld::Weather& w, bool isStorm) { w.mIsStorm = isStorm; });
        weatherT["stormDirection"] = sol::property([](const MWWorld::Weather& w) { return w.mStormDirection; },
            [](MWWorld::Weather& w, const FiniteVec3f& stormDirection) { w.mStormDirection = stormDirection; });
        weatherT["glareView"] = sol::property([](const MWWorld::Weather& w) { return w.mGlareView; },
            [](MWWorld::Weather& w, const FiniteFloat glareView) { w.mGlareView = glareView; });
        weatherT["rainSpeed"] = sol::property([](const MWWorld::Weather& w) { return w.mRainSpeed; },
            [](MWWorld::Weather& w, const FiniteFloat rainSpeed) { w.mRainSpeed = rainSpeed; });
        weatherT["rainEntranceSpeed"] = sol::property([](const MWWorld::Weather& w) { return w.mRainEntranceSpeed; },
            [](MWWorld::Weather& w, const FiniteFloat rainEntranceSpeed) { w.mRainEntranceSpeed = rainEntranceSpeed; });
        weatherT["rainEffect"] = sol::property(
            [](const MWWorld::Weather& w) -> sol::optional<std::string> {
                if (w.mRainEffect.empty())
                    return sol::nullopt;
                return w.mRainEffect;
            },
            [](MWWorld::Weather& w, sol::optional<std::string_view> rainEffect) {
                w.mRainEffect = rainEffect.value_or("");
            });
        weatherT["rainMaxRaindrops"] = sol::property([](const MWWorld::Weather& w) { return w.mRainMaxRaindrops; },
            [](MWWorld::Weather& w, const FiniteFloat rainMaxRaindrops) { w.mRainMaxRaindrops = rainMaxRaindrops; });
        weatherT["rainDiameter"] = sol::property([](const MWWorld::Weather& w) { return w.mRainDiameter; },
            [](MWWorld::Weather& w, const FiniteFloat rainDiameter) { w.mRainDiameter = rainDiameter; });
        weatherT["rainThreshold"] = sol::property([](const MWWorld::Weather& w) { return w.mRainThreshold; },
            [](MWWorld::Weather& w, const FiniteFloat rainThreshold) { w.mRainThreshold = rainThreshold; });
        weatherT["rainMaxHeight"] = sol::property([](const MWWorld::Weather& w) { return w.mRainMaxHeight; },
            [](MWWorld::Weather& w, const FiniteFloat rainMaxHeight) { w.mRainMaxHeight = rainMaxHeight; });
        weatherT["rainMinHeight"] = sol::property([](const MWWorld::Weather& w) { return w.mRainMinHeight; },
            [](MWWorld::Weather& w, const FiniteFloat rainMinHeight) { w.mRainMinHeight = rainMinHeight; });
        weatherT["rainLoopSoundID"]
            = sol::property([](const MWWorld::Weather& w) { return LuaUtil::serializeRefId(w.mRainLoopSoundID); },
                [](MWWorld::Weather& w, sol::optional<std::string_view> rainLoopSoundID) {
                    w.mRainLoopSoundID = ESM::RefId::deserializeText(rainLoopSoundID.value_or(""));
                });
        weatherT["sunDiscSunsetColor"]
            = sol::property([](const MWWorld::Weather& w) { return Misc::Color::fromVec(w.mSunDiscSunsetColor); },
                [](MWWorld::Weather& w, const Misc::Color& sunDiscSunetColor) {
                    w.mSunDiscSunsetColor = sunDiscSunetColor.toVec();
                });
        weatherT["ambientLoopSoundID"]
            = sol::property([](const MWWorld::Weather& w) { return LuaUtil::serializeRefId(w.mAmbientLoopSoundID); },
                [](MWWorld::Weather& w, sol::optional<std::string_view> ambientLoopSoundId) {
                    w.mAmbientLoopSoundID = ESM::RefId::deserializeText(ambientLoopSoundId.value_or(""));
                });
        weatherT["ambientColor"] = sol::property(
            [lua](const MWWorld::Weather& w) {
                sol::table result(lua, sol::create);
                result["sunrise"] = Misc::Color::fromVec(w.mAmbientColor.getSunriseValue());
                result["day"] = Misc::Color::fromVec(w.mAmbientColor.getDayValue());
                result["sunset"] = Misc::Color::fromVec(w.mAmbientColor.getSunsetValue());
                result["night"] = Misc::Color::fromVec(w.mAmbientColor.getNightValue());
                return result;
            },
            [](MWWorld::Weather& w, const sol::table& values) {
                const Misc::Color sunrise = values.get<Misc::Color>("sunrise");
                const Misc::Color day = values.get<Misc::Color>("day");
                const Misc::Color sunset = values.get<Misc::Color>("sunset");
                const Misc::Color night = values.get<Misc::Color>("night");

                w.mAmbientColor.setSunriseValue(sunrise.toVec());
                w.mAmbientColor.setDayValue(day.toVec());
                w.mAmbientColor.setSunsetValue(sunset.toVec());
                w.mAmbientColor.setNightValue(night.toVec());
            });
        weatherT["fogColor"] = sol::property(
            [lua](const MWWorld::Weather& w) {
                sol::table result(lua, sol::create);
                result["sunrise"] = Misc::Color::fromVec(w.mFogColor.getSunriseValue());
                result["day"] = Misc::Color::fromVec(w.mFogColor.getDayValue());
                result["sunset"] = Misc::Color::fromVec(w.mFogColor.getSunsetValue());
                result["night"] = Misc::Color::fromVec(w.mFogColor.getNightValue());
                return result;
            },
            [](MWWorld::Weather& w, const sol::table& values) {
                const Misc::Color sunrise = values.get<Misc::Color>("sunrise");
                const Misc::Color day = values.get<Misc::Color>("day");
                const Misc::Color sunset = values.get<Misc::Color>("sunset");
                const Misc::Color night = values.get<Misc::Color>("night");

                w.mFogColor.setSunriseValue(sunrise.toVec());
                w.mFogColor.setDayValue(day.toVec());
                w.mFogColor.setSunsetValue(sunset.toVec());
                w.mFogColor.setNightValue(night.toVec());
            });
        weatherT["skyColor"] = sol::property(
            [lua](const MWWorld::Weather& w) {
                sol::table result(lua, sol::create);
                result["sunrise"] = Misc::Color::fromVec(w.mSkyColor.getSunriseValue());
                result["day"] = Misc::Color::fromVec(w.mSkyColor.getDayValue());
                result["sunset"] = Misc::Color::fromVec(w.mSkyColor.getSunsetValue());
                result["night"] = Misc::Color::fromVec(w.mSkyColor.getNightValue());
                return result;
            },
            [](MWWorld::Weather& w, const sol::table& values) {
                const Misc::Color sunrise = values.get<Misc::Color>("sunrise");
                const Misc::Color day = values.get<Misc::Color>("day");
                const Misc::Color sunset = values.get<Misc::Color>("sunset");
                const Misc::Color night = values.get<Misc::Color>("night");

                w.mSkyColor.setSunriseValue(sunrise.toVec());
                w.mSkyColor.setDayValue(day.toVec());
                w.mSkyColor.setSunsetValue(sunset.toVec());
                w.mSkyColor.setNightValue(night.toVec());
            });

        weatherT["sunColor"] = sol::property(
            [lua](const MWWorld::Weather& w) {
                sol::table result(lua, sol::create);
                result["sunrise"] = Misc::Color::fromVec(w.mSunColor.getSunriseValue());
                result["day"] = Misc::Color::fromVec(w.mSunColor.getDayValue());
                result["sunset"] = Misc::Color::fromVec(w.mSunColor.getSunsetValue());
                result["night"] = Misc::Color::fromVec(w.mSunColor.getNightValue());
                return result;
            },
            [](MWWorld::Weather& w, const sol::table& values) {
                const Misc::Color sunrise = values.get<Misc::Color>("sunrise");
                const Misc::Color day = values.get<Misc::Color>("day");
                const Misc::Color sunset = values.get<Misc::Color>("sunset");
                const Misc::Color night = values.get<Misc::Color>("night");

                w.mSunColor.setSunriseValue(sunrise.toVec());
                w.mSunColor.setDayValue(day.toVec());
                w.mSunColor.setSunsetValue(sunset.toVec());
                w.mSunColor.setNightValue(night.toVec());
            });
        weatherT["landFogDepth"] = sol::property(
            [lua](const MWWorld::Weather& w) {
                sol::table result(lua, sol::create);
                result["sunrise"] = w.mLandFogDepth.getSunriseValue();
                result["day"] = w.mLandFogDepth.getDayValue();
                result["sunset"] = w.mLandFogDepth.getSunsetValue();
                result["night"] = w.mLandFogDepth.getNightValue();
                return result;
            },
            [](MWWorld::Weather& w, const sol::table& values) {
                const float sunrise = values.get<FiniteFloat>("sunrise");
                const float day = values.get<FiniteFloat>("day");
                const float sunset = values.get<FiniteFloat>("sunset");
                const float night = values.get<FiniteFloat>("night");

                w.mLandFogDepth.setSunriseValue(sunrise);
                w.mLandFogDepth.setDayValue(day);
                w.mLandFogDepth.setSunsetValue(sunset);
                w.mLandFogDepth.setNightValue(night);
            });
        weatherT["particleEffect"] = sol::property(
            [](const MWWorld::Weather& w) -> sol::optional<std::string> {
                if (w.mParticleEffect.empty())
                    return sol::nullopt;
                return w.mParticleEffect;
            },
            [](MWWorld::Weather& w, sol::optional<std::string_view> particleEffect) {
                w.mParticleEffect = particleEffect.value_or("");
            });
        weatherT["distantLandFogFactor"] = sol::property([](const MWWorld::Weather& w) { return w.mDL.FogFactor; },
            [](MWWorld::Weather& w, const FiniteFloat fogFactor) { w.mDL.FogFactor = fogFactor; });
        weatherT["distantLandFogOffset"] = sol::property([](const MWWorld::Weather& w) { return w.mDL.FogOffset; },
            [](MWWorld::Weather& w, const FiniteFloat fogOffset) { w.mDL.FogOffset = fogOffset; });

        api["changeWeather"] = [](std::string_view regionId, const MWWorld::Weather& weather) {
            ESM::RefId region = ESM::RefId::deserializeText(regionId);
            MWBase::Environment::get().getESMStore()->get<ESM::Region>().find(region);
            MWBase::Environment::get().getWorld()->changeWeather(region, weather.mId);
        };

        sol::usertype<WeatherStore> storeT = lua.new_usertype<WeatherStore>("WeatherWorldStore");
        storeT[sol::meta_function::to_string]
            = [](const WeatherStore& store) { return "{" + std::to_string(store.size()) + " Weather records}"; };
        storeT[sol::meta_function::length] = [](const WeatherStore& store) { return store.size(); };
        storeT[sol::meta_function::index] = sol::overload(
            [](const WeatherStore& store, size_t index) -> const MWWorld::Weather* {
                return store.get(LuaUtil::fromLuaIndex(index));
            },
            [](const WeatherStore& store, std::string_view id) -> const MWWorld::Weather* {
                return store.get(ESM::RefId::deserializeText(id));
            });
        storeT[sol::meta_function::ipairs] = lua["ipairsForArray"].template get<sol::function>();
        storeT[sol::meta_function::pairs] = lua["ipairsForArray"].template get<sol::function>();

        // Provide access to the store.
        api["records"] = WeatherStore{};

        api["getCurrent"] = overloadForActiveCell(
            []() -> const MWWorld::Weather* { return &MWBase::Environment::get().getWorld()->getCurrentWeather(); });
        api["getNext"] = overloadForActiveCell(
            []() -> const MWWorld::Weather* { return MWBase::Environment::get().getWorld()->getNextWeather(); });
        api["getTransition"] = overloadWeatherGetter(&MWBase::World::getWeatherTransition);
        api["getCurrentSunLightDirection"] = overloadForActiveCell(
            []() -> std::optional<osg::Vec4f> {
                osg::Vec4f sunPos = MWBase::Environment::get().getWorld()->getSunLightPosition();
                // normalize to get the direction towards the sun
                sunPos.normalize();

                // and invert it to get the direction of the sun light
                return -sunPos;
            },
            false);
        api["getCurrentSunVisibility"] = overloadWeatherGetter(&MWBase::World::getSunVisibility);
        api["getCurrentSunPercentage"] = overloadWeatherGetter(&MWBase::World::getSunPercentage);
        api["getCurrentWindSpeed"] = overloadWeatherGetter(&MWBase::World::getWindSpeed);
        api["getCurrentStormDirection"] = overloadWeatherGetter(&MWBase::World::getStormDirection);

        return LuaUtil::makeReadOnly(api);
    }
}
