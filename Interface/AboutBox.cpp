#include <Application.h>
#include <Box.h>
#include <Button.h>
#include <stdlib.h>
#include <StringView.h>
#include <Roster.h>
#include <Box.h>
#include <ctype.h>
#include <Button.h>
#include <Catalog.h>
#include <Locale.h>
#include <LayoutBuilder.h>
#include "AboutBox.h"
#include "MiscStuff.h"
#include "constants.h"
#include "BitmapView.h"
#include "Globals.h"
#include "Say.h"
#include "LinkStringView.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "AboutBox"

//=====================================================

AboutWindow::AboutWindow( BRect frame )
	 				: SingleWindowBase( SW_ABOUT_BOX, frame, "About Hailo!", 
					  B_TITLED_WINDOW, B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	// Set up the view
	genView = new AboutView();
	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.Add(genView);
	
	// refresh the language strings
	RefreshLangStrings();
}

//-----------------------------------------------------

AboutWindow::~AboutWindow() {

}

//-----------------------------------------------------

void AboutWindow::MessageReceived(BMessage* message)
{
	switch(message->what)
	{
		case HAILO_REFRESH_LANG_STRINGS:
			RefreshLangStrings();
			break;

		default:
			BWindow::MessageReceived(message);
	}
}

//-----------------------------------------------------

// the cancel function
void AboutWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// if it's a cancel key, post a B_CANCEL message
	if( msg->what == B_KEY_DOWN ) {

		if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ESCAPE ) {
			PostMessage( new BMessage(B_QUIT_REQUESTED) );
			return;
		}
	}
	
	// our work here is done... dispatch normally
	BWindow::DispatchMessage( msg, handler );
}

//-----------------------------------------------------

void AboutWindow::RefreshLangStrings() {

	// get the current language
	BString lang;
	BLanguage* language;
	BString languageName;
	B_CATALOG->GetLanguage(&lang);
	BLocaleRoster::Default()->GetLanguage(lang, &language);
	language->GetNativeName(languageName);

	// make the translator name thang
	BString translatorLabel;
	translatorLabel = languageName;
	translatorLabel.Append( " - " );
	translatorLabel.Append(B_TRANSLATE("Translated by:"));

	// set the window title
	SetTitle(B_TRANSLATE("About Hailo!"));
	
	// set the other labels in the box
	dynamic_cast<BStringView*>(genView->ChildAt(1))->SetText(HailoVersion().String());
	dynamic_cast<BStringView*>(genView->ChildAt(5))->SetText(B_TRANSLATE("Major Contributors:"));
	dynamic_cast<BStringView*>(genView->ChildAt(7))->SetText(translatorLabel.String());
	dynamic_cast<BStringView*>(genView->ChildAt(8))->SetText(BString("   ").Append(B_TRANSLATE("[X-Translated-By]")).String());
	//dynamic_cast<BStringView*>(genView->ChildAt(..))->SetText(B_TRANSLATE("Home Page"));
	//dynamic_cast<BStringView*>(genView->ChildAt(..))->SetText(B_TRANSLATE("BeBits Page"));
	dynamic_cast<BButton*>(genView->ChildAt(10))->SetLabel(B_TRANSLATE("OK"));
	
	// if the language isn't english, give credit to the translator
	if(languageName == "English") {
		if(!genView->ChildAt(7)->IsHidden())
			genView->ChildAt(7)->Hide();
		if(!genView->ChildAt(8)->IsHidden())
			genView->ChildAt(8)->Hide();
	} else {
		if(genView->ChildAt(7)->IsHidden())
			genView->ChildAt(7)->Show();
		if(genView->ChildAt(8)->IsHidden())
			genView->ChildAt(8)->Show();
	}
}

//=========================================================================

AboutView::AboutView()
		   : BView("generic_input_view", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);

	// Set up the views
	BBitmap* mainlogo = NULL;
	GetBitmapFromResources(mainlogo, 42);
	BitmapView* bview = new BitmapView(mainlogo);
	bview->SetExplicitSize(BSize(189, 65));
	bview->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);

	// Hailo version
	BStringView* verSV = new BStringView("", HailoVersion().String());
	verSV->SetFont(be_plain_font);
	verSV->SetFontSize(be_plain_font->Size() * 0.75);
	verSV->SetAlignment(B_ALIGN_RIGHT);

	// main credits (that is, me!)
	BStringView* bySV = new BStringView("", "Niklas Poslovski");
	bySV->SetFont(be_bold_font);
	bySV->SetFontSize(be_bold_font->Size() * 1.25);

	BStringView* bySV2 = new BStringView("", "Greg Nichols");
	bySV2->SetFont(be_bold_font);
	bySV2->SetFontSize(be_bold_font->Size() * 1.25);

	BStringView* bySV3 = new BStringView("", "Kyle Donaldson");
	bySV3->SetFont(be_bold_font);
	bySV3->SetFontSize(be_bold_font->Size() * 1.25);

	// other code contributors title
	BStringView* majorSV = new BStringView("", "Major contributors:");
	majorSV->SetFont(be_bold_font);

	// major code contributors text
	BStringView* tempSV = new BStringView("", "   Sean Heber, Justin Mierta");
	tempSV->SetFont(be_plain_font);
	tempSV->SetFontSize(be_plain_font->Size() * 0.917);

	// translated by...
	BStringView* transSV = new BStringView("", "Translated by:");
	transSV->SetFont(be_bold_font);
	transSV->Hide();

	// and the name of the translator
	BStringView* transSV2 = new BStringView("", "   Bob Joneski");
	transSV2->SetFont(be_plain_font);
	transSV2->SetFontSize(be_plain_font->Size() * 0.917);
	transSV2->Hide();

/*	// home page link
	LinkStringView* tempSV2 = new LinkStringView("", "Hailo! Home Page");
	tempSV2->SetURLMode("https://github.com/12akakor/Hailo", true);
	tempSV2->SetFont(be_plain_font);
	tempSV2->SetFontSize(be_plain_font->Size() * 0.917);

	// BeBits app page link
	LinkStringView* tempSV3 = new LinkStringView("", "Hailo! page on BeBits");
	tempSV3->SetURLMode("http://www.bebits.com/app/1", true);
	tempSV3->SetFont(be_plain_font);
	tempSV3->SetFontSize(be_plain_font->Size() * 0.917);*/

	// Support email link
	LinkStringView* tempSV4 = new LinkStringView("", "support@nikisoft.one");
	tempSV4->SetURLMode("mailto:support@nikisoft.one", false);
	tempSV4->SetFont(be_plain_font);
	tempSV4->SetFontSize(be_plain_font->Size() * 0.917);

/*	// Set up "Get it at BeBits" logo
	GetBitmapFromResources( mainlogo, 8294 );
	bframe = BRect(0,0,49,62);
	bframe.OffsetTo( 145, 175 );
	bview = new BitmapView( bframe, mainlogo );
	bview->SetURLMode( "http://www.bebits.com/app/1", true );*/

	// and finally, the OK button
	BButton* OKButton = new BButton("loginbutton", "Close", new BMessage(B_QUIT_REQUESTED));
	OKButton->SetExplicitAlignment(BAlignment(B_ALIGN_RIGHT, B_ALIGN_VERTICAL_CENTER));
	OKButton->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(bview)
		.Add(verSV)
		.Add(bySV)
		.Add(bySV2)
		.Add(bySV3)
		.Add(majorSV)
		.Add(tempSV)
		.Add(transSV)
		.Add(transSV2)
		.AddStrut(be_plain_font->Size() * 2)
		.Add(tempSV4)
		.AddStrut(be_plain_font->Size() * 0.5)
		.Add(OKButton)
		.SetInsets(B_USE_HALF_ITEM_INSETS);
}

//=========================================================================
