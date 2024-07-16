#include "group.hpp"

#include <sstream>

#include <components/lua/util.hpp>

namespace LuaSceneGraph
{
    std::string Group::toString() const
    {
        std::ostringstream ss;
        ss << "Group { ";

        if (!mName.empty())
            ss << " name='" << mName << "' ";

        ss << " num_children=" << mChildren.size() << " ";

        ss << " position=" << LuaUtil::vecToString(mPosition);

        ss << " transform=" << mTransform.toString();

        ss << " scale=" << LuaUtil::vecToString(mScale);

        ss << " }";

        return ss.str();
    }
}