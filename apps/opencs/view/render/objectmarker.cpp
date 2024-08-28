#include <osg/BlendFunc>
#include <osg/ClipPlane>
#include <osg/Geometry>
#include <osg/Group>

#include <components/resource/resourcesystem.hpp>
#include <components/resource/scenemanager.hpp>
#include <osg/Material>
#include <osg/StateAttribute>

#include "../../model/prefs/state.hpp"
#include "objectmarker.hpp"
#include "worldspacewidget.hpp"

namespace
{
    osg::ref_ptr<osg::Node> findNodeIf(osg::Node* startNode, const std::function<bool(osg::Node*)>& predicate)
    {
        if (!startNode)
            return nullptr;

        if (predicate(startNode))
            return startNode;

        if (osg::Group* group = startNode->asGroup())
        {
            for (unsigned int i = 0; i < group->getNumChildren(); ++i)
            {
                osg::Node* result = findNodeIf(group->getChild(i), predicate);
                if (result)
                    return result;
            }
        }

        return nullptr;
    }

    osg::ref_ptr<osg::Node> getNodeByName(osg::Node* root, std::string_view name)
    {
        return findNodeIf(root, [name](osg::Node* node) { return node->getName() == name; });
    }
}

namespace CSVRender
{
    static constexpr std::array<std::array<std::string_view, 3>, 3> NodeNames = { {
        { { "X_Axis", "Y_Axis", "Z_Axis" } },
        { { "X_Axis_Rot", "Y_Axis_Rot", "Z_Axis_Rot" } },
        { { "X_Axis_Scale", "Y_Axis_Scale", "Z_Axis_Scale" } },
    } };

    static const std::unordered_map<std::string_view, std::string_view> MarkerToHighlightMap = {
        { "X_Axis", "X_Wall" },
        { "Y_Axis", "Y_Wall" },
        { "Z_Axis", "Z_Wall" },
        { "X_Axis_Rot", "X_Axis_Rot" },
        { "Y_Axis_Rot", "Y_Axis_Rot" },
        { "Z_Axis_Rot", "Z_Axis_Rot" },
        { "X_Axis_Scale", "X_Wall_Scale" },
        { "Y_Axis_Scale", "Y_Wall_Scale" },
        { "Z_Axis_Scale", "Z_Wall_Scale" },
    };

    class ToCamera : public SceneUtil::NodeCallback<ToCamera, osg::Node*, osgUtil::CullVisitor*>
    {
    public:
        ToCamera(osg::ref_ptr<osg::ClipPlane> clipPlane)
            : mClipPlane(std::move(clipPlane))
        {
        }
        void operator()(osg::Node* node, osgUtil::CullVisitor* cv)
        {
            osg::Vec3f normal = cv->getEyePoint();
            mClipPlane->setClipPlane(normal.x(), normal.y(), normal.z(), 0);
            traverse(node, cv);
        }

    private:
        osg::ref_ptr<osg::ClipPlane> mClipPlane;
    };

    static constexpr std::array<std::array<std::string_view, 3>, 3> NodeNames = { {
        { { "X_Axis", "Y_Axis", "Z_Axis" } },
        { { "X_Axis_Rot", "Y_Axis_Rot", "Z_Axis_Rot" } },
        { { "X_Axis_Scale", "Y_Axis_Scale", "Z_Axis_Scale" } },
    } };

    static const std::unordered_map<std::string_view, std::string_view> MarkerToHighlightMap = {
        { "X_Axis", "X_Wall" },
        { "Y_Axis", "Y_Wall" },
        { "Z_Axis", "Z_Wall" },
        { "X_Axis_Rot", "X_Axis_Rot" },
        { "Y_Axis_Rot", "Y_Axis_Rot" },
        { "Z_Axis_Rot", "Z_Axis_Rot" },
        { "X_Axis_Scale", "X_Wall_Scale" },
        { "Y_Axis_Scale", "Y_Wall_Scale" },
        { "Z_Axis_Scale", "Z_Wall_Scale" },
    };
}

namespace CSVRender
{
    ObjectMarkerTag::ObjectMarkerTag(Object* object, int axis)
        : ObjectTag(object)
        , mAxis(axis)
    {
    }

    ObjectMarker::ObjectMarker(WorldspaceWidget* worldspaceWidget, Resource::ResourceSystem* resourceSystem)
        : mWorldspaceWidget(worldspaceWidget)
        , mResourceSystem(resourceSystem)
        , mMarkerScale(CSMPrefs::get()["Rendering"]["object-marker-scale"].toDouble())
        , mSubMode(Object::Mode_None)
    {
        mBaseNode = new osg::PositionAttitudeTransform;
        mBaseNode->setNodeMask(Mask_Reference);
        mBaseNode->setScale(osg::Vec3f(mMarkerScale, mMarkerScale, mMarkerScale));

        mRootNode = new osg::PositionAttitudeTransform;
        mRootNode->addChild(mBaseNode);
        worldspaceWidget->setSelectionMarkerRoot(mRootNode);

        mResourceSystem->getSceneManager()->getInstance("meshes/widget.dae", mBaseNode);

        setupCommonMarkerState(mBaseNode);

        osg::ClipPlane* clip = new osg::ClipPlane(0);
        osg::ref_ptr<osg::Node> rotateMarkers = getNodeByName(mBaseNode, "rotateMarkers");
        osg::StateSet* rotateState = rotateMarkers->getOrCreateStateSet();
        rotateMarkers->setCullCallback(new ToCamera(clip));
        rotateState->setAttributeAndModes(clip, osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);
    }

    void ObjectMarker::updateScale(const float scale)
    {
        mMarkerScale = scale;
        mBaseNode->setScale(osg::Vec3f(scale, scale, scale));
    }

    void ObjectMarker::setSubMode(const int subMode)
    {
        if (subMode == mSubMode)
            return;
        mSubMode = subMode;
        updateSelectionMarker();
    }

    bool ObjectMarker::attachMarker(const std::string& refId)
    {
        const auto& object = mWorldspaceWidget->getObjectByReferenceId(refId);

        if (!object || !object->getSelected())
            return false;

        if (!object->getRootNode()->addChild(mRootNode))
            throw std::runtime_error("Failed to add marker to object");

        std::string markerName;

        switch (mSubMode)
        {
            case (Object::Mode_Rotate):
                markerName = "rotateMarkers";
                break;
            case (Object::Mode_Scale):
                markerName = "scaleMarkers";
                break;
            case (Object::Mode_Move):
            default:
                markerName = "moveMarkers";
                break;
        }

        if (const auto& targetMarker = getNodeByName(mBaseNode, markerName))
        {
            targetMarker->setNodeMask(Mask_Reference);
            for (std::size_t axis = 0; axis < 3; ++axis)
            {
                std::string_view targetNode = NodeNames[mSubMode][axis];
                if (const auto& axisElement = getNodeByName(targetMarker, targetNode); axisElement)
                    axisElement->setUserData(new ObjectMarkerTag(object, axis));
                else
                    throw std::runtime_error("Failed to find axis element!");
            }
            return true;
        }
        return false;
    }

    void ObjectMarker::detachMarker()
    {
        for (std::size_t index = mRootNode->getNumParents(); index > 0;)
            mRootNode->getParent(--index)->removeChild(mRootNode);

        if (const auto& widgetRoot = getNodeByName(mBaseNode, "unitArrows"); widgetRoot)
            for (std::size_t index = widgetRoot->asGroup()->getNumChildren(); index > 0;)
                widgetRoot->asGroup()->getChild(--index)->setNodeMask(Mask_Hidden);
    }

    void ObjectMarker::setupCommonMarkerState(osg::ref_ptr<osg::Node> node) const
    {
        osg::ref_ptr<osg::StateSet> state = node->getOrCreateStateSet();
        state->setMode(GL_DEPTH_TEST, osg::StateAttribute::OFF | osg::StateAttribute::OVERRIDE);
        state->setRenderBinDetails(1000, "RenderBin");
    }

    void ObjectMarker::addToSelectionHistory(const std::string& refId, bool update)
    {
        auto foundObject = std::find_if(mSelectionHistory.begin(), mSelectionHistory.end(),
            [&refId](const std::string& objId) { return objId == refId; });

        if (foundObject == mSelectionHistory.end())
            mSelectionHistory.push_back(refId);
        else
            std::rotate(foundObject, foundObject + 1, mSelectionHistory.end());

        if (update)
            updateSelectionMarker(refId);
    }

    void ObjectMarker::removeFromSelectionHistory(const std::string& refId)
    {
        mSelectionHistory.erase(std::remove_if(mSelectionHistory.begin(), mSelectionHistory.end(),
                                    [&refId](const std::string& objId) { return objId == refId; }),
            mSelectionHistory.end());
    }

    void ObjectMarker::updateSelectionMarker(const std::string& refId)
    {
        if (mSelectionHistory.empty())
            return;

        detachMarker();

        if (refId.empty())
        {
            for (std::size_t index = mSelectionHistory.size(); index > 0;)
                if (attachMarker(mSelectionHistory[--index]))
                    break;
        }
        else
            attachMarker(refId);
    }

    void ObjectMarker::resetMarkerHighlight()
    {
        if (mLastHighlightedNode.first.empty())
            return;

        const auto& [nodeName, nodeColor] = mLastHighlightedNode;

        osg::ref_ptr<osg::Node> materialNode = getNodeByName(mBaseNode, nodeName);
        osg::StateSet* state = materialNode->getOrCreateStateSet();
        osg::StateAttribute* matAttr = state->getAttribute(osg::StateAttribute::MATERIAL);
        osg::Material* mat = static_cast<osg::Material*>(matAttr);
        mat->setEmission(osg::Material::FRONT_AND_BACK, nodeColor);

        mLastHighlightedNode = std::make_pair("", osg::Vec4f());
    }

    void ObjectMarker::updateMarkerHighlight(const std::string_view hitNode)
    {
        if (hitNode == mLastHighlightedNode.first)
            return;

        resetMarkerHighlight();

        if (const auto& targetNode = MarkerToHighlightMap.find(hitNode); targetNode != MarkerToHighlightMap.end())
        {
            if (const auto& targetMarker = getNodeByName(mBaseNode, targetNode->second); targetMarker)
            {
                std::string materialNodeName;

                if (targetNode->second.ends_with("Rot"))
                    materialNodeName = "material";
                else
                    materialNodeName = "alpha-material";

                osg::ref_ptr<osg::Node> materialNode = findNodeIf(targetMarker, [&](osg::Node* node) {
                    osg::StateSet* state = node->getOrCreateStateSet();
                    return state->getAttribute(osg::StateAttribute::MATERIAL) != nullptr
                        && node->getName().ends_with(materialNodeName);
                });

                if (!materialNode)
                    return;

                osg::StateSet* state = materialNode->getOrCreateStateSet();
                osg::StateAttribute* matAttr = state->getAttribute(osg::StateAttribute::MATERIAL);

                osg::Material* mat = static_cast<osg::Material*>(matAttr);
                osg::Vec4f emis = mat->getEmission(osg::Material::FRONT_AND_BACK);
                mat->setEmission(osg::Material::FRONT_AND_BACK, emis / 4);

                mLastHighlightedNode = std::make_pair(materialNode->getName(), emis);
            }
        }
    }

    std::string ObjectMarker::getItemFromHistory(const std::size_t index) const
    {
        if (index >= mSelectionHistory.size())
            return {};

        return mSelectionHistory[index];
    }

    void ObjectMarker::clearSelectionHistory()
    {
        detachMarker();
        mSelectionHistory.clear();
    }
}
