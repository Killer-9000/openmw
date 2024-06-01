#ifndef OPENMW_COMPONENTS_MISC_TIMEFORMAT_H
#define OPENMW_COMPONENTS_MISC_TIMEFORMAT_H

#include <string>
#include <components/misc/strings/format.hpp>

namespace Misc
{
    enum class HoursFormat
    {
        H12,
        H24
    };

    inline std::string formatHour(int hour, Misc::HoursFormat format) 
    {
        switch (format)
        {
            case Misc::HoursFormat::H12:
            {
                bool pm = hour >= 12;

                hour = hour % 12;
                hour = (hour == 0) ? 12 : hour;

                std::string meridiem(pm ? "#{Calendar:pm}" : "#{Calendar:am}");

                return Misc::StringUtils::format("%i %s", hour, meridiem);
                break;
            }
            case Misc::HoursFormat::H24:
                return Misc::StringUtils::format("%i o'clock", hour);
                break;
            default:
                throw std::invalid_argument("Invalid HoursFormat!");
                break;
        }
    }
}

#endif
