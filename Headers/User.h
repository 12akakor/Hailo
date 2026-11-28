#ifndef _USER_H_
#define _USER_H_

#include <Message.h>
#include <String.h>

class User {

	public:

		// constructors/destructor
		User();
		User( BString );
		User( const char* );
		User( const User& );
		~User();
		User* operator=( const User& );
		bool operator==( const User& );
		bool operator!=( const User& );
		bool operator<( const User& );
		bool operator>( const User& );
		
		bool IsEmpty();
		bool ExactCompare( const User& );
		bool IsValid();
		void SetUsername( BString );
		BString Username();
		const char* UserString();
		
		void SetSSIUserID(short);
		void SetSSIGroupID(short);
		short SSIUserID();
		short SSIGroupID();
		
	protected:
	
		int compare( const User& );
		BString userName;
		short uid;
		short gid;
};

#endif
