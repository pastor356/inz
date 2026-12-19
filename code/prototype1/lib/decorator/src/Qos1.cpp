#include "Qos1.hpp"

IConnection::Status Qos1::send(std::string const& msg, int flag) const {
	Packet packet;
	packet.payload = msg;
	auto status = this->send(packet, flag);
	if(status != IConnection::Status::SUCCESS) return(status);
	return(status);
}


IConnection::Status Qos1::recv(std::string& msg, int flag) const {
	Packet packet;
	auto status = this->recv(packet, flag);
	if(status != IConnection::Status::SUCCESS) return(status);
	msg = packet.payload;
	return(status);
}



IConnection::Status Qos1::recv(Packet& packet, int flag) const {
	auto status = connection->recv(packet, flag);

	if(status != IConnection::Status::SUCCESS) {
		return(status);
	}

	auto pending = parseMsg(packet);

	if(!pending) return(IConnection::Status::ERROR);
	
	if(pending->msgType == MsgType::DATA) {
		status = sendPubAck(pending->packetId);
	} else if(pending->msgType == MsgType::PUBACK && 
			pending->state == QosState::FINISHED) { // this Msg

		packet.header.clear(); // clear header (contains MSGTYPE_PUBACK)

		auto iter = pendingMessages.find(pending->packetId);
		logInfo << "received PubAck";
		timer->cancelTimer(iter->second.timerId);

		// msg found in map
		if(iter != pendingMessages.end() && iter->second.state == QosState::WAIT_PUBACK) 
			pendingMessages.erase(iter);

		return(this->recv(packet, flag | MSG_DONTWAIT));
	}

	trimQosHeader(packet.header); 

	return(status);
}


std::shared_ptr<BaseQualityStrategy::PendingMessage> Qos1::parseMsg(Packet const& packet) const {
	auto retMsg = std::make_shared<PendingMessage>();

	size_t packHeaderSize = packet.header.size();
	uint16_t msb, lsb;

	if(packet.header.size() >= QOSHEADER_LEN) {
		retMsg->msgType = static_cast<MsgType>(packet.header[packHeaderSize - 3]);

		msb = static_cast<uint8_t>(packet.header[packHeaderSize - 1]);
		lsb = static_cast<uint8_t>(packet.header[packHeaderSize - 2]);

		retMsg->packetId = (msb << 8) | lsb;
		
		retMsg->state = (retMsg->msgType == MsgType::DATA)?
			QosState::WAIT_PUBACK : QosState::FINISHED;

		retMsg->lastSent = std::chrono::steady_clock::now(); 
		
		retMsg->packet = packet;

		return(retMsg);
	} else {
		logInfo << "Qos1::parseMsg(Packet&): header size is " 
			+ std::to_string(packet.header.size());
		return(nullptr);
	}
}




IConnection::Status Qos1::send(Packet& packet, int flag) const {
	// add QOS header
	packet.header.push_back(MSGTYPE_DATA);
	packet.header.push_back(this->currMsgId & 0xff);
	packet.header.push_back((this->currMsgId >> 0x8) & 0xff);

	uint16_t thisMsgId = currMsgId++;

	auto status = connection->send(packet, flag);

	auto timeoutDuration = std::chrono::seconds(3);
    auto timeWaitForAck = std::chrono::steady_clock::now() + timeoutDuration;

	auto tid = timer->addTimer(timeWaitForAck, [this, thisMsgId] () {
			this->retry(thisMsgId);
		});

	PendingMessage pending{thisMsgId, MsgType::DATA, 
		std::chrono::steady_clock::now(), packet,
		QosState::WAIT_PUBACK, 0, tid};

	pendingMessages.insert(std::pair<uint16_t, PendingMessage>(thisMsgId, pending));

	return(status);
}



void Qos1::retry(uint16_t packetId) const {
	auto it = pendingMessages.find(packetId);

	logInfo << std::string{"BaseQualityStrategy::retry(uint16_t)"};

	if(it == pendingMessages.end()) {
		logError << std::string{"BaseQualityStrategy::retry(uint16_t) failed: packet with id "} 
			+ std::to_string(packetId) + " is not in map";
			return;
	}

	++it->second.retries;
	auto timeoutDuration = std::chrono::seconds(3);
    auto timeWaitForAck = std::chrono::steady_clock::now() + timeoutDuration;

	auto tid = timer->addTimer(timeWaitForAck, [this, packetId]() {
		   this->retry(packetId);
	});

	it->second.timerId = tid;

	return;
}

Qos1::~Qos1() {
    if (!timer) {
        return;
    }

    for (const auto& [packetId, pending] : pendingMessages) {
        timer->cancelTimer(pending.timerId);
    }

    pendingMessages.clear();
}
