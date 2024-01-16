#include <components/bsa/bsa_file.hpp>

#include <gtest/gtest.h>

namespace
{
    using namespace testing;
    using namespace BSA;

    TEST(BSAReader, readMorrowindBsaSuccess)
    {
        Bsa::BsaVersion bsaVersion = Bsa::BSAFile::detectVersion(info.filename);
        // ReadersCache readers(1);
        // const ReadersCache::BusyItem reader = readers.get(0);
        // EXPECT_THROW(readers.get(0), std::logic_error);
    }
}
