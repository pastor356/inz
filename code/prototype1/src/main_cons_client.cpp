#include "TcpSocket.hpp"
#include "TcpConnection.hpp"

#include "Session.hpp"
#include "SessionClient.hpp"
#include "Handshaker.hpp"
#include "DecoratorBuilder.hpp"
#include "MonitoredNode.hpp"
#include "InitialState.hpp"
#include "Serializer.hpp"

#include "MessageRouter.hpp"
#include "EchoRouter.hpp"
#include "AcceptorSocket.hpp"
#include "NodeInitializer.hpp"
#include "DatabaseAccessor.hpp"

#include "Reactor.hpp"
#include "Demultiplexer.hpp"
#include "Invoker.hpp"
#include "TimerQueue.hpp"
#include "TimerHandler.hpp"
#include "Colours.hpp"

#include <signal.h>
#include <cstdlib>

volatile sig_atomic_t quitflag = 0;

void sigint(int signo) {
	if(signo == SIGINT) quitflag = 1;
}


int main(int argc, char* argv[]) {
	//enableLogger();
	configureLogger("CLIENT");

	if(argc < 6) {
		std::cout << "cons client usage: "
			"./client [hostname] port topic login password secret" << std::endl;
		exit(1);
	}

	std::string hostname{};
	std::string port{};

	if(argc == 7) {
		hostname = argv[1];
		port = argv[2];
	} else {
		hostname = "localhost";
		port = argv[1];
	}


	Resolver resolver;
	std::unique_ptr<ISocket> socket = std::make_unique<TcpSocket>(
			resolver.resolve(hostname, port, 
				SocketParams{AF_INET, SOCK_STREAM, SockRole::CLI, false}));


	auto conn = socket->connect(resolver.resolve("127.0.0.1", "4242", 
				SocketParams{AF_INET, SOCK_STREAM, SockRole::CLI, true}));


	auto timer = std::make_shared<TimerQueue>();

	Packet packet = Serializer::serializeInitial();

	conn->send(packet);

	packet = Serializer::serializeHandshake(
		ROLE_CONS,
		1,
		false,
		false,
		RIGHTS_USR,
		argv[2], // topic
		argv[3], // login
		argv[4], // password
		argv[5]  // secret
	);
	
	conn->send(packet); // Handshake

	Packet incoming;
	conn->recv(incoming); // handshake ack

	//conn = std::make_unique<LiveMonitor>(std::move(conn), timer);
	conn = std::make_unique<Qos1>(std::move(conn), timer);

	auto sess = std::make_unique<SessionClient>(std::move(conn));

	incoming.header.clear();
	incoming.payload.clear();

	IConnection::Status status;
	std::string topic; 
	uint8_t topicLen;

	while(quitflag == 0) {
		status = sess->recv(incoming);

		if(status != IConnection::Status::SUCCESS) 
			logInfo << "recv status is != SUCCESS";


		if(incoming.header.size() == 0) break;

		topicLen = incoming.header[0];
		topic.assign(incoming.header.begin() + 1, incoming.header.begin() + 1 + topicLen);

		std::cout << "\nGot message on topic " << GREEN 
			<< topic <<  RESET  << " with content:\n\t" << YELLOW << incoming.payload
			<< RESET << std::endl;

		incoming.header.clear();
		incoming.payload.clear();
	}

	return(EXIT_SUCCESS);
}

