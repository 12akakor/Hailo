#include <Application.h>
#include <Box.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include "GenericInput.h"
#include "Say.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "GenericInput"

//=========================================================================

GenericInputWindow::GenericInputWindow( BRect frame, char* title, char* name, BMessage* msg, BWindow* window,
										char* initial, int maxLen, const char* fname, const char* OK, const char* Cancel )
					: BWindow(frame, "", B_TITLED_WINDOW, B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS),
	 				  BInvoker( msg, window )
{
	// window feel stuff
	SetFeel( B_MODAL_SUBSET_WINDOW_FEEL );
	AddToSubset( window );
	
	// use the constructor parameters
	sndMessage = msg;
	SetTitle( title );
	strcpy( fieldName, fname );

	// Set up the view
	genView = new GenericInputView();
	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.Add(genView);
	
	// set up the label
	label = new BStringView("", name );
	label->SetFont(be_bold_font);
	label->SetFontSize(be_bold_font->Size() * 0.917);

	// set up the edit control
	personName = new BTextControl("gen_in", "", "", NULL );
	personName->SetExplicitMinSize(BSize(220 * be_plain_font->Size()/12, B_SIZE_UNSET));
	if( initial )
		personName->SetText( initial );
	if( maxLen )
		personName->TextView()->SetMaxBytes( maxLen );
	
	/* Disabled - Not used anywhere right now, and needs refactoring if needed at all.
	// Now call the function that will let derived classes add extra controls if they want
	MakeExtraControls( genView, extra );
	if( extra ) {
		genView->ResizeBy( 0, extra );
		ResizeBy( 0, extra );
		btnRect.OffsetBy( 0, extra );
	}*/

	// Make the groovy little line
	BBox* divider = new BBox("divider", B_WILL_DRAW | B_FRAME_EVENTS, B_FANCY_BORDER);
	divider->SetExplicitMaxSize(BSize(B_SIZE_UNSET, 2));
	
	// adjust the OK/Cancel buttons for language independence
	BString okLabel = BString(OK);
	BString cancelLabel = BString(Cancel);
	if( okLabel == BString("--[iOK]--") )
		okLabel = B_TRANSLATE("OK");
	if( cancelLabel == BString("--[iCANCEL]--") )
		cancelLabel = B_TRANSLATE("Cancel");
		
	// Make the Save and Cancel buttons
	SaveButton = new BButton("savebutton", okLabel.String(), new BMessage((uint32)B_OK));
	SaveButton->MakeDefault( true );
	CancelButton = new BButton("cancelbutton", cancelLabel.String(), new BMessage(B_CANCEL));

	BLayoutBuilder::Group<>(genView, B_VERTICAL, 0)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(label)
		.Add(personName)
		.AddGroup(B_VERTICAL, 0)
			.SetInsets(be_plain_font->Size()/4, be_plain_font->Size()/4, be_plain_font->Size()/4, be_plain_font->Size()/4)
			.Add(divider)
		.End()
		.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
			.AddGlue()
			.Add(SaveButton)
			.Add(CancelButton)
		.End();

	// set focus to the text field
	personName->MakeFocus(true);
}

//-------------------------------------------------------------------------

GenericInputWindow::~GenericInputWindow() {

}

//-------------------------------------------------------------------------

/*void GenericInputWindow::MakeExtraControls( BView* view, unsigned int& extraHeight ) {
	extraHeight = 0;
}*/

//-------------------------------------------------------------------------

bool GenericInputWindow::QuitRequested()
{
	return(true);
}

//-------------------------------------------------------------------------

void GenericInputWindow::MessageReceived(BMessage* message)
{
	switch(message->what)
	{
		case B_OK:
			Save();	
			if(sndMessage) {
				Invoke(sndMessage);
			}
			
		case B_CANCEL:
			Close();
			break;

		default:
			BWindow::MessageReceived(message);
	}
}

//-------------------------------------------------------------------------

void GenericInputWindow::Save() {

	if( sndMessage ) {
		sndMessage->AddString( fieldName, personName->Text() );
	}
}

//-------------------------------------------------------------------------

// the cancel function
void GenericInputWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// if it's a cancel key, post a B_CANCEL message
	if( msg->what == B_KEY_DOWN )
		if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ESCAPE ) {
			PostMessage( new BMessage(B_CANCEL) );
			return;
		}
	
	// our work here is done... dispatch normally
	BWindow::DispatchMessage( msg, handler );
}

//=========================================================================

GenericInputView::GenericInputView()
		   : BView("generic_input_view", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	SetHighUIColor(B_PANEL_TEXT_COLOR);
}
