#ifndef MWLUA_SCENEGRAPHINGBINDINGS_H
#define MWLUA_SCENEGRAPHINGBINDINGS_H

#include <sol/forward.hpp>

#include "context.hpp"

namespace MWLua
{
    sol::table initScenegraphPackage(const Context&);
}

#endif // MWLUA_SCENEGRAPHINGBINDINGS_H
