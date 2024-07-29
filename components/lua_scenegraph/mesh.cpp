#include "mesh.hpp"

#include <sstream>

#include <components/lua/util.hpp>
#include <components/sceneutil/lightmanager.hpp>

#include "switchnode.hpp"

namespace
{
    struct SocketVisitor : osg::NodeVisitor
    {
    public:
        SocketVisitor()
            : osg::NodeVisitor(TRAVERSE_ALL_CHILDREN)
        {
        }

        void apply(osg::Switch& switchNode) override
        {
            std::shared_ptr<LuaSceneGraph::SwitchNode> luaSwitch = std::make_shared<LuaSceneGraph::SwitchNode>();
            luaSwitch->mName = switchNode.getName();

            int index = -1;
            for (size_t i = 0; i < switchNode.getValueList().size(); ++i)
            {
                if (switchNode.getValueList()[i])
                {
                    index = i;
                    break;
                }
            }

            for (size_t i = 0; i < switchNode.getNumChildren(); ++i)
            {
                osg::ref_ptr<osg::Node> osgNode = switchNode.getChild(i);
                std::shared_ptr<LuaSceneGraph::Node> node = std::make_shared<LuaSceneGraph::Node>();
                node->mName = osgNode->getName();
                luaSwitch->mChildren.push_back(node);
            }

            luaSwitch->mActiveIndex = index + 1;
            luaSwitch->mSwitch = &switchNode;

            mSockets.push_back(luaSwitch);
        }
        std::vector<std::shared_ptr<LuaSceneGraph::Node>> mSockets;
    };
}

namespace LuaSceneGraph
{
    Mesh::Mesh()
    {
        mRoot->addCullCallback(new SceneUtil::LightListCallback);
    }

    Mesh::~Mesh()
    {
        mRoot->setCullCallback(nullptr);
    }

    void Mesh::assignSockets()
    {
        SocketVisitor visitor;
        if (mTemplateRoot)
            const_cast<osg::Node*>(mTemplateRoot.get())->accept(visitor);
        else
            mRoot->accept(visitor);
        mSockets = std::move(visitor.mSockets);

        // We need a link back to the parent mesh to know when to re-sync mesh
        for (const auto& socket : mSockets)
        {
            socket->mParent = getShared<Mesh>();
        }
    }

    void Mesh::fromTemplate(const std::shared_ptr<Mesh>& mesh, SceneUtil::PositionAttitudeTransform* node)
    {
        mesh->mPosition = node->getPosition();
        mesh->mScale = node->getScale();
        mesh->mTransform = LuaUtil::TransformQ{ node->getAttitude() };
        mesh->mRoot = node;
        mesh->assignSockets();
    }

    std::shared_ptr<Mesh> Mesh::fromTemplate(SceneUtil::PositionAttitudeTransform* node)
    {
        std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();
        Mesh::fromTemplate(mesh, node);
        return mesh;
    }

    std::shared_ptr<Mesh> Mesh::fromTemplate(osg::Group* group)
    {
        osg::ref_ptr<SceneUtil::PositionAttitudeTransform> pat = new SceneUtil::PositionAttitudeTransform;
        pat->addChild(group);

        return Mesh::fromTemplate(pat);
    }

    std::string Mesh::toString() const
    {
        std::ostringstream ss;
        ss << "Mesh { ";

        if (!mPath.empty())
            ss << " path='" << mPath << "' ";

        if (!mName.empty())
            ss << " name='" << mName << "' ";

        ss << " num_sockets=" << mSockets.size() << " ";

        ss << " position=" << LuaUtil::vecToString(mPosition);

        ss << " transform=" << mTransform.toString();

        ss << " scale=" << LuaUtil::vecToString(mScale);

        ss << " }";

        return ss.str();
    }
}