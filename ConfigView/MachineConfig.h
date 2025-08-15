#pragma once

#define NOMINMAX

#pragma region Headers
// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// STANDARD HEADERS
#include <string>
#include <fstream>
#include <iostream>
#include <Windows.h>
#include <wrl/client.h>         // For ComPtr
#include <vector>    

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// PACKAGE/3RD-PARTY HEADERS
#include <nlohmann/json.hpp>

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// LOCAL HEADERS
#include "CfgStrings.h"
#include "Utility/FileUtils.h"		// General File Utility Functions.

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
#pragma endregion

constexpr auto INVALID_INT = -1;			// Universal:	Invalid Integer Value.	Use For Initializing/Setting To Default.
constexpr auto INVALID_STR_1 = "Not Set";	// Universal:	Invalid String Value.	Use For Initializing/Setting To Default.
constexpr auto INVALID_STR_2 = "N/A";		// Universal:	Invalid String Value.	Use For Initializing/Setting To Default.


/*
	Purpose of this file is to read in the json-type machine configuration
	and store the values for use by the application.
*/

class MachineConfig 
{
private:

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
	
#pragma region Class - Private Variables

	std::string				fp_configFile;		// FILEPATH:	Current Configuration File Path.
	nlohmann::ordered_json	json_dataMap;		// JSON-OBJ:	nlohmann-json object to store the data from the config file.
	std::string				rawJsonText;		//				Used To Display The File In The Editor.
	bool					loaded = false;		// FLAG:	True if file loaded correctly, false otherwise.


	nlohmann::ordered_json		json_signalMap;		// JSON-OBJ:	nlohmann-json object to store the data from the IO-Signal Strings file.
	

	// number of ports on each card.
	int numCardPorts_144 = 6;
	int numCardPorts_7296 = 4;
	int numCardPorts_826 = 5;

#pragma endregion

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Class - Private Functions

	bool loadFromFile(const std::string& filepath);

	void setFilePath(std::string filepath);
	bool loadJson_SignalStrings();

	void init_CardInfo(int card_jsonInx);
	void init_signalStrings();
	void InitVariables();

#pragma endregion

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 


public:

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Class - Public Functions

	MachineConfig();
	~MachineConfig();

	void openFileDialog();
	void openFile(std::string filePath);
	void updateFile();
	void updatePair_SignalPartNum(std::string signal, std::string original_partNum, std::string new_partNum);

	const nlohmann::ordered_json&	getJson() const;
	nlohmann::ordered_json&			getJsonRef();
	std::string&			get_rawJsonText();
	void					set_rawJsonText(std::string rawJson);

	std::string			getFilePath();
	std::string				get_racksOnBoard_str(int card_inx);
	std::vector<int>		get_racksOnBoard_vec(int card_inx);
	std::vector<int>	get_signalIndecies(std::string signal, std::string part);

	bool		isSignalDuplicate(std::string signal_name, std::string part_num, int rackNum, int channelNum);
	void		checkForDuplicateSignals();
	void			checkFor_SignalPartNumMismatch();
	bool		hasByteFlip();
	void			checkByteIoGroupings();
	std::string	flipCtrlRegister(std::string thisIO);
	//void			resetSelectedPorts();
	//void			resetSelectedPorts(int board_inx, int port_inx);

	bool isLoaded() const;
	void Clear();
	void Reset(bool isFullReset);

	void DEV_setLoaded(bool displayFile);

#pragma endregion

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region Public:	Variables

	const static int num_channels = 24;			// Const-VAR:	Hardware:	Number Of Channels Within A Rack. (Channels 0-23).
	int		num_racks = 0;						// VAR:		CFG-File:	Number Of Racks Within The Configuration File.

	
	
	// ----- ----- -----
	// ----- ----- -----

	struct DuplicateSignals 
	{
		std::string signal_name;		// VAR:	Name Of The Signal That Is A Duplicate.
		std::string part_number;		// VAR: Name Of The Part That Is A Duplicate.
		std::vector<std::pair<int, int>> dupSig;		// Pair < RackNum , ChannelNum >
	};
	bool flag_signalDuplicate = false;		// FLAG:	CFG-File:	True if user changes signal to that of one already used in the current config file.
	std::vector<DuplicateSignals> duplicate_signals;

	// ----- ----- -----

	struct SignalPartNum_Mismatch
	{
		std::string signal_name;		// VAR: Name of the signal.
		std::string partNum_correct;	// VAR:	Value of the part number that is assigned to this signal name.
		std::string partNum_cfg;		// VAR:	Value of the part number in the configuration file.
	};
	bool flag_signalPartNum_mismatch = false;	// FLAG:	CFG-File:	True if there is any mismatches between signal and part-numbers.
	std::vector<SignalPartNum_Mismatch> mismatch_signalPartNum;

	// ----- ----- -----

#pragma endregion

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

#pragma region JSON	- Board/Card Info
	// ----- ----- ----- ----- ----- 

	// ----- ----- ----- ----- ----- 
	// ----- ----- ----- ----- ----- 
		// Const - VAR:	Hardware:	Represents The Channel Numbers Within Each Byte / Nibble Of A Rack.
	const std::vector<std::pair<int, int>> byte_bounds {
		{0, 7},		{8, 15},
		{16, 19},	{20, 23}
	};
	enum CtrlRegSection_enum {
		crs_NotSet = 0,
		CRSec_lo = 1, 
		CRSec_mid = 2,
		CRSec_hilo = 3,
		CRSec_hihi = 4
	};
	enum CtrlRegister_enum {
		cr_NotSet = 0,
		CReg_In = 1,
		CReg_Out = 2
	};
	std::unordered_map<CtrlRegister_enum, std::string> CtrlReg_toStr = {
		{CtrlRegister_enum::cr_NotSet, ""},
		{CtrlRegister_enum::CReg_In, CfgStr::Value::in},
		{CtrlRegister_enum::CReg_Out, CfgStr::Value::out}
	};
	std::unordered_map<std::string, CtrlRegister_enum> CtrlReg_toEnum = {
		{"", CtrlRegister_enum::cr_NotSet},
		{CfgStr::Value::in, CtrlRegister_enum::CReg_In},
		{CfgStr::Value::out, CtrlRegister_enum::CReg_Out}
	};
	void resetSelectedPorts();
	void resetSelectedPorts(int board_inx, int port_inx, CtrlRegSection_enum crSec);

	// ----- ----- ----- ----- ----- 
	// ----- ----- ----- ----- ----- 
	enum PartNumber_enum {
		pn_NotSet = 0,
		Part_OAC5 = 1,
		Part_IAC5 = 2,
		Part_IDC5 = 3,
		Part_ODC5 = 4,
		Part_WD5 = 5
	};
	std::unordered_map<PartNumber_enum, std::string> PartNumber_toStr = {
		{PartNumber_enum::pn_NotSet, ""},
		{PartNumber_enum::Part_OAC5, CfgStr::Value::OAC5},
		{PartNumber_enum::Part_IAC5, CfgStr::Value::IAC5},
		{PartNumber_enum::Part_IDC5, CfgStr::Value::IDC5},
		{PartNumber_enum::Part_ODC5, CfgStr::Value::ODC5},
		{PartNumber_enum::Part_WD5, CfgStr::Value::WD5}
	};
	PartNumber_enum	get_partNum(std::string signalName);
	// ----- ----- ----- ----- ----- 
	// ----- ----- ----- ----- ----- 
	enum CardPortType_enum {
		p_NotSet = 0,
		Port_Thermo = 1,
		Port_Oven = 2,
		Port_Servo = 3,
		Port_DIO = 4,
		Port_DIOservo = 5,
		Port_AIO = 6
	};
	std::unordered_map<CardPortType_enum, std::string> CardPortInterface_toStr = {
		{CardPortType_enum::p_NotSet, ""},
		{CardPortType_enum::Port_Thermo, CfgStr::Value::thermo},
		{CardPortType_enum::Port_Oven, CfgStr::Value::oven},
		{CardPortType_enum::Port_Servo, CfgStr::Value::servo},
		{CardPortType_enum::Port_DIO, CfgStr::Value::DIO},
		{CardPortType_enum::Port_DIOservo, CfgStr::Value::DIO},
		{CardPortType_enum::Port_AIO, CfgStr::Value::AIO}
	};
	std::unordered_map<CardPortType_enum, std::string> CardPortLabel_toStr = {
		{CardPortType_enum::p_NotSet, ""},
		{CardPortType_enum::Port_Thermo, "Thermocouple Boards"},
		{CardPortType_enum::Port_Oven, "Oven SSR's"},
		{CardPortType_enum::Port_Servo, "Servo Pulse Control"},
		{CardPortType_enum::Port_DIO, "Machine I/O"},
		{CardPortType_enum::Port_DIOservo, "Servo I/O"},
		{CardPortType_enum::Port_AIO, "Analog I/O"}
	};
	// ----- ----- ----- ----- ----- 
	// ----- ----- ----- ----- ----- 
	enum CardType_enum {
		NotSet = 0,
		Card_Pcie144 = 1,
		Card_Pcie826 = 2,
		Card_Pcie7296 = 3
	};
	std::unordered_map<CardType_enum, std::string> CardType_toStr = {
		{CardType_enum::NotSet, "Card not set yet." },
		{CardType_enum::Card_Pcie144, CfgStr::Value::pcie144},
		{CardType_enum::Card_Pcie826, CfgStr::Value::pcie826},
		{CardType_enum::Card_Pcie7296, CfgStr::Value::pcie7296}
	};
	// ----- ----- ----- ----- ----- 
	// ----- ----- ----- ----- ----- 


	// ----- ----- ----- ----- ----- 
	// ----- ----- ----- ----- ----- 

	struct ChannelInfo	// Store necessary value of each "Channel" element for each rack in the json file.
	{
		std::string part_number = INVALID_STR_1;
		std::string signalStr = INVALID_STR_1;
		bool selected = false;
	};

	struct PortInfo		// Store necessary values of each "Port" element in the json file.
	{
		int min_ovenBound	= INVALID_INT;				// LABEL:	Used For Making The Oven Label 
		int max_ovenBound	= INVALID_INT;				// LABEL:	Used For Making The Oven Label 
		int	rackNum			= INVALID_INT;				// Rack Number:	DEFAULT/No-Rack-Number = -1

		std::string	label_port			= INVALID_STR_2;	// Schematic-Style Card-Port Label. EX:	"Servo Pulse Control"
		std::string interfaceCard_Type = INVALID_STR_2;		// Type Of Interface Card In Config File: {Servo, DIO, AIO, Oven, Thermo}
		ChannelInfo channels[num_channels];					// Array Of Channels Within This Port.

		std::string lo = INVALID_STR_2;
		std::string mid = INVALID_STR_2;
		std::string hi_lo = INVALID_STR_2;
		std::string hi_hi = INVALID_STR_2;
		bool cReg_selected[4] = { false, false, false, false };

		void insertBound(int num) {
			if (min_ovenBound == INVALID_INT)	min_ovenBound = num;
			if (max_ovenBound == INVALID_INT)	max_ovenBound = num;
			if (num < min_ovenBound)		min_ovenBound = num;
			if (num > max_ovenBound)		max_ovenBound = num;
		}
		void ResetPort() {
			min_ovenBound	= INVALID_INT;
			max_ovenBound	= INVALID_INT;
			rackNum			= INVALID_INT;
			interfaceCard_Type	= INVALID_STR_2;
			label_port			= INVALID_STR_2;

			lo = INVALID_STR_2;
			mid = INVALID_STR_2;
			hi_lo = INVALID_STR_2;
			hi_hi = INVALID_STR_2;

			for (int i = 0; i < num_channels; i++) {
				channels[i].part_number = INVALID_STR_1;
				channels[i].signalStr = INVALID_STR_1;
			}
		}
	};

	struct CardInfo		// Store necessary values of each "Card/Board" element in the json file.
	{
		bool initialized	= false;		// FLAG:	
		bool hasRack		= false;		// FLAG:	True If Board Contains One Or More Racks.
		bool hasByteFlip	= false;		// FLAG:	True If All Conditions Met: cardType=Pcie144 , PortNum=1.1 , hasRack=True.
		int	 index			= INVALID_INT;	// JSON-VALUE:	@ -> [ motherboard ][ slots ][ i ][ index ].
		CardType_enum type	= NotSet;		// CardType_enum:	Which 'Pcie' Board This Is.
		std::vector<PortInfo> portInfo;		// Info For Each Port In This Card : (Pcie144 = 6 Ports) (Pcie7296 = 4 Ports) (Pcie826 = 5 Ports).
	};
	CardInfo cardInfoArray[4];				// Max Of 3/4 Pcie Boards.


	// ----- ----- ----- ----- ----- 
	// ----- ----- ----- ----- ----- 

	struct ChannelIO {
		PartNumber_enum partNum;

		int rackNum;
		CtrlRegSection_enum CRSection;

		int channelNum;
		CtrlRegister_enum correctIO;
		CtrlRegister_enum currentIO;
	};
	bool InOutMismatch = false;
	std::vector<ChannelIO> InOut_Mismatch;


	// ----- ----- ----- ----- ----- 

#pragma endregion

#pragma region Signal Strings

	std::vector<std::string> signalStr_ALL;
	std::vector<std::string> signalStr_AcOut;
	std::vector<std::string> signalStr_AcIn;
	std::vector<std::string> signalStr_DcIn;
	std::vector<std::string> signalStr_DcOut;


	nlohmann::json module_replacement = {
		{ CfgStr::Key::part_number, "EMPTY" },
		{ CfgStr::Key::signal, {
			{ CfgStr::Key::name, "EMPTY"}
		}}
	};

#pragma endregion

	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
	// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 

};