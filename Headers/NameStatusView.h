#ifndef _NAME_STATUS_VIEW_H_
#define _NAME_STATUS_VIEW_H_

#include <View.h>
#include <String.h>
#include "User.h"

class NameStatusView : public BView 
{
	public:
		NameStatusView();
		~NameStatusView();
		void SetName(User);
		void SetWarningLevel( unsigned short );
		virtual void Draw( BRect );
		void SetAway( bool );
		void SetTempString( BString );
		
	private:
		User myName;
		BString displayString;
		BString tempString;
		unsigned short wLevel;
		bool away;
		BFont rFont, bFont;
};



#endif
