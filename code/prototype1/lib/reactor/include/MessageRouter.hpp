#pragma once
#include <unordered_set>
#include <algorithm>
#include "EventHandler.hpp"
#include "IPoll.hpp"
#include "Reactor.hpp"


#define TopicRole_Pos			0x1
#define TOPICDATA_HEADERLEN		0x4
#define MSGTYPE_TOPICDATA		(uint8_t)(0xa << MsgType_Pos)
#define MSGTYPE_TOPICSUB		(uint8_t)(0xb << MsgType_Pos)
#define MSGTYPE_TOPICUNSUB		(uint8_t)(0xc << MsgType_Pos)

class MessageRouter: public EventHandler {
public:
	struct DataHeader {
		std::string topic;
		uint16_t dataLen;
	};

private:
	using NodeSet = std::vector<std::shared_ptr<IStateContext>>;

	std::weak_ptr<Reactor> reactor;
	std::shared_ptr<IDataAccessor> dataAccessor; // todo

	// shows topics and sub
	std::unordered_map<std::string, NodeSet> topicsToConnections;

	// shows each node's subscriptions
	std::unordered_map<std::shared_ptr<IStateContext>, 
						std::unordered_set<std::string>> nodeToTopics;


	DataHeader parseMsg(Packet const& packet) const;
	void trimDataHeader(Packet& packet);
	void addRouterHeader(Packet& packet, std::string_view currMsgTopic);
	void errorTrap(Packet& packet);

	int recvFlag = 0;
	int sendFlag = 0;

public:
	MessageRouter(std::shared_ptr<Reactor> poll, 
			std::shared_ptr<IDataAccessor> dataStorage, 
			int recvflag = 0, int sendflag = 0);

	void registerNode(std::string const& topic, std::shared_ptr<IStateContext> node);
	void deregisterNode(std::string const& topic, std::shared_ptr<IStateContext> node);
	void deregisterNode(std::shared_ptr<IStateContext> node);

	void handleRead(std::shared_ptr<IStateContext> node) override;
	void handleWrite(std::shared_ptr<IStateContext> node) override;
	void handleHup(std::shared_ptr<IStateContext> node) override;
	void handleError(std::shared_ptr<IStateContext> node) override;
};
