#include "light.hpp"

#include <sstream>

#include <components/lua/util.hpp>

namespace
{
    struct LightController : SceneUtil::NodeCallback<LightController, SceneUtil::LightSource*>
    {
        LightController(LuaSceneGraph::Light& light)
            : mLight(light)
        {
        }

        void operator()(SceneUtil::LightSource* node, osg::NodeVisitor* nv)
        {
            osg::Light* light = node->getLight(nv->getTraversalNumber());

            light->setDiffuse(mLight.mDiffuse.toVec4());
            light->setAmbient(mLight.mAmbient.toVec4());
            light->setSpecular(mLight.mSpecular.toVec4());
            light->setPosition(mLight.mPosition);

            traverse(node, nv);
        }

        LuaSceneGraph::Light& mLight;
    };
}

namespace LuaSceneGraph
{
    Light::Light(float radius)
    {
        mLightSource->setRadius(radius);
        SceneUtil::configureLight(mLight, mLightSource->getRadius(), false);

        mLightSource->setLight(mLight);

        mLightSource->addUpdateCallback(new LightController(*this));
    }

    std::string Light::toString() const
    {
        std::ostringstream ss;
        ss << "Light { ";

        if (!mName.empty())
            ss << " name='" << mName << "' ";

        ss << " position=" << LuaUtil::vecToString(mPosition);

        ss << " diffuse=" << mDiffuse.toString();

        ss << " ambient=" << mAmbient.toString();

        ss << " specular=" << mSpecular.toString();

        ss << " }";

        return ss.str();
    }

}