#include "object.hpp"
#include "mtphysics.hpp"

#include <components/bullethelpers/collisionobject.hpp>
#include <components/debug/debuglog.hpp>
#include <components/misc/convert.hpp>
#include <components/nifosg/particle.hpp>
#include <components/resource/bulletshape.hpp>
#include <components/sceneutil/positionattitudetransform.hpp>

#include <BulletCollision/CollisionShapes/btCapsuleShape.h>
#include <BulletCollision/CollisionShapes/btCompoundShape.h>

#include <BulletDynamics/Dynamics/btDiscreteDynamicsWorld.h>
#include <BulletDynamics/Dynamics/btRigidBody.h>

#include <LinearMath/btTransform.h>

#include "closestnotmerayresultcallback.hpp"

namespace MWPhysics
{
    RigidBodyMotionState::RigidBodyMotionState(const MWWorld::Ptr& ptr, MWPhysics::Object* obj)
        : mPtr(ptr)
        , mObj(obj)
    {
    }
    void RigidBodyMotionState::getWorldTransform(btTransform& worldTrans) const
    {
        // This runs the first time collider appear in the world
        // ESM::Position t = mPtr.getCellRef().getPosition();
        // ESM::Position t = mPtr.getRefData().getPosition();
        auto node = mPtr.getRefData().getBaseNode();

        // auto bulltePos = Misc::Convert::toBullet(t.asVec3());
        // auto bulletRot = Misc::Convert::makeBulletQuaternion(t.rot);

        // Get a center of mass offset from the mesh origin and adjust the location accordingly
        auto originOffset = mObj->getShapeInstance()->mOriginOffset;
        auto rot = node->getAttitude();
        osg::Vec3 rotatedOffset = rot * Misc::Convert::toOsg(originOffset);

        btVector3 bulletPos = Misc::Convert::toBullet(node->getPosition() + rotatedOffset);
        btQuaternion bulletRot = Misc::Convert::toBullet(node->getAttitude());

        worldTrans.setOrigin(bulletPos);
        // worldTrans.setOrigin(bulletPos);
        worldTrans.setRotation(bulletRot);
    }
    void RigidBodyMotionState::setWorldTransform(const btTransform& worldTrans)
    {
        // This MIGHT be running in a child thread if we use multithreaded Bullet.
        // Unfortunately rendering system only runs in the main thread, so it is possible that changing node position
        // here will be in conflict with rendering system. Although this class in general should still overpower it, it
        // might be possible that things will break if the main thread will remove the node while this is still trying
        // to change its position. Probably need to request rendering position change here under an exclusive object
        // mutex and then renderer renders it under a shared mutex. Should contain all the mutex schenanigans here
        // though, so don't expose thread usafe fields, keep them private, expose a function that will be thread-safe
        // and will be locked under a shared mutex for reading.
        if (!mObj)
        {
            Log(Debug::Warning) << "No object pointer, why?";
        }
        auto pos = Misc::Convert::toOsg(worldTrans.getOrigin());
        auto rot = Misc::Convert::toOsg(worldTrans.getRotation());
        auto rotVec = rot.asVec3();

        // Position of the dynamic objects currently does not affect their cell reference position
        auto originalPos = mPtr.getRefData().getPosition().asVec3();
        if (abs((pos - originalPos).z()) > Constants::UnitsPerMeter * 50)
        {
            // Resets object position to its original cell ref position
            // Doesnt preserve original rotation, because im lazy.
            btTransform originalWt;
            auto originOffset = mObj->getShapeInstance()->mOriginOffset;
            originalWt.setOrigin(Misc::Convert::toBullet(originalPos) + originOffset);
            originalWt.setRotation(worldTrans.getRotation());
            mObj->getCollisionObject()->setWorldTransform(originalWt);
            mObj->getCollisionObject()->setActivationState(WANTS_DEACTIVATION);
            setWorldTransform(originalWt);
        }
        else
        {
            auto originOffset = Misc::Convert::toOsg(mObj->getShapeInstance()->mOriginOffset);
            pos -= (rot * originOffset);
            if (mPtr.getRefData().getBaseNode())
            {
                mPtr.getRefData().getBaseNode()->setPosition(pos);
                mPtr.getRefData().getBaseNode()->setAttitude(rot);
            }
        }
    }

    Object::Object(const MWWorld::Ptr& ptr, osg::ref_ptr<Resource::BulletShapeInstance> shapeInstance,
        osg::Quat rotation, int collisionType, PhysicsTaskScheduler* scheduler, bool forceDynamicRigidbody)
        : PtrHolder(ptr, osg::Vec3f())
        , mShapeInstance(std::move(shapeInstance))
        , mSolid(true)
        , mScale(ptr.getCellRef().getScale(), ptr.getCellRef().getScale(), ptr.getCellRef().getScale())
        , mPosition(ptr.getRefData().getPosition().asVec3())
        , mRotation(rotation)
        , mTaskScheduler(scheduler)
    {
        // CHECK THIS!! This is where physics objects are added to the collision world
        // Collision object is akin to rigidbody it seems, rigidbody literally directly inherits from it, so we should
        // be able to replace this with the rigidbody harmlessly

        // 0 mass means that this rigidbody will not be dynamically simulated. It will be a static or a kinematic (if
        // moved) rigidbody.
        btScalar mass = 0.0f;

        if (forceDynamicRigidbody)
        {

            // Guesstimate mass using bounding sphere, there might be a more precise way though.
            btVector3 center;
            btScalar radius;

            shapeInstance->mCollisionShape->getBoundingSphere(center, radius);
            float volume = (4 / 3) * 3.1416 * powf(radius / Constants::UnitsPerMeter, 3);
            float density = 0.75; // A magic number
            // Bullet docs and forum posts suggest that large mass
            // ratios are undesirable, so limiting masses here.
            mass = std::clamp(volume * density, 0.5f, 100.0f);
            mIsDynamicRigidbody = true;

            Log(Debug::Info) << "Guesstimated mass of a " << ptr.getBase()->mRef.getRefId() << " to be " << mass;
        }

        // Constructing rigidbody
        auto inertia = btVector3(0.0f, 0.0f, 0.0f);
        mShapeInstance->mCollisionShape.get()->calculateLocalInertia(mass, inertia);

        mMotionState = std::make_unique<RigidBodyMotionState>(ptr, this); // don't forget to store this

        btRigidBody::btRigidBodyConstructionInfo constructionInfo(
            mass, mMotionState.get(), mShapeInstance->mCollisionShape.get());

        constructionInfo.m_localInertia = inertia;
        constructionInfo.m_friction = 0.75f;
        constructionInfo.m_rollingFriction = 0.5f;
        constructionInfo.m_spinningFriction = 0.5f;
        constructionInfo.m_restitution = 0.5f;
        constructionInfo.m_angularDamping = 0.05f;
        constructionInfo.m_linearSleepingThreshold = Constants::UnitsPerMeter * 0.1;

        auto rBody = std::make_unique<btRigidBody>(constructionInfo);

        // Turn on continuous collision detection for dynamici rigidbodies
        rBody->setCcdMotionThreshold(0.0001);
        rBody->setCcdSweptSphereRadius(Constants::UnitsPerMeter * 0.03);
        /*btVector3 c;
        btScalar r;
        rBody->getCollisionShape()->getBoundingSphere(c, r);*/

        // Most likely this will do nothing since transform will be set based on the scene ref transform inside
        // motionstate
        // rBody->setWorldTransform(btTransform(Misc::Convert::toBullet(rotation), Misc::Convert::toBullet(mPosition)));

        /*mCollisionObject = BulletHelpers::makeCollisionObject(mShapeInstance->mCollisionShape.get(),
            Misc::Convert::toBullet(mPosition), Misc::Convert::toBullet(rotation));*/
        rBody->setUserPointer(this);
        rBody->setActivationState(WANTS_DEACTIVATION); // Deactivated at spawn

        mShapeInstance->setLocalScaling(mScale);

        if (mIsDynamicRigidbody)
        {
            mTaskScheduler->addRigidBody(rBody.get(), CollisionType_Default,
                CollisionType_HeightMap | CollisionType_Projectile | CollisionType_World | CollisionType_Default
                    | CollisionType_Door);
        }
        else
        {
            mTaskScheduler->addRigidBody(rBody.get(), collisionType,
                CollisionType_Actor | CollisionType_HeightMap | CollisionType_Projectile | CollisionType_Default);
        }

        rBody->setCollisionFlags(rBody->getCollisionFlags() | btCollisionObject::CF_CUSTOM_MATERIAL_CALLBACK);
        mCollisionObject = std::move(rBody);
    }

    Object::~Object()
    {
        mTaskScheduler->removeCollisionObject(mCollisionObject.get());
    }

    const Resource::BulletShapeInstance* Object::getShapeInstance() const
    {
        return mShapeInstance.get();
    }

    btVector3 Object::getRigidbodyPosition() const
    {
        // Ideally should be done only when the simulation is NOT stepping, appropriate mutex is available in
        // mTaskScheduler
        if (!isDynamicRigidbody())
            return btVector3();
        auto rBody = static_cast<const btRigidBody*>(mCollisionObject.get());
        auto trans = rBody->getWorldTransform();
        return trans.getOrigin();
    }

    btQuaternion Object::getRigidbodyRotation() const
    {
        // Ideally should be done only when the simulation is NOT stepping, appropriate mutex is available in
        // mTaskScheduler

        if (!isDynamicRigidbody())
            return btQuaternion();
        auto rBody = static_cast<const btRigidBody*>(mCollisionObject.get());
        auto trans = rBody->getWorldTransform();
        return trans.getRotation();
    }

    btVector3 Object::getRigidbodyVelocity(osg::Vec3f offset) const
    {
        // Ideally should be done only when the simulation is NOT stepping, appropriate mutex is available in
        // mTaskScheduler
        if (!isDynamicRigidbody())
            return btVector3();
        auto rBody = static_cast<const btRigidBody*>(mCollisionObject.get());
        return rBody->getVelocityInLocalPoint(Misc::Convert::toBullet(offset));
    }

    void Object::setScale(float scale)
    {
        std::unique_lock<std::mutex> lock(mPositionMutex);
        mScale = { scale, scale, scale };
        mScaleUpdatePending = true;
    }

    void Object::setRotation(osg::Quat quat)
    {
        std::unique_lock<std::mutex> lock(mPositionMutex);
        mRotation = quat;
        mTransformUpdatePending = true;
    }

    void Object::syncPositionFromRef()
    {
        std::unique_lock<std::mutex> lock(mPositionMutex);
        // Need to account for the origin offset here, only important for dynamic rigidbodies
        auto originOffset = Misc::Convert::toOsg(mShapeInstance->mOriginOffset);
        auto rotatedOriginOffset = mRotation * originOffset;
        mPosition = mPtr.getRefData().getPosition().asVec3() + rotatedOriginOffset;

        mTransformUpdatePending = true;
    }

    void Object::commitPositionChange()
    {
        std::unique_lock<std::mutex> lock(mPositionMutex);
        if (mScaleUpdatePending)
        {
            mShapeInstance->setLocalScaling(mScale);
            mScaleUpdatePending = false;
        }
        if (mTransformUpdatePending)
        {
            btTransform trans;
            trans.setOrigin(Misc::Convert::toBullet(mPosition));
            trans.setRotation(Misc::Convert::toBullet(mRotation));
            mCollisionObject->setWorldTransform(trans);
            mTransformUpdatePending = false;
        }
    }

    void Object::applyCentralForce(osg::Vec3f force)
    {
        if (!isDynamicRigidbody())
            return;
        std::unique_lock<std::mutex> lock(mPositionMutex);
        auto rigidBody = dynamic_cast<btRigidBody*>(mCollisionObject.get());
        if (rigidBody)
            rigidBody->applyCentralForce(Misc::Convert::toBullet(force));
    }

    void Object::applyImpulse(osg::Vec3f impulse, osg::Vec3f offset) const
    {
        // This should not be done while simulation is stepping (shared collisionworldmutex), but
        // when its not stepping per-object mutex should be used, so its worth moving this method to
        // mtphysics.cpp ?
        std::unique_lock<std::mutex> lock(mPositionMutex);
        auto rigidBody = static_cast<btRigidBody*>(mCollisionObject.get());
        if (rigidBody)
        {
            rigidBody->activate(true);
            rigidBody->applyImpulse(Misc::Convert::toBullet(impulse), Misc::Convert::toBullet(offset));
        }
    }

    btTransform Object::getTransform() const
    {
        std::unique_lock<std::mutex> lock(mPositionMutex);
        btTransform trans;
        trans.setOrigin(Misc::Convert::toBullet(mPosition));
        trans.setRotation(Misc::Convert::toBullet(mRotation));
        return trans;
    }

    bool Object::isSolid() const
    {
        return mSolid;
    }

    void Object::setSolid(bool solid)
    {
        mSolid = solid;
    }

    bool Object::isAnimated() const
    {
        return mShapeInstance->isAnimated();
    }

    bool Object::animateCollisionShapes()
    {
        if (mShapeInstance->mAnimatedShapes.empty())
            return false;

        assert(mShapeInstance->mCollisionShape->isCompound());

        btCompoundShape* compound = static_cast<btCompoundShape*>(mShapeInstance->mCollisionShape.get());
        bool result = false;
        for (const auto& [recIndex, shapeIndex] : mShapeInstance->mAnimatedShapes)
        {
            auto nodePathFound = mRecIndexToNodePath.find(recIndex);
            if (nodePathFound == mRecIndexToNodePath.end())
            {
                NifOsg::FindGroupByRecIndex visitor(recIndex);
                mPtr.getRefData().getBaseNode()->accept(visitor);
                if (!visitor.mFound)
                {
                    Log(Debug::Warning) << "Warning: animateCollisionShapes can't find node " << recIndex << " for "
                                        << mPtr.getCellRef().getRefId();

                    // Remove nonexistent nodes from animated shapes map and early out
                    mShapeInstance->mAnimatedShapes.erase(recIndex);
                    return false;
                }
                osg::NodePath nodePath = visitor.mFoundPath;
                nodePath.erase(nodePath.begin());
                nodePathFound = mRecIndexToNodePath.emplace(recIndex, nodePath).first;
            }

            osg::NodePath& nodePath = nodePathFound->second;
            osg::Matrixf matrix = osg::computeLocalToWorld(nodePath);
            matrix.orthoNormalize(matrix);

            btTransform transform;
            transform.setOrigin(Misc::Convert::toBullet(matrix.getTrans()) * compound->getLocalScaling());
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    transform.getBasis()[i][j] = matrix(j, i); // NB column/row major difference

            // Note: we can not apply scaling here for now since we treat scaled shapes
            // as new shapes (btScaledBvhTriangleMeshShape) with 1.0 scale for now
            if (!(transform == compound->getChildTransform(shapeIndex)))
            {
                compound->updateChildTransform(shapeIndex, transform);
                result = true;
            }
        }
        return result;
    }
}
