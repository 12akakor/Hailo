#include <Application.h>
#include <Box.h>
#include <Button.h>
#include <stdlib.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include "StringView.h"
#include "BlockListEditor.h"
#include "constants.h"
#include "MiscStuff.h"
#include "UserManager.h"
#include "Globals.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "BlockListEditor"

#define LangWithSuffix(x,y) BString(BString(B_TRANSLATE(x)).Append(BString(y))).String()

const uint32 LIST_SEL_MSG = '##%s';
const uint32 BL_REMOVE_ITEM = 'blRI';
const uint32 BL_ADD_ITEM = 'blAI';
const uint32 BL_ADD_BLOCK = 'blAB';

//=========================================================================

BlockListEditorWindow::BlockListEditorWindow( BRect frame )
					: SingleWindowBase(SW_BLOCKLIST_EDITOR, frame, "Block List", B_TITLED_WINDOW,
					  B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	// Set up the view
	genView = new BlockListEditorView();
	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.Add(genView);

	// use all the right language strings and stuff
	RefreshLangStrings();

	// fill the list
	DoLoad();
}

//-------------------------------------------------------------------------

BlockListEditorWindow::~BlockListEditorWindow() {

}

//-------------------------------------------------------------------------

bool BlockListEditorWindow::QuitRequested()
{
	BMessage* clsMessage = new BMessage(HAILO_SINGLE_WINDOW_CLOSED);
	clsMessage->AddInt32( "wtype", SW_BLOCKLIST_EDITOR );
	PostAppMessage( clsMessage );
	return true;
}

//-------------------------------------------------------------------------

void BlockListEditorWindow::RefreshLangStrings()
{
	SetTitle(B_TRANSLATE("Edit Blocked Users"));

	// set the strings for all the buttons
	genView->addButton->SetLabel(LangWithSuffix("Add", B_UTF8_ELLIPSIS));
	genView->removeButton->SetLabel(B_TRANSLATE("Remove"));
	genView->closeButton->SetLabel(B_TRANSLATE("Close"));

}

//-------------------------------------------------------------------------

void BlockListEditorWindow::MessageReceived(BMessage* message)
{
	switch(message->what)
	{
		case BL_REMOVE_ITEM:
			DoRemove();
			break;
			
		case BL_ADD_ITEM:
			DoAdd();
			break;
	
		case LIST_SEL_MSG: {
			bool hasSel = bool(genView->list->CurrentSelection() != -1);
			if( genView->removeButton->IsEnabled() != hasSel )
				genView->removeButton->SetEnabled(hasSel);
			break;
		}
		
		case HAILO_SET_USER_BLOCKINESS:
			HandleExternalBlockiness( message );
			break;
		
		case BL_ADD_BLOCK:
			DoRealAdd( message );
			break;
	
		case HAILO_REFRESH_LANG_STRINGS:
			RefreshLangStrings();
			break;
	
		default:
			BWindow::MessageReceived(message);
	}
}

//-------------------------------------------------------------------------

// the cancel function
void BlockListEditorWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// if it's a cancel key, post a B_CANCEL message
	if( msg->what == B_KEY_DOWN )
		if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ESCAPE ) {
			PostMessage( new BMessage(B_QUIT_REQUESTED) );
			return;
		}
	
	// our work here is done... dispatch normally
	BWindow::DispatchMessage( msg, handler );
}

//-------------------------------------------------------------------------

void BlockListEditorWindow::DoRemove() {

	BString userName;
	int32 sel = genView->list->CurrentSelection();
	
	if( sel < 0 )
		return;

	BStringItem* item = (BStringItem*)genView->list->ItemAt(sel);
	genView->list->RemoveItem(sel);
	userName = BString(item->Text());

	users->UnblockUser( userName );
	
	BString message;
	message = BString(B_TRANSLATE("%USER has been removed from your block list. This user will now be able to tell when you are online, and will be able to communicate normally with you."));
	message.ReplaceAll( "%USER", userName.String() );
	windows->ShowMessage( (char*)message.String() );
}

//-------------------------------------------------------------------------

void BlockListEditorWindow::DoAdd() {

	BMessage* sendMessage;
	sendMessage = new BMessage(BL_ADD_BLOCK);
	windows->OpenInputWindow( (char*)B_TRANSLATE("Block User"),
							  (char*)LangWithSuffix("Screen Name", ":"),
							  sendMessage, this, 
							  NULL, DISPLAY_NAME_MAX, false, "userid" );
}

//-------------------------------------------------------------------------

// this function updates the list if the block list is modified externally (ie, from a chat window)
void BlockListEditorWindow::HandleExternalBlockiness( BMessage* msg ) {

	Lock();
	int32 index = -1;
	User user = User(msg->FindString("userid"));
	
	// see if the item is in the list
	BStringItem* item;
	for( int32 i = 0; i < genView->list->CountItems(); ++i ) {
		item = (BStringItem*)genView->list->ItemAt(i);
		if( User((char*)item->Text()) == user )
			index = i;
	}
	Unlock();
	
	if( msg->FindBool("block") ) {
		if( index != -1 )
			return;
		genView->list->AddItem( new BlockItem(user) );
	}

	else {
		if( index == -1 )
			return;	
		genView->list->RemoveItem( index );
	}
}

//-------------------------------------------------------------------------

void BlockListEditorWindow::DoRealAdd( BMessage* msg ) {

	BString toAdd = BString(msg->FindString("userid") );
	if( users->IsUserBlocked(toAdd) )
		return;
		
	genView->list->AddItem( new BlockItem(User(toAdd)) );
	users->BlockUser( toAdd );
	
	BString message;
	message = BString(B_TRANSLATE("%USER has been added to your block list. This user will no longer be able to tell when you are online, and won't be able to communicate with you."));
	message.ReplaceAll( "%USER", toAdd.String() );
	windows->ShowMessage( (char*)message.String() );	
}

//-------------------------------------------------------------------------

void BlockListEditorWindow::DoLoad() {
	User use;
	bool kg;

	kg = users->GetNextBlockedUser(use, true);
	while( kg ) {
		genView->list->AddItem( new BlockItem(use) );
		kg = users->GetNextBlockedUser(use, false);
	}
}

//=========================================================================

BlockListEditorView::BlockListEditorView()
		   : BView("generic_input_view", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);

	// make the new listview
	list = new BListView(BRect(0, 0, 1, 200), "list_view", B_SINGLE_SELECTION_LIST, B_FOLLOW_ALL);
	list->SetExplicitMinSize(BSize(180 * be_plain_font->Size()/12, 120 * be_plain_font->Size()/12));
	list->SetSelectionMessage( new BMessage(LIST_SEL_MSG) );

	// make the new button
	addButton = new BButton("add", "Add" B_UTF8_ELLIPSIS, new BMessage(BL_ADD_ITEM), B_NAVIGABLE | B_NAVIGABLE_JUMP | B_WILL_DRAW);
	addButton->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	removeButton = new BButton("remove", "Remove", new BMessage(BL_REMOVE_ITEM), B_NAVIGABLE | B_WILL_DRAW);
	removeButton->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	removeButton->SetEnabled(false);
	closeButton = new BButton("close", "Close", new BMessage(B_QUIT_REQUESTED), B_NAVIGABLE | B_WILL_DRAW);
	closeButton->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	closeButton->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(new BScrollView("text_scroll_view", list, B_FOLLOW_NONE, 0, false, true), 10)
		.AddGroup(B_VERTICAL, 0)
			.Add(addButton)
			.Add(removeButton)
			.AddGlue()
			.Add(closeButton)
		.End();
}


//=========================================================================

void BlockItem::DrawItem( BView *owner, BRect frame, bool complete ) {
	
	// Grab the owner's font, to be fiddled with if needed
	BFont baseFont;
	owner->GetFont( &baseFont );
	BFont ownerFont( baseFont );
	
	// does the background need to be redrawn?
	if( IsSelected() || complete ) {

		// pick the appropriate background color
		if(IsSelected())
			owner->SetHighUIColor(B_LIST_SELECTED_BACKGROUND_COLOR);
		else
			owner->SetHighUIColor(B_LIST_BACKGROUND_COLOR);

		// draw the background
		owner->FillRect(frame);
	}

	// Set colors and font attributes
	if(IsSelected())
		owner->SetHighUIColor(B_LIST_SELECTED_ITEM_TEXT_COLOR);
	else
		owner->SetHighUIColor(B_LIST_ITEM_TEXT_COLOR);

	// set the font and draw the string
	owner->SetFont( &ownerFont );
	owner->MovePenTo(frame.left + 4, frame.bottom - ownerFont.Size()/4);
	owner->DrawString( Text() );

	// reset the font and colors
	owner->SetFont( &baseFont );
}


