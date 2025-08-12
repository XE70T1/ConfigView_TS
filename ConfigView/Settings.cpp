
#pragma region Headers
// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// LOCAL HEADERS
#include "Settings.h"

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
#pragma endregion


    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                                                       -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region CONSTRUCTOR

/**
*	@brief	
*/
Settings::Settings()
{
    fp_userSettings = std::string(FileUtils::GetFilePath(FileUtils::USER_SETTINGS));
    read_jsonSettings();
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                    GETTERS / SETTERS                  -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  Dev Mode

/**
*	@brief	Returns if dev mode is enabled or disabled on settings file
*	@return	True:	If DEV-Mode Is Enabled
*	@return False:	If DEV-Mode Is Disabled
*/
bool Settings::getDevMode() const	{	return dev_mode;	}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - SET:  Dev Mode

/**
*	@brief	Sets the state of DEV-Mode.
*	@param	bool state:
*	@param	TRUE : If Enabling DEV-Mode.
*	@param	FALSE: If Disabling DEV-Mode.
*/
void Settings::setDevMode(bool state)	
{
    dev_mode = state;
    if (state == false) json_settingsMap[jsonStrings.devMode][jsonStrings.value] = STATE_OFF;
    else json_settingsMap[jsonStrings.devMode][jsonStrings.value] = STATE_ON;

    updateSettingsFile();
    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  Display Mode

/**
*	@brief	Returns the display mode (light or dark mode)
*	@return	int '0':	Light-Mode
*	@return	int '1':	Dark-Mode
*/
int Settings::getDisplayMode() const	{	return display_mode;	}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - SET:  Display Mode

/**
*	@brief	Sets the display mode to either light or dark mode
*	@param	int mode:
*	@param	mode = 0:	If Changing To Light-Mode
*	@param	mode = 1:	If Changing To Dark-Mode
*/
void Settings::setDisplayMode(int mode)	
{	
    if (display_mode != mode) {
        display_mode = mode;
        json_settingsMap[jsonStrings.displayMode][jsonStrings.value] = mode;
        updateSettingsFile();
    }
    ImGuiStyle* style = &ImGui::GetStyle();
    ImVec4* colors = style->Colors;
	
	switch (mode) {
        case LIGHT_MODE:
			ImGui::StyleColorsLight();
            colors[ImGuiCol_FrameBg] = ImVec4(0.62f, 0.72f, 0.87f, 0.54f);
            break;

		case DARK_MODE:
			ImGui::StyleColorsDark();	
            colors[ImGuiCol_Separator] = ImVec4(0.186f, 0.186f, 0.186f, 0.55f);
            break;

        default: ImGui::StyleColorsDark();  
            
            break;
	}

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  (IO-Screen) Color Key/Legend State

/**
*	@brief  This function will return the state of "IO_colorKey"
*           which determines whether the program displays the 
*           key/legend on the IO-Screen for the part-number colors.
* 
*   @return (Bool): IO_colorKey.
*/
bool Settings::get_IO_colorKeyState() const  {   return IO_colorKey; }

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - SET:  (IO-Screen) Color Key/Legend State

/**
*	@brief  This function will set the state of "IO_colorKey" which
*           determines whether the program displays the 
*           key/legend on the IO-Screen for the part-number colors.
* 
*   @param  (Bool) state:
*   @param      True:   If Turning State On.
*   @param      False:  If Turning State Off.
*/
void Settings::set_IO_colorKeyState(bool state) 
{
    IO_colorKey = state;
    if (state == false) json_settingsMap[jsonStrings.show][jsonStrings.color_key] = STATE_OFF;
    else json_settingsMap[jsonStrings.show][jsonStrings.color_key] = STATE_ON;

    updateSettingsFile();
    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  (Viewer)    Board Details State

/**
*	@brief  Returns the state (On/Off) of one of the bools 
*           (boardDetails) Or (auto_boardDetails) viewer.
*
*   @param  (Bool) auto_open:
*   @param      True:   If Getting Auto Open State.
*   @param      False:  If Getting Running Open State.
* 
*   @return (bool) boardDetails:        Running Open Flag State.
*   @return (bool) auto_boardDetails:   Auto Open Flag State.
*/
bool Settings::get_boardDetailsState(bool auto_open) const
{
    if (auto_open)   return auto_boardDetails;
    else return boardDetails;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - SET:  (Viewer)    Board Details - Running State

/**
*	@brief  Sets the state (On/Off) of the boardDetails viewer.
*
*   @param  (bool) state:   Setting Running State To Show OR Hide.
* 
*   @param  (bool) auto_open:   Setting Auto-Open State.
*/
void Settings::set_boardDetailsState(bool state, bool auto_open)
{   
    if (auto_open) {
        auto_boardDetails = state;
        if (state == false) json_settingsMap[jsonStrings.show][jsonStrings.board_details] = STATE_OFF;
        else json_settingsMap[jsonStrings.show][jsonStrings.board_details] = STATE_ON;
        updateSettingsFile();
    }
    else {
        boardDetails = state;
    }

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  (File)  Auto Open Most Recent File 

/**
*	@brief  Returns "auto_openRecentFile"
*/
bool Settings::get_autoOpen_recentFile() const {
    return auto_openRecentFile;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - SET:  (File)  Auto Open Most Recent File 

/**
*	@brief  This function will update the user chosen setting for 
*           whether or not the program will automatically open 
*           the most recently opened configuration file.
* 
*   @param  (bool)state:    True=On. False=Off.
*/
void Settings::set_autoOpen_recentFile(bool state) 
{
    auto_openRecentFile = state;
    if (state == false) json_settingsMap[jsonStrings.show][jsonStrings.open_file] = STATE_OFF;
    else json_settingsMap[jsonStrings.show][jsonStrings.open_file] = STATE_ON;

    updateSettingsFile();
    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - ADD:  Add File To Recently Opened Configuration Filepaths

/**
*	@brief  This function will add a filepath of (string)type value
*           to the settings json file.
*/
void Settings::add_recentCfgFile(std::string recentPath)
{
    bool flag_value_updated = false;
    bool flag_atCapacity = false;
    bool flag_fileStored = false;

    nlohmann::json newEntry = {
        { jsonStrings.path, recentPath }
    };

    size_t numFiles = json_settingsMap[jsonStrings.recentFiles][jsonStrings.configuration].size();
    if (numFiles >= max_recentFiles) { flag_atCapacity = true; }

    int inx_fileStored = 0;
    for (auto& filepath : json_settingsMap[jsonStrings.recentFiles][jsonStrings.configuration]) {
        if (recentPath == filepath[jsonStrings.path]) {
            flag_fileStored = true;
            break;
        }
        inx_fileStored++;
    }

    if (flag_fileStored)
    {
        json_settingsMap[jsonStrings.recentFiles][jsonStrings.configuration].
            erase(json_settingsMap[jsonStrings.recentFiles][jsonStrings.configuration].begin() + inx_fileStored);
        json_settingsMap[jsonStrings.recentFiles][jsonStrings.configuration].push_back(newEntry);
        flag_value_updated = true;
    }
    else if (!flag_fileStored) 
    {
        if (!flag_atCapacity) {
            json_settingsMap[jsonStrings.recentFiles][jsonStrings.configuration].push_back(newEntry);
            flag_value_updated = true;
        }
        else if (flag_atCapacity) {
            if ((0) < json_settingsMap[jsonStrings.recentFiles][jsonStrings.configuration].size()) {
                json_settingsMap[jsonStrings.recentFiles][jsonStrings.configuration].erase(json_settingsMap[jsonStrings.recentFiles][jsonStrings.configuration].begin() + 0);
            }
            json_settingsMap[jsonStrings.recentFiles][jsonStrings.configuration].push_back(newEntry);
            flag_value_updated = true;
        }
    }

    // ----- ----- ----- ----- 

    if (flag_value_updated) 
    {
        updateSettingsFile();
        read_jsonSettings();
    }

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  (File)  Get Most Recent File

/**
*	@brief  Will return the most recently opened filepath.
*/
std::string Settings::get_mostRecentFile() const
{
    std::string filepath;
    for (int i = 9; i >= 0; i--)
    {
        if (recentFilesArray[i].initialized)
        {
            filepath = recentFilesArray[i].filepath;
            break;
        }
    }
    return filepath;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region TEMPLATE

/**
*	@brief
*/

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                   JSON RELATED                        -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Update Json Settings File

/**
*	@brief  Write all the values back to the settings json file.
*/
void Settings::updateSettingsFile()
{
    std::ofstream outFile(fp_userSettings);
    if (outFile.is_open()) {
        outFile << json_settingsMap.dump(4);
        outFile.close();
    }
    else {
        MessageBoxA(nullptr, "Unable to Update UserSettings.json.", "File Error", MB_OK | MB_ICONERROR);
    }

    return; // defualt return
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Clear Json Object 

/**
*	@brief	Clears the contents of the nlohmann::json object "json_settingsMap"
*/
void Settings::Clear()
{
    json_settingsMap.clear();
    json_loaded = false;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Read Json Settings

/**
*	@brief	This function will handle reading in all of the 
*			values from the UserSettings.json file for the 
*			application to use.
* 
*	@return	TRUE:	If Settings Were Correctly Read In.
*	@return	FALSE:	If Settings Were NOT Correctly Read In.
*/
bool Settings::read_jsonSettings()
{
    std::ifstream file(fp_userSettings);
    if (!file.is_open()) {
        json_loaded = false;
        std::cerr << "Failed to open file: " << fp_userSettings << std::endl;
        json_loaded = false;
        return json_loaded;
    }

    try {
        file >> json_settingsMap;
        json_loaded = true;
        init_appSettings();
    }
    catch (const std::exception& e) {
        std::cerr << "JSON parse error: " << e.what() << std::endl;
        json_loaded = false;
        json_settingsMap.clear();
    }

    return json_loaded;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Initialize Application Settings From Json OBJ

/**
*	@brief  Initializes the application settings from the already 
*           read in json file 'UserSettings.json'
*   @return bool
*   @return TRUE:   If everything was correctly initialized.
*   @return FALSE:  If everything was NOT correctly initialized.
*/
void Settings::init_appSettings()
{
    display_mode    = json_settingsMap[jsonStrings.displayMode][jsonStrings.value];


    if (json_settingsMap[jsonStrings.devMode][jsonStrings.value] == STATE_OFF)      dev_mode = false;
    else dev_mode = true;


    if (json_settingsMap[jsonStrings.show][jsonStrings.color_key] == STATE_OFF)     IO_colorKey = false;
    else IO_colorKey = true;

    if (json_settingsMap[jsonStrings.show][jsonStrings.board_details] == STATE_OFF) auto_boardDetails = false;
    else auto_boardDetails = true;
    boardDetails = auto_boardDetails;

    if (json_settingsMap[jsonStrings.show][jsonStrings.open_file] == STATE_OFF) auto_openRecentFile = false;
    else auto_openRecentFile = true;


    for (int j = 0; j < IM_ARRAYSIZE(recentFilesArray); j++) {
        recentFilesArray[j].initialized = false;
        recentFilesArray[j].filepath = "";
    }
    int i = 0;
    for (auto& filepath : json_settingsMap[jsonStrings.recentFiles][jsonStrings.configuration]) {
        if (!filepath[jsonStrings.path].is_null()) {
            recentFilesArray[i].initialized = true;
            recentFilesArray[i].filepath = filepath[jsonStrings.path];
            has_fileHistory = true;
        }
        i++;
    }
    
    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                         OTHER                         -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - DEV:  Reset Recently Opened Files

/**
*	@brief  Call this function to reset the recent filepaths to
*           the default value of 
*           "[ last_file_open ][ (configuration/schematic) ][ default ]"
*           Which should be "No Recent Files Opened."
*
*   @param  Defined Parameter   : "int flag"
*   @param  RECENT_ALL   = 0    : Reset Both Recent Files Lists.
*   @param  RECENT_CFG   = 1    : Reset Config Recent Files List.
*   @param  RECENT_SCHEM = 2    : Reset Schem Recent Files List.
*/
void Settings::resetFileHistory(int flag)
{
    nlohmann::json newEntry = {
        { jsonStrings.path, nullptr }
    };

    if ((flag == RECENT_CFG) || (flag == RECENT_ALL)) {
        json_settingsMap[jsonStrings.recentFiles][jsonStrings.configuration].clear();
        has_fileHistory = false;
        updateSettingsFile();
        read_jsonSettings();
    }

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- -----
    //                                                       -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- -----