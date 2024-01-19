#include <components/bsa/bsa_file.hpp>
#include <components/bsa/compressedbsafile.hpp>
#include <components/bsa/ba2gnrlfile.hpp>
#include <components/bsa/ba2dx10file.hpp>

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>

#ifndef OPENMW_PROJECT_SOURCE_DIR
#define OPENMW_PROJECT_SOURCE_DIR "."
#endif

namespace
{
    using namespace testing;
    using namespace Bsa;

    TEST(BSAReaderTest, detectUncompressedBsaSuccess)
    {
        std::filesystem::path testBsa = std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "apps"
            / "openmw_test_suite" / "bsa" / "data" / "SimpleArchive.bsa";

        auto bsaVersion = Bsa::BSAFile::detectVersion(std::filesystem::path(testBsa));

        EXPECT_EQ(bsaVersion, BsaVersion::BSAVER_UNCOMPRESSED);
    }

    TEST(BSAReaderTest, readUncompressedBsaSuccess)
    {
        std::filesystem::path testBsa = std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "apps"
            / "openmw_test_suite" / "bsa" / "data" / "SimpleArchive.bsa";

        std::unique_ptr<Bsa::BSAFile> bsaFile = std::make_unique<Bsa::BSAFile>();
        bsaFile->open(testBsa);

        EXPECT_EQ(2, bsaFile->getList().size());
    }

    TEST(BSAReaderTest, detectCompressedBsaSuccess)
    {
        std::filesystem::path testBsa = std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "apps"
            / "openmw_test_suite" / "bsa" / "data" / "CompressedArchive.bsa";

        auto bsaVersion = Bsa::BSAFile::detectVersion(std::filesystem::path(testBsa));

        EXPECT_EQ(bsaVersion, BsaVersion::BSAVER_COMPRESSED);
    }

    TEST(BSAReaderTest, readCompressedBsaSuccess)
    {
        std::filesystem::path testBsa = std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "apps"
            / "openmw_test_suite" / "bsa" / "data" / "CompressedArchive.bsa";

        std::unique_ptr<Bsa::CompressedBSAFile> bsaFile = std::make_unique<Bsa::CompressedBSAFile>();
        bsaFile->open(testBsa);

        EXPECT_EQ(2, bsaFile->getList().size());
    }

    TEST(BSAReaderTest, detectGeneralBA2Success)
    {
        std::filesystem::path testBsa = std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "apps"
            / "openmw_test_suite" / "bsa" / "data" / "BA2ArchiveGnrl.ba2";

        auto bsaVersion = Bsa::BSAFile::detectVersion(std::filesystem::path(testBsa));

        EXPECT_EQ(bsaVersion, BsaVersion::BSAVER_BA2_GNRL);
    }

    TEST(BSAReaderTest, readGeneralBA2Success)
    {
        std::filesystem::path testBsa = std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "apps"
            / "openmw_test_suite" / "bsa" / "data" / "BA2ArchiveGnrl.ba2";

        std::unique_ptr<Bsa::BA2GNRLFile> bsaFile = std::make_unique<Bsa::BA2GNRLFile>();
        bsaFile->open(testBsa);

        EXPECT_EQ(2, bsaFile->getList().size());
    }

    TEST(BSAReaderTest, detectDdsBA2Success)
    {
        std::filesystem::path testBsa = std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "apps"
            / "openmw_test_suite" / "bsa" / "data" / "BA2ArchiveDds.ba2";

        auto bsaVersion = Bsa::BSAFile::detectVersion(std::filesystem::path(testBsa));

        EXPECT_EQ(bsaVersion, BsaVersion::BSAVER_BA2_DX10);
    }

    TEST(BSAReaderTest, readDdsBA2Success)
    {
        std::filesystem::path testBsa = std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "apps"
            / "openmw_test_suite" / "bsa" / "data" / "BA2ArchiveDds.ba2";

        std::unique_ptr<Bsa::BA2DX10File> bsaFile = std::make_unique<Bsa::BA2DX10File>();
        bsaFile->open(testBsa);

        EXPECT_EQ(1, bsaFile->getList().size());
    }
}
