#include <Application.h>
#include <Box.h>
#include <Button.h>
#include <stdlib.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include "Globals.h"
#include "StringView.h"
#include "ColorPicker.h"
#include "Say.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "ColorPicker"

//=========================================================================

ColorPickerWindow::ColorPickerWindow( BRect frame, const char* title, int id, BWindow* own )
	 				: BWindow(frame, title, B_TITLED_WINDOW,
					  B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	// Set up the view
	genView = new ColorPickerView();
	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.Add(genView);

	// other stuff
	SetFeel(B_MODAL_SUBSET_WINDOW_FEEL);
	owner = own;
	cid = id;
}

//-------------------------------------------------------------------------

ColorPickerWindow::~ColorPickerWindow() {
}

//-------------------------------------------------------------------------

bool ColorPickerWindow::QuitRequested()
{
	//be_app->PostMessage( new BMessage(B_QUIT_REQUESTED) );
	return(true);
}

//-------------------------------------------------------------------------

void ColorPickerWindow::MessageReceived(BMessage* message)
{
	switch(message->what)
	{
		case HAILO_CP_COLOR_CHANGED:
			genView->colPick->SetColor( genView->picker->ValueAsColor() );
			break;

		case B_OK:
			if( owner ) {
				rgb_color color = genView->picker->ValueAsColor();
				BMessage* msg = new BMessage(HAILO_NEW_COLOR_PICKED);
				msg->AddInt32( "cid", (int32)cid );
				msg->AddData( "color", B_RGB_COLOR_TYPE, &color, sizeof(rgb_color) );
				owner->PostMessage( msg );
			}
			PostMessage( new BMessage(B_QUIT_REQUESTED) );
			break;

		default:
			BWindow::MessageReceived(message);
	}
}

//-------------------------------------------------------------------------

// the cancel function
void ColorPickerWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// if it's a cancel key, post a B_CANCEL message
	if( msg->what == B_KEY_DOWN )
		if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ESCAPE ) {
			PostMessage( new BMessage(B_QUIT_REQUESTED) );
			return;
		}

	// our work here is done... dispatch normally
	BWindow::DispatchMessage( msg, handler );
}

//-------------------------------------------------------------------------

void ColorPickerWindow::SetTheColor( rgb_color clr ) {

	genView->picker->SetValue( clr );
	genView->colPick->SetColor( clr );
}

//=========================================================================

ColorPickerView::ColorPickerView()
		   : BView("generic_input_view", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);

	picker = new BColorControl(BPoint(0, 0), B_CELLS_32x8, 7, "colorpicker", new BMessage(HAILO_CP_COLOR_CHANGED));

	// make the colorview
	colPick = new ColorView(-1);

	// make the new button
	btnSave = new BButton("save", B_TRANSLATE("Save"), new BMessage(M_OK), B_NAVIGABLE | B_NAVIGABLE_JUMP | B_WILL_DRAW);
	btnSave->MakeDefault(true);
	btnCancel = new BButton("cancel", B_TRANSLATE("Cancel"), new BMessage(B_QUIT_REQUESTED), B_NAVIGABLE | B_WILL_DRAW);

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(picker)
		.Add(BLayoutBuilder::Group<>(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
			.Add(colPick)
			.AddGlue()
			.AddGlue()
			.Add(btnSave)
			.Add(btnCancel)
		);
}

