#include <Catalog.h>
#include "Globals.h"
#include "NetManager.h"
#include "Say.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "NetManager"

//-----------------------------------------------------

bool debugDumpIn = true;
bool debugDumpOut = true;

//-----------------------------------------------------

NetManager::NetManager() {

	preLoginPhase = 0;			// not doing the prelogin yet
	connected = false;
	clientReady = false;
	
	requestID = 0x2720;
	flapRead = 0;
	correctFLAPSize = 0;

	snacPile = -1;
	
	authNetlet.nid = -1;
	mainNetlet.nid = -1;
}

//-----------------------------------------------------

NetManager::~NetManager() {

}

//-----------------------------------------------------

void NetManager::MessageReceived( BMessage* msg ) {

	// let the network code handle the net messages
	if( msg->HasBool("netonly") ) {
		NetworkManager::MessageReceived(msg);
		return;
	}

	// handle all the rest of them here
	switch( msg->what ) {
		
		case HAILO_SIGN_ON:
			Login( msg );
			break;
			
		case HAILO_LOGOUT:
			Logout();
			break;
			
		case HAILO_SEND_MESSAGE:
			SendMessage( msg );
			break;
			
		case HAILO_GET_USER_INFO:
			RequestPersonInfo( msg );
			break;
			
		case HAILO_GET_AWAY_INFO:
			RequestAwayInfo( msg );
			break;
			
		case HAILO_CANCEL_SIGN_ON:
			CancelSignOn();
			break;
			
		case HAILO_SIGN_OFF:
			//Logout();
			break;
			
		case HAILO_SEND_ARBITRARY_DATA:
			SendArbitraryData( msg );
			break;
			
		case HAILO_NOW_IDLE:
			SendIdleMessage( true );
			break;
			
		case HAILO_NOW_ACTIVE:
			SendIdleMessage( false );
			break;

		case HAILO_SEND_NOOP:
			SendNoOp();
			break;

		case HAILO_BUDDYLIST_COMMIT:
			UpdateServerBuddyList( msg );
			break;

		case HAILO_SEARCH_BY_EMAIL:
			SearchByEmail( msg );
			break;
			
		case HAILO_GOING_AWAY:
			SetAwayStatus( msg );
			break;
			
		case HAILO_WARN_SOMEONE:
			SendWarning( msg );
			break;
			
		case HAILO_SET_USER_BLOCKINESS:
			SetUserBlockiness( msg );
			break;
			
		case HAILO_CLIENT_READY:
			SetClientReady();
			break;
			
		case HAILO_CLEAR_SNACPILE:
			if (snacPile != -1) snacPile = 0;
			break;

		default:
			NetworkManager::MessageReceived(msg);
			break;
	}
}

//-----------------------------------------------------

void NetManager::Connected( nlID nid )
{
	printf( "NetManager::Connected\n" );

	// if this is the auth netlet, continue the login process
	if( nid.type == NLT_AUTH )
		DoLogin( NULL );

	// if this is the main netlet, well, do pretty much the same thing
	if( nid.type == NLT_MAIN )
		DoLogin( NULL );
}

//-----------------------------------------------------

void NetManager::ConnectError( nlID nid, int what, BString error )
{
	if( nid == mainNetlet || nid == authNetlet ) {
		switch( what ) {
			case NETLET_COULD_NOT_CONNECT:
				LoginFailure(B_TRANSLATE("Could not connect to the server."));
				break;
		
			case NETLET_COULD_NOT_CONNECT_TO_PROXY:
				LoginFailure(B_TRANSLATE("Could not connect to the proxy server."));
				break;
	
			case NETLET_PROXY_BAD_AUTH:
				LoginFailure(B_TRANSLATE("Proxy server authorization failure. Make sure you're using the correct username and password for your proxy server."));
				break;
		
			default:
				printf( "NetManager::ConnectError (unknown)\n" );
		};
	}
}

//-----------------------------------------------------

void NetManager::Disconnected( nlID nid )
{
	PostAppMessage( new BMessage(HAILO_DISCONNECTED) );
}

//-----------------------------------------------------

void NetManager::DataReceived( nlID nid )
{
	// decide what to do based on the connection type, eh?
	switch( nid.type ) {

		// authorization server connection
		case NLT_AUTH: {
			DoLogin();
			ProcessAuthServerCommands();
			return;
		}

		case NLT_MAIN: {

			// if we're still logging in, keep doing that
			if( preLoginPhase ) {
				DoLogin();
				return;
			}
			
			// otherwise, it's just a standard OSCAR command/message
			ProcessMainServerCommands();
		}

	}
}

//-----------------------------------------------------

void NetManager::CancelSignOn() {
	
	// disconnect both of the netlets that could be active at this point
	printf( "canceling sign-on...\n" );
	printf( "auth.nid = %d        main.nid = %d\n", authNetlet.nid, mainNetlet.nid );
	Logout();
}

//-----------------------------------------------------

void NetManager::Logout() {

	// disconnect both of the netlets that could be active at this point
	Disconnect( authNetlet );
	Disconnect( mainNetlet );
}

//-----------------------------------------------------

void NetManager::ReloadSSIList()
{
	SNAC_Object snac;
	BString group;
	User user;
	bool kg = false, kg2 = false;
	short gid, id_group = 1, id_user;
	snac.Update(0x13, 0x09, 0, 0, 0x1954);
	kg = users->GetGroups(group, true);
	while( kg ) {
		users->GetGroupSSIInfo(group, gid);
		users->AddGroup(group, -1, id_group);
		snac.data << ToWord(group.Length()) << group.String();
		snac.data << ToWord(id_group) << ToWord(0);
		snac.data << ToWord(0x0001) << ToWord(0);
		id_user = 1;
		kg2 = users->GetGroupBuddies(user, group, true);
		while(kg2) {
			user.SetSSIUserID(id_user);
			user.SetSSIGroupID(id_group);
			snac.data << ToWord(user.Username().Length()) << user.UserString();
			snac.data << ToWord(id_group) << ToWord(id_user++);
			snac.data << ToWord(0) << ToWord(0);
			// update the master list
			users->AddBuddy(user);
			kg2 = users->GetGroupBuddies(user, group, false);
		}
		kg = users->GetGroups(group, false);
		id_group++;
	}
	SendSNACPacket(mainNetlet, snac);
}