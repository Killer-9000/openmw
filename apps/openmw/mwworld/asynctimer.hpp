#ifndef GAME_MWWORLD_ASYNCTIMER_H
#define GAME_MWWORLD_ASYNCTIMER_H

#include <chrono>
#include <functional>
#include <set>

namespace MWWorld
{
    // @brief Async timer that works when the game is paused
    class AsyncTimer
    {
        public:
            AsyncTimer();
            ~AsyncTimer();

            using TimePoint = std::chrono::steady_clock::time_point;
            using Callback = std::function<void()>;
            using TaskId = uint64_t;
            struct TimerTask{
                TimePoint trigger_time;
                Callback callback;
                TaskId id;

                // Comparator for ordering tasks by execution time (earliest first)
                bool operator < (const TimerTask& other) const{
                    return trigger_time < other.trigger_time;
                }
            };

            // @brief Updates timer state and executes due tasks
            void update_timer();
            
            // @brief Schedules a new task for delayed execution
            TaskId set_task(float delay, Callback callback);

            // @brief Cancels a task by id
            void cancel_task(TaskId id);
        
        private:
            std::multiset<TimerTask> mTasks;
            TaskId mNext_id = 0;
    };
}
#endif /* GAME_MWWORLD_ASYNCTIMER_H */