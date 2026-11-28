#include <Application.h>
#include <Alert.h>
#include <LayoutBuilder.h>
#include <ctype.h>
#include "HTMLStuff.h"
#include "DataSender.h"
#include "Globals.h"
#include "Say.h"

//=========================================================================

unsigned int HexStringToInt( char *cptr )
{
	unsigned int i, j = 0;
	while (cptr && *cptr && isxdigit(*cptr))
	{
		i = *cptr++ - '0';
		if (9 < i)
			i -= 7;
		j <<= 4;
		j |= (i & 0x0f);
	}
	return(j);
}

//=========================================================================

DataSenderWindow::DataSenderWindow( BRect frame )
					: BWindow(frame, "Send Arbitrary Data", B_TITLED_WINDOW, B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	// Set up the view
	genView = new DataSenderView();
	BLayoutBuilder::Group(this, B_VERTICAL)
		.Add(genView);

	genView->inputData->MakeFocus(true);
}

//-------------------------------------------------------------------------

DataSenderWindow::~DataSenderWindow() {

}

//-------------------------------------------------------------------------

bool DataSenderWindow::QuitRequested()
{
	return(true);
}

//-------------------------------------------------------------------------

void DataSenderWindow::MessageReceived(BMessage* message)
{
	switch(message->what)
	{
		case INPUTDATA_INVOKED:
			DoData( false );
			break;

		case INPUTSTRING_INVOKED:
			DoData( true );
			break;

		case CLEAR_ALL:
			data = "";
			DoData( true );
			break;

		case M_OK:
			DoSend();
			PostMessage( new BMessage(CLEAR_ALL) );
			break;

		default:
			BWindow::MessageReceived(message);
	}
}

//-------------------------------------------------------------------------

// the cancel function
void DataSenderWindow::DispatchMessage( BMessage* msg, BHandler* handler ) {

	// if it's a cancel key, post a B_CANCEL message
	if( msg->what == B_KEY_DOWN )
		if( msg->HasString("bytes") && msg->FindString("bytes")[0] == B_ESCAPE ) {
			PostMessage( new BMessage(B_CANCEL) );
			return;
		}

	// our work here is done... dispatch normally
	BWindow::DispatchMessage( msg, handler );
}

//-------------------------------------------------------------------------

void DataSenderWindow::DoSend() {

	if( !data.length() )
		return;

	// ask for permission
	BAlert* alert = new BAlert("title", "Are you sure you want to send this data?\n\n(Make SURE you know what you're doing... this is not average-user stuff, it's debug only!)", "Nope", "Yup", NULL, B_WIDTH_AS_USUAL, B_EVEN_SPACING, B_WARNING_ALERT);
	alert->SetShortcut( 0, B_ESCAPE );
	if( !alert->Go() )
		return;

	// go ahead
	BMessage* sndMessage = new BMessage(HAILO_SEND_ARBITRARY_DATA);
	sndMessage->AddData( "data", B_RAW_TYPE, (void*)data.c_ptr(), data.length() );
	net->PostMessage( sndMessage );
}

//-------------------------------------------------------------------------

void DataSenderWindow::DoData( bool which ) {

	char insText[50];
	char value[50];
	unsigned char theByte;
	short base = data.length();
	char* i;
	char* q;
	int l = 1;
	BString bigString;

	// get the string
	if( which ) {
		bigString = genView->inputString->Text();
		genView->inputString->SetText("");
	} else {
		bigString = genView->inputData->Text();
		genView->inputData->SetText("");
	}
	i = (char*)bigString.String();
	q = i;

	// do the string
	if( which ) {
		for( int f = 0; bigString.String()[f] && base < 2048; ++f ) {
			data << bigString.String()[f];
			isChar[base++] = true;
		}
	}

	// do the data
	else {
		if( i ) {
			while( *i && base < 2048 ) {
				if( *i == ',' ) {
					if( l > 0 ) {
						if( l > 49 ) l = 49;
						strncpy( value, q, l );
						value[l] = '\0';
						data << (unsigned char)HexStringToInt(value);
						isChar[base++] = false;
					}
					l = 0;
					q = i+1;
				}
				++i; ++l;
			}
			if( i != q && l > 0 && base < 2048 ) {
				if( l > 49 ) l = 49;
				BString tail( q, l );
				data << (unsigned char)HexStringToInt( tail.String() );
				isChar[base++] = false;
			}
		}
	}

	// clear it
	genView->sendData->SetText("");

	// put the data into the sendData view
	for( short i = 0; i < data.length(); ++i ) {

		// get the correct insertion offset
		int32 lastline = genView->sendData->CountLines();
		int32 offset = genView->sendData->OffsetAt( lastline );
		insText[1] = '\0';

		// get the byte and format it correctly
		theByte = data[i];
		if( isChar[i] )
			sprintf( insText, "'%c'", theByte );
		else
			sprintf( insText, "0x%X", theByte );

		// insert a tab, if needed
		if( offset != 1 ) {
			if( strlen(insText) < 4 )
				genView->sendData->Insert(offset, "		", 2);
			else
				genView->sendData->Insert(offset, "	", 1);
		}

		// insert the data
		genView->sendData->Insert(offset, insText, strlen(insText));
	}
}

//=========================================================================

DataSenderView::DataSenderView()
		   : BView("generic_input_view", B_WILL_DRAW)
{
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);

	BFont fixedFont = be_fixed_font;
	fixedFont.SetSize(be_fixed_font->Size() * 0.917);

	// make the send data view
	sendData = new BTextView(BRect(0, 0, 1, 300), "text_view", BRect(0, 0, 1, 300), B_FOLLOW_ALL_SIDES, B_WILL_DRAW);
	sendDataHolder = new BScrollView( "profholder", sendData, B_FOLLOW_NONE, 0, false, true );
	sendData->MakeEditable( false );
	sendData->SetFontAndColor(&fixedFont, B_FONT_ALL, NULL);
	sendData->SetExplicitMinSize(BSize(400 * be_plain_font->Size()/12, 150 * be_plain_font->Size()/12));

	// make the add data view
	inputData = new BTextControl("inputData", "Hex Data:", NULL, new BMessage(INPUTDATA_INVOKED));
	inputData->TextView()->SetFontAndColor(&fixedFont, B_FONT_ALL, NULL);

	// make the add string view
	inputString = new BTextControl("inputString", "String:", NULL, new BMessage(INPUTSTRING_INVOKED));

	// make the Clear button
	clearButton = new BButton("clearButton", "Clear", new BMessage(CLEAR_ALL));

	// make the OK button
	okButton = new BButton("okButton", "Send", new BMessage(M_OK));

	// make the cancel button
	cancelButton = new BButton("cancelButton", "Cancel", new BMessage(B_QUIT_REQUESTED));

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_HALF_ITEM_SPACING)
		.SetInsets(B_USE_HALF_ITEM_INSETS)
		.Add(sendDataHolder)
		.AddGrid(0, 0, 0)
			.Add(inputData->CreateLabelLayoutItem(), 0, 0)
			.Add(inputData->CreateTextViewLayoutItem(), 1, 0)
			.Add(inputString->CreateLabelLayoutItem(), 0, 1)
			.Add(inputString->CreateTextViewLayoutItem(), 1, 1)
		.End()
		.AddGroup(B_HORIZONTAL, B_USE_HALF_ITEM_SPACING)
			.AddGlue()
			.AddGlue()
			.Add(clearButton)
			.AddGlue()
			.Add(okButton)
			.Add(cancelButton)
		.End();
}

//=========================================================================
