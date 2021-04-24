#ifndef OPENMW_MWPHYSICS_ASYNCTEST_H
#define OPENMW_MWPHYSICS_ASYNCTEST_H

#include <atomic>
#include <mutex>
#include <shared_mutex>
#include <vector>

#include "raycasting.hpp"

class btCollisionWorld;

namespace MWPhysics
{
    class AsyncRayTest
    {
        public:
            void add(AsyncRayTestTask&& job);
            void ready();
            void process(btCollisionWorld* world);
            void clear();

        private:
            std::vector<AsyncRayTestTask> mListA;
            std::vector<AsyncRayTestTask> mListB;
            std::atomic<std::size_t> mNextJob;
            std::size_t mNumJobs;
            std::mutex mMutexA;
            std::shared_mutex mMutexB;
    };
}
#endif
