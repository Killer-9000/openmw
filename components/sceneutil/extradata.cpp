#include "extradata.hpp"

#include <osg/Node>
#include <osg/Vec2f>

#include <components/misc/osguservalues.hpp>
#include <components/sceneutil/depth.hpp>
#include <components/sceneutil/texturetype.hpp>
#include <components/settings/values.hpp>

namespace SceneUtil
{
    void setupSoftEffect(osg::Node& node, const SoftEffectConfig& config)
    {
        if (!Settings::shaders().mSoftParticles)
            return;

        static const osg::ref_ptr<SceneUtil::AutoDepth> depth = new SceneUtil::AutoDepth(osg::Depth::LESS, 0, 1, false);

        osg::StateSet* stateset = node.getOrCreateStateSet();

        stateset->addUniform(new osg::Uniform("particleSize", config.mSize));
        stateset->addUniform(new osg::Uniform("particleFade", config.mFalloff));
        stateset->addUniform(new osg::Uniform("softFalloffDepth", config.mFalloffDepth));
        stateset->setAttributeAndModes(depth, osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);

        node.setUserValue(Misc::OsgUserValues::sXSoftEffect, true);
    }

    void setupDistortion(osg::Node& node, const DistortionConfig& config)
    {
        static const osg::ref_ptr<SceneUtil::AutoDepth> depth
            = new SceneUtil::AutoDepth(osg::Depth::ALWAYS, 0, 1, false);

        osg::StateSet* stateset = node.getOrCreateStateSet();

        stateset->setNestRenderBins(false);
        stateset->setRenderBinDetails(14, "Distortion", osg::StateSet::OVERRIDE_PROTECTED_RENDERBIN_DETAILS);
        stateset->addUniform(new osg::Uniform("distortionStrength", config.mStrength));

        stateset->setAttributeAndModes(depth, osg::StateAttribute::ON);
    }

    void setupFlowMap(osg::Node& node, const FlowMapConfig& config)
    {
        osg::StateSet* stateset = node.getOrCreateStateSet();

        stateset->addUniform(new osg::Uniform("flowMapStrength", config.mStrength));
        stateset->addUniform(new osg::Uniform("flowMapSpeed", config.mSpeed));
        stateset->addUniform(new osg::Uniform("flowMapOffset", config.mOffset));
        stateset->addUniform(new osg::Uniform("flowMapJump", config.mJump));

        stateset->setTextureAttribute(config.mTextureUnit, config.mTexture, osg::StateAttribute::ON);
        stateset->setTextureAttribute(
            config.mTextureUnit, new SceneUtil::TextureType("flowMap"), osg::StateAttribute::ON);
    }
}
