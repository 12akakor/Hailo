#include <Application.h>
#include <Bitmap.h>
#include <Alert.h>
#include <Box.h>
#include <Message.h>
#include <MenuItem.h>
#include <stdlib.h>
#include <Catalog.h>
#include "SupportKit.h"
#include "LoginBox.h"
#include "MiscStuff.h"
#include "constants.h"
#include "Globals.h"
#include "Say.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "LoginBox"

#define LangWithSuffix(x,y) BString(BString(B_TRANSLATE(x)).Append(BString(y))).String()

//=====================================================================

LoginWindow::LoginWindow(BRect frame)
				: BWindow(frame, "Login", B_TITLED_WINDOW, B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	// make and add the bitmap view
	BBitmap* mainlogo = NULL;
	GetBitmapFromResources(mainlogo, 42);
	bview = new BitmapView(mainlogo);
	bview->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	bview->SetExplicitSize(BSize(189, 65));

	// and the version string	
	versionLabel = new BStringView("", HailoVersion().String());
	versionLabel->SetFont(be_plain_font);
	if(ui_color(B_PANEL_TEXT_COLOR).IsDark())
		versionLabel->SetHighUIColor(B_PANEL_TEXT_COLOR, 0.8);
	else
		versionLabel->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);
	versionLabel->SetFontSize(be_plain_font->Size() * 0.75);
	versionLabel->SetAlignment(B_ALIGN_RIGHT);
	
	// make and add the login view
	logView = new LoginView();
	
	// make and add the countdown view
	countView = new LoginCountdownView();
	countView->Hide();
	logView->ScreenName->MakeFocus(true);
	
	// make and add the progress view
	progressView = new LoginProgressView();
	progressView->Hide();

	// build the layout and add everything
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.SetInsets(B_USE_SMALL_INSETS)
		.Add(bview)
		.Add(versionLabel)
		.Add(logView)
		.Add(countView)
		.Add(progressView);
	
	// get all the right language strings
	RefreshLangStrings();
	
	// load the login settings
	LoadLoginSettings();
}

//---------------------------------------------------------------------

LoginWindow::~LoginWindow() {
}

//---------------------------------------------------------------------

bool LoginWindow::QuitRequested()
{
	SaveLoginSettings( false );
	if( !client->LoggedIn() )
		be_app->PostMessage(B_QUIT_REQUESTED);
	return(true);
}

//---------------------------------------------------------------------

void LoginWindow::MessageReceived(BMessage* message)
{
	switch(message->what)
	{
		case HAILO_SIGN_ON:
			// added to not try to login while it's already happening
			countView->StopCountdown();
			DoLogin();
			break;
			
		case HAILO_CANCEL_SIGN_ON:
			PostAppMessage( new BMessage(HAILO_CANCEL_SIGN_ON) );
			SetProgressMode( false );
			break;
			
		// set the number of steps in the progress bar
		case HAILO_SET_LOGIN_STEP_COUNT:
			progressView->Progress->SetMaxValue( (float)message->FindInt32("count")+1 );
			progressView->Progress->Update( 1.0 );
			progressView->Caption->SetText( "Starting connection routine" B_UTF8_ELLIPSIS );
			break;
			
		case HAILO_LOGIN_STEP:
			progressView->Progress->Update( 1 );	// move the indicator on the progress bar
			if( message->FindBool("update_text") )
				progressView->Caption->SetText( message->FindString("status") );
			break;

		case HAILO_LOGIN_FAILURE: {
			// turn off the deskbar icon
			BMessage* noDeskbarIcon = new BMessage(HAILO_TOGGLE_DESKBAR_ICON);
			noDeskbarIcon->AddBool( "enabled", false );
			PostAppMessage(noDeskbarIcon);
			
			// fix the progress bar, and display the reason
			SetProgressMode( false );
			Say( (char*)message->FindString("reason") );
			break;
		}
			
		case HAILO_OPEN_PREFS: {
			BMessage* msg = new BMessage(HAILO_OPEN_SINGLE_WINDOW);
			msg->AddInt32( "wtype", SW_PREFERENCES );
			msg->AddBool( "globalonly", true );
			msg->AddInt32( "posnum", 1 );
			PostAppMessage( msg );
			break;
		}
			
		case PEOPLE_SELECTOR_MSG:
			logView->LoadUserSettings(User(BString(logView->ScreenName->Text())));
			break;
			
		case LOGIN_COUNTDOWN_MSG:
			countView->Tick();
			break;
		
		case LOGIN_STOP_COUNTDOWN:
			countView->StopCountdown();
			break;
			
		case LOGIN_EDIT_PW:		
		case LOGIN_SAVE_PW_CHECKBOX:
			logView->AdjustPreLoginSettings();
			break;

		case B_CANCEL:
			QuitRequested();
			Close();
			break;
			
		case HAILO_REFRESH_LANG_STRINGS:
			RefreshLangStrings();
			break;

		case HAILO_RELOAD_PREF_SETTINGS:
			ReloadHost();
			break;

		default:
			BWindow::MessageReceived(message);
	}
}

//---------------------------------------------------------------------

// the cancel function
void LoginWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// if it's a cancel key, post a B_CANCEL message
	if( msg->what == B_KEY_DOWN ) {
		if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ESCAPE ) {
			PostMessage( new BMessage(B_CANCEL) );
			return;
		}
	}
	
	// our work here is done... dispatch normally
	BWindow::DispatchMessage( msg, handler );
}

//---------------------------------------------------------------------

void LoginWindow::SetCountdownMode( bool mode ) {

	// remake the window to show the countdown display
	if( mode ) {
		countView->Show();
		logView->EnableControls(false);
		countView->cancelButton->MakeFocus(true);
		countView->DoCountdown();
	}
	
	// turn off the countdown display and stop the countdown
	else {
		countView->Hide();
		logView->EnableControls(true);
		logView->ScreenName->MakeFocus(true);
	}
}

//---------------------------------------------------------------------

void LoginWindow::SetProgressMode( bool mode ) {

	// remake the window to show the login progress
	if( mode ) {
		while( !logView->IsHidden() )
			logView->Hide();
		while( progressView->IsHidden() )
			progressView->Show();
		progressView->Progress->Update( -(progressView->Progress->CurrentValue()) );
		progressView->CancelButton->MakeFocus(true);
		progressView->CancelButton->MakeDefault(true);
	}

	// make the window show the login information stuff again
	else { 
		logView->EnableControls(true);
		while( logView->IsHidden() )
			logView->Show();
		while( !progressView->IsHidden() )
			progressView->Hide();
		logView->ScreenName->MakeFocus(true);
		logView->SignOnButton->MakeDefault(true);
		client->SetLoggedIn( false );
	}
}

//---------------------------------------------------------------------

void LoginWindow::LoadLoginSettings() {

	// grab the name of the person who last logged in...
	// and if there was one, load their settings
	if( prefs->LastLogin().Username().Length() )
		logView->LoadUserSettings( prefs->LastLogin() );
		
	// Now... if the auto-login check box is checked, then do the autologin
	if( logView->AutoLogin->Value() ) {
		if(BString(logView->Password->Text()).Length() != 0)
			SetCountdownMode( true );
		else
			logView->Password->MakeFocus(true);
	}
}

//---------------------------------------------------------------------

void LoginWindow::SaveLoginSettings( bool saveNewUser ) {

	User userName;
	
	// save the window position
	BRect winPos = Frame();
	prefs->WriteInt32( "login.x", int32(winPos.LeftTop().x), true );
	prefs->WriteInt32( "login.y", int32(winPos.LeftTop().y), true );

	// Get and save the username, and let the user view save its own stuff
	userName = User( logView->ScreenName->Text() );
	prefs->SetLastLogin( userName );
	logView->SaveUserSettings( userName, saveNewUser );
	prefs->WriteGlobalFile();
}

//---------------------------------------------------------------------

void LoginWindow::DoLogin() {

	BMessage* sendMessage = NULL;

	// setup the window for the login
	SetProgressMode( true );
	
	// set the user and save the login settings
	client->SetUser( logView->ScreenName->Text() );
	SaveLoginSettings( true );

	// send the login message
	sendMessage = new BMessage(HAILO_SIGN_ON);
	sendMessage->AddString("userid", logView->ScreenName->Text());
	sendMessage->AddString("password", logView->Password->Text());
	PostAppMessage( sendMessage );
}

//---------------------------------------------------------------------

void LoginWindow::RefreshLangStrings() {

	// start with the title
	SetTitle(B_TRANSLATE("Login"));
	
	// do the buttons now
	logView->SetupButton->SetLabel(B_TRANSLATE("Setup"));
	logView->SignOnButton->SetLabel(B_TRANSLATE("Login"));
								   
	// now do some labels and stuff
	logView->ScreenName->SetLabel(LangWithSuffix("Screen Name", ":"));
	logView->Register->SetText(B_TRANSLATE("Get a Screen Name"));
	logView->Password->SetLabel(LangWithSuffix("Password", ":"));
	logView->ForgotPassword->SetText(B_TRANSLATE("Forgot Password?"));
	logView->SavePassword->SetLabel(B_TRANSLATE("Save Password"));
	logView->AutoLogin->SetLabel(B_TRANSLATE("Login Automatically"));
	
	// do the progress-view cancel button (needs to be centered)
	progressView->CancelButton->SetLabel(B_TRANSLATE("Cancel"));

	// set the version string correctly
	versionLabel->SetText( HailoVersion().String() );
	
	// finally do the countdown view cancel button
	countView->cancelButton->SetLabel(B_TRANSLATE("Cancel"));
}

//---------------------------------------------------------------------

void LoginWindow::ReloadHost() {

	BString Server;
	prefs->ReadString("Host", Server, "iwarg.ddns.net", true, false);
	// We only know the links for the default server, hide them otherwise.
	if(Server == "iwarg.ddns.net") {
		logView->loginForm->SetVerticalSpacing(0);
		logView->Register->Show();
		logView->ForgotPassword->Show();
	} else {
		logView->loginForm->SetVerticalSpacing(B_USE_DEFAULT_SPACING);
		logView->Register->Hide();
		logView->ForgotPassword->Hide();
	}

}

//=====================================================================

LoginView::LoginView()
		   : BView("login_view", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);

	// Construct the views
	ScreenName = new PopupTextControl("screenname", "Screen Name:", "");
	ScreenName->SetMessage(new BMessage(PEOPLE_SELECTOR_MSG));
	// current limit is 16 chars for username
	ScreenName->TextView()->SetMaxBytes(32);
	Register = new LinkStringView("getscreenname", "Get a Screen Name");
	Register->SetURLMode("https://phoenixim.ddns.net/phoenix/index.php?action=register", true);
	Register->SetFontSize(be_plain_font->Size() * 0.917);
	Register->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	Password = new BTextControl("password", "Password:", "", new BMessage(31337));
	Password->TextView()->HideTyping(true);
	Password->SetModificationMessage(new BMessage(LOGIN_EDIT_PW));
	// current limit is 16 chars for password
	Password->TextView()->SetMaxBytes(16);
	ForgotPassword = new LinkStringView("forgotpassword", "Forgot Password?");
	ForgotPassword->SetURLMode("https://phoenixim.ddns.net/phoenix/index.php?action=forgotpassword", true);
	ForgotPassword->SetFontSize(be_plain_font->Size() * 0.917);
	ForgotPassword->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	SavePassword = new BCheckBox("Save Password", "Save Password", new BMessage(LOGIN_SAVE_PW_CHECKBOX));
	AutoLogin = new BCheckBox("autologin", "Login Automatically", new BMessage(LOGIN_AUTOLOGIN_CHECKBOX));
	SignOnButton = new BButton("loginbutton", "Login", new BMessage(HAILO_SIGN_ON));
	SignOnButton->MakeDefault(true);
	SetupButton = new BButton("loginbutton", "Setup", new BMessage(HAILO_OPEN_PREFS));
	MakeUserList();

	float FormSpacing = 0;
	BString Server;
	prefs->ReadString("Host", Server, "iwarg.ddns.net", true, false);
	// We only know the links for the default server, hide them otherwise.
	if(Server != "iwarg.ddns.net") {
		FormSpacing = B_USE_DEFAULT_SPACING;
		Register->Hide();
		ForgotPassword->Hide();
	}

	// Now add them to the window
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.SetInsets(0, 0, 0, 0)
		.AddGrid(1, FormSpacing)
			.AddTextControl(ScreenName, 0, 0)
			.Add(Register, 0, 1, 2)
			.AddTextControl(Password, 0, 2)
			.Add(ForgotPassword, 0, 3, 2)
			.GetLayout(&loginForm)
		.End()
		.Add(SavePassword)
		.Add(AutoLogin)
		.AddGroup(B_HORIZONTAL, B_USE_SMALL_SPACING)
			.Add(SetupButton)
			.Add(SignOnButton)
		.End();
	
	// disable some stuff
	AdjustPreLoginSettings();
}

//---------------------------------------------------------------------

void LoginView::LoadUserSettings( User userName ) {

	BString password;
	bool autoLogin = false, savePassword = false;

	prefs->GetUserLoginParameters( userName, password, autoLogin, savePassword );

	// set stuff up based on the info in the user file
	SavePassword->SetValue( savePassword );
	AutoLogin->SetValue( autoLogin );
	ScreenName->SetText( (char*)userName.UserString() );
	if( savePassword && password.Length() ) {
		Password->SetText( password.String() );
	} else {
		Password->SetText("");
	}
	
	// enable/disable stuff
	AdjustPreLoginSettings();
}

//---------------------------------------------------------------------

void LoginView::SaveUserSettings( User userName, bool saveNewUser ) {

	// sanity check
	if( !userName.Username().Length() )
		return;
		
	// save 'em
	prefs->SaveLoginParameters( userName,
								Password->Text(),
								AutoLogin->Value(),
								SavePassword->Value(),
								saveNewUser );
}

//---------------------------------------------------------------------

void LoginView::EnableControls( bool enabled ) {

	ScreenName->SetEnabled( enabled );
	Password->SetEnabled( enabled );
	SavePassword->SetEnabled( enabled );
	AutoLogin->SetEnabled( enabled );
	SetupButton->SetEnabled( enabled );
	AdjustPreLoginSettings();
}

//---------------------------------------------------------------------

void LoginView::MakeUserList() {

	User name;
	bool ret = true;
	bool start = true;

	// add the users
	while( ret ) {
		ret = prefs->GetNextUser( name, start );
		if( !ret )
			break;		
		if( start )
			start = false;
		if( !name.Username().Length() )
			continue;
		ScreenName->AddItem(new BMenuItem(name.UserString(), NULL));
	}
	
	// no people? Add a "(none)" item
	if(ScreenName->CountItems() == 0) {
		BMenuItem* disabledItem = new BMenuItem("(none)", NULL);
		disabledItem->SetEnabled( false );
		ScreenName->AddItem(disabledItem);
	}
}

//---------------------------------------------------------------------

// handle all the enable/disable silliness for the password, save password, and autologin controls
void LoginView::AdjustPreLoginSettings() {

	// can't do much in terms of autologging or whatever without a password
	if(BString(Password->Text()).Length() == 0 || BString(ScreenName->Text()).Length() == 0) {
		if( SavePassword->IsEnabled() ) {
			SavePassword->SetEnabled(false);
			SignOnButton->SetEnabled(false);
			AutoLogin->SetEnabled(false);
		}
		return;
	}
	
	// quick hack...
	if( !Password->IsEnabled() )
		return;
	
	// otherwise, make sure that at least Save Password is enabled
	if( !SavePassword->IsEnabled() )
		SavePassword->SetEnabled(true);
	if( !SignOnButton->IsEnabled() )
		SignOnButton->SetEnabled(true);
			
	// and only allow AutoLogin to be enabled if SavePassword is
	if( (bool)SavePassword->Value() != AutoLogin->IsEnabled() )
		AutoLogin->SetEnabled( (bool)SavePassword->Value() );
}

//=====================================================================

LoginProgressView::LoginProgressView()
		   : BView("progress_view", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);

	const rgb_color fontColor = ui_color(B_PANEL_TEXT_COLOR);
	Progress = new BStatusBar("progress");
	Caption = new MultiLineTextView("caption", &fontColor);
	Caption->SetAlignment(B_ALIGN_CENTER);
	CancelButton = new BButton("cancel", "Cancel", new BMessage(HAILO_CANCEL_SIGN_ON));

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_HALF_ITEM_SPACING)
		.Add(Progress)
		.Add(Caption)
		.Add(CancelButton);
}

//=====================================================================

// The reason we need to overwrite BTextView is that it assumes HasHeightForWidth() is always true
// if the text is not editable, and that is not the case here.
MultiLineTextView::MultiLineTextView(const char* name, const rgb_color* initialColor)
		   : BTextView(name, NULL, initialColor, B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	MakeSelectable(false);
	MakeEditable(false);
}

bool MultiLineTextView::HasHeightForWidth() {
	return BView::HasHeightForWidth();
}

//=====================================================================

LoginCountdownView::LoginCountdownView()
		   : BView("count_view", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);
	
	surroundBox = new BBox("surround_box");
	cancelButton = new BButton("cancel", "Cancel", new BMessage(LOGIN_STOP_COUNTDOWN));
	Caption = new BStringView("caption", "Auto-login in 5 seconds...");

	BLayoutBuilder::Group<>(surroundBox, B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(Caption)
		.AddGlue()
		.Add(cancelButton);

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.Add(surroundBox);
}

//---------------------------------------------------------------------

void LoginCountdownView::DoCountdown() {

	// default is 3 seconds... should probably make an option for this
	counter = 3;

	// make the thread and do the first tick
	count_thread = spawn_thread( counter_thread_entry, "countdown_thread", B_LOW_PRIORITY, this );
	if( count_thread > 0 ) {
		resume_thread( count_thread );
		Tick();
	}
}

//---------------------------------------------------------------------

void LoginCountdownView::StopCountdown() {

	//beep();

	if( count_thread ) {
		kill_thread( count_thread );
		count_thread = 0;
	}
	
	// Remake the window to hide this view
	LoginWindow* window = dynamic_cast<LoginWindow*>( Window() );
	window->SetCountdownMode( false );
}

//---------------------------------------------------------------------

void LoginCountdownView::Tick() {

	char Label[50];
	LoginWindow* parent = dynamic_cast<LoginWindow*>(Window());
	
	if( counter > 0 ) {
		//sprintf( Label, "Auto-login in %d second%s...", counter, counter==1?"":"s" );
		sprintf( Label, "%s: %d", B_TRANSLATE("Login"), counter );
		Caption->SetText( Label );
	} else {
	
		// Do the login
		kill_thread( count_thread );
		count_thread = 0;
		StopCountdown();
		parent->DoLogin();
	}

	counter--;
}

//---------------------------------------------------------------------

int32 LoginCountdownView::counter_thread_entry( void *arg ) {
	LoginCountdownView* this_class = (LoginCountdownView*)arg;
	return this_class->do_count();
}

//---------------------------------------------------------------------

int32 LoginCountdownView::do_count() {

	// sleep for one second, then send a tick message
	while( true ) {
		snooze( 1000000 );
		Window()->PostMessage( new BMessage(LOGIN_COUNTDOWN_MSG) );
	}
}
		
//=====================================================================
