#pragma once
#include "BaseQualityStrategy.hpp"



class Qos1: public BaseQualityStrategy {
protected:
	void retry(uint16_t packetId) const;
public:
	std::shared_ptr<BaseQualityStrategy::PendingMessage> 
		parseMsg(Packet const& packet) const;

	using BaseQualityStrategy::BaseQualityStrategy;


	IConnection::Status send(Packet& packet, int flag = 0) const override;
	IConnection::Status recv(Packet& packet, int flag = 0) const override;

	IConnection::Status send(std::string const& msg, int flag = 0) const override;
	IConnection::Status recv(std::string& msg, int flag = 0) const override;
	~Qos1();
};
