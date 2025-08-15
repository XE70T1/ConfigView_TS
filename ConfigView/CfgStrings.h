#pragma once


#pragma region Headers
// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// STANDARD HEADERS
#include <string>

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
// PACKAGE/3RD-PARTY HEADERS
#include <nlohmann/json.hpp>

// ----- ----- ----- ----- ----- ----- ----- ----- ----- ----- 
#pragma endregion

/*
	This file will hold all of our configuration
	file strings and the format of said strings.
	We do this so we only initialize the format
	here once and then can reference throughout
	the code.

	Separated Into Two Categories: "Key": "Value"
*/


namespace CfgStr	// Configuration File Strings :	Key, Value Names.
{
	namespace Key	// Strings Of Key Names Within The Config File.
	{
						// KEY-Strings Under "motherboard"

		static const char* motherboard = "motherboard";
		static const char* slots = "slots";

		static const char* index = "index";
		static const char* board = "board";

		static const char* type = "$type";
		static const char* ports = "ports";

		static const char* control_register = "control_register";
		static const char* lo = "lo";
		static const char* mid = "mid";
		static const char* hi_lo = "hi_lo";
		static const char* hi_hi = "hi_hi";

		static const char* interface_cards = "interface_cards";
		static const char* channels = "channels";
		static const char* rack = "rack";

		static const char* signal = "signal";
		static const char* module = "module";
		static const char* mode = "mode";

		static const char* part_number = "part_number";
		static const char* name = "name";
		static const char* thermocouple_id = "thermocouple_id";

			// Other Key Strings 
		static const char* machName		= "machine_name";
		static const char* machNum		= "machine_number";
		static const char* plant_code	= "plant_code";

	} // End -	CfgStr::Key{}
	

	namespace Value {

			// Board Types
		static const char* pcie144	= "pcie144";
		static const char* pcie826	= "pcie826";
		static const char* pcie7296	= "pcie7296";

			//	interface_cards
		static const char* thermo	= "thermo";
		static const char* oven		= "oven";
		static const char* servo	= "servo";
		static const char* DIO		= "DIO";
		static const char* AIO = "AIO";

			// Misc.
		static const char* in	= "in";
		static const char* out	= "out";

			// Parts
		static const char* OAC5 = "OAC5";
		static const char* IAC5 = "IAC5";
		//static const char* IDC5 = "IDC5";			// IDC - Old?
		static const char* IDC5 = "IDC5NP";		// IDC
		static const char* ODC5 = "ODC5";
		//static const char* WD5 = "WD5";			// WatchDog - Old?
		static const char* WD5 = "WDT5";		// WatchDog

	} // End -	CfgStr::Value{}


} // End -	CfgStr{}

namespace SignalStr 
{
	namespace Key 
	{
			// Signal - Sections
		static const char* ac_out	= "AC_Output";
		static const char* ac_in	= "AC_Input";
		static const char* dc_in	= "DC_Input";
		static const char* dc_out	= "DC_Output";

			// Signal - String/Name
		static const char* signal = "signal_string";

	} // End -	SignalStr::Key{}

	namespace Value 
	{
		static const char* watchdog = "WATCHDOG OUT";

	} // End - SignalStr::Value

} // End -	SignalStr{}

namespace CfgSection
{
	// --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- 
	// Motherboard -> Slots Array
	static const nlohmann::json motherboard = {
		{CfgStr::Key::slots, nullptr}
	};



	// --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- 
	// Interface Card -> Channel
	static const nlohmann::json iface_card = {
		{CfgStr::Key::interface_cards, {
			{CfgStr::Key::type, nullptr},
			{CfgStr::Key::index, nullptr},
			{CfgStr::Key::channels, nullptr}
		}}
	};


	// Interface-Card:	DIO Channel
	static const nlohmann::json DIO_module = {
		{ CfgStr::Key::part_number, nullptr },
		{ CfgStr::Key::signal, {
			{ CfgStr::Key::name, nullptr}
		}}
	};
	static const nlohmann::json DIO_chnnl = {
		{ CfgStr::Key::index, nullptr},
		{ CfgStr::Key::module, CfgSection::DIO_module }
	};


	// Interface-Card:	AIO Channel
	static const nlohmann::json AIO_chnnl = {
		{CfgStr::Key::index, nullptr},
		{CfgStr::Key::mode, nullptr},
		{CfgStr::Key::signal, {
			{CfgStr::Key::name, nullptr}
		}}
	};


	// Interface-Card:	Oven/Servo Channel
	static const nlohmann::json OS_chnnl = {
		{CfgStr::Key::index, nullptr},
		{CfgStr::Key::signal, {
			{CfgStr::Key::name, nullptr}
		}}
	};


	// Interface-Card:	Thermocouple Channel
	static const nlohmann::json thermo_chnnl = {
		{CfgStr::Key::index, nullptr},
		{CfgStr::Key::signal, {
			{CfgStr::Key::name, nullptr},
			{CfgStr::Key::thermocouple_id, nullptr}
		}}
	};

}