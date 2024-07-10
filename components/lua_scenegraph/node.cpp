#include "node.hpp"

#include <sstream>

namespace LuaSceneGraph
{
    std::string Node::toString() const
    {
        std::ostringstream ss;
        ss << "Node { ";

        ss << " name=" << mName << " ";

        ss << " }";

        return ss.str();
    }
}