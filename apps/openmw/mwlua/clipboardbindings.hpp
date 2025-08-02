#ifndef MWLUA_CLIPBOARD_H
#define MWLUA_CLIPBOARD_H

#include <sol/forward.hpp>

namespace MWLua
{
    struct Context;

    sol::table initClipboardPackage(const Context&);
}

#endif // MWLUA_CLIPBOARD_H
