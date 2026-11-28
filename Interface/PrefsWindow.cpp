#include <Window.h>
#include <TabView.h>
#include <Box.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <SupportKit.h>
#include <MenuField.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <Catalog.h>
#include <Locale.h>
#include <LayoutBuilder.h>
#include "PrefsWindow.h"
#include "constants.h"
#include "Globals.h"
#include "MiscStuff.h"
#include "ColorPicker.h"
#include "Say.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "PrefsWindow"

//=====================================================

const uint32 PREFS_PROXYMODE_CHANGED = 'pRxC';
const uint32 PREFS_NEEDSAUTH_CHANGED = 'nDaC';
const uint32 PREFS_MAG_SIZE_CHANGED = 'mgCH';
const uint32 PREFS_TEMP_THINGY = 'temp';
const int32 NUM_PANELS = 5;

//=====================================================

GenPrefView::GenPrefView(bool go)
		   : BView("GenPrefsTab", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);
	globalOnly = go;

	// make a label
	globalLabel = new BStringView("", "Global Settings:");
	globalLabel->SetFont( be_bold_font );

	// create the language list
	CreateLanguageList();
	LanguageList = new BMenuField("languagelist", "Language:", LanguageMenu);

	// (possibly) add the lang-debugging "Apply Lang" button
	BButton* applyLang = new BButton("", "Apply Lang", new BMessage(PREFS_RL_LANG));

	// Show the Hailo window entry in the deskbar
	ShowDeskbarEntry = new BCheckBox("", "Show Hailo! window entry in the deskbar",  NULL);

	// make a label
	userSpecLabel = new EnStringView("", "User-specific Settings:");
	userSpecLabel->SetFont( be_bold_font );
	userSpecLabel->SetEnabled( !globalOnly );

	// create the encodings list
	CreateEncodingsList();
	EncodingsList = new BMenuField("encodingslist", "Default Encoding:", EncodingsMenu);
	EncodingsList->SetEnabled( !globalOnly );

	// Show Buddy list in all workspaces
	BuddyListAllWorkspaces = new BCheckBox("", "Show the Buddy List in all workspaces",  NULL);
	BuddyListAllWorkspaces->SetEnabled( !globalOnly );

	// Play sound effects or not
	PlaySounds = new BCheckBox("", "Play sound effects",  NULL);
	PlaySounds->SetEnabled( !globalOnly );

	// enable the Hailo Deskbar Icon
	UseDeskbar = new BCheckBox("", "Enable Hailo! deskbar icon",  NULL);
	UseDeskbar->SetEnabled( !globalOnly );

	// Create the layout
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(globalLabel)
		.AddGroup(B_VERTICAL, 0)
			.SetInsets(10, 0, 0, 0)
			.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
				.Add(LanguageList)
				.Add(applyLang)
			.End()
			.Add(ShowDeskbarEntry)
		.End()
		.Add(userSpecLabel)
		.AddGroup(B_VERTICAL, 0)
			.SetInsets(10, 0, 0, 0)
			.Add(EncodingsList)
			.Add(BuddyListAllWorkspaces)
			.Add(PlaySounds)
			.Add(UseDeskbar)
		.End()
		.AddGlue();

	// Now initialize them
	if(!(modifiers() & B_SHIFT_KEY))
		applyLang->Hide();
	BuddyListAllWorkspaces->SetValue( prefs->ReadBool("BuddyListAllWorkspaces", true) );
	PlaySounds->SetValue( prefs->ReadBool("PlaySounds", true) );
	UseDeskbar->SetValue( prefs->ReadBool("UseDeskbarIcon", true) );
	ShowDeskbarEntry->SetValue( prefs->ReadBool("ShowDeskbarWindowEntry",true,true) );
	SetEncoding( (uint32)prefs->ReadInt32("DefaultEncoding", B_MS_WINDOWS_CONVERSION) );
}

//-----------------------------------------------------

void GenPrefView::CreateLanguageList() {

	// get the available languages
	BMessage installedCatalogs;
	int32 installedCatalogsCount;
	BString loadedLang;
	BLanguage* curLanguage;
	BString curLanguageName;
	prefs->ReadString("Language", loadedLang, "default", true, false);
	// upgrade path for older settings - remove in a few months
	if(loadedLang == "Deutsch")
		loadedLang = "de";
	else if(loadedLang == "English")
		loadedLang = "en";
	else if(loadedLang == "Español")
		loadedLang = "es";
	else if(loadedLang == "Français")
		loadedLang = "fr";
	else if(loadedLang == "Italiano")
		loadedLang = "it";
	else if(loadedLang == "Türkçe")
		loadedLang = "tr";
	// end upgrade path
	BLocaleRoster::Default()->GetAvailableCatalogs(&installedCatalogs, HailoAppSig(false).String());
	if(installedCatalogs.GetInfo("language", NULL, &installedCatalogsCount) != B_OK)
		return;

	// create the popup menu
	if(loadedLang == "default")
		curLanguageName = B_TRANSLATE("System Language");
	else {
		BLocaleRoster::Default()->GetLanguage(loadedLang, &curLanguage);
		curLanguage->GetNativeName(curLanguageName);
	}
	LanguageMenu = new BPopUpMenu(curLanguageName);

	// add an item to use the default language
	BMessage *msg = new BMessage(PREFS_SET_PROSP_LANG);
	msg->AddString("prosplang", "default");
	LanguageMenu->AddItem(new BMenuItem(B_TRANSLATE("System Language"), msg));

	// now... iterate over all items in the BMessage, and build the menu
	for(int i=0; i<installedCatalogsCount; i++) {
		BString lang;
		if(installedCatalogs.FindString("language", i, &lang) == B_OK) {
			BMessage *msg = new BMessage(PREFS_SET_PROSP_LANG);
			msg->AddString("prosplang", lang);
			BLanguage* language;
			if(BLocaleRoster::Default()->GetLanguage(lang, &language) == B_OK) {
				BString languageName;
				language->GetNativeName(languageName);
				LanguageMenu->AddItem(new BMenuItem(languageName, msg));
			}
		}
	}
}

//-----------------------------------------------------

void GenPrefView::CreateEncodingsList() {

	// create the pop up menu
	EncodingsMenu = new BPopUpMenu( "Encoding" );
	EncodingsMenu->SetRadioMode( true );
	BMessage* encMsg = new BMessage(PREFS_TEMP_THINGY);
	encMsg->AddInt32( "encoding", (int32)B_ISO2_CONVERSION );
	EncodingsMenu->AddItem(e1 = new BMenuItem("Central European (ISO 8859-2)", encMsg) );
	encMsg = new BMessage(PREFS_TEMP_THINGY);
	encMsg->AddInt32( "encoding", (int32)B_ISO5_CONVERSION );
	EncodingsMenu->AddItem(e2 = new BMenuItem("Cyrillic (ISO 8859-5)", encMsg) );
	encMsg = new BMessage(PREFS_TEMP_THINGY);
	encMsg->AddInt32( "encoding", (int32)B_KOI8R_CONVERSION );
	EncodingsMenu->AddItem(e3 = new BMenuItem("Cyrillic (KOI8-R)", encMsg) );
	encMsg = new BMessage(PREFS_TEMP_THINGY);
	encMsg->AddInt32( "encoding", (int32)B_MS_DOS_866_CONVERSION );
	EncodingsMenu->AddItem(e4 = new BMenuItem("Cyrillic (MS-DOS 866)", encMsg) );
	encMsg = new BMessage(PREFS_TEMP_THINGY);
	encMsg->AddInt32( "encoding", (int32)B_MS_WINDOWS_1251_CONVERSION );
	EncodingsMenu->AddItem(e5 = new BMenuItem("Cyrillic (Windows 1251)", encMsg) );
	encMsg = new BMessage(PREFS_TEMP_THINGY);
	encMsg->AddInt32( "encoding", (int32)B_ISO7_CONVERSION );
	EncodingsMenu->AddItem(e6 = new BMenuItem("Greek (ISO 8859-7)", encMsg) );
	encMsg = new BMessage(PREFS_TEMP_THINGY);
	encMsg->AddInt32( "encoding", (int32)B_SJIS_CONVERSION );
	EncodingsMenu->AddItem(e7 = new BMenuItem("Japanese (Shift-JIS)", encMsg) );
	encMsg = new BMessage(PREFS_TEMP_THINGY);
	encMsg->AddInt32( "encoding", (int32)B_EUC_CONVERSION );
	EncodingsMenu->AddItem(e8 = new BMenuItem("Japanese (EUC)", encMsg) );
	encMsg = new BMessage(PREFS_TEMP_THINGY);
	encMsg->AddInt32( "encoding", (int32)B_UNICODE_CONVERSION );
	EncodingsMenu->AddItem(e9 = new BMenuItem("Unicode", encMsg) );
	encMsg = new BMessage(PREFS_TEMP_THINGY);
	encMsg->AddInt32( "encoding", (int32)B_ISO1_CONVERSION );
	EncodingsMenu->AddItem(e10 = new BMenuItem("Western (ISO 8859-1)", encMsg) );
	encMsg = new BMessage(PREFS_TEMP_THINGY);
	encMsg->AddInt32( "encoding", (int32)B_MAC_ROMAN_CONVERSION );
	EncodingsMenu->AddItem(e11 = new BMenuItem("Western (Mac Roman)", encMsg) );
	encMsg = new BMessage(PREFS_TEMP_THINGY);
	encMsg->AddInt32( "encoding", (int32)B_MS_WINDOWS_CONVERSION );
	EncodingsMenu->AddItem(e12 = new BMenuItem("Western (MS Windows)", encMsg) );
}

//-----------------------------------------------------

void GenPrefView::SetEncoding( uint32 enc ) {

	// set the encoding
	encoding = enc;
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
}

//-----------------------------------------------------

void GenPrefView::Save() {

	if( (bool)ShowDeskbarEntry->Value() != prefs->ReadBool("ShowDeskbarWindowEntry",true,true) ) {
		char message[100];
		bool showEntry = (bool)ShowDeskbarEntry->Value();
		prefs->WriteBool("ShowDeskbarWindowEntry", showEntry, true );
		sprintf( message, "The Hailo! window entry in the deskbar will not be %s until you restart Hailo.",
						  showEntry ? "shown" : "hidden" );
		Say( message );
	}

	// save the prefs
	if( !globalOnly ) {
		prefs->WriteBool("BuddyListAllWorkspaces", BuddyListAllWorkspaces->Value() );
		prefs->WriteBool("PlaySounds", PlaySounds->Value() );
		prefs->WriteBool("UseDeskbarIcon", UseDeskbar->Value() );
		prefs->WriteInt32("DefaultEncoding", (int32)encoding );
	}
}

//-----------------------------------------------------

void GenPrefView::RefreshLangStrings() {

	EncodingsList->SetLabel(B_TRANSLATE("Default Encoding:"));
	LanguageList->SetLabel(B_TRANSLATE("Language:"));
	BuddyListAllWorkspaces->SetLabel(B_TRANSLATE("Show the Buddy List in all workspaces"));
	PlaySounds->SetLabel(B_TRANSLATE("Play sound effects"));
	UseDeskbar->SetLabel(B_TRANSLATE("Enable Hailo! deskbar icon"));
	ShowDeskbarEntry->SetLabel(B_TRANSLATE("Show Hailo! window entry in the deskbar"));
	globalLabel->SetText(B_TRANSLATE("Global Settings:"));
	userSpecLabel->SetText(B_TRANSLATE("User-specific Settings:"));
}

//=====================================================

ConnectionPrefView::ConnectionPrefView(bool go)
		   : BView("ConPrefsTab", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);

	char tmpCharString[50];
	BString tmpString;
	int32 tmpInt32;
	globalOnly = go;

	// Add the server group box
	serverBox = new BBox("server_box");
	serverBox->SetLabel("Chat Server");

	// set up the server text boxes
	conHost = new BTextControl("hostname", "Server:", "", NULL);
	conPort = new BTextControl("portname", "Port:", "", NULL);
	BLayoutBuilder::Grid<>(serverBox, B_USE_HALF_ITEM_SPACING, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS, B_USE_CORNER_INSETS, B_USE_HALF_ITEM_INSETS, B_USE_HALF_ITEM_INSETS)
		.Add(conHost->CreateLabelLayoutItem(), 0, 0)
		.Add(conHost->CreateTextViewLayoutItem(), 1, 0)
		.Add(conPort->CreateLabelLayoutItem(), 0, 1)
		.Add(conPort->CreateTextViewLayoutItem(), 1, 1)
		.AddGlue(0, 2, 2);

	// Add the proxy mode group box
	proxyModeBox = new BBox("proxy_mode_box");
	proxyModeBox->SetLabel("Proxy Mode");
	proxyModeBox->SetExplicitMinSize(BSize(100 * be_plain_font->Size()/12, B_SIZE_UNSET));

	// add the radio button stuff
	proxyNo = new BRadioButton("proxyno", "No Proxy Server", new BMessage(PREFS_PROXYMODE_CHANGED));
	proxyHTTPS = new BRadioButton("proxyhttps", "HTTPS Proxy Server", new BMessage(PREFS_PROXYMODE_CHANGED));
	proxySOCKS5 = new BRadioButton("proxysocks", "SOCKS5 Proxy Server", new BMessage(PREFS_PROXYMODE_CHANGED));
	BLayoutBuilder::Group<>(proxyModeBox, B_VERTICAL, 0)
		.SetInsets(B_USE_HALF_ITEM_INSETS, B_USE_CORNER_INSETS, B_USE_HALF_ITEM_INSETS, B_USE_HALF_ITEM_INSETS)
		.Add(proxyNo)
		.Add(proxyHTTPS)
		.Add(proxySOCKS5)
		.AddGlue();

	// Add the proxy settings group box
	proxySettingsBox = new BBox("proxy_settings_box");
	proxySettingsBox->SetLabel("Proxy Settings");

	// set up the server text boxes
	proxyHost = new BTextControl("proxyhost", "Server:", "", NULL);
	proxyPort = new BTextControl("proxyport", "Port:", "", NULL);
	proxyDNS = new BCheckBox("proxydns", "Proxy DNS", NULL);

	// setup the authorization info stuff
	needsAuth = new BCheckBox("needsauth", "Authentication required", new BMessage(PREFS_NEEDSAUTH_CHANGED));
	authUser = new BTextControl("authuser", "User:", "", NULL);
	authPass = new BTextControl("authpass", "Pass:", "", NULL);
	authPass->TextView()->HideTyping(true);

	BLayoutBuilder::Group<>(proxySettingsBox, B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS, B_USE_CORNER_INSETS, B_USE_HALF_ITEM_INSETS, B_USE_HALF_ITEM_INSETS)
		.AddGrid(B_USE_HALF_ITEM_SPACING, B_USE_HALF_ITEM_SPACING)
			.Add(proxyHost->CreateLabelLayoutItem(), 0, 0)
			.Add(proxyHost->CreateTextViewLayoutItem(), 1, 0)
			.Add(proxyPort->CreateLabelLayoutItem(), 0, 1)
			.Add(proxyPort->CreateTextViewLayoutItem(), 1, 1)
			.Add(proxyDNS, 0, 2, 2)
		.End()
		.AddGrid(B_USE_HALF_ITEM_SPACING, B_USE_HALF_ITEM_SPACING)
			.Add(needsAuth, 0, 0, 2)
			.Add(authUser->CreateLabelLayoutItem(), 0, 1)
			.Add(authUser->CreateTextViewLayoutItem(), 1, 1)
			.Add(authPass->CreateLabelLayoutItem(), 0, 2)
			.Add(authPass->CreateTextViewLayoutItem(), 1, 2)
		.End();

	// add the silly warning about how HTTPS can boot ya
	httpsWarning = new BStringView("httpswarning", "Note: Some HTTPS proxy servers will disconnect Hailo! without warning.");

	// Create the layout
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_HALF_ITEM_SPACING)
		.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
			.Add(serverBox)
			.Add(proxyModeBox)
		.End()
		.Add(proxySettingsBox)
		.Add(httpsWarning)
		.AddGlue();

	// now initialize everything
	prefs->ReadString( "Host", tmpString, "iwarg.ddns.net", true, false );
	conHost->SetText( tmpString.String() );
	tmpInt32 = prefs->ReadInt32( "Port", 5190, true );
	sprintf( tmpCharString, "%" B_PRId32, tmpInt32 );
	conPort->SetText( tmpCharString );
	prefs->ReadString( "ProxyHost", tmpString, "127.0.0.1", true, false );
	proxyHost->SetText( tmpString.String() );
	tmpInt32 = prefs->ReadInt32( "ProxyPort", 80, true );
	sprintf( tmpCharString, "%" B_PRId32, tmpInt32 );
	proxyPort->SetText( tmpCharString );
	proxyDNS->SetValue( prefs->ReadBool( "ProxyDNS", true, true ) );
	needsAuth->SetValue( prefs->ReadBool( "ProxyAuth", false, true ) );
	prefs->ReadString( "ProxyUser", tmpString, "ooga", true, false );
	authUser->SetText( tmpString.String() );
	prefs->ReadString( "ProxyPass", tmpString, "booga", true, false );
	authPass->SetText( tmpString.String() );

	// set the radio buttons
	switch( (netProxyMode)prefs->ReadInt32( "ProxyMode", (int32)NPM_NO_PROXY, true ) ) {
		case NPM_HTTPS_PROXY:
			proxyHTTPS->SetValue(1);
			break;
		case NPM_SOCKS5_PROXY:
			proxySOCKS5->SetValue(1);
			break;
		case NPM_NO_PROXY:
		default:
			proxyNo->SetValue(1);
			break;
	}

	// enable/disable stuff
	EnableProxyControls();
}

//-----------------------------------------------------

void ConnectionPrefView::Save() {

	int32 port = 0;
	if( proxyNo->Value() )
		prefs->WriteInt32( "ProxyMode", (int32)NPM_NO_PROXY, true );
	else if( proxyHTTPS->Value() )
		prefs->WriteInt32( "ProxyMode", (int32)NPM_HTTPS_PROXY, true );
	else if( proxySOCKS5->Value() )
		prefs->WriteInt32( "ProxyMode", (int32)NPM_SOCKS5_PROXY, true );
	prefs->WriteString( "Host", BString(conHost->Text()), true );
	if( sscanf( (char*)conPort->Text(), "%" B_PRId32, &port ) != 1 || port <= 0 || port > 65535 )
		port = prefs->ReadInt32( "Port", 5190, true );
	prefs->WriteInt32( "Port", port, true );
	prefs->WriteString( "ProxyHost", BString(proxyHost->Text()), true );
	if( sscanf( (char*)proxyPort->Text(), "%" B_PRId32, &port ) != 1 || port <= 0 || port > 65535 )
		port = prefs->ReadInt32( "ProxyPort", 80, true );
	prefs->WriteInt32( "ProxyPort", port, true );
	prefs->WriteBool( "ProxyDNS", proxyDNS->Value(), true );
	prefs->WriteBool( "ProxyAuth", needsAuth->Value(), true );
	prefs->WriteString( "ProxyUser", BString(authUser->Text()), true );
	prefs->WriteString( "ProxyPass", BString(authPass->Text()), true );
}

//-----------------------------------------------------

void ConnectionPrefView::EnableProxyControls() {

	// enable/disable stuff based on what the proxy settings are
	if( proxyNo->Value() ) {
		if( proxyHost->IsEnabled() )
			proxyHost->SetEnabled(false);
		if( proxyPort->IsEnabled() )
			proxyPort->SetEnabled(false);
		if( proxyDNS->IsEnabled() )
			proxyDNS->SetEnabled(false);
		if( needsAuth->IsEnabled() )
			needsAuth->SetEnabled(false);
		if( authUser->IsEnabled() )
			authUser->SetEnabled(false);
		if( authPass->IsEnabled() )
			authPass->SetEnabled(false);
	}
	else {
		if( !proxyHost->IsEnabled() )
			proxyHost->SetEnabled(true);
		if( !proxyPort->IsEnabled() )
			proxyPort->SetEnabled(true);
		if (!proxyDNS->IsEnabled() )
			proxyDNS->SetEnabled(true);
		if( !needsAuth->IsEnabled() )
			needsAuth->SetEnabled(true);
		if( needsAuth->Value() ) {
			if( !authUser->IsEnabled() )
				authUser->SetEnabled(true);
			if( !authPass->IsEnabled() )
				authPass->SetEnabled(true);
		}
		else {
			if( authUser->IsEnabled() )
				authUser->SetEnabled(false);
			if( authPass->IsEnabled() )
				authPass->SetEnabled(false);
		}
	}

	// show/hide the warning about HTTPS servers based on whether
	// HTTPS is the current proxy mode
	if( proxyHTTPS->Value() ) {
		if( httpsWarning->IsHidden() )
			httpsWarning->Show();
	} else {
		if( !httpsWarning->IsHidden() )
			httpsWarning->Hide();
	}

	// change the default proxy port number based on what the current proxy mode is
	// ...but only if no custom value is currently set.
	if( strcmp(proxyPort->Text(), "80") == 0 || strcmp(proxyPort->Text(), "1080") == 0 ) {
		if( proxyHTTPS->Value() )
			proxyPort->SetText( "80" );
		else if( proxySOCKS5->Value() )
			proxyPort->SetText( "1080" );
	}
}

//-----------------------------------------------------

void ConnectionPrefView::RefreshLangStrings() {

	// set the box labels
	serverBox->SetLabel(B_TRANSLATE("Chat Server"));
	proxyModeBox->SetLabel(B_TRANSLATE("Proxy Server"));
	proxySettingsBox->SetLabel(B_TRANSLATE("Proxy Settings"));

	// proxy modes
	proxyNo->SetLabel(B_TRANSLATE("None"));
	proxyHTTPS->SetLabel(B_TRANSLATE("HTTPS"));
	proxySOCKS5->SetLabel(B_TRANSLATE("SOCKS5"));

	// stuffage
	conHost->SetLabel(B_TRANSLATE("Server:"));
	conPort->SetLabel(B_TRANSLATE("Port:"));
	proxyHost->SetLabel(B_TRANSLATE("Server:"));
	proxyPort->SetLabel(B_TRANSLATE("Port:"));
	proxyDNS->SetLabel(B_TRANSLATE("Proxy DNS"));
	authUser->SetLabel(B_TRANSLATE("User:"));
	authPass->SetLabel(B_TRANSLATE("Password:"));
	needsAuth->SetLabel(B_TRANSLATE("Authentication required"));
	httpsWarning->SetText(B_TRANSLATE("Some HTTPS proxy servers will disconnect Hailo! without warning."));
}

//=====================================================

ChatWindowPrefView::ChatWindowPrefView(bool go)
		   : BView("ConPrefsTab", B_WILL_DRAW)
{
	BString colTemp, defTemp;
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);
	globalOnly = go;

	// Show chat windows in all workspaces
	ChatWindowAllWorkspaces = new BCheckBox("", "Show IM windows in all workspaces by default",  NULL);
	ChatWindowAllWorkspaces->SetEnabled( !globalOnly );

	// Popup the chat window when a message is received
	ChatWindowPopup = new BCheckBox("", "Popup IM windows when messages are received by default",  NULL);
	ChatWindowPopup->SetEnabled( !globalOnly );

	// Show font color and size attributes in the chat windows
	ChatShowTimestamps = new BCheckBox("", "Show timestamps for each message",  NULL);
	ChatShowTimestamps->SetEnabled( !globalOnly );

	// Show font color and size attributes in the chat windows
	ChatFontColorSizes = new BCheckBox("", "Show font color and size attributes by default",  NULL);
	ChatFontColorSizes->SetEnabled( !globalOnly );

	// Show URL/mailto links by default
	ChatShowLinks = new BCheckBox("", "Enable web/email links",  NULL);
	ChatShowLinks->SetEnabled( !globalOnly );

	// Prefix incoming messages with '>' in the title bar
	ChatPrefixNewMessages = new BCheckBox("", "Prefix incoming messages with '>' in the title bar when window is inactive",  NULL);
	ChatPrefixNewMessages->SetEnabled( !globalOnly );

	// Prefix incoming messages with '>' in the title bar
	ChatIRCMeThing = new BCheckBox("", "Display IRC-style /me actions",  NULL);
	ChatIRCMeThing->SetEnabled( !globalOnly );

	// create the size-edit thang
	sizeEdit = new BTextControl("blah!", "", "", new BMessage(PREFS_MAG_SIZE_CHANGED));
	sizeEdit->SetEnabled( !globalOnly );
	sizeEdit->TextView()->SetMaxBytes(4);

	// create the sample-size view
	sampleSizeView = new BTextView(BRect(0, 0, 1, 1), "sampleview", BRect(0, 0, 1, 1), B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
	sampleSizeView->SetExplicitSize(BSize(80 * be_plain_font->Size()/12, 30 * be_plain_font->Size()/12));
	sampleSizeView->MakeEditable( false );
	sampleSizeView->MakeSelectable( false );
	sampleSizeView->SetText( "Hailo!" );
	sampleSizeView->SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	if( globalOnly ) {
		rgb_color gray;
		gray.red = gray.green = gray.blue = 128;
		sampleSizeView->SetFontAndColor( NULL, B_FONT_ALL, &gray );
	}

	// create the slider
	magSlider = new GSlider(50, 150, sizeEdit, sampleSizeView);
	magSlider->SetEnabled( !globalOnly );

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(ChatWindowAllWorkspaces)
		.Add(ChatWindowPopup)
		.Add(ChatShowTimestamps)
		.Add(ChatFontColorSizes)
		.Add(ChatShowLinks)
		.Add(ChatPrefixNewMessages)
		.Add(ChatIRCMeThing)
		.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
			.Add(magSlider)
			.AddGroup(B_VERTICAL, B_USE_HALF_ITEM_SPACING)
				.Add(new BScrollView("scroll", sampleSizeView))
				.Add(sizeEdit)
			.End()
		.End()
		.AddGlue();

	// now initialize them
	ChatWindowAllWorkspaces->SetValue( prefs->ReadBool("ChatWindowAllWorkspaces", false) );
	ChatWindowPopup->SetValue( prefs->ReadBool("PopupOnMessage", false) );
	ChatFontColorSizes->SetValue( prefs->ReadBool("ShowFontColorSizes", true) );
	ChatShowLinks->SetValue( prefs->ReadBool("ShowLinks", true) );
	ChatPrefixNewMessages->SetValue( prefs->ReadBool( "PrefixNewMessages", false ) );
	ChatIRCMeThing->SetValue( prefs->ReadBool( "IRCMeThing", true ) );
	ChatShowTimestamps->SetValue( prefs->ReadBool( "ShowTimestamps", false ) );
	magSlider->SetValue( prefs->ReadInt32("TextMagnification", 100) );
}

//-----------------------------------------------------

void ChatWindowPrefView::Save() {

	// save the prefs
	if( !globalOnly ) {
		prefs->WriteBool("ChatWindowAllWorkspaces", ChatWindowAllWorkspaces->Value() );
		prefs->WriteBool("PopupOnMessage", ChatWindowPopup->Value() );
		prefs->WriteBool("ShowFontColorSizes", ChatFontColorSizes->Value() );
		prefs->WriteBool("ShowLinks", ChatShowLinks->Value() );
		prefs->WriteBool("PrefixNewMessages", ChatPrefixNewMessages->Value() );
		prefs->WriteBool("IRCMeThing", ChatIRCMeThing->Value() );
		prefs->WriteBool("ShowTimestamps", ChatShowTimestamps->Value() );
		prefs->WriteInt32("TextMagnification", magSlider->Value() );
	}
}

//-----------------------------------------------------

void ChatWindowPrefView::RefreshLangStrings() {

	ChatWindowAllWorkspaces->SetLabel(B_TRANSLATE("Show in all workspaces (default)"));
	ChatWindowPopup->SetLabel(B_TRANSLATE("Popup when messages are received (default)"));
	ChatFontColorSizes->SetLabel(B_TRANSLATE("Show font color and size attributes (default)"));
	ChatShowLinks->SetLabel(B_TRANSLATE("Enable web/e-mail links"));
	ChatPrefixNewMessages->SetLabel(B_TRANSLATE("Prefix the title bar with '>' when messages arrive"));
	ChatIRCMeThing->SetLabel(B_TRANSLATE("Display IRC-style /me actions"));
	ChatShowTimestamps->SetLabel(B_TRANSLATE("Show timestamps for each message (default)"));
	magSlider->SetLabel(B_TRANSLATE("Text Magnification:"));
}

//-----------------------------------------------------

void ChatWindowPrefView::MagSizeChanged() {

	BString magSize = sizeEdit->Text();
	BString test;
	bool good = true;
	int32 num;

	// strip all the spaces
	magSize.ReplaceAll( " ", "" );

	// take care of the percentages and stuff
	test = magSize;
	if( test[test.CountChars()-1] == '%' ) {
		test.RemoveAll( "%" );
		if( test.Length() != magSize.Length() - 1 ) {
			good = false;
		}
	}

	// now strip all the digits... there should be nothing left
	if( good ) {
		test.RemoveSet( "1234567890% " );
		if( test.Length() ) {
			good = false;
		}
	}

	// now do the number check...
	if( good ) {
		test = magSize;
		test.RemoveSet( " %" );
		num = atoi(test.String());
		if( num < 50 || num > 150 ) {
			good = false;
		}
	}

	// finally, complain if it was bad
	if( !good )	{
		Say((char*)B_TRANSLATE("The Text Magnification value must be a percentage between 50% and 150%. The value is being reset to its previous value."));
		num = magSlider->Value();
	}

	// finally, replace the text with a nicely formatted percentage
	BString finalString = "";
	finalString << num;
	finalString.Append( "%" );
	sizeEdit->SetText( finalString.String() );
	magSlider->SetValue( num );
}

//=====================================================

AwayPrefView::AwayPrefView(bool go)
			: BView("AwayPrefsTab", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);
	globalOnly = go;

	// Show chat windows in all workspaces
/*	BRect CheckRect = BRect(4,4,20,20);
	ChatWindowAllWorkspaces = new BCheckBox( CheckRect, "", "Show chat windows in all workspaces by default",  NULL );
	ChatWindowAllWorkspaces->SetEnabled( !globalOnly );
	AddChild( ChatWindowAllWorkspaces );

	// Popup the chat window when a message is received
	CheckRect.top += 20;
	ChatWindowPopup = new BCheckBox( CheckRect, "", "Popup chat windows when messages are received by default",  NULL );
	ChatWindowPopup->SetEnabled( !globalOnly );
	AddChild( ChatWindowPopup );*/

/*
	// now initialize them
	ChatWindowAllWorkspaces->SetValue( user->ReadBool("ChatWindowAllWorkspaces", false) );
	ChatWindowPopup->SetValue( user->ReadBool("PopupOnMessage", false) );
	ChatFontColorSizes->SetValue( user->ReadBool("ShowFontColorSizes", true) );
	ChatShowLinks->SetValue( user->ReadBool("ShowLinks", true) );
	ChatPrefixNewMessages->SetValue( user->ReadBool( "PrefixNewMessages", false ) );
	*/
}

//-----------------------------------------------------

void AwayPrefView::Save() {

	// save the prefs
	if( !globalOnly ) {
	/*	user->WriteBool("ChatWindowAllWorkspaces", ChatWindowAllWorkspaces->Value() );
		user->WriteBool("PopupOnMessage", ChatWindowPopup->Value() );
		user->WriteBool("ShowFontColorSizes", ChatFontColorSizes->Value() );
		user->WriteBool("ShowLinks", ChatShowLinks->Value() );
		user->WriteBool("PrefixNewMessages", ChatPrefixNewMessages->Value() );*/
	}
}

//-----------------------------------------------------

void AwayPrefView::RefreshLangStrings() {

}


//=====================================================

KeysPrefView::KeysPrefView(bool go)
			: BView("KeyPrefsTab", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);
	globalOnly = go;

	// make a label
	tabLabel = new EnStringView("", ":");
	tabLabel->SetFont( be_bold_font );
	tabLabel->SetEnabled( !globalOnly );

	// add some radio buttons
	tabIsTab = new BRadioButton("tabistab", "", NULL);
	tabIsTab->SetEnabled( !globalOnly );
	tabIsFocusChange = new BRadioButton("tabisfocus", "", NULL);
	tabIsFocusChange->SetEnabled( !globalOnly );

	// make another label
	enterLabel = new EnStringView("", ":");
	enterLabel->SetFont( be_bold_font );
	enterLabel->SetEnabled( !globalOnly );

	// add a dummy view to make the radio buttons work right
	BView* addView = new BView("", 0);
	addView->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	addView->SetHighUIColor(B_PANEL_TEXT_COLOR);

	// add some more radio buttons
	enterInsertsLineBreak = new BRadioButton("enterislb", "", NULL);
	enterInsertsLineBreak->SetEnabled( !globalOnly );
	enterPressesDefButton = new BRadioButton("enterisdb", "", NULL);
	enterPressesDefButton->SetEnabled( !globalOnly );

	// Create the layout
	BLayoutBuilder::Group<>(addView, B_VERTICAL, 0)
		.SetInsets(10, 0, 0, 0)
		.Add(enterInsertsLineBreak)
		.Add(enterPressesDefButton);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(tabLabel)
		.AddGroup(B_VERTICAL, 0)
			.SetInsets(10, 0, 0, 0)
			.Add(tabIsTab)
			.Add(tabIsFocusChange)
		.End()
		.AddStrut(B_USE_ITEM_SPACING)
		.Add(enterLabel)
		.Add(addView)
		.AddGlue();

	// now initialize all that stuff
	bool tempVal = prefs->ReadBool( "TabIsTab", false );
	(tempVal ? tabIsTab : tabIsFocusChange)->SetValue( true );
	tempVal = prefs->ReadBool( "EnterInsertsNewline", false );
	(tempVal ? enterInsertsLineBreak : enterPressesDefButton)->SetValue( true );
}

//-----------------------------------------------------

void KeysPrefView::Save() {

	// save the prefs
	if( !globalOnly ) {
		prefs->WriteBool("EnterInsertsNewline", enterInsertsLineBreak->Value() );
		prefs->WriteBool("TabIsTab", tabIsTab->Value() );
	}
}

//-----------------------------------------------------

void KeysPrefView::RefreshLangStrings() {

	tabLabel->SetText(B_TRANSLATE("The tab key:"));
	tabIsTab->SetLabel(B_TRANSLATE("Inserts a tab character"));
	tabIsFocusChange->SetLabel(B_TRANSLATE("Switches the window focus"));
	enterLabel->SetText(B_TRANSLATE("The enter key:"));
	enterInsertsLineBreak->SetLabel(B_TRANSLATE("Inserts a line break"));
	enterPressesDefButton->SetLabel(B_TRANSLATE("Presses the default button"));
}

//=====================================================

ColorPrefView::ColorPrefView(bool go)
			: BView("ColorPrefsTab", B_WILL_DRAW)
{
	BString colTemp, defTemp;
	BRect sframe, cframe;
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);
	globalOnly = go;

	// make a label
	EnStringView* titleSV = new EnStringView("", "IM Window Colors:");
	titleSV->SetFont( be_bold_font );
	titleSV->SetEnabled( !globalOnly );

	// Color, baby, yeah!
	bgColor = new ColorView(1);
	bgColor->SetExplicitMaxSize(BSize(30 * be_plain_font->Size()/12, B_SIZE_UNSET));
	bgColor->SetEnabled( !globalOnly );
	EnStringView* bgSV = new EnStringView("", "Default background color");
	bgSV->SetFontSize(be_plain_font->Size() * 0.833);
	bgSV->SetEnabled( !globalOnly );

	// Color, baby, yeah!
	fontColor = new ColorView(2);
	fontColor->SetExplicitMaxSize(BSize(30 * be_plain_font->Size()/12, B_SIZE_UNSET));
	fontColor->SetEnabled( !globalOnly );
	EnStringView* fontSV = new EnStringView("", "Default font color");
	fontSV->SetFontSize(be_plain_font->Size() * 0.833);
	fontSV->SetEnabled( !globalOnly );

	// Color, baby, yeah!
	fromYouColor = new ColorView(3);
	fromYouColor->SetExplicitMaxSize(BSize(30 * be_plain_font->Size()/12, B_SIZE_UNSET));
	fromYouColor->SetEnabled( !globalOnly );
	EnStringView* fromYouSV = new EnStringView("", "Username: messages from you");
	fromYouSV->SetFontSize(be_plain_font->Size() * 0.833);
	fromYouSV->SetEnabled( !globalOnly );

	// Color, baby, yeah!
	toYouColor = new ColorView(4);
	toYouColor->SetExplicitMaxSize(BSize(30 * be_plain_font->Size()/12, B_SIZE_UNSET));
	toYouColor->SetEnabled( !globalOnly );
	EnStringView* toYouSV = new EnStringView("", "Username: messages to you");
	toYouSV->SetFontSize(be_plain_font->Size() * 0.833);
	toYouSV->SetEnabled( !globalOnly );

	// Color, baby, yeah!
	eventColor = new ColorView(5);
	eventColor->SetExplicitMaxSize(BSize(30 * be_plain_font->Size()/12, B_SIZE_UNSET));
	eventColor->SetEnabled( !globalOnly );
	EnStringView* eventSV = new EnStringView("", "Events (when the buddy logs on/off)");
	eventSV->SetFontSize(be_plain_font->Size() * 0.833);
	eventSV->SetEnabled( !globalOnly );

	// Color, baby, yeah!
	actionColor = new ColorView(6);
	actionColor->SetExplicitMaxSize(BSize(30 * be_plain_font->Size()/12, B_SIZE_UNSET));
	actionColor->SetEnabled( !globalOnly );
	EnStringView* actionSV = new EnStringView("", "IRC-style /me actions");
	actionSV->SetFontSize(be_plain_font->Size() * 0.833);
	actionSV->SetEnabled( !globalOnly );

	// Create the layout
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(titleSV)
		.AddGrid(B_USE_HALF_ITEM_SPACING, B_USE_HALF_ITEM_SPACING)
			.Add(bgColor, 0, 0)
			.Add(bgSV, 1, 0)
			.AddGlue(2, 0)
			.Add(fontColor, 0, 1)
			.Add(fontSV, 1, 1)
			.AddGlue(2, 1)
			.Add(fromYouColor, 0, 2)
			.Add(fromYouSV, 1, 2)
			.AddGlue(2, 2)
			.Add(toYouColor, 0, 3)
			.Add(toYouSV, 1, 3)
			.AddGlue(2, 3)
			.Add(eventColor, 0, 4)
			.Add(eventSV, 1, 4)
			.AddGlue(2, 4)
			.Add(actionColor, 0, 5)
			.Add(actionSV, 1, 5)
			.AddGlue(2, 5)
		.End()
		.AddGlue();

	// now initialize them
	prefs->ReadString("ChatBGColor", colTemp, defTemp = ColorToString(ui_color(B_DOCUMENT_BACKGROUND_COLOR)));
	bgColor->SetColor( isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp) );
	prefs->ReadString("ChatFontColor", colTemp, defTemp = ColorToString(ui_color(B_DOCUMENT_TEXT_COLOR)));
	fontColor->SetColor( isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp) );
	prefs->ReadString("ChatFromYouColor", colTemp, defTemp = "#FF0000");
	fromYouColor->SetColor( isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp) );
	prefs->ReadString("ChatToYouColor", colTemp, defTemp = (ui_color(B_DOCUMENT_TEXT_COLOR).IsDark() ? "#0000FF" : "#3264FF"));
	toYouColor->SetColor( isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp) );
	prefs->ReadString("IRCMeThingColor", colTemp, defTemp = (ui_color(B_DOCUMENT_TEXT_COLOR).IsDark() ? "#5707A9" : "#AA28FF"));
	actionColor->SetColor( isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp) );
	prefs->ReadString("BuddyEventColor", colTemp, defTemp = "#006E6E");
	eventColor->SetColor( isValidColor(colTemp) ? StringToColor(colTemp) : StringToColor(defTemp) );
}

//-----------------------------------------------------

void ColorPrefView::Save() {

	// save the prefs
	if( !globalOnly ) {
		prefs->WriteString("ChatBGColor", ColorToString(bgColor->GetColor()) );
		prefs->WriteString("ChatFontColor", ColorToString(fontColor->GetColor()) );
		prefs->WriteString("ChatFromYouColor", ColorToString(fromYouColor->GetColor()) );
		prefs->WriteString("ChatToYouColor", ColorToString(toYouColor->GetColor()) );
		prefs->WriteString("IRCMeThingColor", ColorToString(actionColor->GetColor()) );
		prefs->WriteString("BuddyEventColor", ColorToString(eventColor->GetColor()) );
	}
}

//-----------------------------------------------------

void ColorPrefView::OpenColorPicker( BMessage* msg ) {

	int cid;
	BRect frame(0,0,332,110);
	BPoint lt = Window()->Frame().LeftTop();
	rgb_color* startColor;
	BString title;
	ssize_t size;

	cid = msg->FindInt32("cid");
	msg->FindData( "color", B_RGB_COLOR_TYPE, (const void**)&startColor, &size );

	switch( cid ) {
		case 1: title = BString(B_TRANSLATE("Default background color"));
			break;
		case 2: title = BString(B_TRANSLATE("Default font color"));
			break;
		case 3: title = BString(B_TRANSLATE("Username: messages from you"));
			break;
		case 4: title = BString(B_TRANSLATE("Username: messages to you"));
			break;
		case 5: title = BString(B_TRANSLATE("Buddy logon/logoff events"));
			break;
		case 6: title = BString(B_TRANSLATE("IRC-style /me actions"));
			break;
	}

	frame.OffsetTo( lt.x + 20, lt.y + 40 );
	ColorPickerWindow* stuff = new ColorPickerWindow( frame, title.String(), cid, Window() );
	stuff->AddToSubset( Window() );
	stuff->SetTheColor( *startColor );
	stuff->MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
	stuff->Show();
}

//-----------------------------------------------------

void ColorPrefView::SetNewColor( BMessage* msg ) {

	int cid;
	rgb_color* startColor;
	ssize_t size;

	cid = msg->FindInt32("cid");
	msg->FindData( "color", B_RGB_COLOR_TYPE, (const void**)&startColor, &size );

	switch( cid ) {

		case 1: bgColor->SetColor( *startColor );
			break;

		case 2: fontColor->SetColor( *startColor );
			break;

		case 3: fromYouColor->SetColor( *startColor );
			break;

		case 4: toYouColor->SetColor( *startColor );
			break;

		case 5: eventColor->SetColor( *startColor );
			break;

		case 6: actionColor->SetColor( *startColor );
			break;
	}
}

//-----------------------------------------------------

void ColorPrefView::RefreshLangStrings() {

	dynamic_cast<EnStringView*>(ChildAt(0))->SetText(B_TRANSLATE("IM Window Colors:"));
	dynamic_cast<EnStringView*>(ChildAt(2))->SetText(B_TRANSLATE("Default background color"));
	dynamic_cast<EnStringView*>(ChildAt(4))->SetText(B_TRANSLATE("Default font color"));
	dynamic_cast<EnStringView*>(ChildAt(6))->SetText(B_TRANSLATE("Username: messages from you"));
	dynamic_cast<EnStringView*>(ChildAt(8))->SetText(B_TRANSLATE("Username: messages to you"));
	dynamic_cast<EnStringView*>(ChildAt(10))->SetText(B_TRANSLATE("Buddy logon/logoff events"));
	dynamic_cast<EnStringView*>(ChildAt(12))->SetText(B_TRANSLATE("IRC-style /me actions"));
}

//=====================================================

PrefsWindow::PrefsWindow(BRect frame, bool globalOnly)
			: SingleWindowBase(SW_PREFERENCES, frame, "Hailo! Preferences", B_TITLED_WINDOW,
							   B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS)
{
	// setup the font info
	ourFont = be_plain_font;

	// Add the basic background
	BView* bgView = new BView("PrefView", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE);
	bgView->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	bgView->SetHighUIColor(B_PANEL_TEXT_COLOR);
	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.Add(bgView);

	// make the new listview
	panelsview = new PanelSelectorView(BRect(0, 0, 1, 1), "list_view", B_SINGLE_SELECTION_LIST, B_FOLLOW_ALL_SIDES);
	panelsview->SetViewUIColor(B_LIST_BACKGROUND_COLOR);
	panelsview->SetFontSize(be_plain_font->Size() * 0.917);
	panelsview->SetExplicitMinSize(BSize(100 * be_plain_font->Size()/12, B_SIZE_UNSET));

	// populate the list
	panelsview->AddItem( new PanelItem( "General", true, &ourFont ) );
	panelsview->AddItem( new PanelItem( "IM windows", !globalOnly, &ourFont ) );
	panelsview->AddItem( new PanelItem( "Colors", !globalOnly, &ourFont ) );
	panelsview->AddItem( new PanelItem( "Keys", !globalOnly, &ourFont ) );
	panelsview->AddItem( new PanelItem( "Connection", true, &ourFont ) );

	// Make the groovy little line
	BBox* divider = new BBox("divider", B_WILL_DRAW, B_FANCY_BORDER);
	divider->SetExplicitMaxSize(BSize(B_SIZE_UNSET, 1));

	prefPanels = BLayoutBuilder::Cards<>()
				.Add(genPrefs = new GenPrefView(globalOnly))
				.Add(chatPrefs = new ChatWindowPrefView(globalOnly))
				.Add(colorPrefs = new ColorPrefView(globalOnly))
				// .Add(awayPrefs = new AwayPrefView(globalOnly))
				.Add(keyPrefs = new KeysPrefView(globalOnly))
				.Add(conPrefs = new ConnectionPrefView(globalOnly));

	// Add the save and cancel buttons
	btnCancel = new BButton("Cancel", "Cancel", new BMessage(PREFS_CANCEL));
	btnSave = new BButton("Save", "Save", new BMessage(PREFS_SAVE));
	btnSave->MakeDefault( true );

	// Create the layout
	BLayoutBuilder::Group<>(bgView, B_VERTICAL, 0)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
			.Add(scroll = new BScrollView("panelsview", panelsview, B_FOLLOW_NONE, 0, false, false, B_PLAIN_BORDER))
			.AddCards(prefPanels)
			.End()
		.End()
		.Add(divider)
		.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
			.AddGlue()
			.Add(btnSave)
			.Add(btnCancel)
		.End();

	// do the language strings and stuff
	RefreshLangStrings();

	// Show the view
	curPanel = -1;
	panelsview->Select( globalOnly ? NUM_PANELS-1 : 0 );
}

//-----------------------------------------------------

void PrefsWindow::MessageReceived( BMessage* message ) {

	switch( message->what ) {

		case HAILO_COLORVIEW_CLICKED:
			colorPrefs->OpenColorPicker(message);
			break;

		case HAILO_NEW_COLOR_PICKED:
			colorPrefs->SetNewColor(message);
			break;

		case PREFS_NEEDSAUTH_CHANGED:
		case PREFS_PROXYMODE_CHANGED:
			conPrefs->EnableProxyControls();
			break;

		case PREFS_MAG_SIZE_CHANGED:
			chatPrefs->MagSizeChanged();
			break;

		case PREFS_TEMP_THINGY:
			if( message->HasInt32("encoding") )
				genPrefs->encoding = (uint32)message->FindInt32("encoding" );
			break;

		case PREFS_SAVE:

			// have all the views save themselves
			genPrefs->Save();
			conPrefs->Save();
			chatPrefs->Save();
			colorPrefs->Save();
			keyPrefs->Save();

			// make sure the language is up to date
			SaveLangIfNeeded();

			// send a message to all windows telling them to reload settings
			windows->BroadcastMessage( new BMessage(HAILO_RELOAD_PREF_SETTINGS), true );

			// ... fall thru to Close();

		case B_CANCEL:
		case PREFS_CANCEL:
			PostMessage( new BMessage(B_QUIT_REQUESTED) );
			break;

		case PREFS_RL_LANG:
			SaveLangIfNeeded(true);
			break;

		case HAILO_REFRESH_LANG_STRINGS:
			RefreshLangStrings();
			break;

		case PREFS_SET_PROSP_LANG:
			genPrefs->prospectiveLang = BString(message->FindString("prosplang"));
			break;

		default:
			BWindow::MessageReceived( message );
	}
}

//-----------------------------------------------------

void PrefsWindow::SaveLangIfNeeded( bool force ) {

	BString loadedLang;
	prefs->ReadString("Language", loadedLang, "notsaved", true, false);

	// if the prospective language doesn't match the current one,
	// then load the new language
	if(force || (genPrefs->prospectiveLang != loadedLang) ) {
		if(genPrefs->prospectiveLang == "default")
			B_CATALOG->SetTo(HailoAppSig(false).String());
		else
			B_CATALOG->SetTo(HailoAppSig(false).String(), genPrefs->prospectiveLang.String());
		prefs->WriteString("Language", genPrefs->prospectiveLang.String(), true);
		force = true;
	}

	// if the lang changed (or is being forced), reload that bad boy
	if(force)
		windows->BroadcastMessage( new BMessage(HAILO_REFRESH_LANG_STRINGS), true );
}

//-----------------------------------------------------

int32 PrefsWindow::ActivePanel() {
	return curPanel;
}

//-----------------------------------------------------

void PrefsWindow::SetActivePanel( int32 panel ) {
	prefPanels->SetVisibleItem(panel);
}

//-----------------------------------------------------

bool PrefsWindow::QuitRequested()
{
	BMessage* clsMessage = new BMessage(HAILO_SINGLE_WINDOW_CLOSED);
	clsMessage->AddInt32( "wtype", SW_PREFERENCES );
	PostAppMessage( clsMessage );

	return(true);
}

//-----------------------------------------------------

// the cancel function
void PrefsWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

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

void PrefsWindow::RefreshLangStrings() {

	// window title
	SetTitle(B_TRANSLATE("Preferences"));

	// relabel and move the buttons
	btnCancel->SetLabel(B_TRANSLATE("Cancel"));
	btnSave->SetLabel(B_TRANSLATE("Save"));

	// do the panels
	((PanelItem*)panelsview->ItemAt(0))->SetName(B_TRANSLATE("General"));
	((PanelItem*)panelsview->ItemAt(1))->SetName(B_TRANSLATE("IM Windows"));
	((PanelItem*)panelsview->ItemAt(2))->SetName(B_TRANSLATE("Colors"));
	((PanelItem*)panelsview->ItemAt(3))->SetName(B_TRANSLATE("Keys"));
	((PanelItem*)panelsview->ItemAt(4))->SetName(B_TRANSLATE("Connection"));
	panelsview->Invalidate();

	// now let each panel do its own language strings
	genPrefs->RefreshLangStrings();
	conPrefs->RefreshLangStrings();
	chatPrefs->RefreshLangStrings();
	colorPrefs->RefreshLangStrings();
	keyPrefs->RefreshLangStrings();
}

//=====================================================

GSlider::GSlider(int32 min, int32 max, BTextControl* th, BTextView* oth)
	   : BSlider("blah", "Text Magnification:", NULL, min, max, B_HORIZONTAL)
{
	thang = th;
	otherThang = oth;
	SetValue( 100 );
	SetLimitLabels( "50%", "150%" );
	SetHashMarks( B_HASH_MARKS_BOTTOM );
	SetHashMarkCount( 5 );

}

//-----------------------------------------------------

const char* GSlider::UpdateText( void ) const {

	BFont font;

	// make a new percentage string
	char stuffage[100];
	sprintf( stuffage, "%" B_PRId32 "%%", Value() );

	// set the text thing to the current percentage value
	if( thang )
		thang->SetText( stuffage );

	// set the correct font size in the preview thang
	float newSize = be_plain_font->Size() * 1.083 * float(float(Value()) / 100.0);
	font.SetFamilyAndStyle( "Swis721 BT", "Roman" );
	font.SetSize( newSize );
	if (otherThang)
		otherThang->SetFontAndColor( &font );

	return NULL;
}

//=====================================================

PanelSelectorView::PanelSelectorView( BRect frame, const char* name, list_view_type type,
						uint32 resizingMode, uint32 flags ) : BListView( frame, name, type,
						resizingMode, flags )

{
}

//-----------------------------------------------------

PanelSelectorView::~PanelSelectorView() {
}

//-----------------------------------------------------

void PanelSelectorView::SelectionChanged()
{
	PrefsWindow* owner;
	int32 curSel = CurrentSelection();

	// make sure that *something* is selected
	if( curSel == -1 ) {
		Select( CountItems() - 1);
		return;
	}

	// now tell the window about the new selection
	owner = (PrefsWindow*)Window();
	owner->SetActivePanel( curSel );
}

//=====================================================

PanelItem::PanelItem( BString n, bool en, BFont* font )
		  : BListItem()
{
	name = n;
	ourFont = font;
	enabled = en;
	rightHeight = -1;
	ourFont->SetSize(be_plain_font->Size() * 0.917);
}

//-----------------------------------------------------

BString PanelItem::Name() {
	return name;
}

//-----------------------------------------------------

void PanelItem::DrawItem( BView *owner, BRect frame, bool complete ) {

	// Grab the owner's font, to be fiddled with if needed
	BFont ownerFont( *ourFont );

	// does the background need to be redrawn?
	frame.left++;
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
	if(enabled && IsSelected())
		owner->SetHighUIColor(B_LIST_SELECTED_ITEM_TEXT_COLOR);
	else if(enabled)
		owner->SetHighUIColor(B_LIST_ITEM_TEXT_COLOR);
	else if(ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR).IsDark() && IsSelected())
		owner->SetHighUIColor(B_LIST_SELECTED_ITEM_TEXT_COLOR, B_LIGHTEN_1_TINT);
	else if(IsSelected())
		owner->SetHighUIColor(B_LIST_SELECTED_ITEM_TEXT_COLOR, B_DARKEN_3_TINT);
	else if(ui_color(B_LIST_ITEM_TEXT_COLOR).IsDark())
		owner->SetHighUIColor(B_LIST_ITEM_TEXT_COLOR, B_LIGHTEN_1_TINT);
	else
		owner->SetHighUIColor(B_LIST_ITEM_TEXT_COLOR, B_DARKEN_3_TINT);

	// set the font and draw the string
	owner->SetFont( &ownerFont );
	owner->MovePenTo(frame.left + 3, frame.bottom - ownerFont.Size()/4);
	owner->DrawString( name.String() );
}

//-----------------------------------------------------

void PanelItem::Update( BView *owner, const BFont *font ) {

	BListItem::Update(owner, font);
	if( rightHeight == -1 )
		rightHeight = Height() + 2;
	SetHeight(rightHeight);
}

//-----------------------------------------------------

void PanelItem::SetName( BString newName ) {
	name = newName;
}

//-----------------------------------------------------
