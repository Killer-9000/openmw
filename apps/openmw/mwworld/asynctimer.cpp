#include <chrono>
#include <functional>
#include <set>
#include <algorithm>
#include <cstdint>
#include <utility>

#include "asynctimer.hpp"

namespace MWWorld
{
    AsyncTimer::AsyncTimer() = default;

    AsyncTimer::~AsyncTimer() = default;

    void AsyncTimer::update_timer(){
        auto time_now = std::chrono::steady_clock::now();

        std::vector<Callback> expired_callbacks;

        while(!mTasks.empty() && mTasks.begin()->trigger_time <= time_now){
            expired_callbacks.push_back(mTasks.begin()->callback);
            mTasks.erase(mTasks.begin());
        }

        for(auto& callback : expired_callbacks){
            callback();
        }
    }

    AsyncTimer::TaskId AsyncTimer::set_task(float delay, Callback callback){
        if(delay < 0 || !callback) return -1;

        auto triggerTime = std::chrono::steady_clock::now() +
                std::chrono::milliseconds(static_cast<int>(delay * 1000));

        AsyncTimer::TaskId new_id = mNext_id++;

        mTasks.insert({triggerTime, std::move(callback), new_id});
        return new_id;
    }

    void AsyncTimer::cancel_task(AsyncTimer::TaskId id){
        if(id < 0) return;

        for(auto it = mTasks.begin(); it != mTasks.end(); ++it){
            if(it->id == id){
                mTasks.erase(it);
                break;
            }
        }
    }
}