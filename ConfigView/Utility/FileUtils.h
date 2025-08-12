#pragma once

#pragma region Headers
// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// STANDARD HEADERS
#include <type_traits>
#include <atlstr.h>         // For CString
#include <string>
#include <tchar.h>
#include <Windows.h>

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
#pragma endregion


namespace FileUtils
{
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    
#pragma region Defined Variables

    constexpr int FONT_KARLA_REGULAR = 0;       // Constant For Font 'Karla_Regular' 
    constexpr int IMAGE_PI_LOGO = 1;            // Constant For Image 'PI_Logo.png'
    constexpr int IO_BACKGROUND = 2;            // Constant For Image 'helpback.png' IO-Screen Background
    constexpr int USER_SETTINGS = 3;            // Constant For JSON-File 'UserSettings.json'
    constexpr int IO_SIGNAL_STR = 4;            // Constant For JSON-File 'IOSignalStrings.json'
    //constexpr int IMAGE_INFO_BACK = 5;          // Constant For Image 'SchemBack_one.png'

    // Defined Filepaths
    static const char* fp_karla_regular = "\\ConfigView\\Vendor\\Karla_Regular_Font.ttf";       // Font Filepath:   'Karla_Regular'
    static const char* fp_companyLogo   = "\\ConfigView\\Images\\PI_Logo_Long.png";             // PNG Filepath:    'PI_Logo_Short.png'
    static const char* fp_ioBackground  = "\\ConfigView\\Images\\helpback.png";                 // PNG Filepath:    'helpback.png'
    //static const char* fp_infoBack = "\\ConfigView\\Images\\SchemBack_one.png";                 // PNG Filepath:    'SchemBack_one.png'
    static const char* fp_userSettings = "\\ConfigView\\DataStorage\\UserSettings.json";        // JSON Filepath:   'UserSettings.json'
    static const char* fp_ioSignalStrings = "\\ConfigView\\DataStorage\\IOSignalStrings.json";  // JSON Filepath:   'IOSignalStrings.json'

    //  "C:\\Users\\tschultz\\Documents\\InternTrentsWork\\EE-ConfigApplication\\Projects\\ImGui_Cplus_App\\ConfigView\\ConfigView\\Images\\PI_Logo_Short.png"      // hover image...
    //  "C:\\Users\\tschultz\\Documents\\InternTrentsWork\\EE-ConfigApplication\\Projects\\ImGui_Cplus_App\\ConfigView\\ConfigView\\Images\\PI_Logo.png"            // filepath to preview.
    //  "C:\\Users\\tschultz\\Documents\\InternTrentsWork\\EE-ConfigApplication\\Projects\\ImGui_Cplus_App\\ConfigView\\ConfigView\\Images\\PI_Logo_Long.png" 

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Defined Functions
    
    std::string GetProjectRootDir();
    const char* GetFilePath(int this_file);
    std::string GetFileName(std::string file_path);


#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
}


namespace Utils
{
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region TO Wide-String

    static std::wstring ToWString(const char* narrowString) {
        int len = MultiByteToWideChar(CP_ACP, 0, narrowString, -1, nullptr, 0);
        std::wstring wideString(len, L'\0');
        MultiByteToWideChar(CP_ACP, 0, narrowString, -1, &wideString[0], len);
        return wideString;
    }

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

}