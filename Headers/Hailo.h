#ifndef HAILO_MAIN_H
#define HAILO_MAIN_H

#include <Application.h>
#include <Window.h>
#include <string.h>
#include "BuddyList.h"
#include "GenList.h"
#include "constants.h"
#include "LoginBox.h"

//-----------------------------------------------------

// main application object
class HailoApplication : public BApplication
{
	public:
		HailoApplication();
		~HailoApplication();
		virtual void MessageReceived( BMessage* message );
		virtual bool QuitRequested();
		virtual void AboutRequested();
		bool InitCheck();

	private:

		// these startup and shutdown for the entire app
		void DoHailoStartupStuff();
		void DoHailoShutdownStuff();
		void DoDeskbarIcon( bool install );
		void SetDeskbarVisibility( bool vis );
		void DoGlobalPrefs();
		void GotDisconnected( bool quietly=false );
		void PerhapsImport();
		void Logout();

		// timer thingy to send the no-ops every minute
		BMessageRunner* noOpRunner;
		BMessageRunner* typeRunner;
		BMessageRunner* snacRunner;

		bool deskbarIconInstalled;
		bool initialized;
};

//-----------------------------------------------------

#endif
