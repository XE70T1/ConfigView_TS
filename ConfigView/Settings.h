#pragma once

#pragma region Headers
// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// BACKEND/LIBRARY HEADERS
#include "imgui.h"

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// PACKAGE/3RD-PARTY HEADERS
#include <nlohmann/json.hpp>

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// LOCAL HEADERS
#include "Utility/FileUtils.h"

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// STANDARD HEADERS
#include <string>
#include <fstream>
#include <iostream>

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
#pragma endregion

constexpr auto STATE_OFF	= 0;
constexpr auto STATE_ON		= 1;


class Settings 
{
private:

#pragma region Class - Private Variables

	nlohmann::json json_settingsMap;	// JSON-OBJ:	nlohmann-json object to store whole settings files data.
	std::string fp_userSettings;				// FILEPATH:	File Path For 'UserSettings.json'
	
	struct json_strings {
		const char* displayMode = "display_mode";
		const char* devMode		= "dev_mode";
		const char* value		= "value";

		const char* show			= "show_item";
		const char* color_key		= "io_color_key";
		const char* board_details	= "board_details";
		const char* open_file		= "recent_file";

		const char* recentFiles		= "recent_files";
		const char* configuration	= "configuration";
		const char* path			= "file_path";
	};
	json_strings jsonStrings;

	bool json_loaded = false;		// FLAG:		True If The Json File Was Loaded Successfully

	bool dev_mode = false;				// SETTINGS-FLAG:	DEV-ON/OFF:		Enable/Disable DEV-Settings.
	bool IO_colorKey = false;			// SETTINGS-FLAG:	SHOW/HIDE:		Show Or Hide The IO-Rack-Screen (Part Number) Color Key/Legend.
	bool auto_boardDetails = false;		// SETTINGS-FLAG:	(AUTO)OPEN:		Flag To Determine If Program Should Automatically Show/Hide Board Details.
	bool auto_openRecentFile = false;	// SETTINGS-FLAG:	(AUTO)OPEN:		Flag To Determine If Program Should Automatically Open The Most Recently Opened File.
	bool boardDetails = false;			// SETTINGS-FLAG:	SHOW/HIDE:		Show Or Hide The Board-Details Viewer (Port And Ctrl-Register Info).
	int	display_mode;					// SETTINGS-FLAG:	Display Mode:	0=LightMode, 1=DarkMode.

	bool has_fileHistory = false; 
	
	int max_recentFiles = 10;		// This value represents the max number of recent files we want to store in the json file.

#pragma endregion

#pragma region Class - Private Functions

	bool	read_jsonSettings();

	void	init_appSettings();

#pragma endregion


public:
	Settings();

	void	updateSettingsFile();
	void	Clear();
	void	resetFileHistory(int flag);

	bool		getDevMode() const;
	void		setDevMode(bool state);
	int		getDisplayMode() const;
	void	setDisplayMode(int mode);
	bool		get_IO_colorKeyState() const;
	void		set_IO_colorKeyState(bool state);
	bool	get_boardDetailsState(bool auto_open) const;
	void	set_boardDetailsState(bool state, bool auto_open);
	bool		get_autoOpen_recentFile() const;
	void		set_autoOpen_recentFile(bool state);
	std::string		get_mostRecentFile() const;
	
	void	add_recentCfgFile(std::string recentPath);


	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public Definitions

	static const int LIGHT_MODE		= 0;	// STATIC-CONST-DEFINED: For Choosing DisplayMode = LightMode
	static const int DARK_MODE		= 1;	// STATIC-CONST-DEFINED: For Choosing DisplayMode = DarkMode

	static const int RECENT_ALL		= 0;	// STATIC-CONST-DEFINED: For Choosing Which Recent File Paths To Reset
	static const int RECENT_CFG		= 1;	// STATIC-CONST-DEFINED: For Choosing Which Recent File Paths To Reset
	static const int RECENT_SCHEM	= 2;	// STATIC-CONST-DEFINED: For Choosing Which Recent File Paths To Reset

#pragma endregion

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

	struct RecentOpenFiles {
		bool initialized	= false;	// True Only If This Element Is Currently Storing Values.
		std::string filepath;			// Full Filepath Of This Recent File.
	};
	RecentOpenFiles recentFilesArray[10];

};