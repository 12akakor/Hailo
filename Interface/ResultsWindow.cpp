#include <Application.h>
#include <stdio.h>
#include <PopUpMenu.h>
#include <SupportKit.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include <ControlLook.h>
#include "Say.h"
#include "ResultsWindow.h"
#include "PeopleEdit.h"
#include "MiscStuff.h"
#include "Globals.h"
#include "constants.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "ResultsWindow"

#define LangWithSuffix(x,y) BString(BString(B_TRANSLATE(x)).Append(BString(y))).String()

//-----------------------------------------------------

SearchResultsWindow::SearchResultsWindow( BRect frame )
				: SingleWindowBase(SW_EMAIL_RESULTS, frame, "Search Results", B_TITLED_WINDOW,
								   B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{

	// create and add the results view
	resView = new ResultsView("ResultsView");
	empty = true;

	statView = new GStatusView("" B_UTF8_ELLIPSIS);
	statView->SetExplicitSize(BSize(B_SIZE_UNSET, be_control_look->GetScrollBarWidth(B_HORIZONTAL)));

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(resView)
		.Add(statView);

	RefreshLangStrings();
}

//-----------------------------------------------------

bool SearchResultsWindow::QuitRequested()
{
	BMessage* clsMessage = new BMessage(HAILO_SINGLE_WINDOW_CLOSED);
	clsMessage->AddInt32( "wtype", SW_EMAIL_RESULTS );
	PostAppMessage( clsMessage );
	return(true);
}

//-----------------------------------------------------

void SearchResultsWindow::MessageReceived( BMessage* msg ) {

	switch( msg->what ) {

		case B_CANCEL:
		case HAILO_CLOSE_WINDOW:
			QuitRequested();
			Close();
			break;
			
		// this is a new search
		case HAILO_OPEN_EMAIL_SEARCH:
			SetupNewSearch( msg );
			break;
			
		// incoming search results
		case HAILO_EMAIL_SEARCH_RESULTS:
			ParseIncomingResults( msg );
			break;
			
		case ENABLE_CONTEXT_BUTTONS: {
			bool enabled = msg->FindBool("enabled");
			resView->addToListButton->SetEnabled(enabled);
			resView->infoButton->SetEnabled(enabled);
			break;
		}
		
		case HAILO_GET_USER_INFO:
			GetInfo();
			break;
			
		case HAILO_ADD_BUDDY:
			AddPerson();
			break;

		// this is a bit confusing here... the open single window message starts a search.
		// maybe I'll clarify it later. Then again, considering my track record on clarifying
		// things later, probably not.
		case HAILO_OPEN_SINGLE_WINDOW:
			SetupNewSearch( msg );
			break;
			
		case HAILO_REFRESH_LANG_STRINGS:
			RefreshLangStrings();
			break;

		default:
			BWindow::MessageReceived(msg);
	}
}

//-----------------------------------------------------

// the cancel function
void SearchResultsWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// if it's a cancel key, post a B_CANCEL message
	if( msg->what == B_KEY_DOWN )
		if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ESCAPE ) {
			PostMessage( new BMessage(B_CANCEL) );
			return;
		}
	
	// our work here is done... dispatch normally
	BWindow::DispatchMessage( msg, handler );
}

//-----------------------------------------------------

void SearchResultsWindow::ParseIncomingResults( BMessage* msg ) {

	BString dispMsg;
	char countMsg[10];

	// add a "fake" item saying that the search failed
	if( msg->HasBool("failed") && msg->FindBool("failed") == true ) {
		resView->lview->MakeEmpty();
		statView->SetSpinner(false);
		statView->SetMessage((char*)B_TRANSLATE("No matches were found."));
		return;
	}
	
	// if it's empty, clear it out
	if( empty ) {
		resView->lview->RemoveItems( 0, resView->lview->CountItems() );
		empty = false;
	}

	// add a new item
	BStringItem* item;
	item = new SearchItem( (char*)msg->FindString( "userid" ) );
	resView->lview->AddItem( item );
	
	// set the status view
	statView->SetSpinner(false);
	int32 count = resView->lview->CountItems();

	sprintf( countMsg, "%" B_PRId32, count );
	dispMsg = BString(B_TRANSLATE("%COUNT matches found."));
	dispMsg.ReplaceAll( "%COUNT", countMsg );
	statView->SetMessage( (char*)dispMsg.String() );
}

//-----------------------------------------------------

void SearchResultsWindow::SetupNewSearch( BMessage* msg ) {
	
	char resTag[512];
	
	// set the new tag
	sprintf(resTag, "%s: %s", B_TRANSLATE("Search Results"), (char*)msg->FindString("email"));
	resView->resLabel->SetText( resTag );
	
	// clear out the list
	resView->lview->MakeEmpty();
	empty = true;
	
	// fix the status bar
	statView->SetSpinner(true);
	statView->SetMessage((char*)LangWithSuffix("Waiting for search results", B_UTF8_ELLIPSIS));
	
	// send off the search request
	BMessage* searchMessage = new BMessage(HAILO_SEARCH_BY_EMAIL);
	searchMessage->AddString( "email", (char*)msg->FindString("email") );
	PostAppMessage( searchMessage );
}

//-----------------------------------------------------

void SearchResultsWindow::GetInfo() {

	BMessage* sendMessage;
	BStringItem* item;
	
	// get the index of the item the user clicked on
	int32 selected = resView->lview->CurrentSelection();
	if( selected < 0 )
		return;
	item = dynamic_cast<BStringItem*>( resView->lview->ItemAt(selected) );

	// make a message to do the dirty work, and send it off
	sendMessage = new BMessage(HAILO_OPEN_USER_WINDOW);
	sendMessage->AddString( "userid", item->Text() );
	sendMessage->AddInt32( "wtype", (int32)USER_INFO_TYPE );
	sendMessage->AddPointer( "poswindow", this );
	PostAppMessage( sendMessage );
}

//-----------------------------------------------------

void SearchResultsWindow::AddPerson() {

	BStringItem* item;
	User user;

	// get the index of the item the user clicked on
	int32 selected = resView->lview->CurrentSelection();
	if( selected < 0 )
		return;
	item = dynamic_cast<BStringItem*>( resView->lview->ItemAt(selected) );
	user = User( (char*)item->Text() );

	// open the "add buddy" window
	windows->MakeAddBuddyWindow( user, this, true );
}

//-----------------------------------------------------

void SearchResultsWindow::RefreshLangStrings() {

	// set the title
	SetTitle(B_TRANSLATE("Search Results"));

	// do the buttons
	resView->closeButton->SetLabel(B_TRANSLATE("Close"));
	resView->addToListButton->SetLabel(B_TRANSLATE("Add to Buddy List"));
	resView->infoButton->SetLabel(B_TRANSLATE("Get Info"));
}

//=====================================================

ResultsView::ResultsView(const char *name)
		   : BView(name, B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);
	
	// make the columnlistview
	lview = new ResultsListView(BRect(0, 0, 1, 200));
	lview->SetExplicitMinSize(BSize(B_SIZE_UNSET, 100 * be_plain_font->Size()/12));
	container = new BScrollView( "scroller", lview, B_FOLLOW_ALL, 0, false, true );
	
	// make the search results label
	resLabel = new BStringView("resLabel", "Search Results:" );
	resLabel->SetFont(be_bold_font);
	
	// make some buttons
	closeButton = new BButton("close", "Close", new BMessage(HAILO_CLOSE_WINDOW));
	closeButton->MakeDefault( true );
	addToListButton = new BButton("close", "Add to Buddy List", new BMessage(HAILO_ADD_BUDDY));
	addToListButton->SetEnabled( false ); 
	infoButton = new BButton("close", "Get Info", new BMessage(HAILO_GET_USER_INFO));
	infoButton->SetEnabled( false );

	// build the layout
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(resLabel)
		.Add(container)
		.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
			.Add(addToListButton)
			.Add(infoButton)
			.AddGlue()
			.Add(closeButton)
		.End();
}

//=====================================================

void SearchItem::DrawItem( BView *owner, BRect frame, bool complete ) {
	
	// Grab the owner's font, to be fiddled with if needed
	BFont baseFont;
	owner->GetFont( &baseFont );
	BFont ownerFont( baseFont );
	
	// does the background need to be redrawn?
	if( IsSelected() || complete ) {

		// pick the appropriate background color
		if(IsSelected()) {
			owner->SetHighUIColor(B_LIST_SELECTED_ITEM_TEXT_COLOR);
			owner->SetLowUIColor(B_LIST_SELECTED_BACKGROUND_COLOR);
		} else {
			owner->SetHighUIColor(B_LIST_ITEM_TEXT_COLOR);
			owner->SetLowUIColor(B_LIST_BACKGROUND_COLOR);
		}

		// draw the background		
		owner->FillRect(frame);
	}
	
	// if it's a fake node, make it italic
	if( fake )
		ownerFont.SetFace( B_ITALIC_FACE );
	
	// set the font and draw the string
	owner->SetHighUIColor(B_LIST_ITEM_TEXT_COLOR);
	owner->SetFont( &ownerFont );
	owner->MovePenTo(frame.left + 4, frame.bottom - ownerFont.Size()/4);
	owner->DrawString( Text() );

	// reset the font and colors
	owner->SetFont( &baseFont );
	owner->SetLowUIColor(B_LIST_BACKGROUND_COLOR);
	owner->SetHighUIColor(B_LIST_ITEM_TEXT_COLOR);
}

//=====================================================

ResultsListView::ResultsListView( BRect frame )
				: BListView(frame, "resultslistview", B_SINGLE_SELECTION_LIST, B_FOLLOW_ALL)
{
	userPopup = new BPopUpMenu( "userpopup", false );
	userPopup->AddItem(new BMenuItem(LangWithSuffix("Add to Buddy List", B_UTF8_ELLIPSIS), NULL));
	userPopup->AddItem(new BMenuItem(LangWithSuffix("Get Info", B_UTF8_ELLIPSIS), NULL));
}

//-----------------------------------------------------

ResultsListView::~ResultsListView() {
	delete userPopup;
}

//-----------------------------------------------------

void ResultsListView::MouseDown( BPoint cursor ) {

	uint32 buttons;
	int32 clickIndex;
	SearchItem* clickItem;
	BMenuItem* selected;
	int32 option;

	// get the mouse position
	GetMouse( &cursor, &buttons );
		
	// it was a right mouse button click, popup the menu
	if( buttons & B_SECONDARY_MOUSE_BUTTON ) {
		
		// get the index of the item the user clicked on, and select it
		clickIndex = IndexOf(cursor);
		if( clickIndex < 0 )			// not an item?
			return;
		Select(clickIndex);
		clickItem = (SearchItem*)ItemAt(clickIndex);

		// it's all good... display the popup menu
		ConvertToScreen( &cursor );
		selected = userPopup->Go( cursor );

		// if the user selected something, take action based on the choice
		if( selected ) {
			option = userPopup->IndexOf(selected);
			switch( option ) {
				case 0:
					Window()->PostMessage( new BMessage(HAILO_ADD_BUDDY) );
					break;
				case 1:
					Window()->PostMessage( new BMessage(HAILO_GET_USER_INFO) );
					break;				
			}
		}
	} else
		BListView::MouseDown( cursor );
}

//-----------------------------------------------------

void ResultsListView::SelectionChanged() {

	// Based on whether something is selected, send a message to disable the buttons
	int32 selected = CurrentSelection();
	BMessage* sndMessage = new BMessage(ENABLE_CONTEXT_BUTTONS);
	sndMessage->AddBool( "enabled", selected < 0 ? false : true );
	Window()->PostMessage( sndMessage );
	delete sndMessage;	
}

//-----------------------------------------------------
