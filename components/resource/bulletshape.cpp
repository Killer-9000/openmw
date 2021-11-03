#include "bulletshape.hpp"

#include <stdexcept>
#include <string>

#include <BulletCollision/CollisionShapes/btBoxShape.h>
#include <BulletCollision/CollisionShapes/btCompoundShape.h>
#include <BulletCollision/CollisionShapes/btConvexHullShape.h>
#include <BulletCollision/CollisionShapes/btConvexPolyhedron.h>
#include <BulletCollision/CollisionShapes/btHeightfieldTerrainShape.h>
#include <BulletCollision/CollisionShapes/btScaledBvhTriangleMeshShape.h>
#include <BulletCollision/CollisionShapes/btTriangleMesh.h>

#include <components/settings/settings.hpp>

namespace
{
    bool allTrisOrientedOutward(const btIndexedMesh& mesh)
    {
        const auto* vertices = reinterpret_cast<const btVector3*>(mesh.m_vertexBase);
        const auto* indices  = reinterpret_cast<const short int*>(mesh.m_triangleIndexBase);

        // Mesh origin is not always the geometric center of the shape. Translate all vertices to avoid false positives.
        btVector3 centerOffset { 0, 0, 0 };
        for (int i = 0; i < mesh.m_numVertices; i++)
            centerOffset += vertices[i];
        centerOffset /= mesh.m_numVertices;

        for (int i = 0; i < mesh.m_numTriangles; i++)
        {
            const btVector3 p1 = vertices[indices[3*i+0]] + centerOffset;
            const btVector3 p2 = vertices[indices[3*i+1]] + centerOffset;
            const btVector3 p3 = vertices[indices[3*i+2]] + centerOffset;

            const btVector3 normal = btCross(p2 - p1, p3 - p1);
            const btVector3 center = (p1 + p2 + p3) / 3;
            if (btDot(normal, center) < -0.0f)
                return false;
        }
        return true;
    }
}

namespace Resource
{
namespace
{
    CollisionShapePtr duplicateCollisionShape(const btCollisionShape *shape)
    {
        if (shape == nullptr)
            return nullptr;

        if (shape->isCompound())
        {
            const btCompoundShape *comp = static_cast<const btCompoundShape*>(shape);
            std::unique_ptr<btCompoundShape, DeleteCollisionShape> newShape(new btCompoundShape);

            for (int i = 0, n = comp->getNumChildShapes(); i < n; ++i)
            {
                auto child = duplicateCollisionShape(comp->getChildShape(i));
                const btTransform& trans = comp->getChildTransform(i);
                newShape->addChildShape(trans, child.release());
            }

            return newShape;
        }

        if (shape->getShapeType() == TRIANGLE_MESH_SHAPE_PROXYTYPE)
        {
            const btBvhTriangleMeshShape* trishape = static_cast<const btBvhTriangleMeshShape*>(shape);
            return CollisionShapePtr(new btScaledBvhTriangleMeshShape(const_cast<btBvhTriangleMeshShape*>(trishape), btVector3(1.f, 1.f, 1.f)));
        }

        if (shape->getShapeType() == CONVEX_HULL_SHAPE_PROXYTYPE)
        {
            const auto* hull = static_cast<const btConvexHullShape*>(shape);
            const auto* verts = hull->getUnscaledPoints();
            auto* newShape = new btConvexHullShape();
            for (int i = 0; i < hull->getNumVertices(); i++)
                newShape->addPoint(verts[i]);
            newShape->optimizeConvexHull();
            newShape->initializePolyhedralFeatures();
            return  CollisionShapePtr(newShape);
        }

        if (shape->getShapeType() == BOX_SHAPE_PROXYTYPE)
        {
            const btBoxShape* boxshape = static_cast<const btBoxShape*>(shape);
            return CollisionShapePtr(new btBoxShape(*boxshape));
        }

        if (shape->getShapeType() == TERRAIN_SHAPE_PROXYTYPE)
            return CollisionShapePtr(new btHeightfieldTerrainShape(static_cast<const btHeightfieldTerrainShape&>(*shape)));

        throw std::logic_error(std::string("Unhandled Bullet shape duplication: ") + shape->getName());
    }

    void deleteShape(btCollisionShape* shape)
    {
        if (shape->isCompound())
        {
            btCompoundShape* compound = static_cast<btCompoundShape*>(shape);
            for (int i = 0, n = compound->getNumChildShapes(); i < n; i++)
                if (btCollisionShape* child = compound->getChildShape(i))
                    deleteShape(child);
        }

        delete shape;
    }
}

void DeleteCollisionShape::operator()(btCollisionShape* shape) const
{
    deleteShape(shape);
}

BulletShape::BulletShape(const BulletShape &copy, const osg::CopyOp &copyop)
    : mCollisionShape(duplicateCollisionShape(copy.mCollisionShape.get()))
    , mAvoidCollisionShape(duplicateCollisionShape(copy.mAvoidCollisionShape.get()))
    , mCollisionBox(copy.mCollisionBox)
    , mAnimatedShapes(copy.mAnimatedShapes)
    , mFileName(copy.mFileName)
    , mFileHash(copy.mFileHash)
{
}

void BulletShape::setLocalScaling(const btVector3& scale)
{
    mCollisionShape->setLocalScaling(scale);
    if (mCollisionShape->getShapeType() == CONVEX_HULL_SHAPE_PROXYTYPE)
        static_cast<btConvexHullShape*>(mCollisionShape.get())->initializePolyhedralFeatures();
    if (mAvoidCollisionShape)
    {
        mAvoidCollisionShape->setLocalScaling(scale);
        if (mAvoidCollisionShape->getShapeType() == CONVEX_HULL_SHAPE_PROXYTYPE)
            static_cast<btConvexHullShape*>(mAvoidCollisionShape.get())->initializePolyhedralFeatures();
    }
}

osg::ref_ptr<BulletShapeInstance> makeInstance(osg::ref_ptr<const BulletShape> source)
{
    return {new BulletShapeInstance(std::move(source))};
}

BulletShapeInstance::BulletShapeInstance(osg::ref_ptr<const BulletShape> source)
    : mSource(std::move(source))
{
    mCollisionBox = mSource->mCollisionBox;
    mAnimatedShapes = mSource->mAnimatedShapes;
    mCollisionShape = duplicateCollisionShape(mSource->mCollisionShape.get());
    mAvoidCollisionShape = duplicateCollisionShape(mSource->mAvoidCollisionShape.get());
}

CollisionShapePtr createShapeFromMesh(btTriangleMesh* mesh, bool useQuantizedAabbCompression)
{
    static const bool useConvex = Settings::Manager::getBool("use optimized shapes", "Physics");

    const auto& trimesh = mesh->getIndexedMeshArray()[0]; // btTriangleMesh uses only 1 indexed mesh

    if (useConvex && allTrisOrientedOutward(trimesh))
    {
        const auto* vertices = reinterpret_cast<const btScalar*>(trimesh.m_vertexBase);
        const auto numVertices = trimesh.m_numVertices;

        auto cvMesh = std::make_unique<btConvexHullShape>(vertices, numVertices);
        cvMesh->optimizeConvexHull();
        cvMesh->initializePolyhedralFeatures();

        delete mesh;
        return CollisionShapePtr(cvMesh.release());
    }
    return CollisionShapePtr(new Resource::TriangleMeshShape(mesh, useQuantizedAabbCompression));
}

}
