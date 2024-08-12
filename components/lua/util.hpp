#ifndef COMPONENTS_LUA_UTIL_H
#define COMPONENTS_LUA_UTIL_H

#include <cstdint>
#include <sstream>
#include <string>

#include <sol/sol.hpp>

#include <components/esm/refid.hpp>

namespace LuaUtil
{
    // Lua arrays index from 1
    constexpr inline std::int64_t fromLuaIndex(std::int64_t i)
    {
        return i - 1;
    }

    constexpr inline std::int64_t toLuaIndex(std::int64_t i)
    {
        return i + 1;
    }

    inline sol::optional<std::string> serializeRefId(ESM::RefId id)
    {
        if (id.empty())
            return sol::nullopt;
        return id.serializeText();
    }

    template <class TVec>
    inline std::string vecToString(const TVec& v)
    {
        std::stringstream ss;
        ss << std::setprecision(std::numeric_limits<typename TVec::value_type>::max_exponent10);
        ss << "(" << v[0];
        for (int i = 1; i < TVec::num_components; ++i)
            ss << ", " << v[i];
        ss << ")";
        return ss.str();
    }
}

#endif
