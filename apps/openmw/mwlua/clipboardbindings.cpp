#include "clipboardbindings.hpp"

#include <SDL.h>
#include <SDL_clipboard.h>

#include <components/debug/debuglog.hpp>

#include "context.hpp"

namespace MWLua
{
    sol::table initClipboardPackage(const Context& context)
    {
        sol::state_view lua = context.sol();
        sol::table api(lua, sol::create);

        api["get"] = []() {
            std::string text;

            if (char* raw = SDL_GetClipboardText())
            {
                text = raw;
                SDL_free(raw);
            }
            else
            {
                Log(Debug::Error) << "Failed to get clipboard content: " << SDL_GetError();
            }

            return text;
        };

        auto set = [](const char* data) {
            if (SDL_SetClipboardText(data) != 0)
            {
                Log(Debug::Error) << "Failed to set clipboard content: " << SDL_GetError();
            }
        };

        api["set"] = [set](const std::string_view text) { set(text.data()); };

        api["clear"] = [set]() { set(nullptr); };

        return LuaUtil::makeReadOnly(api);
    }
}
