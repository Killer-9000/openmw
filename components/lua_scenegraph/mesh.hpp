
#ifndef OPENMW_LUASCENEGRAPH_MESH
#define OPENMW_LUASCENEGRAPH_MESH

#include "node.hpp"

#include <components/lua/utilpackage.hpp>
#include <components/sceneutil/positionattitudetransform.hpp>

namespace LuaSceneGraph
{
    struct Mesh : Node, std::enable_shared_from_this<Mesh>
    {
        std::string mPath;

        osg::Vec3f mScale;
        osg::Vec3f mPosition;
        LuaUtil::TransformQ mTransform;

        osg::ref_ptr<osg::Referenced> mAnimHolder = nullptr;
        osg::ref_ptr<SceneUtil::PositionAttitudeTransform> mRoot = new SceneUtil::PositionAttitudeTransform;

        std::vector<std::shared_ptr<Node>> mSockets;

        Mesh();
        ~Mesh();

        NodeType getType() const override { return NodeType::Mesh; }
        std::string toString() const override;
        osg::ref_ptr<osg::Node> getInternalNode() override { return mRoot; }

        std::shared_ptr<Mesh> getSharedFromThis() { return shared_from_this(); }

        static std::shared_ptr<Mesh> fromTemplate(const osg::ref_ptr<SceneUtil::PositionAttitudeTransform>& node);
    };
}

#endif // OPENMW_LUASCENEGRAPH_MESH
