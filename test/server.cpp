/** @file server.cpp
* @author Mauricio Matamoros
*
* Anchor point (main function) for the server test app
*
*/

/** @cond */
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
/** @endcond */

#include "minibot/server.h"
#include "minibot/hal.h"

using MinibotServer    = minibot::server::MinibotServer;
using MinibotServerPtr = minibot::server::MinibotServerPtr;

/* ** ********************************************************
* Global variables
* *** *******************************************************/
MinibotServerPtr server;


/* ** ********************************************************
* Main (program anchor)
* *** *******************************************************/
int main(int argc, char **argv){
	server = MinibotServer::instance();
	server->setPort( 9000 );
	printf("Minibot server running on port 9000");
	server->run();
	server->stop();
	printf("\n");
	return 0;
}
