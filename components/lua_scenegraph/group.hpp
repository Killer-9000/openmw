
#ifndef OPENMW_LUASCENEGRAPH_GROUP
#define OPENMW_LUASCENEGRAPH_GROUP

#include "node.hpp"

#include <components/lua/utilpackage.hpp>
#include <components/sceneutil/positionattitudetransform.hpp>

namespace LuaSceneGraph
{
    struct Group : Node, std::enable_shared_from_this<Group>
    {
        osg::Vec3f mPosition;
        osg::Vec3f mScale;
        LuaUtil::TransformQ mTransform;

        osg::ref_ptr<SceneUtil::PositionAttitudeTransform> mRoot = new SceneUtil::PositionAttitudeTransform;

        std::vector<std::shared_ptr<Node>> mChildren;

        NodeType getType() const override { return NodeType::Group; }
        std::string toString() const override;
        osg::ref_ptr<osg::Node> getInternalNode() override { return mRoot; }

        std::shared_ptr<Group> getSharedFromThis() { return shared_from_this(); }
    };
}

#endif // OPENMW_LUASCENEGRAPH_GROUP
