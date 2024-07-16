#include "node.hpp"

#include <sstream>

namespace LuaSceneGraph
{
    std::string Node::toString() const
    {
        std::ostringstream ss;
        ss << "Node { ";

        if (!mName.empty())
            ss << " name='" << mName << "' ";

        ss << " }";

        return ss.str();
    }
}