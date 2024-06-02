#ifndef OPENMW_COMPONENTS_MISC_TIMEFORMAT_H
#define OPENMW_COMPONENTS_MISC_TIMEFORMAT_H

#include <string>

#include <components/l10n/manager.hpp>
#include <components/misc/strings/algorithm.hpp>
#include <components/misc/strings/format.hpp>
#include <components/settings/values.hpp>

#include <MyGUI_LanguageManager.h>

#include "../mwbase/environment.hpp"

namespace Misc::TimeFormat
{

    inline std::string formatHour(int hour)
    {
        auto calendarL10n = MWBase::Environment::get().getL10nManager()->getContext("Calendar");

        bool is24HourFormat = Settings::gui().mUse24HourClock;
        if (!is24HourFormat)
        {
            bool pm = hour >= 12;

            hour = hour % 12;
            hour = (hour == 0) ? 12 : hour;

            std::string period = calendarL10n->formatMessage(pm ? "pm" : "am", {}, {});

            return calendarL10n->formatMessage(
                "formattedHour12", { "hour", "period" }, { hour, icu::Formattable(period.c_str()) });
        }
        else
        {
            return calendarL10n->formatMessage("formattedHour24", { "hour" }, { hour });
        }
    }
}

#endif
