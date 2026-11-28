#include "HTMLView.h"
#include <Application.h>
#include <Alert.h>
#include <String.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "constants.h"
#include "Say.h"
#include "GenList.h"

//----------------------------------------------------------------------------------------

HTMLView::HTMLView( bool mode, BRect frame, const char *name, BRect textRect, uint32 resizingMode, uint32 flags )
		: BTextView( frame, name, textRect, resizingMode, flags )
{
	SetViewUIColor(B_DOCUMENT_BACKGROUND_COLOR);
	TypeMode = mode;
	insertstyle.offset = 0;
	message = NULL;
	Empty = true;
	urlOn = false;
	showFontColorSizes = true;
	beingDragged = false;
};

//----------------------------------------------------------------------------------------

void HTMLView::SetBeingDragged( bool bd ) {
	beingDragged = bd;
}

//----------------------------------------------------------------------------------------

void HTMLView::MouseMoved( BPoint where, uint32 code, const BMessage *msg ) {
	
	if( !beingDragged ) {
		BView::MouseMoved( where, code, msg );
		if( code == B_EXITED_VIEW )
			be_app->SetCursor(B_HAND_CURSOR);
	}
}

//----------------------------------------------------------------------------------------

void HTMLView::SetBaseFontAndColor( BFont& font, rgb_color& color, bool SetNow ) {
	baseFont = font;
	baseColor = color;
	if( SetNow ) {
		insertstyle.font = font;
		insertstyle.color = color;
		SetFontAndColor( &font, B_FONT_ALL, &color );
	}
}

//----------------------------------------------------------------------------------------

// use later to do on-the-fly formatting, perhaps HTML?
void HTMLView::InsertText( const char *text, int32 length, int32 offset, const text_run_array *runs ) {
	Window()->PostMessage( new BMessage(TEXT_WAS_MODIFIED) );
	BTextView::InsertText( text, length, offset, runs );
}

//----------------------------------------------------------------------------------------

void HTMLView::DeleteText( int32 start, int32 finish ) {
	Window()->PostMessage( new BMessage(TEXT_WAS_MODIFIED) );
	BTextView::DeleteText( start, finish );
}

//----------------------------------------------------------------------------------------

void HTMLView::SetFontAndColor(const BFont* font, uint32 mode, const rgb_color* color) {
	BTextView::SetFontAndColor(font, mode, color);
}

//----------------------------------------------------------------------------------------

void HTMLView::SetFontAndColor(int32 start, int32 finish, const BFont* font, uint32 mode, const rgb_color* color) {
	BTextView::SetFontAndColor(start, finish, font, mode, color);
}

//----------------------------------------------------------------------------------------

void HTMLView::SetRunArray(int32 start, int32 finish, const text_run_array* runs) {
	BTextView::SetRunArray(start, finish, runs);
}

//----------------------------------------------------------------------------------------

void HTMLView::SetFontAttribute( int32 attrib, bool state ) {
		
	uint16 curMask = insertstyle.font.Face();
	if( state )
		curMask = ((curMask & B_REGULAR_FACE) ? 0 : curMask) | attrib;
	else
		curMask = (curMask == attrib) ? B_REGULAR_FACE : curMask & (~attrib);			
	insertstyle.font.SetFace( curMask );
	styleChanged = true;
}

//----------------------------------------------------------------------------------------

void HTMLView::SetFontColor( rgb_color color ) {
	insertstyle.color = color;
	styleChanged = true;	
}

//----------------------------------------------------------------------------------------

void HTMLView::SetFontSize( int32 size ) {
	insertstyle.font.SetSize( (float)size );
	styleChanged = true;
}

//----------------------------------------------------------------------------------------

void HTMLView::SetFontColor( int32 r, int32 g, int32 b ) {
	rgb_color newColor;
	newColor.set_to(r, g, b);
	insertstyle.color = newColor;
	styleChanged = true;
}

//----------------------------------------------------------------------------------------

void HTMLView::SetFontFamily(const char* family) {
	insertstyle.font.SetFamilyAndStyle(family, NULL);
	styleChanged = true;
}

//----------------------------------------------------------------------------------------

void HTMLView::InsertHTMLText( const char* text ) {

	// Add the style to the list (if it has changed)
	if( styleChanged ) {
		insertstyle.offset = curOffset + (int)!Empty;	// if first line, dont add 1
		insertStyles.Add( insertstyle );
		styleChanged = false;
	}
	
	// "add" the text (to the internal array, anyway)
	curOffset += strlen( text );
	strcat( insertText, text );		
}

//----------------------------------------------------------------------------------------

void HTMLView::ResetFontToBase() {	
	insertstyle.font = baseFont;
	insertstyle.color = baseColor;
	insertstyle.offset = 0;
	Select( 0, 0 );
	SetFontAndColor( &baseFont, B_FONT_ALL, &baseColor );
	styleChanged = true;
}

//----------------------------------------------------------------------------------------

void HTMLView::SetShowFontColorSizes( bool show ) {
	showFontColorSizes = show;
}

//----------------------------------------------------------------------------------------

void HTMLView::ClearFontStates() {

	// Clear all the saved font states, and NULL out the insert string
	ResetFontToBase();	
	insertStyles.Clear();
	curOffset = 0;
	styleChanged = false;	

	// Only add a beginning line break if the textview is empty
	if( !Empty ) {
		insertText[0] = '\n';
		insertText[1] = '\0';
	} else
		insertText[0] = '\0';
}

//----------------------------------------------------------------------------------------

void HTMLView::AddStatement() {

	int32 number_of_runs = (int32)insertStyles.Count();
	int32 lineCount, lastOffset;
	bool doAutoScroll = true;
	
	// Get the scrollbar position... this is the part where we do autoscroll, but only 
	//   if the scrollbar is already at the bottom. That way it won't get annoying.
	if( scroll == NULL ) scroll = ScrollBar( B_VERTICAL );
	if( scroll ) {
		float scrMin, scrMax;
		scroll->GetRange( &scrMin, &scrMax );
		if( scroll->Value() != scrMax )
			doAutoScroll = false;
	}	

	// allocate some room for the text_run_array
	text_run_array* styles = (text_run_array*)malloc( sizeof(text_run_array) +
							(sizeof(text_run) * (number_of_runs - 1)));							

	// fill in the individual text_runs
	styles->count = number_of_runs;
	for( int32 i = 0; i < number_of_runs; ++i )
		styles->runs[i] = insertStyles[i];
		
	// Get the offset of the last line
	lineCount = CountLines();
	lastOffset = OffsetAt( lineCount );

	// Add the silly thing
	Insert( lastOffset, insertText, strlen(insertText), styles );
	
	// do the autoscroll, if needed
	if( doAutoScroll ) {
		lineCount = CountLines();
		lastOffset = OffsetAt( lineCount );
		ScrollToOffset( lastOffset );	
	}
		
	// Prepare to start over
	Empty = false;
	ClearFontStates();
	free( styles );
}

//----------------------------------------------------------------------------------------

// Format the message into HTML, and return it
char* HTMLView::GetFormattedMessage() {

	BString plainText = Text();
	BString theText;
	text_run_array* styles = RunArray(0, plainText.CountChars());
	int32 runLength;
	font_family defaultFamily;
	be_plain_font->GetFamilyAndStyle(&defaultFamily, NULL);

	for(int i=0; i<styles->count; i++) {
		// Calculate how long the current formatting is valid.
		if(i<styles->count-1)
			runLength = styles->runs[i+1].offset - styles->runs[i].offset;
		else
			runLength = plainText.CountChars();

		// Evaluate if we need a custom <font> tag.
		BString fontAttr = "";
		font_family fontFamily;
		styles->runs[i].font.GetFamilyAndStyle(&fontFamily, NULL);
		if(styles->runs[i].font.Size() != 12) // 12 is the default, which doesn't need a custom attribute.
			fontAttr.Append(" size=").Append(ReverseConvertFontSize(styles->runs[i].font.Size() / be_plain_font->Size()*12), 1);
		if(strcmp(fontFamily, defaultFamily) != 0)
			fontAttr.Append(" face=\"").Append(fontFamily).Append("\"");

		// Insert the opener tag into the HTML.
		if(fontAttr.CountChars() > 0)
			theText.Append("<font").Append(fontAttr).Append(">");
		if(styles->runs[i].font.Face() & B_BOLD_FACE)
			theText.Append("<b>");
		if(styles->runs[i].font.Face() & B_ITALIC_FACE)
			theText.Append("<i>");
		if(styles->runs[i].font.Face() & B_UNDERSCORE_FACE)
			theText.Append("<u>");
		if(styles->runs[i].font.Face() & B_STRIKEOUT_FACE)
			theText.Append("<s>");

		// Insert the actual text snippet, then remove it from the source.
		theText.Append(plainText, runLength);
		plainText.Remove(0, runLength);

		// Insert the closing tag into the HTML.
		if(styles->runs[i].font.Face() & B_STRIKEOUT_FACE)
			theText.Append("</s>");
		if(styles->runs[i].font.Face() & B_UNDERSCORE_FACE)
			theText.Append("</u>");
		if(styles->runs[i].font.Face() & B_ITALIC_FACE)
			theText.Append("</i>");
		if(styles->runs[i].font.Face() & B_BOLD_FACE)
			theText.Append("</b>");
		if(fontAttr.CountChars() > 0)
			theText.Append("</font>");
	}
	
	// replace all linebreaks with <br>'s
	theText.ReplaceAll( "\n", "<br>" );

	message = (char*)malloc( theText.Length() + 1 );
	theText.CopyInto( message, 0, theText.Length() );
	message[theText.Length()] = '\0';
	
	return message;
}

//----------------------------------------------------------------------------------------

// Return the message as raw text
char* HTMLView::GetRawTextMessage() {

	// Copy the text out of the buffer, and into string FullText
	message = (char*)malloc( TextLength() + 1 );
	strcpy( message, Text() );
	
	return message;
}

//----------------------------------------------------------------------------------------

char HTMLView::ReverseConvertFontSize(int size) {
	switch(size) {
		case 10: return '1'; break;
		case 11: return '2'; break;
		case 13: return '3'; break;
		case 15: return '4'; break;
		case 19: return '5'; break;
		case 25: return '6'; break;
		case 38: return '7'; break;
		default: return '2'; break; // This shouldn't happen.
	}
}

