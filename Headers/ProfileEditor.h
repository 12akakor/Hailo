#ifndef _PROFILE_EDITOR_H
#define _PROFILE_EDITOR_H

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

class ProfileEditorWindow : public SingleWindowBase
{
	public:
		ProfileEditorWindow( BRect frame );
		~ProfileEditorWindow();

		virtual void MessageReceived(BMessage* message);
		virtual void DispatchMessage( BMessage* msg, BHandler* handler );	
		virtual	bool QuitRequested();

	private:
	
		void Save();
		void RefreshLangStrings();

		bool enterIsNewline;
		bool tabIsTab;

		HTMLView* textview;
		BScrollView* scroll;
		BButton* btnSave;
		BButton* btnCancel;
		BStringView* label;
		BToolBar* toolbar;
		BPopUpMenu* miFamily;
		BPopUpMenu* miSize;
};

//-----------------------------------------------------

// factory function
static SingleWindowBase* CreateProfileEditorWindow( BMessage* ) {
	return new ProfileEditorWindow(BRect(0,0,272,177));
};

//-----------------------------------------------------


#endif
