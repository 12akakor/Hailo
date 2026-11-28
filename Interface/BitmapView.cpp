#include "BitmapView.h"
#include <Application.h>
#include <Bitmap.h>
#include <Roster.h>
#include <Catalog.h>
#include "MiscStuff.h"
#include "Globals.h"
#include "Say.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "BitmapView"

BitmapView::BitmapView(BBitmap *bmap)
			   : BView("bitmap_view", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE){

	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	themap = bmap;
	bmbounds = themap->Bounds();
	urlMode = 0;
}


BitmapView::~BitmapView() {
	delete themap;
}


void BitmapView::Draw( BRect updateRect ) {

	// calculate the offsets to center the bitmap
	float LOffset = (Bounds().Width() - bmbounds.Width()) / 2;
	float TOffset = (Bounds().Height() - bmbounds.Height()) / 2;	

	// Make a new rect w/ those coordinates
	BRect drawRect( LOffset, TOffset, Bounds().Width() - LOffset, Bounds().Height() - TOffset );

	if ( Window()->Lock() )
	{
		DrawBitmap( themap, drawRect );
		Window()->Unlock();
	}
}


void BitmapView::SetURLMode( BString u, bool web ) {
	
	urlMode = web ? 1 : 2;
	url = u;
}


void BitmapView::MouseDown(BPoint point) {
	
	status_t result;
	uint32 mouseButtons = 0;

	if(Window()->CurrentMessage() != NULL)
		mouseButtons = Window()->CurrentMessage()->FindInt32("buttons");

	if(urlMode && mouseButtons & B_PRIMARY_MOUSE_BUTTON) {
	
		if( urlMode == 1 ) {
			char* link = url.LockBuffer(0);
			result = be_roster->Launch( "text/html", 1, &link );
			url.UnlockBuffer();
			if( (result != B_NO_ERROR) && (result != B_ALREADY_RUNNING) ) {
				windows->ShowMessage(B_TRANSLATE("There is no installed handler for 'text/html'."));
			}
		}
		
		if( urlMode == 2 ) {
			char* link = url.LockBuffer(0);
			result = be_roster->Launch( "text/x-email", 1, &link );
			url.UnlockBuffer();
			if( (result != B_NO_ERROR) && (result != B_ALREADY_RUNNING) ) {
				windows->ShowMessage(B_TRANSLATE("There is no installed handler for 'text/x-email'."));
			}
		}
	}
	
	BView::MouseDown(point);
}
