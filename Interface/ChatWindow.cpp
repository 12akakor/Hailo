#include <Application.h>
#include <Message.h>
#include <Roster.h>
#include <Window.h>
#include <MenuBar.h>
#include <Menu.h>
#include <Entry.h>
#include <Alert.h>
//#include <Path.h>
#include <MenuItem.h>
#include <Box.h>
#include <FilePanel.h>
#include <ScrollView.h>
#include <TextView.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <SupportKit.h>
#include <ctype.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include <ControlLook.h>
#include "Globals.h"
#include "constants.h"
#include "MiscStuff.h"
#include "ChatWindow.h"
#include "RichEditor.h"
#include "HTMLStuff.h"
#include "Globals.h"
#include "Linkify.h"
#include "Say.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "ChatWindow"

#define LangWithSuffix(x,y) BString(BString(B_TRANSLATE(x)).Append(BString(y))).String()

ChatWindow::ChatWindow( User userName, BRect frame, float div )
			: LessAnnoyingWindow(frame, userName.UserString(), B_DOCUMENT_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL, B_AUTO_UPDATE_SIZE_LIMITS)
{
	uint32 enc;

	otherName = userName;
	popupOnReceive = false;
	showFontColorSizes = false;
	hasNewMessage = false;
	prefixNewMessages = false;
	enterIsNewline = false;
	tabIsTab = false;
	didAutoRespond = false;
	doIRCMeThing = true;
	firstWasMe = false;
	canWarn = false;
	windowEnabled = true;
	showTimestamps = false;
	wLevel = 0;
	divider = div;
	userEventStatus = ES_NOT_A_BUDDY;

	// colors
	kThis.red = 255;
	kThis.green = kThis.blue = 0;
	kThat.blue = 255;
	kThat.green = kThat.red = 0;
	kAction.red = 0x9D;
	kAction.green = 0x07;
	kAction.blue = 0xF8;
	kEvent.red = 0;
	kEvent.green = 0x4D;
	kEvent.blue = 0x4A;

	// preparatory stuff
	_InitWindow();
	srand(unsigned(time(NULL)));
	LoadPrefs();

	// Get the screen name for this client
	myName = client->GetUser();

	// set the encoding for this thing
	enc = users->GetBuddyEncoding(otherName);
	SetEncoding( enc );

	// get their initial status if they're on the buddylist
	if( users->IsABuddy(userName) )
		DoBuddyEvent( true );

	// Tell the main app that the window has been opened
	BMessage* sendMessage = new BMessage( HAILO_IM_WINDOW_OPENED );
	sendMessage->AddInt32( "wtype", (int32)USER_MESSAGE_TYPE );
	sendMessage->AddString( "userid", otherName.UserString() );
	sendMessage->AddPointer( "new_window", this );
	PostAppMessage( sendMessage );
}

//-----------------------------------------------------

// Initialize the window.
void ChatWindow::_InitWindow(void) {

	BMenuItem* tempItem;

	// Add the menu bar
	menubar = new BMenuBar("menu_bar");

	// add the "last message" view
	lastView = new PointerStringView("lastmsg", B_TRANSLATE("(no messages)"), B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE);
	// FIXME: Background color seems wrong...
	lastView->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	lastView->SetViewColor( 125, 125, 125 );
	lastView->SetLowColor( 125, 125, 125 );
	//lastView->SetFont( be_bold_font );
	lastView->SetFontSize(be_plain_font->Size() * 0.833);
	lastView->SetHighColor( 255, 255, 255 );
	lastView->SetAlignment( B_ALIGN_RIGHT );

	// Add the text (conversation) BHTMLView
	textview = new FancyTextView(BRect(0, 0, 1, 100), "text_view", BRect(0, 0, 1, 100), B_FOLLOW_ALL, B_PULSE_NEEDED | B_WILL_DRAW | B_NAVIGABLE_JUMP);
	textview->SetDoesUndo(true);

	// Add the message editing BHTMLView
	editview = new HTMLView(true, BRect(0, 0, 1, 100), "edit_view", BRect(0, 0, 1, 100), B_FOLLOW_ALL_SIDES, B_WILL_DRAW | B_PULSE_NEEDED | B_NAVIGABLE);
	editview->SetDoesUndo(true);
	editview->SetMaxBytes( 1024 );
	editview->ResetFontToBase();
	editview->MakeFocus(true);

	// Add the bottom view
	btView = new BottomView();

	// add the name view
	otherNameView = new NameStatusView();
	otherNameView->SetExplicitSize(BSize(B_SIZE_UNSET, be_control_look->GetScrollBarWidth(B_HORIZONTAL)-1));
	otherNameView->SetExplicitMinSize(BSize(0, B_SIZE_UNSET));
	otherNameView->SetName( otherName );
	otherNameView->SetWarningLevel( client->WarningLevel() );
	if( client->AwayMode() != AM_NOT_AWAY )
		otherNameView->SetAway( true );

	toolbar = RichEditor::InitToolbar(this, editview);

	// Create the layout
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(menubar)
		.Add(lastView)
		.AddSplit(B_VERTICAL, 0)
			.Add(textscrollview = new BScrollView("text_scroll_view", textview, B_FOLLOW_LEFT_RIGHT, 0, false, true, B_NO_BORDER), divider)
			.AddGroup(B_VERTICAL, 1-divider)
				.Add(toolbar)
				.Add(editscrollview = new BScrollView("edit_scroll_view", editview, B_FOLLOW_LEFT_RIGHT, 0, false, true, B_NO_BORDER))
				.End()
			.SetCollapsible(false)
			.End()
		.Add(btView)
		.Add(otherNameView);

	// Add the Window menu to the menubar
	windowMenu = new BMenu( "Window" );
	BMenu* workspaceView = new BMenu( "Show this window" );
	workspaceView->SetRadioMode( true );
	BMenuItem* miThisWorkspace = new BMenuItem("Only in This Workspace", new BMessage(CHATWINDOW_SHOW_IN_THIS_WORKSPACE));
	workspaceView->AddItem( miThisWorkspace );
	workspaceView->AddItem( miAllWorkspaces = new BMenuItem("In All Workspaces", new BMessage(CHATWINDOW_SHOW_IN_ALL_WORKSPACES)) );
	windowMenu->AddItem(workspaceView);
	windowMenu->AddItem(miPopupOnReceive = new BMenuItem("Popup on Message Receive", new BMessage(CHATWINDOW_POPUP_ON_RECEIVE), 'P'));
	windowMenu->AddItem(miShowTimestamps = new BMenuItem("Show Timestamps", new BMessage(CHATWINDOW_SHOW_TIMESTAMPS), 'T'));
	windowMenu->AddItem(miShowFontColorSizes = new BMenuItem("Show Font Colors and Sizes", new BMessage(CHATWINDOW_SHOW_FONT_COLORS_SIZES)));
	windowMenu->AddItem(miEnableLinks = new BMenuItem("Enable web/email links", new BMessage(CHATWINDOW_ENABLE_LINKS)));
	windowMenu->AddSeparatorItem();
	windowMenu->AddItem(miSaveTranscript = new BMenuItem("Save Chat Transcript" B_UTF8_ELLIPSIS, new BMessage(CHATWINDOW_SAVE_TRANSCRIPT), 'S'));
	windowMenu->AddSeparatorItem();
	windowMenu->AddItem(new BMenuItem("Previous Chat Window", new BMessage(HAILO_PREV_CHAT_WINDOW), ','));
	windowMenu->AddItem(new BMenuItem("Next Chat Window", new BMessage(HAILO_NEXT_CHAT_WINDOW), '.'));
	windowMenu->AddItem(tempItem=new BMenuItem("Jump to Buddy List", new BMessage(HAILO_JUMP_TO_BUDDYLIST), '/'));
	tempItem->SetTarget(HailoAppSig().String());
	windowMenu->AddSeparatorItem();
	windowMenu->AddItem(new BMenuItem("Close", new BMessage(MENU_FILE_CLOSE), 'W'));
	menubar->AddItem(windowMenu);

	// Add the Edit menu to the menu bar
	editMenu = new BMenu("Edit");
	editMenu->AddItem(miUndo=new BMenuItem("Undo", new BMessage(B_UNDO), 'Z'));
	miUndo->SetTarget(editview);
	editMenu->AddSeparatorItem();
	editMenu->AddItem(miCut=new BMenuItem("Cut", new BMessage(B_CUT), 'X'));
	miCut->SetTarget(editview);
	editMenu->AddItem(miCopy=new BMenuItem("Copy", new BMessage(B_COPY), 'C'));
	miCopy->SetTarget(editview);
	editMenu->AddItem(miPaste=new BMenuItem("Paste", new BMessage(B_PASTE), 'V'));
	miPaste->SetTarget(editview);
	editMenu->AddSeparatorItem();
	editMenu->AddItem(miSelectAll=new BMenuItem("Select All", new BMessage(B_SELECT_ALL), 'A'));
	miSelectAll->SetTarget(editview);
	menubar->AddItem(editMenu);

	// Add the <ScreenName> menu to the menubar
	BMenuItem* buddyItem;
	nameMenu = new BMenu( otherName.UserString() );
	nameMenu->AddItem(buddyItem = new BMenuItem("Add to Buddy List" B_UTF8_ELLIPSIS,
							  new BMessage(HAILO_ADD_BUDDY), 'L' ));
	nameMenu->AddItem(buddyItem = new BMenuItem("Get Info" B_UTF8_ELLIPSIS,
							  new BMessage(HAILO_GET_USER_INFO), 'G' ));
	nameMenu->AddSeparatorItem();
	nameMenu->AddItem(warnItem = new BMenuItem("Warn" B_UTF8_ELLIPSIS, new BMessage(HAILO_WARN_SOMEONE) ));
	nameMenu->AddItem(blockItem = new BMenuItem("Block/Unblock" B_UTF8_ELLIPSIS, new BMessage(HAILO_SET_USER_BLOCKINESS) ));

	nameMenu->AddSeparatorItem();
	BMenu* useEncoding = new BMenu( "Use Encoding" );
	useEncoding->SetRadioMode( true );
	BMessage* encMsg = new BMessage(HAILO_CHANGE_ENCODING);
	encMsg->AddInt32( "encoding", (int32)B_ISO2_CONVERSION );
	useEncoding->AddItem(e1 = new BMenuItem("Central European (ISO 8859-2)", encMsg) );
	encMsg = new BMessage(HAILO_CHANGE_ENCODING);
	encMsg->AddInt32( "encoding", (int32)B_ISO5_CONVERSION );
	useEncoding->AddItem(e2 = new BMenuItem("Cyrillic (ISO 8859-5)", encMsg) );
	encMsg = new BMessage(HAILO_CHANGE_ENCODING);
	encMsg->AddInt32( "encoding", (int32)B_KOI8R_CONVERSION );
	useEncoding->AddItem(e3 = new BMenuItem("Cyrillic (KOI8-R)", encMsg) );
	encMsg = new BMessage(HAILO_CHANGE_ENCODING);
	encMsg->AddInt32( "encoding", (int32)B_MS_DOS_866_CONVERSION );
	useEncoding->AddItem(e4 = new BMenuItem("Cyrillic (MS-DOS 866)", encMsg) );
	encMsg = new BMessage(HAILO_CHANGE_ENCODING);
	encMsg->AddInt32( "encoding", (int32)B_MS_WINDOWS_1251_CONVERSION );
	useEncoding->AddItem(e5 = new BMenuItem("Cyrillic (Windows 1251)", encMsg) );
	encMsg = new BMessage(HAILO_CHANGE_ENCODING);
	encMsg->AddInt32( "encoding", (int32)B_ISO7_CONVERSION );
	useEncoding->AddItem(e6 = new BMenuItem("Greek (ISO 8859-7)", encMsg) );
	encMsg = new BMessage(HAILO_CHANGE_ENCODING);
	encMsg->AddInt32( "encoding", (int32)B_SJIS_CONVERSION );
	useEncoding->AddItem(e7 = new BMenuItem("Japanese (Shift-JIS)", encMsg) );
	encMsg = new BMessage(HAILO_CHANGE_ENCODING);
	encMsg->AddInt32( "encoding", (int32)B_EUC_CONVERSION );
	useEncoding->AddItem(e8 = new BMenuItem("Japanese (EUC)", encMsg) );
	encMsg = new BMessage(HAILO_CHANGE_ENCODING);
	encMsg->AddInt32( "encoding", (int32)B_UNICODE_CONVERSION );
	useEncoding->AddItem(e9 = new BMenuItem("Unicode", encMsg) );
	encMsg = new BMessage(HAILO_CHANGE_ENCODING);
	encMsg->AddInt32( "encoding", (int32)B_ISO1_CONVERSION );
	useEncoding->AddItem(e10 = new BMenuItem("Western (ISO 8859-1)", encMsg) );
	encMsg = new BMessage(HAILO_CHANGE_ENCODING);
	encMsg->AddInt32( "encoding", (int32)B_MAC_ROMAN_CONVERSION );
	useEncoding->AddItem(e11 = new BMenuItem("Western (Mac Roman)", encMsg) );
	encMsg = new BMessage(HAILO_CHANGE_ENCODING);
	encMsg->AddInt32( "encoding", (int32)B_MS_WINDOWS_CONVERSION );
	useEncoding->AddItem(e12 = new BMenuItem("Western (MS Windows)", encMsg) );
	nameMenu->AddItem( useEncoding );

	menubar->AddItem(nameMenu);

	miFamily = new BPopUpMenu("Font Family", false, false);
	miSize = new BPopUpMenu("Font Size", false, false);
	RichEditor::InitPopUpMenus(miFamily, miSize, editview);

	// load the default prefs settings
	if( prefs->ReadBool( "ChatWindowAllWorkspaces", false ) ) {
		SetAllWorkspaces( true );
		miAllWorkspaces->SetMarked( true );
	} else {
		SetAllWorkspaces( false );
		miThisWorkspace->SetMarked( true );
	}
	if( prefs->ReadBool( "PopupOnMessage", false ) ) {
		popupOnReceive = true;
		miPopupOnReceive->SetMarked( true );
	}
	if( prefs->ReadBool( "ShowTimestamps", false ) ) {
		showTimestamps = true;
		miShowTimestamps->SetMarked( true );
	}
	if( prefs->ReadBool( "ShowFontColorSizes", true ) ) {
		showFontColorSizes = true;
		textview->SetShowFontColorSizes( true );
		miShowFontColorSizes->SetMarked( true );
	} else
		textview->SetShowFontColorSizes( false );
	if( prefs->ReadBool( "ShowLinks", true ) ) {
		linksEnabled = true;
		textview->SetShowLinks( true );
		miEnableLinks->SetMarked( true );
	} else
		textview->SetShowLinks( false );
	prefixNewMessages = prefs->ReadBool( "PrefixNewMessages", false );

	// Set the BTextView attributes
	textview->MakeEditable( false );
	textview->SetStylable( true );
	editview->MakeEditable( true );
	editview->SetStylable( true );

	// get all the right language strings and stuff
	RefreshLangStrings();

	// no warnings yet!
	SetCanWarn( false );

	// disable the send button until something has been typed...
	EnableSendButton();
	firstTextNotify = true;
	lastTyped = "";;
	// just make damned sure...
	net->SetTypingStatus(otherName, 0x0000);
}

//-----------------------------------------------------

void ChatWindow::RefreshLangStrings() {

	// menu items and such
	windowMenu->Superitem()->SetLabel(B_TRANSLATE("Window"));
	windowMenu->SubmenuAt(0)->ItemAt(0)->SetLabel(B_TRANSLATE("Only in This Workspace"));
	windowMenu->SubmenuAt(0)->ItemAt(1)->SetLabel(B_TRANSLATE("In All Workspaces"));
	windowMenu->ItemAt(0)->SetLabel(B_TRANSLATE("Show this window"));
	windowMenu->ItemAt(1)->SetLabel(B_TRANSLATE("Popup on Message Receive"));
	windowMenu->ItemAt(2)->SetLabel(B_TRANSLATE("Show Timestamps"));
	windowMenu->ItemAt(3)->SetLabel(B_TRANSLATE("Show Font Colors and Sizes"));
	windowMenu->ItemAt(4)->SetLabel(B_TRANSLATE("Enable web/email links"));
	windowMenu->ItemAt(6)->SetLabel(LangWithSuffix("Save Chat Transcript", B_UTF8_ELLIPSIS));
	windowMenu->ItemAt(8)->SetLabel(B_TRANSLATE("Jump to Previous Chat Window"));
	windowMenu->ItemAt(9)->SetLabel(B_TRANSLATE("Jump to Next Chat Window"));
	windowMenu->ItemAt(10)->SetLabel(B_TRANSLATE("Jump to Buddy List"));
	windowMenu->ItemAt(12)->SetLabel(B_TRANSLATE("Close"));

	editMenu->Superitem()->SetLabel(B_TRANSLATE("Edit"));
	editMenu->ItemAt(0)->SetLabel(B_TRANSLATE("Undo"));
	editMenu->ItemAt(2)->SetLabel(B_TRANSLATE("Cut"));
	editMenu->ItemAt(3)->SetLabel(B_TRANSLATE("Copy"));
	editMenu->ItemAt(4)->SetLabel(B_TRANSLATE("Paste"));
	editMenu->ItemAt(6)->SetLabel(B_TRANSLATE("Select All"));

	nameMenu->ItemAt(0)->SetLabel(LangWithSuffix("Add to Buddy List", B_UTF8_ELLIPSIS));
	nameMenu->ItemAt(1)->SetLabel(LangWithSuffix("Get Info", B_UTF8_ELLIPSIS));
	nameMenu->ItemAt(3)->SetLabel(LangWithSuffix("Warn", B_UTF8_ELLIPSIS));
	nameMenu->ItemAt(6)->SetLabel(LangWithSuffix("Use Encoding", B_UTF8_ELLIPSIS));

	if( users->IsUserBlocked(otherName) )
		nameMenu->ItemAt(4)->SetLabel(B_TRANSLATE("Unblock"));
	else
		nameMenu->ItemAt(4)->SetLabel(B_TRANSLATE("Block"));

	RichEditor::Localize(toolbar, miSize);

	// relabel and move the buttons
	btView->sendButton->SetLabel(B_TRANSLATE("Send"));
}

//-----------------------------------------------------

void ChatWindow::WarnEm() {

	int32 buttonResult;
	BMessage* msg;

	// ask for permission, then remove the sucker
	BAlert* alert = new BAlert("title", B_TRANSLATE("Would you like to send this user a normal warning or an anonymous warning? (You will be identified as the sender with a normal warning, but anonymous warnings are less severe.)"), B_TRANSLATE("Cancel"),
								B_TRANSLATE("Anonymous"), B_TRANSLATE("Normal"),
								B_WIDTH_AS_USUAL, B_OFFSET_SPACING, B_IDEA_ALERT);
	alert->SetShortcut( 0, B_ESCAPE );
	if( (buttonResult = alert->Go()) ) {

		msg = new BMessage(HAILO_WARN_SOMEONE);
		msg->AddString( "userid", otherName.UserString() );

		if( buttonResult == 1 )
			msg->AddBool( "anonymous", true );
		else
			msg->AddBool( "anonymous", false );

		PostAppMessage( msg );

		// we just warned 'em; can't do it twice in a row
		SetCanWarn( false );
	}
}

//-----------------------------------------------------

void ChatWindow::MessageReceived( BMessage *message ) {

	// Some variables needed for various messages
	BMessage* sendMessage;
	BString textosity;

	switch(message->what) {

		case TEXT_WAS_MODIFIED:
			EnableSendButton();
			lastTyped = editview->Text();
			if ((!firstTextNotify) && (lastTyped.Length() == 0)) {
				net->SetTypingStatus(otherName, 0x0000);
				firstTextNotify = true;
			} else if ((firstTextNotify) && (lastTyped.Length() > 0)) {
				net->SetTypingStatus(otherName, 0x0002);
				firstTextNotify = false;
			}
			break;

		case HAILO_TYPING_STATUS:
			textosity = otherName.Username();
			switch (message->FindInt32("tstat_value")) {
				case 0x0000:
//					textosity << " has finshed typing...";
					break;
				case 0x0001:
					textosity << " " << LangWithSuffix("has paused typing", B_UTF8_ELLIPSIS);
					break;
				case 0x0002:
					textosity << " " << LangWithSuffix("is typing", B_UTF8_ELLIPSIS);
					break;
			}
			otherNameView->SetName(textosity);
//			snooze(30000000);
//			otherNameView->SetName(otherName.Username());
			break;

		case HAILO_TYPE_PULSE:
			if ((lastTyped == editview->Text()) && (!firstTextNotify)) {
				net->SetTypingStatus(otherName, 0x0001);
				firstTextNotify = true;
			}
//			lastTyped = editview->Text();
			break;

		case HAILO_ATTEMPT_SEND_IM:
			net->SetTypingStatus(otherName, 0x0000);
			firstTextNotify = true;
			SendMessage();
			break;

		case HAILO_INCOMING_IM:
			ProcessIncomingIM( message );
			otherNameView->SetName(otherName.Username());
			break;

		case HAILO_RELOAD_PREF_SETTINGS:
			LoadPrefs();
			break;

		case CHATWINDOW_SHOW_IN_THIS_WORKSPACE:
			SetAllWorkspaces( false );
			break;

		case CHATWINDOW_SHOW_IN_ALL_WORKSPACES:
			SetAllWorkspaces( true );
			break;

		case CHATWINDOW_POPUP_ON_RECEIVE:
			miPopupOnReceive->SetMarked( !miPopupOnReceive->IsMarked() );
			popupOnReceive = miPopupOnReceive->IsMarked();
			break;

		case CHATWINDOW_SHOW_FONT_COLORS_SIZES:
			miShowFontColorSizes->SetMarked( !miShowFontColorSizes->IsMarked() );
			showFontColorSizes = miShowFontColorSizes->IsMarked();
			textview->SetShowFontColorSizes( showFontColorSizes );
			RebuildChatContents();
			break;

		case CHATWINDOW_ENABLE_LINKS:
			miEnableLinks->SetMarked( !miEnableLinks->IsMarked() );
			linksEnabled = miEnableLinks->IsMarked();
			textview->SetShowLinks( linksEnabled );
			break;

		case MENU_FILE_CLOSE:
			QuitRequested();
			Close();
			break;

		case CHATWINDOW_SAVE_TRANSCRIPT:
			windows->OpenTranscriptSavePanel( otherName, this );
			break;

		case CHATWINDOW_REAL_SAVE_TRANSCRIPT:
			SaveTranscript( message );
			break;

		case CHATWINDOW_SHOW_TIMESTAMPS:
			miShowTimestamps->SetMarked( !miShowTimestamps->IsMarked() );
			showTimestamps = miShowTimestamps->IsMarked();
			RebuildChatContents();
			break;

		case HAILO_GET_USER_INFO:
			sendMessage = new BMessage(HAILO_OPEN_USER_WINDOW);
			sendMessage->AddString( "userid", otherName.UserString() );
			sendMessage->AddInt32( "wtype", (int32)USER_INFO_TYPE );
			sendMessage->AddPointer( "poswindow", this );
			PostAppMessage( sendMessage );
			break;

		case HAILO_ADD_BUDDY:
			AddPerson(message);
			break;

		case HAILO_NEXT_CHAT_WINDOW:
		case HAILO_PREV_CHAT_WINDOW:
			message->AddString( "userid", otherName.UserString() );
			message->AddInt32( "wtype", (int32)USER_MESSAGE_TYPE );
			PostAppMessage( message );
			break;

		case HAILO_AWAY_STATUS_CHANGED:
			if( client->AwayMode() != AM_NOT_AWAY ) {
				otherNameView->SetAway(true);
				didAutoRespond = false;
				firstWasMe = false;
			} else
				otherNameView->SetAway(false);
			break;

		case RICHEDITOR_FONT_FAMILY_POPUP:
			miFamily->Go(toolbar->ConvertToScreen(toolbar->ChildAt(5)->Frame().LeftBottom()), true);
			break;

		case RICHEDITOR_FONT_SIZE_POPUP:
			miSize->Go(toolbar->ConvertToScreen(toolbar->ChildAt(6)->Frame().LeftBottom()), true);
			break;

		case HAILO_WARN_SOMEONE:
			WarnEm();
			break;

		case HAILO_SET_USER_BLOCKINESS:
			DoBlockStuff(message);
			break;

		case HAILO_BUDDY_STATUS_CHANGE:
		case HAILO_ONCOMING_BUDDY:
			if( message->HasInt32("warninglevel") )
				otherNameView->SetWarningLevel( (unsigned short)message->FindInt32("warninglevel") );
		case HAILO_OFFGOING_BUDDY:
			DoBuddyEvent();
			break;

		case HAILO_LOGIN_STATUS_CHANGED:
			EnableWindow( message->FindBool("loggedin") );
			break;

		case HAILO_CHANGE_ENCODING:
			SetEncoding( (int32)message->FindInt32("encoding") );
			users->SetBuddyEncoding( otherName, useEncoding );
			break;

		case FANCY_OVER_LINK:
			otherNameView->SetTempString( message->FindString("url") );
			break;

		case FANCY_NOT_OVER_LINK:
			otherNameView->SetTempString( "" );
			break;

		case B_QUIT_REQUESTED:
			break;

		case HAILO_REFRESH_LANG_STRINGS:
			RefreshLangStrings();
			break;

		default:
			if (!RichEditor::MessageReceived(editview, message))
				BWindow::MessageReceived(message);
			break;
	}
}

//-----------------------------------------------------

// the cancel function
void ChatWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// the enter key does a bunch of stuff, depending on prefs...
	if( msg->what == B_KEY_DOWN && msg->HasString("bytes") ) {
		if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ENTER &&
			editview->IsFocus() )
		{

			uint32 mods = modifiers();

			// shift-enter... depends on pref
			if( mods & B_SHIFT_KEY ) {
				if( !enterIsNewline ) {
					editview->Insert("\n");
					editview->ScrollToSelection();
					return;
				}

				// we can remove the shift key from the mask, so we don't navigate backwards
				msg->ReplaceInt32( "modifiers", mods & ~B_SHIFT_KEY );
			}

			// plain old enter... depends on pref
			else {
				if( enterIsNewline ) {
					editview->Insert("\n");
					editview->ScrollToSelection();
					return;
				}
			}

			// OK, at this point the enter is meant to press the "send" button.
			// don't let that happen if the send button isn't enabled, because instead
			// it will fall through and insert a line break in the text editor. Normally
			// I suppose this would make sense but in this case it's silly.
			if( !btView->sendButton->IsEnabled() )
				return;
		}

		// handle the almighty tab key
		else if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_TAB &&
				 editview->IsFocus() )
		{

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

		// the escape key, of course
		else if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ESCAPE ) {
			uint32 mods = modifiers();
			if( mods == 0 || (mods == 32 && !menubar->IsFocus())) {
				PostMessage( new BMessage(B_QUIT_REQUESTED) );
				return;
			}
		}
	}

	// our work here is done... dispatch normally
	BWindow::DispatchMessage( msg, handler );
}

//-----------------------------------------------------

bool ChatWindow::QuitRequested()
{
	BMessage* curMsg = CurrentMessage();
	if( !curMsg->HasBool("dontreport") ) {

		// Tell the main app that the window has been closed
		BMessage* sendMessage = new BMessage( HAILO_IM_WINDOW_CLOSED );
		sendMessage->AddInt32( "wtype", (int32)USER_MESSAGE_TYPE );
		sendMessage->AddRect( "frame", Frame() );
		sendMessage->AddFloat( "divider", Divider() );
		sendMessage->AddString( "userid", otherName.UserString() );
		be_app->PostMessage( sendMessage );
	}
	return(true);
}

//-----------------------------------------------------

float ChatWindow::Divider() {
	BSplitView* split = (BSplitView*)ChildAt(2);
	return split->ItemWeight(int(0)) / (split->ItemWeight(int(0))+split->ItemWeight(1));
}

//-----------------------------------------------------

void ChatWindow::SetCanWarn( bool cw ) {

	canWarn = cw;
	warnItem->SetEnabled( canWarn );
}

//-----------------------------------------------------

void ChatWindow::MenusBeginning() {

	// Adjust the Edit menu... if the read-only TextView is selected, Cut, Paste and Undo
	// should be disabled. Also, the targets on Copy/SelectAll need be correct.

	if( textview->IsFocus() ) {
		miSelectAll->SetTarget( textview );
		miCopy->SetTarget( textview );
		miCut->SetEnabled( false );
		miPaste->SetEnabled( false );
		miUndo->SetEnabled( false );
	}

	if( editview->IsFocus() ) {
		miSelectAll->SetTarget( editview );
		miCopy->SetTarget( editview );
		miCut->SetEnabled( true );
		miPaste->SetEnabled( true );
		miUndo->SetEnabled( true );
	}
}

//-----------------------------------------------------

void ChatWindow::DoBlockStuff( BMessage* msg ) {

	if( msg->HasBool("alreadydone") ) {
		if( msg->FindBool("block") )
			blockItem->SetLabel(B_TRANSLATE("Unblock"));
		else
			blockItem->SetLabel(B_TRANSLATE("Block"));
		return;
	}

	bool blocked = users->IsUserBlocked(otherName);
	BString message;

	// we're unlocking the user
	if( blocked ) {
		blockItem->SetLabel(B_TRANSLATE("Block"));
		users->UnblockUser( otherName );
		message = BString(B_TRANSLATE("%USER has been removed from your block list. This user will now be able to tell when you are online, and will be able to communicate normally with you."));
		message.ReplaceAll( "%USER", otherName.UserString() );
		windows->ShowMessage( (char*)message.String() );
	}

	// we're blocking the user
	else {
		blockItem->SetLabel(B_TRANSLATE("Unblock"));
		users->BlockUser( otherName );
		message = BString(B_TRANSLATE("%USER has been added to your block list. This user will no longer be able to tell when you are online, and won't be able to communicate with you."));
		message.ReplaceAll( "%USER", otherName.UserString() );
		windows->ShowMessage( (char*)message.String() );
	}

	// either way, we can't warn the other user right now
	SetCanWarn(false);
}

//-----------------------------------------------------

void ChatWindow::ProcessIncomingIM( BMessage* incomingIM )
{
	bool empty = textview->IsEmpty();
	bool wasAutoResponse = incomingIM->FindBool("autorespond");
	BString message;
	time_t now;
	unsigned short wL;

	// convert the message to a BString
	message = BString(incomingIM->FindString("message"));

	// make sure we have the most recent format of the other user's screen name
	otherName = User( (char*)incomingIM->FindString("userid") );

	// if this was an auto-responded message, do the var replacements
	if( wasAutoResponse )
		client->ReplaceTagVars(message);

	// automatically link the web and mail addresses that weren't linked
	Linkify( message );

	// save the message to the chat history thing
	time(&now);
	chatRecord addRec;
	addRec.message = message;
	addRec.time = now;
	addRec.wasFromOutside = true;
	addRec.wasAuto = wasAutoResponse;
	if( chatRecords.Count() >= 1000 )
		chatRecords.Delete( 0 );
	chatRecords.Add( addRec );

	// grab the warning level out of the message
	wL = (unsigned short)(incomingIM->FindInt32("warninglevel"));
	otherNameView->SetWarningLevel( wL );

	// Let AddStatementThingy do most of the real work
	AddStatementThingy( message, now, true, wasAutoResponse );

	// Play the sound
	if( empty )
		sounds->PlaySound( WS_NEWMSG );
	else
		sounds->PlaySound( WS_MSGRECEIVE );

	// Update the "last message" timestamp
	UpdateLastMessage();

	// do the autoresponse, if necessary
	if( client->AwayMode() != AM_NOT_AWAY )
		DoAutoRespond();

	// popup the window if the user has specified that option
	if( popupOnReceive )
		Popup();

	// otherwise, update the window title if we aren't active
	else if( prefixNewMessages && !IsActive() ) {
		char newTitle[DISPLAY_NAME_MAX+10];
		sprintf( newTitle, "> %s", otherName.UserString() );
		SetTitle( newTitle );
		hasNewMessage = true;
	}

	// a message just came in; you can warn them now
	SetCanWarn( true );
}

//-----------------------------------------------------

void ChatWindow::RebuildChatContents()
{
	chatRecord rec;
	bool kg;

	// first, clear out the current contents of the textview
	textview->Clear();

	// re-insert all the records into the chat window
	kg = chatRecords.First(rec);
	while( kg ) {
		AddStatementThingy( rec.message, rec.time, rec.wasFromOutside, rec.wasAuto );
		kg = chatRecords.Next(rec);
	}
}

//-----------------------------------------------------

void ChatWindow::AddStatementThingy( BString message, time_t time,
									 bool wasFromOutside, bool wasAutoResponse )
{
	HTMLParser parse;
	styleList styles;
	char theTime[100];

	// convert the message to UTF-8 based on whatever the current encoding is
	if( wasFromOutside )
		message = ConvertToUTF8( message, useEncoding );

	// first, parse the HTML
	parse.Parse( (char*)message.String() );
	styles = parse.Styles();

	// clear out the insert-mode stuff
	textview->ClearInsertStuff();

	// add the timestamp gizmo thingy
	if( showTimestamps ) {
		textview->SetFontSize( chatFont.Size() * 0.8 );
		textview->SetFontAttribute( B_BOLD_FACE, false );
		if(textview->ViewColor().IsLight())
			textview->SetFontColor(100, 100, 100);
		else
			textview->SetFontColor(155, 155, 155);
		strftime( theTime, 100, "[%I:%M %p] ", localtime(&time) );
		textview->InsertSomeText( theTime );
		textview->ResetFontToBase();
	}

	// do the IRC-style /me replacement, if the user is into that sort of thing
	if( doIRCMeThing && DoIRCMeThing( BString(parse.ParsedString()), !wasFromOutside, wasAutoResponse) ) {
		styles.Clear();
	}

	// nope, just a normal message
	else {

		// get the styles and stuff ready to insert the sender's name
		textview->SetFontAttribute( B_BOLD_FACE, true );
		textview->SetFontColor( wasFromOutside ? kThat : kThis );

		// insert the auto-response line, if it was an auto-response
		if( wasAutoResponse ) {
			BString autoResponseString;
			autoResponseString = BString(LangWithSuffix("Auto response from %USER", ": "));
			autoResponseString.ReplaceAll( "%USER",
											wasFromOutside ?
											otherName.UserString() :
											myName.UserString() );
			textview->InsertSomeText( (char*)autoResponseString.String() );
		}

		// insert the sender's screen name
		else {
			if( wasFromOutside )
				textview->InsertSomeText( (char*)otherName.UserString() );
			else
				textview->InsertSomeText( (char*)myName.UserString() );
			textview->InsertSomeText( ": " );
		}

		// insert the parsed HTML
		textview->ResetFontToBase();
		textview->AddStyledText( parse.ParsedString(), styles );
		styles.Clear();
	}

	// At last... finalize the insertion
	textview->AddStatement();
}

//-----------------------------------------------------

bool ChatWindow::DoIRCMeThing( BString msgText, bool wasMine, bool wasAuto ) {

	BString newText;
	BString theName;

	// if this string doesn't start with /me, then bail
	if( msgText.ICompare("/me ", 4) != 0 )
		return false;

	// figure out the correct name for this stuff
	theName = wasMine ? myName.Username() : otherName.Username();

	// OK, we have a winner! Do the necessary replacements.
	newText = BString("* ");
	newText.Append( theName );
	newText.Append( msgText.String() + 3 );

	// insert the action statement, all fixed up
	textview->SetFontColor( kAction );
	if( wasAuto ) {
		BString temp = "[";
		temp.Append(B_TRANSLATE("Auto response from %USER"));
		temp.Append( "]\n" );
		temp.ReplaceAll( "%USER", theName.String() );
		textview->InsertSomeText( (char*)temp.String() );
	}
	textview->InsertSomeText( (char*)newText.String() );
	textview->ResetFontToBase();
	return true;
}

//-----------------------------------------------------

void ChatWindow::AddMyStatement( BString statement )
{
	time_t now;

	// will this be the first message in the window?
	if( textview->IsEmpty() )
		firstWasMe = true;

	// save the message to the chat history thing
	time(&now);
	chatRecord addRec;
	addRec.message = statement;
	addRec.time = now;
	addRec.wasFromOutside = false;
	addRec.wasAuto = false;
	if( chatRecords.Count() >= 1000 )
		chatRecords.Delete( 0 );
	chatRecords.Add(addRec);

	// Let AddStatementThingy do most of the real work
	AddStatementThingy( statement, now, false, false );

	// Update the "last message" timestamp
	UpdateLastMessage();
}

//-----------------------------------------------------

void ChatWindow::DoBuddyEvent( bool firstTime ) {
	BString actionStr;
	char theTime[50];
	eventStatus evStat;
	int status;

	// if this user isn't a buddy, ignore it, unless this is the first time
	if( userEventStatus == ES_NOT_A_BUDDY && !firstTime )
		return;

	// grab the status of this user... if it's -1, this is no longer a buddy
	status = users->GetBuddyStatus( otherName );
	if( status == -1 ) {
		userEventStatus = ES_NOT_A_BUDDY;
		return;
	}

	// figure out what the current status is
	if( status & BS_OFFLINE )
		evStat = ES_OFFLINE;
	else if( status & BS_AWAY )
		evStat = ES_AWAY;
	else
		evStat = ES_ONLINE;

	// if this is the first time, that's all we need to know...
	if( firstTime ) {
		userEventStatus = evStat;
		return;
	}

	// has the status changed at all, or was this just a "boring" update?
	if( userEventStatus == evStat )
		return;

	// make the status strings
	switch( evStat ) {

		case ES_OFFLINE:
			actionStr = B_TRANSLATE("%USER went offline at %TIME");
			break;

		case ES_ONLINE:
			if( userEventStatus != ES_AWAY )
				actionStr = B_TRANSLATE("%USER came online at %TIME");
			else
				actionStr = B_TRANSLATE("%USER is no longer away at %TIME");
			break;

		case ES_AWAY:
			actionStr = B_TRANSLATE("%USER went away at %TIME");
			break;

		case ES_NOT_A_BUDDY:		// to stop gcc from complaining
			break;
	}

	// make the time string
	time_t now;
	time(&now);
	strftime( theTime, 100, "%I:%M %p", localtime(&now) );

	// do the substitutions
	actionStr.ReplaceAll( "%USER", otherName.UserString() );
	actionStr.ReplaceAll( "%TIME", theTime );

	// insert some fun stuff, eh?
	textview->ClearInsertStuff();
	textview->SetFontAttribute( B_BOLD_FACE, true );
	textview->SetFontColor( kEvent );
	textview->InsertSomeText( (char*)actionStr.String() );
	textview->ResetFontToBase();
	textview->AddStatement();

	// save the new status for prosperity
	userEventStatus = evStat;
}

//-----------------------------------------------------

void ChatWindow::SaveTranscript( BMessage* saveMsg ) {

	FILE* out;
	chatRecord rec;
	char theTime[100];
	HTMLParser parse;
	bool kg, done;
	entry_ref theRef;
	BEntry theEntry;
	BPath thePath;
	BString pathName;

	// get the pathname of where we're saving this sucker
	saveMsg->FindRef( "directory", &theRef );
	theEntry.SetTo( &theRef );
	theEntry.GetPath( &thePath );
	pathName = BString( thePath.Path() );
	pathName.Append( "/" );
	pathName.Append( saveMsg->FindString("name") );

	// open the file for output
	out = fopen( pathName.String(), "w" );
	if( !out ) {
		windows->ShowMessage(B_TRANSLATE("There was a problem saving the transcript file."), B_STOP_ALERT);
		return;
	}

	// write out a header
	fprintf( out, "<html><head><title>%s: %s</title></head>\n", B_TRANSLATE("Chat Transcript"), otherName.UserString() );
	fprintf( out, "<body bgcolor=\"white\">\n" );

	kg = chatRecords.First(rec);
	while( kg ) {
		done = false;

		// write out the timestamp
		strftime( theTime, 100, "[%I:%M:%S %p] ", localtime(&rec.time) );
		fprintf( out, "<font size=\"-2\" color=\"#444444\">%s</font>\n", theTime );

		// if they've turned on the IRC stuff, then try and write it out
		if( doIRCMeThing ) {
			BString finalString;
			parse.Parse( (char*)rec.message.String() );
			BString parsed = BString(parse.ParsedString());
			if( parsed.ICompare("/me ", 4) == 0 ) {
				BString theName = !rec.wasFromOutside ? myName.Username() : otherName.Username();
				if( rec.wasAuto ) {
					finalString = "[";
					finalString.Append(B_TRANSLATE("Auto response from %USER"));
					finalString.Append( "]<br>\n" );
					finalString.ReplaceAll( "%USER", theName.String() );
				}
				finalString.Append( "* " );
				finalString.Append( theName );
				finalString.Append( parse.ParsedString() + 3 );
				fprintf( out, "<font size=\"-1\" color=\"%s\">%s</font>", ColorToString(kAction).String(), finalString.String() );
				done = true;
			}
		}

		// if the IRC thing didn't work, do it the normal way
		if( !done ) {

			// partially parse the string, to get the <html> and <body> tags outta there
			parse.Parse( (char*)rec.message.String(), false );

			// do the autoresponses and all
			if( rec.wasAuto ) {
				BString autoResponseString;
				autoResponseString = BString(LangWithSuffix("Auto response from %USER", ": "));
				autoResponseString.ReplaceAll( "%USER",
												rec.wasFromOutside ?
												otherName.UserString() :
												myName.UserString() );
				if( rec.wasFromOutside )
					fprintf( out, "<font size=\"-1\" color=\"%s\"><b>%s</b></font>", ColorToString(kThat).String(), autoResponseString.String() );
				else
					fprintf( out, "<font size=\"-1\" color=\"%s\"><b>%s</b></font>", ColorToString(kThis).String(), autoResponseString.String() );
			}

			// do the non-auto-responses
			else {
				// print out the sender's username
				if( rec.wasFromOutside )
					fprintf( out, "<font size=\"-1\" color=\"%s\"><b>%s: </b></font>", ColorToString(kThat).String(), otherName.UserString() );
				else
					fprintf( out, "<font size=\"-1\" color=\"%s\"><b>%s: </b></font>", ColorToString(kThis).String(), myName.UserString() );
			}

			// print out the message
			fputs( parse.ParsedString(), out );
		}

		// next chat record thing
		fprintf( out, "<br>\n" );
		kg = chatRecords.Next(rec);
	}

	fprintf( out, "</body></html>" );

	// close it again
	fclose(out);
}

//-----------------------------------------------------

void ChatWindow::Popup() {

	// Check to see if this window is already displayed in all workspaces
	// if not, move it to the current workspace
	if( !GetAllWorkspaces() )
		SetWorkspaces( B_CURRENT_WORKSPACE );

	// if the window is hidden, pop it up
	if( IsHidden() || !IsFront() ) {
		Show();
		Activate();
	}
}

//-----------------------------------------------------

void ChatWindow::LoadPrefs() {

	BString colTemp, defTemp;
	rgb_color textCol;

	prefixNewMessages = prefs->ReadBool( "PrefixNewMessages", false );
	enterIsNewline = prefs->ReadBool( "EnterInsertsNewline", false );
	tabIsTab = prefs->ReadBool( "TabIsTab", false );
	doIRCMeThing = prefs->ReadBool( "IRCMeThing", true );

	float textMag = float(prefs->ReadInt32("TextMagnification",100)) / 100;
	textview->SetTextMagnification( textMag );

	prefs->ReadString("ChatBGColor", colTemp, defTemp = ColorToString(ui_color(B_DOCUMENT_BACKGROUND_COLOR)));
	textview->SetViewColor( isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp) );
	editview->SetViewColor( isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp) );
	prefs->ReadString("ChatFontColor", colTemp, defTemp = ColorToString(ui_color(B_DOCUMENT_TEXT_COLOR)));
	textCol = isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp);
	prefs->ReadString("ChatFromYouColor", colTemp, defTemp = "#FF0000");
	kThis = isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp);
	prefs->ReadString("ChatToYouColor", colTemp, defTemp = (ui_color(B_DOCUMENT_TEXT_COLOR).IsDark() ? "#0000FF" : "#3264FF"));
	kThat = isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp);
	prefs->ReadString("IRCMeThingColor", colTemp, defTemp = (ui_color(B_DOCUMENT_TEXT_COLOR).IsDark() ? "#5707A9" : "#AA28FF"));
	kAction = isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp);
	prefs->ReadString("BuddyEventColor", colTemp, defTemp = "#006E6E");
	kEvent = isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp);

	if( !IsHidden() && !IsMinimized() ) {
		textview->Invalidate();
		editview->Invalidate();
	}

	chatFont.SetSize(be_plain_font->Size());
	textview->SetBaseFontAndColor( chatFont, textCol );
	chatFont.SetSize(be_plain_font->Size() * textMag);
	editview->SetBaseFontAndColor( chatFont, textCol );

	// may as well rebuild the chat window contents too
	RebuildChatContents();
}

//-----------------------------------------------------

void ChatWindow::AddPerson( BMessage* msg ) {
	windows->MakeAddBuddyWindow( otherName, this, true );
}

//-----------------------------------------------------

void ChatWindow::UpdateLastMessage() {

	char theTime[100];

	int rnd = (int)(random() % 1979);
	if( rnd == 42 )
		lastView->SetText( "Run! The squirrels are coming!" );
	else {
		time_t now;
		time(&now);
		strftime( theTime, 100, "%b %e, %Y (%I:%M %p)", localtime(&now) );
		lastView->SetText( theTime );
	}
}

//-----------------------------------------------------

void ChatWindow::SendMessage() {

	BString message;
	BMessage* sendMessage;

	// don't send if nothing is there
	if( editview->IsEmpty() )
		return;

	// grab the message
	message = BString( editview->GetFormattedMessage() );

	// "linkify" the message
	Linkify( message );

	// add the message to the textbox thinger
	AddMyStatement( message );
	editview->SetText( "" );
	editview->ResetFontToBase();

	// play the sound
	sounds->PlaySound( WS_MSGSEND );

	// convert it using whatever encoding, and send it
	message = ConvertFromUTF8( message, useEncoding );
	sendMessage = new BMessage(HAILO_SEND_MESSAGE);
	sendMessage->AddString( "send_to", otherName.UserString() );
	sendMessage->AddString( "message", message.String() );
	sendMessage->AddBool( "autorespond", false );
	PostAppMessage( sendMessage );
}

//-----------------------------------------------------

void ChatWindow::DoAutoRespond()
{
	BMessage* sendMessage;
	BString text;
	BString preText;
	time_t now;

	// if we already *did* an autorespond, don't do it again
	if( didAutoRespond || firstWasMe )
		return;

	// get the autorespond message, translate the vars, and wrap some nice blue text around it
	text = client->CurrentAwayMessage();
	text.Prepend( "<html><font color=\"#0000ff\">" );
	text.ReplaceAll( "%n", otherName.UserString() );
	client->ReplaceTagVars( text );
	text.Append( "</font></html>" );

	// linkify the text
	Linkify(text);

	// save the message to the chat history thing
	time(&now);
	chatRecord addRec;
	addRec.message = text;
	addRec.time = now;
	addRec.wasFromOutside = false;
	addRec.wasAuto = true;
	if( chatRecords.Count() >= 1000 )
		chatRecords.Delete( 0 );
	chatRecords.Add( addRec );

	// convert it to whatever encoding we're using
	text = ConvertFromUTF8( text, useEncoding );

	// send off the auto-respond message
	sendMessage = new BMessage(HAILO_SEND_MESSAGE);
	sendMessage->AddString( "send_to", otherName.UserString() );
	sendMessage->AddString( "message", text.String() );
	sendMessage->AddBool( "autorespond", true );
	PostAppMessage( sendMessage );

	// Let AddStatementThingy do most of the real work
	AddStatementThingy( text, now, false, true );

	// play the sound
	sounds->PlaySound( WS_MSGSEND );

	// Update the "last message" timestamp and set the autoresponded flag
	UpdateLastMessage();
	didAutoRespond = true;
}

//-----------------------------------------------------

void ChatWindow::WindowActivated( bool activated ) {

	// if we are getting re-activated and there is a new message,
	//  then take out the '>' from the titlebar
	if( activated && hasNewMessage ) {
		SetTitle( (char*)otherName.UserString() );
		hasNewMessage = false;
	}
}

//-----------------------------------------------------

void ChatWindow::EnableWindow( bool enabled ) {

	// make the "grayed out" color for the text edit thingers
	rgb_color grayedOut;
	grayedOut.red = grayedOut.green = grayedOut.blue = 210;

	// enable/disable the window
	windowEnabled = enabled;
	if( windowEnabled ) {

		// enable the various UI components
		EnableSendButton();
		editview->MakeEditable(true);
		KeyMenuBar()->SetEnabled(true);

		// loading the prefs will do most of the hard stuff...
		LoadPrefs();
	}

	// disable the window
	else {

		// disable the various UI components
		EnableSendButton();
		editview->MakeEditable(false);
		KeyMenuBar()->SetEnabled(false);

		// gray out the text editors
		textview->SetViewColor( grayedOut );
		editview->SetViewColor( grayedOut );
		if( !IsHidden() && !IsMinimized() ) {
			textview->Invalidate();
			editview->Invalidate();
		}
	}
}

//-----------------------------------------------------

void ChatWindow::EnableSendButton() {
	if( windowEnabled ) {
		if( editview->TextLength() ) {
			if( !btView->sendButton->IsEnabled() )
				btView->sendButton->SetEnabled( true );
		} else {
			if( btView->sendButton->IsEnabled() )
				btView->sendButton->SetEnabled( false );
		}
	} else {
		if( btView->sendButton->IsEnabled() )
			btView->sendButton->SetEnabled( false );
	}
}

//-----------------------------------------------------

void ChatWindow::SetEncoding( uint32 encoding ) {

	Lock();

	// set the encoding
	useEncoding = encoding;

	// interpret the default decoding
	if( encoding == DEFAULT_ENCODING_CONSTANT )
		encoding = (uint32)prefs->ReadInt32("DefaultEncoding", B_MS_WINDOWS_CONVERSION);

	// enable/disable the menu items
	switch( encoding ) {
		case B_ISO2_CONVERSION:
			e1->SetMarked(true);
			break;
		case B_ISO5_CONVERSION:
			e2->SetMarked(true);
			break;
		case B_KOI8R_CONVERSION:
			e3->SetMarked(true);
			break;
		case B_MS_DOS_866_CONVERSION:
			e4->SetMarked(true);
			break;
		case B_MS_WINDOWS_1251_CONVERSION:
			e5->SetMarked(true);
			break;
		case B_ISO7_CONVERSION:
			e6->SetMarked(true);
			break;
		case B_SJIS_CONVERSION:
			e7->SetMarked(true);
			break;
		case B_EUC_CONVERSION:
			e8->SetMarked(true);
			break;
		case B_UNICODE_CONVERSION:
			e9->SetMarked(true);
			break;
		case B_ISO1_CONVERSION:
			e10->SetMarked(true);
			break;
		case B_MAC_ROMAN_CONVERSION:
			e11->SetMarked(true);
			break;
		case B_MS_WINDOWS_CONVERSION:
			e12->SetMarked(true);
			break;
	}

	Unlock();
}

//=====================================================

BottomView::BottomView()
		   : BView("bottom_view", B_WILL_DRAW | B_NAVIGABLE_JUMP)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);

	sendButton = new BButton("send_button", "Send", new BMessage(HAILO_ATTEMPT_SEND_IM), B_NAVIGABLE | B_WILL_DRAW);
	sendButton->MakeDefault( true );

	BLayoutBuilder::Group<>(this, B_HORIZONTAL, 0)
		.AddGlue()
		.Add(sendButton);
}

//-----------------------------------------------------

void BottomView::Draw( BRect updateRect ) {

	BRect frame = Bounds();

	SetHighUIColor(B_CONTROL_BORDER_COLOR);
	BPoint start = frame.LeftTop();
	BPoint end = frame.RightTop();
	StrokeLine( start, end );
}

//=====================================================

PointerStringView::PointerStringView(const char *name, const char *text, uint32 flags)
				 : BStringView(name, text, flags)
{
}

//-----------------------------------------------------

void PointerStringView::MouseMoved( BPoint where, uint32 code, const BMessage *msg ) {

	be_app->SetCursor(B_HAND_CURSOR);
	BStringView::MouseMoved(where, code, msg);
}

//=====================================================
