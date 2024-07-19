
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

    struct Node : std::enable_shared_from_this<Node>
    {
        std::string mName;
        std::shared_ptr<Node> mParent = nullptr;

        virtual ~Node() = default;

        virtual NodeType getType() const { return NodeType::Node; }
        virtual std::string toString() const;
        virtual osg::ref_ptr<osg::Node> getInternalNode() { return nullptr; }

        template <class T>
        std::shared_ptr<T> getShared()
        {
            return std::dynamic_pointer_cast<T>(shared_from_this());
        }
    };
}

#endif // OPENMW_LUASCENEGRAPH_NODE
