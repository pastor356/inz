#include "MessageRouter.hpp"

MessageRouter::MessageRouter(std::shared_ptr<Reactor> poll, 
		std::shared_ptr<IDataAccessor> dataStorage, int recvflag, int sendflag): 
	reactor{poll}, dataAccessor{dataStorage}, recvFlag{recvflag}, sendFlag{sendflag} {}



void MessageRouter::handleRead(std::shared_ptr<IStateContext> node) {
	const char* methodName = "MessageRouter::handleRead(std::shared_ptr<IStateContext>)";
	Packet packet; 
	auto status = node->recv(packet, recvFlag);

	if(IConnection::Status::ERROR == status 
				|| IConnection::Status::HUP == status) {
		logError << std::string{methodName} + " got error on fd=" 
			+ std::to_string(node->getDescriptor());
	}

	logInfo << std::string{methodName} + ": got pack: " + packet.payload;

	if(packet.header.empty()) {
		logInfo << std::string{methodName} + ": got empty message";

		return;
	}
	
	std::string_view currMsgTopic;
	std::string topicToSubUnsub;
	
	uint8_t msgType = packet.header[0] & 0b11110000;

	if(msgType == MSGTYPE_TOPICDATA) {
		DataHeader dh = this->parseMsg(packet);

		packet.header.clear();

		std::unordered_map<std::string, NodeSet>::iterator nodesOnTopic 
				= topicsToConnections.find(dh.topic);

		if(nodesOnTopic == topicsToConnections.end()) {
			NodeSet newSet;
			newSet.push_back(node);

			auto result = topicsToConnections.emplace(dh.topic, std::move(newSet));
			nodesOnTopic = result.first;
		}

		currMsgTopic = nodesOnTopic->first;


		const auto& nodes = nodesOnTopic->second;

		for(size_t i = 0; i < nodes.size(); ++i) {
			if(nodes[i]->isConsumer()) {
				packet.header.clear();
				addRouterHeader(packet, currMsgTopic);
				nodes[i]->send(packet, sendFlag);
			}
		}

	} else if(msgType == MSGTYPE_TOPICSUB) {
		uint8_t topicLen = packet.header[1];
		topicToSubUnsub.assign(packet.header.begin() + 1, packet.header.begin() + 1 + topicLen);
		registerNode(topicToSubUnsub, node);
	} else if(msgType  == MSGTYPE_TOPICUNSUB) {
		uint8_t topicLen = packet.header[1];
		topicToSubUnsub.assign(packet.header.begin() + 1, packet.header.begin() + 1 + topicLen);
		deregisterNode(topicToSubUnsub, node);
	} else {

		errorTrap(packet);

	}
}


void MessageRouter::addRouterHeader(Packet& packet, std::string_view currMsgTopic) {
	uint8_t topicLen = static_cast<uint8_t>(currMsgTopic.size());
	packet.header.push_back(topicLen);
	for(uint8_t i = 0; i < topicLen; ++i) 
		packet.header.push_back(currMsgTopic[i]);
}


void MessageRouter::errorTrap(Packet& packet) {
	(void) packet;
	logError << "Unknown MSGTYPE.";
}



MessageRouter::DataHeader MessageRouter::parseMsg(Packet const& packet) const {
	const char* methodName = "MessageRouter::parseMsg(Packet const&)";
	DataHeader res;
	std::string topic;

	if(packet.header.size() < TOPICDATA_HEADERLEN) {
		logError << std::string{methodName} + " failed: invalid header length";
		return(res);
	}

	uint8_t msgType = packet.header[0];
	
	if(msgType != MSGTYPE_TOPICDATA) {
		logError << std::string{methodName} + " failed: invalid message type";
		return(res);
	}

	uint8_t topicLen = packet.header[1];

	res.topic.assign(packet.header.begin() + 2, packet.header.begin() + 2 + topicLen); 

	return(res);
}



void MessageRouter::trimDataHeader(Packet& packet) {
	if(packet.header.size() < TOPICDATA_HEADERLEN) return;

	for(uint8_t i = 0; i < TOPICDATA_HEADERLEN; ++i) {
		packet.header.pop_back();
	}
}



void MessageRouter::handleWrite(std::shared_ptr<IStateContext> node) {
	(void) node;
}

void MessageRouter::handleHup(std::shared_ptr<IStateContext> node) {
	if(auto strong = reactor.lock()) {
		strong->deregisterNode(node);
	}

	this->deregisterNode(node);
}

void MessageRouter::handleError(std::shared_ptr<IStateContext> node) {
	logInfo << "MessageRouter::handleError(Node&): error on descriptor " 
		+ std::to_string(node->getDescriptor());
}


void MessageRouter::registerNode(std::string const& topic, std::shared_ptr<IStateContext> node) {
	const char* methodName = 
		"MessageRouter::registerNode(std::string const&, std::shared_ptr<IStateContext>)";

	if(topicsToConnections.find(topic) != topicsToConnections.end()) {
		topicsToConnections[topic].push_back(node);
	} else {
		auto res = topicsToConnections.try_emplace(topic, std::vector{node});

		if(!res.second) {
			logError << std::string{methodName} + " failed to emplace new topic";
		}
	}

	nodeToTopics[node].insert(topic);
}



void MessageRouter::deregisterNode(std::string const& topic, std::shared_ptr<IStateContext> node) {
	const char* methodName = 
		"MessageRouter::deregisterNode(std::string const&, std::shared_ptr<IStateContext>)";

	std::unordered_map<std::shared_ptr<IStateContext>, 
						std::unordered_set<std::string>>::iterator topics = nodeToTopics.find(node);

	if(topics != nodeToTopics.end()) {
		std::unordered_set<std::string>::iterator top_it;
		std::unordered_map<std::string, NodeSet>::iterator con_it;

		if((top_it = topics->second.find(topic)) != topics->second.end()) {

			if((con_it = topicsToConnections.find(*top_it)) != topicsToConnections.end()) {

				auto& nodes = con_it->second;
				nodes.erase(std::remove(nodes.begin(), nodes.end(), node), nodes.end());

				if(nodes.empty()) topicsToConnections.erase(con_it);

				topics->second.erase(top_it);
			}
		}

	} else {
		logError << std::string{methodName} + " failed: node tries to unsubcribe, "
			"but it never subsribed to any topic";
	}
}


void MessageRouter::deregisterNode(std::shared_ptr<IStateContext> node) {
	std::unordered_map<
		std::shared_ptr<IStateContext>, 
		std::unordered_set<std::string>>::iterator it = nodeToTopics.find(node);

	std::vector<std::string> topics(it->second.begin(), it->second.end());

	if(it != nodeToTopics.end()) {
		for(auto& t: topics) {
			deregisterNode(t, node);
		}
	}
}
