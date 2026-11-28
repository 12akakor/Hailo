#include <Catalog.h>
#include <Roster.h>
#include <Window.h>
#include "Globals.h"
#include "LinkStringView.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "LinkStringView"

//=====================================================

LinkStringView::LinkStringView(const char* name, const char* text)
			: BStringView(name, text)
{
	urlMode = 0;
}

//-----------------------------------------------------

void LinkStringView::Draw(BRect updateRect) {
	SetHighColor(ui_color(B_LINK_TEXT_COLOR));
	BStringView::Draw(updateRect);
}

//-----------------------------------------------------

void LinkStringView::MouseDown(BPoint point) {

	status_t result;
	uint32 mouseButtons = 0;

	if(Window()->CurrentMessage() != NULL)
		mouseButtons = Window()->CurrentMessage()->FindInt32("buttons");

	if(urlMode && mouseButtons & B_PRIMARY_MOUSE_BUTTON) {

		if(urlMode == 1) {
			char* link = url.LockBuffer(0);
			result = be_roster->Launch("text/html", 1, &link);
			url.UnlockBuffer();
			if((result != B_NO_ERROR) && (result != B_ALREADY_RUNNING)) {
				windows->ShowMessage(B_TRANSLATE("There is no installed handler for 'text/html'."));
			}
		}

		if(urlMode == 2) {
			char* link = url.LockBuffer(0);
			result = be_roster->Launch("text/x-email", 1, &link);
			url.UnlockBuffer();
			if((result != B_NO_ERROR) && (result != B_ALREADY_RUNNING)) {
				windows->ShowMessage(B_TRANSLATE("There is no installed handler for 'text/x-email'."));
			}
		}
	}

	BView::MouseDown(point);
}

//-----------------------------------------------------

void LinkStringView::SetURLMode(BString u, bool web) {
	urlMode = web ? 1 : 2;
	url = u;
}

//-----------------------------------------------------
