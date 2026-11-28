#ifndef _CUSTOM_AWAY_MSG_EDITOR_H
#define _CUSTOM_AWAY_MSG_EDITOR_H

#include <Window.h>
#include <ScrollView.h>
#include <ListView.h>
#include <Box.h>
#include <PopUpMenu.h>
#include <TextControl.h>
#include <ToolBar.h>
#include <String.h>
#include "GenList.h"
#include "HTMLView.h"
#include "SingleWindowBase.h"

//-----------------------------------------------------

class CustomAwayMsgWindow : public SingleWindowBase
{
	public:
		CustomAwayMsgWindow( BRect frame );
		~CustomAwayMsgWindow();

		virtual void MessageReceived(BMessage* message);
		virtual void DispatchMessage( BMessage* msg, BHandler* handler );	
		virtual	bool QuitRequested();

	private:

		void RefreshLangStrings();
		bool Save();

		bool enterIsNewline;
		bool tabIsTab;

		BStringView* insLabel;
		HTMLView* textview;
		BScrollView* scroll;
		BButton* btnSave;
		BButton* btnCancel;
		BToolBar* toolbar;
		BPopUpMenu* miFamily;
		BPopUpMenu* miSize;
};

//-----------------------------------------------------

// factory function
static SingleWindowBase* CreateCustomAwayMsgWindow( BMessage* ) {
	return new CustomAwayMsgWindow(BRect(0,0,272,177));
};

//-----------------------------------------------------


#endif
