#include "camera.hpp"

#include <osg/Fog>
#include <osg/LightModel>
#include <osg/LightSource>

#include <components/resource/resourcesystem.hpp>
#include <components/resource/scenemanager.hpp>
#include <components/sceneutil/depth.hpp>
#include <components/sceneutil/drawoncecallback.hpp>
#include <components/sceneutil/lightmanager.hpp>
#include <components/sceneutil/shadow.hpp>
#include <components/settings/values.hpp>

#include "group.hpp"
#include "light.hpp"
#include "node.hpp"

namespace LuaSceneGraph
{
    StateUpdater::StateUpdater(Camera& camera)
        : mCamera(camera)
    {
    }

    void StateUpdater::setDefaults(osg::StateSet* stateset)
    {
        stateset->addUniform(new osg::Uniform("projectionMatrix", mProjectionMatrix));
        stateset->addUniform(new osg::Uniform("screenRes", mScreenRes));
        stateset->addUniform(new osg::Uniform("near", mNear));
        stateset->addUniform(new osg::Uniform("far", mFar));
        stateset->addUniform(new osg::Uniform("skyBlendingStart", mFar));
        stateset->addUniform(new osg::Uniform("emissiveMult", 1.f));
        stateset->addUniform(new osg::Uniform("specStrength", 1.f));

        stateset->setMode(GL_CULL_FACE, osg::StateAttribute::ON);
        stateset->setMode(GL_LIGHTING, osg::StateAttribute::ON);
        stateset->setMode(GL_NORMALIZE, osg::StateAttribute::ON);

        osg::ref_ptr<osg::Fog> fog = new osg::Fog;
        fog->setMode(osg::Fog::LINEAR);
        stateset->setAttributeAndModes(fog, osg::StateAttribute::ON);

        osg::ref_ptr<osg::LightModel> lightModel = new osg::LightModel;
        stateset->setAttribute(lightModel, osg::StateAttribute::ON);

        SceneUtil::ShadowManager::instance().disableShadowsForStateSet(*stateset);
    }

    void StateUpdater::apply(osg::StateSet* stateset, osg::NodeVisitor* nv)
    {
        stateset->getUniform("projectionMatrix")->set(mProjectionMatrix);
        stateset->getUniform("screenRes")->set(mScreenRes);
        stateset->getUniform("near")->set(mNear);
        stateset->getUniform("far")->set(mFar);

        osg::Fog* fog = static_cast<osg::Fog*>(stateset->getAttribute(osg::StateAttribute::FOG));
        fog->setStart(mFar);
        fog->setEnd(mFar);

        osg::LightModel* lightModel
            = static_cast<osg::LightModel*>(stateset->getAttribute(osg::StateAttribute::LIGHTMODEL));
        lightModel->setAmbientIntensity(mAmbientColor);
    }

    Camera::Camera(Resource::ResourceSystem* resourceSystem, const osg::ref_ptr<osg::Group>& rootNode, int lightingMask)
        : mRootNode(rootNode)
    {
        mLightManager = new SceneUtil::LightManager(SceneUtil::LightSettings{
            .mLightingMethod = resourceSystem->getSceneManager()->getLightingMethod(),
            .mMaxLights = Settings::shaders().mMaxLights,
            .mMaximumLightDistance = Settings::shaders().mMaximumLightDistance,
            .mLightFadeStart = Settings::shaders().mLightFadeStart,
            .mLightBoundsMultiplier = Settings::shaders().mLightBoundsMultiplier,
        });

        mLightManager->setStartLight(1);

        mCamera->setName("RTTCamera");

        mCamera->setReferenceFrame(osg::Camera::ABSOLUTE_RF);
        mCamera->setRenderTargetImplementation(osg::Camera::FRAME_BUFFER_OBJECT);
        mCamera->setRenderOrder(osg::Camera::PRE_RENDER);
        mCamera->setComputeNearFarMode(osg::Camera::DO_NOT_COMPUTE_NEAR_FAR);
        SceneUtil::setCameraClearDepth(mCamera);

        mStateUpdater = new StateUpdater(*this);

        mSun->mLight->setConstantAttenuation(1.f);
        mSun->mLight->setLinearAttenuation(0.f);
        mSun->mLight->setQuadraticAttenuation(0.f);
        mSun->mLight->setLightNum(0);

        mLightSource = new osg::LightSource;
        mLightSource->setNodeMask(lightingMask);
        mLightSource->setLight(mSun->mLight);

        mLightManager->setSunlight(mSun->mLight);
        mLightManager->addCullCallback(mStateUpdater);
        mLightManager->addChild(mLightSource);
        mLightManager->addChild(mRoot->mRoot);
        mLightManager->setLightingMask(lightingMask);

        mTexture.mTexture = new osg::Texture2D;
        mTexture.mTexture->setSourceFormat(GL_RGBA);
        mTexture.mTexture->setSourceType(GL_UNSIGNED_BYTE);
        mTexture.mTexture->setInternalFormat(GL_RGBA);
        mTexture.mTexture->setFilter(osg::Texture2D::MIN_FILTER, osg::Texture::LINEAR);
        mTexture.mTexture->setFilter(osg::Texture2D::MAG_FILTER, osg::Texture::LINEAR);
        mTexture.mTexture->setWrap(osg::Texture::WRAP_S, osg::Texture::CLAMP_TO_EDGE);
        mTexture.mTexture->setWrap(osg::Texture::WRAP_T, osg::Texture::CLAMP_TO_EDGE);
        mTexture.mTexture->setResizeNonPowerOfTwoHint(false);

        mCamera->attach(osg::Camera::COLOR_BUFFER0, mTexture.mTexture);

        mDrawOnceCallback = new SceneUtil::DrawOnceCallback(mLightManager);
        mCamera->addUpdateCallback(mDrawOnceCallback);

        mDepth = new osg::Texture2D;
        mDepth->setInternalFormat(GL_DEPTH24_STENCIL8);
        mDepth->setSourceFormat(GL_DEPTH_COMPONENT);
        mDepth->setSourceType(GL_UNSIGNED_INT);
        mDepth->setWrap(osg::Texture::WRAP_S, osg::Texture::CLAMP_TO_BORDER);
        mDepth->setWrap(osg::Texture::WRAP_T, osg::Texture::CLAMP_TO_BORDER);
        mDepth->setFilter(osg::Texture::MIN_FILTER, osg::Texture::LINEAR);
        mDepth->setFilter(osg::Texture::MAG_FILTER, osg::Texture::LINEAR);

        mCamera->attach(osg::Camera::PACKED_DEPTH_STENCIL_BUFFER, mDepth);

        // Set up scene graph
        mCamera->addChild(mLightManager);
        mRootNode->addChild(mCamera);
    }

    Camera::~Camera()
    {
        mRootNode->removeChild(mCamera);
    }

    void Camera::updateProjectionMatrix() const
    {
        osg::Matrixf matrix;

        const float fovy = mFovDegrees;
        const float aspect = mResolution.x() / mResolution.y();
        const float near = mNear;
        const float far = mFar;

        mCamera->setViewport(0, 0, mResolution.x(), mResolution.y());
        mCamera->resize(mResolution.x(), mResolution.y());

        if (SceneUtil::AutoDepth::isReversed())
            matrix = SceneUtil::getReversedZProjectionMatrixAsPerspective(fovy, aspect, near, far);
        else
            matrix = osg::Matrixf::perspective(fovy, aspect, near, far);

        mStateUpdater->mProjectionMatrix = matrix;
        mStateUpdater->mScreenRes = mResolution;
        mStateUpdater->mNear = mNear;
        mStateUpdater->mFar = mFar;
        mCamera->setProjectionMatrix(matrix);
    }
}