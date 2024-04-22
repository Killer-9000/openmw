#include "util.hpp"

#include <boost/algorithm/string/join.hpp>

#include <components/esm3/loadspel.hpp>

namespace EsmTool
{
    std::string trimQuotes(std::string str)
    {
        if (!str.empty() && str.front() == '\"')
        {
            str.erase(0, 1);
        }
        if (!str.empty() && str.back() == '\"')
        {
            str.pop_back();
        }
        return str;
    }

    std::string hexString8(const uint32_t v)
    {
        std::ostringstream ss;
        ss << "0x" << std::hex << std::setw(8) << std::setfill('0') << v;
        return ss.str();
    }

    std::string getRecordFlags(const uint32_t flags)
    {
        std::vector<std::string> properties;

        if (flags & ESM::FLAG_Deleted)
            properties.push_back("\"deleted\"");
        if (flags & ESM::FLAG_Persistent)
            properties.push_back("\"persistent\"");
        if (flags & ESM::FLAG_Ignored)
            properties.push_back("\"ignored\"");
        if (flags & ESM::FLAG_Blocked)
            properties.push_back("\"blocked\"");

        if (flags & (~(ESM::FLAG_Deleted | ESM::FLAG_Persistent | ESM::FLAG_Ignored | ESM::FLAG_Blocked)))
            properties.push_back("\"invalid flag\"");

        return boost::algorithm::join(properties, ",");
    }

    std::string getSpellFlags(const uint32_t flags)
    {
        std::vector<std::string> properties;

        if (flags & ESM::Spell::F_Autocalc)
            properties.push_back("\"autocalc\"");
        if (flags & ESM::Spell::F_PCStart)
            properties.push_back("\"pcStart\"");
        if (flags & ESM::Spell::F_Always)
            properties.push_back("\"always\"");

        if (flags & (0xFFFFFFFF ^ (ESM::Spell::F_Autocalc | ESM::Spell::F_PCStart | ESM::Spell::F_Always)))
            properties.push_back("\"invalid flag\"");

        return boost::algorithm::join(properties, ",");
    }
}
