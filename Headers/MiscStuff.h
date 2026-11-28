#ifndef MISC_STUFF_H
#define MISC_STUFF_H

#include "constants.h"
#include <String.h>
#include <View.h>

void GetBitmapFromResources( BBitmap*& themap, int32 resid, char *resfile = NULL );
void GetVectorIcon(BBitmap* bitmap, int32 resid);
void MakeButtonPicture( BPicture*& themap, BView* view, int32 resid, char *resfile = NULL );
void PostAppMessage( BMessage* msg );
bool isValidColor( BString );
BString ColorToString( rgb_color );
rgb_color StringToColor( BString );
BString HailoAppSig(bool fullString = true);
BString HailoVersion(bool fullString = true);
rgb_color GetHailoColor(color);
BString Base64Encode( BString );
void MakeElapsedTimeString( int32 elapsed, char theTime[100] );
BString ConvertToUTF8( BString, uint32 );
BString ConvertFromUTF8( BString, uint32 );

#endif
