#include "GStatusView.h"

#include <string.h>

//=========================================================================

GStatusView::GStatusView(const char* msg)
		   : BView("GStatusView", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	strcpy( showString, msg );
	spinner = NULL;
}

//-------------------------------------------------------------------------

GStatusView::~GStatusView() {
	SetSpinner(false);
}

//-------------------------------------------------------------------------

void GStatusView::Draw( BRect ) {

	BRect frame = Bounds();

	SetHighColor( 156, 154, 156 );		// dark grey
	BPoint start = frame.LeftTop();
	BPoint end = frame.RightTop();
	StrokeLine( start, end );

	SetHighUIColor(B_PANEL_TEXT_COLOR);
	SetLowUIColor(B_PANEL_BACKGROUND_COLOR);
	SetFont(be_plain_font);
	SetFontSize(be_plain_font->Size() * 0.917);

	if( spinner )
		MovePenTo(frame.left + be_plain_font->Size()*4 + 4, frame.bottom-be_plain_font->Size()/6);
	else
		MovePenTo(frame.left + 4, frame.bottom-be_plain_font->Size()/6);

	DrawString( showString );
}

//-------------------------------------------------------------------------

void GStatusView::MouseDown( BPoint point ) {

	BView::MouseDown( point );
}

//-------------------------------------------------------------------------

void GStatusView::SetMessage( char* msg ) {
	strcpy( showString, msg );
	Invalidate();
}

//-------------------------------------------------------------------------

void GStatusView::AttachedToWindow() {
	if( spinner )
		spinner->Start();
}

//-------------------------------------------------------------------------

void GStatusView::SetSpinner( bool on ) {

	// The spinner is a feisty little beast and prone to crashes...
	// just to be safe, recreate it every time we need it
	if( on ) {
		BRect frame = Bounds();
		// make the spinner
		spinner = new BarberPole(BRect(4, 4, be_plain_font->Size()*4, frame.bottom-2), "spinner", B_FOLLOW_LEFT | B_FOLLOW_TOP, B_WILL_DRAW);
		spinner->SetHighColor(0,128,0);
		AddChild( spinner );
		if( Window() )
			spinner->Start();
	}

	// if it's not needed, delete it
	else {
		if( spinner ) {
			spinner->Stop();
			spinner->RemoveSelf();
			delete spinner;
			spinner = 0;
		}
	}
}

//=========================================================================
