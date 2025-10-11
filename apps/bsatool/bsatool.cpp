#include <filesystem>
#include <format>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>

#include <CLI/CLI.hpp>

#include <tracy/Tracy.hpp>

#include <components/bsa/ba2dx10file.hpp>
#include <components/bsa/ba2gnrlfile.hpp>
#include <components/bsa/compressedbsafile.hpp>
#include <components/files/configurationmanager.hpp>
#include <components/files/conversion.hpp>
#include <components/misc/strings/algorithm.hpp>
#include <components/misc/strings/conversion.hpp>

#define BSATOOL_VERSION 1.1

struct Arguments
{
    enum Mode
    {
        MODE_LIST = 0,
        MODE_EXTRACT,
        MODE_EXTRACT_ALL,
        MODE_ADD_FILE,
        MODE_CREATE_ARCHIVE,

        MODE_MAX
    };

    Mode mode;
    std::filesystem::path filename;
    std::filesystem::path extractfile;
    std::filesystem::path addfile;
    std::filesystem::path outdir;

    bool longformat;
    bool fullpath;
};

bool parseOptions(int argc, char** argv, Arguments& info)
{
    ZoneScoped;
    
    CLI::App app("Inspect and extract files from Bethesda BSA archives");

    bool optionLong = false;
    bool optionFullPath = false;
    std::string optionInputFile = "";
    std::string optionFilename = "";
    std::string optionOutputDir = "";

    app.set_version_flag("--version,-v", std::format("{}", BSATOOL_VERSION));

    CLI::App* optionList = app.add_subcommand("list", "List file contents of a BSA archive.");
    optionList->add_option("input-file", optionInputFile, "The input BSA archive to perform operations on.")
        ->required()->transform(CLI::ExistingFile);
    optionList->add_flag("--long,-l", optionLong, "Include extra information in archive listing.");

    CLI::App* optionExtract = app.add_subcommand("extract", "Extract a file from the BSA archive.");
    optionExtract->add_option("input-file", optionInputFile, "The input BSA archive to perform operations on.")
        ->required()->transform(CLI::ExistingFile);
    optionExtract->add_option("filename", optionFilename, "The file to extract from the BSA archive.")
        ->required();
    optionExtract->add_option("output-dir", optionOutputDir, "The output directory to extract files to.")
        ->required()->transform(CLI::ExistingDirectory);
    optionExtract->add_flag("--full-path,-f", optionFullPath, "Create directory hierarchy on file extraction.");

    CLI::App* optionExtractAll = app.add_subcommand("extractall", "Extract all files from the BSA archive.");
    optionExtractAll->add_option("input-file", optionInputFile, "The input BSA archive to perform operations on.")
        ->required()->transform(CLI::ExistingFile);
    optionExtractAll->add_option("output-dir", optionOutputDir, "The output directory to extract files to.")
        ->required()->transform(CLI::ExistingDirectory);

    CLI::App* optionAdd = app.add_subcommand("add", "Add or update a file in the BSA archive.");
    optionAdd->add_option("input-file", optionInputFile, "The input BSA archive to perform operations on.")
        ->required()->transform(CLI::ExistingFile);
    optionAdd->add_option("filename", optionFilename, "The file to add to the BSA archive.")
        ->required()->transform(CLI::ExistingFile);

    CLI::App* optionCreate = app.add_subcommand("create", "Create a new empty BSA archive.");
    optionCreate->add_option("filename", optionFilename, "The name of the BSA archive to create.")
        ->required();

    app.require_subcommand(1);
    
    try
    {
        app.parse(argc, argv);
    }
    catch(const CLI::ParseError &e)
    {
        app.exit(e);
        return false;
    }

    if (optionList->count())
    {
        info.mode = Arguments::MODE_LIST;
        info.filename = optionInputFile;
        info.longformat = optionLong;
    }
    else if (optionExtract->count())
    {
        info.mode = Arguments::MODE_EXTRACT;
        info.filename = optionInputFile;
        info.extractfile = optionFilename;
        info.outdir = optionOutputDir;
        info.fullpath = optionFullPath;
    }
    else if (optionExtractAll->count())
    {
        info.mode = Arguments::MODE_EXTRACT_ALL;
        info.filename = optionInputFile;
        info.outdir = optionOutputDir;
    }
    else if (optionAdd->count())
    {
        info.mode = Arguments::MODE_ADD_FILE;
        info.filename = optionInputFile;
        info.addfile = optionFilename;
    }
    else if (optionCreate->count())
    {
        info.mode = Arguments::MODE_CREATE_ARCHIVE;
        info.filename = optionFilename;
    }
    else
    {
        return false;
    }

    return true;
}

template <typename File>
int list(std::unique_ptr<File>& bsa, Arguments& info)
{
    // List all files
    const auto& files = bsa->getList();
    for (const auto& file : files)
    {
        if (info.longformat)
        {
            // Long format
            std::ios::fmtflags f(std::cout.flags());
            std::cout << std::setw(50) << std::left << file.name();
            std::cout << std::setw(8) << std::left << std::dec << file.mFileSize;
            std::cout << "@ 0x" << std::hex << file.mOffset << std::endl;
            std::cout.flags(f);
        }
        else
            std::cout << file.name() << std::endl;
    }

    return 0;
}

template <typename File>
int extract(std::unique_ptr<File>& bsa, Arguments& info)
{
    auto archivePath = info.extractfile.u8string();
    Misc::StringUtils::replaceAll(archivePath, u8"/", u8"\\");

    auto extractPath = info.extractfile.u8string();
    Misc::StringUtils::replaceAll(extractPath, u8"\\", u8"/");

    Files::IStreamPtr stream;
    // Get a stream for the file to extract
    for (auto it = bsa->getList().rbegin(); it != bsa->getList().rend(); ++it)
    {
        auto streamPath = Misc::StringUtils::stringToU8String(it->name());
        if (Misc::StringUtils::ciEqual(streamPath, archivePath) || Misc::StringUtils::ciEqual(streamPath, extractPath))
        {
            stream = bsa->getFile(&*it);
            break;
        }
    }
    if (!stream)
    {
        std::cout << "ERROR: file '" << Misc::StringUtils::u8StringToString(archivePath) << "' not found\n";
        std::cout << "In archive: " << Files::pathToUnicodeString(info.filename) << std::endl;
        return 3;
    }

    // Get the target path (the path the file will be extracted to)
    std::filesystem::path relPath(extractPath);

    std::filesystem::path target;
    if (info.fullpath)
        target = info.outdir / relPath;
    else
        target = info.outdir / relPath.filename();

    // Create the directory hierarchy
    std::filesystem::create_directories(target.parent_path());

    std::filesystem::file_status s = std::filesystem::status(target.parent_path());
    if (!std::filesystem::is_directory(s))
    {
        std::cout << "ERROR: " << Files::pathToUnicodeString(target.parent_path()) << " is not a directory."
                  << std::endl;
        return 3;
    }

    std::ofstream out(target, std::ios::binary);

    // Write the file to disk
    std::cout << "Extracting " << Files::pathToUnicodeString(info.extractfile) << " to "
              << Files::pathToUnicodeString(target) << std::endl;

    out << stream->rdbuf();
    out.close();

    return 0;
}

template <typename File>
int extractAll(std::unique_ptr<File>& bsa, Arguments& info)
{
    for (const auto& file : bsa->getList())
    {
        std::string extractPath(file.name());
        Misc::StringUtils::replaceAll(extractPath, "\\", "/");

        // Get the target path (the path the file will be extracted to)
        auto target = info.outdir;
        target /= Misc::StringUtils::stringToU8String(extractPath);

        // Create the directory hierarchy
        std::filesystem::create_directories(target.parent_path());

        std::filesystem::file_status s = std::filesystem::status(target.parent_path());
        if (!std::filesystem::is_directory(s))
        {
            std::cout << "ERROR: " << target.parent_path() << " is not a directory." << std::endl;
            return 3;
        }

        // Get a stream for the file to extract
        Files::IStreamPtr data = bsa->getFile(&file);
        std::ofstream out(target, std::ios::binary);

        // Write the file to disk
        std::cout << "Extracting " << Files::pathToUnicodeString(target) << std::endl;
        out << data->rdbuf();
        out.close();
    }

    return 0;
}

template <typename File>
int add(std::unique_ptr<File>& bsa, Arguments& info)
{
    std::fstream stream(info.addfile, std::ios_base::binary | std::ios_base::out | std::ios_base::in);
    bsa->addFile(Files::pathToUnicodeString(info.addfile), stream);

    return 0;
}

template <typename File>
int call(Arguments& info)
{
    std::unique_ptr<File> bsa = std::make_unique<File>();

    switch (info.mode)
    {
    case Arguments::MODE_LIST:
        bsa->open(info.filename);
        return list(bsa, info);
        
    case Arguments::MODE_EXTRACT:
        bsa->open(info.filename);
        return extract(bsa, info);

    case Arguments::MODE_EXTRACT_ALL:
        bsa->open(info.filename);
        return extractAll(bsa, info);

    case Arguments::MODE_ADD_FILE:
        bsa->open(info.filename);
        return add(bsa, info);

    case Arguments::MODE_CREATE_ARCHIVE:
        bsa->open(info.filename);
        return 0;
    
    default:
        std::cout << "Unsupported mode. That is not supposed to happen." << std::endl;
        return 1;
    }
}

int main(int argc, char** argv)
{
    ZoneScoped;

    try
    {
        Arguments info;
        if (!parseOptions(argc, argv, info))
            return 1;

        // Open file

        // TODO: add a version argument for this mode after compressed BSA writing is a thing
        if (info.mode == Arguments::MODE_CREATE_ARCHIVE)
            return call<Bsa::BSAFile>(info);

        Bsa::BsaVersion bsaVersion = Bsa::BSAFile::detectVersion(info.filename);

        switch (bsaVersion)
        {
            case Bsa::BsaVersion::Unknown:
                break;
            case Bsa::BsaVersion::Uncompressed:
                return call<Bsa::BSAFile>(info);
            case Bsa::BsaVersion::Compressed:
                return call<Bsa::CompressedBSAFile>(info);
            case Bsa::BsaVersion::BA2GNRL:
                return call<Bsa::BA2GNRLFile>(info);
            case Bsa::BsaVersion::BA2DX10:
                return call<Bsa::BA2DX10File>(info);
        }

        throw std::runtime_error("Unrecognised BSA archive");
    }
    catch (std::exception& e)
    {
        std::cerr << "ERROR reading BSA archive\nDetails:\n" << e.what() << std::endl;
        return 2;
    }
}
