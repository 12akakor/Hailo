#ifndef _LINK_STRING_VIEW_H_
#define _LINK_STRING_VIEW_H_

#include <StringView.h>

//-----------------------------------------------------

class LinkStringView : public BStringView
{
	public:
		LinkStringView(const char* name, const char* text);
		void MouseDown(BPoint point);
		void Draw(BRect updateRect);
		void SetURLMode(BString url, bool web);

	private:
		int urlMode;
		BString url;
};

//-----------------------------------------------------

#endif
