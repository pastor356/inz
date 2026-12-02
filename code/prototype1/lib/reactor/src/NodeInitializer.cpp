#include "NodeInitializer.hpp"


NodeInitializer::NodeInitializer(std::shared_ptr<Reactor> poll, 
		std::shared_ptr<EventHandler> messRouter): 
	reactor{poll}, messageRouter{messRouter} {}
	

void NodeInitializer::handleRead(std::shared_ptr<IStateContext> node) {
	const char* methodName = "NodeInitializer::handleRead(std::shared_ptr<IStateContext>)";
	Packet packet;

	auto status = node->recv(packet, 0);

	if(status == IConnection::Status::ERROR) onRecvFailure(node);

	if(node->isInitialized()) {
		if(auto r = reactor.lock()) {
			r->deregisterNode(node);
			r->registerNode(node, this->messageRouter);

			auto* mrPtr = dynamic_cast<MessageRouter*>(messageRouter.get());
			if(mrPtr) {
				mrPtr->registerNode(node->getTopic(), node);
			} else {
				logError << std::string{methodName} + ": mrPtr in nullptr";
			}
		}
	}

	if(status != IConnection::Status::SUCCESS) {
		logError << std::string{methodName} + " failed: status != SUCCESS";
	}
}



void NodeInitializer::handleWrite(std::shared_ptr<IStateContext> node) {
	(void) node;
}

void NodeInitializer::handleHup(std::shared_ptr<IStateContext> node) {
	(void) node;
}


void NodeInitializer::handleError(std::shared_ptr<IStateContext> node) {
	(void) node;
}

void NodeInitializer::onRecvFailure(std::shared_ptr<IStateContext> node) {
	if(auto strong = reactor.lock()) {
		strong->deregisterNode(node);
	}
	logInfo << std::string{"NodeInitializer::onRecvFailure(std::shared_ptr<IStateContext>)"} 
		+ " called for node";
}
