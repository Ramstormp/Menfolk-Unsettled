#pragma once

// Menfolk: if the game crashes, the place is written to MenfolkCrash.txt and MenfolkCrash.dmp in the folder for temporary files (%TEMP%).
// Nothing is sent anywhere
namespace CvCrashLog
{
	void install();
}
