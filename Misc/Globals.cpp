#include "Globals.h"
#include "constants.h"

// The network manager 
//NetworkManager* net;
NetManager* net;

// The Window manager
WindowManager* windows;

// The client manager... the big cheese of Hailo!
ClientManager* client;

// The user manager... buddylist, block stuff, etc.
UserManager* users;

// prefs manager... storage and stuff
PreferencesManager* prefs;

// Hailo's noisemakers  :-)
classSoundMaster* sounds;

// testing/debug mode
bool isDebug = false;

// official or beta release?
bool isBeta = false;
