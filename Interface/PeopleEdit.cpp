#include <Application.h>
#include <Bitmap.h>
#include <Alert.h>
#include <MenuItem.h>
#include <String.h>
#include <stdlib.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include "Globals.h"
#include "PeopleEdit.h"
#include "UserManager.h"
#include "MiscStuff.h"
#include "User.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "PeopleEdit"

#define LangWithSuffix(x,y) BString(BString(B_TRANSLATE(x)).Append(BString(y))).String()

//-----------------------------------------------------

PersonAddEditWindow::PersonAddEditWindow( BRect frame, BWindow* mk, User usr, BString grp, editType mode )
					: BWindow(frame, "", B_TITLED_WINDOW, B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	user = usr;
	group = grp;
	maker = mk;
	now = true;

	// Set the correct title based on the edit mode
	switch( mode ) {
		case ET_ADDBUDDY:
			SetTitle(B_TRANSLATE("Add Buddy"));
			msgID = HAILO_ADD_BUDDY;
			break;
		case ET_ADDGROUP:
			SetTitle(B_TRANSLATE("Add Group"));
			msgID = HAILO_ADD_GROUP;
			break;
		case ET_BUDDYEDIT:
			SetTitle( "Edit Buddy" );
			msgID = HAILO_CHANGE_BUDDY;
			break;
		case ET_GROUPEDIT:
			SetTitle(B_TRANSLATE("Edit Group"));
			msgID = HAILO_CHANGE_GROUP;
			break;
	}
	
	// Set up the view
	personView = new PersonAddEditView(msgID, group);
	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.Add(personView);

	// Copy in the text, if needed
	if( mode == ET_BUDDYEDIT || (mode == ET_ADDBUDDY && user.Username().Length()) )
		personView->personName->SetText( (char*)user.UserString() );
	else if( mode == ET_GROUPEDIT )
		personView->personName->SetText( (char*)group.String() );

	// if you want the text to be selected when the dialog starts, move this line 
	//   up before the text is copied in
	personView->personName->MakeFocus( true );

	// let's be modal! yay!
	SetFeel( B_MODAL_SUBSET_WINDOW_FEEL );
	AddToSubset( mk );
	
	// make all the language stuff nice and happy
	RefreshLangStrings();
}

//-----------------------------------------------------

void PersonAddEditWindow::RefreshLangStrings() {

	// do the cancel button
	personView->CancelButton->SetLabel(B_TRANSLATE("Cancel"));
	
	// do the save button
	personView->SaveButton->SetLabel(B_TRANSLATE("Save"));
}

//-----------------------------------------------------

PersonAddEditWindow::~PersonAddEditWindow() {

}

//-----------------------------------------------------

bool PersonAddEditWindow::QuitRequested()
{
	return(true);
}

//-----------------------------------------------------

void PersonAddEditWindow::MessageReceived(BMessage* message)
{
	switch(message->what)
	{
		case B_OK:
			if( Save() )
				Close();
			break;
						
		case B_CANCEL:
			Close();
			break;
	
		default:
			BWindow::MessageReceived(message);
	}
}

//-----------------------------------------------------

bool PersonAddEditWindow::Save() {

	// make a message
	BMessage* sendMessage = new BMessage( msgID );

	// set the appropriate fields	
	switch( msgID ) {

		case HAILO_CHANGE_BUDDY: {
			User to = User(personView->personName->Text());
			if( users->IsABuddy(to) ) {
				windows->ShowMessage(B_TRANSLATE("That user is already on your buddy list."));
				return false;
			}
			sendMessage->AddString( "oldname", user.UserString() );
			sendMessage->AddString( "newname", to.UserString() );
			sendMessage->AddString( "group", (char*)personView->groupMenu->FindMarked()->Label() );
			break;
		}

		case HAILO_CHANGE_GROUP: {
			BString to = BString(personView->personName->Text());
			if( users->IsAGroup(to) ) {
				windows->ShowMessage(B_TRANSLATE("That group already exists! Please choose a different group name."));
				return false;
			}			
			sendMessage->AddString( "oldname", group.String() );
			sendMessage->AddString( "newname", to.String() );
			break;
		}

		case HAILO_ADD_BUDDY: {
			User user = User(personView->personName->Text());
			if( users->IsABuddy(user) ) {
				windows->ShowMessage(B_TRANSLATE("That user is already on your buddy list."));
				return false;
			}
			sendMessage->AddString( "userid", user.UserString() );
			sendMessage->AddString( "group", (char*)personView->groupMenu->FindMarked()->Label() );
			sendMessage->AddBool( "commitnow", now );
			break;
		}

		case HAILO_ADD_GROUP: {
			BString group = BString(personView->personName->Text());
			if( users->IsAGroup(group) ) {
				windows->ShowMessage(B_TRANSLATE("That group already exists! Please choose a different group name."));
				return false;
			}
			sendMessage->AddString( "group", personView->personName->Text() );
			break;
		}
		
		case HAILO_REFRESH_LANG_STRINGS:
			RefreshLangStrings();
			break;
	}

	// send and delete
	users->PostMessage( sendMessage );
	return true;
}

//-----------------------------------------------------

void PersonAddEditWindow::SetInitialName( BString name ) {
	personView->personName->SetText(name.String());
}

//-----------------------------------------------------

// the cancel function
void PersonAddEditWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// if it's a cancel key, post a B_CANCEL message
	if( msg->what == B_KEY_DOWN )
		if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ESCAPE ) {
			PostMessage( new BMessage(B_CANCEL) );
			return;
		}
	
	// our work here is done... dispatch normally
	BWindow::DispatchMessage( msg, handler );
}

//=====================================================

PersonAddEditView::PersonAddEditView(uint32 id, BString gp)
		   : BView("person_addedit_view", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);
	msgID = id;
	BMenuItem* groupItem;
	menuField = NULL;

	// Construct the views
	if( id==HAILO_ADD_GROUP || id==HAILO_CHANGE_GROUP )
		personName = new BTextControl("user_id", (const char*)LangWithSuffix("Group", ":"), "", NULL);
	else
		personName = new BTextControl("user_id", (const char*)LangWithSuffix("Buddy", ":"), "", NULL);
	personName->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	//personName->TextView()->SetMaxBytes( SCREEN_NAME_MAX );
	personName->MakeFocus( true );

	// Make the group selector (if needed)
	if( msgID == HAILO_ADD_BUDDY || msgID == HAILO_CHANGE_BUDDY ) {

		BString group;
		bool kg = false;
		int i = 0;

		// Get the first group, and create the menu w/ it
		users->GetGroups( group, true );
		groupMenu = new BMenu( group.String() );
		groupMenu->SetRadioMode( true );
		groupMenu->SetLabelFromMarked( true );
		
		// Add all the rest of the groups
		kg = users->GetGroups( group, true );
		while( kg ) {
			groupItem = new BMenuItem(group.String(), new BMessage(ADDEDIT_SELECTION_CHANGED));
			if( gp.Length() )
				groupItem->SetMarked( (bool)(group == gp) );
			else
				groupItem->SetMarked( (bool)(i == 0) );
			groupMenu->AddItem( groupItem );
			kg = users->GetGroups( group, false );
			i++;
		}

		// Now create the menufield
		menuField = new BMenuField("group_select", LangWithSuffix("Group", ":"), groupMenu);
	}

	// Make the Save and Cancel buttons
	SaveButton = new BButton("savebutton", "Save", new BMessage((uint32)B_OK));
	SaveButton->MakeDefault( true );
	CancelButton = new BButton("cancelbutton", "Cancel", new BMessage(B_CANCEL));
	
	// Now create the layout for the window

	if(menuField)
		BLayoutBuilder::Grid<>(this, B_USE_HALF_ITEM_SPACING)
			.SetInsets(B_USE_HALF_ITEM_INSETS)
			.Add(personName->CreateLabelLayoutItem(), 0, 0)
			.Add(personName->CreateTextViewLayoutItem(), 1, 0)
			.Add(menuField->CreateLabelLayoutItem(), 0, 1)
			.Add(menuField->CreateMenuBarLayoutItem(), 1, 1)
			.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING, 1, 2)
				.Add(SaveButton)
				.Add(CancelButton)
			.End();
	else
		BLayoutBuilder::Grid<>(this, B_USE_HALF_ITEM_SPACING)
			.SetInsets(B_USE_HALF_ITEM_INSETS)
			.Add(personName->CreateLabelLayoutItem(), 0, 0)
			.Add(personName->CreateTextViewLayoutItem(), 1, 0)
			.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING, 1, 1)
				.Add(SaveButton)
				.Add(CancelButton)
			.End();

	personName->MakeFocus();
}

//-----------------------------------------------------

void PersonAddEditView::KeyDown( const char *bytes, int32 numBytes ) {

}

//-----------------------------------------------------
