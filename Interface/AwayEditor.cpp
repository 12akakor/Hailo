#include <Application.h>
#include <Box.h>
#include <Button.h>
#include <StringView.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include "AwayEditor.h"
#include "Globals.h"
#include "RichEditor.h"
#include "FancyView.h"
#include "Linkify.h"
#include "HTMLStuff.h"
#include "MiscStuff.h"
#include "Say.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "AwayEditor"

#define LangWithSuffix(x,y) BString(BString(B_TRANSLATE(x)).Append(BString(y))).String()

const uint32 AWAY_NEW = 'anEw';
const uint32 AWAY_DELETE = 'adEl';
const uint32 AWAY_SAVE = 'asAv';
const uint32 AWAY_SELECTED = 'asEl';
const uint32 AWAY_CHANGED = 'acHg';

//=====================================================

AwayEditorWindow::AwayEditorWindow( BRect frame )
	 				: SingleWindowBase(SW_AWAY_EDITOR, frame, "Away Message Editor",
					  B_TITLED_WINDOW, B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	// make the stringview
	messagesLabel = new BStringView("", "Messages");
	messagesLabel->SetFont(be_bold_font);
	messagesLabel->SetFontSize(be_bold_font->Size() * 0.917);

	// make the new listview
	listview = new BListView(BRect(0, 0, 1, 200), "list_view", B_SINGLE_SELECTION_LIST, B_FOLLOW_ALL_SIDES);
	listview->SetSelectionMessage( new BMessage(AWAY_SELECTED));
	listview->SetFontSize(be_plain_font->Size() * 0.917);
	listview->SetExplicitMinSize(BSize(100 * be_plain_font->Size()/12, B_SIZE_UNSET));

	// put in the groupbox
	messageBox = new BBox("message_box");
	messageBox->SetLabel("Message Info");
	messageBox->SetFontSize(be_bold_font->Size() * 0.917);

	// make the messageName text control
	messageName = new BTextControl("", "Name:", "", NULL );
	messageName->SetFontSize(be_plain_font->Size() * 0.917);
	messageName->SetModificationMessage( new BMessage(AWAY_CHANGED) );
	messageName->TextView()->SetMaxBytes(30);
	messageBox->AddChild( messageName );

	// make the new textview
	textview = new AwayTextView(BRect(0, 0, 1, 300), "text_view", BRect(0, 0, 1, 300), B_FOLLOW_ALL_SIDES, B_WILL_DRAW | B_NAVIGABLE | B_NAVIGABLE_JUMP);
	textview->SetExplicitMinSize(BSize(B_SIZE_UNSET, 100 * be_plain_font->Size()/12));

	// set attributes
	textview->MakeEditable( true );
	textview->SetStylable( true );
	textview->SetMaxBytes( 768 );
	textview->SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	BFont chatFont;
	rgb_color chatColor = ui_color(B_DOCUMENT_TEXT_COLOR);
	textview->SetFontAndColor(&chatFont, B_FONT_ALL, &chatColor);

	toolbar = RichEditor::InitToolbar(this, textview);

	// make the new buttons
	btnNew = new BButton("New", "New", new BMessage(AWAY_NEW), B_NAVIGABLE | B_NAVIGABLE_JUMP | B_WILL_DRAW);
	btnSave = new BButton("Save", "Save", new BMessage(AWAY_SAVE), B_NAVIGABLE | B_NAVIGABLE_JUMP | B_WILL_DRAW);
	btnDelete = new BButton("Delete", "Delete", new BMessage(AWAY_DELETE), B_NAVIGABLE | B_NAVIGABLE_JUMP | B_WILL_DRAW);

	BLayoutBuilder::Group<>(messageBox, B_VERTICAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS, B_USE_CORNER_INSETS, B_USE_HALF_ITEM_INSETS, B_USE_HALF_ITEM_INSETS)
		.Add(toolbar)
		.Add(scroll = new BScrollView("text_scroll_view", textview, B_FOLLOW_NONE, 0, false, true, B_PLAIN_BORDER))
		.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
			.Add(btnNew)
			.AddGlue()
			.Add(btnSave)
			.Add(btnDelete)
		.End();

	BLayoutBuilder::Group<>(this, B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.AddGroup(B_VERTICAL, B_USE_HALF_ITEM_SPACING)
			.Add(messagesLabel)
			.Add(scroll2 = new BScrollView("list_scroll_view", listview, B_FOLLOW_NONE, 0, false, true))
		.End()
		.Add(messageBox);

	miFamily = new BPopUpMenu("Font Family", false, false);
	miSize = new BPopUpMenu("Font Size", false, false);
	RichEditor::InitPopUpMenus(miFamily, miSize, textview);

	BuildList();
	
	// vars
	hasSelection = false;
	EnableMessageStuff(false);
	
	// prefs
	enterIsNewline = prefs->ReadBool( "EnterInsertsNewline", false );
	tabIsTab = prefs->ReadBool( "TabIsTab", false );	
	
	// load all the right language stuff
	RefreshLangStrings();
}

//-----------------------------------------------------

AwayEditorWindow::~AwayEditorWindow() {

}

//-----------------------------------------------------

bool AwayEditorWindow::QuitRequested()
{
	if( !CheckMessage() )
		return false;

	BMessage* clsMessage = new BMessage(HAILO_SINGLE_WINDOW_CLOSED);
	clsMessage->AddInt32( "wtype", SW_AWAY_EDITOR );
	PostAppMessage( clsMessage );
	
	return(true);
}

//-----------------------------------------------------

void AwayEditorWindow::MessageReceived(BMessage* message)
{
	switch(message->what)
	{
	
		case AWAY_NEW:
			NewMessage();
			break;
			
		case AWAY_SAVE:
			SaveMessage();
			break;
			
		case AWAY_DELETE:
			DeleteMessage();
			break;
			
		case AWAY_CHANGED:
			isDirty = true;
			break;

		case HAILO_RELOAD_PREF_SETTINGS:
			enterIsNewline = prefs->ReadBool( "EnterInsertsNewline", false );
			tabIsTab = prefs->ReadBool( "TabIsTab", false );
			break;

		case AWAY_SELECTED: {
			AwayItem* item = (AwayItem*)listview->ItemAt( listview->CurrentSelection() );
			if( !item || !CheckMessage() ) {
				EnableMessageStuff(false);
				return;
			}
			LoadMessage( item->GetName() );
			break;
		}
		
		case HAILO_REFRESH_LANG_STRINGS:
			RefreshLangStrings();
			break;

		case RICHEDITOR_FONT_FAMILY_POPUP:
			miFamily->Go(toolbar->ConvertToScreen(toolbar->ChildAt(5)->Frame().LeftBottom()), true);
			break;

		case RICHEDITOR_FONT_SIZE_POPUP:
			miSize->Go(toolbar->ConvertToScreen(toolbar->ChildAt(6)->Frame().LeftBottom()), true);
			break;

		default:
			if (!RichEditor::MessageReceived(textview, message))
				BWindow::MessageReceived(message);
			break;
	}
}

//-----------------------------------------------------

// check and see if the message needs saving, and whether to ditch it or not
bool AwayEditorWindow::CheckMessage() {

	if( !hasSelection )
		return true;

	BAlert* alert;
	if( isDirty || textview->IsDirty() ) {
	
		alert = new BAlert("", B_TRANSLATE("You have changed the name or the contents of this message. Do you want to save it or ignore the changes that you made?"), B_TRANSLATE("Cancel"),
							   B_TRANSLATE("Ignore"), B_TRANSLATE("Save"),
							   B_WIDTH_AS_USUAL, B_OFFSET_SPACING, B_WARNING_ALERT);
		alert->SetShortcut( 0, B_ESCAPE );
		int32 index = alert->Go();

		if( index == 2 ) {
			if( SaveMessage() )
				return true;
			else return false;
		}
			
		if( index == 1 ) {
			if( currentMsg == BString(B_TRANSLATE("[new message]")) )
				DeleteMessage();
		}
		
		if( index == 0 ) {
			Revert();
			return false;
		}
	}
	return true;
}

//-----------------------------------------------------

void AwayEditorWindow::Revert() {
	listview->SetSelectionMessage( NULL );
	listview->Select( prefs->FindAwayMessage(currentMsg) );
	listview->SetSelectionMessage( new BMessage(AWAY_SELECTED) );
}

//-----------------------------------------------------

void AwayEditorWindow::NewMessage() {

	if( !CheckMessage() )
		return;
	
	currentMsg = BString(B_TRANSLATE("[new message]"));
	prefs->SetAwayMessage( currentMsg, "", "" );
	
	EnableMessageStuff( true );
	messageName->SetText("");
	textview->SetText("");

	// Reset to default font style.
	textview->SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	BFont chatFont;
	rgb_color chatColor = ui_color(B_DOCUMENT_TEXT_COLOR);
	textview->SetFontAndColor(&chatFont, B_FONT_ALL, &chatColor);

	messageName->MakeFocus(true);
	listview->AddItem( new AwayItem(currentMsg) );
	listview->SetSelectionMessage( NULL );
	listview->Select( prefs->FindAwayMessage(currentMsg) );
	listview->SetSelectionMessage( new BMessage(AWAY_SELECTED) );
	textview->MakeDirty(false);
	isDirty = false;
	hasSelection = true;
}

//-----------------------------------------------------

bool AwayEditorWindow::SaveMessage() {

	if( client->AwayMode() == AM_STANDARD_MESSAGE ) {
		if( client->CurrentAwayMessageName() == currentMsg ) {
			windows->ShowMessage(B_TRANSLATE("That away message is currently in use."), B_INFO_ALERT);
			return false;
		}
	}

	BString text = messageName->Text();
	if( text == BString(B_TRANSLATE("[new message]")) || text == BString("") ) {
		windows->ShowMessage(B_TRANSLATE("Please give this message a name."), B_WARNING_ALERT);
		Revert();
		messageName->MakeFocus(true);
		return false;
	}

	if( (text != currentMsg) && (prefs->FindAwayMessage(text) != -1) ) {
		windows->ShowMessage(B_TRANSLATE("A message with that name already exists! Please give this message a unique name."), B_WARNING_ALERT);
		Revert();
		messageName->MakeFocus(true);
		return false;	
	}

	int32 selected = listview->CurrentSelection();
	BString message = textview->GetFormattedMessage();
	Linkify(message);
	prefs->SetAwayMessage(messageName->Text(), currentMsg, message);
	BuildList();
	
	isDirty = false;
	textview->MakeDirty(false);
	listview->Select( selected );
	PostAppMessage( new BMessage(HAILO_LOAD_AWAY_MENU) );
	return true;
}

//-----------------------------------------------------

void AwayEditorWindow::LoadMessage( BString name ) {
		
	BString message;
	if( !(prefs->GetAwayMessage(name, message)) )
		return;

	// Parse the HTML formatting of the message
	HTMLParser parse;
	styleList styles;
	FancyTextView* parseview = new FancyTextView(BRect(0, 0, 1, 300), "parse_view", BRect(0, 0, 1, 300), B_FOLLOW_ALL);

	// Set the parseview's base font and attributes
	BFont chatFont;
	rgb_color chatColor = ui_color(B_DOCUMENT_TEXT_COLOR);
	parseview->SetBaseFontAndColor(chatFont, chatColor);
	parseview->SetStylable(true);

	parseview->SetText("");
	parseview->ClearInsertStuff();
	parseview->ResetFontToBase();
	parse.Parse(const_cast<char*>(message.String()));
	styles = parse.Styles();
	if(styles.bgColor.R() != 255 || styles.bgColor.G() != 255 || styles.bgColor.B() != 255)
		textview->SetViewColor(styles.bgColor.R(), styles.bgColor.G(), styles.bgColor.B());
	textview->Invalidate();
	parseview->AddStyledText(parse.ParsedString(), styles);
	styles.Clear();
	parseview->AddStatement();

	// set the textviews and stuff
	messageName->SetModificationMessage( NULL );
	messageName->SetText( name.String() );
	messageName->SetModificationMessage( new BMessage(AWAY_CHANGED) );
	// Now get the formatted text out of the temporary FancyTextView into the editor HTMLView.
	textview->SetText(parseview->Text(), parseview->RunArray(0, parseview->TextLength()));
	EnableMessageStuff( true );
	hasSelection = true;
	currentMsg = name;
}

//-----------------------------------------------------

void AwayEditorWindow::EnableMessageStuff( bool enabled ) {

	if( enabled ) {
		btnSave->SetEnabled( true );
		btnDelete->SetEnabled( true );
		messageName->SetEnabled( true );
		textview->MakeEditable( true );
		textview->SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
		textview->Invalidate();
	} else {
		btnSave->SetEnabled( false );
		btnDelete->SetEnabled( false );
		messageName->SetEnabled( false );
		textview->MakeEditable( false );
		if(textview->ViewColor().IsLight())
			textview->SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR, B_DARKEN_1_TINT);
		else
			textview->SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR, 0.8);
		textview->Invalidate();
		textview->SetText( "" );
		messageName->SetModificationMessage(NULL);
		messageName->SetText( "" );
		messageName->SetModificationMessage(new BMessage(AWAY_CHANGED));
		textview->MakeFocus(false);
		messageName->MakeFocus(false);
	}
	isDirty = false;
}

//-----------------------------------------------------

void AwayEditorWindow::RefreshLangStrings() {

	// do the title first
	SetTitle(B_TRANSLATE("Edit Away Messages"));
	
	// set the labels on the controls
	messagesLabel->SetText(B_TRANSLATE("Messages"));
	messageName->SetLabel(LangWithSuffix("Name", ":"));
	messageBox->SetLabel(B_TRANSLATE("Message Info"));
	
	// ... and the buttons
	btnNew->SetLabel(B_TRANSLATE("New"));
	btnSave->SetLabel(B_TRANSLATE("Save"));
	btnDelete->SetLabel(B_TRANSLATE("Remove"));

	RichEditor::Localize(toolbar, miSize);
}

//-----------------------------------------------------

// the cancel function
void AwayEditorWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// the enter key does a bunch of stuff, depending on prefs...
	if( msg->what == B_KEY_DOWN && msg->HasString("bytes") ) {
		if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ENTER && textview->IsFocus() ) {

			uint32 mods = modifiers();

			// shift-enter... depends on pref
			if( mods & B_SHIFT_KEY ) {
				if( !enterIsNewline ) {
					textview->Insert("\n");
					textview->ScrollToSelection();
					return;
				}
			}

			// plain old enter... depends on pref
			else {
				if( enterIsNewline ) {
					textview->Insert("\n");
					textview->ScrollToSelection();
					return;
				}
			}
		}
		
		// handle the almighty tab key
		else if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_TAB && textview->IsFocus() ) {

			uint32 mods = modifiers();

			if( !tabIsTab ) {
				if( !(mods&B_COMMAND_KEY || mods&B_CONTROL_KEY || mods&B_MENU_KEY || mods&B_SHIFT_KEY) )
					msg->ReplaceInt32( "modifiers", mods | B_COMMAND_KEY );
			}
			
			else {
				if( mods & B_SHIFT_KEY )
					msg->ReplaceInt32( "modifiers", (mods | B_COMMAND_KEY) & ~B_SHIFT_KEY );
			}
		}
		
		else if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ESCAPE ) {
			uint32 mods = modifiers();
			if( mods == 0 || mods == 32) {
				PostMessage( new BMessage(B_QUIT_REQUESTED) );
				return;
			}
		}
	}

	// our work here is done... dispatch normally
	BWindow::DispatchMessage( msg, handler );
}

//-----------------------------------------------------

void AwayEditorWindow::BuildList() {

	// clear out the list
	listview->MakeEmpty();
	
	// populate the list
	awayStruct aw;
	bool kg = prefs->GetFirstAwayMessage(aw);
	while( kg ) {
		listview->AddItem( new AwayItem(aw.name) );
		kg = prefs->GetNextAwayMessage(aw);
	}
}

//-----------------------------------------------------

void AwayEditorWindow::DeleteMessage() {

	if( client->AwayMode() == AM_STANDARD_MESSAGE ) {
		if( client->CurrentAwayMessageName() == currentMsg ) {
			windows->ShowMessage(B_TRANSLATE("That away message is currently in use."), B_INFO_ALERT);
			return;
		}
	}

	prefs->RemoveAwayMessage( currentMsg );
	currentMsg = "";
	hasSelection = false;
	isDirty = false;
	textview->MakeDirty(false);
	BuildList();
	EnableMessageStuff(false);
	PostAppMessage( new BMessage(HAILO_LOAD_AWAY_MENU) );
}

//=====================================================

AwayTextView::AwayTextView( BRect frame, const char* name, BRect textRect,
						    uint32 resizingMode, uint32 flags )
						    : HTMLView(true, frame, name, textRect, resizingMode, flags)
{
	isDirty = false;
}

//-----------------------------------------------------

void AwayTextView::InsertText( const char* text, int32 length, int32 offset,
							   const text_run_array *runs )
{
	isDirty = true;
	HTMLView::InsertText(text, length, offset, runs);
}

void AwayTextView::DeleteText(int32 start, int32 finish) {
	isDirty = true;
	HTMLView::DeleteText(start, finish);
}

void AwayTextView::SetFontAndColor(const BFont* font, uint32 mode, const rgb_color* color) {
	isDirty = true;
	HTMLView::SetFontAndColor(font, mode, color);
}

void AwayTextView::SetFontAndColor(int32 start, int32 finish, const BFont* font, uint32 mode, const rgb_color* color) {
	isDirty = true;
	HTMLView::SetFontAndColor(start, finish, font, mode, color);
}

void AwayTextView::SetRunArray(int32 start, int32 finish, const text_run_array* runs) {
	isDirty = true;
	HTMLView::SetRunArray(start, finish, runs);
}

//-----------------------------------------------------

void AwayTextView::MakeDirty( bool dirty ) {
	isDirty = dirty;
}

//-----------------------------------------------------

void AwayTextView::SetText( const char* text ) {
	HTMLView::SetText(text);
	isDirty = false;
}

//-----------------------------------------------------

void AwayTextView::SetText(const char* text, const text_run_array* runs) {
	HTMLView::SetText(text, runs);
	isDirty = false;
}

//=====================================================

AwayItem::AwayItem( BString n ) {
	name = n;
}

//-----------------------------------------------------

BString AwayItem::GetName() {
	return name;
}

//-----------------------------------------------------

void AwayItem::DrawItem( BView *owner, BRect frame, bool complete ) {
	
	// Grab the owner's font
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

	if(IsSelected())
		owner->SetHighUIColor(B_LIST_SELECTED_ITEM_TEXT_COLOR);
	else
		owner->SetHighUIColor(B_LIST_ITEM_TEXT_COLOR);

	// set the font and draw the string
	owner->SetFont( &ownerFont );
	owner->MovePenTo(frame.left + 4, frame.bottom - ownerFont.Size()/4);
	owner->DrawString( name.LockBuffer(35) ); 
	name.UnlockBuffer();
	
	// reset the font and colors
	owner->SetFont( &baseFont );
}

//-----------------------------------------------------

void AwayItem::SetName( BString n ) {
	name = n;
}

//-----------------------------------------------------
