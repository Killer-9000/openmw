#include "switchnode.hpp"

#include <sstream>

namespace LuaSceneGraph
{
    std::string SwitchNode::toString() const
    {
        std::ostringstream ss;
        ss << "SwitchNode { ";

        ss << " name=" << mName << " ";

        ss << " num_children=" << mChildren.size() << " ";

        ss << " active_index" << mActiveIndex << " ";

        ss << " }";

        return ss.str();
    }
}