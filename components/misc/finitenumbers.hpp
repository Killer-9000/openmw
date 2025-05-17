#ifndef OPENMW_COMPONENTS_MISC_FINITENUMBERS_HPP
#define OPENMW_COMPONENTS_MISC_FINITENUMBERS_HPP

#include <cmath>
#include <stdexcept>

namespace Misc
{
    struct FiniteFloat
    {
        float mValue;
        FiniteFloat(float v)
        {
            if (!std::isfinite(v))
                throw std::invalid_argument("Value must be a finite number");
            mValue = v;
        }
        operator float() const { return mValue; }
    };
}

#endif
