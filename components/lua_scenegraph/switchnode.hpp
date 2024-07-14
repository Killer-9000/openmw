
#ifndef OPENMW_LUASCENEGRAPH_SWITCHNODE
#define OPENMW_LUASCENEGRAPH_SWITCHNODE

#include <osg/Switch>

#include "node.hpp"

namespace LuaSceneGraph
{
    struct SwitchNode : Node, std::enable_shared_from_this<SwitchNode>
    {
        int mActiveIndex = 0;
        std::vector<std::shared_ptr<Node>> mChildren;
        osg::ref_ptr<osg::Switch> mSwitch = new osg::Switch;

        NodeType getType() const override { return NodeType::SwitchNode; }
        std::string toString() const override;
        osg::ref_ptr<osg::Node> getInternalNode() override { return mSwitch; }

        std::shared_ptr<SwitchNode> getSharedFromThis() { return shared_from_this(); }
    };
}

#endif // OPENMW_LUASCENEGRAPH_SWITCHNODE
