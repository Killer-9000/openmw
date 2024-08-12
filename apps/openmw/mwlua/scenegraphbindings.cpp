#include "scenegraphbindings.hpp"

#include <osgUtil/CullVisitor>

#include <components/sceneutil/cullsafeboundsvisitor.hpp>
#include <components/sceneutil/depth.hpp>
#include <components/sceneutil/drawoncecallback.hpp>
#include <components/sceneutil/positionattitudetransform.hpp>

#include <components/resource/resourcesystem.hpp>
#include <components/resource/scenemanager.hpp>

#include <components/lua/shapes/box.hpp>
#include <components/lua/utilpackage.hpp>

#include <components/lua_scenegraph/camera.hpp>
#include <components/lua_scenegraph/group.hpp>
#include <components/lua_scenegraph/light.hpp>
#include <components/lua_scenegraph/mesh.hpp>
#include <components/lua_scenegraph/node.hpp>
#include <components/lua_scenegraph/switchnode.hpp>
#include <components/lua_scenegraph/texture.hpp>

#include <components/esm/defs.hpp>

#include <components/misc/resourcehelpers.hpp>
#include <components/misc/strings/format.hpp>
#include <components/misc/strings/lower.hpp>

#include "luamanagerimp.hpp"

#include "../mwrender/animation.hpp"
#include "../mwrender/creatureanimation.hpp"
#include "../mwrender/esm4npcanimation.hpp"
#include "../mwrender/npcanimation.hpp"
#include "../mwrender/renderingmanager.hpp"
#include "../mwrender/vismask.hpp"

#include "../mwbase/environment.hpp"
#include "../mwbase/world.hpp"

#include "../mwworld/class.hpp"
#include "../mwworld/manualref.hpp"
#include "../mwworld/scene.hpp"
#include "../mwworld/store.hpp"
#include "../mwworld/worldimp.hpp"

namespace
{
    template <class Lambda>
    void exec(const MWLua::Context& context, Lambda&& f)
    {
        if (context.mLuaManager->isProcessingInputEvents())
        {
            f();
        }
        else
        {
            context.mLuaManager->addAction([f] { f(); });
        }
    }

    template <class T>
    T getOption(const sol::object& options, const std::string& key, const T& defaultValue)
    {
        sol::object value = LuaUtil::getFieldOrNil(options, key);

        if (value == sol::nil)
            return defaultValue;

        if (!value.is<T>())
            throw std::logic_error("Invalid type for option " + key);

        return value.as<T>();
    }

    LuaUtil::TransformM getMatrixTransform(const sol::object& transform)
    {
        if (transform == sol::nil)
            return {};

        if (transform.is<LuaUtil::TransformM>())
            return transform.as<LuaUtil::TransformM>();
        else if (transform.is<LuaUtil::TransformQ>())
            return { osg::Matrix::rotate(transform.as<LuaUtil::TransformQ>().mQ) };
        else
            throw std::logic_error("Invalid type, expected Transform");
    }

    LuaUtil::TransformQ getQuatTransform(const sol::object& transform)
    {
        if (transform == sol::nil)
            return {};

        if (transform.is<LuaUtil::TransformM>())
            return { transform.as<LuaUtil::TransformM>().mM.getRotate() };
        else if (transform.is<LuaUtil::TransformQ>())
            return transform.as<LuaUtil::TransformQ>();
        else
            throw std::logic_error("Invalid type, expected Transform");
    }

    struct GroupContainer
    {
        std::shared_ptr<LuaSceneGraph::Group> mProxy = nullptr;

        void replace(
            const MWLua::Context& context, const std::shared_ptr<LuaSceneGraph::Node>& luaNode, size_t luaIndex)
        {
            size_t zeroBasedIndex = luaIndex - 1;
            if (zeroBasedIndex >= mProxy->mChildren.size())
                return;

            mProxy->mChildren[zeroBasedIndex] = luaNode;

            if (luaNode)
                luaNode->mParent = mProxy;
            else
                mProxy->mChildren.erase(mProxy->mChildren.begin() + zeroBasedIndex);

            exec(context,
                [zeroBasedIndex, root = mProxy->mRoot, node = luaNode ? luaNode->getInternalNode() : nullptr]() {
                    root->removeChild(zeroBasedIndex);
                    if (node)
                        root->insertChild(zeroBasedIndex, node);
                });
        }

        void insert(const MWLua::Context& context, const std::shared_ptr<LuaSceneGraph::Node>& luaNode, size_t luaIndex)
        {
            size_t zeroBasedIndex = std::clamp<size_t>(luaIndex - 1, 0, mProxy->mChildren.size());
            mProxy->mChildren.insert(mProxy->mChildren.begin() + zeroBasedIndex, luaNode);
            exec(context, [root = mProxy->mRoot, node = luaNode->getInternalNode(), zeroBasedIndex]() {
                root->insertChild(zeroBasedIndex, node);
            });
        }

        void add(const MWLua::Context& context, const std::shared_ptr<LuaSceneGraph::Node>& luaNode)
        {
            mProxy->mChildren.push_back(luaNode);
            luaNode->mParent = mProxy;
            exec(context, [root = mProxy->mRoot, node = luaNode->getInternalNode()]() { root->addChild(node); });
        }

        void remove(const MWLua::Context& context, const std::shared_ptr<LuaSceneGraph::Node>& luaNode)
        {
            for (size_t i = 0; i < mProxy->mChildren.size(); ++i)
            {
                if (mProxy->mChildren[i] == luaNode)
                {
                    mProxy->mChildren.erase(mProxy->mChildren.begin() + i);
                    exec(context, [i, root = mProxy->mRoot]() { root->removeChild(i); });
                    break;
                }
            }
        }
    };

    struct Sockets
    {
        std::shared_ptr<LuaSceneGraph::Mesh> mProxy = nullptr;
    };

    struct AnimUpdater : SceneUtil::NodeCallback<AnimUpdater, osg::Node*, osgUtil::CullVisitor*>
    {
        AnimUpdater(const osg::ref_ptr<MWRender::Animation>& anim)
            : mAnim(anim)
        {
        }

        void operator()(osg::Node* node, osgUtil::CullVisitor* nv)
        {
            float delta = MWBase::Environment::get().getFrameDuration() * 6.f;
            mAnim->runAnimation(delta);
            traverse(node, nv);
        }

        osg::ref_ptr<MWRender::Animation> mAnim;
    };

    template <class NodeT, class UserType>
    void registerCommonNodeBindings(const MWLua::Context& context, UserType userType)
    {
        userType["type"] = sol::readonly_property([](const NodeT& value) { return value.getType(); });
        userType["name"] = sol::property([](const NodeT& node) { return node.mName; },
            [](NodeT& node, const std::string& name) { node.mName = name; });
        userType["parent"] = sol::readonly_property([](const NodeT& node) { return node.mParent; });
        userType["boundingBox"] = sol::readonly_property([](NodeT& node) {
            SceneUtil::CullSafeBoundsVisitor computeBounds;
            computeBounds.setTraversalMask(~(MWRender::Mask_ParticleSystem | MWRender::Mask_Effect));
            if (node.getInternalNode())
            {
                node.getInternalNode()->accept(computeBounds);
            }
            return LuaUtil::Box{ computeBounds.mBoundingBox.center(),
                computeBounds.mBoundingBox._max - computeBounds.mBoundingBox.center() };
        });
        userType[sol::meta_function::to_string] = [](const NodeT& node) { return node.toString(); };
    }

    void ensureNotLiveRefMesh(const std::shared_ptr<LuaSceneGraph::Mesh>& mesh)
    {
        if (mesh && mesh->mPtrHolder != nullptr)
            throw std::runtime_error(
                "An active mesh can not be attached to a new scenegraph. Construct a new mesh and use the game object "
                "as the ref e.g. scenegraph.mesh({ ref=myObject })");
    }

    // Sync state with that of the Lua mesh.
    // When a mutation occurs on the rendering node this must be called.
    void syncTemplateMesh(std::shared_ptr<LuaSceneGraph::Mesh> mesh)
    {
        if (mesh->mTemplateRoot == nullptr)
            return;

        MWWorld::Ptr ptr = static_cast<MWRender::PtrHolder*>(mesh->mPtrHolder.get())->mPtr;

        MWRender::RenderingManager* renderingManager = MWBase::Environment::get().getWorld()->getRenderingManager();
        renderingManager->pagingBlacklistObject(
            MWBase::Environment::get().getWorld()->getStore().find(ptr.getCellRef().getRefId()), ptr);

        MWWorld::Scene* worldScene = MWBase::Environment::get().getWorldScene();
        worldScene->removeFromPagedRefs(ptr);

        // Keep temporary ownership of current sockets, fromTemplate will re-assign a new set of mutable sockets
        // This is needed to make sure any references to a socket point to the nodes living in live scene
        // They will be re-linked when syncing the sockets
        std::vector<std::shared_ptr<LuaSceneGraph::Node>> sockets = std::move(mesh->mSockets);

        // Signal that the mesh is pointing to the live copy now, and not the paged ref
        mesh->mTemplateRoot = nullptr;

        // Generate bindings for the live node, including sockets
        LuaSceneGraph::Mesh::fromTemplate(mesh, ptr.getRefData().getBaseNode());

        // Sync socket states
        for (size_t i = 0; i < mesh->mSockets.size(); ++i)
        {
            const auto& socket = mesh->mSockets[i];
            if (socket->getType() == LuaSceneGraph::NodeType::SwitchNode)
            {
                // Move everything but the internal switch node
                osg::ref_ptr<osg::Switch> refSwitch
                    = std::move(std::static_pointer_cast<LuaSceneGraph::SwitchNode>(socket)->mSwitch);
                mesh->mSockets[i] = std::move(sockets[i]);
                std::static_pointer_cast<LuaSceneGraph::SwitchNode>(mesh->mSockets[i])->mSwitch = refSwitch;
            }
        }
    }
}

namespace sol
{
    template <>
    struct is_automagical<LuaSceneGraph::Camera> : std::false_type
    {
    };

    template <>
    struct is_automagical<LuaSceneGraph::Texture2D> : std::false_type
    {
    };

    template <>
    struct is_automagical<LuaSceneGraph::Node> : std::false_type
    {
    };

    template <>
    struct is_automagical<LuaSceneGraph::Group> : std::false_type
    {
    };

    template <>
    struct is_automagical<LuaSceneGraph::Light> : std::false_type
    {
    };

    template <>
    struct is_automagical<LuaSceneGraph::SwitchNode> : std::false_type
    {
    };

    template <>
    struct is_automagical<GroupContainer> : std::false_type
    {
    };

    template <>
    struct is_automagical<Sockets> : std::false_type
    {
    };
}

namespace MWLua
{
    sol::table initScenegraphPackage(const Context& context)
    {
        sol::table api(context.mLua->sol(), sol::create);

        MWRender::RenderingManager* renderingManager = MWBase::Environment::get().getWorld()->getRenderingManager();
        Resource::ResourceSystem* resourceSystem = renderingManager->getResourceSystem();
        Resource::SceneManager* sceneManager = resourceSystem->getSceneManager();

        using Texture2D = LuaSceneGraph::Texture2D;
        using Camera = LuaSceneGraph::Camera;
        using Node = LuaSceneGraph::Node;
        using Mesh = LuaSceneGraph::Mesh;
        using Group = LuaSceneGraph::Group;
        using Light = LuaSceneGraph::Light;
        using SwitchNode = LuaSceneGraph::SwitchNode;

        // Enum bindings
        api["LIGHT_TYPE"]
            = LuaUtil::makeStrictReadOnly(context.mLua->tableFromPairs<std::string_view, LuaSceneGraph::LightType>({
                { "Directional", LuaSceneGraph::LightType::Directional },
                { "Point", LuaSceneGraph::LightType::Point },
                { "Spot", LuaSceneGraph::LightType::Spot },
            }));
        api["NODE_TYPE"]
            = LuaUtil::makeStrictReadOnly(context.mLua->tableFromPairs<std::string_view, LuaSceneGraph::NodeType>({
                { "Node", LuaSceneGraph::NodeType::Node },
                { "Mesh", LuaSceneGraph::NodeType::Mesh },
                { "Group", LuaSceneGraph::NodeType::Group },
                { "Light", LuaSceneGraph::NodeType::Light },
                { "SwitchNode", LuaSceneGraph::NodeType::SwitchNode },
            }));

        // Light bindings
        auto lightType = context.mLua->sol().new_usertype<Light>("Light");
        registerCommonNodeBindings<Light>(context, lightType);
        lightType["diffuse"] = sol::property([](const Light& light) { return light.mDiffuse; },
            [context](Light& light, const Misc::Color& color) {
                light.mDiffuse = color;
                if (light.mType == LuaSceneGraph::LightType::Directional)
                    exec(context, [l = light.mLight, value = light.mDiffuse.toVec4()]() { l->setDiffuse(value); });
            });
        lightType["ambient"] = sol::property([](const Light& light) { return light.mAmbient; },
            [context](Light& light, const Misc::Color& color) {
                light.mAmbient = color;
                if (light.mType == LuaSceneGraph::LightType::Directional)
                    exec(context, [l = light.mLight, value = light.mAmbient.toVec4()]() { l->setAmbient(value); });
            });
        lightType["specular"] = sol::property([](const Light& light) { return light.mSpecular; },
            [context](Light& light, const Misc::Color& color) {
                light.mSpecular = color;
                if (light.mType == LuaSceneGraph::LightType::Directional)
                    exec(context, [l = light.mLight, value = light.mSpecular.toVec4()]() { l->setSpecular(value); });
            });
        lightType["position"] = sol::property([](const Light& light) { return light.mPosition; },
            [context](Light& light, const osg::Vec4f& position) {
                light.mPosition = position;
                if (light.mType == LuaSceneGraph::LightType::Directional)
                {
                    light.mPosition.w() = 0;
                    exec(context, [l = light.mLight, value = light.mPosition]() { l->setPosition(value); });
                }
            });

        // GroupContainer bindings
        // Wrapper around a group of Node types with a reference to the parent
        auto groupContainerType = context.mLua->sol().new_usertype<GroupContainer>("GroupContainer");

        groupContainerType[sol::meta_function::new_index]
            = sol::overload([context](GroupContainer& group, int index,
                                const std::shared_ptr<Mesh>& mesh) { group.replace(context, mesh, index); },
                [context](GroupContainer& group, int index, const std::shared_ptr<Group>& childGroup) {
                    group.replace(context, childGroup, index);
                },
                [context](GroupContainer& group, int index, const std::shared_ptr<Light>& light) {
                    group.replace(context, light, index);
                },
                [context](GroupContainer& group, int index, const sol::lua_nil_t&) {
                    group.replace(context, nullptr, index);
                });
        groupContainerType["add"] = sol::overload(
            [context](GroupContainer& group, const std::shared_ptr<Mesh>& mesh) {
                ensureNotLiveRefMesh(mesh);
                group.add(context, mesh);
            },
            [context](
                GroupContainer& group, const std::shared_ptr<Group>& childGroup) { group.add(context, childGroup); },
            [context](GroupContainer& group, const std::shared_ptr<Light>& light) { group.add(context, light); });
        groupContainerType["insert"] = sol::overload(
            [context](GroupContainer& group, const std::shared_ptr<Mesh>& mesh, size_t index) {
                ensureNotLiveRefMesh(mesh);
                group.insert(context, mesh, index);
            },
            [context](GroupContainer& group, const std::shared_ptr<Group>& childGroup, size_t index) {
                group.insert(context, childGroup, index);
            },
            [context](GroupContainer& group, const std::shared_ptr<Light>& light, size_t index) {
                group.insert(context, light, index);
            });
        groupContainerType["remove"] = sol::overload(
            [context](GroupContainer& group, const std::shared_ptr<Mesh>& node) { group.remove(context, node); },
            [context](GroupContainer& group, const std::shared_ptr<Group>& node) { group.remove(context, node); },
            [context](GroupContainer& group, const std::shared_ptr<Light>& node) { group.remove(context, node); },
            [](GroupContainer& group, const sol::nil_t&) {});
        groupContainerType[sol::meta_function::index]
            = [lua = context.mLua](const GroupContainer& group, int index) -> sol::object {
            size_t zeroBasedIndex = index - 1;
            if (group.mProxy->mChildren.empty() || zeroBasedIndex > group.mProxy->mChildren.size() - 1)
                return sol::nil;

            std::shared_ptr<Node> node = group.mProxy->mChildren[zeroBasedIndex];
            if (!node)
                return sol::nil;

            switch (node->getType())
            {
                case LuaSceneGraph::NodeType::Mesh:
                    return sol::make_object(lua->sol(), std::dynamic_pointer_cast<Mesh>(node));
                case LuaSceneGraph::NodeType::Group:
                    return sol::make_object(lua->sol(), std::dynamic_pointer_cast<Group>(node));
                case LuaSceneGraph::NodeType::Light:
                    return sol::make_object(lua->sol(), std::dynamic_pointer_cast<Light>(node));
                default:
                    throw std::runtime_error("unhandled node type");
            }
        };
        groupContainerType[sol::meta_function::length]
            = [](const GroupContainer& group) { return group.mProxy->mChildren.size(); };
        groupContainerType[sol::meta_function::to_string] = [](const GroupContainer& group) {
            return "GroupContainer { size=" + std::to_string(group.mProxy->mChildren.size()) + " }";
        };
        groupContainerType[sol::meta_function::pairs]
            = context.mLua->sol()["ipairsForArray"].template get<sol::function>();
        groupContainerType[sol::meta_function::ipairs]
            = context.mLua->sol()["ipairsForArray"].template get<sol::function>();

        // Node bindings
        auto nodeType = context.mLua->sol().new_usertype<Node>("Node");
        registerCommonNodeBindings<Node>(context, nodeType);

        // Sockets bindings
        auto socketsType = context.mLua->sol().new_usertype<Sockets>("Sockets");
        socketsType[sol::meta_function::to_string] = [](const Sockets& sockets) {
            return "Sockets { size=" + std::to_string(sockets.mProxy->mSockets.size()) + " }";
        };
        socketsType[sol::meta_function::length]
            = [](const Sockets& sockets) { return sockets.mProxy->mSockets.size(); };
        socketsType[sol::meta_function::pairs] = [lua = context.mLua](Sockets& sockets) {
            auto iterator = sockets.mProxy->mSockets.begin();
            int i = 0;
            return sol::as_function([i, lua, iterator, sockets]() mutable
                -> std::pair<sol::optional<int>, sol::optional<sol::object>> {
                if (iterator != sockets.mProxy->mSockets.end())
                {
                    std::shared_ptr<Node> socket = *iterator;
                    ++iterator;
                    switch (socket->getType())
                    {
                        case LuaSceneGraph::NodeType::SwitchNode:
                            return { i++, sol::make_object(lua->sol(), std::dynamic_pointer_cast<SwitchNode>(socket)) };
                        default:
                            throw std::runtime_error("unhandled socket type");
                    }
                }
                return { sol::nullopt, sol::nullopt };
            });
        };

        // Mesh Node bindings
        auto meshType = context.mLua->sol().new_usertype<Mesh>("Mesh", sol::base_classes, sol::bases<Node>());
        registerCommonNodeBindings<Mesh>(context, meshType);
        meshType["path"] = sol::readonly_property([](const Mesh& mesh) { return mesh.mPath; });
        meshType["position"] = sol::property([](const Mesh& mesh) { return mesh.mPosition; },
            [context](Mesh& mesh, const osg::Vec3f& position) {
                mesh.mPosition = position;
                exec(context, [m = mesh.getShared<Mesh>(), value = mesh.mPosition]() {
                    syncTemplateMesh(m);
                    m->mRoot->setPosition(value);
                });
            });
        meshType["position"] = sol::property([](const Mesh& mesh) { return mesh.mPosition; },
            [context](Mesh& mesh, const osg::Vec3f& position) {
                mesh.mPosition = position;
                exec(context, [m = mesh.getShared<Mesh>(), value = mesh.mPosition]() {
                    syncTemplateMesh(m);
                    m->mRoot->setPosition(value);
                });
            });
        meshType["scale"] = sol::property([](const Mesh& mesh) { return mesh.mScale; },
            [context](Mesh& mesh, const osg::Vec3f& scale) {
                mesh.mScale = scale;
                exec(context, [m = mesh.getShared<Mesh>(), value = mesh.mScale]() {
                    syncTemplateMesh(m);
                    m->mRoot->setScale(value);
                });
            });
        meshType["transform"] = sol::property([](const Mesh& mesh) { return mesh.mTransform; },
            [context](Mesh& mesh, const sol::object& transform) {
                mesh.mTransform = getQuatTransform(transform);
                exec(context, [m = mesh.getShared<Mesh>(), value = mesh.mTransform.mQ]() {
                    syncTemplateMesh(m);
                    m->mRoot->setAttitude(value);
                });
            });
        meshType["sockets"] = sol::readonly_property([](Mesh& mesh) { return Sockets{ mesh.getShared<Mesh>() }; });

        // Group Node bindings
        auto groupType = context.mLua->sol().new_usertype<Group>("Group", sol::base_classes, sol::bases<Node>());
        registerCommonNodeBindings<Group>(context, groupType);
        groupType["children"]
            = sol::readonly_property([](Group& group) { return GroupContainer{ group.getShared<Group>() }; });
        groupType["position"] = sol::property([](const Group& group) { return group.mPosition; },
            [context](Group& group, const osg::Vec3f& position) {
                group.mPosition = position;
                exec(context, [node = group.mRoot, value = group.mPosition]() { node->setPosition(value); });
            });
        groupType["scale"] = sol::property([](const Group& group) { return group.mScale; },
            [context](Group& group, const osg::Vec3f& scale) {
                group.mScale = scale;
                exec(context, [node = group.mRoot, value = group.mScale]() { node->setScale(value); });
            });
        groupType["transform"] = sol::property([](const Group& group) { return group.mTransform; },
            [context](Group& group, const sol::object& transform) {
                group.mTransform = getQuatTransform(transform);
                exec(context, [node = group.mRoot, value = group.mTransform.mQ]() { node->setAttitude(value); });
            });

        // Switch Node bindings
        auto switchNodeType
            = context.mLua->sol().new_usertype<SwitchNode>("SwitchNode", sol::base_classes, sol::bases<Node>());
        registerCommonNodeBindings<SwitchNode>(context, switchNodeType);
        switchNodeType["activeIndex"] = sol::property(
            [](const SwitchNode& switchNode) { return switchNode.mActiveIndex; },
            [context](SwitchNode& switchNode, int index) {
                int luaIndex = index - 1;
                if (luaIndex < 0 || luaIndex >= switchNode.mChildren.size())
                {
                    throw std::out_of_range(Misc::StringUtils::format(
                        "Index (%i) out of range, switch node has %i children", index, switchNode.mChildren.size()));
                }
                switchNode.mActiveIndex = index;
                exec(context, [s = switchNode.getShared<SwitchNode>(), luaIndex]() {
                    if (s->mParent)
                        syncTemplateMesh(std::static_pointer_cast<Mesh>(s->mParent));
                    s->mSwitch->setSingleChildOn(luaIndex);
                });
            });
        switchNodeType["numChildren"]
            = sol::readonly_property([](const SwitchNode& switchNode) { return switchNode.mChildren.size(); });
        switchNodeType["childAt"]
            = [](const SwitchNode& switchNode, int index) -> sol::optional<std::shared_ptr<LuaSceneGraph::Node>> {
            int luaIndex = index - 1;
            if (luaIndex < 0 || luaIndex >= switchNode.mChildren.size())
                return sol::nullopt;
            return switchNode.mChildren[luaIndex];
        };

        // Texture2D bindings
        auto texture2DType = context.mLua->sol().new_usertype<Texture2D>("Texture2D");

        // Camera bindings
        auto cameraType = context.mLua->sol().new_usertype<Camera>("Camera");
        cameraType["fov"] = sol::property([](const Camera& camera) { return camera.mFovDegrees; },
            [context](Camera& camera, float fov) {
                camera.mFovDegrees = fov;
                exec(context, [camRef = camera.shared_from_this()]() { camRef->updateProjectionMatrix(); });
            });
        cameraType["near"] = sol::property([](const Camera& camera) { return camera.mNear; },
            [context](Camera& camera, float near) {
                camera.mNear = near;
                exec(context, [camRef = camera.shared_from_this()]() { camRef->updateProjectionMatrix(); });
            });
        cameraType["far"] = sol::property([](const Camera& camera) { return camera.mFar; },
            [context](Camera& camera, float far) {
                camera.mFar = far;
                exec(context, [camRef = camera.shared_from_this()]() { camRef->updateProjectionMatrix(); });
            });
        cameraType["resolution"] = sol::property([](const Camera& camera) { return camera.mResolution; },
            [context](Camera& camera, const osg::Vec2f& resolution) {
                camera.mResolution = resolution;
                exec(context, [camRef = camera.shared_from_this()]() { camRef->updateProjectionMatrix(); });
            });
        cameraType["clearColor"] = sol::property([](const Camera& camera) { return camera.mClearColor; },
            [context](Camera& camera, const Misc::Color& color) {
                camera.mClearColor = color.toVec4();
                exec(context,
                    [camRef = camera.shared_from_this()]() { camRef->mCamera->setClearColor(camRef->mClearColor); });
            });
        cameraType["ambientColor"] = sol::property([](const Camera& camera) { return camera.mAmbientColor; },
            [context](Camera& camera, const Misc::Color& color) {
                camera.mAmbientColor = color.toVec4();
                exec(context, [camRef = camera.shared_from_this()]() {
                    camRef->mStateUpdater->mAmbientColor = camRef->mAmbientColor;
                });
            });
        cameraType["viewMatrix"] = sol::property([](const Camera& camera) { return camera.mViewMatrix; },
            [context](Camera& camera, const sol::object& transform) {
                camera.mViewMatrix = getMatrixTransform(transform).mM;
                exec(context,
                    [camRef = camera.shared_from_this()]() { camRef->mCamera->setViewMatrix(camRef->mViewMatrix); });
            });
        cameraType["sun"] = sol::readonly_property([](const Camera& camera) { return camera.mSun; });
        cameraType["texture"] = sol::readonly_property([](const Camera& camera) { return camera.mTexture; });
        cameraType["rootNode"] = sol::readonly_property([](const Camera& camera) { return camera.mRoot; });
        cameraType["update"] = ([context](Camera& camera) {
            exec(context, [osgCam = camera.mCamera, cb = camera.mDrawOnceCallback]() {
                osgCam->setNodeMask(MWRender::Mask_RenderToTexture);
                cb->redrawNextFrame();
            });
        });

        // Constructors
        api["camera"] = [renderingManager, resourceSystem](const sol::object& options) {
            std::shared_ptr<Camera> camera
                = std::make_shared<Camera>(resourceSystem, renderingManager->getRootNode(), MWRender::Mask_Lighting);
            camera->mCamera->setNodeMask(MWRender::Mask_RenderToTexture);
            camera->mCamera->setCullMask(~(MWRender::Mask_UpdateVisitor));

            camera->mFovDegrees = getOption(options, "fov", 90.f);
            camera->mNear = getOption(options, "near", 1.f);
            camera->mFar = getOption(options, "far", 1000.f);
            camera->mResolution = getOption(options, "resolution", osg::Vec2f(512, 512));
            camera->mClearColor = getOption(options, "clearColor", Misc::Color(1, 1, 1, 1)).toVec4();
            camera->mAmbientColor = getOption(options, "ambientColor", Misc::Color(1, 1, 1, 1)).toVec4();
            camera->mViewMatrix = getMatrixTransform(LuaUtil::getFieldOrNil(options, "viewMatrix")).mM;

            camera->mCamera->setClearColor(camera->mClearColor);
            camera->mStateUpdater->mAmbientColor = camera->mAmbientColor;
            camera->mCamera->setViewMatrix(camera->mViewMatrix);

            camera->updateProjectionMatrix();

            return camera;
        };

        api["mesh"] = [sceneManager, resourceSystem](const sol::object& options) {
            std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();

            mesh->mName = getOption(options, "name", std::string());
            mesh->mPosition = getOption(options, "position", osg::Vec3f{ 0, 0, 0 });
            mesh->mScale = getOption(options, "scale", osg::Vec3f{ 1, 1, 1 });
            mesh->mTransform = getQuatTransform(LuaUtil::getFieldOrNil(options, "transform"));
            mesh->mPath = getOption(options, "path", std::string());

            mesh->mRoot->setPosition(mesh->mPosition);
            mesh->mRoot->setScale(mesh->mScale);
            mesh->mRoot->setAttitude(mesh->mTransform.mQ);

            std::string recordId = getOption(options, "recordId", std::string());
            sol::object ref = getOption(options, "ref", sol::object{});

            auto setupAnimations = [&mesh, resourceSystem](const MWWorld::Ptr& ptr) {
                const bool isActor = ptr.getClass().isActor();
                const bool isCreature = isActor && ptr.getType() != ESM::REC_NPC_4 && ptr.getType() != ESM::REC_NPC_;

                osg::ref_ptr<MWRender::Animation> animation = nullptr;

                if (isCreature)
                {
                    bool animated = true;
                    std::string animationMesh
                        = Misc::ResourceHelpers::correctActorModelPath(mesh->mPath, resourceSystem->getVFS());
                    if (animationMesh == mesh->mPath && Misc::StringUtils::ciEndsWith(animationMesh, ".nif"))
                        animated = false;

                    animation = new MWRender::CreatureAnimation(ptr, animationMesh, resourceSystem, animated);
                }
                else if (isActor)
                {
                    if (ptr.getType() == ESM::REC_NPC_4)
                        animation = new MWRender::ESM4NpcAnimation(ptr, mesh->mRoot, resourceSystem);
                    else
                        animation = new MWRender::NpcAnimation(ptr, mesh->mRoot, resourceSystem);
                }
                else
                {
                    bool animated = ptr.getClass().useAnim();
                    std::string animationMesh = mesh->mPath;
                    if (animated && !animationMesh.empty())
                    {
                        animationMesh
                            = Misc::ResourceHelpers::correctActorModelPath(mesh->mPath, resourceSystem->getVFS());
                        if (animationMesh == mesh->mPath && Misc::StringUtils::ciEndsWith(animationMesh, ".nif"))
                            animated = false;
                    }

                    animation = new MWRender::ObjectAnimation(ptr, animationMesh, resourceSystem, animated, true);
                }
                if (animation)
                    mesh->mRoot->addCullCallback(new AnimUpdater(animation));

                if (isActor)
                {
                    ptr.getRefData().getBaseNode()->setNodeMask(MWRender::Mask_Actor);
                }
                else
                {
                    ptr.getRefData().getBaseNode()->setNodeMask(MWRender::Mask_Object);
                }

                mesh->mAnimHolder = animation;
            };

            if (ref.is<Object>())
            {
                MWWorld::ManualRef newRef(*MWBase::Environment::get().getESMStore(), ref.as<Object>().ptr().getBase());
                MWWorld::Ptr ptr = newRef.getPtr();
                ptr.getRefData().setBaseNode(mesh->mRoot);
                mesh->mPath = ptr.getClass().getCorrectedModel(ptr);
                setupAnimations(ptr);
            }
            else if (!recordId.empty())
            {
                MWWorld::ManualRef ref(*MWBase::Environment::get().getESMStore(), ESM::RefId::stringRefId(recordId));
                MWWorld::Ptr ptr = ref.getPtr();

                mesh->mPath = ptr.getClass().getCorrectedModel(ptr);

                sceneManager->getInstance(mesh->mPath, mesh->mRoot);
                ptr.getRefData().setBaseNode(mesh->mRoot);
                setupAnimations(ptr);
            }
            else
            {
                sceneManager->getInstance(mesh->mPath, mesh->mRoot);
            }

            mesh->assignSockets();

            return mesh;
        };

        api["group"] = [](const sol::object& options) {
            std::shared_ptr<Group> group = std::make_shared<Group>();

            group->mName = getOption(options, "name", std::string());
            group->mPosition = getOption(options, "position", osg::Vec3f{ 0, 0, 0 });
            group->mScale = getOption(options, "scale", osg::Vec3f{ 1, 1, 1 });
            group->mTransform = getQuatTransform(LuaUtil::getFieldOrNil(options, "transform"));

            group->mRoot->setPosition(group->mPosition);
            group->mRoot->setScale(group->mScale);
            group->mRoot->setAttitude(group->mTransform.mQ);

            return group;
        };

        api["light"] = [](const sol::object& options) {
            std::shared_ptr<Light> light = std::make_shared<Light>(getOption(options, "radius", 64.f));
            light->mLightSource->setNodeMask(MWRender::Mask_Lighting);

            light->mName = getOption(options, "name", std::string());
            light->mType = getOption(options, "type", LuaSceneGraph::LightType::Point);

            if (light->mType != LuaSceneGraph::LightType::Point)
            {
                throw std::runtime_error("Only point lights can be added to scene.");
            }

            light->mDiffuse = getOption(options, "diffuse", Misc::Color(1, 1, 1, 1));
            light->mAmbient = getOption(options, "ambient", Misc::Color(1, 1, 1, 1));
            light->mSpecular = getOption(options, "specular", Misc::Color(1, 1, 1, 1));
            light->mPosition = osg::Vec4f(getOption(options, "position", osg::Vec3f(0, 0, 0)), 0.0);

            if (light->mType == LuaSceneGraph::LightType::Directional)
                light->mPosition.w() = 0.0;
            else
                light->mPosition.w() = 1.0;

            return light;
        };

        return LuaUtil::makeReadOnly(api);
    }
}
