#ifndef VIEWOVERSHOULDER_H
#define VIEWOVERSHOULDER_H

#include "camera.hpp"

namespace MWRender
{

    class ViewOverShoulderController
    {
        public:
            ViewOverShoulderController(Camera* camera);

            void update();

        private:
            void trySwitchShoulder();
            enum class Mode { RightShoulder, LeftShoulder, Combat, Swimming };

            Camera* mCamera;
            Mode mMode;
            bool mAutoSwitchShoulder;
            float mOverShoulderHorizontalOffset;
            float mOverShoulderVerticalOffset;
            bool mDefaultShoulderIsRight;
            MWPhysics::AsyncRayCastingResult<float> mRayRight;
            MWPhysics::AsyncRayCastingResult<float> mRayLeft;
            MWPhysics::AsyncRayCastingResult<float> mRayRightForward;
            MWPhysics::AsyncRayCastingResult<float> mRayLeftForward;
    };

}

#endif // VIEWOVERSHOULDER_H
