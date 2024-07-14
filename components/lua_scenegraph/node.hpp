
#ifndef OPENMW_LUASCENEGRAPH_NODE
#define OPENMW_LUASCENEGRAPH_NODE

#include <memory>

#include <osg/Node>

namespace LuaSceneGraph
{
    enum class NodeType
    {
        Node,
        Mesh,
        Group,
        Light,
        SwitchNode,
    };

    struct Node
    {
        std::string mName;
        std::shared_ptr<Node> mParent = nullptr;

        virtual ~Node() = default;

        virtual NodeType getType() const { return NodeType::Node; }
        virtual std::string toString() const;
        virtual osg::ref_ptr<osg::Node> getInternalNode() { return nullptr; }
    };
}

#endif // OPENMW_LUASCENEGRAPH_NODE
