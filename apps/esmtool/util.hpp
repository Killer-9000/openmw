#ifndef OPENMW_ESMTOOL_UTIL_H
#define OPENMW_ESMTOOL_UTIL_H

namespace EsmTool
{
    std::string trimQuotes(std::string str);
    std::string hexString8(uint32_t v);
    std::string getRecordFlags(uint32_t flags);
    std::string getSpellFlags(uint32_t flags);
}

#endif
