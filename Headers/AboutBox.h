#ifndef _ABOUT_BOX_H_
#define _ABOUT_BOX_H_

#include <Window.h>
#include <ScrollView.h>
#include <ListView.h>
#include <Box.h>
#include <String.h>
#include <StringView.h>
#include "GenList.h"
#include "SingleWindowBase.h"

//-----------------------------------------------------

class AboutView : public BView
{
	friend class AboutWindow;

	public:
		AboutView();
};

//-----------------------------------------------------

class AboutWindow : public SingleWindowBase
{
	public:
		AboutWindow( BRect frame );
		~AboutWindow();

		virtual void MessageReceived(BMessage* message);
		virtual void DispatchMessage( BMessage* msg, BHandler* handler );	

	private:
	
		void RefreshLangStrings();

		AboutView *genView;
};

//-----------------------------------------------------

const BRect abRegRect = BRect(0,0,201,273);

// factory function
static SingleWindowBase* CreateAboutWindow( BMessage* ) {
	return new AboutWindow(abRegRect);
};

//-----------------------------------------------------

#endif
