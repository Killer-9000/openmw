#include "bulletnifloader.hpp"

#include <cassert>
#include <sstream>
#include <tuple>
#include <variant>
#include <vector>

#include <BulletCollision/CollisionShapes/btBoxShape.h>
#include <BulletCollision/CollisionShapes/btCapsuleShape.h>
#include <BulletCollision/CollisionShapes/btConvexHullShape.h>
#include <BulletCollision/CollisionShapes/btShapeHull.h>
#include <BulletCollision/CollisionShapes/btSphereShape.h>
#include <BulletCollision/CollisionShapes/btTriangleMesh.h>

#include <components/debug/debuglog.hpp>

#include <components/misc/convert.hpp>

#include <components/misc/strings/algorithm.hpp>

#include <components/nif/data.hpp>
#include <components/nif/extra.hpp>
#include <components/nif/nifstream.hpp>
#include <components/nif/node.hpp>
#include <components/nif/parent.hpp>

#include <components/files/conversion.hpp>

namespace
{

    bool pathFileNameStartsWithX(const std::string& path)
    {
        const std::size_t slashpos = path.find_last_of("/\\");
        const std::size_t letterPos = slashpos == std::string::npos ? 0 : slashpos + 1;
        return letterPos < path.size() && (path[letterPos] == 'x' || path[letterPos] == 'X');
    }

    bool isTypeNiGeometry(int type)
    {
        switch (type)
        {
            case Nif::RC_NiTriShape:
            case Nif::RC_NiTriStrips:
            case Nif::RC_BSLODTriShape:
            case Nif::RC_BSSegmentedTriShape:
                return true;
        }
        return false;
    }

    bool isTypeTriShape(int type)
    {
        switch (type)
        {
            case Nif::RC_NiTriShape:
            case Nif::RC_BSLODTriShape:
            case Nif::RC_BSSegmentedTriShape:
                return true;
        }

        return false;
    }

    void prepareTriangleMesh(btTriangleMesh& mesh, const Nif::NiTriBasedGeomData& data)
    {
        // FIXME: copying vertices/indices individually is unreasonable
        const std::vector<osg::Vec3f>& vertices = data.mVertices;
        mesh.preallocateVertices(static_cast<int>(vertices.size()));
        for (const osg::Vec3f& vertex : vertices)
            mesh.findOrAddVertex(Misc::Convert::toBullet(vertex), false);

        mesh.preallocateIndices(static_cast<int>(data.mNumTriangles) * 3);
    }

    void fillTriangleMesh(btTriangleMesh& mesh, const Nif::NiTriShapeData& data)
    {
        prepareTriangleMesh(mesh, data);
        const std::vector<unsigned short>& triangles = data.mTriangles;
        for (std::size_t i = 0; i < triangles.size(); i += 3)
            mesh.addTriangleIndices(triangles[i + 0], triangles[i + 1], triangles[i + 2]);
    }

    std::unique_ptr<btCollisionShape> makeConvexHull(const Nif::NiTriBasedGeomData& data) {}

    void fillTriangleMesh(btTriangleMesh& mesh, const Nif::NiTriStripsData& data)
    {
        prepareTriangleMesh(mesh, data);
        for (const std::vector<unsigned short>& strip : data.mStrips)
        {
            if (strip.size() < 3)
                continue;

            unsigned short a;
            unsigned short b = strip[0];
            unsigned short c = strip[1];
            for (size_t i = 2; i < strip.size(); i++)
            {
                a = b;
                b = c;
                c = strip[i];
                if (a == b || b == c || a == c)
                    continue;
                if (i % 2 == 0)
                    mesh.addTriangleIndices(a, b, c);
                else
                    mesh.addTriangleIndices(a, c, b);
            }
        }
    }

    template <class Function>
    auto handleNiGeometry(const Nif::NiGeometry& geometry, Function&& function)
        -> decltype(function(static_cast<const Nif::NiTriShapeData&>(geometry.mData.get())))
    {
        if (isTypeTriShape(geometry.recType))
        {
            auto data = static_cast<const Nif::NiTriShapeData*>(geometry.mData.getPtr());
            if (data->mTriangles.empty())
                return {};

            return function(static_cast<const Nif::NiTriShapeData&>(*data));
        }

        if (geometry.recType == Nif::RC_NiTriStrips)
        {
            auto data = static_cast<const Nif::NiTriStripsData*>(geometry.mData.getPtr());
            if (data->mStrips.empty())
                return {};

            return function(static_cast<const Nif::NiTriStripsData&>(*data));
        }

        return {};
    }

    bool fillConvexHull(const Nif::NiGeometry& geometry, btConvexHullShape* shape)
    {
        return handleNiGeometry(geometry, [&](const auto& data) {
            // Fill in all the hull points
            const std::vector<osg::Vec3f>& vertices = data.mVertices;
            for (const osg::Vec3f& vertex : vertices)
                shape->addPoint(Misc::Convert::toBullet(vertex));

            // Return value has no meaning, it's there since handleNiGeometry doesn't work with void
            return true;

            // This might(?) be more performant, but it avoids an explicit call to Misc::Convert::toBullet(vertex) which
            // can break in the future
            /*auto shape = std::make_unique<btConvexHullShape>(
                (const btScalar*)bulletVertices.data(), bulletVertices.size(), sizeof(btVector3));*/
        });
    }

    NifBullet::ConvexHullShapePtr optimiseConvexHull(btConvexHullShape* shape, btVector3& originOffsetOut)
    {
        // Optimising hull, based on Ed Welch's snippet from
        // https://www.gamedev.net/forums/topic/691208-build-a-convex-hull-from-a-given-mesh-in-bullet/
        // btShapeHull is in aux class that's meant to simplify covex shape down to a reasonable amount of points,
        // although it is not entirely clear what IS that reasonable amount of points and if its a fixed one or not.
        //
        // shape->optimizeConvexHull() results in the more complex hull so using this method instead
        // shape->setMargin(0);
        btShapeHull hull(shape);
        hull.buildHull(0);

        // An naive way of approximating shape's center of volume. Depsite its imprecision - center is guaranteed to be
        // within the shape.
        // Loop through all the vertices, find their average position

        // save the offset to mOriginOffset
        auto vertices = hull.getVertexPointer();
        btVector3 mean = btVector3(0, 0, 0);
        for (size_t i = 0; i < hull.numVertices(); i++)
        {
            mean += vertices[i];
        }
        mean /= hull.numVertices();
        originOffsetOut = mean;

        // Loop through vertices again and shift them so the calculated center is at the origin
        std::vector<btVector3> adjustedVertices;
        adjustedVertices.resize(hull.numVertices());
        for (size_t i = 0; i < hull.numVertices(); i++)
        {
            adjustedVertices[i] = vertices[i] - mean;
        }

        auto optimisedShape = NifBullet::ConvexHullShapePtr(
            new btConvexHullShape((const btScalar*)adjustedVertices.data(), hull.numVertices(), sizeof(btVector3)));

        // This is only necessary for the proper debug draw display, it will not affect the collision performance.
        // optimisedShape->initializePolyhedralFeatures();
        // optimisedShape->setMargin(Constants::UnitsPerMeter * 0.04);
        return optimisedShape;
    }

    std::unique_ptr<btTriangleMesh> makeTriangleMesh(const Nif::NiGeometry& geometry)
    {
        return handleNiGeometry(geometry, [&](const auto& data) {
            auto mesh = std::make_unique<btTriangleMesh>();
            fillTriangleMesh(*mesh, data);
            return mesh;
        });
    }

}

namespace NifBullet
{

    osg::ref_ptr<Resource::BulletShape> BulletNifLoader::load(Nif::FileView nif, bool generateConvexHull)
    {
        mShape = new Resource::BulletShape;

        mCompoundShape.reset();
        mAvoidCompoundShape.reset();
        mConvexHullShape.reset();
        mGenerateConvexHull = generateConvexHull;

        mShape->mFileHash = nif.getHash();

        const size_t numRoots = nif.numRoots();
        std::vector<const Nif::NiAVObject*> roots;
        for (size_t i = 0; i < numRoots; ++i)
        {
            const Nif::Record* r = nif.getRoot(i);
            if (!r)
                continue;
            const Nif::NiAVObject* node = dynamic_cast<const Nif::NiAVObject*>(r);
            if (node)
                roots.emplace_back(node);
        }
        mShape->mFileName = Files::pathToUnicodeString(nif.getFilename());
        if (roots.empty())
        {
            warn("Found no root nodes in NIF file " + mShape->mFileName);
            return mShape;
        }

        for (const Nif::NiAVObject* node : roots)
            if (findBoundingBox(*node))
                break;

        HandleNodeArgs args;

        // files with the name convention xmodel.nif usually have keyframes stored in a separate file xmodel.kf (see
        // Animation::addAnimSource). assume all nodes in the file will be animated
        // TODO: investigate whether this should and could be optimized.
        args.mAnimated = pathFileNameStartsWithX(mShape->mFileName);

        for (const Nif::NiAVObject* node : roots)
            handleRoot(nif, *node, args);

        // To do: support collision shape primitives without putting them inside compound shapes,
        // so they will work for rigidbodies properly.
        // Or rather implement CCD for compoundshapes, since compound shapes will be needed anyway
        if (mConvexHullShape)
        {
            mShape->mCollisionShape = optimiseConvexHull(mConvexHullShape.get(), mOriginOffset);
            mShape->mOriginOffset = mOriginOffset;
        }
        else if (mCompoundShape)
            mShape->mCollisionShape = std::move(mCompoundShape);

        if (mAvoidCompoundShape)
            mShape->mAvoidCollisionShape = std::move(mAvoidCompoundShape);

        return mShape;
    }

    // Find a bounding box in the node hierarchy to use for actor collision
    bool BulletNifLoader::findBoundingBox(const Nif::NiAVObject& node)
    {
        if (Misc::StringUtils::ciEqual(node.mName, "Bounding Box"))
        {
            if (node.mBounds.mType == Nif::BoundingVolume::Type::BOX_BV)
            {
                mShape->mCollisionBox.mExtents = node.mBounds.mBox.mExtents;
                mShape->mCollisionBox.mCenter = node.mBounds.mBox.mCenter;
            }
            else
            {
                warn("Invalid Bounding Box node bounds in file " + mShape->mFileName);
            }
            return true;
        }

        if (auto ninode = dynamic_cast<const Nif::NiNode*>(&node))
            for (const auto& child : ninode->mChildren)
                if (!child.empty() && findBoundingBox(child.get()))
                    return true;

        return false;
    }

    void BulletNifLoader::handleRoot(Nif::FileView nif, const Nif::NiAVObject& node, HandleNodeArgs args)
    {
        // Gamebryo/Bethbryo meshes
        if (nif.getVersion() >= Nif::NIFStream::generateVersion(10, 0, 1, 0))
        {
            // Handle BSXFlags
            const Nif::NiIntegerExtraData* bsxFlags = nullptr;
            for (const auto& e : node.getExtraList())
            {
                if (e->recType == Nif::RC_BSXFlags)
                {
                    bsxFlags = static_cast<const Nif::NiIntegerExtraData*>(e.getPtr());
                    break;
                }
            }

            // Collision flag
            if (!bsxFlags || !(bsxFlags->mData & 2))
                return;

            // Editor marker flag
            if (bsxFlags->mData & 32)
                args.mHasMarkers = true;

            // FIXME: hack, using rendered geometry instead of Bethesda Havok data
            args.mAutogenerated = true;
        }
        // Pre-Gamebryo meshes
        else
        {
            // Handle RootCollisionNode
            const Nif::NiNode* colNode = nullptr;
            if (const Nif::NiNode* ninode = dynamic_cast<const Nif::NiNode*>(&node))
            {
                for (const auto& child : ninode->mChildren)
                {
                    if (!child.empty() && child.getPtr()->recType == Nif::RC_RootCollisionNode)
                    {
                        colNode = static_cast<const Nif::NiNode*>(child.getPtr());
                        break;
                    }
                }
            }

            args.mAutogenerated = colNode == nullptr;

            // Check for extra data
            for (const auto& e : node.getExtraList())
            {
                if (e->recType == Nif::RC_NiStringExtraData)
                {
                    // String markers may contain important information
                    // affecting the entire subtree of this node
                    auto sd = static_cast<const Nif::NiStringExtraData*>(e.getPtr());

                    // Editor marker flag
                    if (sd->mData == "MRK")
                        args.mHasTriMarkers = true;
                    else if (Misc::StringUtils::ciStartsWith(sd->mData, "NC"))
                    {
                        // NC prefix is case-insensitive but the second C in NCC flag needs be uppercase.

                        // Collide only with camera.
                        if (sd->mData.length() > 2 && sd->mData[2] == 'C')
                            mShape->mVisualCollisionType = Resource::VisualCollisionType::Camera;
                        // No collision.
                        else
                            mShape->mVisualCollisionType = Resource::VisualCollisionType::Default;
                    }
                }
            }

            // FIXME: BulletNifLoader should never have to provide rendered geometry for camera collision
            if (colNode && colNode->mChildren.empty())
            {
                args.mAutogenerated = true;
                mShape->mVisualCollisionType = Resource::VisualCollisionType::Camera;
            }
        }

        handleNode(node, nullptr, args);
    }

    void BulletNifLoader::handleNode(const Nif::NiAVObject& node, const Nif::Parent* parent, HandleNodeArgs args)
    {
        // TODO: allow on-the fly collision switching via toggling this flag
        if (node.recType == Nif::RC_NiCollisionSwitch && !node.collisionActive())
            return;

        for (Nif::NiTimeControllerPtr ctrl = node.mController; !ctrl.empty(); ctrl = ctrl->mNext)
        {
            if (args.mAnimated)
                break;
            if (!ctrl->isActive())
                continue;
            switch (ctrl->recType)
            {
                case Nif::RC_NiKeyframeController:
                case Nif::RC_NiPathController:
                case Nif::RC_NiRollController:
                    args.mAnimated = true;
                    break;
                default:
                    continue;
            }
        }

        if (node.recType == Nif::RC_RootCollisionNode)
        {
            if (args.mAutogenerated)
            {
                // Encountered a RootCollisionNode inside an autogenerated mesh.

                // We treat empty RootCollisionNodes as NCC flag (set collisionType to `Camera`)
                // and generate the camera collision shape based on rendered geometry.
                if (mShape->mVisualCollisionType == Resource::VisualCollisionType::Camera)
                    return;

                // Otherwise we'll want to notify the user.
                Log(Debug::Info) << "RootCollisionNode is not attached to the root node in " << mShape->mFileName
                                 << ". Treating it as a common NiTriShape.";
            }
            else
            {
                args.mIsCollisionNode = true;
            }
        }

        // Don't collide with AvoidNode shapes
        if (node.recType == Nif::RC_AvoidNode)
            args.mAvoid = true;

        if ((args.mAutogenerated || args.mIsCollisionNode) && isTypeNiGeometry(node.recType))
            handleNiTriShape(static_cast<const Nif::NiGeometry&>(node), parent, args);

        // For NiNodes, loop through children
        if (const Nif::NiNode* ninode = dynamic_cast<const Nif::NiNode*>(&node))
        {
            const Nif::Parent currentParent{ *ninode, parent };
            for (const auto& child : ninode->mChildren)
            {
                if (child.empty())
                    continue;

                assert(std::find(child->mParents.begin(), child->mParents.end(), ninode) != child->mParents.end());
                handleNode(child.get(), &currentParent, args);
            }
        }
    }

    void BulletNifLoader::handleNiTriShape(
        const Nif::NiGeometry& niGeometry, const Nif::Parent* nodeParent, HandleNodeArgs args)
    {
        // This flag comes from BSXFlags
        if (args.mHasMarkers && Misc::StringUtils::ciStartsWith(niGeometry.mName, "EditorMarker"))
            return;

        // This flag comes from Morrowind
        if (args.mHasTriMarkers && Misc::StringUtils::ciStartsWith(niGeometry.mName, "Tri EditorMarker"))
            return;

        if (niGeometry.mData.empty() || niGeometry.mData->mVertices.empty())
            return;

        if (!niGeometry.mSkin.empty())
            args.mAnimated = false;
        // TODO: handle NiSkinPartition
        if (mGenerateConvexHull)
        {
            // Adding this submesh vertices to the cumulative convex hull
            // Works for dynamic rigidbodies
            if (!mConvexHullShape)
                mConvexHullShape.reset(new btConvexHullShape);
            fillConvexHull(niGeometry, mConvexHullShape.get());
        }
        else
        {
            // Adding this submesh as a concave mesh collider to cumulative compound collider
            // Note convex meshes don't work for dynamic rigidbodies. Compound colliders work but
            // have poor collision behaviour if used for dynamic rigidbodies, so should be avoided in those cases.
            auto childMesh = makeTriangleMesh(niGeometry);
            if (childMesh == nullptr || childMesh->getNumTriangles() == 0)
                return;
            auto childShape = std::make_unique<Resource::TriangleMeshShape>(childMesh.get(), true);
            std::ignore = childMesh.release();

            osg::Matrixf transform = niGeometry.mTransform.toMatrix();
            for (const Nif::Parent* parent = nodeParent; parent != nullptr; parent = parent->mParent)
                transform *= parent->mNiNode.mTransform.toMatrix();
            childShape->setLocalScaling(Misc::Convert::toBullet(transform.getScale()));
            transform.orthoNormalize(transform);

            btTransform trans;
            trans.setOrigin(Misc::Convert::toBullet(transform.getTrans()));
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    trans.getBasis()[i][j] = transform(j, i);

            if (!args.mAvoid)
            {
                if (!mCompoundShape)
                    mCompoundShape.reset(new btCompoundShape);

                if (args.mAnimated)
                    mShape->mAnimatedShapes.emplace(niGeometry.recIndex, mCompoundShape->getNumChildShapes());
                mCompoundShape->addChildShape(trans, childShape.get());
            }
            else
            {
                if (!mAvoidCompoundShape)
                    mAvoidCompoundShape.reset(new btCompoundShape);
                mAvoidCompoundShape->addChildShape(trans, childShape.get());
            }

            std::ignore = childShape.release();
        }
    }

} // namespace NifBullet
