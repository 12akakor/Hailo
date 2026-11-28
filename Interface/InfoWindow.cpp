#include <Application.h>
#include <Box.h>
#include <stdio.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include <ControlLook.h>
#include "Say.h"
#include "InfoWindow.h"
#include "PeopleEdit.h"
#include "MiscStuff.h"
#include "Globals.h"
#include "HTMLStuff.h"
#include "constants.h"
#include "Linkify.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "InfoWindow"

#define LangWithSuffix(x,y) BString(BString(B_TRANSLATE(x)).Append(BString(y))).String()

//-----------------------------------------------------

InfoWindow::InfoWindow( BRect frame, User uName )
				: BWindow(frame, "", B_TITLED_WINDOW, B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	char windowTitle[DISPLAY_NAME_MAX+50];
	userName = uName;

	// Make the message to request the info
	BMessage* infMessage = new BMessage( HAILO_GET_USER_INFO );
	infMessage->AddString( "userid", uName.UserString() );

	// do some name stuff
	sprintf( windowTitle, "%s: %s", B_TRANSLATE("User Info"), uName.UserString() );
	SetTitle( windowTitle );

	// invoke the instantiation routine to create a new view 
	iView = new InfoView(users->IsABuddy(uName), "InfoView", infMessage, users->GetBuddyEncoding(uName));

	// make the stats view
	statView = new GStatusView((char*)LangWithSuffix("Waiting for user information", B_UTF8_ELLIPSIS));
	statView->SetExplicitSize(BSize(B_SIZE_UNSET, be_control_look->GetScrollBarWidth(B_HORIZONTAL)));
	statView->SetSpinner(true);

	// Create the window layout
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(iView)
		.Add(statView);
	
	// Tell the main app that the window has been opened
	BMessage* sendMessage = new BMessage( HAILO_IM_WINDOW_OPENED );
	sendMessage->AddInt32( "wtype", (int32)USER_INFO_TYPE );
	sendMessage->AddString( "userid", uName.UserString() );
	sendMessage->AddPointer( "new_window", this );
	PostAppMessage( sendMessage );
	
	gotInfo = false;
	gotAway = false;
	needsAway = false;
	askedAway = false;
	
	// get all the language stuff taken care of
	RefreshLangStrings();
}

//-----------------------------------------------------

void InfoWindow::RefreshLangStrings() {

	iView->label1->SetText((char*)LangWithSuffix("User Class", ":"));
	iView->label3->SetText((char*)LangWithSuffix("Member Since", ":"));
	iView->label5->SetText((char*)LangWithSuffix("Online Time", ":"));
	iView->label7->SetText((char*)LangWithSuffix("Warning Level", ":"));
	if( iView->statNotIdle )
		iView->label9->SetText((char*)LangWithSuffix("Status", ":"));
	else
		iView->label9->SetText((char*)LangWithSuffix("Idle Time", ":"));
	iView->infoBox->SetLabel(B_TRANSLATE("User Info"));
	iView->profileLabel->SetText(B_TRANSLATE("Profile:"));
	iView->awayLabel->SetText(B_TRANSLATE("Away Message:"));
}

//-----------------------------------------------------

bool InfoWindow::QuitRequested()
{
	// Tell the main app that the window has been closed
	BMessage* sendMessage = new BMessage( HAILO_IM_WINDOW_CLOSED );
	sendMessage->AddInt32( "wtype", (int32)USER_INFO_TYPE );
	sendMessage->AddString( "userid", userName.UserString() );
	PostAppMessage( sendMessage );
	
	return true;
}

//-----------------------------------------------------

void InfoWindow::AskAway() {

	BMessage* awMsg = new BMessage(HAILO_GET_AWAY_INFO);
	awMsg->AddString( "userid", userName.UserString() );
	PostAppMessage( awMsg );
	askedAway = true;
}

//-----------------------------------------------------

void InfoWindow::MessageReceived( BMessage* msg ) {

	switch( msg->what ) {
	
		case HAILO_UPDATE_INFO:
			iView->UpdateDisplay( msg );
			gotInfo = true;
			needsAway = needsAway || (msg->HasBool("away") && msg->FindBool("away"));
			if( needsAway && !askedAway )
				AskAway();
			if( needsAway && !gotAway )
				statView->SetMessage((char*)LangWithSuffix("Waiting for away message", B_UTF8_ELLIPSIS));
			else {
				statView->SetMessage((char*)B_TRANSLATE("Successfully received user information."));
				statView->SetSpinner(false);
			}
			iView->Invalidate();
			break;
			
		case HAILO_UPDATE_AWAY_INFO:
			if( gotInfo ) {
				statView->SetMessage((char*)B_TRANSLATE("Successfully received user information."));
				statView->SetSpinner(false);
			} else
				statView->SetMessage((char*)LangWithSuffix("Waiting for user information", B_UTF8_ELLIPSIS));
			EnableAwayMode();
			iView->UpdateAwayDisplay( msg );
			iView->Invalidate();
			gotAway = true;
			break;

		case B_CANCEL:
		case HAILO_CLOSE_WINDOW:
			QuitRequested();
			Close();
			break;
			
		case HAILO_UPDATE_NAME_FORMAT:
			userName = User(msg->FindString("userid"));
			break;
			
		case HAILO_ADD_BUDDY:
			AddPerson();
			break;

		case HAILO_REFRESH_LANG_STRINGS:
			RefreshLangStrings();
			break;

		default:
			BWindow::MessageReceived( msg );
			break;
	}
}

//-----------------------------------------------------

// the cancel function
void InfoWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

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

void InfoWindow::AddPerson() {
 	
 	// open the "add buddy" window
 	windows->MakeAddBuddyWindow( userName, this, true );
}

//-----------------------------------------------------

void InfoWindow::EnableAwayMode() {
	// make some elements visible
	iView->awayLabel->Show();
	iView->awayHolder->Show();
}

//=====================================================

InfoView::InfoView(bool isBud, const char *name, BMessage* rqm, uint32 enc)
		   : BView(name, B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);
	reqMsg = rqm;
	isBuddy = isBud;
	encoding = enc;
	statNotIdle = true;
}

//-----------------------------------------------------

void InfoView::AttachedToWindow() {

	bool isAway = false;

	BFont chatFont;

	// make the box
	infoBox = new BBox("info_box");
	infoBox->SetLabel("User Info");
	infoBox->SetExplicitMinSize(BSize(300 * be_plain_font->Size()/12, B_SIZE_UNSET));

	// make lots of labels
	label1 = new BStringView("label1", "User Class:");
	label1->SetFont(be_bold_font);
	label1->SetFontSize(be_bold_font->Size() * 0.917);

	label2 = new BStringView("label2", "--");
	label2->SetFont(be_plain_font);
	label2->SetFontSize(be_plain_font->Size() * 0.917);
	
	label3 = new BStringView("label3", "Member Since:");
	label3->SetFont(be_bold_font);
	label3->SetFontSize(be_bold_font->Size() * 0.917);

	label4 = new BStringView("label4", "--");
	label4->SetFont(be_plain_font);
	label4->SetFontSize(be_plain_font->Size() * 0.917);
	
	label5 = new BStringView("label5", "Online Time:");
	label5->SetFont(be_bold_font);
	label5->SetFontSize(be_bold_font->Size() * 0.917);

	label6 = new BStringView("label6", "--");
	label6->SetFont(be_plain_font);
	label6->SetFontSize(be_plain_font->Size() * 0.917);
	
	label7 = new BStringView("label7", "Warning Level:");
	label7->SetFont(be_bold_font);
	label7->SetFontSize(be_bold_font->Size() * 0.917);

	label8 = new BStringView("label8", "--");
	label8->SetFont(be_plain_font);
	label8->SetFontSize(be_plain_font->Size() * 0.917);

	label9 = new BStringView("label9", "Status:");
	label9->SetFont(be_bold_font);
	label9->SetFontSize(be_bold_font->Size() * 0.917);

	label10 = new BStringView("label10", "--");
	label10->SetFont(be_plain_font);
	label10->SetFontSize(be_plain_font->Size() * 0.917);

	BLayoutBuilder::Grid<>(infoBox, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_BIG_INSETS, B_USE_BIG_INSETS, B_USE_BIG_INSETS, B_USE_ITEM_INSETS)
		.Add(label1, 0, 0)
		.Add(label2, 1, 0)
		.Add(label3, 0, 1)
		.Add(label4, 1, 1)
		.Add(label5, 0, 2)
		.Add(label6, 1, 2)
		.Add(label7, 0, 3)
		.Add(label8, 1, 3)
		.Add(label9, 0, 4)
		.Add(label10, 1, 4);

	// make the away label
	awayLabel = new BStringView("awaylabel", "Away Message:");
	awayLabel->SetFont(be_bold_font);
	if(!isAway)
		awayLabel->Hide();

	// make the textview
	awaymessage = new FancyTextView(BRect(0, 0, 1, 300), "text_view", BRect(0, 0, 1, 300), B_FOLLOW_ALL);
	awaymessage->SetExplicitMinSize(BSize(B_SIZE_UNSET, 70 * be_plain_font->Size()/12));
	awayHolder = new BScrollView( "profholder", awaymessage, B_FOLLOW_NONE, 0, false, true ); 
	if(!isAway)
		awayHolder->Hide();

	// Whew... make the profile label
	profileLabel = new BStringView("proflabel", "Profile:");
	profileLabel->SetFont(be_bold_font);
	
	// make the textview
	profile = new FancyTextView(BRect(0, 0, 1, 300), "text_view", BRect(0, 0, 1, 300), B_FOLLOW_ALL);
	profile->SetExplicitMinSize(BSize(B_SIZE_UNSET, 70 * be_plain_font->Size()/12));
	profHolder = new BScrollView( "profholder", profile, B_FOLLOW_NONE, 0, false, true ); 
	
	// Set the textview's base font and attributes
	rgb_color chatColor = ui_color(B_DOCUMENT_TEXT_COLOR);
	profile->SetBaseFontAndColor(chatFont, chatColor);
	profile->MakeEditable( false );
	profile->SetStylable( true );
	profile->SetAutoScrollEnabled( false );
	awaymessage->SetBaseFontAndColor(chatFont, chatColor);
	awaymessage->MakeEditable( false );
	awaymessage->SetStylable( true );
	awaymessage->SetAutoScrollEnabled( false );
	
	// make some buttons
	addToListButton = new BButton("add", B_TRANSLATE("Add to Buddy List"), new BMessage(HAILO_ADD_BUDDY));
	addToListButton->SetEnabled( !isBuddy );
	
	closeButton = new BButton("close", B_TRANSLATE("Close"), new BMessage(HAILO_CLOSE_WINDOW));
	closeButton->MakeDefault( true );

	// create the layout
	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(infoBox)
		.Add(profileLabel)
		.Add(profHolder)
		.Add(awayLabel)
		.Add(awayHolder)
		.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
			.Add(addToListButton)
			.AddGlue()
			.Add(closeButton)
		.End();
	
	profile->MakeEditable( false );
	profile->SetStylable( true );
	
	// finally, send the message
	PostAppMessage( reqMsg );
}

//-----------------------------------------------------

void InfoView::UpdateAwayDisplay( BMessage* message ) {

	// away message
	if( message->HasString("away_message" ) ) {

		HTMLParser parse;
		styleList styles;	
		BString origMsg = BString((char*)message->FindString("away_message"));

		// translate it into UTF-8
		origMsg = ConvertToUTF8( origMsg, encoding );

		// handle the away message variables
		client->ReplaceTagVars( origMsg );

		// automatically link the web and mail addresses that weren't linked
		Linkify( origMsg );

		// Now parse the bad boy and display the results
		awaymessage->SetText("");
		awaymessage->ClearInsertStuff();
		awaymessage->ResetFontToBase();
		parse.Parse( const_cast<char*>(origMsg.String()) );
		styles = parse.Styles();
		if(styles.bgColor.R() == 255 && styles.bgColor.G() == 255 && styles.bgColor.B() == 255)
			awaymessage->SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
		else
			awaymessage->SetViewColor(styles.bgColor.R(), styles.bgColor.G(), styles.bgColor.B());
		awaymessage->Invalidate();
		awaymessage->AddStyledText( parse.ParsedString(), styles );
		styles.Clear();
		awaymessage->AddStatement();
	} 
}

//-----------------------------------------------------

void InfoView::UpdateDisplay( BMessage* message ) {
	
	time_t *membersince;
	char theTime[100], stemp[100];
	BString origProfile;
	unsigned idletime;
	ssize_t size;
	bool away = false;
	
	// away?
	if( message->HasBool("away") && message->FindBool("away") )
		away = true;
	
	// username
	if( message->HasString("userid") ) {
		
		BMessage* msg = new BMessage(HAILO_UPDATE_NAME_FORMAT);
		msg->AddString("userid", message->FindString("userid"));
		Window()->PostMessage( msg );
		
		char windowTitle[DISPLAY_NAME_MAX+35];
		sprintf(windowTitle, "%s: %s", B_TRANSLATE("User Info"), message->FindString("userid"));
		if( away ) {
			strcat( windowTitle, "  (" );
			strcat(windowTitle, B_TRANSLATE("Away"));
			strcat( windowTitle, ")" );
		}
		Window()->SetTitle( windowTitle );
	}

	// user class
	if( message->HasString("userclass") ) {
		label2->SetText( message->FindString( "userclass" ) );
		printf( "IW: userclass done.\n" );
		fflush(stdout);
	}

	// member since
	if( message->HasData("membersince", B_TIME_TYPE) ) {
		message->FindData( "membersince", B_TIME_TYPE, (const void**)(&membersince), &size );
		strftime( theTime, 100, "%B %e, %Y", localtime(membersince) );
		label4->SetText( theTime );
	}
	
	// onsince	
	/*if( message->HasData("onsince", B_TIME_TYPE) ) {
	
		message->FindData( "onsince", B_TIME_TYPE, (const void**)(&onsince), &size );
		MakeElapsedTimeString( *onsince, theTime );
		label6->SetText( theTime );
	}*/
	
	// session length
	if( message->HasInt32("sessionlen") ) { 
		MakeElapsedTimeString( message->FindInt32("sessionlen"), theTime );
		label6->SetText( theTime );
	}
	
	// warning level
	if( message->HasInt32("warninglevel") ) {
		sprintf( stemp, "%u%%", (unsigned)(message->FindInt32("warninglevel")) );
		label8->SetText( stemp );
	}
	
	// idle time
	if( message->HasInt32( "idletime" ) ) {
		idletime = (unsigned)message->FindInt32("idletime");
		if( idletime ) {
			label9->SetText((char*)LangWithSuffix("Idle Time", ":"));
			MakeElapsedTimeString( (idletime*60), stemp );
			label10->SetText( stemp );
			statNotIdle = false;
		} else {
			label10->SetText(B_TRANSLATE("Active"));
		}
	}
		
	// profile
	if( message->HasString("profile" ) )
		origProfile = BString((char*)message->FindString("profile"));

	if( origProfile.Length() ) {
		HTMLParser parse;
		styleList styles;

		// first, convert it to UTF-8
		origProfile = ConvertToUTF8( origProfile, encoding );

		// handle the away message variables
		client->ReplaceTagVars( origProfile );
		
		// automatically link the web and mail addresses that weren't linked
		Linkify( origProfile );

		profile->SetText("");
		profile->ClearInsertStuff();
		profile->ResetFontToBase();
		parse.Parse( const_cast<char*>(origProfile.String()) );
		styles = parse.Styles();
		if(styles.bgColor.R() == 255 && styles.bgColor.G() == 255 && styles.bgColor.B() == 255)
			profile->SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
		else
			profile->SetViewColor(styles.bgColor.R(), styles.bgColor.G(), styles.bgColor.B());
		profile->Invalidate();
		profile->AddStyledText( parse.ParsedString(), styles );
		styles.Clear();
		profile->AddStatement();
	} 
	
	// put up a generic "no profile" message
	else
		profile->SetText(B_TRANSLATE("There is no profile for this user."));
	BView::Invalidate();
}

//=====================================================


