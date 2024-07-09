
#ifndef OPENMW_LUASCENEGRAPH_TEXTURE
#define OPENMW_LUASCENEGRAPH_TEXTURE

#include <osg/Texture2D>

namespace LuaSceneGraph
{
    struct Texture2D
    {
        osg::ref_ptr<osg::Texture2D> mTexture = nullptr;
    };
}

#endif // OPENMW_LUASCENEGRAPH_TEXTURE
