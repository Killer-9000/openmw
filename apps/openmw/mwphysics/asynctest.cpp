#include <BulletCollision/CollisionShapes/btSphereShape.h>
#include <BulletCollision/CollisionDispatch/btCollisionWorld.h>

#include <components/misc/convert.hpp>

#include "asynctest.hpp"
#include "collisiontype.hpp"
#include "raycasting.hpp"

namespace
{
    const auto assignResult = [](MWPhysics::AsyncRayTestTask& job, auto cb)
    {
        MWPhysics::RayCastingResult result;
        result.mHit = cb.hasHit();
        if (cb.hasHit())
        {
            result.mOrigin = job.mFrom;
            result.mHitPos = Misc::Convert::toOsg(cb.m_hitPointWorld);
            result.mHitNormal = Misc::Convert::toOsg(cb.m_hitNormalWorld);
        }
        job.mRequest.set_value(result);
        job.mDone = true;
    };
}

namespace MWPhysics
{

    void AsyncRayTest::add(AsyncRayTestTask&& job)
    {
        std::scoped_lock lock(mMutexA);
        mListA.emplace_back(std::move(job));
    }

    void AsyncRayTest::ready()
    {
        std::scoped_lock lock(mMutexA, mMutexB);
        std::swap(mListA, mListB);
        mNumJobs = mListB.size();
        mListA.clear();
        mNextJob = 0;
    }

    void AsyncRayTest::clear()
    {
        std::scoped_lock lock(mMutexA, mMutexB);
        mListA.clear();
        mListB.clear();
    }

    void AsyncRayTest::process(btCollisionWorld* world)
    {
        std::shared_lock lock(mMutexB);
        std::size_t i = 0;
        while ((i = mNextJob.fetch_add(1, std::memory_order_relaxed)) < mNumJobs)
        {
            auto& job = mListB[i];
            if (job.mDone)
                continue;
            const auto from = Misc::Convert::toBullet(job.mFrom);
            const auto to = Misc::Convert::toBullet(job.mTo);
            if (job.mType == RayType::Sphere)
            {
                btCollisionWorld::ClosestConvexResultCallback callback(from, to);
                callback.m_collisionFilterGroup = 0xff;
                callback.m_collisionFilterMask = CollisionType_World|CollisionType_HeightMap|CollisionType_Door;

                const btSphereShape shape(job.mRadius);
                const btQuaternion btrot = btQuaternion::getIdentity();
                const btTransform from_ (btrot, from);
                const btTransform to_ (btrot, to);
                world->convexSweepTest(&shape, from_, to_, callback);

                assignResult(job, callback);
            }
            else if (job.mType == RayType::Ray)
            {
                btCollisionWorld::ClosestRayResultCallback callback(from, to);
                callback.m_collisionFilterGroup = 0xff;
                callback.m_collisionFilterMask = CollisionType_World|CollisionType_HeightMap|CollisionType_Door;
                world->rayTest(from, to, callback);

                assignResult(job, callback);
            }
        }
    }
}
