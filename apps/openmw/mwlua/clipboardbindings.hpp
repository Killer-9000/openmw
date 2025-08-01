#ifndef MWLUA_CLIPBOARD_H
#define MWLUA_CLIPBOARD_H

#include <sol/forward.hpp>

#include "context.hpp"

namespace MWLua
{
    sol::table initClipboardPackage(const Context&);
}

#endif // MWLUA_CLIPBOARD_H
