#ifndef _GLOBALS_H
#define _GLOBALS_H

#include <String.h>
#include "GenList.h"
#include "WindowManager.h"
#include "ClientManager.h"
#include "UserManager.h"
#include "PrefsManager.h"
#include "classSoundMaster.h"
#include "NetworkManager.h"
#include "NetManager.h"

//extern NetworkManager* net;
extern NetManager * net;
extern WindowManager* windows;
extern ClientManager* client;
extern classSoundMaster* sounds;
extern UserManager* users;
extern PreferencesManager* prefs;
extern bool isDebug;
extern bool isBeta;

#define M_OK (uint32)B_OK

#endif
