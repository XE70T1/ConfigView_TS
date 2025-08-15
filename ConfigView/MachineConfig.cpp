
#pragma region Headers
// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// LOCAL HEADERS
#include "MachineConfig.h"

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
#pragma endregion



    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                                                       -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region CONSTRUCTOR

MachineConfig::MachineConfig()
{
    init_signalStrings();
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region DESTRUCTOR

/**
*	@brief
*/
MachineConfig::~MachineConfig()
{
    OutputDebugStringA("MachineConfig Destructor Called\n");

    Reset(true);
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                                                       -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Init:     Initialize (Struct) Card Information

/**
*	@brief  return info about an individual card at a specified slot.
* 
*   @section    info to return: 
*               Card-Type: ["motherboard"]["slots"][i]["board"]["type"]
*               Port-Info?: like num-ports, each interface cards, each control-register
*               
*/
void MachineConfig::init_CardInfo(int card_jsonInx)
{
    PortInfo tempPort;
    tempPort.ResetPort();                
    
    auto& board = json_dataMap[CfgStr::Key::motherboard][CfgStr::Key::slots][card_jsonInx][CfgStr::Key::board];
    std::string thisCardType = board[CfgStr::Key::type];

    auto process_ports = [&](int numPorts)          // Helper Lamda Function For Processing Port Infomation ----- -----
        {
            for (int i = 0; i < numPorts; i++) 
            {
                const auto& port = board[CfgStr::Key::ports][i];

                if (port.contains(CfgStr::Key::control_register)) {
                    tempPort.lo = port[CfgStr::Key::control_register][CfgStr::Key::lo];
                    tempPort.mid = port[CfgStr::Key::control_register][CfgStr::Key::mid];
                    tempPort.hi_lo = port[CfgStr::Key::control_register][CfgStr::Key::hi_lo];
                    tempPort.hi_hi = port[CfgStr::Key::control_register][CfgStr::Key::hi_hi];
                }

                if (port.contains(CfgStr::Key::interface_cards) &&
                    !port[CfgStr::Key::interface_cards].empty())
                {
                    const auto& iface = port[CfgStr::Key::interface_cards][0];
                    if (iface.contains(CfgStr::Key::rack)) {
                        tempPort.rackNum = iface[CfgStr::Key::rack];
                        num_racks++;
                        cardInfoArray[card_jsonInx].hasRack = true;
                    }
                    if (iface.contains(CfgStr::Key::type))
                        tempPort.interfaceCard_Type = iface[CfgStr::Key::type];
                    


                    if (tempPort.interfaceCard_Type == CardPortInterface_toStr[Port_Thermo]) 
                    {
                        tempPort.label_port = CardPortLabel_toStr[Port_Thermo];
                    }
                    else if (tempPort.interfaceCard_Type == CardPortInterface_toStr[Port_Oven]) 
                    {
                        for (auto& channel : iface[CfgStr::Key::channels]) 
                        {
                            if (!channel.contains(CfgStr::Key::signal) ||
                                !channel[CfgStr::Key::signal].contains(CfgStr::Key::name) ||
                                channel[CfgStr::Key::signal][CfgStr::Key::name].is_null())
                            {
                                continue; // Skip this channel if name is missing or null
                            }

                            std::string signalName = channel[CfgStr::Key::signal][CfgStr::Key::name];
                            std::string currNum;

                            for (char ch : signalName) 
                            {
                                if (std::isdigit(ch))   currNum += ch;
                                else if (!currNum.empty()) {
                                    tempPort.insertBound(std::stoi(currNum));
                                    currNum.clear();
                                }
                            } // END Inner Inner Loop
                            if (!currNum.empty())   tempPort.insertBound(std::stoi(currNum));
                        } // END Inner Outer Loop

                        tempPort.label_port = CardPortLabel_toStr[Port_Oven];
                        if ((tempPort.min_ovenBound != INVALID_INT) && (tempPort.max_ovenBound != INVALID_INT)){
                            tempPort.label_port += " : " + std::to_string(tempPort.min_ovenBound) +
                                " - " + std::to_string(tempPort.max_ovenBound);
                        }else {
                            tempPort.label_port += " : Heaters Not Set";
                        }
                    }
                    else if (tempPort.interfaceCard_Type == CardPortInterface_toStr[Port_Servo]) 
                    {
                        tempPort.label_port = CardPortLabel_toStr[Port_Servo];
                    }
                    else if (tempPort.interfaceCard_Type == CardPortInterface_toStr[Port_DIO]) 
                    {
                        tempPort.label_port = CardPortLabel_toStr[Port_DIO];

                        for (auto& channel : iface[CfgStr::Key::channels])
                        {
                            if (channel.contains(CfgStr::Key::module) &&
                                channel[CfgStr::Key::module].contains(CfgStr::Key::signal) &&
                                channel[CfgStr::Key::module][CfgStr::Key::signal].contains(CfgStr::Key::name) &&
                                channel[CfgStr::Key::module][CfgStr::Key::signal][CfgStr::Key::name].is_string())
                            {
                                std::string name = channel[CfgStr::Key::module][CfgStr::Key::signal][CfgStr::Key::name];
                                std::string lowerName = name;
                                std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);

                                if (lowerName.find("servos enable") != std::string::npos) {
                                    tempPort.label_port = CardPortLabel_toStr[Port_DIOservo];
                                    break;
                                }
                            }
                        } // END Inner Loop

                    }
                    else if (tempPort.interfaceCard_Type == CardPortInterface_toStr[Port_AIO]) 
                    {
                        tempPort.label_port = CardPortLabel_toStr[Port_AIO];
                    }
                    else {
                        tempPort.label_port = CardPortLabel_toStr[p_NotSet];
                    }

                        // ----- ----- load in signal strings from channels ----- -----
                    int chnnl_inx = 0;
                    for (auto& channel : iface[CfgStr::Key::channels]) 
                    {
                        if (channel.contains(CfgStr::Key::module) &&
                            !channel[CfgStr::Key::module].is_null())
                        {
                            if (channel[CfgStr::Key::module].contains(CfgStr::Key::signal) &&
                                channel[CfgStr::Key::module][CfgStr::Key::signal].contains(CfgStr::Key::name) &&
                                channel[CfgStr::Key::module][CfgStr::Key::signal][CfgStr::Key::name].is_string())
                            {
                                tempPort.channels[chnnl_inx].signalStr = channel[CfgStr::Key::module][CfgStr::Key::signal][CfgStr::Key::name];
                            }
                            if (channel[CfgStr::Key::module].contains(CfgStr::Key::part_number) &&
                                !channel[CfgStr::Key::module][CfgStr::Key::part_number].is_null())
                            {
                                tempPort.channels[chnnl_inx].part_number = channel[CfgStr::Key::module][CfgStr::Key::part_number];
                            }
                        }
                        chnnl_inx++;
                    }
                }

                cardInfoArray[card_jsonInx].portInfo.push_back(tempPort);
                tempPort.ResetPort();

            } // END For-Loop
        }; // END Lamda Function ----- -----

    if (thisCardType == CardType_toStr[Card_Pcie144])           // BOARD:   PCIe-144
    {
        cardInfoArray[card_jsonInx].type = Card_Pcie144;
        process_ports(numCardPorts_144);

        if (cardInfoArray[card_jsonInx].portInfo.at(0).rackNum != INVALID_INT)
            cardInfoArray[card_jsonInx].hasByteFlip = true;
    }
    else if (thisCardType == CardType_toStr[Card_Pcie7296])     // BOARD:   PCIe-7296
    {
        cardInfoArray[card_jsonInx].type = Card_Pcie7296;
        process_ports(numCardPorts_7296);
    }
    else if (thisCardType == CardType_toStr[Card_Pcie826])      // BOARD:   PCIe-826
    {
        cardInfoArray[card_jsonInx].type = Card_Pcie826;
        process_ports(numCardPorts_826);
    }

    if (cardInfoArray[card_jsonInx].type != NotSet){
        cardInfoArray[card_jsonInx].initialized = true;
        cardInfoArray[card_jsonInx].index = json_dataMap[CfgStr::Key::motherboard][CfgStr::Key::slots][card_jsonInx][CfgStr::Key::index];

        auto& slots = json_dataMap[CfgStr::Key::motherboard][CfgStr::Key::slots];
    }
    else {
        cardInfoArray[card_jsonInx].initialized = false;
        cardInfoArray[card_jsonInx].hasRack = false;
        cardInfoArray[card_jsonInx].index = INVALID_INT;
    }

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Init:     Initialize Signal Strings

/**
*	@brief  This function will handle storing the signal strings in
*           the proper location after the json object has been
*           instantiated from the IOSignalStrings.json file.
*/
void MachineConfig::init_signalStrings() 
{
    loadJson_SignalStrings();

    const auto& acOut = json_signalMap[SignalStr::Key::ac_out];
    for (const auto& signal : acOut) {
        signalStr_AcOut.push_back(signal[SignalStr::Key::signal]);
        signalStr_ALL.push_back(signal[SignalStr::Key::signal]);
    }
    
    const auto& acIn = json_signalMap[SignalStr::Key::ac_in];
    for (const auto& signal : acIn) {
        signalStr_AcIn.push_back(signal[SignalStr::Key::signal]);
        signalStr_ALL.push_back(signal[SignalStr::Key::signal]);
    }
    
    const auto& DcIn = json_signalMap[SignalStr::Key::dc_in];
    for (const auto& signal : DcIn) {
        signalStr_DcIn.push_back(signal[SignalStr::Key::signal]);
        signalStr_ALL.push_back(signal[SignalStr::Key::signal]);
    }

    // Need One For DC-Out
    const auto& DcOut = json_signalMap[SignalStr::Key::dc_out];
    for (const auto& signal : DcOut) {
        signalStr_DcOut.push_back(signal[SignalStr::Key::signal]);
        signalStr_ALL.push_back(signal[SignalStr::Key::signal]);
    }

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Init:     Initialize Object Variables

/**
*	@brief  This will initialize all necessary object variables
*           after a new json config file is opened.
*/
void MachineConfig::InitVariables()
{
    // For dynamically initializing each card in config file.
    auto& slots = json_dataMap[CfgStr::Key::motherboard][CfgStr::Key::slots];
    for (int i = 0; i < slots.size(); ++i) {
        init_CardInfo(i);
    }
    checkForDuplicateSignals();
    checkFor_SignalPartNumMismatch();
    checkByteIoGroupings();

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                   GETTERS / SETTERS                   -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  Json Object

/**
*	@brief	Get a const reference to the internal JSON object "data"
* 
*	@return	nlohmann::json json_dataMap
*/
const nlohmann::ordered_json& MachineConfig::getJson() const {	return json_dataMap;	}

#pragma endregion

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  Json Reference Object

/**
*	@breif	Gets a modifiable reference to the json object.
*	
*	@return	nlohmann::json json_dataMap
*/
nlohmann::ordered_json& MachineConfig::getJsonRef() {	return json_dataMap;	}

#pragma endregion

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - SET:   Raw JSON Text Variable

/**
*	@brief  This function sets the value of the variable 'rawJsonText'
*   @param  std::string rawJson
*/
void MachineConfig::set_rawJsonText(std::string rawJson)    {  rawJsonText = rawJson;   }

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:    Raw JSON Text Variable 

/**
*	@brief  Returns the variable that holds the raw string
*           value of the json file read in most recently.
*   @return std::string rawJsonText
*/
std::string& MachineConfig::get_rawJsonText() { return rawJsonText; }

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - SET:  Configuration File Path

/**
*	@brief  Setter Function for the configuration file path.
*   @param  std::string filepath
*/
void MachineConfig::setFilePath(std::string filepath)   {   fp_configFile = filepath;   }

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  Configuration File Path

/**
*	@brief  Getter Function for the user selected configuration file path.
*   @return std::string fp_configFile
*   @return This is the user chosen configuration file path.
*/
std::string MachineConfig::getFilePath()    {   return fp_configFile;   }

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  Is File Loaded

/**
*	@brief	Checks if the file was successfully loaded
*
*	@return	Boolean "loaded":
*	@return		True if file succeeded in loading.
*	@return		False if the file failed to load.
*/
bool MachineConfig::isLoaded() const { return loaded; }

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - DEV-SET:  File Loaded

/**
*	@brief  Setter function only allowed in dev mode.
*   @param  bool displayFile.
*   @param  TRUE:   IF wanting to display file.
*   @param  FALSE:  IF wanting to close file.
*/
void MachineConfig::DEV_setLoaded(bool displayFile) { loaded = displayFile; }

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                   CLASS - UTILITY                     -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region TEMPLATE

/**
*	@brief
*/

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  (String) Racks Contained On Pcie-Board

/**
*	@brief  Call this function to get a concatenated string of all
*           of the rack numbers contained on the specific Pcie-Board
*           at "cardInfoArray[card_inx]".
* 
*   @brief  String Format Is CSV.
*   @brief  For Example:   "rack num", "rack num", etc.
*
*   @param  (int) card_inx: Index of "cardInfoArray[]" for the
*           Pcie-Board you need the rack numbers from.
*
*   @return (string):  A concatenated of rack numbers contained
*           within the Pcie-Board.
*/
std::string MachineConfig::get_racksOnBoard_str(int card_inx) 
{
    std::vector<int> board_rackNums = get_racksOnBoard_vec(card_inx);
    std::string rack_nums;

    for (size_t i = 0; i < board_rackNums.size(); i++) 
    {
        rack_nums += std::to_string(board_rackNums[i]);
        if (i != board_rackNums.size() - 1) rack_nums += ", ";
    }

    return rack_nums;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  (Vector) Racks Contained On Pcie-Board

/**
*	@brief  Call this function to get an array of all of the
*           rack numbers contained on the specific Pcie-Board
*           at "cardInfoArray[card_inx]".
* 
*   @param  (int) card_inx: Index of "cardInfoArray[]" for the 
*           Pcie-Board you need the rack numbers from.
* 
*   @return (vector<int>):  A vector of rack numbers contained 
*           within the Pcie-Board.
*/
std::vector<int> MachineConfig::get_racksOnBoard_vec(int card_inx) 
{
    std::vector<int> rack_nums;
    int num_racks_found = 0;

    for (const auto& port : cardInfoArray[card_inx].portInfo) 
    {
        if (port.rackNum != INVALID_INT) {
            rack_nums.push_back(port.rackNum);
            num_racks_found++;
        }
        if (num_racks_found == num_racks)   break;
    }

    return rack_nums;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - GET:  (Int)   Get The Part Number For A Signal

/**
*	@brief  This function will take in a signal name and return
*           the respective part number for said signal.
* 
*   @param  (string)signal: The Signal Name.
* 
*   @return (int)
*   @return     This int return value will correspond to the 
*               "PartNumber_Enum".
*/
MachineConfig::PartNumber_enum MachineConfig::get_partNum(std::string signalName)
{
    PartNumber_enum thisPartNum = pn_NotSet;

    if (std::find(signalStr_AcOut.begin(), signalStr_AcOut.end(), signalName) != signalStr_AcOut.end())
    {
        if (signalName == SignalStr::Value::watchdog) {
            thisPartNum = Part_WD5;
        }
        else {
            thisPartNum = Part_OAC5;
        }
    }
    else if (std::find(signalStr_AcIn.begin(), signalStr_AcIn.end(), signalName) != signalStr_AcIn.end()) {
        thisPartNum = Part_IAC5;
    }
    else if (std::find(signalStr_DcIn.begin(), signalStr_DcIn.end(), signalName) != signalStr_DcIn.end()) {
        thisPartNum = Part_IDC5;
    }
    else if (std::find(signalStr_DcOut.begin(), signalStr_DcOut.end(), signalName) != signalStr_DcOut.end()) {
        thisPartNum = Part_ODC5;
    }

    return thisPartNum;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region public   - GET:  (Vector) Get The Indecies Of A Signals Location

/**
*	@brief  This functions purpose is to find the indecies of a specific
*           signal contained on a rack and return the indecies. 
*   @brief  These indecies are for both the json object and cardInfoArray[].
*   @brief  This function assumes there are no duplicated signals. If
*           there are duplicated signals, it will return the first one found.
* 
*   @param  (string) signal:    This is the signal name you need the indecies of.
*   @param  (string) part:      This is the part name attached to the signal.
* 
*   @return (vector)
*   @return     The return will be a vector of all the desired indeces.
*   @return     Vector arrangement: { board_inx , port_inx , channel_inx }.
*/
std::vector<int> MachineConfig::get_signalIndecies(std::string signal, std::string part)
{
    std::vector<int> indecies;
    int length_cardArray = sizeof(cardInfoArray) / sizeof(cardInfoArray[0]);

    for (int board_inx = 0; board_inx < length_cardArray; board_inx++)      // For Loop (Outer)
    {
        if (cardInfoArray[board_inx].hasRack) 
        {
            int port_inx = 0;
            for (const auto& port : cardInfoArray[board_inx].portInfo)      // For Loop (Inner^1)
            {
                if (port.rackNum != INVALID_INT) 
                {
                    int channel_inx = 0;
                    for (const auto& channel : port.channels)               // For Loop (Inner^2)
                    {
                        if ((channel.signalStr == signal) && (channel.part_number == part)) {
                            indecies.push_back(board_inx);
                            indecies.push_back(port_inx);
                            indecies.push_back(channel_inx);
                            return indecies;
                        }

                        channel_inx++;
                    } // END : Inner For-Loop (^2)
                }
                port_inx++;
            } // END : Inner For-Loop (^1)
        }
    } // END : Outer For-Loop


    return indecies;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Validate: Check If Signal Already Exists 

/**
*	@brief  This function takes in a signal name and checks every 
*           rack to see if its already placed somewhere.
* 
*   @param  (String)signal_name:    
*   @param      This is the signal that we are checking for across 
*               all of the racks and their respective channels.
*   @param  (int)rackNum:
*   @param      This is the rack number for the signal we are
*               checking.
*   @param  (int)channelNum:
*   @param      This is the channel number for the signal we are
*               checking.
*/
bool MachineConfig::isSignalDuplicate(std::string signal_name, std::string part_num, int rackNum, int channelNum)
{
    DuplicateSignals thisSignal;
    thisSignal.signal_name = signal_name;
    thisSignal.part_number = part_num;
    thisSignal.dupSig.push_back(std::make_pair(rackNum, channelNum));

    bool signalExistance = false;

    bool dupeAlrAdded = false;
    for (auto& signals: duplicate_signals)
    {
        if (signal_name == signals.signal_name) {
            dupeAlrAdded = true;
            break;
        }
    }
    if (dupeAlrAdded) return signalExistance;       // Early Exit Flag: If We Have Already Logged This Duplicate, Dont Even Start To Process.


    int length_cardArray = sizeof(cardInfoArray) / sizeof(cardInfoArray[0]);

    for (int i = 0; i < length_cardArray; i++) 
    {
        if (cardInfoArray[i].hasRack) 
        {
            for (const auto& port : cardInfoArray[i].portInfo) 
            {
                if (port.rackNum != INVALID_INT)
                {
                    int chnnl = 0;
                    for (const auto& channel : port.channels) 
                    {
                        if ((channel.signalStr != INVALID_STR_1) && (signal_name == channel.signalStr))
                        {
                            if (rackNum != port.rackNum || ((rackNum == port.rackNum) && (channelNum != chnnl))) {
                                signalExistance = true;
                                thisSignal.dupSig.push_back(std::make_pair(port.rackNum, chnnl));
                            }
                        }
                        chnnl++;
                    } // End - Inner(^2) For Loop
                }
            } // End - Inner(^1) For Loop
        }
    } // End - Outer For Loop

    if (signalExistance) {
        flag_signalDuplicate = true;

        if(!dupeAlrAdded) duplicate_signals.push_back(thisSignal);
    }

    return signalExistance;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public:  - Validate: Check For All Duplicate Signals

/**
*	@brief  This function will go through all signals within each
*           rack and check if there are any duplicates. 
*   @brief  (Check Will Only Go Through Signals Labeled As Racks).
*/
void MachineConfig::checkForDuplicateSignals() 
{
    duplicate_signals.clear();

    bool found_duplicate = false;
    int length_cardArray = sizeof(cardInfoArray) / sizeof(cardInfoArray[0]);

    for (int i = 0; i < length_cardArray; i++)                      // For : cardInfoArray[...]
    {
        if (cardInfoArray[i].hasRack)
        {
            for (const auto& port : cardInfoArray[i].portInfo)      // For : cardInfoArray[].portInfo[...]
            {
                if (port.rackNum != INVALID_INT)                        // If We Have Found A Rack
                {
                    int chnnl = 0;
                    for (const auto& channel : port.channels)       // For : cardInfoArray[].portInfo[].channels[...]
                    {
                        if (channel.signalStr != INVALID_STR_1)
                            if (isSignalDuplicate(channel.signalStr, channel.part_number, port.rackNum, chnnl))
                                found_duplicate = true;

                        chnnl++;
                    } // End - Inner(^2) For Loop
                }
            } // End - Inner(^1) For Loop
        }
    } // End - Outer For Loop

    flag_signalDuplicate = found_duplicate;

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public:  - Validate: Check For Any Signal-PartNumber Mismatches

/**
*	@brief  This function will go through every signal in the config.json
*           file and check that the signal is assigned the correct
*           part number accordingly.
*   @section    Any mismatches will be stored in a vector<struct> to 
*               allow the data to be easily displayed to the user.
*/
void MachineConfig::checkFor_SignalPartNumMismatch()
{
    SignalPartNum_Mismatch thisSignalPart;
    bool found_mismatch = false;
    int length_cardArray = sizeof(cardInfoArray) / sizeof(cardInfoArray[0]);

    for (int i = 0; i < length_cardArray; i++)                      // For : cardInfoArray[...]
    {
        if (cardInfoArray[i].hasRack)
        {
            for (const auto& port : cardInfoArray[i].portInfo)      // For : cardInfoArray[].portInfo[...]
            {
                if (port.rackNum != INVALID_INT)                        // If We Have Found A Rack
                {
                    for (const auto& channel : port.channels)       // For : cardInfoArray[].portInfo[].channels[...]
                    {
                        if (channel.signalStr != INVALID_STR_1)
                        {
                            std::string correct_part_number = PartNumber_toStr[get_partNum(channel.signalStr)];

                            if ((channel.part_number) != correct_part_number) 
                            {
                                thisSignalPart.signal_name      = channel.signalStr;
                                thisSignalPart.partNum_correct  = correct_part_number;
                                thisSignalPart.partNum_cfg      = channel.part_number;

                                mismatch_signalPartNum.push_back(thisSignalPart);
                                found_mismatch = true;
                            }

                        }
                    } // End - Inner(^2) For Loop
                }
            } // End - Inner(^1) For Loop
        }
    } // End - Outer For Loop

    flag_signalPartNum_mismatch = found_mismatch;

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Check:    Check For Byte Flip Conditions

/**
*	@brief  This function will check if the conditions of the byte
*           flip error are met.
*   @brief  The Conditions Being:
*   @brief      1: The Board = Pcie-144
*   @brief      2: The Port -> x.1 is a rack
*/
bool MachineConfig::hasByteFlip()
{
    bool flag = false;
    for (const auto& board : cardInfoArray) {
        if (board.hasByteFlip) {
            flag = true;
            break;
        }
    }
    return flag;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Validate: Check Byte/Nibble In/Out Groupings

/**
*	@brief  This checks each byte and nibble to make sure that each
*           are EITHER in OR out and not a mix of both.
*   @brief  This function will only check through Racks.
*/
void MachineConfig::checkByteIoGroupings()
{
    int length_cardArray = sizeof(cardInfoArray) / sizeof(cardInfoArray[0]);

    for (int i = 0; i < length_cardArray; i++)                      // For : cardInfoArray[...]
    {
        if (cardInfoArray[i].hasRack)
        {
            for (const auto& port : cardInfoArray[i].portInfo)      // For : cardInfoArray[].portInfo[...]
            {
                if (port.rackNum != INVALID_INT)                        // If We Have Found A Rack
                {
                    int channelNum = 0;
                    
                    for (const auto& channel : port.channels)       // For : cardInfoArray[].portInfo[].channels[...]
                    {
                        if (channel.signalStr != INVALID_STR_1)
                        {
                            ChannelIO thisChannel{};
                            thisChannel.channelNum = channelNum;
                            thisChannel.rackNum = port.rackNum;

                            if (byte_bounds[0].first <= channelNum && channelNum <= byte_bounds[0].second)
                            {
                                thisChannel.correctIO = CtrlReg_toEnum[port.lo];
                                thisChannel.CRSection = CRSec_lo;
                            }
                            else if (byte_bounds[1].first <= channelNum && channelNum <= byte_bounds[1].second)
                            {
                                thisChannel.correctIO = CtrlReg_toEnum[port.mid];
                                thisChannel.CRSection = CRSec_mid;
                            }
                            else if (byte_bounds[2].first <= channelNum && channelNum <= byte_bounds[2].second)
                            {
                                thisChannel.correctIO = CtrlReg_toEnum[port.hi_lo];
                                thisChannel.CRSection = CRSec_hilo;
                            }
                            else if (byte_bounds[3].first <= channelNum && channelNum <= byte_bounds[3].second)
                            {
                                thisChannel.correctIO = CtrlReg_toEnum[port.hi_hi];
                                thisChannel.CRSection = CRSec_hihi;
                            }


                            if (channel.part_number == PartNumber_toStr[Part_OAC5] || 
                                channel.part_number == PartNumber_toStr[Part_ODC5] ||
                                channel.part_number == PartNumber_toStr[Part_WD5]) 
                            {
                                thisChannel.currentIO = CReg_Out;
                            }
                            else if (channel.part_number == PartNumber_toStr[Part_IAC5] ||
                                channel.part_number == PartNumber_toStr[Part_IDC5]) {
                                thisChannel.currentIO = CReg_In;
                            }
                            
                            
                            if (thisChannel.currentIO != thisChannel.correctIO) {
                                InOutMismatch = true;
                                thisChannel.partNum = get_partNum(channel.signalStr);
                                InOut_Mismatch.push_back(thisChannel);
                            }
                        }
                        channelNum++;
                    } // End - Inner(^2) For Loop
                }
            } // End - Inner(^1) For Loop
        }
    } // End - Outer For Loop
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Flip Control Register Port>Byte Value

/**
*	@brief  Takes in a string of a Control-Register value, 
*           (ie; Either "in" or "out") and returns the value
*           that is opposite of the passed param.
* 
*   @param  (string) thisIO: Either; "in" or "out".
* 
*   @return (string):   Either; "in" or "out".
*/
std::string MachineConfig::flipCtrlRegister(std::string thisIO)
{
    std::string flippedIO = "";

    if (thisIO == CtrlReg_toStr[CReg_In])           flippedIO = CtrlReg_toStr[CReg_Out];
    else if (thisIO == CtrlReg_toStr[CReg_Out])     flippedIO = CtrlReg_toStr[CReg_In];

    return flippedIO;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Reset All Selected Ports

/**
*	@brief  This function will go through every port structure
*           within the program and reset the selected array values
*           to be false.
*   @brief  This function version: Will reset ALL array values.
*/
void MachineConfig::resetSelectedPorts()
{
    int length_cardArray = sizeof(cardInfoArray) / sizeof(cardInfoArray[0]);

    for (int i = 0; i < length_cardArray; i++) {
        for (auto& port : cardInfoArray[i].portInfo) {
            for (int j = 0; j < 4; j++) {
                port.cReg_selected[j] = false;
            }
        }
    }

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Reset All Selected Ports

/**
*	@brief  This function will go through every port structure
*           within the program and reset the "selected" array
*           values to be false.
*   @brief  This function version: Will reset ALL but one array values.
* 
*   @param  (int) board_inx:    Index of the pcie board.
*   @param  (int) port_inx:     Index of the port.
*   @param  (enum) crSec:       Enum of the Control-Register Section (ie; lo, mid, hi_lo, hi_hi).
*/
void MachineConfig::resetSelectedPorts(int board_inx, int port_inx, CtrlRegSection_enum crSec)
{
    int length_cardArray = sizeof(cardInfoArray) / sizeof(cardInfoArray[0]);
    int thisPortInx;

    for (int i = 0; i < length_cardArray; i++) 
    {
        thisPortInx = 0;
        for (auto& port : cardInfoArray[i].portInfo) 
        {
            if ((board_inx == i) && (port_inx == thisPortInx)) {
                for (int j = 0; j < 4; j++) {
                    if ((j+1) != crSec) {
                        port.cReg_selected[j] = false;
                    }
                }
            }
            else {
                for (int j = 0; j < 4; j++) {
                    port.cReg_selected[j] = false;
                }
            }
            thisPortInx++;
        }
    }

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Reset Object

/**
*	@brief  This function is used for reseting the config file 
*           object and its values.
* 
*   @param  (bool) isFullReset: 
*   @param      True:   If Doing Full Reset.
*   @param      False:  If Just Updating Json File/Partial Reset.
*/
void MachineConfig::Reset(bool isFullReset) {
    if (isFullReset) Clear();

    for (int i = 0; i < 4; ++i) {
        cardInfoArray[i].initialized    = false;
        cardInfoArray[i].index          = INVALID_INT;
        cardInfoArray[i].type           = NotSet;
        cardInfoArray[i].hasRack = false;
        cardInfoArray[i].hasByteFlip = false;
        cardInfoArray[i].portInfo.clear();
        cardInfoArray[i].portInfo.shrink_to_fit();  // Frees Memory
    }

    resetSelectedPorts();

    num_racks = 0;
    
    flag_signalDuplicate = false;
    duplicate_signals.clear();
    duplicate_signals.shrink_to_fit();

    flag_signalPartNum_mismatch = false;
    mismatch_signalPartNum.clear();
    mismatch_signalPartNum.shrink_to_fit();

    InOutMismatch = false;
    InOut_Mismatch.clear();
    InOut_Mismatch.shrink_to_fit();

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
    //                   JSON RELATED                        -----
    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Load Signal Strings From Json File

/**
*	@brief  This function is responsible for reading the signal 
*           strings json file (IOSignalStrings.json).
*   
*   @section    We should only be calling this function on program
*               startup and whenever we update the json file.
* 
*   @return BOOL:   True if successfully read in json values to 
*                   the json object.
*/
bool MachineConfig::loadJson_SignalStrings() 
{
    std::string filepath = FileUtils::GetFilePath(FileUtils::IO_SIGNAL_STR);

    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Failed To Open File: " << filepath << std::endl;
        std::cerr << "\tFailed At Function: loadJson_SignalStrings()" << std::endl;
        return false;
    }

    try {
        file >> json_signalMap;
    }
    catch (const std::exception& e) {
        std::cerr << "JSON Parse Error: " << e.what() << std::endl;
        std::cerr << "\tFailed At Function: loadJson_SignalStrings()" << std::endl;
        json_signalMap.clear();
        return false;
    }

    return true;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Private  - Load Configuration From Json File

/**
*	@brief	Loads a JSON file into the JSON object from the given file path
* 
*   @section    This function and any related values only need to be ran
*               once per runtime. as nothing related should change during 
*               program runtime.
*
*	@param	const string& filepath:
*/
bool MachineConfig::loadFromFile(const std::string& filepath)
{
    std::ifstream file(filepath);
    if (!file.is_open()) {
        loaded = false;
        std::cerr << "Failed to open file: " << filepath << std::endl;
        std::cerr << "\tFailed At Function: loadFromFile()" << std::endl;
        loaded = false;
        return loaded;
    }

    try {
        file >> json_dataMap;
        loaded = true;
    }
    catch (const std::exception& e) {
        std::cerr << "JSON parse error: " << e.what() << std::endl;
        std::cerr << "\tFailed At Function: loadFromFile()" << std::endl;
        loaded = false;
        json_dataMap.clear();
    }

    return loaded;

}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Clear Json Object 

/**
*	@brief	Clears the contents of the nlohmann::json object "json_dataMap"
*/
void MachineConfig::Clear()
{
    json_dataMap.clear();
	loaded = false;
}

#pragma endregion

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Open File Explorer

/**
*   @brief  This function opens up the file explorer window
*           so that the user can choose a JSON type file to 
*           open.
*   @brief  Once selected, this function will handle calling
*           other class functions to process the JSON type
*           file into an accessable json object.
*/
void MachineConfig::openFileDialog()
{
    if (isLoaded()) Reset(true);

    char filePath[MAX_PATH] = "";

    OPENFILENAMEA ofn = { 0 };
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;  // or pass your HWND if available
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = "JSON Files (*.json)\0*.json\0Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileNameA(&ofn)) {
        setFilePath(std::string(filePath));
        if (loadFromFile(getFilePath())) 
        {
            set_rawJsonText(getJson().dump(4));
            InitVariables();

            return;
        }
    }
    set_rawJsonText("Failed to load file: " + std::string(filePath));
    std::cerr << "\n\tFailed At Function: openFileDialog()" << std::endl;
    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Open Recent File

/**
*	@brief  Function for opening a recent file or opening
*           a file not selected from the file manager.
*   @param  std::string filePath
*   @param  filePath:   File path of the file to open.
*/
void MachineConfig::openFile(std::string filePath)
{
    if (isLoaded()) Reset(true);

    setFilePath(std::string(filePath));
    if (loadFromFile(getFilePath())) 
    {
        set_rawJsonText(getJson().dump(4));
        InitVariables();

        return;
    }
    set_rawJsonText("Failed to load file: " + std::string(filePath));
    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Update Json Settings File

/**
*	@brief  Write all the values back to the config json file.
*   @brief  Use this function when SAVING DATA TO-THE-FILE.
* 
*   @section    TO-NOTE:    should be allowed to call this function
*               and have it handle updating the file AND reloading 
*               all necessary data: 
*               - cardInfoArray.(index/type/ports), ->maybe just reinitialize structArray?
*               - rawJsonText, 
*/
void MachineConfig::updateFile()
{
    // writing to file
    std::ofstream outFile(getFilePath());
    if (outFile.is_open()) {
        outFile << json_dataMap.dump(4);
        outFile.close();
    }
    else {
        MessageBoxA(nullptr, "Unable To Update The Configuration Json File.", "File Error", MB_OK | MB_ICONERROR);
        OutputDebugStringA("\nERROR, Failed To Update The Configuration Json File.\n\t\tFailed At -> MachineConfig::updateFile(...)\n");
    }

    Reset(false);
    
    if (loadFromFile(getFilePath())) 
    {
        set_rawJsonText(getJson().dump(4));
        InitVariables();
    }

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public   - Update Value Pair:    Signal-PartNum (New PartNum)

/**
*	@brief  This functions purpose is to update the Part-Number
*           value for a specific signal.
*   @brief  ** Will only update local program variables **
*   @brief  ** Will NOT update json file **
* 
*   @param  (string) signal:
*   @param  (string) original_partNum:
*   @param  (string) new_partNum:
* 
*   @return (bool)  
*   @return     True:   If value found and updated successfully.
*   @return     False:  If value was not found and/or failed to update.
*/
void MachineConfig::updatePair_SignalPartNum(std::string signal, std::string original_partNum, std::string new_partNum)
{
    int board_inx = 0;  int port_inx = 1;   int channel_inx = 2;
    std::vector<int> indecies = get_signalIndecies(signal, original_partNum);

    try {
        auto& thisChannel = json_dataMap
            [CfgStr::Key::motherboard][CfgStr::Key::slots][indecies[board_inx]]
            [CfgStr::Key::board][CfgStr::Key::ports][indecies[port_inx]]
            [CfgStr::Key::interface_cards][0][CfgStr::Key::channels][indecies[channel_inx]];

        thisChannel[CfgStr::Key::module][CfgStr::Key::part_number] = new_partNum;
        cardInfoArray[indecies[board_inx]].portInfo[indecies[port_inx]].channels[indecies[channel_inx]].part_number = new_partNum;

    }
    catch (const std::exception& e) {
        OutputDebugStringA("\n ERROR, Failed To Update Local Values:\n\t\t Failed At -> MachineConfig::updatePair_SignalPartNum(...)\n\t\t Attempting To Update \"json_dataMap\" And \"cardInfoArray[]\" ");
    }

    return;
}

#pragma endregion

    // ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 