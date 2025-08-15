
#pragma region Headers
// ----- ----- ----- ----- ----- ----- ----- ----- ----- -----
// LOCAL HEADERS
#include "Application.h"

// ----- ----- ----- ----- ----- ----- ----- ----- ----- -----
#pragma endregion


    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                                                       -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region CONSTRUCTOR

Application::Application(LPDIRECT3DDEVICE9 g_pd3dDevice, ImFont *bodyFont, ImFont *headFont)
{
    initImages(g_pd3dDevice);
    SetExitFlag(false);

    body_defaultFont = bodyFont;
    header_defaultFont = headFont;

    RackHeader_defaultFont = io.Fonts->AddFontFromFileTTF(FileUtils::GetFilePath(FileUtils::FONT_KARLA_REGULAR), RackHeaderTxt_size);

    appSettings.setDisplayMode(appSettings.getDisplayMode());

    dockspace_flags |= ImGuiDockNodeFlags_AutoHideTabBar;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                   MAIN WINDOW & PANES                 -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Show Main Application / Dockspace

/**
*   @brief  This is the main function that handles displaying
*           all of the pages together to form the application.
* 
*   @param  bool app_open:   determinator to show the application
*/
void Application::ShowConfigurationViewer(bool* app_open) 
{
    if (app_open)
    {
        // We are using the ImGuiWindowFlags_NoDocking flag to make the parent window not dockable into,
        // because it would be confusing to have two docking targets within each others.
        ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::SetNextWindowViewport(viewport->ID);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
        window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;


        // When using ImGuiDockNodeFlags_PassthruCentralNode, DockSpace() will render our background
        // and handle the pass-thru hole, so we ask Begin() to not render a background.
        if (dockspace_flags & ImGuiDockNodeFlags_PassthruCentralNode)
            window_flags |= ImGuiWindowFlags_NoBackground;

        // Important: note that we proceed even if Begin() returns false (aka window is collapsed).
        // This is because we want to keep our DockSpace() active. If a DockSpace() is inactive,
        // all active windows docked into it will lose their parent and become undocked.
        // We cannot preserve the docking relationship between an active window and an inactive docking, otherwise
        // any change of dockspace/settings would lead to windows being stuck in limbo and never being visible.
        if (!opt_padding)       ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin("DockSpace Demo", app_open, window_flags);
        if (!opt_padding)       ImGui::PopStyleVar();

        if (opt_fullscreen)     ImGui::PopStyleVar(2);

        // Submit the DockSpace
        ImGuiIO& io = ImGui::GetIO();
        if (io.ConfigFlags & ImGuiConfigFlags_DockingEnable)
        {
            ImGuiID dockspace_id = ImGui::GetID("MyDockSpace");
            ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), dockspace_flags);
        }
        else
        {
            //ShowDockingDisabledMessage();
        }


        if (ImGui::BeginMenuBar())
        {
            show_appMenu();
            ImGui::EndMenuBar();
        }
        ImGui::End();

        show_Info(app_open);
        show_fileView(app_open);
        show_BoardsView(app_open);
        show_IoRacksView(app_open);
        show_outputView(app_open);

        if (appSettings.get_autoOpen_recentFile() && !configFile.isLoaded()) {
            configFile.openFile(appSettings.get_mostRecentFile());
            if (configFile.isLoaded()) {
                appSettings.set_boardDetailsState(appSettings.get_boardDetailsState(true), false);
            }
        }

        if (configFile.isLoaded() && appSettings.get_boardDetailsState(false)) 
            show_boardPortsView(app_open);
    }
    return;
}
#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Display Info Pane

/**
*	@brief	This function is responsible for displaying
*			the Info Pane Portion of the application.
*	@brief		This Pane Will Always Display
* 
*   @param  *p_open:    'state'
*/
void Application::show_Info(bool* p_open)
{
    if (p_open)
    {
        if (opt_noClose) p_open = NULL;

        ImGui::SetNextWindowPos(c_info, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(s_info, ImGuiCond_FirstUseEver);
        ImGui::Begin("ConfigView Info Pane", p_open, general_windowFlags);

        if (texture_companyLogo) ImGui::Image((ImTextureID)texture_companyLogo, s_Logo);
        ImGui::Separator();


        // --- --- Child Windows --- --- --- --- ---
        // ------- ----- ------- ------- ------- ---

        if (configFile.isLoaded())
            showChild_Info_thisFile();

        showChild_Info_localMachine();
        showChild_Info_boardSummary(p_open);
        
        
        if (!configFile.isLoaded())  
            showChild_Info_recentFiles();

        if (appSettings.get_IO_colorKeyState() && configFile.isLoaded())
            showChild_Info_colorKey();

        if (configFile.flag_signalDuplicate ||
            configFile.flag_signalPartNum_mismatch ||
            configFile.hasByteFlip() ||
            configFile.InOutMismatch)
        {
            showChild_Info_issueDisplayed();
        }

        // --- --- End Child Windows --- --- --- ---
        // ------- --- ----- ------- ------- ------- 

        ImGui::End();
    }
    return;
}
#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Show File View

/**
*   @brief  This Function handles displaying the file viewer.
*   @brief  This Page allows the user to view/edit the file they selected
*           in a 'Vanilla' way (how the file looks). This will act 
*           similar to any text editor like the 'Notepad' Application.
* 
*   @param  *p_open:    'state'
*/
void Application::show_fileView(bool* p_open)
{
    if (p_open)
    {
        if (opt_noClose) p_open = NULL;

        ImGui::SetNextWindowPos(c_viewer, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(s_viewer, ImGuiCond_FirstUseEver);

        ImGui::Begin("File Viewer", p_open, general_windowFlags);

        if (configFile.isLoaded())
        {
            std::string msg_fileSelect = "Loaded File:\t\t" + FileUtils::GetFileName(configFile.getFilePath());
            ImGui::Text(msg_fileSelect.c_str());
            ImGui::SetItemTooltip(configFile.getFilePath().c_str());
            ImGui::Separator();

            // Display raw JSON in multiline read-only text box
            ImGuiInputTextFlags flags = ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_AllowTabInput;
            std::string& REF_jsonTxt = configFile.get_rawJsonText();
            ImGui::InputTextMultiline("##JsonTextViewer", &REF_jsonTxt[0], REF_jsonTxt.size() + 1, ImVec2(-FLT_MIN, -FLT_MIN), flags);
            

        }
        else
        {
            ImGui::Text("No JSON file loaded.");
            ImGui::SameLine();
            if (ImGui::Button("Open File", sBtn_OpenFile))  configFile.openFileDialog();
            if (configFile.isLoaded()) appSettings.add_recentCfgFile(configFile.getFilePath());     // Saveing recently opened Config file path to settings file.

        }

        ImGui::End();
    }
    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Display Board-Ports Info View

/**
*	@brief  This Function handles displaying a more detailed
*           view of each board/card from the configuration file.
*/
void Application::show_boardPortsView(bool* p_open)
{
    if (p_open)
    {
        if (opt_noClose) p_open = NULL;

        ImGui::SetNextWindowPos(c_viewer, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(s_viewer, ImGuiCond_FirstUseEver);
        ImGui::Begin("Board-Port Viewer", p_open, general_windowFlags);

        bool formatFlag = false;
        int length_cardArray = sizeof(configFile.cardInfoArray) / sizeof(configFile.cardInfoArray[0]);
        for (int i = 0; i < length_cardArray; i++)
        {
            if (formatFlag) {
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();
            }
            if (configFile.cardInfoArray[i].initialized) {
                showChild_boardInfo(i);
                formatFlag = true;
            }
        }

        ImGui::End();
    }
    
    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Show IO View

/**
*   @brief  This Function handles displaying the IO/Rack viewer.
*   @brief  This Page allows the user to view the Configuration
*           File information as "IO-Screen" similar to the 
*           machine views IO-Screen.
*
*   @param  *p_open:    'state'
*/
void Application::show_IoRacksView(bool* p_open)
{
    if (p_open)
    {
        if (opt_noClose) p_open = NULL;

        ImGui::SetNextWindowPos(c_viewer, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(s_viewer, ImGuiCond_FirstUseEver);

        ImGui::Begin("IO View", p_open, general_windowFlags | ImGuiWindowFlags_HorizontalScrollbar);


        // ----- ----- Start Rack Displays ----- -----

        int rack_count = 0;                                 // Early Exit Flag For The Double Iteration Loop Below
        int cardInfo_inx = 0;
        for (const auto& board : configFile.cardInfoArray)  // might have to remove "const" 
        {
            int portInfo_inx = 0;
            for (const auto& port : board.portInfo)         // might have to remove "const" 
            {
                if (port.rackNum != -1) {
                    showChild_IO_rack(cardInfo_inx, portInfo_inx);
                    rack_count++;
                }
                if (rack_count == configFile.num_racks)     break;
                else ImGui::SameLine();
                portInfo_inx++;
            }
            if (rack_count == configFile.num_racks)     break;
            else ImGui::SameLine();
            cardInfo_inx++;
        }

        // ----- ----- End Rack Displays ----- -----

        ImGui::End();
    }
    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Show Boards View

/**
*	@brief  This Function handles displaying the Boards viewer.
*   @brief  This Page allows the user to view and edit the boards
*           that are read in from the configuration file and the 
*           interface card OBJ for each board port.
*
*   @param  *p_open:    'state'
*/
void Application::show_BoardsView(bool* p_open)
{
    if (p_open)
    {
        if (opt_noClose) p_open = NULL;

        ImGui::SetNextWindowPos(c_viewer, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(s_viewer, ImGuiCond_FirstUseEver);

        ImGui::Begin("Pcie Boards", p_open, general_windowFlags | ImGuiWindowFlags_HorizontalScrollbar);

        
        int cardInfo_inx = 0;
        for (auto& board : configFile.cardInfoArray) 
        {
            if (board.type != configFile.NotSet)
            {
                showChild_Boards_boardEditor(cardInfo_inx);
                ImGui::SameLine();
            }
            cardInfo_inx++;
        }


        ImGui::End();
    }
    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Show Lower Output View

/**
*	@brief	This function is responsible for displaying
*			the Output Pane (Lower Portion) of the application.
*	@brief		This Pane Will Usually Always Display
* 
*   @param  *p_open:    'state'
*/
void Application::show_outputView(bool* p_open)
{
    if (p_open)
    {
        if (opt_noClose) p_open = NULL;

        ImGui::SetNextWindowPos(c_viewer, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(s_viewer, ImGuiCond_FirstUseEver);

        ImGui::Begin("Output View", p_open, general_windowFlags);


        if (configFile.InOutMismatch)                   // --- In/Out Mismatch 
        {
            showChild_Output_IoGroupMismatch();
            ImGui::SameLine();
        }

        if (configFile.flag_signalPartNum_mismatch)     // --- Signal/PartNumber Mismatch 
        {
            showChild_Output_partMismatch();
            ImGui::SameLine();
        }

        if (configFile.flag_signalDuplicate)            // --- Duplicate Signals 
        {
            showChild_Output_duplicateSignal();
            ImGui::SameLine();
        }

        if (configFile.hasByteFlip())                   // --- Byte Flip 
        {
            showChild_Output_bitByteFlip();
            ImGui::SameLine();
        }


        ImGui::End();
    }

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                   DISPLAY MISC & CHILD WINDOWS        -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Application Menu Bar

/**
*   @breif  This function handles displaying the Application menu 
*           and all of the options allowed within the menu.
*/
void Application::show_appMenu()
{
    // ----- ----- MENU BAR:    'FILE' ----- -----

    if (ImGui::BeginMenu("File"))
    {
        ImGui::MenuItem("(File)", NULL, false, false);
        ImGui::Separator();

        if (ImGui::BeginMenu("New")) {
            ImGui::MenuItem("Configuration File", NULL, false, false);
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Open")) {
            if (ImGui::MenuItem("Configuration File")) {
                configFile.openFileDialog();
                if (configFile.isLoaded()) {
                    appSettings.add_recentCfgFile(configFile.getFilePath());
                    appSettings.set_boardDetailsState(appSettings.get_boardDetailsState(true), false);
                }
            }

            ImGui::Separator();
            if (ImGui::BeginMenu("Recent Files")) 
            {
                ImGui::MenuItem("Configuration Files", NULL, false, false);
                ImGui::Separator();

                for (int i = 9; i >= 0; i--) 
                {
                    if (appSettings.recentFilesArray[i].initialized) 
                    {
                        ImGui::PushID(i);
                        if (ImGui::MenuItem(FileUtils::GetFileName(appSettings.recentFilesArray[i].filepath).c_str())) {
                            configFile.openFile(appSettings.recentFilesArray[i].filepath);
                            if (configFile.isLoaded()) {
                                appSettings.add_recentCfgFile(configFile.getFilePath());
                                appSettings.set_boardDetailsState(appSettings.get_boardDetailsState(true), false);
                            }
                        }
                        ImGui::SetItemTooltip(appSettings.recentFilesArray[i].filepath.c_str());
                        ImGui::PopID();
                    }
                }
                
                ImGui::EndMenu();
            }

            ImGui::EndMenu();
        }
        

        ImGui::MenuItem("Save", "Ctrl + S", false, false);
        ImGui::MenuItem("Save As..", NULL, false, false);

        ImGui::EndMenu();
    }

    // ----- ----- MENU BAR:    'EDIT' ----- -----

    if (ImGui::BeginMenu("Edit"))
    {
        ImGui::MenuItem("(Edit)", NULL, false, false);

        ImGui::Separator();
        ImGui::MenuItem("Undo", NULL, false, false);
        ImGui::MenuItem("Redo", NULL, false, false);

        ImGui::Separator();
        if (ImGui::MenuItem("Clear Recent\nFile History")) appSettings.resetFileHistory(appSettings.RECENT_ALL);
        
        ImGui::EndMenu();
    }

    // ----- ----- MENU BAR:    'SETTINGS' ----- -----

    if (ImGui::BeginMenu("Settings"))
    {
        ImGui::MenuItem("(Settings)", NULL, false, false);
        ImGui::Separator();

        if (ImGui::MenuItem("Show/Hide Signal Colors Key", "", appSettings.get_IO_colorKeyState())) {
            if (appSettings.get_IO_colorKeyState()) appSettings.set_IO_colorKeyState(false);
            else appSettings.set_IO_colorKeyState(true);
        }
        if (ImGui::MenuItem("Auto Open Pcie-Board Details", "", appSettings.get_boardDetailsState(true))) {
            if (appSettings.get_boardDetailsState(true)) appSettings.set_boardDetailsState(false, true);
            else appSettings.set_boardDetailsState(true, true);
        }
        if (ImGui::MenuItem("Auto Open Most Recent File", "", appSettings.get_autoOpen_recentFile())) {
            if (appSettings.get_autoOpen_recentFile()) appSettings.set_autoOpen_recentFile(false);
            else appSettings.set_autoOpen_recentFile(true);
        }
        // Do tooltip for this option 

        ImGui::Separator();

        /*if (ImGui::BeginMenu("Dark/Light Mode")) {
            if (ImGui::MenuItem("Dark-Mode",  "", (appSettings.getDisplayMode() == appSettings.DARK_MODE)))     {   appSettings.setDisplayMode(appSettings.DARK_MODE);  }
            if (ImGui::MenuItem("Light-Mode", "", (appSettings.getDisplayMode() == appSettings.LIGHT_MODE)))    {   appSettings.setDisplayMode(appSettings.LIGHT_MODE); }
            ImGui::EndMenu();
        }*/
        if (ImGui::MenuItem("Enable DEV-Settings", "", appSettings.getDevMode())) {
            if (appSettings.getDevMode()) appSettings.setDevMode(false);
            else appSettings.setDevMode(true);
        }

        ImGui::Separator();
        ImGui::MenuItem("EXIT Application", "", &EXIT_FLAG);
        

        ImGui::EndMenu();
    }

    // ----- ----- MENU BAR:    'DEV - SETTINGS' ----- -----

    if (appSettings.getDevMode()) {
        if (ImGui::BeginMenu("DEV-Settings"))
        {
            ImGui::MenuItem("(DEV-Settings)", NULL, false, false);
            ImGui::Separator();

            if (ImGui::MenuItem("Close File")) configFile.Reset(true);

            if (ImGui::BeginMenu("Dark/Light Mode")) {
                if (ImGui::MenuItem("Dark-Mode", "", (appSettings.getDisplayMode() == appSettings.DARK_MODE))) { appSettings.setDisplayMode(appSettings.DARK_MODE); }
                if (ImGui::MenuItem("Light-Mode", "", (appSettings.getDisplayMode() == appSettings.LIGHT_MODE))) { appSettings.setDisplayMode(appSettings.LIGHT_MODE); }
                ImGui::EndMenu();
            }

            ImGui::MenuItem("Lib. Demo Window", NULL, &DEV_DEMO_FLAG);

            ImGui::Separator();

            ImGui::MenuItem("(Card-IO View)", NULL, false, false);
            ImGui::MenuItem("Table Borders", NULL, &opt_noBorders);

            ImGui::Separator();

            ImGui::MenuItem("Flags", NULL, false, false);
            ImGui::MenuItem("Padding", NULL, &opt_padding);
            ImGui::MenuItem("No Close", NULL, &opt_noClose);
            ImGui::Separator();
            if (ImGui::MenuItem("Flag: NoUndocking", "", (dockspace_flags & ImGuiDockNodeFlags_NoUndocking) != 0)) { dockspace_flags ^= ImGuiDockNodeFlags_NoUndocking; }
            if (ImGui::MenuItem("Flag: NoResize", "", (dockspace_flags & ImGuiDockNodeFlags_NoResize) != 0)) { dockspace_flags ^= ImGuiDockNodeFlags_NoResize; }
            if (ImGui::MenuItem("Flag: AutoHideTabBar", "", (dockspace_flags & ImGuiDockNodeFlags_AutoHideTabBar) != 0)) { dockspace_flags ^= ImGuiDockNodeFlags_AutoHideTabBar; }

            ImGui::EndMenu();
        }
    }

    // ----- ----- MENU BAR:    'HELP'  ----- ----- 

    if (ImGui::BeginMenu("Help")) 
    {
        // Editable fields
            // How to edit fields
        // How the program works; what each display is.
        // Program properties?


        ImGui::EndMenu();
    }

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (Info-Pane) Local Machine Information

/**
*	@brief  This function will display the child window responsible
*           for displaying local machine information on the Info-Pane.
*/
void Application::showChild_Info_localMachine() 
{
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.54f, 0.61f, 0.70f, 0.65f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);
    ImGui::BeginChild("LocalMachInfo", ImVec2(200.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_None);

    ImGui::PushFont(header_defaultFont);            // -- Header --
    ImGui::SeparatorText(" Local Machine Info: ");
    ImGui::PopFont();

    auto& jsonMap = configFile.getJsonRef();

    std::string tempPCode = " Not Set ";
    std::string tempMName = " Not Set ";
    std::string tempNMumStr = " Not Set ";

    if (configFile.isLoaded()) 
    {
        if (jsonMap.contains(CfgStr::Key::plant_code) && !jsonMap[CfgStr::Key::plant_code].empty())
            tempPCode = jsonMap[CfgStr::Key::plant_code];

        if (jsonMap.contains(CfgStr::Key::machName) && !jsonMap[CfgStr::Key::machName].empty())
            tempMName = jsonMap[CfgStr::Key::machName];

        if (jsonMap.contains(CfgStr::Key::machNum) && !jsonMap[CfgStr::Key::machNum].empty()) {
            int tempMNum = jsonMap[CfgStr::Key::machNum];
            tempNMumStr = std::to_string(tempMNum);
        }
    }

    // might need function to add either three value to json if json does not contain the key***

    int plant_inx = 0;
    const char* plants[] = { " CP ", " NC ", " AR ", " MZ ", " UT " };
    const char* plants_jsonStr[] = { "CP", "NC", "AR", "MZ", "UT" };
    const char* plant = plants[plant_inx];

    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4, 1));


    ImGui::Text("Plant Code: ");
    ImGui::SameLine(115);
    if (ImGui::BeginCombo(" ", plant, ImGuiComboFlags_NoPreview)) {
        for (int n = 0; n < IM_ARRAYSIZE(plants); n++)
        {
            const bool is_selected = (plant_inx == n);
            if (ImGui::Selectable(plants[n], is_selected)) {
                plant_inx = n;
                if (configFile.isLoaded()) jsonMap[CfgStr::Key::plant_code] = plants_jsonStr[plant_inx];
            }
            if (is_selected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine(135);  ImGui::Text(tempPCode.c_str());



    ImGui::Text("Machine Name: ");  ImGui::SameLine(115);
    char machine_name[64] = {};     strncpy_s(machine_name, tempMName.c_str(), sizeof(machine_name) - 1);
    ImGui::PushID(0);               ImGui::PushItemWidth(80.0f);
    ImGui::InputText("##Source", machine_name, IM_ARRAYSIZE(machine_name), ImGuiInputTextFlags_CharsNoBlank);
    // TODO: (Maybe?)   Perform Uppercase Operations on the first letter only and lower on the rest?
    if (configFile.isLoaded()) 
        jsonMap[CfgStr::Key::machName] = machine_name;
    ImGui::PopItemWidth();
    ImGui::PopID();



    ImGui::Text("Machine Number: ");    ImGui::SameLine(115);
    char machine_num[64] = {};          strncpy_s(machine_num, tempNMumStr.c_str(), sizeof(machine_num) - 1);
    ImGui::PushID(1);                   ImGui::PushItemWidth(80.0f);
    ImGui::InputText("##Source", machine_num, IM_ARRAYSIZE(machine_num), ImGuiInputTextFlags_CharsNoBlank | ImGuiInputTextFlags_CharsDecimal);
    if (configFile.isLoaded())  
        if (machine_num[0] != '\0') 
            jsonMap[CfgStr::Key::machNum] = std::stoi(machine_num);
    ImGui::PopItemWidth();
    ImGui::PopID();



    ImGui::PopStyleVar();   // FramePadding     (4, 1)


    ImGui::PushStyleColor(ImGuiCol_Button, clr_orange1_2);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, clr_orange2_2);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, (ImVec4)clr_forestGreen1);
    try {
        ImGui::Indent(107);
        if (configFile.isLoaded()) {
            if (ImGui::Button("Save Changes", ImVec2(80, 20))) 
            {
                configFile.updateFile();
            }
        }
    }
    catch (const std::exception& e) {
        OutputDebugStringA("\nJSON ERROR:\n\tUnable To Save New Value To Json File From Text-Input.\n\tError At >show_Info(...)>>\"Machine Name\" ");
    }
    ImGui::PopStyleColor(3);


    ImGui::PopStyleVar();   // FrameBorderSize  (1.0f)

    ImGui::EndChild();
    ImGui::PopStyleVar();   ImGui::PopStyleColor();

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (Info-Pane) Board Information

/**
*	@brief  Display the child windows within the info pane.
*           The child windows will display information related
*           to each card that is read in from the configuration
*           file.
* 
*   @param  card_inx:   this is the index of the card we are
*                       trying to display.
*/
void Application::showChild_Info_boardSummary(bool* p_open)
{
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.63f, 0.71f, 0.81f, 0.65f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);
    ImGui::BeginChild("ConfigBoards", ImVec2(200.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_None);

    ImGui::PushFont(header_defaultFont);
    ImGui::SeparatorText("Pcie Boards");
    ImGui::PopFont();

    // ----- ----- ----- ----- ----- ----- ----- 
    // ----- ----- Start Table ----- ----- ----- 

    ImGuiTableFlags tableFlags1 = 0;
    tableFlags1 |= ImGuiTableFlags_RowBg;
    tableFlags1 |= ImGuiTableFlags_BordersOuterH;
    tableFlags1 |= ImGuiTableFlags_BordersV;
    tableFlags1 |= ImGuiTableFlags_NoHostExtendX;

    if (ImGui::BeginTable("BoardView", 3, tableFlags1)) 
    {
        ImGuiStyle* style = &ImGui::GetStyle();
        ImVec4* colors = style->Colors;
        ImVec4 original_color = colors[ImGuiCol_Text];
        colors[ImGuiCol_Text] = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

        ImGui::TableSetupColumn(" Inx ", ImGuiTableColumnFlags_WidthFixed, 20);
        ImGui::TableSetupColumn(" Board ", ImGuiTableColumnFlags_WidthFixed, 60);
        ImGui::TableSetupColumn(" Racks ", ImGuiTableColumnFlags_WidthFixed, 0);
        ImGui::TableHeadersRow();

        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, clr_darkNavy_U32);
        colors[ImGuiCol_Text] = original_color;


        std::string rack_nums;
        std::string temp_index;
        int length_cardArray = sizeof(configFile.cardInfoArray) / sizeof(configFile.cardInfoArray[0]);
        for (int i = 0; i < length_cardArray; i++)
        {
            if (configFile.cardInfoArray[i].initialized) 
            {
                rack_nums = "";
                temp_index = "  " + std::to_string(configFile.cardInfoArray[i].index);
                
                if (configFile.cardInfoArray[i].hasRack) {
                    rack_nums = configFile.get_racksOnBoard_str(i);
                }

                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);  ImGui::Text(temp_index.c_str());
                ImGui::TableSetColumnIndex(1);  ImGui::Text(configFile.CardType_toStr[configFile.cardInfoArray[i].type].c_str());
                ImGui::TableSetColumnIndex(2);  ImGui::Text(rack_nums.c_str());
            }
        } // End - For Loop


        ImGui::EndTable();
    }

    // ----- -----  End Table  ----- -----
    // ----- ----- ----- ----- ----- ----- 

    ImGui::PushStyleColor(ImGuiCol_Button, clr_orange1_2);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, clr_orange2_2);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, (ImVec4)clr_forestGreen1);

    if (configFile.isLoaded())
        if (ImGui::Button("Expand Details", sBtn_ViewCard)) 
            if (!appSettings.get_boardDetailsState(false)) 
                appSettings.set_boardDetailsState(true, false);
            
    ImGui::SameLine();
    if (configFile.isLoaded())
        if (appSettings.get_boardDetailsState(false))
            if (ImGui::Button("Close", ImVec2(40, 20)))
                appSettings.set_boardDetailsState(false, false);

    
    ImGui::PopStyleColor(3);

    ImGui::EndChild();
    ImGui::PopStyleVar();   ImGui::PopStyleColor();

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (Info-Pane) Recent Files On Startup

/**
*	@brief  This child window will appear in the info-pane on startup
*           to display the recently opened files by the user and will
*           allow the user to select one of the recent files to open.
*/
void Application::showChild_Info_recentFiles() 
{
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.711f, 0.711f, 0.711f, 0.45f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);
    ImGui::BeginChild("Info-RecentFiles", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_None);

    ImGui::PushFont(header_defaultFont);
    ImGui::SeparatorText("Recent Files");
    ImGui::PopFont();

    bool selected = false;
    for (int i = 9; i >= 0; i--)
    {
        if (appSettings.recentFilesArray[i].initialized)
        {
            ImGui::PushID(i);
            
            if (ImGui::Selectable(FileUtils::GetFileName(appSettings.recentFilesArray[i].filepath).c_str(),
                selected, ImGuiSelectableFlags_AllowDoubleClick))
            {
                if (ImGui::IsMouseDoubleClicked(0)) 
                {
                    configFile.openFile(appSettings.recentFilesArray[i].filepath);
                    if (configFile.isLoaded()) 
                    {
                        appSettings.add_recentCfgFile(configFile.getFilePath());
                        appSettings.set_boardDetailsState(appSettings.get_boardDetailsState(false), false);
                    }
                }
            }

            ImGui::SetItemTooltip(appSettings.recentFilesArray[i].filepath.c_str());
            ImGui::PopID();
        }
    }

    ImGui::EndChild();

    ImGui::PopStyleVar();       // Child Window Rounding (5.0f)
    ImGui::PopStyleColor();     // Background Color

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (Info-Pane) Color Key/Legend

/**
*	@brief  Display a child window within the "Io Racks View" pane.
*   @brief  This child window displays a color key/legend for the
*           possible part-numbers in a configuration file.
*/
void Application::showChild_Info_colorKey()
{
    ImGuiChildFlags childWinFlags = 0;
    childWinFlags |= ImGuiChildFlags_AutoResizeX;
    childWinFlags |= ImGuiChildFlags_AutoResizeY;
    childWinFlags |= ImGuiChildFlags_Borders;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.63f, 0.71f, 0.81f, 0.65f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);

    ImGui::BeginChild("OutputView-ColorKey", ImVec2(0.0f, 0.0f), childWinFlags, ImGuiWindowFlags_None);


    // ----- ----- Start Key/Legend Table ----- ----- 

    ImGuiTableFlags tableFlags = 0;
    tableFlags |= ImGuiTableFlags_BordersH;
    tableFlags |= ImGuiTableFlags_BordersV;
    tableFlags |= ImGuiTableFlags_NoHostExtendX;

    if (appSettings.get_IO_colorKeyState() && (configFile.isLoaded()) && ImGui::BeginTable("RackColorKeyLegend", 3, tableFlags))
    {
        ImGui::TableSetupColumn("AC", ImGuiTableColumnFlags_WidthFixed, 46);
        ImGui::TableSetupColumn("DC", ImGuiTableColumnFlags_WidthFixed, 55);
        ImGui::TableSetupColumn("Misc", ImGuiTableColumnFlags_WidthFixed, 55);

        ImGui::PushFont(header_defaultFont);
        ImGui::TableNextRow();

        ImGui::TableSetColumnIndex(0);
        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(clr_black.x, clr_black.y, clr_black.z, 1.0f)));
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), configFile.PartNumber_toStr[configFile.Part_OAC5].c_str());

        ImGui::TableSetColumnIndex(1);
        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(clr_red.x, clr_red.y, clr_red.z, 1.0f)));
        ImGui::TextColored(ImVec4(0.0f, 0.0f, 0.0f, 1.0f), configFile.PartNumber_toStr[configFile.Part_ODC5].c_str());

        ImGui::TableSetColumnIndex(2);
        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(clr_blue.x, clr_blue.y, clr_blue.z, 1.0f)));
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), configFile.PartNumber_toStr[configFile.Part_WD5].c_str());

        ImGui::TableNextRow();

        ImGui::TableSetColumnIndex(0);
        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(clr_yellow.x, clr_yellow.y, clr_yellow.z, 1.0f)));
        ImGui::TextColored(ImVec4(0.0f, 0.0f, 0.0f, 1.0f), configFile.PartNumber_toStr[configFile.Part_IAC5].c_str());

        ImGui::TableSetColumnIndex(1);
        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(clr_gray.x, clr_gray.y, clr_gray.z, 1.0f)));
        ImGui::TextColored(ImVec4(0.0f, 0.0f, 0.0f, 1.0f), configFile.PartNumber_toStr[configFile.Part_IDC5].c_str());

        ImGui::TableSetColumnIndex(2);
        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(clr_white.x, clr_white.y, clr_white.z, 1.0f)));
        ImGui::TextColored(ImVec4(0.0f, 0.0f, 0.0f, 1.0f), "Not Set");


        ImGui::PopFont();
        ImGui::EndTable();
    } // END Table

    // ----- ----- End   Key/Legend Table ----- ----- 


    ImGui::EndChild();
    ImGui::PopStyleVar();   // Child Rounding (0.5)
    ImGui::PopStyleColor(); // Background Color : Child Window

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (Info-Pane) File Error/Issue Present

/**
*	@brief  This function will display if any error message are 
*           displayed in the Output pane.
*/
void Application::showChild_Info_issueDisplayed()
{
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(1.0f, 0.326f, 0.107f, 0.45f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10.0f);

    float maxHeight = ImGui::GetContentRegionAvail().y;
    ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(FLT_MAX, maxHeight));

    ImGui::BeginChild("Info-ErrorPresent", ImVec2(200.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_None);

    ImGui::PushFont(header_defaultFont);
    ImGui::SeparatorText("File Issue/s Present");
    ImGui::PopFont();


    if (configFile.flag_signalDuplicate) {
        HelpMarker("(?)", msg_err_sigDupe);
        ImGui::SameLine();
        ImGui::Text(" -> Signal Duplicates");
    }
    if (configFile.flag_signalPartNum_mismatch) {
        HelpMarker("(?)", msg_err_sigPartMismatch);
        ImGui::SameLine();
        ImGui::Text(" -> Signal/PartNum Mismatch");
    }
    if (configFile.hasByteFlip()) {
        HelpMarker("(?)", msg_err_byteFlip);
        ImGui::SameLine();
        ImGui::Text(" -> Byte Flip Found");
    }
    if (configFile.InOutMismatch) {
        HelpMarker("(?)", msg_err_IoGroupMismatch);
        ImGui::SameLine();
        ImGui::Text(" -> IO-Group Mismatch");
    }


    ImGui::EndChild();
    ImGui::PopStyleVar();   // ScrollBar Size (10.0)
    ImGui::PopStyleVar();   // Child Rounding (0.5)
    ImGui::PopStyleColor(); // Background Color : Child Window
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (Info-Pane) This->Filename/Filepath

/**
*	@brief  This child window will display the name of the file
*           opened by the user. when the filename is actively 
*           being hovered, will also display the full filepath.
*/
void Application::showChild_Info_thisFile()
{
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.54f, 0.61f, 0.70f, 0.65f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 10.0f);

    float maxHeight = ImGui::GetContentRegionAvail().y;
    ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(FLT_MAX, maxHeight));


    ImGui::BeginChild("Info-ThisFile", ImVec2(200.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_None);

    ImGui::Text(FileUtils::GetFileName(configFile.getFilePath()).c_str());
    ImGui::SetItemTooltip(configFile.getFilePath().c_str());

    ImGui::EndChild();


    ImGui::PopStyleVar();   // ScrollBar Size (10.0)
    ImGui::PopStyleVar();   // Child Rounding (0.5)
    ImGui::PopStyleColor(); // Background Color : Child Window

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (IoView)    Individual Rack Details/Channels

/**
*	@brief  Display a child window within the "Io Racks View" pane.
*   @brief  Each child window will represent one Rack and its 
*           respective information.
*   
*   @param  board_inx:  Index of the board in configFile.cardInfoArray[]
*   @param  port_inx:   Index of the board in configFile.cardInfoArray[].portInfo{}
*/
void Application::showChild_IO_rack(int board_inx, int port_inx)
{
    std::string winName = "RackChild-" + std::to_string(configFile.cardInfoArray[board_inx].portInfo[port_inx].rackNum);
    std::string tableName = "RackChildTable-" + std::to_string(configFile.cardInfoArray[board_inx].portInfo[port_inx].rackNum);
    std::string rackTitle = " RACK " + std::to_string(configFile.cardInfoArray[board_inx].portInfo[port_inx].rackNum);

    ImGuiTableFlags tableFlags = 0;
    tableFlags |= ImGuiTableFlags_BordersH;
    tableFlags |= ImGuiTableFlags_BordersV;

    ImGuiChildFlags childWinFlags = 0;
    childWinFlags |= ImGuiChildFlags_FrameStyle;
    childWinFlags |= ImGuiChildFlags_NavFlattened;

    ImGui::BeginChild(winName.c_str(), ImVec2(230.0f, 680.0f), childWinFlags, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    
    if (texture_IoBackground) ImGui::Image((ImTextureID)texture_IoBackground, ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y));
    
    ImGui::SetCursorPos(ImVec2(20, 10));

    ImGui::PushFont(RackHeader_defaultFont);
    ImGui::TextColored(ImVec4(0.0f, 0.0f, 0.0f, 1.0f), rackTitle.c_str());
    ImGui::SetItemTooltip(configFile.CardType_toStr[configFile.cardInfoArray[board_inx].type].c_str());
    ImGui::PopFont();


    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    // ----- ----- -----   START : Table   ----- ----- ----- ----- ----- ----- 

    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(5, 4));
    ImGui::Indent();

    if (ImGui::BeginTable(tableName.c_str(), 2, tableFlags, ImVec2(ImGui::GetContentRegionAvail().x - 20, 0)))
    {
        ImGui::TableSetupColumn("i", ImGuiTableColumnFlags_WidthFixed, 15);

        auto& channels = configFile.getJsonRef()
            [CfgStr::Key::motherboard][CfgStr::Key::slots][board_inx]
            [CfgStr::Key::board][CfgStr::Key::ports][port_inx][CfgStr::Key::interface_cards][0][CfgStr::Key::channels];
        
        bool newValues = false;
        static ImVec4 thisColor = ImVec4(clr_white.x, clr_white.y, clr_white.z, 1.0f);
        static std::string chosen_signal = INVALID_STR_1;
        static std::string chosen_partNum = INVALID_STR_1;

        for (int row = 0; row < 24; row++)
        {
            auto& thisChannel = channels[row];
            std::string jsonValue = INVALID_STR_1;
            ImVec4 thisCellColor = clr_white;
            std::string thisPart = INVALID_STR_1;

            if (!thisChannel.is_null() &&
                thisChannel.contains(CfgStr::Key::module) && !thisChannel[CfgStr::Key::module].is_null()) 
            {
                if (thisChannel[CfgStr::Key::module].contains(CfgStr::Key::signal) &&
                    !thisChannel[CfgStr::Key::module][CfgStr::Key::signal].is_null() && 
                    thisChannel[CfgStr::Key::module][CfgStr::Key::signal].contains(CfgStr::Key::name) &&
                    !thisChannel[CfgStr::Key::module][CfgStr::Key::signal][CfgStr::Key::name].is_null()) 
                {
                    jsonValue = thisChannel[CfgStr::Key::module][CfgStr::Key::signal][CfgStr::Key::name];
                }

                if (thisChannel[CfgStr::Key::module].contains(CfgStr::Key::part_number) &&
                    !thisChannel[CfgStr::Key::module][CfgStr::Key::part_number].is_null())
                {
                    thisPart = thisChannel[CfgStr::Key::module][CfgStr::Key::part_number];
                    thisCellColor = get_partNumberColor(thisPart);
                } // End - If Contains Json Key-Value Pairs For Part-Number

            } // End - If Channel Has Appropriate Key-Value Pairs
 
            ImGui::TableNextRow();
            ImGui::PushFont(header_defaultFont);
            ImGui::TableSetColumnIndex(0);                                      // COLUMN ZERO  - Port Numbers
            
            if(row < 8 || (row > 15 && row < 20)) 
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(0.88f, 0.88f, 0.88f, 0.90f)));
            else
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.90f)));
            
            std::string tempRowStr = std::to_string(row);
            ImGui::Selectable(tempRowStr.c_str(), 
                &(configFile.cardInfoArray[board_inx].portInfo[port_inx].channels[row].selected), ImGuiSelectableFlags_SpanAllColumns);

            ImGui::TableSetColumnIndex(1);                                      // COLUMN ONE   - Signal Names

            ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(thisCellColor));
            
            if ((ImGui::GetColorU32(thisCellColor) == ImGui::GetColorU32(clr_black)) ||
                (ImGui::GetColorU32(thisCellColor) == ImGui::GetColorU32(clr_blue)))
            {
                ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), jsonValue.c_str());
            }
            else
                ImGui::TextColored(ImVec4(0.0f, 0.0f, 0.0f, 1.0f), jsonValue.c_str());

            
            // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
            // ----- ----- -----   Signal Change Popup   ----- ----- ----- ----- ----- 

            ImVec2 center = ImGui::GetMainViewport()->GetCenter();
            ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

            ImGui::PushID(row);
            if (configFile.cardInfoArray[board_inx].portInfo[port_inx].channels[row].selected) {
                ImGui::OpenPopup(" Update Signal/Channel");
            }
            if (ImGui::BeginPopupModal(" Update Signal/Channel", NULL, ImGuiWindowFlags_AlwaysAutoResize))
            {
                std::string portTitle = " -   CHANNEL " + std::to_string(row);
                ImGui::SameLine(126);
                ImGui::Text(rackTitle.c_str()); ImGui::SameLine();
                ImGui::Text(portTitle.c_str());
                ImGui::Separator();

                ImGui::Text("Current Signal:\t");   ImGui::SameLine(130);  ImGui::Text(thisPart.c_str());
                ImGui::SameLine(200);   ImGui::Text(jsonValue.c_str());

                ImGui::Separator();


                // -----   Start : Combo   ----- ----- 
                // ----- ----- ----- ----- ----- -----
                ImGui::Text("Swap Signal To:\t");   ImGui::SameLine(130);
                int index = 0;

                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8, 1));

                if (ImGui::BeginCombo(" ", chosen_signal.c_str(), ImGuiComboFlags_HeightRegular))
                {
                    static ImGuiTextFilter filter;
                    if (ImGui::IsWindowAppearing())
                    {
                        ImGui::SetKeyboardFocusHere();
                        filter.Clear();
                    }
                    //ImGui::SetNextItemShortcut(ImGuiMod_Ctrl | ImGuiKey_F);
                    filter.Draw("##Filter", -FLT_MIN);


                    for (size_t n = 0; n < configFile.signalStr_ALL.size(); n++) {
                        const bool isSelected = (index == n);

                        ImGui::PushStyleVar(ImGuiStyleVar_SeparatorTextAlign, ImVec2(1.0f, 0.5f));
                        if (n == 0) ImGui::SeparatorText("AC-Output");
                        else if (n == configFile.signalStr_AcOut.size()) ImGui::SeparatorText("AC-Input");
                        else if (n == (configFile.signalStr_AcOut.size() + configFile.signalStr_AcIn.size())) ImGui::SeparatorText("DC-Input");
                        else if (n == (configFile.signalStr_AcOut.size() + configFile.signalStr_AcIn.size() + configFile.signalStr_DcIn.size())) ImGui::SeparatorText("DC-Output");
                        ImGui::PopStyleVar();

                        if (filter.PassFilter(configFile.signalStr_ALL[n].c_str()))
                        {
                            if (ImGui::Selectable(configFile.signalStr_ALL[n].c_str(), isSelected)) 
                            {
                                index = n;
                                chosen_signal = configFile.signalStr_ALL[n];

                                MachineConfig::PartNumber_enum thisPartNum = MachineConfig::pn_NotSet;
                                thisPartNum = configFile.get_partNum(chosen_signal);
                                chosen_partNum = configFile.PartNumber_toStr[thisPartNum];
                                //newSignalSelected = true;
                            }
                        }
                        
                        if (isSelected) ImGui::SetItemDefaultFocus();
                    }                                                   // ----- End : For-Loop : Signal-Strings    -----

                    ImGui::EndCombo();
                }
                ImGui::PopStyleVar();   // Frame Padding
                // ----- End : Combo ----- ----- ----- 
                // ----- ----- ----- ----- ----- ----- 
                
                if (chosen_partNum != INVALID_STR_1) {
                    thisColor = get_partNumberColor(chosen_partNum);
                    thisColor.w = 1.0f;
                }

                ImGui::Text("Swap Part-# To:\t"); ImGui::SameLine(130); //ImGui::SameLine(138);

                ImGui::PushItemFlag(ImGuiItemFlags_NoNav, true);
                ImGui::ColorButton(std::to_string(row).c_str(), thisColor, ImGuiColorEditFlags_None, ImVec2(20, 20));
                ImGui::PopItemFlag();
                
                ImGui::SameLine(160);
                ImGui::Text(chosen_partNum.c_str());


                // ----- ----- ----- ----- ----- ----- 
                // ----- -----   Buttons   ----- ----- 

                ImGui::Separator();
                if ((ImGui::Button(" Save Changes ") && (chosen_signal != INVALID_STR_1)) || (chosen_signal != INVALID_STR_1))
                {
                    if (thisChannel.contains(CfgStr::Key::module))
                    {
                        if (thisChannel[CfgStr::Key::module].is_null()) {
                            thisChannel[CfgStr::Key::module] = configFile.module_replacement;
                        }

                        thisChannel[CfgStr::Key::module][CfgStr::Key::part_number] = chosen_partNum;
                        thisChannel[CfgStr::Key::module][CfgStr::Key::signal][CfgStr::Key::name] = chosen_signal;

                        configFile.cardInfoArray[board_inx].portInfo[port_inx].channels[row].part_number = chosen_partNum;
                        configFile.cardInfoArray[board_inx].portInfo[port_inx].channels[row].signalStr = chosen_signal;

                        newValues = true;
                    }
                    configFile.cardInfoArray[board_inx].portInfo[port_inx].channels[row].selected = false;
                }

                ImGui::SameLine();
                
                if (ImGui::Button(" Close ")) {
                    thisColor = ImVec4(clr_white.x, clr_white.y, clr_white.z, 1.0f);
                    configFile.cardInfoArray[board_inx].portInfo[port_inx].channels[row].selected = false;
                    chosen_partNum = INVALID_STR_1;
                    chosen_signal = INVALID_STR_1;
                    ImGui::CloseCurrentPopup();
                }

                ImGui::SameLine(260);  

                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 0.0f, 0.0f, 0.80f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.90f, 0.0f, 0.0f, 0.80f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, (ImVec4)clr_forestGreen1);
                if (ImGui::Button(" Remove Signal ") && (!thisChannel[CfgStr::Key::module].is_null()))
                {
                    ImGui::OpenPopup(" Confirm Signal Deletion ");
                    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
                }
                ImGui::PopStyleColor(3);
                if (ImGui::BeginPopupModal(" Confirm Signal Deletion ", NULL, ImGuiWindowFlags_AlwaysAutoResize))
                {
                    ImGui::Text("If You Remove This Signal It Will Be\nRemoved From The Configuration File.");
                    ImGui::Text("\t-> Would You Like To Proceed?");

                    // add a button/text asking "Dont Ask Me Again" with value in UserSettings.json

                    ImGui::Separator(); ImGui::Spacing();
                    if (ImGui::Button(" Confirm Removal ")) {
                        thisChannel[CfgStr::Key::module] = nullptr;
                        newValues = true;
                        configFile.cardInfoArray[board_inx].portInfo[port_inx].channels[row].selected = false;
                        ImGui::CloseCurrentPopup();
                    }
                    ImGui::SameLine();
                    if (ImGui::Button(" Cancel "))
                        ImGui::CloseCurrentPopup();

                    ImGui::EndPopup();
                }
                // ----- ----- End Buttons ----- ----- 
                // ----- ----- ----- ----- ----- ----- 

                //ImGui::SameLine();
                //if (ImGui::Button(" Signal-List ")) {
                //    // display similar popup window that displays an organized list of the signals.
                //}
                if (newValues) ImGui::CloseCurrentPopup();

                ImGui::EndPopup();
            }
            ImGui::PopID();
            
            // ----- ----- -----   END : Signal Change Popup   ----- ----- ----- ----- 
            // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 


            ImGui::PopFont();
            // MIGHT NEED TO INSERT ERROR CATCH HERE IN CASE THERE ARE NOT ENOUGH ELEMENTS IN THE JSON ARRAY.
        } // END For-Loop (for each row)

        if (newValues) 
        {
            chosen_partNum = INVALID_STR_1;
            chosen_signal = INVALID_STR_1;
            thisColor = ImVec4(clr_white.x, clr_white.y, clr_white.z, 1.0f);

            try {
                configFile.updateFile();
                OutputDebugStringA("\n SUCCESS, Updated Json File Successfully:\n\t\t Success At -> Application::showChild_IO_rack(...) \"Button(Save Changes)\"\n");
            }
            catch (const std::exception& e) {
                OutputDebugStringA("\n ERROR, Failed To Update Json File:\n\t\t Failed At -> Application::showChild_IO_rack(...) \"Button(Save Changes)\"\n");
            }
            newValues = false;
        }

        ImGui::EndTable();
    }
    ImGui::Unindent();
    ImGui::PopStyleVar();   // Cell Padding Style Change

    // ----- ----- -----    END : Table    ----- ----- ----- ----- ----- ----- 
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

    ImGui::EndChild();
    
    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (Boards)    Individual Board Details/Editor

/**
*	@brief  Display a child window within the "Board Editor View" pane.
*   @brief  Each child window will represent one Pcie board and its 
*           respective information.
*   
*   @param  board_inx:  Index of the board in configFile.cardInfoArray[]
*/
void Application::showChild_Boards_boardEditor(int board_inx)
{
    std::string boardName = "Board: " +
        configFile.CardType_toStr[configFile.cardInfoArray[board_inx].type] +
        " (" + std::to_string(configFile.cardInfoArray[board_inx].index) + ")";

    ImGuiChildFlags childWinFlags = 0;
    //childWinFlags |= ImGuiChildFlags_FrameStyle;
    childWinFlags |= ImGuiChildFlags_NavFlattened;

    ImGuiWindowFlags genWinFlags = 0;
    genWinFlags |= ImGuiWindowFlags_NoBackground;
    genWinFlags |= ImGuiWindowFlags_NoScrollbar;
    genWinFlags |= ImGuiWindowFlags_NoScrollWithMouse;

    ImGui::BeginChild(boardName.c_str(), ImVec2(400.0f, 580.0f), childWinFlags, genWinFlags);

    if (texture_PcieBoard) ImGui::Image((ImTextureID)texture_PcieBoard, ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y));

    ImGui::SetCursorPos(ImVec2(130, 10));
    ImGui::PushFont(RackHeader_defaultFont);
    ImGui::TextColored(ImVec4(0.0f, 0.0f, 0.0f, 1.0f), boardName.c_str());
    ImGui::PopFont();


    // need condition for if the board is of type Pcie144, since 144's port '1.1' is placed above the board.
    float y_zero = 60.0f;
    float y_one = 140.0f;
    float y_two = 380.0f;

    float pos_increment = 50.0f;
    ImVec4 white = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    ImVec4 white2 = ImVec4(1.0f, 1.0f, 1.0f, 0.40f);

    float ports_up_top = 0.0f;
    if (configFile.cardInfoArray[board_inx].type == configFile.Card_Pcie144)
        ports_up_top = 4.0f;
    else if (configFile.cardInfoArray[board_inx].type == configFile.Card_Pcie7296)
        ports_up_top = 2.0f;


    ImGui::PushFont(RackHeader_defaultFont);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);                   // Frame Boarder
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4, 1));              // Frame Padding
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.0f, 0.0f, 0.0f, 1.0f));     // Frame Colors ...
    ImGui::PushStyleColor(ImGuiCol_Button, white);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, white2);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, white);

    ImGuiStyle& style = ImGui::GetStyle();
    static ImGuiStyle saved_style = ImGui::GetStyle();
    style.ButtonTextAlign = ImVec2(0.0f, 0.50f);


    ImVec2 cursor_pos = ImVec2(75.0f, 0.0f);
    float port_num = board_inx + 1.1f;
    float i = 0.0f;
    for (auto& port : configFile.cardInfoArray[board_inx].portInfo)
    {
        if (configFile.cardInfoArray[board_inx].type == configFile.Card_Pcie144) 
        {
            if (i == 0.0f)  cursor_pos.y = y_zero;
            else            cursor_pos.y = y_one + (pos_increment * (i - 1.0f));
        }
        else {
            cursor_pos.y = y_one + (pos_increment * i);
        }
        
        if (i >= ports_up_top)  cursor_pos.y = y_two + (pos_increment * (i - (ports_up_top - 1.0f)));

        ImGui::SetCursorPos(cursor_pos);
        
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(1) << port_num;
        std::string port_label = "Port " + oss.str() + " - " + port.label_port;

        ImGui::Button(port_label.c_str(), ImVec2(270.0f, 30.0f));

        port_num += 0.1f;
        i++;
    }

    style = saved_style;

    ImGui::PopStyleColor(4);    // Button Colors
    ImGui::PopStyleVar();       // FramePadding     (4, 1)
    ImGui::PopStyleVar();       // FrameBorderSize  (1.0f)
    ImGui::PopFont();


    ImGui::EndChild();

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (Output)    Duplicate Signals

/**
*	@brief  this function will display a child window in the info-pane
*           to show which signal duplicates have been found.
*
*   @section    A signal duplicate is a signal that is found in more
*               than one channel across all of the (Rack Only) channels.
*/
void Application::showChild_Output_duplicateSignal()
{
    ImGuiChildFlags childWinFlags = 0;
    childWinFlags |= ImGuiChildFlags_AutoResizeX;
    childWinFlags |= ImGuiChildFlags_AutoResizeY;
    childWinFlags |= ImGuiChildFlags_Borders;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.711f, 0.711f, 0.711f, 0.45f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 12.0f);

    float maxHeight = ImGui::GetContentRegionAvail().y;
    ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(FLT_MAX, maxHeight));

    ImGui::BeginChild("OutputView-DupSignal", ImVec2(0.0f, 0.0f), childWinFlags, ImGuiWindowFlags_None);

    ImGui::PushFont(header_defaultFont);
    ImGui::SeparatorText("Duplicate Signals");
    ImGui::PopFont();

    // ----- ----- Start    Table ----- -----
    ImGuiTableFlags tableFlags = 0;
    tableFlags |= ImGuiTableFlags_BordersH;
    tableFlags |= ImGuiTableFlags_BordersV;
    tableFlags |= ImGuiTableFlags_NoHostExtendX;

    ImGui::PushFont(header_defaultFont);

    ImGui::Spacing();
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    // ----- ----- -----  Table : Non-Nested (Outer)   ----- ----- ----- ----- 

    ImVec4 Red = ImVec4(1.0f, 0.0f, 0.0f, 0.95f);

    if (ImGui::BeginTable("DuplicateSignals", 1, tableFlags))
    {
        ImGui::TableSetupColumn("DupeSignalInfo", ImGuiTableColumnFlags_WidthFixed, 0.0);

        int i = 0;
        for (const auto& signal : configFile.duplicate_signals)
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);

            ImGui::Spacing();

            ImVec4 thisColor;
            thisColor = get_partNumberColor(signal.part_number);
            thisColor.w = 1.0f;

            std::string btnLabel = signal.part_number + " :" + std::to_string(i);

            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
            ImGui::PushItemFlag(ImGuiItemFlags_NoNav, true);
            ImGui::ColorButton(btnLabel.c_str(), thisColor, ImGuiColorEditFlags_None, ImVec2(20, 20));
            ImGui::PopItemFlag();
            ImGui::PopStyleVar();   // FrameBorderSize  (1.0f)

            ImGui::SameLine();
            ImGui::Text(configFile.duplicate_signals[i].signal_name.c_str());

            // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
            // ----- ----- ----- Table : Nested (Inner)  ----- ----- ----- ----- ----- 
            if (ImGui::BeginTable("DuplicateSignalsInner", 2, tableFlags))
            {
                ImGuiStyle* style = &ImGui::GetStyle();
                ImVec4* colors = style->Colors;
                ImVec4 original_color = colors[ImGuiCol_Text];
                colors[ImGuiCol_Text] = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

                ImGui::TableSetupColumn(" Rack ", ImGuiTableColumnFlags_WidthFixed, 75);
                ImGui::TableSetupColumn(" Channel ", ImGuiTableColumnFlags_WidthFixed, 80);
                ImGui::TableHeadersRow();

                ImGui::Indent();
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, clr_darkNavy_U32);
                colors[ImGuiCol_Text] = original_color;
                // ----- End Table Headers -----

                for (const auto& pair : signal.dupSig)
                {
                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(Red));
                    ImGui::Indent();
                    ImGui::Text(std::to_string(pair.first).c_str());
                    ImGui::Unindent();


                    ImGui::TableSetColumnIndex(1);
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(Red));
                    ImGui::Indent();
                    ImGui::Text(std::to_string(pair.second).c_str());
                    ImGui::Unindent();
                }

                ImGui::Unindent();

                ImGui::EndTable();
            }
            // ----- ----- -----   END : Table (Inner)   ----- ----- ----- ----- ----- 
            // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

            i++;
        } // End For Loop : Rows

        ImGui::EndTable();
    }
    // ----- ----- -----   END : Table (Outer)   ----- ----- ----- ----- ----- 
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 


    ImGui::PopFont();

    ImGui::EndChild();
    ImGui::PopStyleVar();           // ScrollBarSize (12.0)
    ImGui::PopStyleVar();           // Child Rounding (0.5)
    ImGui::PopStyleColor();         // Background Color : Child Window

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (Output)    Json File -> Signal PartNumber MisMatch

/**
*	@brief  Call this function to display an error message regarding a 
*           part number mismatch. 
*   @brief  A part number mismatch error means that a signal is labeled
*           as the wrong part in the read in configuration.json file.
*/
void Application::showChild_Output_partMismatch() 
{
    ImGuiChildFlags childWinFlags = 0;
    childWinFlags |= ImGuiChildFlags_AutoResizeX;
    childWinFlags |= ImGuiChildFlags_AutoResizeY;
    childWinFlags |= ImGuiChildFlags_Borders;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.711f, 0.711f, 0.711f, 0.45f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 12.0f);

    float maxHeight = ImGui::GetContentRegionAvail().y;
    ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(FLT_MAX, maxHeight));

    ImGui::BeginChild("Output-SignalPartMismatch", ImVec2(0.0f, 0.0f), childWinFlags, ImGuiWindowFlags_None);

    ImGui::PushFont(header_defaultFont);
    ImGui::SeparatorText("Signal-Part Mismatch");
    ImGui::PopFont();

    /*
    *   IDEA:
    *       - BUTTON:   Expand/Hide The Large Part (all the mismatches).
    *           - OR:   BUTTON: 
    *                       (hide) = Only shows the signal names and hides the rest
    *                       (show) = Displays the; signal name, current part, correct part, and button to update values.
    *       - MAIN:     display all mismatches on a small window.
    *       - BUTTON/S: have a button to apply correct parts for either individual or all mismatches.
    */

    // ----- ----- ----- ----- ----- ----- 
    // ----- ----- Start Table ----- -----
    
    ImGuiTableFlags tableFlags = 0;
    tableFlags |= ImGuiTableFlags_BordersH;
    tableFlags |= ImGuiTableFlags_BordersV;
    tableFlags |= ImGuiTableFlags_NoHostExtendX;

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    // ----- ----- -----  Table : Non-Nested (Outer)   ----- ----- ----- ----- 
    if (ImGui::BeginTable("SignalPartNumMismatch-OuterTable", 1, tableFlags))
    {
        ImGui::TableSetupColumn("SigPart-MismatchInfo", ImGuiTableColumnFlags_WidthFixed, 0.0);

        bool newValues = false;
        int ID = 0;

        for (const auto& mismatch : configFile.mismatch_signalPartNum)
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);

            ImGui::SameLine();
            ImGui::PushFont(header_defaultFont);
            ImGui::Indent();    ImGui::Indent();
            ImGui::Text(mismatch.signal_name.c_str());
            ImGui::Unindent();  ImGui::Unindent();
            ImGui::PopFont();


            // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
            // ----- ----- ----- Table : Nested (Inner)  ----- ----- ----- ----- ----- 
            if (ImGui::BeginTable("SignalPartNumMismatch-InnerTable", 3, tableFlags))
            {
                ImGui::TableSetupColumn(" Label ", ImGuiTableColumnFlags_WidthFixed, 40);
                ImGui::TableSetupColumn(" Part-Num ", ImGuiTableColumnFlags_WidthFixed, 40);
                ImGui::TableSetupColumn(" Pt-Color ", ImGuiTableColumnFlags_WidthFixed, 15);
                // ----- End Table Headers -----

                ImVec4 current_color, correct_color;
                current_color = get_partNumberColor(mismatch.partNum_cfg);  current_color.w = 1.0f;
                correct_color = get_partNumberColor(mismatch.partNum_correct);  correct_color.w = 1.0f;

                ImGui::TableNextRow();

                ImGui::TableSetColumnIndex(0);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, 
                    ImGui::GetColorU32(ImVec4(clr_darkNavy_V4.x, clr_darkNavy_V4.y, clr_darkNavy_V4.z, 0.4f)));
                ImGui::Text("Current"); 

                ImGui::TableSetColumnIndex(1);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.0f)));
                ImGui::Text(mismatch.partNum_cfg.c_str());

                ImGui::TableSetColumnIndex(2);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(current_color));


                ImGui::TableNextRow();

                ImGui::TableSetColumnIndex(0);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, 
                    ImGui::GetColorU32(ImVec4(clr_darkNavy_V4.x, clr_darkNavy_V4.y, clr_darkNavy_V4.z, 0.4f)));
                ImGui::Text("Correct");

                ImGui::TableSetColumnIndex(1);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.0f)));
                ImGui::Text(mismatch.partNum_correct.c_str());

                ImGui::TableSetColumnIndex(2);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(correct_color));


                ImGui::EndTable();  // Inner Table
            }
            // ----- ----- -----   END : Table (Inner)   ----- ----- ----- ----- ----- 
            // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

            ImGui::PushID(ID);                                              // ID-Button
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);       // FrameBorderSize
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4, 1));  // FramePadding

            ImGui::SameLine();
            if (ImGui::Button("Update\nPart-#", ImVec2(55.0f, 40)))
            {
                configFile.updatePair_SignalPartNum(mismatch.signal_name, mismatch.partNum_cfg, mismatch.partNum_correct);
                newValues = true;
            }

            ImGui::PopStyleVar();   // FramePadding     (4, 1)
            ImGui::PopStyleVar();   // FrameBorderSize  (1.0f)
            ImGui::PopID();         // ID-Button

            ID++;
        }   // END - For Loop

        if (newValues)
        {
            try {
                configFile.updateFile();
                OutputDebugStringA("\n SUCCESS, Updated Json File Successfully:\n\t\t Success At -> Application::showChild_Output_partMismatch(...)\n\t\t Function Call: \"updateFile()\"");
            }
            catch (const std::exception& e) {
                OutputDebugStringA("\n ERROR, Failed To Update Json File:\n\t\t Failed At -> Application::showChild_Output_partMismatch(...)\n\t\t Function Call: \"updateFile()\"");
            }
            newValues = false;
        }

        ImGui::EndTable();      // Outer Table
    }
    // ----- ----- -----   END : Table (Outer)   ----- ----- ----- ----- ----- 
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 


    ImGui::EndChild();
    ImGui::PopStyleVar();   // ScrollBar Size (10.0)
    ImGui::PopStyleVar();   // Child Rounding (0.5)
    ImGui::PopStyleColor(); // Background Color : Child Window

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (Output)    Bit/Byte Flip 

/**
*	@brief  This function will display our error message for if
*           the conditions of the bit/byte flip are met.
*/
void Application::showChild_Output_bitByteFlip() 
{
    ImGuiChildFlags childWinFlags = 0;
    childWinFlags |= ImGuiChildFlags_AutoResizeX;
    childWinFlags |= ImGuiChildFlags_AutoResizeY;
    childWinFlags |= ImGuiChildFlags_Borders;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.711f, 0.711f, 0.711f, 0.45f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 12.0f);

    float maxHeight = ImGui::GetContentRegionAvail().y;
    ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(FLT_MAX, maxHeight));

    ImGui::BeginChild("Output-ByteFlipPresent", ImVec2(0.0f, 0.0f), childWinFlags, ImGuiWindowFlags_None);

    ImGui::PushFont(header_defaultFont);
    ImGui::SeparatorText("Bit/Byte Flip Present");
    ImGui::PopFont();

    std::string rackNumbers;
    for (const auto& board : configFile.cardInfoArray) {
        if (board.hasByteFlip) {
            rackNumbers += std::to_string(board.portInfo[0].rackNum);
        }
    }
    rackNumbers = "Bit/Byte Flip Present For Racks: " + rackNumbers;

    ImGui::Text(rackNumbers.c_str());

    ImGui::Separator();
    std::string result = std::string(msg_err_byteFlipConditions) + "\n\n" + msg_err_byteFlip;
    HelpMarker("What This Means -> (?)", result.c_str());

    ImGui::EndChild();
    ImGui::PopStyleVar();   // ScrollBar Size (12.0)
    ImGui::PopStyleVar();   // Child Rounding (0.5)
    ImGui::PopStyleColor(); // Background Color : Child Window
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (Output)    In-Out Group Mismatch

/**
*	@brief  This function will display an error message if there
*           are any parts that are in the wrong IO Grouping.
*           (ie; if there is an "In" in a "out" byte and vise versa).
*/
void Application::showChild_Output_IoGroupMismatch()
{
    ImGuiChildFlags childWinFlags = 0;
    childWinFlags |= ImGuiChildFlags_AutoResizeX;
    childWinFlags |= ImGuiChildFlags_AutoResizeY;
    childWinFlags |= ImGuiChildFlags_Borders;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.711f, 0.711f, 0.711f, 0.45f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 12.0f);

    float maxHeight = ImGui::GetContentRegionAvail().y;
    ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(FLT_MAX, maxHeight));

    ImGui::BeginChild("Output-IoGroupMismatch", ImVec2(0.0f, 0.0f), childWinFlags, ImGuiWindowFlags_None);

    ImGui::PushFont(header_defaultFont);
    ImGui::SeparatorText("In/Out Group Mismatch");
    ImGui::PopFont();


    // ----- ----- ----- ----- ----- ----- 
    // ----- ----- Start Table ----- -----

    ImGuiTableFlags tableFlags = 0;
    tableFlags |= ImGuiTableFlags_BordersH;
    tableFlags |= ImGuiTableFlags_BordersV;
    tableFlags |= ImGuiTableFlags_NoHostExtendX;

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    // ----- ----- -----  Table : Non-Nested (Outer)   ----- ----- ----- ----- 
    if (ImGui::BeginTable("IoGroupMismatch-OuterTable", 1, tableFlags))
    {
        ImGui::TableSetupColumn("MismatchInfo", ImGuiTableColumnFlags_WidthFixed, 0.0);

        int i = 0;
        for (const auto& channel : configFile.InOut_Mismatch)
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);

            ImVec4 thisColor;
            thisColor = get_partNumberColor(configFile.PartNumber_toStr[channel.partNum]);
            thisColor.w = 1.0f;

            std::string btnLabel = configFile.PartNumber_toStr[channel.partNum] + " :" + std::to_string(i);

            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
            ImGui::PushItemFlag(ImGuiItemFlags_NoNav, true);
            ImGui::ColorButton(btnLabel.c_str(), thisColor, ImGuiColorEditFlags_None, ImVec2(20, 20));
            ImGui::PopItemFlag();
            ImGui::PopStyleVar();   // FrameBorderSize  (1.0f)

            std::string location = "RACK " + std::to_string(channel.rackNum) +
                "  -  " + "CHANNEL " + std::to_string(channel.channelNum);
            ImGui::SameLine();
            ImGui::PushFont(header_defaultFont);
            ImGui::Text(location.c_str());
            ImGui::PopFont();

            // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
            // ----- ----- ----- Table : Nested (Inner)  ----- ----- ----- ----- ----- 
            if (ImGui::BeginTable("IoGroupMismatch-InnerTable", 3, tableFlags))
            {
                ImGuiStyle* style = &ImGui::GetStyle();
                ImVec4* colors = style->Colors;
                ImVec4 original_color = colors[ImGuiCol_Text];
                colors[ImGuiCol_Text] = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

                ImGui::TableSetupColumn(" ", ImGuiTableColumnFlags_WidthFixed, 40);
                ImGui::TableSetupColumn("In/Out", ImGuiTableColumnFlags_WidthFixed, 40);
                ImGui::TableSetupColumn(" Part-Num ", ImGuiTableColumnFlags_WidthFixed, 100);
                ImGui::TableHeadersRow();

                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, clr_darkNavy_U32);
                colors[ImGuiCol_Text] = original_color;
                // ----- End Table Headers -----

                ImGui::TableNextRow();

                ImGui::TableSetColumnIndex(0);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(clr_darkNavy_V4.x, clr_darkNavy_V4.y, clr_darkNavy_V4.z, 0.4f)));
                ImGui::Text("Current");

                ImGui::TableSetColumnIndex(1);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.0f)));
                ImGui::Text(configFile.CtrlReg_toStr[channel.currentIO].c_str());

                ImGui::TableSetColumnIndex(2);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.0f)));
                ImGui::Text(configFile.PartNumber_toStr[channel.partNum].c_str());



                ImGui::TableNextRow();

                ImGui::TableSetColumnIndex(0);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(clr_darkNavy_V4.x, clr_darkNavy_V4.y, clr_darkNavy_V4.z, 0.4f)));
                ImGui::Text("Correct");

                ImGui::TableSetColumnIndex(1);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.0f)));
                ImGui::Text(configFile.CtrlReg_toStr[channel.correctIO].c_str());

                ImGui::TableSetColumnIndex(2);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.0f)));
                std::string tempPartNums = "";
                if (channel.currentIO == configFile.CReg_Out)
                    tempPartNums = configFile.PartNumber_toStr[configFile.Part_IAC5] + ", " + configFile.PartNumber_toStr[configFile.Part_IDC5];
                else if (channel.currentIO == configFile.CReg_In)
                    tempPartNums = configFile.PartNumber_toStr[configFile.Part_OAC5] +
                    ", " + configFile.PartNumber_toStr[configFile.Part_ODC5] +
                    ", " + configFile.PartNumber_toStr[configFile.Part_WD5];
                else
                    tempPartNums = "Application Error";
                ImGui::Text(tempPartNums.c_str());


                ImGui::EndTable();
            }
            // ----- ----- -----   END : Table (Inner)   ----- ----- ----- ----- ----- 
            // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

            i++;
        }   // END - For Loop

        ImGui::EndTable();
    }
    // ----- ----- -----   END : Table (Outer)   ----- ----- ----- ----- ----- 
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    
    ImGui::EndChild();
    ImGui::PopStyleVar();   // ScrollBar Size (12.0)
    ImGui::PopStyleVar();   // Child Rounding (0.5)
    ImGui::PopStyleColor(); // Background Color : Child Window
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Child Window: (Board-Info)    Individual Board Details/Ports

/**
*	@brief  This function is used to display port information
*           such as the interface card-type at each port and
*           the control register details.
* 
*   @param  (int)board_inx: The index value of the board within
*               the "cardInfoArray[]" array.
*/
void Application::showChild_boardInfo(int board_inx)
{
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 5.0f);

    // ----- ----- HEADER: "Card/Board Type" "Index-Value"  ----- ----- -----
        //    IDEA: Make the header a Child-Window, center the text and set a background color
    std::string header_thisCard = configFile.CardType_toStr[configFile.cardInfoArray[board_inx].type];
    header_thisCard = header_thisCard + "\t: " + std::to_string(configFile.cardInfoArray[board_inx].index);
    ImGui::PushFont(header_defaultFont);
    ImGui::SeparatorText(header_thisCard.c_str());
    ImGui::PopFont();
    // ----- ----- END HEADER       ----- ----- ----- ----- ----- ----- -----



    // ----- ----- CHILD WINDOW: Card/Board Information ----- ----- ----- -----
    ImGuiTableFlags tableFlags = 0;
    tableFlags |= ImGuiTableFlags_Resizable;
    tableFlags |= ImGuiTableFlags_RowBg;
    if (!opt_noBorders) {
        tableFlags |= ImGuiTableFlags_BordersOuterH;
        tableFlags |= ImGuiTableFlags_BordersV;
    }

    ImGui::BeginChild(header_thisCard.c_str(), ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_NavFlattened);

    // ----- ----- Card View Table ----- -----
    if (ImGui::BeginTable("CardDetailView", 4, tableFlags)) {
        ImGui::TableSetupColumn(" Ports ", ImGuiTableColumnFlags_WidthFixed, 0);
        ImGui::TableSetupColumn(" Type ", ImGuiTableColumnFlags_WidthFixed, 0);
        ImGui::TableSetupColumn(" Rack ", ImGuiTableColumnFlags_WidthFixed, 0);
        ImGui::TableSetupColumn(" Label ", ImGuiTableColumnFlags_WidthStretch, 0);
        ImGui::TableHeadersRow();

        double portCount = board_inx + 1.1;
        for (const auto& port : configFile.cardInfoArray[board_inx].portInfo)
        {
            if ((portCount == 1.1) && (port.rackNum != -1) &&
                (configFile.cardInfoArray[board_inx].type == configFile.Card_Pcie144))
            {
                configFile.cardInfoArray[board_inx].hasByteFlip = true;
            }

            std::ostringstream oss;
            oss << std::fixed << std::setprecision(1) << portCount;
            std::string tempPort = " Port " + oss.str();

            std::string tempRack = " ---- ";
            if (port.rackNum != -1) tempRack = "Rack " + std::to_string(port.rackNum);

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);  ImGui::Text(tempPort.c_str());
            ImGui::TableSetColumnIndex(1);  ImGui::Text(port.interfaceCard_Type.c_str());
            ImGui::TableSetColumnIndex(2);  ImGui::Text(tempRack.c_str());
            ImGui::TableSetColumnIndex(3);  ImGui::Text(port.label_port.c_str());

            portCount += 0.1;
        }
        ImGui::EndTable();
    }

    // ----- ----- Control Register Table ----- -----
    if (ImGui::BeginTable("ControlRegister", 5, tableFlags)) {
        ImGui::TableSetupColumn(" Control\n Register's ", ImGuiTableColumnFlags_WidthFixed, 0);
        ImGui::TableSetupColumn(" Lo\n (0-7) ", ImGuiTableColumnFlags_NoHide, 0);
        ImGui::TableSetupColumn(" Mid\n (8-15) ", ImGuiTableColumnFlags_NoHide, 0);
        ImGui::TableSetupColumn(" Hi-Lo\n (16-19) ", ImGuiTableColumnFlags_NoHide, 0);
        ImGui::TableSetupColumn(" Hi-Hi\n (20-23) ", ImGuiTableColumnFlags_NoHide | ImGuiTableColumnFlags_WidthStretch, 0);
        ImGui::TableHeadersRow();

        double portCount2 = board_inx + 1.1;
        int ID = 0;     int port_inx = 0;
        bool newValues = false;

        // --- --- --- --- --- --- 

        for (auto& port : configFile.cardInfoArray[board_inx].portInfo)
        {
            auto& thisPort = configFile.getJsonRef()
                [CfgStr::Key::motherboard][CfgStr::Key::slots][board_inx]
                [CfgStr::Key::board][CfgStr::Key::ports][port_inx];

            std::ostringstream oss2;
            oss2 << std::fixed << std::setprecision(1) << portCount2;
            std::string tempPort2 = " Port " + oss2.str();

            // --- --- --- --- --- 

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);  ImGui::Text(tempPort2.c_str());

            // --- --- --- --- --- 

            ImGui::TableSetColumnIndex(1);
            if (port.lo == CfgStr::Value::in)       ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, cell_bg_color_blue);
            else if (port.lo == CfgStr::Value::out) ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, cell_bg_color_red);
            else                                    ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, cell_bg_color_midGray);
            
            ID++;   ImGui::PushID(ID);
            if (ImGui::Selectable(port.lo.c_str(), &port.cReg_selected[configFile.CRSec_lo - 1], ImGuiSelectableFlags_AllowDoubleClick))
            {
                configFile.resetSelectedPorts(board_inx, port_inx, configFile.CRSec_lo);
                if ((ImGui::IsMouseDoubleClicked(0)) || (ImGui::IsKeyPressed(ImGuiKey_Enter)))
                {
                    port.lo = configFile.flipCtrlRegister(port.lo);
                    thisPort[CfgStr::Key::control_register][CfgStr::Key::lo] = port.lo;
                    newValues = true;
                }
            }
            ImGui::PopID();

            // --- --- --- --- --- 

            ImGui::TableSetColumnIndex(2);
            if (port.mid == CfgStr::Value::in)          ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, cell_bg_color_blue);
            else if (port.mid == CfgStr::Value::out)    ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, cell_bg_color_red);
            else                                        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, cell_bg_color_midGray);

            ID++;   ImGui::PushID(ID);
            if (ImGui::Selectable(port.mid.c_str(), &port.cReg_selected[configFile.CRSec_mid - 1], ImGuiSelectableFlags_AllowDoubleClick))
            {
                configFile.resetSelectedPorts(board_inx, port_inx, configFile.CRSec_mid);
                if ((ImGui::IsMouseDoubleClicked(0)) || (ImGui::IsKeyPressed(ImGuiKey_Enter)))
                {
                    port.mid = configFile.flipCtrlRegister(port.mid);
                    thisPort[CfgStr::Key::control_register][CfgStr::Key::mid] = port.mid;
                    newValues = true;
                }
            }
            ImGui::PopID();


            // --- --- --- --- --- 

            ImGui::TableSetColumnIndex(3);
            if (port.hi_lo == CfgStr::Value::in)        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, cell_bg_color_blue);
            else if (port.hi_lo == CfgStr::Value::out)  ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, cell_bg_color_red);
            else                                        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, cell_bg_color_midGray);

            ID++;   ImGui::PushID(ID);
            if (ImGui::Selectable(port.hi_lo.c_str(), &port.cReg_selected[configFile.CRSec_hilo - 1], ImGuiSelectableFlags_AllowDoubleClick))
            {
                configFile.resetSelectedPorts(board_inx, port_inx, configFile.CRSec_hilo);
                if ((ImGui::IsMouseDoubleClicked(0)) || (ImGui::IsKeyPressed(ImGuiKey_Enter)))
                {
                    port.hi_lo = configFile.flipCtrlRegister(port.hi_lo);
                    thisPort[CfgStr::Key::control_register][CfgStr::Key::hi_lo] = port.hi_lo;
                    newValues = true;
                }
            }
            ImGui::PopID();


            // --- --- --- --- --- 

            ImGui::TableSetColumnIndex(4);
            if (port.hi_hi == CfgStr::Value::in)        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, cell_bg_color_blue);
            else if (port.hi_hi == CfgStr::Value::out)  ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, cell_bg_color_red);
            else                                        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, cell_bg_color_midGray);

            ID++;   ImGui::PushID(ID);
            if (ImGui::Selectable(port.hi_hi.c_str(), &port.cReg_selected[configFile.CRSec_hihi - 1], ImGuiSelectableFlags_AllowDoubleClick))
            {
                configFile.resetSelectedPorts(board_inx, port_inx, configFile.CRSec_hihi);
                if ((ImGui::IsMouseDoubleClicked(0)) || (ImGui::IsKeyPressed(ImGuiKey_Enter)))
                {
                    port.hi_hi = configFile.flipCtrlRegister(port.hi_hi);
                    thisPort[CfgStr::Key::control_register][CfgStr::Key::hi_hi] = port.hi_hi;
                    newValues = true;
                }
            }
            ImGui::PopID();
            
            portCount2 += 0.1;
            port_inx++;
        }   // END - For Loop

        if (newValues) {
            try {
                configFile.updateFile();
                OutputDebugStringA("\n SUCCESS, Updated Json File Successfully:\n\t\Success At -> Application::showChild_boardInfo(...) \"Attempting To Change Control Register Value\"\n");
            }
            catch (const std::exception& e) {
                OutputDebugStringA("\n ERROR, Failed To Update Json File:\n\t\tFailed At -> Application::showChild_boardInfo(...) \"Attempting To Change Control Register Value\"\n");
            }
            newValues = false;
        }

        ImGui::EndTable();
    }

    ImGui::PopStyleVar();   // Child Rounding (0.5f)

    ImGui::EndChild();
    // ----- ----- END CHILD WINDOW: Card/Board Information ----- ----- ----- ----- 

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                   CLASS UTILITY                       -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Initialize Images

/**
*   @brief  This function will initialize all images from png
*           to a texture object so the backend can process
*           and display the image.
* 
*   @param  LPDIRECT3DDEVICE9 g_pd3dDevice: 
*/
void Application::initImages(LPDIRECT3DDEVICE9 g_pd3dDevice)
{
    if (!LoadTextureWithWIC(g_pd3dDevice, ((Utils::ToWString(FileUtils::GetFilePath(FileUtils::IMAGE_PI_LOGO))).c_str()), &texture_companyLogo))  // Company Logo Image.png
    {
        if (texture_companyLogo == NULL) std::cerr << "Logo texture is null" << std::endl;
        std::cerr << "Failed to load texture: \"texture_companyLogo\" " << std::endl;
    }
    if (!LoadTextureWithWIC(g_pd3dDevice, ((Utils::ToWString(FileUtils::GetFilePath(FileUtils::IO_BACKGROUND))).c_str()), &texture_IoBackground))  // IO-Screen Rack Background Image
    {
        if (texture_IoBackground == NULL) std::cerr << "Rack texture is null" << std::endl;
        std::cerr << "Failed to load texture: \"texture_IoBackground\" " << std::endl;
    }
    if (!LoadTextureWithWIC(g_pd3dDevice, ((Utils::ToWString(FileUtils::GetFilePath(FileUtils::IMAGE_PCIEBOARD))).c_str()), &texture_PcieBoard))  // PcieBoard Background Image.png
    {
        if (texture_PcieBoard == NULL) std::cerr << "Rack texture is null" << std::endl;
        std::cerr << "Failed to load texture: \"texture_PcieBoard\" " << std::endl;
    }
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Image To Texture

/**
*   @brief  This function will load in image files in a way
*           for the user-interface to be able to display them.
*/
bool Application::LoadTextureWithWIC(LPDIRECT3DDEVICE9 device, const wchar_t* filename, LPDIRECT3DTEXTURE9* out_texture)
{
    ComPtr<IWICImagingFactory> wicFactory;
    ComPtr<IWICBitmapDecoder> wicDecoder;
    ComPtr<IWICBitmapFrameDecode> wicFrame;
    ComPtr<IWICFormatConverter> wicConverter;

    // Initialize WIC factory
    if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)) ||
        FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wicFactory))))
    {
        return false;
    }

    // Load image file
    if (FAILED(wicFactory->CreateDecoderFromFilename(
        filename, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &wicDecoder)) ||
        FAILED(wicDecoder->GetFrame(0, &wicFrame)))
    {
        return false;
    }

    // Convert to 32-bit BGRA format (compatible with DirectX textures)
    if (FAILED(wicFactory->CreateFormatConverter(&wicConverter)) ||
        FAILED(wicConverter->Initialize(
            wicFrame.Get(), GUID_WICPixelFormat32bppBGRA,
            WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)))
    {
        return false;
    }

    // Get image dimensions
    UINT width, height;
    wicFrame->GetSize(&width, &height);

    // Create a Direct3D texture
    if (FAILED(device->CreateTexture(
        width, height, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, out_texture, nullptr)))
    {
        return false;
    }

    // Copy pixels into the texture
    D3DLOCKED_RECT rect;
    if (SUCCEEDED((*out_texture)->LockRect(0, &rect, nullptr, 0)))
    {
        wicConverter->CopyPixels(
            nullptr, rect.Pitch, height * rect.Pitch, static_cast<BYTE*>(rect.pBits));
        (*out_texture)->UnlockRect(0);
    }

    return true;
}

#pragma endregion 

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - GET:  Part-Number(Module) Color

/**
*	@brief  This function is called to get the respective color of 
*           the part-number.
* 
*   @param  (string)thisPart:
*   @param      Part Number Name Value.
* 
*   @return (ImVec4)thisPart_color:
*   @return     Returns an ImVec4 value of the Part Number color.
*/
ImVec4 Application::get_partNumberColor(std::string thisPart) 
{
    ImVec4 thisPart_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

    if (thisPart == configFile.PartNumber_toStr[configFile.Part_OAC5]) {
        thisPart_color = clr_black;
    }
    else if (thisPart == configFile.PartNumber_toStr[configFile.Part_IAC5]) {
        thisPart_color = clr_yellow;
    }
    else if (thisPart == configFile.PartNumber_toStr[configFile.Part_IDC5]) {
        thisPart_color = clr_gray;
    }
    else if (thisPart == configFile.PartNumber_toStr[configFile.Part_ODC5]) {
        thisPart_color = clr_red;
    }
    else if (thisPart == configFile.PartNumber_toStr[configFile.Part_WD5]) {
        thisPart_color = clr_blue;
    }
    else {
        thisPart_color = clr_white;
    }

    return thisPart_color;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Misc: HelpMarker

/**
*	@brief  Helper to display a little (?) 
*           mark which shows a tooltip when hovered.
*/
void Application::HelpMarker(const char* label, const char* desc)
{
    ImGui::TextDisabled(label);
    if (ImGui::BeginItemTooltip())
    {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
        ImGui::TextUnformatted(desc);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                                                       -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 