#ifndef OPENMW_COMPONENTS_MISC_TIMEFORMAT_H
#define OPENMW_COMPONENTS_MISC_TIMEFORMAT_H

#include <string>

#include <components/misc/strings/format.hpp>
#include <components/misc/strings/algorithm.hpp>

#include <MyGUI_LanguageManager.h>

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
            }
            case Misc::HoursFormat::H24:
            {
                std::string stringTemplate = MyGUI::LanguageManager::getInstance().replaceTags("#{Calendar:formattedHour}");
                return Misc::StringUtils::replaceAll(stringTemplate, "{hour}", std::to_string(hour));
            }
            default:
                throw std::invalid_argument("Invalid HoursFormat!");
        }
    }
}

#endif
