#ifndef OPENMW_LUAUI_RESOURCES
#define OPENMW_LUAUI_RESOURCES

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <MyGUI_ITexture.h>

#include <osg/Texture2D>
#include <osg/Vec2f>

namespace VFS
{
    class Manager;
}

namespace LuaUi
{
    struct TextureData
    {
        std::string mPath;
        osg::Vec2f mOffset;
        osg::Vec2f mSize;
        std::shared_ptr<MyGUI::ITexture> mTexture = nullptr;
    };

    // will have more/different data when automated atlasing is supported
    using TextureResource = TextureData;

    class ResourceManager
    {
    public:
        std::shared_ptr<TextureResource> registerTexture(TextureData data);
        std::shared_ptr<TextureResource> registerTexture(const osg::ref_ptr<osg::Texture2D>& texture);
        void clear();

    private:
        using TextureResources = std::vector<std::shared_ptr<TextureResource>>;
        std::unordered_map<std::string, TextureResources> mTextures;
    };
}

#endif // OPENMW_LUAUI_LAYERS
