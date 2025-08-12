
Machine Configuration File Viewer - "ConfigView"
=====

Application Description:
	-	This application was requested by the Electrical Engineering Department At Plasic Ingenuity.
	-	Designed to read in the JSON type configuration file for a specific machine and display 
		the files information in multiple ways to allow the user to view the data in an easier manner.
	-	Allows the user to read/write/create JSON-Type configuration files for the machine programs.
	
	
Repository Clone URL:	
	HTTPS	: https://plasticingenuity.visualstudio.com/DefaultCollection/Electrical%20Engineering/_git/ConfigView
	SSH		: plasticingenuity@vs-ssh.visualstudio.com:v3/plasticingenuity/Electrical%20Engineering/ConfigView

=====

Application Design Information/Dates:
	Programmer				:	Trenton Schultz		(E.E. Dept. Intern)
	Start-Of-Creation		:	6-4-2025
	First Working Prototype	:	8-4-2025	(Sort Of) (See "JUMP-A")
	Fully Working 			:	N/A


Utilized Libraries and 3rd Party Packages:
	Library/Package Name
	FilePath Within Repository
	Additional Information
	
	1)	Dear ImGui (Github Library):
		a)	Library-Links:		
			a.1)	Main Branch				:	https://github.com/ocornut/imgui
			a.2)	Branch Used "Docking"	:	https://github.com/ocornut/imgui/tree/docking
		b)	Filepath within Project Folder:
			b.1)	"..//ConfigView/Vendor/"		: This Is The Folder Which Contains Any Files Related.
			b.2)	"..//Vendor/ImGui/"							: These Are The Main Library Files For Handling GUI.
			b.3)	"..//Vendor/Backends"						: These Are The Backend Files For This Library.
			b.4)	"..//Vendor/ImGui/Karla_Regular_Font.ttf"	: This Is The Font File We Want For This Application.

	2)	nlohmann.json.3.12.0:
		a)	Package Links:	
			a.1)	Main Page:	https://github.com/nlohmann/json
		b)	Filepath within prject folder:
			b.1)	"..//ConfigView/packages/nlohmann.json.3.12.0
			

Additional Information:
	-	Dear ImGui Library Takes Some Time To Setup/Link With Project Wishing To Utilize It. If You Need To Do So
		For Whatever Reason, There Are Plenty Of Videos Online With Walk-Throughs And Tutorials On How To Do So.
	-	The GUI Uses an ini file (imgui.ini) to store the state of the application. "State" refers to; the size and
		positioning of the Individual panes within the application itself. 
		There are Two "imgui.ini" files located within the repository:
			1)	One in the "//ConfigView/Release/" Folder.
			2)	One in the "//ConfigView/ConfigView/" Folder.


JUMPS:	
	* This section is for adding in additional notes to specific spots in
	  this file without creating unnecessary clutter in certain sections.
	
	JUMP-A:	
		-	At the date of 8-4-2025, This project was deemed to be in a "functional-enough" state to perform its
			intended purpose. because of this, Work on this project was haulted to start work on outlining a larger and more 
			important project (The New Universal Thermoformer View). 
		-	This project is not fully finished and still requires attention in specific areas which will be
			Worked on, Tested, and Finished at a later date.
		-	HOWEVER, As previously stated this application is at a "functional-enough" state. Meaning it can still
			be used for its intended purpose but does not have every single function implemented that was initially 
			desired. It also does not have every safety/issue-check for proper error handling yet.