
#ifndef OPENMW_LUASCENEGRAPH_MESH
#define OPENMW_LUASCENEGRAPH_MESH

#include <osg/Group>

#include "node.hpp"

#include <components/lua/utilpackage.hpp>
#include <components/sceneutil/positionattitudetransform.hpp>

namespace LuaSceneGraph
{
    struct Mesh : Node, std::enable_shared_from_this<Mesh>
    {
        // True if the mesh is constructed from a live game object
        bool mLiveRef = false;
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

        static std::shared_ptr<Mesh> fromTemplate(SceneUtil::PositionAttitudeTransform* node);
        static std::shared_ptr<Mesh> fromTemplate(osg::Group* group);
    };
}

#endif // OPENMW_LUASCENEGRAPH_MESH
