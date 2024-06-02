#ifndef OPENMW_COMPONENTS_MISC_TIMEFORMAT_H
#define OPENMW_COMPONENTS_MISC_TIMEFORMAT_H

#include <string>

#include <components/misc/strings/algorithm.hpp>
#include <components/misc/strings/format.hpp>
#include <components/settings/values.hpp>

#include <MyGUI_LanguageManager.h>

namespace Misc::TimeFormat
{

    inline std::string formatHour(int hour) 
    {
        bool is24HourFormat = Settings::gui().mUse24HourClock;
        if (!is24HourFormat)
        {
            bool pm = hour >= 12;

            hour = hour % 12;
            hour = (hour == 0) ? 12 : hour;

            std::string meridiem(pm ? "#{Calendar:pm}" : "#{Calendar:am}");

            return Misc::StringUtils::format("%i %s", hour, meridiem);
        }
        else
        {
            std::string stringTemplate = MyGUI::LanguageManager::getInstance().replaceTags("#{Calendar:formattedHour}");
            return Misc::StringUtils::replaceAll(stringTemplate, "{hour}", std::to_string(hour));
        }
    }
}

#endif
