#include <components/bsa/ba2dx10file.hpp>
#include <components/bsa/ba2gnrlfile.hpp>
#include <components/bsa/bsa_file.hpp>
#include <components/bsa/compressedbsafile.hpp>
#include <components/misc/strings/conversion.hpp>

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#ifndef OPENMW_PROJECT_SOURCE_DIR
#define OPENMW_PROJECT_SOURCE_DIR "."
#endif

namespace
{
    using namespace testing;
    using namespace Bsa;

    template <typename T>
    std::vector<std::string> shallowExtractFiles(T* bsaFile)
    {
        Files::IStreamPtr stream;
        std::vector<std::string> extractedFiles;

        for (auto it = bsaFile->getList().begin(); it != bsaFile->getList().end(); ++it)
        {
            stream = bsaFile->getFile(&*it);
            if (stream)
            {
                extractedFiles.push_back(std::string(it->name()));
            }
        }

        return extractedFiles;
    }

    TEST(BSAExtractTest, extractUncompressedBsaSuccess)
    {
        std::filesystem::path testBsa = std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "apps"
            / "openmw_test_suite" / "bsa" / "data" / "SimpleArchive.bsa";

        std::unique_ptr<Bsa::BSAFile> bsaFile = std::make_unique<Bsa::BSAFile>();
        bsaFile->open(testBsa);

        std::vector<std::string> extractedFiles;
        extractedFiles = shallowExtractFiles(bsaFile.get());

        EXPECT_EQ(2, extractedFiles.size());
    }

    TEST(BSAExtractTest, extractCompressedBsaSuccess)
    {
        std::filesystem::path testBsa = std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "apps"
            / "openmw_test_suite" / "bsa" / "data" / "CompressedArchive.bsa";

        std::unique_ptr<Bsa::CompressedBSAFile> bsaFile = std::make_unique<Bsa::CompressedBSAFile>();
        bsaFile->open(testBsa);

        Files::IStreamPtr stream;
        std::vector<std::string> extractedFiles;

        extractedFiles = shallowExtractFiles(bsaFile.get());
        
        EXPECT_EQ(2, extractedFiles.size());
    }

    TEST(BSAExtractTest, extractGeneralBA2Success)
    {
        std::filesystem::path testBsa = std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "apps"
            / "openmw_test_suite" / "bsa" / "data" / "BA2ArchiveGnrl.ba2";

        std::unique_ptr<Bsa::BA2GNRLFile> bsaFile = std::make_unique<Bsa::BA2GNRLFile>();
        bsaFile->open(testBsa);

        Files::IStreamPtr stream;
        std::vector<std::string> extractedFiles;

        extractedFiles = shallowExtractFiles(bsaFile.get());
        
        EXPECT_EQ(2, extractedFiles.size());
    }

    TEST(BSAExtractTest, extractDdsBA2Success)
    {
        std::filesystem::path testBsa = std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "apps"
            / "openmw_test_suite" / "bsa" / "data" / "BA2ArchiveDds.ba2";

        std::unique_ptr<Bsa::BA2DX10File> bsaFile = std::make_unique<Bsa::BA2DX10File>();
        bsaFile->open(testBsa);

        Files::IStreamPtr stream;
        std::vector<std::string> extractedFiles;

        extractedFiles = shallowExtractFiles(bsaFile.get());
        
        EXPECT_EQ(1, extractedFiles.size());
    }
}
