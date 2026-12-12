#include "Session.hpp"
#include "Handshaker.hpp"
#include "DecoratorBuilder.hpp"
#include "MonitoredNode.hpp"
#include "InitialState.hpp"
#include "Serializer.hpp"

#include "QosMock.hpp"
#include "ConnectionMock.hpp"
#include "ContextMock.hpp"
#include "SessionFixture.hpp"


TEST_F(SessionTest, TransitionToSession) {
	monitoredNode->changeStateHandshake(state->getConnection(), monitoredNode);

	Packet packet = Serializer::serializeHandshake(
			ROLE_CONS,		// role
			1,			// qos
			true,		// creat
			true,		// newUsr
			RIGHTS_USR, // rights
			"topic1", 
			"login",
			"password",
			"secret"
	);

	Packet sendPack;
	EXPECT_CALL(*connMock, send(A<Packet&>(), 0)).Times(3)
		.WillOnce(DoAll(SaveArg<0>(&sendPack), // actual message
					Return(IConnection::Status::SUCCESS)))
		.WillOnce(Return(IConnection::Status::SUCCESS)) // ack in Handshaker::recv()
		.WillOnce(Return(IConnection::Status::SUCCESS)); // sessionId in Session::Session
	
	monitoredNode->send(packet, 0);

	EXPECT_CALL(*connMock, recv(A<Packet&>(), 0))
		.WillOnce(DoAll(SetArgReferee<0>(packet),
				Return(IConnection::Status::SUCCESS)));

	Packet incoming;
	monitoredNode->recv(incoming, 0);
	auto* handler = dynamic_cast<Session*>(monitoredNode->getHandler());
	EXPECT_NE(handler, nullptr);

	auto nodeAuth = nodeRegistry->findSession(handler->getId());

	EXPECT_EQ(nodeAuth.authData.login, std::string{"login"});
}


TEST_F(SessionTest, TransitionToTerminated) {
	UserAuth auth;
	auth.login = std::move(std::string{"login"});
	auth.password = std::move(std::string{"password"});
	auth.secret = std::move(std::string{"secret"});
	auth.rights = RIGHTS_USR;

	SessionConfig sc{};
	sc.authData = auth;
	
	EXPECT_CALL(*connMock, send(A<Packet&>(), 0)).Times(2)
		.WillOnce(Return(IConnection::Status::SUCCESS)) // to terminated
		.WillOnce(Return(IConnection::Status::ERROR)); // sessionId (in changeStateSession)

	monitoredNode->changeStateSession(state->getConnection(), monitoredNode, sc);

	auto* session = dynamic_cast<Session*>(monitoredNode->getHandler());
	EXPECT_NE(session, nullptr);


	Packet dummy;
	dummy.header.push_back(33);
	monitoredNode->send(dummy, 0);

	auto* handler = dynamic_cast<TerminatedState*>(monitoredNode->getHandler());

	EXPECT_NE(handler, nullptr);

	auto nodeAuth = nodeRegistry->findSession(session->getId());
	EXPECT_EQ(nodeAuth.authData.login, std::string{"login"});
	EXPECT_EQ(nodeAuth.authData.password, std::string{"password"});
	EXPECT_EQ(nodeAuth.authData.secret, std::string{"secret"});
}


TEST_F(SessionTest, TransitionTerminatedToSession) {
	UserAuth auth;
	auth.login = std::move(std::string{"login"});
	auth.password = std::move(std::string{"password"});
	auth.secret = std::move(std::string{"secret"});
	auth.rights = RIGHTS_USR;

	SessionConfig sessConf;
	sessConf.authData = auth;

	nodeRegistry->addSession(300, sessConf);

	monitoredNode->changeStateTerminated(monitoredNode, auth);

	Packet reconnectPack = Serializer::serializeReconnect(300);
	EXPECT_CALL(*connMock, recv(A<Packet&>(), 0))
		.WillOnce(DoAll(SetArgReferee<0>(reconnectPack),
				Return(IConnection::Status::SUCCESS)));

	EXPECT_CALL(*connMock, send(A<Packet&>(), 0))
		.WillOnce(Return(IConnection::Status::SUCCESS));

	(monitoredNode->getHandler())->setConnection(state->getConnection());

	auto* handler = dynamic_cast<ReconnectState*>(monitoredNode->getHandler());
	EXPECT_NE(handler, nullptr);

	Packet pack;
	monitoredNode->recv(pack, 0);

	auto* Sesshandler = dynamic_cast<Session*>(monitoredNode->getHandler());
	EXPECT_NE(Sesshandler, nullptr);
}



TEST_F(SessionTest, TransitionInitToSession) {
	Packet incoming;
	Packet init = Serializer::serializeInitial();
	Packet handshake = Serializer::serializeHandshake(
			ROLE_CONS,
			1,
			true,
			true,
			RIGHTS_USR,
			"topic",
			"login",
			"password",
			"secret"
	);

	EXPECT_CALL(*connMock, recv(A<Packet&>(), 0))
		.WillOnce(DoAll(SetArgReferee<0>(init),
					Return(IConnection::Status::SUCCESS)))
		.WillOnce(DoAll(SetArgReferee<0>(handshake),
					Return(IConnection::Status::SUCCESS)));

	EXPECT_CALL(*connMock, send(A<Packet&>(), 0)).Times(2)
		.WillOnce(Return(IConnection::Status::SUCCESS))
		.WillOnce(Return(IConnection::Status::SUCCESS));

	monitoredNode->recv(incoming, 0);

	auto* handshakeHandler = dynamic_cast<Handshaker*>(monitoredNode->getHandler());
	EXPECT_NE(handshakeHandler, nullptr);

	monitoredNode->recv(incoming, 0);

	auto* sessionHandler = dynamic_cast<Session*>(monitoredNode->getHandler());
	EXPECT_NE(sessionHandler, nullptr);

	auto newSessionAuth = nodeRegistry->findSession(sessionHandler->getId());
	EXPECT_EQ(newSessionAuth.authData.login, "login");
	EXPECT_EQ(newSessionAuth.authData.password, "password");
	EXPECT_EQ(newSessionAuth.authData.secret, "secret");
	EXPECT_EQ(newSessionAuth.authData.rights, RIGHTS_USR);

	auto node = dataAccessor->getUser(newSessionAuth.authData.login);
	EXPECT_EQ(node.login, "login");
	EXPECT_EQ(node.password, "password");
	EXPECT_EQ(node.secret, "secret");
	EXPECT_EQ(node.rights, RIGHTS_USR);
}
