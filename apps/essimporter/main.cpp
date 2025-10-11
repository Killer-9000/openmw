#include <filesystem>
#include <iostream>

#include <CLI/CLI.hpp>

#include <tracy/Tracy.hpp>

#include <components/files/configurationmanager.hpp>

#include "importer.hpp"

std::string checkInputForExpectedValues(const std::string& input, const std::vector<std::string>& expectedInput)
{ 
    auto itr = std::ranges::find(expectedInput, input);
    if (itr != expectedInput.end())
        return std::string();
    else
    {
        std::string message = "Unexpected value, please choose a valid value from the list below:";
        for (const std::string& value : expectedInput)
            message += "\n" + value;

        return message;
    }
}

int main(int argc, char** argv)
{
    try
    {
        CLI::App app("Compare and convert Morrowind save files (ESS, OMWSAVE)");

        std::filesystem::path optionConfigDir = "";
        std::filesystem::path optionUserDir = "";
        std::vector<std::string> optionReplacementSettings;
        std::filesystem::path optionSaveFile = "";
        std::filesystem::path optionOutputFile = "";
        bool optionCompare = false;
        std::string optionEncoding = "win1252";

        app.add_option("--mwsave,-m", optionSaveFile, "Morrowind save file (.ess)")
            ->check(CLI::ExistingFile)->required();
        app.add_option("--output,-o", optionOutputFile, "Output save file (.omwsave)")->required();
        app.add_flag("--compare,-c", optionCompare, "Compare two save files (.ess)");
        app.add_option("--encoding,-e", optionEncoding, "Character encoding used in ESMTool:\n"
            "\n\twin1250 - Central and Eastern European such as Polish, Czech, Slovak, Hungarian, Slovene, Bosnian, "
            "Croatian, Serbian (Latin script), Romanian and Albanian languages\n"
            "\n\twin1251 - Cyrillic alphabet such as Russian, Bulgarian, Serbian Cyrillic and other languages\n"
            "\n\twin1252 - Western European (Latin) alphabet, used by default")
            ->check([](const std::string& input){ return checkInputForExpectedValues(input, { "win1250", "win1251", "win1252" }); });

        Files::ConfigurationManager::addCommonOptions(app, optionConfigDir, optionReplacementSettings, optionUserDir);

        CLI11_PARSE(app, argc, argv);

        // TODO: HANDLE THIS
        // Files::ConfigurationManager cfgManager(true);
        // cfgManager.processPaths(variables, std::filesystem::current_path());
        // cfgManager.readConfiguration(variables, desc);

        ESSImport::Importer importer(optionSaveFile, optionOutputFile, optionEncoding);

        if (optionCompare)
            importer.compare();
        else
        {
            static constexpr std::string_view ext = ".omwsave";
            const auto length = optionOutputFile.native().size();
            if (std::filesystem::exists(optionOutputFile) && (length < ext.size() || !optionOutputFile.string().ends_with(ext)))
            {
                throw std::runtime_error(
                    "Output file already exists and does not end in .omwsave. Did you mean to use --compare?");
            }
            importer.run();
        }
    }
    catch (std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
