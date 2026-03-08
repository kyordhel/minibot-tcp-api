/** @file client.cpp
* @author Mauricio Matamoros
*
* Anchor point (main function) for the client test app
*
*/

/** @cond */
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
/** @endcond */

#include "minibot/client.h"

using MinibotClient    = minibot::client::MinibotClient;
using MinibotClientPtr = minibot::client::MinibotClientPtr;

/* ** ********************************************************
* Global variables
* *** *******************************************************/
std::shared_ptr<MinibotClient> clientPtr;


/* ** ********************************************************
* Prototypes
* *** *******************************************************/
void connect(const std::string& address, uint16_t port);
void checkbatt();
void sensors();
void cleanup();
static inline void sleep_ms(size_t ms);


/* ** ********************************************************
* Main (program anchor)
* *** *******************************************************/
int main(int argc, char **argv){
	const char* addr = ( argc > 1 ) ? argv[1] : "127.0.0.1";
	uint16_t port = ( argc > 2 ) ? strtol(argv[2], NULL, 10) : 9000;

	clientPtr = MinibotClient::make_shared();
	printf("Running Minibot tcp client test\n");
	connect(addr, port);
	checkbatt();
	sensors();

	float x=0, y=0, t=0, dx=0, dy=0, dt=0;
	printf("Robot in  (%0.3f, %0.3f). Angle: %0.2f\n\n", x, y, t);

	printf("Turn 90° right\n");
	clientPtr->mv(0.0f, -1.5709f, dx, dy, dt);
	x+=dx;    y+=dy;   t+=dt;
	printf("Robot in  (%0.3f, %0.3f). Angle: %0.2f\n", x, y, t);

	printf("\nTurn 90° left, then advance 0.1m\n");
	clientPtr->mv(0.1f,  1.5709f, dx, dy, dt);
	x+=dx;    y+=dy;   t+=dt;
	printf("Robot in  (%0.3f, %0.3f). Angle: %0.2f\n", x, y, t);

	printf("\nReverse 0.1m\n");
	clientPtr->mv(-0.1f, 0, dx, dy, dt);
	x+=dx;    y+=dy;   t+=dt;
	printf("Robot in  (%0.3f, %0.3f). Angle: %0.2f\n", x, y, t);

	printf("All done. Shutting down... ");

	cleanup();
	printf("Bye!\n");
	return 0;
}


/* ** ********************************************************
* Function definitions
* *** *******************************************************/
void connect(const std::string& address, uint16_t port){
	if(!clientPtr->connect(address, port)){
		fprintf(stderr, "Could not connect to Minibot on %s:%u.\n", address.c_str(), port);
		fprintf(stderr, "Run the server on the robot and pass the right parameters.\n");
		std::exit(-1);
	}
	// clientPtr->addMessageReceivedHandler(&messageReceivedHandler);
	printf("Connected to Minibot server\n");
}

void checkbatt(){
	float bv; int bp;
	clientPtr->readBatterySensor(bv, bp);
	printf("Battery charge: %0.1fV (%d%%)\n", bv, bp);
}

void sensors(){
	int pcount = 0;
	minibot::slightr_t light;
	std::vector<minibot::avtuple_t> dist;
	clientPtr->readDistanceSensors(dist);
	printf("Distance sensors:");
	for(uint8_t k=0; k < dist.size(); ++k) {
		// if((dist.data[k].angle < 0) || (dist.data[k].value < 0))
			// continue;
		++pcount;
		printf("\n    (%3d°,% 0.3fm)",
			(int)(180 * dist[k].angle / 3.141592),
			dist[k].value);
	}
	printf("%s", !pcount ? "None\n" : "\n");

	clientPtr->readLightSensors(light);
	printf("Light sensors:");
	for(uint8_t k=0; k < 8; ++k) {
		// if((light.data[k].angle < 0) || (light.data[k].value < 0))
			// continue;
		++pcount;
		printf("\n    (%3d°,% 0.1f)",
			(int)(180 * light.data[k].angle / 3.141592),
			100*light.data[k].value);
	}
	printf("%s", !pcount ? "None\n" : "\n");
}

void cleanup(){
	clientPtr->disconnect();
}


/**
 * Sleeps the current execution thread for the specified amount of time
 * @param ms The amount of time in milliseconds
 */
static inline void sleep_ms(size_t ms){
	std::this_thread::sleep_for( std::chrono::milliseconds(ms) );
}

