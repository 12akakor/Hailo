#include "RichEditor.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "RichEditor"

#define LangWithSuffix(x,y) BString(BString(B_TRANSLATE(x)).Append(BString(y))).String()

//=====================================================

const uint32 RICHEDITOR_FONT_BASE		= 'cfs0';
const uint32 RICHEDITOR_FONT_SIZE_1		= 'cfs1';
const uint32 RICHEDITOR_FONT_SIZE_2		= 'cfs2';
const uint32 RICHEDITOR_FONT_SIZE_3		= 'cfs3';
const uint32 RICHEDITOR_FONT_SIZE_4		= 'cfs4';
const uint32 RICHEDITOR_FONT_SIZE_5		= 'cfs5';
const uint32 RICHEDITOR_FONT_SIZE_6		= 'cfs6';
const uint32 RICHEDITOR_FONT_SIZE_7		= 'cfs7';
const uint32 RICHEDITOR_FONT_NORMAL		= 'cfNM';
const uint32 RICHEDITOR_FONT_ITALIC		= 'cfIT';
const uint32 RICHEDITOR_FONT_BOLD		= 'cfBL';
const uint32 RICHEDITOR_FONT_UNDERLINE	= 'cfUL';
const uint32 RICHEDITOR_FONT_STRIKEOUT	= 'cfSO';
const uint32 RICHEDITOR_FONT_FAMILY		= 'cfFA';

//-----------------------------------------------------

BToolBar*
RichEditor::InitToolbar(BWindow* window, BHandler* target) {
	int32 iconSize = be_plain_font->Size() * 1.3;
	BToolBar* toolbar = new BToolBar(B_HORIZONTAL);
	BBitmap* toolbarIcon = new BBitmap(BRect(iconSize - 1), 0, B_RGBA32);
	GetVectorIcon(toolbarIcon, 1000);
	toolbar->AddAction(new BMessage(RICHEDITOR_FONT_NORMAL), target, toolbarIcon, "Normal (N)");
	window->AddShortcut('N', 0, new BMessage(RICHEDITOR_FONT_NORMAL), target);
	GetVectorIcon(toolbarIcon, 1001);
	toolbar->AddAction(new BMessage(RICHEDITOR_FONT_BOLD), target, toolbarIcon, "Bold (B)");
	window->AddShortcut('B', 0, new BMessage(RICHEDITOR_FONT_BOLD), target);
	GetVectorIcon(toolbarIcon, 1002);
	toolbar->AddAction(new BMessage(RICHEDITOR_FONT_ITALIC), target, toolbarIcon, "Italic (I)");
	window->AddShortcut('I', 0, new BMessage(RICHEDITOR_FONT_ITALIC), target);
	GetVectorIcon(toolbarIcon, 1003);
	toolbar->AddAction(new BMessage(RICHEDITOR_FONT_UNDERLINE), target, toolbarIcon, "Underline (U)");
	window->AddShortcut('U', 0, new BMessage(RICHEDITOR_FONT_UNDERLINE), target);
	GetVectorIcon(toolbarIcon, 1004);
	toolbar->AddAction(new BMessage(RICHEDITOR_FONT_STRIKEOUT), target, toolbarIcon, "Strikeout (O)");
	window->AddShortcut('O', 0, new BMessage(RICHEDITOR_FONT_STRIKEOUT), target);
	GetVectorIcon(toolbarIcon, 1005);
	toolbar->AddAction(new BMessage(RICHEDITOR_FONT_FAMILY_POPUP), target, toolbarIcon, "Font Family");
	GetVectorIcon(toolbarIcon, 1006);
	toolbar->AddAction(new BMessage(RICHEDITOR_FONT_SIZE_POPUP), target, toolbarIcon, "Font Size");
	window->AddShortcut('1', 0, new BMessage(RICHEDITOR_FONT_SIZE_1), target);
	window->AddShortcut('2', 0, new BMessage(RICHEDITOR_FONT_SIZE_2), target);
	window->AddShortcut('3', 0, new BMessage(RICHEDITOR_FONT_SIZE_3), target);
	window->AddShortcut('4', 0, new BMessage(RICHEDITOR_FONT_SIZE_4), target);
	window->AddShortcut('5', 0, new BMessage(RICHEDITOR_FONT_SIZE_5), target);
	window->AddShortcut('6', 0, new BMessage(RICHEDITOR_FONT_SIZE_6), target);
	window->AddShortcut('7', 0, new BMessage(RICHEDITOR_FONT_SIZE_7), target);
	toolbar->AddGlue();
	return toolbar;
}

//-----------------------------------------------------

void
RichEditor::InitPopUpMenus(BPopUpMenu* family, BPopUpMenu* size, BHandler* target) {
	BMessage* fontMsg = new BMessage(RICHEDITOR_FONT_FAMILY);
	fontMsg->AddString("family", "Andale Mono");
	family->AddItem(new BMenuItem("Andale Mono", fontMsg));
	fontMsg = new BMessage(RICHEDITOR_FONT_FAMILY);
	fontMsg->AddString("family", "Arial");
	family->AddItem(new BMenuItem("Arial", fontMsg));
	fontMsg = new BMessage(RICHEDITOR_FONT_FAMILY);
	fontMsg->AddString("family", "Arial Black");
	family->AddItem(new BMenuItem("Arial Black", fontMsg));
	fontMsg = new BMessage(RICHEDITOR_FONT_FAMILY);
	fontMsg->AddString("family", "Comic Sans MS");
	family->AddItem(new BMenuItem("Comic Sans", fontMsg));
	fontMsg = new BMessage(RICHEDITOR_FONT_FAMILY);
	fontMsg->AddString("family", "Courier New");
	family->AddItem(new BMenuItem("Courier New", fontMsg));
	fontMsg = new BMessage(RICHEDITOR_FONT_FAMILY);
	fontMsg->AddString("family", "Georgia");
	family->AddItem(new BMenuItem("Georgia", fontMsg));
	fontMsg = new BMessage(RICHEDITOR_FONT_FAMILY);
	fontMsg->AddString("family", "Impact");
	family->AddItem(new BMenuItem("Impact", fontMsg));
	fontMsg = new BMessage(RICHEDITOR_FONT_FAMILY);
	fontMsg->AddString("family", "Times New Roman");
	family->AddItem(new BMenuItem("Times New Roman", fontMsg));
	fontMsg = new BMessage(RICHEDITOR_FONT_FAMILY);
	fontMsg->AddString("family", "Trebuchet MS");
	family->AddItem(new BMenuItem("Trebuchet", fontMsg));
	fontMsg = new BMessage(RICHEDITOR_FONT_FAMILY);
	fontMsg->AddString("family", "Verdana");
	family->AddItem(new BMenuItem("Verdana", fontMsg));
	family->SetTargetForItems(target);

	size->AddItem(new BMenuItem("Size 1", new BMessage(RICHEDITOR_FONT_SIZE_1), '1'));
	size->AddItem(new BMenuItem("Size 2", new BMessage(RICHEDITOR_FONT_SIZE_2), '2'));
	size->AddItem(new BMenuItem("Size 3", new BMessage(RICHEDITOR_FONT_SIZE_3), '3'));
	size->AddItem(new BMenuItem("Size 4", new BMessage(RICHEDITOR_FONT_SIZE_4), '4'));
	size->AddItem(new BMenuItem("Size 5", new BMessage(RICHEDITOR_FONT_SIZE_5), '5'));
	size->AddItem(new BMenuItem("Size 6", new BMessage(RICHEDITOR_FONT_SIZE_6), '6'));
	size->AddItem(new BMenuItem("Size 7", new BMessage(RICHEDITOR_FONT_SIZE_7), '7'));
	size->SetTargetForItems(target);
}

//-----------------------------------------------------

void
RichEditor::Localize(BToolBar* toolbar, BPopUpMenu* size) {
	toolbar->ChildAt(0)->SetToolTip(LangWithSuffix("Normal", " (N)"));
	toolbar->ChildAt(1)->SetToolTip(LangWithSuffix("Bold", " (B)"));
	toolbar->ChildAt(2)->SetToolTip(LangWithSuffix("Italic", " (I)"));
	toolbar->ChildAt(3)->SetToolTip(LangWithSuffix("Underline", " (U)"));
	toolbar->ChildAt(4)->SetToolTip(LangWithSuffix("Strikeout", " (O)"));
	toolbar->ChildAt(5)->SetToolTip(B_TRANSLATE("Font Family"));
	toolbar->ChildAt(6)->SetToolTip(B_TRANSLATE("Font Size"));
	size->ItemAt(0)->SetLabel(LangWithSuffix("Size", " 1"));
	size->ItemAt(1)->SetLabel(LangWithSuffix("Size", " 2"));
	size->ItemAt(2)->SetLabel(LangWithSuffix("Size", " 3"));
	size->ItemAt(3)->SetLabel(LangWithSuffix("Size", " 4"));
	size->ItemAt(4)->SetLabel(LangWithSuffix("Size", " 5"));
	size->ItemAt(5)->SetLabel(LangWithSuffix("Size", " 6"));
	size->ItemAt(6)->SetLabel(LangWithSuffix("Size", " 7"));
}

//-----------------------------------------------------

bool
RichEditor::MessageReceived(HTMLView* textview, BMessage* message) {
	switch(message->what) {
		case RICHEDITOR_FONT_SIZE_1:
		case RICHEDITOR_FONT_SIZE_2:
		case RICHEDITOR_FONT_SIZE_3:
		case RICHEDITOR_FONT_SIZE_4:
		case RICHEDITOR_FONT_SIZE_5:
		case RICHEDITOR_FONT_SIZE_6:
		case RICHEDITOR_FONT_SIZE_7:
		case RICHEDITOR_FONT_NORMAL:
		case RICHEDITOR_FONT_ITALIC:
		case RICHEDITOR_FONT_BOLD:
		case RICHEDITOR_FONT_UNDERLINE:
		case RICHEDITOR_FONT_STRIKEOUT:
		case RICHEDITOR_FONT_FAMILY:
			SetStyles(textview, message);
			return true;
			break;
		
		default:
			return false;
			break;
	}
}

//-----------------------------------------------------

void RichEditor::SetStyles(HTMLView* textview, BMessage* message) {

	int32 start, finish, attrib;
	text_run_array* curStyles = NULL;
	BFont font;
	uint16 curMask;
	bool on;

	// Get the current selection, and the current styles for that selection
	textview->GetSelection(&start, &finish);
	curStyles = textview->RunArray(start, finish);
	font = curStyles->runs[0].font;
	curMask = font.Face();

	switch(message->what) {

		// set the font back to the normal font
		case RICHEDITOR_FONT_NORMAL:
			font = textview->GetBaseFont();
			textview->SetFontAndColor(start, finish, &font);
			break;

		// make it italic
		case RICHEDITOR_FONT_ITALIC:
			attrib = B_ITALIC_FACE;
			on = !(curMask & attrib);

			for(int i = 0; i < curStyles->count; ++i) {
				curMask = curStyles->runs[i].font.Face();
				if(on) curMask = ((curMask & B_REGULAR_FACE) ? curMask & (~B_REGULAR_FACE) : curMask) | attrib;
				else curMask = (curMask == attrib) ? B_REGULAR_FACE : curMask & (~attrib);
				curStyles->runs[i].font.SetFace(curMask);
			}

			textview->SetRunArray(start, finish, curStyles);
			break;

		// make it bold
		case RICHEDITOR_FONT_BOLD:
			attrib = B_BOLD_FACE;
			on = !(curMask & attrib);

			for(int i = 0; i < curStyles->count; ++i) {
				curMask = curStyles->runs[i].font.Face();
				if(on) curMask = ((curMask & B_REGULAR_FACE) ? curMask & (~B_REGULAR_FACE) : curMask) | attrib;
				else curMask = (curMask == attrib) ? B_REGULAR_FACE : curMask & (~attrib);
				curStyles->runs[i].font.SetFace(curMask);
			}

			textview->SetRunArray(start, finish, curStyles);
			break;

		// make it underlined
		case RICHEDITOR_FONT_UNDERLINE:
			attrib = B_UNDERSCORE_FACE;
			on = !(curMask & attrib);

			for(int i = 0; i < curStyles->count; ++i) {
				curMask = curStyles->runs[i].font.Face();
				if(on) curMask = ((curMask & B_REGULAR_FACE) ? curMask & (~B_REGULAR_FACE) : curMask) | attrib;
				else curMask = (curMask == attrib) ? B_REGULAR_FACE : curMask & (~attrib);
				curStyles->runs[i].font.SetFace(curMask);
			}

			textview->SetRunArray(start, finish, curStyles);
			break;

		// make it struckout
		case RICHEDITOR_FONT_STRIKEOUT:
			attrib = B_STRIKEOUT_FACE;
			on = !(curMask & attrib);

			for(int i = 0; i < curStyles->count; ++i) {
				curMask = curStyles->runs[i].font.Face();
				if(on) curMask = ((curMask & B_REGULAR_FACE) ? curMask & (~B_REGULAR_FACE) : curMask) | attrib;
				else curMask = (curMask == attrib) ? B_REGULAR_FACE : curMask & (~attrib);
				curStyles->runs[i].font.SetFace(curMask);
			}

			textview->SetRunArray(start, finish, curStyles);
			break;

		// set a custom font family
		case RICHEDITOR_FONT_FAMILY:
			{
				BString family;
				if(message->FindString("family", &family) == B_OK) {
					font.SetFamilyAndStyle(family, NULL);
					textview->SetFontAndColor(start, finish, &font);
				}
			}
			break;

		// font size change
		default:
			font.SetSize(ConvertFontSize(message->what - RICHEDITOR_FONT_BASE) * be_plain_font->Size()/12);
			textview->SetFontAndColor(start, finish, &font);
			break;
	}

	delete curStyles;

}

//-----------------------------------------------------

int RichEditor::ConvertFontSize(int size) {
	switch(size) {
		case 1: return 10; break;
		case 2: return 11; break;
		case 3: return 13; break;
		case 4: return 15; break;
		case 5: return 19; break;
		case 6: return 25; break;
		default: return 38; break;
	}
}