#include "node.hpp"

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