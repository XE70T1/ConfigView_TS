
#pragma region Headers
// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// LOCAL HEADERS
#include "FileUtils.h"

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
#pragma endregion


    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region UTILITY  - Get Project Directory

/**
*   @return Returns The Directory / Project Filepath
*           as a type std::string
*/
std::string FileUtils::GetProjectRootDir() {
    char buffer[MAX_PATH];
    GetModuleFileNameA(nullptr, buffer, MAX_PATH);

    std::string exePath(buffer);
    size_t lastSlash = exePath.find_last_of("\\/");
    std::string exeDir = exePath.substr(0, lastSlash);

    // Go one directory up from the executable
    size_t secondSlash = exeDir.find_last_of("\\/");
    std::string projectRoot = exeDir.substr(0, secondSlash);

    return projectRoot;
}
#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region UTILITY  - Get Filepath

/**
*   @brief  Takes in an integer specific to a file and returns the full filepath 
*           for the designated file.
*   @brief  Current File Options: 
*   @brief      FONT_KARLA_REGULAR,   IMAGE_PI_LOGO,   USER_SETTINGS,   IO_SIGNAL_STR
* 
*   @param  this_file -> specific to a predetermined/hardcoded file
*   @return              Returns the full filepath for the desired file. (Const char*)
*/
const char* FileUtils::GetFilePath(int this_file) 
{
    std::string root_path = GetProjectRootDir();

    switch (this_file) {
        case FONT_KARLA_REGULAR:
            root_path += fp_karla_regular;  break;      // FONT:    Karla_Regular
        case IMAGE_PI_LOGO:
            root_path += fp_companyLogo;    break;      // IMAGE:   PI_Logo_Long.png
        case IO_BACKGROUND:
            root_path += fp_ioBackground;   break;      // IMAGE:   helpback.png
        case USER_SETTINGS:
            root_path += fp_userSettings;   break;      // JSON:    UserSettings.json
        case IO_SIGNAL_STR:
            root_path += fp_ioSignalStrings;   break;   // JSON:    IOSignalStrings.json
        case IMAGE_PCIEBOARD:
            root_path += fp_pcieBoardOutline;   break;  // JSON:    PcieBoardOutline.png
        default:
            root_path = "";   break;                    // Default (Empty) Filepath
    }
    const char* full_file_path = root_path.c_str();
    return full_file_path;
}
#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region TEMPLATE

/**
*	@brief  This function takes in a (string) file path 
*           and returns only the file name from the path.
*   @param  string 'file_path'
*   @return std::string 'file_name' -> from given path.
*/
std::string FileUtils::GetFileName(std::string file_path)
{
    size_t lastSlash = file_path.find_last_of("/\\");       // Find the last slash or backslash
    if (lastSlash == std::string::npos) return file_path;   // If no slash is found, the whole string is the filename

    return file_path.substr(lastSlash + 1);                 // Return everything after the last slash
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
