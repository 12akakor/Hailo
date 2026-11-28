#include <Application.h>
#include <Box.h>
#include <Button.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include "StringView.h"
#include "ProfileEditor.h"
#include "RichEditor.h"
#include "FancyView.h"
#include "Linkify.h"
#include "HTMLStuff.h"
#include "MiscStuff.h"
#include "Globals.h"
#include "Say.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "ProfileEditor"

//=====================================================

ProfileEditorWindow::ProfileEditorWindow( BRect frame )
	 				: SingleWindowBase(SW_PROFILE_EDITOR, frame, "Profile Editor",
					  B_TITLED_WINDOW, B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{

	// make the stringview
	label = new BStringView("", "Enter your profile:" );
	label->SetFont(be_bold_font);
	label->SetFontSize(be_bold_font->Size() * 0.917);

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
		.Add(label)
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

	// load the profile
	BString profile = prefs->Profile();
	if(profile.Length()) {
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
		parse.Parse(const_cast<char*>(profile.String()));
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

	// load the lang strings
	RefreshLangStrings();
}

//-----------------------------------------------------

ProfileEditorWindow::~ProfileEditorWindow() {

}

//-----------------------------------------------------

bool ProfileEditorWindow::QuitRequested()
{
	BMessage* clsMessage = new BMessage(HAILO_SINGLE_WINDOW_CLOSED);
	clsMessage->AddInt32( "wtype", SW_PROFILE_EDITOR );
	be_app->PostMessage( clsMessage );
	return(true);
}

//-----------------------------------------------------

void ProfileEditorWindow::MessageReceived(BMessage* message)
{
	switch(message->what)
	{
		case B_OK:
			Save();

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

void ProfileEditorWindow::Save() {

	BString profile = textview->GetFormattedMessage();
	Linkify(profile);
	prefs->SetProfile(profile);
}

//-----------------------------------------------------

// the cancel function
void ProfileEditorWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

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

//-----------------------------------------------------

void ProfileEditorWindow::RefreshLangStrings() {

	// set the window title
	SetTitle(B_TRANSLATE("Edit Your Profile"));

	// set the label
	label->SetText(B_TRANSLATE("Enter your profile:"));

	// relabel and move the buttons
	btnCancel->SetLabel(B_TRANSLATE("Cancel"));
	btnSave->SetLabel(B_TRANSLATE("Save"));

	RichEditor::Localize(toolbar, miSize);
}

//-----------------------------------------------------

