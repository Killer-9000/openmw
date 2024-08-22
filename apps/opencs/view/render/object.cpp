#include "object.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <stddef.h>
#include <stdexcept>
#include <string>
#include <utility>

#include <apps/opencs/model/prefs/category.hpp>
#include <apps/opencs/model/prefs/setting.hpp>
#include <apps/opencs/model/world/columns.hpp>
#include <apps/opencs/model/world/record.hpp>
#include <apps/opencs/model/world/ref.hpp>
#include <apps/opencs/model/world/refcollection.hpp>
#include <apps/opencs/model/world/refidcollection.hpp>
#include <apps/opencs/model/world/universalid.hpp>
#include <apps/opencs/view/render/tagbase.hpp>

#include <osg/Array>
#include <osg/BlendFunc>
#include <osg/BoundingSphere>
#include <osg/GL>
#include <osg/Geometry>
#include <osg/Group>
#include <osg/Math>
#include <osg/Node>
#include <osg/PositionAttitudeTransform>
#include <osg/Quat>
#include <osg/Shape>
#include <osg/ShapeDrawable>
#include <osg/StateAttribute>
#include <osg/StateSet>
#include <osg/Vec3>

#include <osgFX/Scribe>

#include "../../model/prefs/state.hpp"
#include "../../model/world/cellcoordinates.hpp"
#include "../../model/world/commandmacro.hpp"
#include "../../model/world/commands.hpp"
#include "../../model/world/data.hpp"

#include <components/debug/debuglog.hpp>
#include <components/esm/esmbridge.hpp>
#include <components/resource/resourcesystem.hpp>
#include <components/resource/scenemanager.hpp>
#include <components/sceneutil/lightcommon.hpp>
#include <components/sceneutil/lightmanager.hpp>
#include <components/sceneutil/lightutil.hpp>

#include "actor.hpp"
#include "mask.hpp"

namespace CSVRender
{
    struct WorldspaceHitResult;
}

namespace ESM
{
    struct Light;
}

namespace
{

    osg::ref_ptr<osg::Group> createErrorCube()
    {
        osg::ref_ptr<osg::Box> shape(new osg::Box(osg::Vec3f(0, 0, 0), 50.f));
        osg::ref_ptr<osg::ShapeDrawable> shapedrawable(new osg::ShapeDrawable);
        shapedrawable->setShape(shape);

        osg::ref_ptr<osg::Group> group(new osg::Group);
        group->addChild(shapedrawable);
        return group;
    }

}

CSVRender::ObjectTag::ObjectTag(Object* object)
    : TagBase(Mask_Reference)
    , mObject(object)
{
}

QString CSVRender::ObjectTag::getToolTip(bool /*hideBasics*/, const WorldspaceHitResult& /*hit*/) const
{
    return QString::fromUtf8(mObject->getReferenceableId().c_str());
}

CSVRender::ObjectMarkerTag::ObjectMarkerTag(Object* object, int axis)
    : ObjectTag(object)
    , mAxis(axis)
{
}

void CSVRender::Object::clear() {}

void CSVRender::Object::update()
{
    clear();

    const CSMWorld::RefIdCollection& referenceables = mData.getReferenceables();
    const int TypeIndex = referenceables.findColumnIndex(CSMWorld::Columns::ColumnId_RecordType);
    const int ModelIndex = referenceables.findColumnIndex(CSMWorld::Columns::ColumnId_Model);

    int index = referenceables.searchId(mReferenceableId);
    const ESM::Light* light = nullptr;

    mBaseNode->removeChildren(0, mBaseNode->getNumChildren());

    if (index == -1)
    {
        mBaseNode->addChild(createErrorCube());
        return;
    }

    /// \todo check for Deleted state (error 1)

    int recordType = referenceables.getData(index, TypeIndex).toInt();
    std::string model = referenceables.getData(index, ModelIndex).toString().toUtf8().constData();

    if (recordType == CSMWorld::UniversalId::Type_Light)
    {
        light = &dynamic_cast<const CSMWorld::Record<ESM::Light>&>(referenceables.getRecord(index)).get();
        if (model.empty())
            model = "marker_light.nif";
    }

    if (recordType == CSMWorld::UniversalId::Type_CreatureLevelledList)
    {
        if (model.empty())
            model = "marker_creature.nif";
    }

    try
    {
        if (recordType == CSMWorld::UniversalId::Type_Npc || recordType == CSMWorld::UniversalId::Type_Creature)
        {
            if (!mActor)
                mActor = std::make_unique<Actor>(mReferenceableId, mData);
            mActor->update();
            mBaseNode->addChild(mActor->getBaseNode());
        }
        else if (!model.empty())
        {
            constexpr VFS::Path::NormalizedView meshes("meshes");
            VFS::Path::Normalized path(meshes);
            path /= model;
            mResourceSystem->getSceneManager()->getInstance(path, mBaseNode);
        }
        else
        {
            throw std::runtime_error(mReferenceableId.getRefIdString() + " has no model");
        }
    }
    catch (std::exception& e)
    {
        // TODO: use error marker mesh
        Log(Debug::Error) << e.what();
    }

    if (light)
    {
        bool isExterior = false; // FIXME
        SceneUtil::addLight(mBaseNode, SceneUtil::LightCommon(*light), Mask_Lighting, isExterior);
    }
}

void CSVRender::Object::adjustTransform()
{
    if (mReferenceId.empty())
        return;

    ESM::Position position = getPosition();

    // position
    mRootNode->setPosition(
        mForceBaseToZero ? osg::Vec3() : osg::Vec3f(position.pos[0], position.pos[1], position.pos[2]));

    // orientation
    osg::Quat xr(-position.rot[0], osg::Vec3f(1, 0, 0));
    osg::Quat yr(-position.rot[1], osg::Vec3f(0, 1, 0));
    osg::Quat zr(-position.rot[2], osg::Vec3f(0, 0, 1));
    mBaseNode->setAttitude(zr * yr * xr);

    float scale = getScale();

    mBaseNode->setScale(osg::Vec3(scale, scale, scale));
}

const CSMWorld::CellRef& CSVRender::Object::getReference() const
{
    if (mReferenceId.empty())
        throw std::logic_error("object does not represent a reference");

    return mData.getReferences().getRecord(mReferenceId).get();
}

void CSVRender::Object::updateMarker()
{
    for (int i = 0; i < 3; ++i)
    {
        if (mMarker[i])
        {
            mRootNode->removeChild(mMarker[i]);
            mMarker[i] = osg::ref_ptr<osg::Node>();
        }

        if (!mUseMarkers)
            continue;

        if (mSelected)
        {
            mMarker[i] = makeSelectionMarker(i);
            mMarker[i]->setUserData(new ObjectMarkerTag(this, i));

            mRootNode->addChild(mMarker[i]);
        }
    }
}

osg::ref_ptr<osg::Node> CSVRender::Object::makeSelectionMarker(const int axis) const
{
    osg::ref_ptr<osg::Geometry> geometry = new osg::Geometry();
    osg::ref_ptr<osg::Group> group = new osg::Group();

    const bool isRotateMarker = (mSubMode == 1);
    const auto& [triangles, vertices] = getMarkerGeometry(isRotateMarker);

    if (isRotateMarker)
    {
        // prevent some depth collision issues from overlaps
        const osg::Vec3f offset = getMarkerPosition(0, MarkerShaftWidth / 4, 0, axis);
        std::for_each(vertices->begin(), vertices->end(), [&offset](osg::Vec3f& vertex) { vertex += offset; });
    }

    geometry->setVertexArray(vertices);
    geometry->addPrimitiveSet(triangles);

    setupCommonMarkerState(geometry);

    const auto& markerTransform = setupCommonMarkerTransform(geometry, axis);
    markerTransform->addChild(geometry);
    group->addChild(markerTransform);

    return group;
}

osg::ref_ptr<osg::PositionAttitudeTransform> CSVRender::Object::setupCommonMarkerTransform(
    osg::ref_ptr<osg::Geometry> geometry, const int axis) const
{
    osg::ref_ptr<osg::PositionAttitudeTransform> markerTransform = new osg::PositionAttitudeTransform();
    osg::ref_ptr<osg::Vec4Array> colours = new osg::Vec4Array(1);
    osg::Vec4f color;

    switch (axis)
    {
        case 0:
            markerTransform->setAttitude(osg::Quat(osg::PI_2, osg::Vec3(0, 1, 0)));
            color = osg::Vec4f(1.f, .2f, .2f, mMarkerTransparency);
            break;
        case 1:
            markerTransform->setAttitude(osg::Quat(osg::PI_2, osg::Vec3(1, 0, 0)));
            color = osg::Vec4f(.2f, 1.f, .2f, mMarkerTransparency);
            break;
        case 2:
            color = osg::Vec4f(.2f, .2f, 1.f, mMarkerTransparency);
            break;
    }

    colours->at(0) = color;

    geometry->setColorArray(colours, osg::Array::BIND_OVERALL);

    return markerTransform;
}

void CSVRender::Object::setupCommonMarkerState(osg::ref_ptr<osg::Geometry> geometry) const
{
    osg::ref_ptr<osg::StateSet> state = geometry->getOrCreateStateSet();
    state->setMode(GL_LIGHTING, osg::StateAttribute::OFF);
    state->setMode(GL_BLEND, osg::StateAttribute::ON);

    state->setRenderingHint(osg::StateSet::TRANSPARENT_BIN);

    osg::ref_ptr<osg::BlendFunc> blendFunc
        = new osg::BlendFunc(osg::BlendFunc::SRC_ALPHA, osg::BlendFunc::ONE_MINUS_SRC_ALPHA);
    state->setAttributeAndModes(blendFunc, osg::StateAttribute::ON | osg::StateAttribute::OVERRIDE);

    state->setMode(GL_DEPTH_TEST, osg::StateAttribute::OFF | osg::StateAttribute::OVERRIDE);
    state->setRenderBinDetails(1000, "RenderBin");
}

std::pair<osg::ref_ptr<osg::DrawElementsUShort>, osg::ref_ptr<osg::Vec3Array>> CSVRender::Object::getMarkerGeometry(
    bool isRotateMarker) const
{
    if (isRotateMarker)
    {
        const std::array<osg::Vec3f, 96> rotateVerts
            = { osg::Vec3f(50, 0, 7.5), osg::Vec3f(50, 0, -7.5), osg::Vec3f(65, 0, 7.5), osg::Vec3f(65, 0, -7.5),
                  osg::Vec3f(48.296295, 12.940934, 7.5), osg::Vec3f(48.296295, 12.940934, -7.5),
                  osg::Vec3f(62.785187, 16.823215, 7.5), osg::Vec3f(62.785187, 16.823215, -7.5),
                  osg::Vec3f(43.30129, 24.999968, 7.5), osg::Vec3f(43.30129, 24.999968, -7.5),
                  osg::Vec3f(56.291676, 32.499958, 7.5), osg::Vec3f(56.291676, 32.499958, -7.5),
                  osg::Vec3f(35.355377, 35.3553, 7.5), osg::Vec3f(35.355377, 35.3553, -7.5),
                  osg::Vec3f(45.96199, 45.96189, 7.5), osg::Vec3f(45.96199, 45.96189, -7.5),
                  osg::Vec3f(25.000065, 43.301235, 7.5), osg::Vec3f(25.000065, 43.301235, -7.5),
                  osg::Vec3f(32.500084, 56.291603, 7.5), osg::Vec3f(32.500084, 56.291603, -7.5),
                  osg::Vec3f(12.941046, 48.29627, 7.5), osg::Vec3f(12.941046, 48.29627, -7.5),
                  osg::Vec3f(16.82336, 62.78515, 7.5), osg::Vec3f(16.82336, 62.78515, -7.5),
                  osg::Vec3f(0.00011106325, 50, 7.5), osg::Vec3f(0.00011106325, 50, -7.5),
                  osg::Vec3f(0.00014438223, 65, 7.5), osg::Vec3f(0.00014438223, 65, -7.5),
                  osg::Vec3f(-12.940825, 48.296326, 7.5), osg::Vec3f(-12.940825, 48.296326, -7.5),
                  osg::Vec3f(-16.823072, 62.785225, 7.5), osg::Vec3f(-16.823072, 62.785225, -7.5),
                  osg::Vec3f(-24.999868, 43.301346, 7.5), osg::Vec3f(-24.999868, 43.301346, -7.5),
                  osg::Vec3f(-32.49983, 56.29175, 7.5), osg::Vec3f(-32.49983, 56.29175, -7.5),
                  osg::Vec3f(-35.35522, 35.355457, 7.5), osg::Vec3f(-35.35522, 35.355457, -7.5),
                  osg::Vec3f(-45.96179, 45.962093, 7.5), osg::Vec3f(-45.96179, 45.962093, -7.5),
                  osg::Vec3f(-43.301174, 25.000168, 7.5), osg::Vec3f(-43.301174, 25.000168, -7.5),
                  osg::Vec3f(-56.291527, 32.500217, 7.5), osg::Vec3f(-56.291527, 32.500217, -7.5),
                  osg::Vec3f(-48.296238, 12.941154, 7.5), osg::Vec3f(-48.296238, 12.941154, -7.5),
                  osg::Vec3f(-62.785107, 16.8235, 7.5), osg::Vec3f(-62.785107, 16.8235, -7.5),
                  osg::Vec3f(-50, 0.0002221265, 7.5), osg::Vec3f(-50, 0.0002221265, -7.5),
                  osg::Vec3f(-65, 0.00028876445, 7.5), osg::Vec3f(-65, 0.00028876445, -7.5),
                  osg::Vec3f(-48.296356, -12.940712, 7.5), osg::Vec3f(-48.296356, -12.940712, -7.5),
                  osg::Vec3f(-62.785263, -16.822926, 7.5), osg::Vec3f(-62.785263, -16.822926, -7.5),
                  osg::Vec3f(-43.3014, -24.999771, 7.5), osg::Vec3f(-43.3014, -24.999771, -7.5),
                  osg::Vec3f(-56.29182, -32.499702, 7.5), osg::Vec3f(-56.29182, -32.499702, -7.5),
                  osg::Vec3f(-35.355545, -35.355133, 7.5), osg::Vec3f(-35.355545, -35.355133, -7.5),
                  osg::Vec3f(-45.962208, -45.961674, 7.5), osg::Vec3f(-45.962208, -45.961674, -7.5),
                  osg::Vec3f(-25.000263, -43.301117, 7.5), osg::Vec3f(-25.000263, -43.301117, -7.5),
                  osg::Vec3f(-32.50034, -56.291454, 7.5), osg::Vec3f(-32.50034, -56.291454, -7.5),
                  osg::Vec3f(-12.941271, -48.296207, 7.5), osg::Vec3f(-12.941271, -48.296207, -7.5),
                  osg::Vec3f(-16.823652, -62.78507, 7.5), osg::Vec3f(-16.823652, -62.78507, -7.5),
                  osg::Vec3f(-0.00033318976, -50, 7.5), osg::Vec3f(-0.00033318976, -50, -7.5),
                  osg::Vec3f(-0.0004331467, -65, 7.5), osg::Vec3f(-0.0004331467, -65, -7.5),
                  osg::Vec3f(12.940605, -48.296383, 7.5), osg::Vec3f(12.940605, -48.296383, -7.5),
                  osg::Vec3f(16.822786, -62.785297, 7.5), osg::Vec3f(16.822786, -62.785297, -7.5),
                  osg::Vec3f(24.999666, -43.301464, 7.5), osg::Vec3f(24.999666, -43.301464, -7.5),
                  osg::Vec3f(32.499565, -56.2919, 7.5), osg::Vec3f(32.499565, -56.2919, -7.5),
                  osg::Vec3f(35.355064, -35.355614, 7.5), osg::Vec3f(35.355064, -35.355614, -7.5),
                  osg::Vec3f(45.961582, -45.962296, 7.5), osg::Vec3f(45.961582, -45.962296, -7.5),
                  osg::Vec3f(43.301064, -25.00036, 7.5), osg::Vec3f(43.301064, -25.00036, -7.5),
                  osg::Vec3f(56.29138, -32.50047, 7.5), osg::Vec3f(56.29138, -32.50047, -7.5),
                  osg::Vec3f(48.296177, -12.941379, 7.5), osg::Vec3f(48.296177, -12.941379, -7.5),
                  osg::Vec3f(62.78503, -16.823792, 7.5), osg::Vec3f(62.78503, -16.823792, -7.5) };

        constexpr std::array<unsigned short, 576> rotateTris = { 0, 4, 5, 0, 5, 1, 2, 6, 4, 2, 4, 0, 3, 7, 6, 3, 6, 2,
            1, 5, 7, 1, 7, 3, 4, 8, 9, 4, 9, 5, 6, 10, 8, 6, 8, 4, 7, 11, 10, 7, 10, 6, 5, 9, 11, 5, 11, 7, 8, 12, 13,
            8, 13, 9, 10, 14, 12, 10, 12, 8, 11, 15, 14, 11, 14, 10, 9, 13, 15, 9, 15, 11, 12, 16, 17, 12, 17, 13, 14,
            18, 16, 14, 16, 12, 15, 19, 18, 15, 18, 14, 13, 17, 19, 13, 19, 15, 16, 20, 21, 16, 21, 17, 18, 22, 20, 18,
            20, 16, 19, 23, 22, 19, 22, 18, 17, 21, 23, 17, 23, 19, 20, 24, 25, 20, 25, 21, 22, 26, 24, 22, 24, 20, 23,
            27, 26, 23, 26, 22, 21, 25, 27, 21, 27, 23, 24, 28, 29, 24, 29, 25, 26, 30, 28, 26, 28, 24, 27, 31, 30, 27,
            30, 26, 25, 29, 31, 25, 31, 27, 28, 32, 33, 28, 33, 29, 30, 34, 32, 30, 32, 28, 31, 35, 34, 31, 34, 30, 29,
            33, 35, 29, 35, 31, 32, 36, 37, 32, 37, 33, 34, 38, 36, 34, 36, 32, 35, 39, 38, 35, 38, 34, 33, 37, 39, 33,
            39, 35, 36, 40, 41, 36, 41, 37, 38, 42, 40, 38, 40, 36, 39, 43, 42, 39, 42, 38, 37, 41, 43, 37, 43, 39, 40,
            44, 45, 40, 45, 41, 42, 46, 44, 42, 44, 40, 43, 47, 46, 43, 46, 42, 41, 45, 47, 41, 47, 43, 44, 48, 49, 44,
            49, 45, 46, 50, 48, 46, 48, 44, 47, 51, 50, 47, 50, 46, 45, 49, 51, 45, 51, 47, 48, 52, 53, 48, 53, 49, 50,
            54, 52, 50, 52, 48, 51, 55, 54, 51, 54, 50, 49, 53, 55, 49, 55, 51, 52, 56, 57, 52, 57, 53, 54, 58, 56, 54,
            56, 52, 55, 59, 58, 55, 58, 54, 53, 57, 59, 53, 59, 55, 56, 60, 61, 56, 61, 57, 58, 62, 60, 58, 60, 56, 59,
            63, 62, 59, 62, 58, 57, 61, 63, 57, 63, 59, 60, 64, 65, 60, 65, 61, 62, 66, 64, 62, 64, 60, 63, 67, 66, 63,
            66, 62, 61, 65, 67, 61, 67, 63, 64, 68, 69, 64, 69, 65, 66, 70, 68, 66, 68, 64, 67, 71, 70, 67, 70, 66, 65,
            69, 71, 65, 71, 67, 68, 72, 73, 68, 73, 69, 70, 74, 72, 70, 72, 68, 71, 75, 74, 71, 74, 70, 69, 73, 75, 69,
            75, 71, 72, 76, 77, 72, 77, 73, 74, 78, 76, 74, 76, 72, 75, 79, 78, 75, 78, 74, 73, 77, 79, 73, 79, 75, 76,
            80, 81, 76, 81, 77, 78, 82, 80, 78, 80, 76, 79, 83, 82, 79, 82, 78, 77, 81, 83, 77, 83, 79, 80, 84, 85, 80,
            85, 81, 82, 86, 84, 82, 84, 80, 83, 87, 86, 83, 86, 82, 81, 85, 87, 81, 87, 83, 84, 88, 89, 84, 89, 85, 86,
            90, 88, 86, 88, 84, 87, 91, 90, 87, 90, 86, 85, 89, 91, 85, 91, 87, 88, 92, 93, 88, 93, 89, 90, 94, 92, 90,
            92, 88, 91, 95, 94, 91, 94, 90, 89, 93, 95, 89, 95, 91, 92, 0, 1, 92, 1, 93, 94, 2, 0, 94, 0, 92, 95, 3, 2,
            95, 2, 94, 93, 1, 3, 93, 3, 95 };

        return std::make_pair(
            new osg::DrawElementsUShort(osg::PrimitiveSet::TRIANGLES, rotateTris.begin(), rotateTris.end()),
            new osg::Vec3Array(rotateVerts.begin(), rotateVerts.end()));
    }

    constexpr float headWidth = MarkerHeadWidth / 2;

    const std::array<osg::Vec3f, 5> moveScaleVerts = {
        // head backside
        osg::Vec3f(-headWidth, -headWidth, MarkerShaftBaseLength),
        osg::Vec3f(-headWidth, headWidth, MarkerShaftBaseLength),
        osg::Vec3f(headWidth, headWidth, MarkerShaftBaseLength),
        osg::Vec3f(headWidth, -headWidth, MarkerShaftBaseLength),
        // head
        osg::Vec3f(0, 0, MarkerShaftBaseLength + MarkerHeadLength),
    };

    constexpr std::array<unsigned short, 18> moveScaleTris = { // head, backside
        0, 1, 2, 2, 3, 0,
        // head
        4, 1, 0, 4, 2, 1, 4, 3, 2, 4, 0, 3
    };

    return std::make_pair(
        new osg::DrawElementsUShort(osg::PrimitiveSet::TRIANGLES, moveScaleTris.begin(), moveScaleTris.end()),
        new osg::Vec3Array(moveScaleVerts.begin(), moveScaleVerts.end()));
}

osg::Vec3f CSVRender::Object::getMarkerPosition(float x, float y, float z, int axis) const
{
    switch (axis)
    {
        case 2:
            return osg::Vec3f(x, y, z);
        case 0:
            return osg::Vec3f(z, x, y);
        case 1:
            return osg::Vec3f(y, z, x);

        default:

            throw std::logic_error("invalid axis for marker geometry");
    }
}

CSVRender::Object::Object(
    CSMWorld::Data& data, osg::Group* parentNode, const std::string& id, bool referenceable, bool forceBaseToZero)
    : mData(data)
    , mBaseNode(nullptr)
    , mSelected(false)
    , mParentNode(parentNode)
    , mResourceSystem(data.getResourceSystem().get())
    , mForceBaseToZero(forceBaseToZero)
    , mScaleOverride(1)
    , mOverrideFlags(0)
    , mSubMode(-1)
    , mMarkerTransparency(0.5f)
{
    mRootNode = new osg::PositionAttitudeTransform;

    mBaseNode = new osg::PositionAttitudeTransform;
    mBaseNode->addCullCallback(new SceneUtil::LightListCallback);

    mOutline = new osgFX::Scribe;

    mBaseNode->setUserData(new ObjectTag(this));

    mRootNode->addChild(mBaseNode);

    parentNode->addChild(mRootNode);

    mRootNode->setNodeMask(Mask_Reference);
    ESM::RefId refId = ESM::RefId::stringRefId(id);
    if (referenceable)
    {
        mReferenceableId = refId;
    }
    else
    {
        mReferenceId = refId;
        mReferenceableId = getReference().mRefID;
    }

    adjustTransform();
    update();
    updateMarker();
}

CSVRender::Object::~Object()
{
    clear();

    mParentNode->removeChild(mRootNode);
}

void CSVRender::Object::setSelected(bool selected, const osg::Vec4f& color)
{
    mSelected = selected;

    if (mSnapTarget)
    {
        setSnapTarget(false);
    }

    mOutline->removeChild(mBaseNode);
    mRootNode->removeChild(mOutline);
    mRootNode->removeChild(mBaseNode);
    if (selected)
    {
        mOutline->setWireframeColor(color);
        mOutline->addChild(mBaseNode);
        mRootNode->addChild(mOutline);
    }
    else
        mRootNode->addChild(mBaseNode);

    mMarkerTransparency = CSMPrefs::get()["Rendering"]["object-marker-alpha"].toDouble();
    updateMarker();
}

bool CSVRender::Object::getSelected() const
{
    return mSelected;
}

void CSVRender::Object::setSnapTarget(bool isSnapTarget)
{
    mSnapTarget = isSnapTarget;

    if (mSelected)
    {
        setSelected(false);
    }

    mOutline->removeChild(mBaseNode);
    mRootNode->removeChild(mOutline);
    mRootNode->removeChild(mBaseNode);
    if (isSnapTarget)
    {
        mOutline->setWireframeColor(osg::Vec4f(1, 1, 0, 1));
        mOutline->addChild(mBaseNode);
        mRootNode->addChild(mOutline);
    }
    else
        mRootNode->addChild(mBaseNode);

    mMarkerTransparency = CSMPrefs::get()["Rendering"]["object-marker-alpha"].toDouble();
    updateMarker();
}

bool CSVRender::Object::getSnapTarget() const
{
    return mSnapTarget;
}

osg::ref_ptr<osg::Group> CSVRender::Object::getRootNode()
{
    return mRootNode;
}

osg::ref_ptr<osg::Group> CSVRender::Object::getBaseNode()
{
    return mBaseNode;
}

bool CSVRender::Object::referenceableDataChanged(const QModelIndex& topLeft, const QModelIndex& bottomRight)
{
    const CSMWorld::RefIdCollection& referenceables = mData.getReferenceables();

    int index = referenceables.searchId(mReferenceableId);

    if (index != -1 && index >= topLeft.row() && index <= bottomRight.row())
    {
        adjustTransform();
        update();
        updateMarker();
        return true;
    }

    return false;
}

bool CSVRender::Object::referenceableAboutToBeRemoved(const QModelIndex& parent, int start, int end)
{
    const CSMWorld::RefIdCollection& referenceables = mData.getReferenceables();

    int index = referenceables.searchId(mReferenceableId);

    if (index != -1 && index >= start && index <= end)
    {
        // Deletion of referenceable-type objects is handled outside of Object.
        if (!mReferenceId.empty())
        {
            adjustTransform();
            update();
            return true;
        }
    }

    return false;
}

bool CSVRender::Object::referenceDataChanged(const QModelIndex& topLeft, const QModelIndex& bottomRight)
{
    if (mReferenceId.empty())
        return false;

    const CSMWorld::RefCollection& references = mData.getReferences();

    int index = references.searchId(mReferenceId);

    if (index != -1 && index >= topLeft.row() && index <= bottomRight.row())
    {
        int columnIndex = references.findColumnIndex(CSMWorld::Columns::ColumnId_ReferenceableId);

        adjustTransform();

        if (columnIndex >= topLeft.column() && columnIndex <= bottomRight.row())
        {
            mReferenceableId
                = ESM::RefId::stringRefId(references.getData(index, columnIndex).toString().toUtf8().constData());

            update();
            updateMarker();
        }

        return true;
    }

    return false;
}

void CSVRender::Object::reloadAssets()
{
    update();
    updateMarker();
}

std::string CSVRender::Object::getReferenceId() const
{
    return mReferenceId.getRefIdString();
}

std::string CSVRender::Object::getReferenceableId() const
{
    return mReferenceableId.getRefIdString();
}

osg::ref_ptr<CSVRender::TagBase> CSVRender::Object::getTag() const
{
    return static_cast<CSVRender::TagBase*>(mBaseNode->getUserData());
}

bool CSVRender::Object::isEdited() const
{
    return mOverrideFlags;
}

void CSVRender::Object::setEdited(int flags)
{
    bool discard = mOverrideFlags & ~flags;
    int added = flags & ~mOverrideFlags;

    mOverrideFlags = flags;

    if (added & Override_Position)
        for (int i = 0; i < 3; ++i)
            mPositionOverride.pos[i] = getReference().mPos.pos[i];

    if (added & Override_Rotation)
        for (int i = 0; i < 3; ++i)
            mPositionOverride.rot[i] = getReference().mPos.rot[i];

    if (added & Override_Scale)
        mScaleOverride = getReference().mScale;

    if (discard)
        adjustTransform();
}

ESM::Position CSVRender::Object::getPosition() const
{
    ESM::Position position = getReference().mPos;

    if (mOverrideFlags & Override_Position)
        for (int i = 0; i < 3; ++i)
            position.pos[i] = mPositionOverride.pos[i];

    if (mOverrideFlags & Override_Rotation)
        for (int i = 0; i < 3; ++i)
            position.rot[i] = mPositionOverride.rot[i];

    return position;
}

float CSVRender::Object::getScale() const
{
    return (mOverrideFlags & Override_Scale) ? mScaleOverride : getReference().mScale;
}

void CSVRender::Object::setPosition(const float position[3])
{
    mOverrideFlags |= Override_Position;

    for (int i = 0; i < 3; ++i)
        mPositionOverride.pos[i] = position[i];

    adjustTransform();
}

void CSVRender::Object::setRotation(const float rotation[3])
{
    mOverrideFlags |= Override_Rotation;

    for (int i = 0; i < 3; ++i)
        mPositionOverride.rot[i] = rotation[i];

    adjustTransform();
}

void CSVRender::Object::setScale(float scale)
{
    mOverrideFlags |= Override_Scale;

    mScaleOverride = std::clamp(scale, 0.5f, 2.0f);

    adjustTransform();
}

void CSVRender::Object::setMarkerTransparency(float value)
{
    mMarkerTransparency = value;
    updateMarker();
}

void CSVRender::Object::apply(CSMWorld::CommandMacro& commands)
{
    const CSMWorld::RefCollection& collection = mData.getReferences();
    QAbstractItemModel* model = mData.getTableModel(CSMWorld::UniversalId::Type_References);

    int recordIndex = collection.getIndex(mReferenceId);

    if (mOverrideFlags & Override_Position)
    {
        // Do cell check first so positions can be compared
        const CSMWorld::CellRef& ref = collection.getRecord(recordIndex).get();

        if (CSMWorld::CellCoordinates::isExteriorCell(ref.mCell))
        {
            // Find cell index at new position
            std::pair<int, int> cellIndex
                = CSMWorld::CellCoordinates::coordinatesToCellIndex(mPositionOverride.pos[0], mPositionOverride.pos[1]);
            std::pair<int, int> originalIndex = ref.getCellIndex();

            int cellColumn = collection.findColumnIndex(
                static_cast<CSMWorld::Columns::ColumnId>(CSMWorld::Columns::ColumnId_Cell));
            int origCellColumn = collection.findColumnIndex(
                static_cast<CSMWorld::Columns::ColumnId>(CSMWorld::Columns::ColumnId_OriginalCell));

            if (cellIndex != originalIndex)
            {
                /// \todo figure out worldspace (not important until multiple worldspaces are supported)
                std::string origCellId = CSMWorld::CellCoordinates(originalIndex).getId("");
                std::string cellId = CSMWorld::CellCoordinates(cellIndex).getId("");

                commands.push(new CSMWorld::ModifyCommand(
                    *model, model->index(recordIndex, origCellColumn), QString::fromUtf8(origCellId.c_str())));
                commands.push(new CSMWorld::ModifyCommand(
                    *model, model->index(recordIndex, cellColumn), QString::fromUtf8(cellId.c_str())));
                // NOTE: refnum is not modified for moving a reference to another cell
            }
        }

        for (int i = 0; i < 3; ++i)
        {
            int column = collection.findColumnIndex(
                static_cast<CSMWorld::Columns::ColumnId>(CSMWorld::Columns::ColumnId_PositionXPos + i));

            commands.push(
                new CSMWorld::ModifyCommand(*model, model->index(recordIndex, column), mPositionOverride.pos[i]));
        }
    }

    if (mOverrideFlags & Override_Rotation)
    {
        for (int i = 0; i < 3; ++i)
        {
            int column = collection.findColumnIndex(
                static_cast<CSMWorld::Columns::ColumnId>(CSMWorld::Columns::ColumnId_PositionXRot + i));

            commands.push(new CSMWorld::ModifyCommand(
                *model, model->index(recordIndex, column), osg::RadiansToDegrees(mPositionOverride.rot[i])));
        }
    }

    if (mOverrideFlags & Override_Scale)
    {
        int column = collection.findColumnIndex(CSMWorld::Columns::ColumnId_Scale);

        commands.push(new CSMWorld::ModifyCommand(*model, model->index(recordIndex, column), mScaleOverride));
    }

    mOverrideFlags = 0;
}

void CSVRender::Object::setSubMode(int subMode)
{
    if (subMode != mSubMode)
    {
        mSubMode = subMode;
        updateMarker();
    }
}

void CSVRender::Object::reset()
{
    mOverrideFlags = 0;
    adjustTransform();
    updateMarker();
}
