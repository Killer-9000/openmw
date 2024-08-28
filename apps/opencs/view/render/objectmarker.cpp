#include <unordered_set>

#include <QFile>

#include <osg/ClipPlane>
#include <osg/Material>
#include <osg/PositionAttitudeTransform>
#include <osgUtil/CullVisitor>

#include <components/resource/resourcesystem.hpp>
#include <components/resource/scenemanager.hpp>
#include <components/sceneutil/visitor.hpp>

#include "../../model/prefs/state.hpp"
#include "objectmarker.hpp"
#include "worldspacewidget.hpp"

namespace
{
    class FindMaterialVisitor : public osg::NodeVisitor
    {
    public:
        FindMaterialVisitor(CSVRender::NodeMap& map)
            : osg::NodeVisitor(osg::NodeVisitor::TRAVERSE_ALL_CHILDREN)
            , mMap(map)
        {
        }

        void apply(osg::Geometry& node) override
        {
            osg::StateSet* state = node.getOrCreateStateSet();
            if (state->getAttribute(osg::StateAttribute::MATERIAL))
                mMap.emplace(node.getName(), &node);

            traverse(node);
        }

    private:
        CSVRender::NodeMap& mMap;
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

        QFile file(":render/selection-marker");

        if (!file.open(QIODevice::ReadOnly))
            throw std::runtime_error("Failed to open selection marker file");

        auto markerData = file.readAll();

        mResourceSystem->getSceneManager()->loadSelectionMarker(mBaseNode, markerData.data(), markerData.size());

        setupCommonMarkerState(mBaseNode);

        FindMaterialVisitor matMapper(mMarkerNodes);

        mBaseNode->accept(matMapper);

        for (const auto& [name, node] : mMarkerNodes)
        {
            osg::StateSet* state = node->getOrCreateStateSet();
            osg::Material* mat = static_cast<osg::Material*>(state->getAttribute(osg::StateAttribute::MATERIAL));
            osg::Vec4f emis = mat->getEmission(osg::Material::FRONT_AND_BACK);
            mat->setEmission(osg::Material::FRONT_AND_BACK, emis / 4);
            mOriginalColors.emplace(name, emis);
        }

        SceneUtil::NodeMap sceneNodes;
        SceneUtil::NodeMapVisitor nodeMapper(sceneNodes);
        mBaseNode->accept(nodeMapper);

        mMarkerNodes.insert(sceneNodes.begin(), sceneNodes.end());

        osg::ref_ptr<osg::Node> rotateMarkers = mMarkerNodes["rotateMarkers"];
        osg::StateSet* rotateState = rotateMarkers->getOrCreateStateSet();
        osg::ClipPlane* clip = new osg::ClipPlane(0);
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

        mMarkerNodes[markerName]->asGroup()->setNodeMask(Mask_Reference);

        for (std::size_t axis = 0; axis < 3; ++axis)
        {
            const char* axisName = NodeNames[mSubMode][axis].data();
            osg::ref_ptr<osg::Node> axisElement = mMarkerNodes[axisName];
            axisElement->setUserData(new ObjectMarkerTag(object, axis));
        }

        return true;
    }

    void ObjectMarker::detachMarker()
    {
        for (std::size_t index = mRootNode->getNumParents(); index > 0;)
            mRootNode->getParent(--index)->removeChild(mRootNode);

        osg::ref_ptr<osg::Group> widgetRoot = mMarkerNodes["unitArrows"]->asGroup();
        for (std::size_t index = widgetRoot->getNumChildren(); index > 0;)
            widgetRoot->getChild(--index)->setNodeMask(Mask_Hidden);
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
        if (mLastHighlightedNodes.empty())
            return;

        for (const auto& [nodeName, mat] : mLastHighlightedNodes)
            mat->setEmission(osg::Material::FRONT_AND_BACK, mat->getEmission(osg::Material::FRONT_AND_BACK) / 4);

        mLastHighlightedNodes.clear();
        mLastHitNode.clear();
    }

    void ObjectMarker::updateMarkerHighlight(const std::string_view hitNode, const int axis)
    {
        if (hitNode == mLastHitNode)
            return;

        resetMarkerHighlight();

        if (const auto& targetNode = MarkerToHighlightMap.find(hitNode); targetNode != MarkerToHighlightMap.end())
        {
            std::string colorName;

            switch (axis)
            {
                case Object::Axis_X:
                    colorName = "red";
                    break;
                case Object::Axis_Y:
                    colorName = "green";
                    break;
                case Object::Axis_Z:
                    colorName = "blue";
                    break;
                default:
                    throw std::runtime_error("Invalid axis for highlighting: " + std::to_string(axis));
            }

            std::vector<std::string> targetMaterials = { colorName + "-material" };

            if (mSubMode != Object::Mode_Rotate)
                targetMaterials.emplace_back(colorName + "_alpha-material");

            for (const auto& materialNodeName : targetMaterials)
            {
                osg::ref_ptr<osg::Node> matNode = mMarkerNodes[materialNodeName];
                osg::StateSet* state = matNode->getOrCreateStateSet();
                osg::StateAttribute* matAttr = state->getAttribute(osg::StateAttribute::MATERIAL);

                osg::Material* mat = static_cast<osg::Material*>(matAttr);
                mat->setEmission(osg::Material::FRONT_AND_BACK, mOriginalColors[materialNodeName]);

                mLastHighlightedNodes.emplace(std::make_pair(matNode->getName(), mat));
            }

            mLastHitNode = hitNode;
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
