#ifndef __MINIBOT_CLIENT_H__
#define __MINIBOT_CLIENT_H__
#pragma once

/** @cond */
#include <map>
#include <mutex>
#include <memory>
#include <string>
#include <iomanip>
#include <condition_variable>

#include <boost/asio.hpp>
#include <boost/thread/thread.hpp>
/** @endcond */

#include "hal.h"
#include "reply.h"

namespace minibot::client{

class MinibotClient;
typedef std::shared_ptr<MinibotClient> MinibotClientPtr;


/**
 * Implements a tcp client that connects to MinibotServer
 */
class MinibotClient: public std::enable_shared_from_this<MinibotClient>{
/* ** *****************************************************************
* Factory instantiation
** ** ****************************************************************/
public:
	/**
	 * Initializes an instance of MinibotClient and returns a shared pointer to it.
	 * @return A shared pointer to a MinibotClient instance
	 */
	static MinibotClientPtr make_shared();


/* ** *****************************************************************
* Public methods
** ** ****************************************************************/
public:
	/**
	 * Returns a shared pointer to this object
	 * @return A shared pointer to this object
	 */
	MinibotClientPtr getPtr();

	/**
	 * Connects to MinibotServer
	 * @param  address MinibotServer IPv4 address
	 * @param  port    MinibotServer port
	 * @return         true if a connection was established, false otherwise
	 */
	bool connect(const std::string& address, uint16_t port);

	/**
	 * Gets a value indicating whether the client is connected to the remote server
	 * @return true if the client is connected to the remote server, false otherwise
	 */
	bool connected();

	/**
	 * Disconnects from MinibotServer
	 */
	void disconnect();

	/**
	 * Synchronously executes an mv command (turn and advance)
	 * @param  dist  The distance in metters to advance
	 * @param  angle The angle in radians to turn
	 * @param  dx    When this command returns contains the estimated displacement over the x axis
	 * @param  dy    When this command returns contains the estimated displacement over the y axis
	 * @param  dt    When this command returns contains the estimated rotation of the robot
	 * @return       true if the command was successfully executed, false otherwise
	 */
	bool mv(const float dist, const float angle, float& dx, float& dy, float& dt);

	/**
	 * Retrieves the PWM duty cycle for each of the robot's wheels
	 * @param  left  Duty cycle for the left wheel
	 * @param  right Duty cycle for the lefrightt wheel
	 * @return       true if the command was successfully executed, false otherwise
	 */
	bool getPwm(float& left, float& right);

	/**
	 * Retrieves the PWM duty cycle for each of the robot's wheels
	 * @param  left  Duty cycle for the left wheel
	 * @param  right Duty cycle for the lefrightt wheel
	 * @param  front Duty cycle for the front wheel
	 * @param  back  Duty cycle for the rear wheel
	 * @return       true if the command was successfully executed, false otherwise
	 */
	bool getPwm(float& left, float& right, float& front, float& back);

	/**
	 * Sets the PWM duty cycle for each of the robot's wheels
	 * @param  left  Duty cycle for the left wheel
	 * @param  right Duty cycle for the lefrightt wheel
	 * @param  front Duty cycle for the front wheel
	 * @param  back  Duty cycle for the rear wheel
	 * @return       true if the command was successfully executed, false otherwise
	 */
	bool setPwm(const float left, const float right, const float front=0, const float back=0);

	/**
	 * Sets the speed each of the robot's wheels
	 * @param  left  Speed for the left wheel
	 * @param  right Speed for the right wheel
	 * @param  front Speed for the front wheel
	 * @param  back  Speed for the rear wheel
	 * @return       true if the command was successfully executed, false otherwise
	 */
	bool setSpeed(const float left, const float right, const float front=0, const float back=0);

	/**
	 * Reads all available sensors
	 * @param batt  A BatterySenRead object with the sensed data
	 * @param dist  A DistSenRead object with the sensed data
	 * @param floor A FloorSenRead object with the sensed data
	 * @param light A LightSenRead object with the sensed data
	 * @return      true if the aquisition succeeded, false otherwise.
	 */
	bool readAllSensors(
		BatterySenRead& batt,
		DistSenRead&    dist,
		FloorSenRead&   floor,
		LightSenRead&   light
	);
	bool readAllSensors(sbatteryr_t&, std::vector<avtuple_t>&,
		                sfloorr_t&, slightr_t&);
	/**
	 * Reads the battery charge level
	 * @param r  A BatterySenRead object with the sensed data.
	 * @return   true if the aquisition succeeded, false otherwise.
	 */
	bool readBatterySensor(BatterySenRead& r);
	bool readBatterySensor(sbatteryr_t&);
	bool readBatterySensor(float& voltage, int& percentage);
	/**
	 * Reads the distance sensors for obstacle avoidance
	 * @param r  A DistSenRead object with the sensed data.
	 * @return   true if the aquisition succeeded, false otherwise.
	 */
	bool readDistanceSensors(DistSenRead& r);
	bool readDistanceSensors(std::vector<avtuple_t>&);
	/**
	 * Reads the floor sensors for line tracking
	 * @param r  A FloorSenRead object with the sensed data.
	 * @return   true if the aquisition succeeded, false otherwise.
	 */
	bool readFloorSensors(FloorSenRead& r);
	bool readFloorSensors(sfloorr_t&);
	/**
	 * Reads the light source detection sensor ring
	 * @param r  A LightSenRead object with the sensed data.
	 * @return   true if the aquisition succeeded, false otherwise.
	 */
	bool readLightSensors(LightSenRead& r);
	bool readLightSensors(slightr_t&);

public:
	void addConnectedHandler(std::function<void(const MinibotClientPtr&)> handler);
	void addDisconnectedHandler(std::function<void(const MinibotClientPtr&)> handler);
#if __GNUC__ > 10
	void removeConnectedHandler(std::function<void(const MinibotClientPtr&)> handler);
	void removeDisconnectedHandler(std::function<void(const MinibotClientPtr&)> handler);
#endif

/* ** *****************************************************************
* Protected methods
** ** ****************************************************************/
protected:

	/**
	 * Handles asyncrhonous data reception
	 * @param error             Error code
	 * @param bytes_transferred Number of bytes transferred
	 */
	void asyncReadHandler(const boost::system::error_code& error, size_t bytes_transferred);
	/**
	 * Begins an asynchronous read operation
	 */
	void beginReceive();

	/**
	 * Analyzes received data and triggers the mechanisms to complete RPCs
	 * @param payload The received data
	 */
	void handleReceived(const std::vector<char>& payload);

	/**
	 * Calls handles for received messages
	 * @param handler The received message string
	 */
	void onConnected();

	/**
	 * Calls handles for received messages
	 * @param handler The received message string
	 */
	void onDisconnected();

	/**
	 * Calls handles for received messages
	 * @param handler The received message string
	 */
	void onMessageReceived(const std::string& s);



/* ** *****************************************************************
* Private methods
** ** ****************************************************************/
private:
/**
	 * Performs a RPC call on MinibotServer to execute a command and synchronously
	 * awaits for the response to arrive
	 * @param cmd     The execution request
	 * @return        The reply/response provided by the remote server, if any, nullptr otherwise.
	 */
	ReplyPtr rpc(const RequestPtr req);

	/**
	 * Aborts all RPC request releasing all waiting locks. To be used during disconnection.
	 */
	void abortAllRPC();

	/**
	 * Blocks the calling thread until a response for the given Request arrives from the server
	 * @param  cmdId [description]
	 * @param  reply [description]
	 * @return       [description]
	 */
	bool awaitResponse(const RequestPtr req, ReplyPtr& reply);

	/**
	 * Checks whether the response for a given command has arrived.
	 * For use of a condition variable
	 * @param  cmdId   The id of the command
	 * @param  aborted A value indicating whether the call was aborted (e.g. disconnection)
	 * @return         true if the response has arrived, false otherwise
	 */
	bool hasReponseArrived(const RequestPtr req, bool& aborted);

	/**
	 * Sends a request to the server through the underlying socket
	 * @param  rq The request to send
	 * @return    true if the request was successfully sent, false otherwise
	 */
	bool sendRequest(const RequestPtr rq);


/* ** *****************************************************************
* Constructors
** ** ****************************************************************/
public:
	/**
	 * Destructor
	 */
	~MinibotClient();

private:
	MinibotClient();
	// Disable copy constructor and assignment op.
	/**
	 * Copy constructor disabled
	 */
	MinibotClient(MinibotClient const& obj)        = delete;
	/**
	 * Copy assignment operator disabled
	 */
	MinibotClient& operator=(MinibotClient const&) = delete;


/* ** *****************************************************************
* Attributes
** ** ****************************************************************/
private:
	/**
	 * Service required for async communications
	 */
	boost::asio::io_service io_service;

	/**
	 * Background thread to run the service
	 */
	std::shared_ptr<boost::thread> serviceThreadPtr;

	/**
	 * Pointer to the socket object used to connect to the clips server
	 */
	std::shared_ptr<boost::asio::ip::tcp::socket> socketPtr;

	/**
	 * Buffer to receive messages asynchronously
	 */
	boost::asio::streambuf buffer;

	/**
	 * Stream used to read the buffer
	 */
	std::istream is;

	/**
	 * Protection lock for the pendingCommands map
	 */
	std::mutex pcmutex;

	/**
	 * Condition variable to notify RPC waiters their response has arrived
	 */
	std::condition_variable pccv;

	/**
	 * Stores the ids of requests sent that are awaiting for a reply;
	 * as well as the reply when it arrives
	 */
	std::map<uint32_t, ReplyPtr> pendingRequests;

	/**
	 * Stores handler functions for connect events
	 */
	std::vector<std::function<void(const MinibotClientPtr&)>> connectedHandlers;

	/**
	 * Stores handler functions for disconnection events
	 */
	std::vector<std::function<void(const MinibotClientPtr&)>> disconnectedHandlers;
};


} // End namespace
#endif // __MINIBOT_CLIENT_H__
