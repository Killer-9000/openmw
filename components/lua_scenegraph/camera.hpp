
#ifndef OPENMW_LUASCENEGRAPH_CAMERA
#define OPENMW_LUASCENEGRAPH_CAMERA

#include <memory>

#include <osg/Camera>
#include <osg/LightSource>

#include <components/sceneutil/statesetupdater.hpp>

#include "texture.hpp"

namespace SceneUtil
{
    class LightManager;
    class DrawOnceCallback;
}

namespace Resource
{
    class ResourceSystem;
}

namespace LuaSceneGraph
{
    struct Light;
    struct Group;
    struct Camera;

    struct StateUpdater : public SceneUtil::StateSetUpdater
    {
    public:
        StateUpdater(Camera& camera);

        void setDefaults(osg::StateSet* stateset) override;
        void apply(osg::StateSet* stateset, osg::NodeVisitor* nv) override;

        osg::Matrixf mProjectionMatrix;
        osg::Vec2f mScreenRes;
        osg::Vec4f mAmbientColor;
        float mNear;
        float mFar;

        Camera& mCamera;
    };

    struct Camera : std::enable_shared_from_this<Camera>
    {
        Camera(Resource::ResourceSystem* resourceSystem, const osg::ref_ptr<osg::Group>& rootNode, int lightingMask);
        ~Camera();

        std::shared_ptr<Camera> getSharedFromThis() { return shared_from_this(); }

        void updateProjectionMatrix() const;

        float mFovDegrees = 90;
        float mNear = 1;
        float mFar = 1000;
        int mClearMask = GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT;
        osg::Vec2f mResolution;
        osg::Vec4f mClearColor;
        osg::Vec4f mAmbientColor;
        osg::Matrixf mViewMatrix;
        osg::ref_ptr<osg::Camera> mCamera = new osg::Camera;
        osg::ref_ptr<StateUpdater> mStateUpdater;
        osg::ref_ptr<osg::LightSource> mLightSource;

        std::shared_ptr<Light> mSun = std::make_shared<Light>();
        std::shared_ptr<Group> mRoot = std::make_shared<Group>();

        Texture2D mTexture;
        osg::ref_ptr<osg::Texture2D> mDepth;

        osg::ref_ptr<SceneUtil::LightManager> mLightManager;
        osg::ref_ptr<osg::Group> mRootNode;
        osg::ref_ptr<SceneUtil::DrawOnceCallback> mDrawOnceCallback;
    };
}

#endif // OPENMW_LUASCENEGRAPH_CAMERA
