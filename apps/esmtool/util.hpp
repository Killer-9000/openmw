#ifndef OPENMW_ESMTOOL_UTIL_H
#define OPENMW_ESMTOOL_UTIL_H

#include <components/esm3/cellstate.hpp>
#include <components/esm3/fogstate.hpp>

namespace EsmTool
{
    struct CellState
    {
        ESM::CellState mCellState;
        ESM::FogState mFogState;

        void load(ESM::ESMReader& reader, bool& deleted);

        void save(ESM::ESMWriter& /*writer*/, bool /*deleted*/) {}
    };
    
    std::string trimQuotes(std::string str);
    std::string hexString8(uint32_t v);
    std::string getRecordFlags(uint32_t flags);
    std::string getSpellFlags(uint32_t flags);
}

#endif
