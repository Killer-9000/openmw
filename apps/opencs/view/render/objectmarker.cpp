#include <osg/BlendFunc>
#include <osg/Geometry>
#include <osg/Group>

#include <components/resource/resourcesystem.hpp>
#include <components/resource/scenemanager.hpp>

#include "../../model/prefs/state.hpp"
#include "objectmarker.hpp"
#include "worldspacewidget.hpp"

namespace
{
    osg::Node* getNodeByName(osg::Group* root, std::string_view name)
    {
        if (!root)
            return nullptr;

        if (root->getName() == name)
            return root;

        for (unsigned int i = 0; i < root->getNumChildren(); ++i)
        {
            osg::Node* child = root->getChild(i);

            if (child->getName() == name)
                return child;
            else if (osg::Group* childGroup = child->asGroup())
            {
                osg::Node* found = getNodeByName(childGroup, name);
                if (found)
                    return found;
            }
        }

        return nullptr;
    }
}

namespace CSVRender
{
    static constexpr std::array<std::array<std::string_view, 3>, 3> NodeNames
        = { { { { "X_Axis", "Y_Axis", "Z_Axis" } }, { { "X_Axis_Rot", "Y_Axis_Rot", "Z_Axis_Rot" } },
            { { "X_Axis_Scale", "Y_Axis_Scale", "Z_Axis_Scale" } } } };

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
        mBaseNode->setNodeMask(Mask_Marker);
        mBaseNode->setScale(osg::Vec3f(mMarkerScale, mMarkerScale, mMarkerScale));

        mRootNode = new osg::PositionAttitudeTransform;
        mRootNode->addChild(mBaseNode);
        worldspaceWidget->setSelectionMarkerRoot(mRootNode);

        mResourceSystem->getSceneManager()->getInstance("meshes/widget.dae", mBaseNode);

        setupCommonMarkerState(mBaseNode);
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

    bool ObjectMarker::updateMarker(const std::string& refId)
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

        if (const auto& targetMarker = getNodeByName(mBaseNode->asGroup(), markerName))
        {
            targetMarker->setNodeMask(Mask_Marker);
            for (std::size_t axis = 0; axis < 3; ++axis)
            {
                std::string_view targetNode = NodeNames[mSubMode][axis];
                if (const auto& axisElement = getNodeByName(targetMarker->asGroup(), targetNode); axisElement)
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

        if (const auto& widgetRoot = getNodeByName(mBaseNode->asGroup(), "unitArrows"); widgetRoot)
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
                if (updateMarker(mSelectionHistory[--index]))
                    break;
        }
        else
            updateMarker(refId);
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
