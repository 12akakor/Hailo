#include <Application.h>
#include <Box.h>
#include <Button.h>
#include <stdlib.h>
#include <StringView.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include "ImporterWindow.h"
#include "MiscStuff.h"
#include "Globals.h"
#include "constants.h"
#include "Say.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "ImporterWindow"

#define LangWithSuffix(x,y) BString(BString(B_TRANSLATE(x)).Append(BString(y))).String()

const uint32 HAILO_IMPORT_1 = 'bAi1';
const uint32 HAILO_IMPORT_2 = 'bAi2';
const uint32 HAILO_IMPORT_3 = 'bAi3';
const uint32 HAILO_GOT_FILE_1 = 'bAf1';
const uint32 HAILO_GOT_FILE_2 = 'bAf2';
const uint32 HAILO_GOT_FILE_3 = 'bAf3';
const uint32 HAILO_CLOSED_CONF = 'clC?';

//=====================================================

ImporterWindow::ImporterWindow( BRect frame )
	 				: SingleWindowBase(SW_BUDDYLIST_IMPORTER, frame, "Import Buddylist",
					  B_TITLED_WINDOW, B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	// Set up the view
	genView = new ImporterView();
	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.Add(genView);

	// pointers
	panel1 = NULL;
	panel2 = NULL;
	panel3 = NULL;
	confWin = NULL;

	// window feel stuff
	SetFeel( B_MODAL_SUBSET_WINDOW_FEEL );
	AddToSubset( windows->GetSingleWindow(SW_BUDDYLIST_EDITOR) );

	// do the language stuff
	RefreshLangStrings();
}

//-----------------------------------------------------

void ImporterWindow::Show() {

	// first off, call the base class function
	BWindow::Show();

	// we're doing this here instead of the constructor, to prevent the half-second or so
	// "pause" before the window shows up; give the user some immediate visual response, even
	// if the window doesn't actually *work* right away. The pause is probably from the file
	// panels getting lists of stuff.
	if( !panel1 || !panel2 || !panel3 ) {

		// panel pointers
		panel1 = new BFilePanel( B_OPEN_PANEL, (BMessenger*)this, NULL, 0, false, new BMessage(HAILO_GOT_FILE_1) );
		panel1->SetTarget(this);
		panel2 = new BFilePanel( B_OPEN_PANEL, (BMessenger*)this, NULL, 0, false, new BMessage(HAILO_GOT_FILE_2) );
		panel2->SetTarget(this);
		panel3 = new BFilePanel( B_OPEN_PANEL, (BMessenger*)this, NULL, 0, false, new BMessage(HAILO_GOT_FILE_3) );
		panel3->SetTarget(this);

		// settings dir for #2
		entry_ref homeRef;
		if( GetSettingsRef(homeRef) ) {
			panel2->SetPanelDirectory(&homeRef);
		}
	}
}

//-----------------------------------------------------

bool ImporterWindow::GetSettingsRef( entry_ref& ref ) {

	BEntry entry;
	BDirectory dir;
	if( dir.SetTo("/boot/home/config/settings/Hailo") != B_OK )
		return false;
	if( dir.GetEntry( &entry ) != B_OK )
		return false;
	if( entry.GetRef( &ref ) != B_OK )
		return false;
	return true;
}

//-----------------------------------------------------

ImporterWindow::~ImporterWindow() {

	delete panel1;
	delete panel2;
	delete panel3;
}

//-----------------------------------------------------

bool ImporterWindow::QuitRequested()
{
	BMessage* clsMessage = new BMessage(HAILO_SINGLE_WINDOW_CLOSED);
	clsMessage->AddInt32( "wtype", SW_BUDDYLIST_IMPORTER );
	PostAppMessage( clsMessage );
	return(true);
}

//-----------------------------------------------------

void ImporterWindow::MessageReceived(BMessage* message)
{
	switch(message->what)
	{
		case HAILO_CLOSED_CONF:
			confWin = NULL;
			break;

		case HAILO_GOT_FILE_1:
			Import1(message);
			break;

		case HAILO_GOT_FILE_2:
			Import2(message);
			break;

		case HAILO_GOT_FILE_3:
			Import3(message);
			break;

		case HAILO_IMPORT_1:
			panel1->Show();
			break;

		case HAILO_IMPORT_2:
			panel2->Show();
			break;

		case HAILO_IMPORT_3:
			panel3->Show();
			break;

		case HAILO_REFRESH_LANG_STRINGS:
			RefreshLangStrings();
			break;

		default:
			BWindow::MessageReceived(message);
	}
}

//-----------------------------------------------------

// the cancel function
void ImporterWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// if it's a cancel key, post a B_CANCEL message
	if( msg->what == B_KEY_DOWN )
		if( msg->FindString("bytes")[0] == B_ESCAPE ) {
			PostMessage( new BMessage(B_QUIT_REQUESTED) );
			return;
		}

	// our work here is done... dispatch normally
	BWindow::DispatchMessage( msg, handler );
}

//-----------------------------------------------------

void ImporterWindow::Import1( BMessage* msg ) {

	entry_ref ref;
	status_t err;

	// grab the ref in the file
	if ((err = msg->FindRef("refs", &ref)) != B_OK)
		return;

	SetupConfView( ref, IMPORT_TYPE_BLT );
}

//-----------------------------------------------------

void ImporterWindow::Import2( BMessage* msg ) {

	entry_ref ref;
	status_t err;

	// grab the ref in the file
	if ((err = msg->FindRef("refs", &ref)) != B_OK)
		return;

	SetupConfView( ref, IMPORT_TYPE_BEAIM1X );
}

//-----------------------------------------------------

void ImporterWindow::Import3( BMessage* msg ) {

	entry_ref ref;
	status_t err;

	// grab the ref in the file
	if ((err = msg->FindRef("refs", &ref)) != B_OK)
		return;

	SetupConfView( ref, IMPORT_TYPE_GAIM );
}

//-----------------------------------------------------

void ImporterWindow::SetupConfView( entry_ref ref, int type ) {

	BPoint lt = Frame().LeftTop();
	BRect frame( 0, 0, 282, 178 );

	frame.OffsetTo( lt.x + 20, lt.y + 40 );

	if( confWin ) {
		confWin->PostMessage( B_QUIT_REQUESTED );
		confWin = NULL;
	}
	{
		confWin = new ImporterConfirmWindow( frame, this, ref, type );
		confWin->MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
		confWin->Show();
	}
	genView->closeButton->MakeFocus(true);
}

//-----------------------------------------------------

void ImporterWindow::RefreshLangStrings() {

	// set the title
	SetTitle(B_TRANSLATE("Import Buddy List"));

	// set the main label
	genView->mainImportLabel->SetText(LangWithSuffix("Import Buddy List",":"));

	// do the other labels
	genView->bltLabel->SetText(LangWithSuffix("BLT Buddylist File", "          "));
	genView->otherUserLabel->SetText(LangWithSuffix("BeAIM 1.x User File", "          "));
	genView->gaimLabel->SetText(LangWithSuffix("GAIM Buddylist File", "          "));

	// set the button labels
	genView->importButton1->SetLabel(B_TRANSLATE("Import"));
	genView->importButton2->SetLabel(B_TRANSLATE("Import"));
	genView->importButton3->SetLabel(B_TRANSLATE("Import"));
	genView->closeButton->SetLabel(B_TRANSLATE("Close"));

}

//=====================================================

ImporterView::ImporterView()
		   : BView("generic_input_view", B_WILL_DRAW)
{

	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);

	mainImportLabel = new BStringView("", "Import a buddylist:");
	mainImportLabel->SetFont(be_bold_font);
	mainImportLabel->SetFontSize(be_bold_font->Size() * 0.917);

	bltLabel = new BStringView("", "BLT Buddylist File          ");
	bltLabel->SetFont(be_plain_font);
	bltLabel->SetFontSize(be_plain_font->Size() * 0.917);

	importButton1 = new BButton("", "Import", new BMessage(HAILO_IMPORT_1));

	otherUserLabel = new BStringView("", "BeAIM 1.x User File          ");
	otherUserLabel->SetFont(be_plain_font);
	otherUserLabel->SetFontSize(be_plain_font->Size() * 0.917);

	importButton2 = new BButton("", "Import", new BMessage(HAILO_IMPORT_2));

	gaimLabel = new BStringView("", "GAIM Buddylist File          ");
	gaimLabel->SetFont(be_plain_font);
	gaimLabel->SetFontSize(be_plain_font->Size() * 0.917);

	importButton3 = new BButton("", "Import", new BMessage(HAILO_IMPORT_3));

	// Make the groovy little line
	divider = new BBox("divider", B_WILL_DRAW, B_FANCY_BORDER);
	divider->SetExplicitMaxSize(BSize(B_SIZE_UNSET, 2));

	// close button
	closeButton = new BButton("", "Close", new BMessage(B_QUIT_REQUESTED));
	closeButton->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(mainImportLabel)
		.AddGrid(0, 0, 0)
			.SetInsets(10, 0, 0, 0)
			.Add(bltLabel, 0, 0)
			.Add(importButton1, 1, 0)
			.Add(otherUserLabel, 0, 1)
			.Add(importButton2, 1, 1)
			.Add(gaimLabel, 0, 2)
			.Add(importButton3, 1, 2)
		.End()
		.AddGroup(B_VERTICAL, 0)
			.SetInsets(3, 0)
			.Add(divider)
		.End()
		.AddGroup(B_HORIZONTAL, 0)
			.AddGlue()
			.Add(closeButton)
		.End();
}

//=====================================================

ImporterConfirmWindow::ImporterConfirmWindow( BRect frame, BWindow* own, entry_ref r, int t )
					: BWindow( frame, B_TRANSLATE("Import Buddy List"), B_TITLED_WINDOW,
					  B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	SetFeel( B_MODAL_SUBSET_WINDOW_FEEL );
	AddToSubset( own );
	AddToSubset( windows->GetSingleWindow(SW_BUDDYLIST_EDITOR) );

	// Set up the view
	genView = new ImporterConfirmView();
	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.Add(genView);

	owner = own;
	ref = r;
	thelist = NULL;
	type = t;

	// fill the list
	FillList();
}

//-----------------------------------------------------

ImporterConfirmWindow::~ImporterConfirmWindow() {

}

//-----------------------------------------------------

bool ImporterConfirmWindow::QuitRequested()
{
	NukeList(thelist);
	thelist = NULL;
	owner->PostMessage( new BMessage(HAILO_CLOSED_CONF) );
	return(true);
}

//-----------------------------------------------------

void ImporterConfirmWindow::MessageReceived(BMessage* message)
{
	switch(message->what)
	{
		case B_OK:
			Save();
			PostMessage( new BMessage(B_QUIT_REQUESTED) );
			break;

		default:
			BWindow::MessageReceived(message);
	}
}

//-----------------------------------------------------

// does the actual importing
void ImporterConfirmWindow::Save()
{
	BString igroup;
	person* temp;
	group* iter = thelist;
	while( iter != NULL )
	{
		igroup = BString(iter->name);
		users->AddGroup( igroup );
		temp = iter->scrnname;
		while( temp != NULL )
		{
			users->AddBuddy( User(temp->name), igroup, false );
			temp = temp->next;
		}
		iter = iter->next;
	}
	NukeList( thelist );
	thelist = NULL;
}

//-----------------------------------------------------

void ImporterConfirmWindow::FillList() {

	BString toAdd;
	bool first = true;
	group* thebackup;

	// get the actual list
	if( thelist ) {
		NukeList(thelist);
		thelist = NULL;
	}
	ImportList( ref, thelist, type );
	thebackup = thelist;

	person* temp;
	while (thelist!=NULL)
	{
		if( !first )
			toAdd.Append( "\n\n" );
		else
			first = false;

		toAdd.Append( "[" );
		toAdd.Append( thelist->name );
		toAdd.Append( "]" );

		temp = thelist->scrnname;
		if( temp == NULL ) {
			toAdd.Append( "\n    (" );
			toAdd.Append(B_TRANSLATE("empty"));
			toAdd.Append( ")" );
		}
		while (temp!=NULL)
		{
			toAdd.Append( "\n    " );
			toAdd.Append( temp->name );
			temp = temp->next;
		}
		thelist = thelist->next;
	}
	genView->textview->SetText( toAdd.String() );
	thelist = thebackup;
}

//-----------------------------------------------------

// the cancel function
void ImporterConfirmWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// if it's a cancel key, post a B_CANCEL message
	if( msg->what == B_KEY_DOWN )
		if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ESCAPE ) {
			PostMessage( new BMessage(B_QUIT_REQUESTED) );
			return;
		}

	// our work here is done... dispatch normally
	BWindow::DispatchMessage( msg, handler );
}

//=====================================================

ImporterConfirmView::ImporterConfirmView()
		   : BView("generic_input_view", B_WILL_DRAW)
{
	BStringView* tempSV;
	BButton* importButton;
	BButton* closeButton;
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);

	tempSV = new BStringView("", B_TRANSLATE("These screen names will be imported:"));
	tempSV->SetFontSize(be_bold_font->Size() * 0.917);
	tempSV->SetFont(be_bold_font);


	// make the new textview
	textview = new BTextView(BRect(0, 0, 1, 300), "text_view", BRect(0, 0, 1, 300), B_FOLLOW_ALL, B_WILL_DRAW | B_NAVIGABLE | B_NAVIGABLE_JUMP);
	textview->SetExplicitMinSize(BSize(250 * be_plain_font->Size()/12, 100 * be_plain_font->Size()/12));

	// set attributes
	textview->MakeEditable( false );
	BFont chatFont;
	rgb_color chatColor = ui_color(B_DOCUMENT_TEXT_COLOR);
	chatFont.SetSize(be_plain_font->Size() * 0.917);
	textview->SetFontAndColor(&chatFont, B_FONT_ALL, &chatColor);

	closeButton = new BButton("", B_TRANSLATE("Close"), new BMessage(B_QUIT_REQUESTED));

	importButton = new BButton("", B_TRANSLATE("Import"), new BMessage(M_OK));
	importButton->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(tempSV)
		.Add(new BScrollView("text_scroll_view", textview, B_FOLLOW_NONE, 0, false, true, B_PLAIN_BORDER))
		.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
			.AddGlue()
			.Add(importButton)
			.Add(closeButton)
		.End();
}

//=====================================================
