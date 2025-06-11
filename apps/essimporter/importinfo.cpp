#include "importinfo.hpp"

#include <components/esm3/esmreader.hpp>

namespace ESSImport
{

    void INFO::load(ESM::ESMReader& esm)
    {
        if (esm.peekNextSub("XNAM"))
            esm.fail(
                "This save file is from an unsupported version of Morrowind. Re-save the file in a newer version.");
        else
            mInfo = esm.getHNRefId("INAM");

        mActorRefId = esm.getHNString("ACDT");
    }

}
