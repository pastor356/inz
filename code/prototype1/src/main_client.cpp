#include "TcpSocket.hpp"
#include "TcpConnection.hpp"

#include "Session.hpp"
#include "Handshaker.hpp"
#include "DecoratorBuilder.hpp"
#include "MonitoredNode.hpp"
#include "InitialState.hpp"
#include "Serializer.hpp"
#include "SessionClient.hpp"

#include "MessageRouter.hpp"
#include "AcceptorSocket.hpp"
#include "NodeInitializer.hpp"
#include "TimerQueue.hpp"

#include "Reactor.hpp"
#include "Demultiplexer.hpp"
#include "Invoker.hpp"

#include <signal.h>
#include <unistd.h>

void sigint(int signo) {
	(void) signo;
}

int main(int argc, char* argv[]) {
	sigset_t mask;
	struct sigaction act;

	sigfillset(&mask);
	sigdelset(&mask, SIGINT);
	act.sa_flags = 0;
	act.sa_handler = sigint;
	sigfillset(&act.sa_mask);
	sigaction(SIGINT, &act, NULL);

	if(argc < 6) {
		std::cout << "client usage: ./client topic login password message #messages" << std::endl;
		exit(1);
	}

	Resolver resolver;
	std::unique_ptr<ISocket> socket = std::make_unique<TcpSocket>(
			resolver.resolve("127.0.0.1", "4243", 
				SocketParams{AF_INET, SOCK_STREAM, SockRole::CLI, true}));


	auto conn = socket->connect(resolver.resolve("127.0.0.1", "4242", 
				SocketParams{AF_INET, SOCK_STREAM, SockRole::CLI, true}));


	auto timer = std::make_shared<TimerQueue>();

	Packet packet = Serializer::serializeInitial();

	conn->send(packet);

	packet = Serializer::serializeHandshake(
		ROLE_PROD,
		1,
		false,
		false,
		RIGHTS_USR,
		argv[1], // topic
		argv[2], // login
		argv[3], // password
		"secret");
	
	conn->send(packet); // Handshake
	Packet incoming;
	conn->recv(incoming); // handshake ack

	//conn = std::make_unique<LiveMonitor>(std::move(conn), timer);
	conn = std::make_unique<Qos1>(std::move(conn), timer);

	auto sess = std::make_unique<SessionClient>(std::move(conn));


	incoming.header.clear();
	incoming.payload.clear();

	size_t nmsg = atoi(argv[5]);
	uint64_t value = atoll(argv[4]);

	Packet data;
	data = Serializer::serializeData(argv[1]);

	data.payload.resize(sizeof(value));
	std::memcpy(data.payload.data(), &value, sizeof(value));

	for(size_t i = 0; i < nmsg; ++i) {
		sleep(1);
		sess->send(data);
		std::cout << "SENT MESSAGE No: " << i << std::endl;
		sess->recv(incoming, MSG_DONTWAIT);
	}

	sigset_t suspendmask;
	sigfillset(&suspendmask);
	sigdelset(&suspendmask, SIGINT);
	sigsuspend(&suspendmask);

	std::cout << "\nCLIENT QUITS\n";

	return(0);
}
