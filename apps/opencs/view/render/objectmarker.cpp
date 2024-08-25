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
    osg::Node* getNodeByName(osg::Group* root, const std::string& name)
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

    void ObjectMarker::updateMarker(Object* object)
    {
        if (auto subMode = object->getSubMode(); subMode != mSubMode)
        {
            mSubMode = subMode;
            detachMarker();
        }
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

        const auto updateMarker = [this](const std::string& objId) -> bool {
            if (const auto& object = mWorldspaceWidget->getObjectByReferenceId(objId); object && object->getSelected())
            {
                if (!object->getRootNode()->addChild(mRootNode))
                    throw std::runtime_error("Failed to add marker to object");

                if (const auto& moveScaleMarker = getNodeByName(mBaseNode->asGroup(), "moveMarkers"))
                {
                    for (const auto& [nodeName, axis] : mAxisData)
                    {
                        if (const auto& markerElement = getNodeByName(moveScaleMarker->asGroup(), nodeName))
                            markerElement->setUserData(new ObjectMarkerTag(object, axis));
                        else
                            throw std::runtime_error("Failed to find marker element!");
                    }
                    return true;
                }
            }
            return false;
        };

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
