#include "resources.hpp"

#include <components/vfs/pathutil.hpp>

#include <components/myguiplatform/myguitexture.hpp>

namespace LuaUi
{
    std::shared_ptr<TextureResource> ResourceManager::registerTexture(TextureData data)
    {
        VFS::Path::normalizeFilenameInPlace(data.mPath);

        TextureResources& list = mTextures[data.mPath];
        list.push_back(std::make_shared<TextureResource>(data));
        return list.back();
    }

    std::shared_ptr<TextureResource> ResourceManager::registerTexture(const osg::ref_ptr<osg::Texture2D>& texture)
    {
        std::shared_ptr<TextureResource> resource = std::make_shared<TextureResource>();
        resource->mTexture = std::make_shared<osgMyGUI::OSGTexture>(texture);
        return resource;
    }

    void ResourceManager::clear()
    {
        mTextures.clear();
    }
}
