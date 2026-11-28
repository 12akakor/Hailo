#include <ctype.h>
#include "User.h"
#include "Constants.h"
#include "NetManager.h"
#include "UserManager.h"
#include "Globals.h"
#include "Say.h"

//-----------------------------------------------------

User::User() {
	uid = gid = 0;
}

//-----------------------------------------------------

User::User( BString user ) {
	SetUsername(user);
	uid = 0;
	gid = 0;
}

//-----------------------------------------------------

User::User( const char* user ) {
	SetUsername(BString(user));
	uid = 0;
	gid = 0;
}

//-----------------------------------------------------

User::User( const User& id ) {
	SetUsername( id.userName );
	uid = id.uid;
	gid = id.gid;
}

//-----------------------------------------------------

User::~User() {
}

//-----------------------------------------------------

User* User::operator=( const User& id ) {

	SetUsername( id.userName );
	uid = gid = 0;
	return this;
}

//-----------------------------------------------------

bool User::operator==( const User& id ) {
	if( compare(id) == 0 )
		return true;
	return false;
}

//-----------------------------------------------------

bool User::operator!=( const User& id ) {
	if( compare(id) != 0 )
		return true;
	return false;
}

//-----------------------------------------------------

bool User::operator<( const User& id ) {
	if( compare(id) == -1 )
		return true;
	return false;
}

//-----------------------------------------------------

bool User::operator>( const User& id ) {
	if( compare(id) == 1 )
		return true;
	return false;
}

//-----------------------------------------------------

int User::compare( const User& id ) {

	BString us, them;
	char* a;
	char* b;

	us = userName;
	them = id.userName;

	a = (char*)us.String();
	b = (char*)them.String();

	// now, do the comparison
	while( *a && *a == ' ' ) ++a;
	while( *b && *b == ' ' ) ++b;
	if( !(*a) && !(*b) )
		return 0;
	if( !(*a) || !(*b) ) {
		if( !(*a) )
			return -1;
		else
			return 1;
	}

	while( *a && *b ) {
		while( *a && *a == ' ' ) ++a;
		while( *b && *b == ' ' ) ++b;
		if( !(*a) && !(*b) )
			return 0;
		if( !(*a) || !(*b) ) {
			if( !(*a) )
				return -1;
			else
				return 1;
		}
		if( tolower(*a) != tolower(*b) ) {
			if( tolower(*a) < tolower(*b) )
				return -1;
			else
				return 1;
		}
		++a;
		++b;
	}

	if( !(*a) && !(*b) )
		return 0;
	if( !(*a) || !(*b) ) {
		if( !(*a) )
			return -1;
		else
			return 1;
	}
	return 0;
}

//-----------------------------------------------------

BString User::Username() {
	return userName;
}

//-----------------------------------------------------

const char* User::UserString() {
	return userName.String();
}

//-----------------------------------------------------

void User::SetUsername( BString user ) {
	userName = user;
}

//-----------------------------------------------------

void User::SetSSIUserID(short id)
{
	uid = id;
}

//-----------------------------------------------------

void User::SetSSIGroupID(short id)
{
	gid = id;
}

//-----------------------------------------------------

short User::SSIUserID(void)
{
	short userid, groupid;
	if ((uid == 0) && (users)) {
		if (users->GetBuddySSIInfo(*this, userid, groupid)) {
			uid = userid;
			gid = groupid;
		}
	}
	return uid;
}

//-----------------------------------------------------

short User::SSIGroupID(void)
{
	short groupid, userid;
	if ((gid == 0) && (users)) {
		if (users->GetBuddySSIInfo(*this, userid, groupid))
			gid = groupid;
	}
	return gid;
}

//-----------------------------------------------------

bool User::ExactCompare( const User& id ) {

	if( !userName.Compare(id.userName) )
		return true;
	return false;
}
	
//-----------------------------------------------------
		
bool User::IsValid() {

	BString tempName = userName;

	// strip out all the spaces and make sure it's not too long
	tempName.RemoveSet(" ");
	if( tempName.Length() > MAX_SCREEN_NAME_SIZE )
		return false;
		
	// does it begin with a letter?
	if( !isalpha(tempName[0]) )
		return false;
		
	// remove all alphabetic and numberic characters... if there
	// is anything left, then it's not valid
	tempName.RemoveSet( "abcdefghijklmnopqrstuvwxyz" );
	tempName.RemoveSet( "ABCDEFGHIJKLMNOPQRSTUVWXYZ" );
	tempName.RemoveSet( "0123456789" );
	if( tempName.Length() )
		return false;
		
	return false;
}

//-----------------------------------------------------

bool User::IsEmpty() {

	// it's empty if there is nothing but whitespace in the name
	BString tempName = userName;
	tempName.RemoveSet(" ");
	return bool(tempName.Length() == 0);
}

//-----------------------------------------------------

