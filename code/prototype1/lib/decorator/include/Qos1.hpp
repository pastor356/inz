#pragma once
#include "BaseQualityStrategy.hpp"



class Qos1: public BaseQualityStrategy {
protected:

	IConnection::Status sendPubAck(uint16_t packetId) const override;
	IConnection::Status sendPubRec(uint16_t packetId) const override;
	IConnection::Status sendPubRel(uint16_t packetId) const override;
	IConnection::Status sendPubComp(uint16_t packetId) const override;

	void trimQosHeader(std::vector<uint8_t>& header) const override;
	void retry(uint16_t packetId) const;

public:
	std::shared_ptr<BaseQualityStrategy::PendingMessage> 
		parseMsg(Packet const& packet) const override;  // PRIVATE

	using BaseQualityStrategy::BaseQualityStrategy;


	IConnection::Status send(Packet& packet, int flag = 0) const override;
	IConnection::Status recv(Packet& packet, int flag = 0) const override;

	IConnection::Status send(std::string const& msg, int flag = 0) const override;
	IConnection::Status recv(std::string& msg, int flag = 0) const override;
};
