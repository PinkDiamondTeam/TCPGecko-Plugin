#include <coreinit/title.h>
#include <sysapp/launch.h>
#include <sysapp/title.h>
#include "title.h"

bool isRunningTitleID(unsigned long long int japaneseTitleID) {
	unsigned long long int currentTitleID = OSGetTitleID();
	return currentTitleID == japaneseTitleID // JAP
		   || currentTitleID == japaneseTitleID + 0x100 // USA
		   || currentTitleID == japaneseTitleID + 0x200; // EUR
}

bool isRunningAllowedTitleID() {
	return    !isRunningTitleID(TITLE_ID_HOME_MENU)
		   && !isRunningTitleID(TITLE_ID_Error)
		   && !isRunningTitleID(TITLE_ID_INTERNET_BROWSER)
		   && !isRunningTitleID(TITLE_ID_NINTENDO_TVII)
		   && !isRunningTitleID(TITLE_ID_NINTENDO_ESHOP)
		   && !isRunningTitleID(TITLE_ID_FRIEND_LIST)
		   && !isRunningTitleID(TITLE_ID_MII_VERSE)
		   && !isRunningTitleID(TITLE_ID_WII_U_ELECTRONIC_MANUAL)
		   && !isRunningTitleID(TITLE_ID_DOWNLOAD_MANAGEMENT)
		   && !isRunningTitleID(TITLE_ID_MIIVERSE_POST_ALL)
		   && !isRunningTitleID(TITLE_ID_AOC_OVERLAY_APP)
		   && !isRunningTitleID(TITLE_ID_AMIIBO_SETTINGS);
}

bool isMiiMakerTitle(){
	return isRunningTitleID(TITLE_ID_MII_MAKER);
}

void launchTitleID(unsigned long long int japaneseTitleID){
	int exists_jpn = SYSCheckTitleExists(japaneseTitleID); // JAP
	if (exists_jpn == 1) SYSLaunchTitle(japaneseTitleID);
	int exists_usa = SYSCheckTitleExists(japaneseTitleID + 0x100); // USA
	if (exists_usa == 1) SYSLaunchTitle(japaneseTitleID + 0x100);
	int exists_eur = SYSCheckTitleExists(japaneseTitleID + 0x200); // EUR
	if (exists_eur == 1) SYSLaunchTitle(japaneseTitleID + 0x200);
}