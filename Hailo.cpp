#include <Alert.h>
#include <string.h>
#include <stdio.h>
#include <AppKit.h>
#include <AppFileInfo.h>
#include <MessageRunner.h>
#include <Catalog.h>
#include <FindDirectory.h>
#include "Hailo.h"
#include "constants.h"
#include "Globals.h"
#include "NetManager.h"
#include "MiscStuff.h"
#include "TrayIcon.h"
#include "IdleConstants.h"
#include "Say.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Hailo"

//-----------------------------------------------------

int main( int argc, char* argv[] )
{

	HailoApplication myApplication;
	if( myApplication.InitCheck() != B_OK ) {
		Say( "Error initializing Hailo. Exiting." );
		return 1;
	}

	myApplication.Run();

	return 0;
}

//-----------------------------------------------------

HailoApplication::HailoApplication()
		  		  : BApplication(HailoAppSig().String())
{
	// Do startup stuff
	DoHailoStartupStuff();
	if( !initialized )
		return;

	// send no-op signals every minute
	noOpRunner = new BMessageRunner( this, new BMessage(HAILO_SEND_NOOP), 120000000, -1 );
	// check for typing every half-second
	typeRunner = new BMessageRunner( this, new BMessage(HAILO_TYPE_PULSE), 25000000, -1);

	snacRunner = new BMessageRunner( this, new BMessage(HAILO_CLEAR_SNACPILE), 500000, -1);

	// create the signon window and show it
	windows->OpenSignOnWindow();

	/*
	client->SetUser( "Fentible42" );
	windows->OpenBuddyList();
	BMessage* punk = new BMessage();
	punk->AddInt32( "wtype", SW_PREFERENCES );
	windows->OpenSingleWindow( punk, 0 );
	*/

	/*
	user->SetUser( "MegaPiffle" );
	BRect rect(0,0,330,286);
	rect.OffsetBy( 100, 100 );
	InfoWindow* ret = new InfoWindow( rect, "MtDew42" );
	ret->Show();

	snooze( 1000000 );
	BMessage* normal = new BMessage(HAILO_UPDATE_INFO);
	normal->AddString( "userid", "MtDEW42" );
	normal->AddString( "profile", "<html><body bgcolor=\"#66FF66\">This <b>is</b> a <i>profile@profile.com</i></body></html>" );
	normal->AddInt32( "idletime", 1023 );
	normal->AddString( "userclass", "Internet" );
	normal->AddBool( "away", false );
	ret->PostMessage( normal );

	snooze( 1000000 );
	normal = new BMessage(HAILO_UPDATE_AWAY_INFO);
	normal->AddString( "userid", "MtDEW42" );
	normal->AddString( "away_message", "<html><body bgcolor=\"#FF0000\"><font color=\"#FFFFFF\">Hello, %n, This <b>is</b> an www.away.com message.<br>time: %t<br>date: %d</font></body></html>" );
	ret->PostMessage( normal );
	*/

	// Fake Incoming Message...
	/*
	client->SetUser( "Fentible42" );
	windows->OpenBuddyList();
	BMessage* msgRecv = new BMessage(HAILO_INCOMING_IM);
	msgRecv->AddString( "userid", "Fragorama" );
	msgRecv->AddInt32( "wtype", 1 );
	msgRecv->AddInt32( "idletime", 0 );
	//msgRecv.AddString( "message", "<font color=\"#BB00BB\" size=5>Test!<br>Test!<br>Test!<br>Test!<br>Test!<br>Test!<br>Test!<br>Test!<br>Test!<br>Test!<br>Test!<br>Test!<br>Test!<br>Test!</font>" );
	//msgRecv.AddString( "message", "Embedding a <a href=\"http://www.yahoo.com\">Link</a><a href=\"http://www.amazon.com\"> in the text</a>... <a href=\"http://www.puddle.org\">oh yeah!</a>" );
	//msgRecv.AddString( "message", "This<b>is<i>a</i>test</b>of the most importance!" );
	//msgRecv->AddString( "message", "Hey, have you taken a look at <a href=\"http://www.bebits.com/\">BeBits</a> lately? It's <i>really</i> cool!" );
	//msgRecv->AddString( "message", "this is a test of random stuff" );
	msgRecv->AddString( "message", "<HTML><BODY BGCOLOR=\"#ffffff\"><FONT>sdfds <B></FONT><FONT>sdfdsfs </B></FONT><FONT>sdfsdfs <I></FONT><FONT>sdfsdf <B></FONT><FONT>sdfsdf </B></FONT><FONT>sdfdsf </I></FONT><FONT>sdfsdf </FONT></BODY></HTML>" );
	msgRecv->AddBool("autorespond", true );
	msgRecv->AddInt32( "warninglevel", 0 );
	windows->ForwardIncomingMessage( msgRecv );
//	msgRecv = new BMessage(HAILO_OFFGOING_BUDDY);
//	msgRecv->AddString( "userid", "Fragorama" );
//	msgRecv->AddInt32( "wtype", USER_MESSAGE_TYPE );
//	windows->ForwardIncomingMessage( msgRecv );
	*/


	//Fake Oncoming Buddies...
	/*
	client->SetUser( "WormNazi" );
	client->SetLoggedIn( true );
	//user->ReadUserFile();
	windows->OpenBuddyList();
	BMessage* msgRecv;
	msgRecv = new BMessage(HAILO_ONCOMING_BUDDY);
	msgRecv->AddString( "userid", "MtDew42" );
	msgRecv->AddInt32( "idletime", 0 );
	msgRecv->AddInt32( "warninglevel", 25 );
	PostAppMessage( msgRecv );
	msgRecv = new BMessage(HAILO_ONCOMING_BUDDY);
	msgRecv->AddString( "userid", "CrzdCowboy" );
	msgRecv->AddInt32( "idletime", 30 );
	msgRecv->AddInt32( "warninglevel", 0 );
	msgRecv->AddBool( "away", true );
	PostAppMessage( msgRecv );
	msgRecv = new BMessage(HAILO_ONCOMING_BUDDY);
	msgRecv->AddString( "userid", "i am zeph" );
	msgRecv->AddInt32( "idletime", 0 );
	msgRecv->AddInt32( "warninglevel", 0 );
	PostAppMessage( msgRecv );
	msgRecv = new BMessage(HAILO_ONCOMING_BUDDY);
	msgRecv->AddString( "userid", "WormNazi" );
	msgRecv->AddInt32( "idletime", 0 );
	msgRecv->AddInt32( "warninglevel", 0 );
	PostAppMessage( msgRecv );
	msgRecv = new BMessage(HAILO_ONCOMING_BUDDY);
	msgRecv->AddString( "userid", "Squaaack" );
	msgRecv->AddInt32( "idletime", 0 );
	msgRecv->AddInt32( "warninglevel", 0 );
	*/
}

//-----------------------------------------------------

HailoApplication::~HailoApplication() {

}

//-----------------------------------------------------

bool HailoApplication::QuitRequested() {

	DoHailoShutdownStuff();
	return true;
}

//-----------------------------------------------------

// Central message "switchboard" of Hailo
void HailoApplication::MessageReceived( BMessage* message )
{
	switch(message->what)
	{
		// forward these to the login window
		case HAILO_SET_LOGIN_STEP_COUNT:
		case HAILO_LOGIN_STEP:
		case HAILO_LOGIN_FAILURE:
			windows->SendSignOnMessage( message );
			break;

		case HAILO_ONCOMING_BUDDY:
		case HAILO_OFFGOING_BUDDY:
			users->SetBuddyStatus( message );
			break;

		case HAILO_BUDDY_STATUS_CHANGE:
			windows->ForwardIncomingMessage( message );
		case HAILO_LOAD_AWAY_MENU:
			windows->SendBuddyListMessage( message );
			break;

		case HAILO_TYPE_PULSE:
			windows->BroadcastMessage(message, false);
			break;

		case HAILO_SEND_MESSAGE:
		case HAILO_CLIENT_READY:
		case HAILO_WARN_SOMEONE:
		case HAILO_SET_USER_BLOCKINESS:
		case HAILO_CANCEL_SIGN_ON:
		case HAILO_GET_USER_INFO:
		case HAILO_GET_AWAY_INFO:
		case HAILO_SIGN_ON:
		case HAILO_BUDDYLIST_COMMIT:
		case HAILO_SEARCH_BY_EMAIL:
		case HAILO_GOING_AWAY:
		case HAILO_SEND_IDLE_PULSE:
			net->PostMessage( message );
			break;

		// don't send any no-ops unless we're logged in...
		case HAILO_SEND_NOOP:
		case HAILO_CLEAR_SNACPILE:
			if( client->LoggedIn() )
				net->PostMessage( message );
			break;

		case HAILO_ITF_IDLE_PULSE:
			client->Idle();
			break;

		case HAILO_ITF_NO_LONGER_IDLE:
			client->NotIdle();
			break;

		// these messages mostly originate from the UserManager
		case HAILO_ADD_BUDDY:
		case HAILO_ADD_GROUP:
		case HAILO_DELETE_BUDDY:
		case HAILO_DELETE_GROUP:
		case HAILO_MOVE_BUDDY:
		case HAILO_MOVE_GROUP:
		case HAILO_CHANGE_GROUP:
		case HAILO_CHANGE_BUDDY:
			windows->SendBuddyListMessage( message );
			windows->SendSingleWindowMessage( message, SW_BUDDYLIST_EDITOR );
			break;

		case HAILO_LOGOUT:
			Logout();
			break;

		case HAILO_SEND_ARBITRARY_DATA:
			windows->MakeDataSenderWindow();
			break;

		case HAILO_OPEN_IM_WINDOW:
		case HAILO_OPEN_USER_WINDOW:
			windows->OpenUserWindow( message );
			break;

		case HAILO_IM_WINDOW_OPENED:
			windows->UserWindowOpened( message );
			break;

		case HAILO_IM_WINDOW_CLOSED:
			windows->UserWindowClosed( message );
			break;

		case HAILO_TOGGLE_HIDDEN:
			windows->ToggleHidden(false);
			break;

/*
		case HAILO_TOGGLE_HIDDEN: {
			static int thingy = 0;
			thingy++;
			if( !(thingy % 2) ) {
				BMessage* msg = new BMessage(HAILO_OFFGOING_BUDDY);
				msg->AddString( "userid", "MtDew42" );
				PostAppMessage(msg);
			} else {
				BMessage* msg = new BMessage(HAILO_ONCOMING_BUDDY);
				msg->AddString( "userid", "MtDew42" );
				PostAppMessage(msg);
			}
			break;
		}
*/

		case HAILO_SIGN_ON_SUCCESSFUL:
			client->SetLoggedIn( true );
			windows->OpenBuddyList();
			windows->CloseSignOnWindow();
			break;

		case HAILO_UPDATE_INFO:
		case HAILO_UPDATE_AWAY_INFO:
		case HAILO_INCOMING_IM:
		case HAILO_TYPING_STATUS:
			windows->ForwardIncomingMessage( message );
			break;

		case HAILO_EMAIL_SEARCH_RESULTS:
			//windows->ForwardEmailSearchResults( message );
			windows->SendSingleWindowMessage( message, SW_EMAIL_RESULTS );
			break;

		case HAILO_NEXT_CHAT_WINDOW:
		case HAILO_PREV_CHAT_WINDOW:
			windows->SwitchUserWindow( message );
			break;

		case HAILO_RELOAD_PREF_SETTINGS:
			DoGlobalPrefs();
			break;

		case HAILO_TOGGLE_DESKBAR_ICON:
			DoDeskbarIcon( message->FindBool("enabled") );
			break;

		case HAILO_OPEN_SINGLE_WINDOW:
			if( message->HasInt32("posnum") )
				windows->OpenSingleWindow( message, message->FindInt32("posnum") );
			else
				windows->OpenSingleWindow( message );
			break;

		case HAILO_SINGLE_WINDOW_CLOSED:
			windows->SingleWindowClosed( message );
			break;

		case HAILO_DISCONNECTED:
			//if( !(message->HasBool("done")) )
			GotDisconnected( message->HasBool("quietly") );
			break;

		case HAILO_PERHAPS_IMPORT:
			PerhapsImport();
			break;

		case HAILO_SET_MY_SCREEN_NAME:
			client->SetUser( message->FindString("new_userid") );
			break;

		case HAILO_RELOAD_BUDDYLIST:
		case HAILO_GOT_WARNED:
			windows->BroadcastMessage( message );
			break;

		case HAILO_JUMP_TO_BUDDYLIST:
			windows->ToggleHidden(true);
			break;

		default:
			BApplication::MessageReceived( message );
	}
}

//-----------------------------------------------------

void HailoApplication::DoHailoStartupStuff()
{
	BString loadedLang;

	// set some variables and stuff
	deskbarIconInstalled = false;
	initialized = false;

	// Create the prefs manager first, as its needed to load the lang name
	prefs = new PreferencesManager;

	// make the window manager
	windows = new WindowManager;

	// sounds, baby, yeah!
	char** soundPaths;
	size_t soundPathCount;
	find_paths(B_FIND_PATH_SOUNDS_DIRECTORY, "Hailo!", &soundPaths, &soundPathCount);

	sounds = new classSoundMaster;
	sounds->AddSound(soundPaths, soundPathCount, WS_ENTER, "Enter", "Enter", false);
	sounds->AddSound(soundPaths, soundPathCount, WS_EXIT, "Exit","Exit", true);
	sounds->AddSound(soundPaths, soundPathCount, WS_MSGSEND, "MsgSend", "Send", true);
	sounds->AddSound(soundPaths, soundPathCount, WS_MSGRECEIVE, "MsgReceive", "Receive", true);
	sounds->AddSound(soundPaths, soundPathCount, WS_NEWMSG, "NewMsg", "NewMessage", true);
	sounds->AddSound(soundPaths, soundPathCount, WS_WARNED, "Warned", "GotWarned", true);
	sounds->AddSound(soundPaths, soundPathCount, WS_BEEP, "Beep", "Drip", true);

	// try and load the language file...
	prefs->ReadString("Language", loadedLang, "default", true, false);
	// upgrade path for older settings - remove in a few months
	if(loadedLang == "Deutsch")
		loadedLang = "de";
	else if(loadedLang == "English")
		loadedLang = "en";
	else if(loadedLang == "Español")
		loadedLang = "es";
	else if(loadedLang == "Français")
		loadedLang = "fr";
	else if(loadedLang == "Italiano")
		loadedLang = "it";
	else if(loadedLang == "Türkçe")
		loadedLang = "tr";
	// end upgrade path
	if(loadedLang != "default")
		B_CATALOG->SetTo(HailoAppSig(false).String(), loadedLang.String());

	// try falling back to English if the system language is not yet supported by Hailo
	if(B_CATALOG->InitCheck() != B_OK)
		B_CATALOG->SetTo(HailoAppSig(false).String(), "en");

	if(B_CATALOG->InitCheck() != B_OK) {
		windows->ShowMessage("Hailo! could not load the correct language catalog!", B_INFO_ALERT, "OK", WS_BEEP, false);
		return;
	}

	// Create the other necessary global objects
	net = new NetManager;
	users = new UserManager;
	client = new ClientManager;


	// yay, we're initialized!
	initialized = true;
}

//-----------------------------------------------------

void HailoApplication::DoHailoShutdownStuff() {

	// remove the tray icon
	if( deskbarIconInstalled )
		DoDeskbarIcon( false );

	// close down the client manager... it should take care of cleaning
	// up most of the mess that Hailo has made  :-)
	client->Clear( true );
	delete client;
	client = 0;

	// net will take care of deleting itself
	if(net) net->Shutdown();
	net = NULL;
	delete windows;
	windows = 0;
	delete prefs;
	prefs = 0;
	delete sounds;
	sounds = 0;

	// close down the User manager
	users->Close();
	users = NULL;
}


//-----------------------------------------------------

void HailoApplication::Logout() {

	BMessage* disMessage;

	// close some of the windows, anyway...
//	windows->CloseSingleWindows();

	// close the buddy list and open the signon window
//	disMessage = new BMessage(B_QUIT_REQUESTED);
//	disMessage->AddBool("dontkill", true);
//	windows->SendBuddyListMessage( disMessage );


	// cleanup all those silly open windows
	windows->Cleanup(false);

	windows->OpenSignOnWindow();

	// let the ClientManager do its thing
	client->SetLoggedIn(false);

	// tell the network stuff to disconnect
	disMessage = new BMessage( HAILO_LOGOUT );
	net->PostMessage( disMessage );
}

//-----------------------------------------------------

void HailoApplication::DoDeskbarIcon( bool install ) {

	if( install )
		TrayIcon::AddTrayIcon();
	else
		TrayIcon::RemoveTrayIcon();

	deskbarIconInstalled = install;
}

//-----------------------------------------------------

void HailoApplication::AboutRequested() {

	BMessage* msg = new BMessage(HAILO_OPEN_SINGLE_WINDOW);
	msg->AddInt32( "wtype", SW_ABOUT_BOX );
	windows->OpenSingleWindow(msg);
}

//-----------------------------------------------------

void HailoApplication::PerhapsImport() {

	BAlert* alert = new BAlert("", B_TRANSLATE("Right now, your buddy list is empty. Do you have a different buddylist (from GAIM, a BLT file, or another BeAIM 1.x user) that you would like to import?"),
							   B_TRANSLATE("No"),
							   B_TRANSLATE("Yes"),
							   NULL, B_WIDTH_AS_USUAL, B_EVEN_SPACING, B_WARNING_ALERT);
	alert->SetShortcut( 0, B_ESCAPE );
	if( alert->Go() ) {
		BMessage* msg = new BMessage(HAILO_OPEN_SINGLE_WINDOW);
		msg->AddInt32("wtype", SW_BUDDYLIST_EDITOR);
		msg->AddBool("doimport", true);
		windows->OpenSingleWindow(msg);
	}
}

//-----------------------------------------------------

void HailoApplication::DoGlobalPrefs() {

	// do sound prefs
	bool soundEnabled = prefs->ReadBool("PlaySounds", true);
	if( sounds->IsEnabled() != soundEnabled )
		sounds->SetEnabled( soundEnabled );

	// do deskbar icon prefs
	bool deskbarEnabled = prefs->ReadBool("UseDeskbarIcon", true);
	if( deskbarEnabled != deskbarIconInstalled ) {
		DoDeskbarIcon( deskbarEnabled );
	}

	// set the deskbar visibility prefs
	SetDeskbarVisibility( prefs->ReadBool("ShowDeskbarWindowEntry",true,true) );
}

//-----------------------------------------------------

void HailoApplication::GotDisconnected( bool quietly ) {

	BMessage* disMessage;

	// if the client is logged in, do lotsa stuff
	if( client->LoggedIn() ) {

		// such as close most of the windows, for example
		windows->CloseSingleWindows();
		disMessage = new BMessage(B_QUIT_REQUESTED);
		disMessage->AddBool("dontkill", true);
		windows->SendBuddyListMessage( disMessage );
		windows->OpenSignOnWindow();
		client->SetLoggedIn(false);

		// tell 'em about it?
		if( !quietly )
			windows->ShowMessage(B_TRANSLATE("You have been disconnected from the server."), B_INFO_ALERT);
	}
}

//-----------------------------------------------------

void HailoApplication::SetDeskbarVisibility( bool vis )
{
	app_info appInfo;
	BFile file;
	BAppFileInfo appFileInfo;
	uint32 appFlags;

	// get the BAppFileInfo object for this application
	be_app->GetAppInfo(&appInfo);
	file.SetTo(&appInfo.ref, B_READ_WRITE);
	appFileInfo.SetTo(&file);

	// get the app flags
	appFileInfo.GetAppFlags(&appFlags);

	// make the app visible (or not) in the deskbar
	if( vis )
		appFlags &= ~B_BACKGROUND_APP;
	else
		appFlags |= B_BACKGROUND_APP;

	// now set them!
	appFileInfo.SetAppFlags(appFlags);
}

//-----------------------------------------------------

bool HailoApplication::InitCheck() {
	if( initialized )
		return B_OK;
	return B_ERROR;
}

//-----------------------------------------------------
