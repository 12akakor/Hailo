#ifndef LOGIN_BOX_H
#define LOGIN_BOX_H

#include <Window.h>
#include <Button.h>
#include <Box.h>
#include <CheckBox.h>
#include <LayoutBuilder.h>
#include <TextControl.h>
#include <StringView.h>
#include <StatusBar.h>
#include <MessageFilter.h>
#include <MenuField.h>
#include "BitmapView.h"
#include "constants.h"
#include "User.h"
#include "LinkStringView.h"
#include "PopupTextControl.h"

const uint32 PEOPLE_SELECTOR_MSG = 'psbs';
const uint32 LOGIN_COUNTDOWN_MSG = 'BOOM';
const uint32 LOGIN_STOP_COUNTDOWN = 'sTc?';
const uint32 LOGIN_SAVE_PW_CHECKBOX = 'sPwC';
const uint32 LOGIN_AUTOLOGIN_CHECKBOX = 'saLC';
const uint32 LOGIN_EDIT_PW = 'sEwP';

//=====================================================================

// The LoginView class
class LoginView : public BView 
{
	friend class LoginWindow;	// kludge

	public:
		LoginView();
		void EnableControls( bool );

	private:
		void MakeUserList();
		void LoadUserSettings( User userName );
		void SaveUserSettings( User userName, bool saveNewUser=false );
		void AdjustPreLoginSettings();

		BGridLayout* loginForm;
		BTextControl* Password;
		BCheckBox* SavePassword;
		BCheckBox* AutoLogin;
		PopupTextControl* ScreenName;
		LinkStringView *Register;
		LinkStringView *ForgotPassword;
		BButton* SignOnButton;
		BButton* SetupButton;
		BMenu* userMenu;
};

//=====================================================================

// The LoginProgressView class
class LoginProgressView : public BView 
{
	friend class LoginWindow;	// kludge

	public:
		LoginProgressView();

	private:
		BButton* CancelButton;
		BTextView* Caption;
		BStatusBar* Progress;
};

//=====================================================================

class MultiLineTextView : public BTextView
{
	public:
		MultiLineTextView(const char* name, const rgb_color* initialColor);

	private:
		virtual bool HasHeightForWidth();
};

//=====================================================================

// The LoginCountdownView class
class LoginCountdownView : public BView 
{
	friend class LoginWindow;	// kludge

	public:
		LoginCountdownView();

	private:
		
		// counter thread stuff
		void DoCountdown();
		void StopCountdown();
		void Tick();
		static int32 counter_thread_entry( void *arg );
		int32 do_count();
		thread_id count_thread;
	
		BButton* cancelButton;
		BStringView* Caption;
		BBox* surroundBox;
		int counter;
};

//=====================================================================

// The Window class
class LoginWindow : public BWindow 
{
	public:
		LoginWindow(BRect frame);
		~LoginWindow();
		
		virtual	bool QuitRequested();
		virtual void MessageReceived(BMessage* message);
		virtual void DispatchMessage( BMessage* msg, BHandler* handler );
		
		void SetCountdownMode( bool );
		void SetProgressMode( bool );
		void DoLogin();		

	private:
		void LoadLoginSettings();
		void SaveLoginSettings( bool saveNewUser=false );		
		void RefreshLangStrings();
		void ReloadHost();
	
		LoginView* logView;
		BitmapView* bview;
		LoginProgressView* progressView;
		LoginCountdownView* countView;
		BStringView* versionLabel;
};

//=====================================================================

#endif //LOGIN_BOX_H
