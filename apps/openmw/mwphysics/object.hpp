#ifndef OPENMW_MWPHYSICS_OBJECT_H
#define OPENMW_MWPHYSICS_OBJECT_H

#include "ptrholder.hpp"

#include <LinearMath/btTransform.h>
#include <osg/Node>

#include <map>
#include <mutex>

#include <BulletDynamics/Dynamics/btDiscreteDynamicsWorld.h>

namespace Resource
{
    class BulletShapeInstance;
}

namespace MWPhysics
{
    class PhysicsTaskScheduler;

    class RigidBodyMotionState : public btMotionState
    {
    public:
        RigidBodyMotionState(const MWWorld::Ptr& ptr, MWPhysics::Object* obj);
        void getWorldTransform(btTransform& worldTrans) const override;
        void setWorldTransform(const btTransform& worldTrans) override;

    private:
        const MWWorld::Ptr mPtr;
        const MWPhysics::Object* mObj;
    };

    class Object final : public PtrHolder
    {
    public:
        Object(const MWWorld::Ptr& ptr, osg::ref_ptr<Resource::BulletShapeInstance> shapeInstance, osg::Quat rotation,
            int collisionType, PhysicsTaskScheduler* scheduler, bool forceDynamicRigidbody = false);
        ~Object() override;

        const Resource::BulletShapeInstance* getShapeInstance() const;
        btVector3 getRigidbodyPosition() const;
        btQuaternion getRigidbodyRotation() const;
        btVector3 getRigidbodyVelocity(osg::Vec3f offset) const;
        PhysicsTaskScheduler* getTaskScheduler() const { return mTaskScheduler; }
        void setScale(float scale);
        void setRotation(osg::Quat quat);
        void syncPositionFromRef();
        void commitPositionChange();
        void applyCentralForce(osg::Vec3f force);
        void applyImpulse(osg::Vec3f impulse, osg::Vec3f offset = osg::Vec3f(0.0f, 0.0f, 0.0f)) const;
        btTransform getTransform() const;
        /// Return solid flag. Not used by the object itself, true by default.
        bool isSolid() const;
        void setSolid(bool solid);
        bool isAnimated() const;
        bool isDynamicRigidbody() const { return mIsDynamicRigidbody; }
        /// @brief update object shape
        /// @return true if shape changed
        bool animateCollisionShapes();

    private:
        osg::ref_ptr<Resource::BulletShapeInstance> mShapeInstance;
        std::map<int, osg::NodePath> mRecIndexToNodePath;
        bool mSolid;
        btVector3 mScale;
        osg::Vec3f mPosition;
        osg::Quat mRotation;
        bool mScaleUpdatePending = false;
        bool mTransformUpdatePending = false;
        bool mIsDynamicRigidbody = false;
        mutable std::mutex mPositionMutex;
        PhysicsTaskScheduler* mTaskScheduler;
        std::unique_ptr<RigidBodyMotionState> mMotionState;
    };
}

#endif
