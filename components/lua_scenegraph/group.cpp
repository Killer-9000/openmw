#include "group.hpp"

#include <sstream>

namespace LuaSceneGraph
{
    std::string Group::toString() const
    {
        std::ostringstream ss;
        ss << "Group { ";

        ss << " name=" << mName << " ";

        ss << " num_children=" << mChildren.size() << " ";

        ss << " position="
           << "(" << mPosition.x() << ", " << mPosition.y() << ", " << mPosition.z()
           << ")"
              " }";

        ss << " scale="
           << "(" << mScale.x() << ", " << mScale.y() << ", " << mScale.z() << ")";

        ss << " }";

        return ss.str();
    }
}