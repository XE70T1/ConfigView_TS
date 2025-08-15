#pragma once

#pragma region Headers
// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// BACKEND/LIBRARY HEADERS
#include "imgui.h"				// Dear-ImGui:	GUI LIBRARY.
#include <d3d9.h>				// Dear-ImGui:	BACKEND.

// STANDARD HEADERS
#include <wincodec.h>			// For Windows Imaging Component.
#include <wrl/client.h>         // For ComPtr.
#include <iostream>
#include <iomanip>				// for std::setprecision, std::fixed
#include <sstream>				// for std::ostringstream

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// LOCAL HEADERS
#include "Utility/FileUtils.h"		// General File Utility Functions.
#include "MachineConfig.h"			// CLASS-LINK:	Machine Configuration File - Data Storage & Operations.
#include "Settings.h"				// CLASS-LINK:	User (Defined/Changable) Application Settings.

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
#pragma endregion


using Microsoft::WRL::ComPtr;


class Application
{
private:

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Class - Private Variables

	const char* msg_err_byteFlipConditions = "The Conditions Needed For This Byte Flip To Occur Are:\n\t1) The Pcie Board Must Be Of Type \"144\".\n\t2) The First Port Is A \"Rack\".";
	const char* msg_err_byteFlip = "Byte Values \"mid\" Are Flipped With \"(hi_lo / hi_hi)\".\nThis Means, For This Rack Only That:\n\t-> Channels 8-15 Register As Channels 16-23.\n\t-> Channels 16-23 Register As Channels 8-15.";
	const char* msg_err_sigPartMismatch = "The Part Numbers For A Select Sum Of Signals Are\nSet As Incorrect Values For Said Signals.";
	const char* msg_err_sigDupe = "Signal Duplicates Have Been Found Throughout The Configuration File.\nRemember, Signals Can Only Be In One Channel At A Time.";
	const char* msg_err_IoGroupMismatch = "There Is An IO-Group Mismatch Present.\nThis Means That There Is Either:\n\tAn \"Input\" Part In An \"Output\" Byte/Nibble.\n\tOr An \"Output\" Part In An \"Input\" Byte/Nibble.";

	const float RackHeaderTxt_size = 20.0f;
	ImGuiIO& io = ImGui::GetIO();
	ImFont* body_defaultFont;			// Default	Body	Font OBJ ( Font and Size ).
	ImFont* header_defaultFont;			// Default	Header	Font OBJ ( Font And Size ).
	ImFont* RackHeader_defaultFont;		// Rack		Header	Font OBJ ( Font And Size ).

		// Predefined Pane Display Coordinates In Case They Get Deleted From The 'imgui.ini' file.
	ImVec2 s_info = ImVec2(325, 850);		// SIZE		Of the INFO	  pane
	ImVec2 c_info = ImVec2(500, 280);		// COORDS	Of the INFO	  pane
	ImVec2 s_viewer = ImVec2(1675, 850);	// SIZE		Of the VIEWER pane
	ImVec2 c_viewer = ImVec2(825, 280);		// COORDS	Of the VIEWER pane


		// Images/Buttons/widgets - item sizing
	//ImVec2 s_Logo = ImVec2(50, 50);					// ImageSize-Logo:	Company Logo Image - Short
	ImVec2 s_Logo = ImVec2(200, 50);					// ImageSize-Logo:	Company Logo Image
	ImVec2 sBtn_OpenFile = ImVec2(60, 15);			// ButtonSize-OpenFile:		Configuration/Schematic File;
	ImVec2 sBtn_ViewCard = ImVec2(100, 20);			// ButtonSize-ViewCard:		Navigate To The Card-View Pane From The Info-Pane.

		// Colors
	ImColor clr_forestGreen1 = ImColor(0, 125, 0);
	ImColor clr_forestGreen2 = ImColor(0, 100, 0);
	ImColor clr_darkNavy	= ImColor(38, 46, 58);
	ImVec4 clr_darkNavy_V4	= ImVec4(0.149f, 0.180f, 0.227f, 0.80f);
	ImU32 clr_darkNavy_U32	= ImGui::GetColorU32(clr_darkNavy_V4);
	ImColor clr_blueGray = ImColor(67, 95, 130);
	ImColor clr_orange1 = ImColor(214, 99, 50);
	ImU32 clr_orange1_2 = ImColor(0.84f, 0.39f, 0.12f, 0.80f);
	ImColor clr_orange2 = ImColor(230, 130, 50);
	ImU32 clr_orange2_2 = ImColor(0.90f, 0.51f, 0.19f, 0.80f);
	ImU32 cell_bg_color_blue = ImGui::GetColorU32(ImVec4(0.3f, 0.3f, 0.7f, 0.50f));
	ImU32 cell_bg_color_red = ImGui::GetColorU32(ImVec4(0.7f, 0.3f, 0.3f, 0.50f));
	ImU32 cell_bg_color_midGray = ImGui::GetColorU32(ImVec4(0.49f, 0.49f, 0.49f, 0.50f));

	ImVec4 clr_black	= ImVec4(0.0f, 0.0f, 0.0f, 0.80f);
	ImVec4 clr_yellow	= ImVec4(1.0f, 1.0f, 0.0f, 0.80f);
	ImVec4 clr_gray		= ImVec4(0.765f, 0.765f, 0.765f, 0.80f);
	ImVec4 clr_red		= ImVec4(1.0f, 0.0f, 0.0f, 0.80f);
	ImVec4 clr_blue		= ImVec4(0.196f, 0.196f, 1.0f, 0.80f);
	ImVec4 clr_white	= ImVec4(1.0f, 1.0f, 1.0f, 0.50f);

		// FLAGS
	bool EXIT_FLAG = false;					// FLAG:	Used when the "Exit" button is pressed by the user. If=True, Close Program.
	bool DEV_DEMO_FLAG = false;
	bool opt_noClose = true;		// FLAG:	DEV-Settings:	Enable/disable Closing Tabs
	bool opt_padding = false;		// FLAG:	DEV-Settings:	Application Padding
	bool opt_fullscreen = true;		// FLAG:	CONSTANT, Always keep the dockspace Fullscreen
	bool opt_noBorders = false;		// FLAG:	DEV-Settings:	Enable/Disable Table Borders For Card-IO View Tables.

	ImGuiWindowFlags general_windowFlags = 0;						// Stores the General Window flags for the application.
	ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_None;	// Stores the DOCKSPACE Flags.


	LPDIRECT3DTEXTURE9 texture_companyLogo = NULL;			// Texture object for company logo.
	LPDIRECT3DTEXTURE9 texture_IoBackground = NULL;			// Background for each rack in the IO-Screen.
	LPDIRECT3DTEXTURE9 texture_PcieBoard = NULL;			// Texture object for the pcieBoardOuline Image.

	MachineConfig configFile;			// OBJ:	MachineConfig	Object For Read/Write Access Of The JSON-Type Config File.
	Settings appSettings;				// OBJ:	Settings		Object For Saving User Selected Settings And Other Settings For Use Throughout Program


#pragma endregion

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
	
#pragma region Class - Private Functions

	void show_Info(bool* p_open);

	void show_fileView(bool* p_open);
	void show_boardPortsView(bool* p_open);
	void show_IoRacksView(bool* p_open);
	void show_BoardsView(bool* p_open);
	void show_outputView(bool* p_open);

	void	show_appMenu();
	void showChild_Info_localMachine();
	void showChild_Info_boardSummary(bool* p_open);
	void showChild_Info_recentFiles();
	void showChild_Info_colorKey();
	void showChild_Info_issueDisplayed();
	void showChild_Info_thisFile();
	void	showChild_IO_rack(int board_inx, int port_inx);
	void showChild_Boards_boardEditor(int board_inx);
	void	showChild_boardInfo(int board_inx);
	void showChild_Output_duplicateSignal();
	void showChild_Output_partMismatch();
	void showChild_Output_bitByteFlip();
	void showChild_Output_IoGroupMismatch();


	void initImages(LPDIRECT3DDEVICE9 g_pd3dDevice);
	bool LoadTextureWithWIC(LPDIRECT3DDEVICE9 device, const wchar_t* filename, LPDIRECT3DTEXTURE9* out_texture);

	void HelpMarker(const char* label, const char* desc);
	ImVec4 get_partNumberColor(std::string thisPart);
	void SetExitFlag(bool exit)		{ EXIT_FLAG = exit; }
	void SetDemoFlag(bool flag)		{ DEV_DEMO_FLAG = flag; }
	
#pragma endregion

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

public:

	Application(LPDIRECT3DDEVICE9 g_pd3dDevice, ImFont *bodyFont, ImFont *headFont);

	void ShowConfigurationViewer(bool* app_open);

	bool GetExitFlag() const		{ return EXIT_FLAG; }
	bool GetDevModeFlag()			{ return appSettings.getDevMode(); }
	bool GetDemoFlag() const		{ return DEV_DEMO_FLAG;	}

};
