#include <Application.h>
#include <Box.h>
#include <Button.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include "StringView.h"
#include "CustomAwayMsgEditor.h"
#include "RichEditor.h"
#include "FancyView.h"
#include "Linkify.h"
#include "HTMLStuff.h"
#include "MiscStuff.h"
#include "Globals.h"
#include "constants.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "CustomAwayMsgEditor"

//=====================================================

CustomAwayMsgWindow::CustomAwayMsgWindow( BRect frame )
	 				: SingleWindowBase(SW_CUSTOM_AWAY_EDITOR, frame, "Custom Away Message",
					  B_TITLED_WINDOW, B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	// make the stringview
	insLabel = new BStringView("", "Enter your away message:" );
	insLabel->SetFont(be_bold_font);
	insLabel->SetFontSize(be_bold_font->Size() * 0.917);

	// make the new textview
	textview = new HTMLView(true, BRect(0, 0, 1, 300), "text_view", BRect(0, 0, 1, 300), B_FOLLOW_ALL, B_WILL_DRAW | B_NAVIGABLE | B_NAVIGABLE_JUMP);
	textview->SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	textview->SetExplicitMinSize(BSize(250 * be_plain_font->Size()/12, 100 * be_plain_font->Size()/12));

	// set attributes
	textview->MakeEditable( true );
	//textview->SetStylable( false );
	textview->SetStylable( true );
	textview->SetMaxBytes( 768 );
	BFont chatFont;
	rgb_color chatColor = ui_color(B_DOCUMENT_TEXT_COLOR);
	textview->SetFontAndColor(&chatFont, B_FONT_ALL, &chatColor);
	textview->SelectAll();

	toolbar = RichEditor::InitToolbar(this, textview);

	// make the new button
	btnSave = new BButton("Save", "Save", new BMessage(M_OK), B_NAVIGABLE | B_NAVIGABLE_JUMP | B_WILL_DRAW);
	btnSave->MakeDefault(true);
	btnCancel = new BButton("Cancel", "Cancel", new BMessage(B_CANCEL), B_NAVIGABLE | B_NAVIGABLE_JUMP | B_WILL_DRAW);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(insLabel)
		.Add(toolbar)
		.Add(new BScrollView("text_scroll_view", textview, B_FOLLOW_NONE, 0, false, true))
		.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
			.SetInsets(0, B_USE_HALF_ITEM_INSETS, 0, 0)
			.AddGlue()
			.Add(btnSave)
			.Add(btnCancel)
		.End();

	miFamily = new BPopUpMenu("Font Family", false, false);
	miSize = new BPopUpMenu("Font Size", false, false);
	RichEditor::InitPopUpMenus(miFamily, miSize, textview);

	// load the custom message
	BString customMessage = prefs->CustomAwayMessage();
	if(customMessage.Length()) {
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
		parse.Parse(const_cast<char*>(customMessage.String()));
		styles = parse.Styles();
		if(styles.bgColor.R() != 255 || styles.bgColor.G() != 255 || styles.bgColor.B() != 255)
			textview->SetViewColor(styles.bgColor.R(), styles.bgColor.G(), styles.bgColor.B());
		textview->Invalidate();
		parseview->AddStyledText(parse.ParsedString(), styles);
		styles.Clear();
		parseview->AddStatement();

		// Now get the formatted text out of the temporary FancyTextView into the editor HTMLView.
		textview->SetText(parseview->Text(), parseview->RunArray(0, parseview->TextLength()));
	}
	textview->MakeFocus(true);

	// prefs
	enterIsNewline = prefs->ReadBool( "EnterInsertsNewline", false );
	tabIsTab = prefs->ReadBool( "TabIsTab", false );

	// language stuff
	RefreshLangStrings();
}

//-----------------------------------------------------

CustomAwayMsgWindow::~CustomAwayMsgWindow() {

}

//-----------------------------------------------------

bool CustomAwayMsgWindow::QuitRequested()
{
	BMessage* clsMessage = new BMessage(HAILO_SINGLE_WINDOW_CLOSED);
	clsMessage->AddInt32( "wtype", SW_CUSTOM_AWAY_EDITOR );
	PostAppMessage( clsMessage );
	return(true);
}

//-----------------------------------------------------

void CustomAwayMsgWindow::MessageReceived(BMessage* message)
{
	switch(message->what)
	{
		case B_OK:
			if( !Save() )
				break;

		case B_CANCEL:
			PostMessage( new BMessage(B_QUIT_REQUESTED) );
			break;

		case HAILO_RELOAD_PREF_SETTINGS:
			enterIsNewline = prefs->ReadBool( "EnterInsertsNewline", false );
			tabIsTab = prefs->ReadBool( "TabIsTab", false );
			break;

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

void CustomAwayMsgWindow::RefreshLangStrings() {

	// do the title first
	SetTitle(B_TRANSLATE("Custom Away Message"));

	// now do the label thingy
	insLabel->SetText(B_TRANSLATE("Enter your away message:"));

	// next, the buttons
	btnSave->SetLabel(B_TRANSLATE("Save"));
	btnCancel->SetLabel(B_TRANSLATE("Cancel"));

	RichEditor::Localize(toolbar, miSize);
}

//-----------------------------------------------------

bool CustomAwayMsgWindow::Save() {

	BString saveWhat = textview->GetFormattedMessage();

	// check to see if there is any text
	if(!saveWhat.Length()) {
		windows->ShowMessage(B_TRANSLATE("Please enter a message!"));
		return false;
	}

	// set the away message
	Linkify(saveWhat);
	client->SetAwayMode(AM_CUSTOM_MESSAGE, saveWhat);
	return true;
}

//-----------------------------------------------------

// the cancel function
void CustomAwayMsgWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// the enter key does a bunch of stuff, depending on prefs...
	if( msg->what == B_KEY_DOWN ) {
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
