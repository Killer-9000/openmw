
#ifndef OPENMW_LUASCENEGRAPH_LIGHT
#define OPENMW_LUASCENEGRAPH_LIGHT

#include <components/misc/color.hpp>
#include <components/sceneutil/lightmanager.hpp>
#include <components/sceneutil/lightutil.hpp>

#include "node.hpp"

namespace LuaSceneGraph
{
    enum class LightType
    {
        Directional,
        Point,
        Spot,
    };

    struct Light : Node, std::enable_shared_from_this<Light>
    {
        Misc::Color mDiffuse;
        Misc::Color mAmbient;
        Misc::Color mSpecular;
        osg::Vec4f mPosition;

        LightType mType = LightType::Directional;

        osg::ref_ptr<osg::Light> mLight = new osg::Light;
        osg::ref_ptr<SceneUtil::LightSource> mLightSource = new SceneUtil::LightSource;

        Light(float radius = 1.0);

        NodeType getType() const override { return NodeType::Light; }
        std::string toString() const override;
        osg::ref_ptr<osg::Node> getInternalNode() override { return mLightSource; }

        std::shared_ptr<Light> getSharedFromThis() { return shared_from_this(); }
    };

}

#endif // OPENMW_LUASCENEGRAPH_LIGHT
