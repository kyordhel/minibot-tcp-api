#include "client.h"
#include "request.h"
#include "reply.h"

using namespace minibot;
using namespace minibot::client;
namespace asio = boost::asio;
using asio::ip::tcp;


/* ** *****************************************************************
* Constructors
** ** ****************************************************************/
MinibotClient::MinibotClient() :
	is(&buffer){}


MinibotClient::~MinibotClient(){
	disconnect();
}


/* ** *****************************************************************
* Static methods
** ** ****************************************************************/
MinibotClientPtr MinibotClient::make_shared(){
	return std::shared_ptr<MinibotClient>(new MinibotClient());
}


/* ** *****************************************************************
* Public Methods
** ** ****************************************************************/
MinibotClientPtr MinibotClient::getPtr(){
	return shared_from_this();
}


bool MinibotClient::connect(const std::string& address, uint16_t port){
	if(socketPtr) return false;
	tcp::endpoint remote_endpoint{boost::asio::ip::address::from_string(address), port};
	socketPtr = std::make_shared<boost::asio::ip::tcp::socket>(io_service);
	try{
		socketPtr->connect(remote_endpoint);
	}
	catch(...){
		fprintf(stderr, "Could not connect to Minibot Server on %s:%u.\n", address.c_str(), port);
		fprintf(stderr, "Run the server and pass the right parameters.\n");
		return false;
	}

	buffer.prepare(0xffff);
	beginReceive();
	serviceThreadPtr = std::shared_ptr<boost::thread>( new boost::thread(
		[this](){
				this->io_service.run();
			}
	));
	onConnected();
	return true;
}


bool MinibotClient::connected(){
	return (socketPtr != nullptr) && socketPtr->is_open() ;
}


void MinibotClient::disconnect(){
	abortAllRPC();
	if(serviceThreadPtr){
		io_service.stop();
		serviceThreadPtr->join();
		onDisconnected();
	}
	socketPtr = NULL;
}



bool MinibotClient::mv(const float dist, const float angle, float& dx, float& dy, float& dt){
	RequestPtr req = MVRequest::make_shared(dist, angle);
	MVReplyPtr rpl = std::dynamic_pointer_cast<MVReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getResult(dx, dy, dt);
}


bool MinibotClient::getPwm(float& left, float& right){
	float _f, _b;
	return getPwm(left, right, _f, _b);
}


bool MinibotClient::getPwm(float& left, float& right, float& front, float& back){
	RequestPtr     req = GetPWMRequest::make_shared();
	GetPWMReplyPtr rpl = std::dynamic_pointer_cast<GetPWMReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getResult(left, right, front, back);
}


bool MinibotClient::setPwm(const float left, const float right, const float front, const float back){
	RequestPtr     req = SetPWMRequest::make_shared(left, right, front, back);
	SetPWMReplyPtr rpl = std::dynamic_pointer_cast<SetPWMReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getSuccess();
}



bool MinibotClient::setSpeed(const float left, const float right, const float front, const float back){
	RequestPtr       req = SetSpeedRequest::make_shared(left, right, front, back);
	SetSpeedReplyPtr rpl = std::dynamic_pointer_cast<SetSpeedReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getSuccess();
}

bool MinibotClient::readAllSensors(BatterySenRead& batt, DistSenRead& dist,
		            FloorSenRead& floor, LightSenRead& light){
	RequestPtr      req = ReadAllRequest::make_shared();
	ReadAllReplyPtr rpl = std::dynamic_pointer_cast<ReadAllReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getResult(batt, dist, floor, light);
}

bool MinibotClient::readAllSensors(sbatteryr_t& batt, std::vector<avtuple_t>& dist,
		            sfloorr_t& floor, slightr_t& light){
	RequestPtr      req = ReadAllRequest::make_shared();
	ReadAllReplyPtr rpl = std::dynamic_pointer_cast<ReadAllReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getResult(batt, dist, floor, light);
}

bool MinibotClient::readBatterySensor(BatterySenRead& r){
	RequestPtr          req = ReadBatteryRequest::make_shared();
	ReadBatteryReplyPtr rpl = std::dynamic_pointer_cast<ReadBatteryReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getResult(r);
}

bool MinibotClient::readBatterySensor(sbatteryr_t& r){
	RequestPtr          req = ReadBatteryRequest::make_shared();
	ReadBatteryReplyPtr rpl = std::dynamic_pointer_cast<ReadBatteryReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getResult(r);
}

bool MinibotClient::readBatterySensor(float& voltage, int& percentage){
	bool res;
	sbatteryr_t batt;
	voltage = percentage = -1;
	if(res = readBatterySensor(batt)){
		voltage    = batt.voltage;
		percentage = batt.percentage;
	}
	printf("Read battery sensor: %d\n", res);
	return res;
}

bool MinibotClient::readDistanceSensors(DistSenRead& r){
	RequestPtr           req = ReadDistanceRequest::make_shared();
	ReadDistanceReplyPtr rpl = std::dynamic_pointer_cast<ReadDistanceReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getResult(r);
}

bool MinibotClient::readDistanceSensors(std::vector<avtuple_t>& r){
	RequestPtr           req = ReadDistanceRequest::make_shared();
	ReadDistanceReplyPtr rpl = std::dynamic_pointer_cast<ReadDistanceReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getResult(r);
}

bool MinibotClient::readFloorSensors(FloorSenRead& r){
	RequestPtr        req = ReadFloorRequest::make_shared();
	ReadFloorReplyPtr rpl = std::dynamic_pointer_cast<ReadFloorReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getResult(r);
}

bool MinibotClient::readFloorSensors(sfloorr_t& r){
	RequestPtr        req = ReadFloorRequest::make_shared();
	ReadFloorReplyPtr rpl = std::dynamic_pointer_cast<ReadFloorReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getResult(r);
}

bool MinibotClient::readLightSensors(LightSenRead& r){
	RequestPtr        req = ReadLightRequest::make_shared();
	ReadLightReplyPtr rpl = std::dynamic_pointer_cast<ReadLightReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getResult(r);
}

bool MinibotClient::readLightSensors(slightr_t& r){
	RequestPtr        req = ReadLightRequest::make_shared();
	ReadLightReplyPtr rpl = std::dynamic_pointer_cast<ReadLightReply>(rpc(req));
	if(rpl == nullptr) return false;
	return rpl->getResult(r);
}


/* ** *****************************************************************
* Protected Methods
** ** ****************************************************************/
void MinibotClient::beginReceive(){
	asio::async_read(*socketPtr, buffer,
		asio::transfer_at_least(9),
		boost::bind(
			&MinibotClient::asyncReadHandler, this,
			boost::asio::placeholders::error,
			boost::asio::placeholders::bytes_transferred)
		);
}


void MinibotClient::asyncReadHandler(const boost::system::error_code& error, size_t bytes_transferred){
	if(error){
		disconnect();
		return;
	}

	do{
		// 1. Read message header to read only complete messages.
		// If header is incomplete, the bytes read are returned to the buffer
		uint32_t msgsize;
		is.read((char*)&msgsize, sizeof(msgsize));
		is.unget(); is.unget(); is.unget(); is.unget();
		if(buffer.size() < msgsize)
			break;
		// If message size is 4 or less (empty/malformed), discard.
		if(msgsize < 4) continue;
		// 2. Read the whole message. Bytes read are removed from the buffer by the istream
		std::vector<char> payload(msgsize, 0);
		is.read(payload.data(), msgsize);

		// 3. Handle the received message
		handleReceived(payload);
		// Repeat while buffer has data
	}while(buffer.size() > 0);

	beginReceive();
}


void MinibotClient::handleReceived(const std::vector<char>& payload){
	ReplyPtr rplptr = Reply::fromPayload(payload);
	if( rplptr ){
		if(rplptr->getReqId() == Reply::RequestIdNone){
			// ToDo: Trigger event for listening encoders/sensors
			// updateStatus(rplptr);
			return;
		}
		std::unique_lock<std::mutex> lock(pcmutex);
		if( !pendingRequests.count(rplptr->getReqId()) )  return;
		pendingRequests[rplptr->getReqId()] = rplptr;
		lock.unlock();
		pccv.notify_all();
	}
}


/* ** *****************************************************************
* Private Methods
** ** ****************************************************************/
void MinibotClient::abortAllRPC(){
	std::unique_lock<std::mutex> lock(pcmutex);
	pendingRequests.clear();
	lock.unlock();
	pccv.notify_all();
}


bool MinibotClient::awaitResponse(const RequestPtr req, ReplyPtr& reply){
	uint32_t reqId = req->getReqId();
	std::unique_lock<std::mutex> lock(pcmutex);
	bool aborted = false;
	do{
		pccv.wait(lock, [&]{ return hasReponseArrived(req, aborted); } );
	} while(!hasReponseArrived(req, aborted));
	if( (pendingRequests[reqId] == nullptr) || aborted)
		return false;
	reply   = pendingRequests[reqId];
	pendingRequests.erase(reqId);
	return true;
}



bool MinibotClient::hasReponseArrived(const RequestPtr req, bool& aborted){
	const uint32_t& reqId = req->getReqId();
	if( pendingRequests.count(reqId) < 1 ){
		aborted = true;
		return true;
	}
	return pendingRequests[reqId] != nullptr;
}



ReplyPtr MinibotClient::rpc(const RequestPtr req){
	const uint32_t& reqId = req->getReqId();
	if( !sendRequest(req) ) {fprintf(stderr, "Failed to send command\n"); return nullptr;}
	{std::lock_guard<std::mutex> lock(pcmutex);
		pendingRequests[reqId] = NULL;
	}
	ReplyPtr reply;
	if( !awaitResponse(req, reply) ) return nullptr;
	return reply;
}



bool MinibotClient::sendRequest(const RequestPtr rq){
	if(!socketPtr || !socketPtr->is_open() ) return false;
	socketPtr->send( asio::buffer(rq->getPayload()) );
	return true;
}




/* ** *****************************************************************
* Event handlers
** ** ****************************************************************/
void MinibotClient::onConnected(){
	for(auto it = connectedHandlers.begin(); it != connectedHandlers.end(); ++it){
		try{ (*it)( getPtr() ); }
		catch(int err){}
	}
}


void MinibotClient::onDisconnected(){
	for(auto it = disconnectedHandlers.begin(); it != disconnectedHandlers.end(); ++it){
		try{ (*it)( getPtr() ); }
		catch(int err){}
	}
}


void MinibotClient::addConnectedHandler(std::function<void(const MinibotClientPtr&)> handler){
	if(!handler) return;
	connectedHandlers.push_back(handler);
}


void MinibotClient::addDisconnectedHandler(std::function<void(const MinibotClientPtr&)> handler){
	if(!handler) return;
	disconnectedHandlers.push_back(handler);
}