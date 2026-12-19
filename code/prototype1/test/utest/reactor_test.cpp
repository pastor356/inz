#include "ReactorFixture.hpp"
#include "ReactorNewFixture.hpp"


TEST_F(ReactorUTest, InitTest) {
	auto connMock = std::make_unique<StrictMock<ConnectionMock>>();

	EXPECT_CALL(*sockPtr, accept())
		.WillOnce(Return(std::move(connMock)));

	EXPECT_CALL(*(demux.get()), registerNode(_, _))
		.Times(2);

	reactor->registerNode(acceptorNode, acceptorSocket);

	std::vector<IPoll::ReadyEvent> retVec;
	IPoll::ReadyEvent event;
	auto eventEnt = std::make_shared<IPoll::EventEntity>();
	eventEnt->node = acceptorNode;
	eventEnt->handler = acceptorSocket;

	event.entity = eventEnt;
	event.flags = EPOLLIN;

	retVec.push_back(event);

	EXPECT_CALL(*(demux.get()), wait)
		.WillOnce(Return(retVec));

	reactor->runOnce();
}




TEST_F(ReactorUTest, NodeInitializerTest) {

	std::shared_ptr<StrictMock<ContextMock>> monitoredNode = 
		std::make_shared<StrictMock<ContextMock>>();

	EXPECT_CALL(*(demux.get()), registerNode(_, _)).Times(2);
	EXPECT_CALL(*(demux.get()), deregisterNode(_)).Times(1);

	EXPECT_CALL(*(monitoredNode.get()), getDescriptor())
		.WillOnce(Return(3));

	EXPECT_CALL(*(monitoredNode.get()), getTopic())
		.WillOnce(Return(std::string{"topic1"}));

	EXPECT_CALL(*(monitoredNode.get()), isInitialized()).Times(2)
		.WillOnce(Return(false))
		.WillOnce(Return(true));

	EXPECT_CALL(*(monitoredNode.get()), recv(A<Packet&>(), 0))
		.Times(2).WillOnce(Return(IConnection::Status::SUCCESS))
				.WillOnce(Return(IConnection::Status::SUCCESS));


	reactor->registerNode(monitoredNode, nodeInitializer);

	std::vector<IPoll::ReadyEvent> retVec;
	auto eventEnt = std::make_shared<IPoll::EventEntity>(
			IPoll::EventEntity{monitoredNode, nodeInitializer, monitoredNode->getDescriptor()});

	IPoll::ReadyEvent event{eventEnt, EPOLLIN};

	retVec.push_back(event);

	EXPECT_CALL(*(demux.get()), wait()).Times(2)
		.WillOnce(Return(retVec))
		.WillOnce(Return(retVec));

	reactor->runOnce();
	reactor->runOnce();
}



TEST_F(ReactorUTest, InitSequenceTest) {
	std::shared_ptr<StrictMock<ContextMock>> monitoredNode = 
		std::make_shared<StrictMock<ContextMock>>();

	EXPECT_CALL(*(demux.get()), registerNode(_, _)).Times(2);
	EXPECT_CALL(*(demux.get()), deregisterNode(_)).Times(1);

	reactor->registerNode(monitoredNode, nodeInitializer);

	EXPECT_CALL(*(monitoredNode.get()), getDescriptor()).Times(2)
		.WillOnce(Return(3))
		.WillOnce(Return(3));

	EXPECT_CALL(*(monitoredNode.get()), isInitialized()).Times(2)
		.WillOnce(Return(false))
		.WillOnce(Return(true));

	/*
	 * 1) IConnectionHandler == InitialState -> Handshaker
	 * 2) IConnectionHandler == Handshaker -> Session
	 */
	EXPECT_CALL(*(monitoredNode.get()), recv(A<Packet&>(), 0)).Times(2)
			.WillOnce(Return(IConnection::Status::SUCCESS))
			.WillOnce(Return(IConnection::Status::SUCCESS));

	EXPECT_CALL(*(monitoredNode.get()), getTopic())
		.WillOnce(Return(std::string{"Dupa"}));

	auto ent = std::make_shared<IPoll::EventEntity>(
			IPoll::EventEntity{monitoredNode, 
						nodeInitializer, 
						monitoredNode->getDescriptor()});

	IPoll::ReadyEvent re = IPoll::ReadyEvent{ent, EPOLLIN};
	std::vector<IPoll::ReadyEvent> vec;
	vec.push_back(re);

	/*
	 * 1)  IConnectionHandler == InitialState -> Handshaker
	 * 2)  IConnectionHandler == Handshaker -> Session
	 */
	EXPECT_CALL(*(demux.get()), wait()).Times(2)
		.WillOnce(Return(vec))
		.WillOnce(Return(vec));

	reactor->runOnce();
	reactor->runOnce();

	vec.clear();

	auto newEnt = std::make_shared<IPoll::EventEntity>(
			IPoll::EventEntity{monitoredNode, 
						messageRouter, 
						monitoredNode->getDescriptor()});

	IPoll::ReadyEvent newRe{newEnt, EPOLLIN};
	vec.push_back(newRe);
}



