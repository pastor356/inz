#include "BaseQualityStrategy.hpp"


void BaseQualityStrategy::trimQosHeader(std::vector<uint8_t>& header) const {
    if (header.size() < QOSHEADER_LEN) return;

    for (size_t i = 0; i < QOSHEADER_LEN; ++i) {
        header.pop_back();
    }
}



IConnection::Status BaseQualityStrategy::sendPubAck(uint16_t packetId) const {
	Packet ackPacket;
    ackPacket.header.push_back(MSGTYPE_PUBACK);
    ackPacket.header.push_back(packetId & 0xff);
    ackPacket.header.push_back((packetId >> 8) & 0xff);

	logInfo << "sending PubAck";
	return(connection->send(ackPacket));
}



IConnection::Status BaseQualityStrategy::sendPubRec(uint16_t packetId) const {
	auto iter = pendingMessages.find(packetId);

	if(iter != pendingMessages.end() && 
			iter->second.state == QosState::WAIT_PUBREC) {
		std::string tmp;
		tmp.push_back(MSGTYPE_PUBREC);

		return(connection->send(tmp));
	}
	return(IConnection::Status::AGAIN);
}



IConnection::Status BaseQualityStrategy::sendPubRel(uint16_t packetId) const {
	auto iter = pendingMessages.find(packetId);

	if(iter != pendingMessages.end() && 
			iter->second.state == QosState::WAIT_PUBREL) {
		std::string tmp;
		tmp.push_back(MSGTYPE_PUBREL);

		return(connection->send(tmp));
	}

	return(IConnection::Status::AGAIN);
}


IConnection::Status BaseQualityStrategy::sendPubComp(uint16_t packetId) const {
	auto iter = pendingMessages.find(packetId);

	if(iter != pendingMessages.end() && 
			iter->second.state == QosState::WAIT_PUBCOMP) {
		std::string tmp;
		tmp.push_back(MSGTYPE_PUBCOMP);

		return(connection->send(tmp));
	}
	return(IConnection::Status::AGAIN);
}

IConnection::Status BaseQualityStrategy::recv(Packet& packet, int flag) const {
	return(connection->recv(packet, flag));
}

IConnection::Status BaseQualityStrategy::send(Packet& packet, int flag) const {
	return(connection->send(packet, flag));
}

