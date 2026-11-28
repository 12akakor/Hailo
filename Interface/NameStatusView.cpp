#include <stdio.h>
#include <Catalog.h>
#include "NameStatusView.h"
#include "Say.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "NameStatusView"

//=====================================================

NameStatusView::NameStatusView()
			  : BView("BuddyListStatus", B_WILL_DRAW)
{
	wLevel = 0;
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetAway(false);
	
	rFont = be_plain_font;
	rFont.SetFamilyAndStyle( "Swis721 BT", "Roman" );
	rFont.SetSize(be_plain_font->Size() * 0.917);
	bFont = be_bold_font;
	bFont.SetFamilyAndStyle( "Swis721 BT", "Roman" );
	bFont.SetFace(B_BOLD_FACE);
	bFont.SetSize(be_bold_font->Size() * 0.917);
	SetFont( &rFont );
}

//-----------------------------------------------------

NameStatusView::~NameStatusView() {
}

//-----------------------------------------------------

void NameStatusView::SetTempString( BString ts ) {
	if( tempString == ts )
		return;
	tempString = ts;
	if( Window() )
		Invalidate();
}

//-----------------------------------------------------

void NameStatusView::Draw( BRect ) {

	BRect frame = Bounds();

	if( !away ) {
		SetHighUIColor(B_CONTROL_BORDER_COLOR);
		BPoint start = frame.LeftTop();
		BPoint end = frame.RightTop();
		StrokeLine( start, end );
		
		SetHighUIColor(B_PANEL_TEXT_COLOR);
		SetLowUIColor(B_PANEL_BACKGROUND_COLOR);
		
		MovePenTo(frame.left + 4, frame.bottom-rFont.Size()/6);
		
		if( tempString.Length() )
			DrawString( tempString.String() );
		else
			DrawString( displayString.String() );
	} 
	
	else {
		SetHighUIColor(B_CONTROL_BORDER_COLOR);
		BPoint start = frame.LeftTop();
		BPoint end = frame.RightTop();
		StrokeLine( start, end );
		
		SetHighUIColor(B_PANEL_TEXT_COLOR);
		SetLowUIColor(B_STATUS_BAR_COLOR);
		
		MovePenTo(frame.left + 4, frame.bottom-bFont.Size()/6);
		
		if( tempString.Length() ) {
			SetFont( &rFont );
			DrawString( tempString.String() );
		} else {
			SetFont( &bFont );
			DrawString(B_TRANSLATE("You are in away mode."));
		}
	}
}

//-----------------------------------------------------

void NameStatusView::SetAway( bool aw ) {

	if( away == aw )
		return;

	away = aw;
	if( away )
		SetViewUIColor(B_STATUS_BAR_COLOR);
	else
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	
	if( Window() )
		Invalidate();
}

//-----------------------------------------------------

void NameStatusView::SetName(User name) {

	if( name == myName )
		return;

	myName = name;
	displayString = myName.Username();
	if( wLevel ) {
		char nums[10];
		sprintf( nums, "%u", wLevel );
		displayString += BString("  (");
		displayString += BString(nums);
		displayString += BString("%)");
	}
	
	if( Window() )
		Invalidate();
}

//-----------------------------------------------------

void NameStatusView::SetWarningLevel( unsigned short wl ) {

	if( wLevel == wl )
		return;

	wLevel = wl;
	displayString = myName.Username();
	if( wLevel ) {
		char nums[10];
		sprintf( nums, "%u", wLevel );
		displayString += BString("  (");
		displayString += BString(nums);
		displayString += BString("%)");
	}
	
	if( Window() )
		Invalidate();
}

//-----------------------------------------------------
