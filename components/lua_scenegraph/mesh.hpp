
#ifndef OPENMW_LUASCENEGRAPH_MESH
#define OPENMW_LUASCENEGRAPH_MESH

#include <osg/Group>

#include "node.hpp"

#include <components/lua/utilpackage.hpp>
#include <components/sceneutil/positionattitudetransform.hpp>

namespace LuaSceneGraph
{
    struct Mesh : Node
    {
        std::string mPath;

        osg::Vec3f mScale;
        osg::Vec3f mPosition;
        LuaUtil::TransformQ mTransform;

        osg::ref_ptr<SceneUtil::PositionAttitudeTransform> mRoot = new SceneUtil::PositionAttitudeTransform;
        osg::ref_ptr<osg::Referenced> mAnimHolder = nullptr;
        osg::ref_ptr<osg::Referenced> mPtrHolder = nullptr;
        osg::ref_ptr<const osg::Node> mTemplateRoot = nullptr;

        std::vector<std::shared_ptr<Node>> mSockets;

        Mesh();
        ~Mesh();

        void assignSockets();

        NodeType getType() const override { return NodeType::Mesh; }
        std::string toString() const override;
        osg::ref_ptr<osg::Node> getInternalNode() override { return mRoot; }

        static void fromTemplate(const std::shared_ptr<Mesh>& mesh, SceneUtil::PositionAttitudeTransform* node);
        static std::shared_ptr<Mesh> fromTemplate(SceneUtil::PositionAttitudeTransform* node);
        static std::shared_ptr<Mesh> fromTemplate(osg::Group* group);
    };
}

#endif // OPENMW_LUASCENEGRAPH_MESH
