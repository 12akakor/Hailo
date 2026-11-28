#ifndef _RICH_EDITOR_H
#define _RICH_EDITOR_H

#include <Bitmap.h>
#include <Catalog.h>
#include <Handler.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <ToolBar.h>
#include <Window.h>
#include "HTMLView.h"
#include "MiscStuff.h"

const uint32 RICHEDITOR_FONT_FAMILY_POPUP	= 'cfFP';
const uint32 RICHEDITOR_FONT_SIZE_POPUP		= 'cfsP';

class RichEditor {
	public:
		static BToolBar* InitToolbar(BWindow* window, BHandler* target);
		static void InitPopUpMenus(BPopUpMenu* family, BPopUpMenu* size, BHandler* target);
		static void Localize(BToolBar* toolbar, BPopUpMenu* size);
		static bool MessageReceived(HTMLView* textview, BMessage* message);
		static void SetStyles(HTMLView* textview, BMessage* message);
		static int ConvertFontSize(int size);
};

#endif
