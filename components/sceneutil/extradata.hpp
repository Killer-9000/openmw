#ifndef OPENMW_COMPONENTS_RESOURCE_EXTRADATA_H
#define OPENMW_COMPONENTS_RESOURCE_EXTRADATA_H

namespace osg
{
    class Node;
    class vec2f;
}

namespace SceneUtil
{
    struct SoftEffectConfig
    {
        float mSize = 45.f;
        float mFalloffDepth = 300.f;
        bool mFalloff = false;
    };

    struct DistortionConfig
    {
        float mStrength = 0.1f;
    };

    struct FlowMapConfig
    {
        float mStrength = 1.f;
        float mSpeed = 1.f;
        float mOffset = 0.f;
        osg::Vec2f mJump = { 0.f, 0.f };
        osg::ref_ptr<osg::Texture2D> mTexture = nullptr;
        std::size_t mTextureUnit = 0;
    };

    void setupSoftEffect(osg::Node& node, const SoftEffectConfig& config);
    void setupDistortion(osg::Node& node, const DistortionConfig& config);
    void setupFlowMap(osg::Node& node, const FlowMapConfig& config);
}

#endif
