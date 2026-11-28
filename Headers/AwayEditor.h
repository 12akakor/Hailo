#ifndef _AWAY_EDITOR_H
#define _AWAY_EDITOR_H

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

class AwayTextView : public HTMLView {
	public:
		AwayTextView( BRect, const char*, BRect, uint32, uint32 );
		void InsertText( const char* text, int32 length,
						 int32 offset, const text_run_array *runs );
		void DeleteText(int32 start, int32 finish);
		void SetFontAndColor(const BFont* font, uint32 mode, const rgb_color* color);
		void SetFontAndColor(int32 start, int32 finish, const BFont* font, uint32 mode, const rgb_color* color);
		void SetRunArray(int32 start, int32 finish, const text_run_array* runs);
		bool IsDirty() { return isDirty; };
		void MakeDirty( bool );
		void SetText( const char* );
		void SetText(const char* text, const text_run_array* runs);
	private:
		bool isDirty;
};

//-----------------------------------------------------

class AwayEditorWindow : public SingleWindowBase
{
	public:
		AwayEditorWindow( BRect frame );
		~AwayEditorWindow();

		virtual void MessageReceived(BMessage* message);
		virtual void DispatchMessage( BMessage* msg, BHandler* handler );	
		virtual	bool QuitRequested();

	private:
	
		void RefreshLangStrings();		
		void EnableMessageStuff( bool );
		void LoadMessage( BString name );
		void NewMessage();
		void DeleteMessage();
		bool CheckMessage();
		bool SaveMessage();
		void BuildList();
		void Revert();

		BString currentMsg;
		bool isDirty, hasSelection;
		bool enterIsNewline;
		bool tabIsTab;

		AwayTextView* textview;
		BListView* listview;
		BScrollView* scroll;
		BScrollView* scroll2;
		BBox* messageBox;
		BTextControl* messageName;
		BButton* btnNew;
		BButton* btnSave;
		BButton* btnDelete;
		BStringView* messagesLabel;
		BToolBar* toolbar;
		BPopUpMenu* miFamily;
		BPopUpMenu* miSize;
};

//-----------------------------------------------------

class AwayItem : public BListItem
{ 
	public: 
		AwayItem( BString n );
		virtual void DrawItem( BView *owner, BRect frame, bool complete = false );
		BString GetName();
		void SetName( BString );

	private: 
		BString name;
};

//-----------------------------------------------------

// factory function
static SingleWindowBase* CreateAwayEditorWindow( BMessage* ) {
	return new AwayEditorWindow(BRect(0,0,389,200));
};

//-----------------------------------------------------

#endif
