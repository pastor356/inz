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

volatile sig_atomic_t quitflag = 0;

void sigint(int signo) {
	(void) signo;
	quitflag = 1;
}

int main(int argc, char* argv[]) {
	//enableLogger();
	sigset_t mask;
	struct sigaction act;

	sigfillset(&mask);
	sigdelset(&mask, SIGINT);
	act.sa_flags = 0;
	act.sa_handler = sigint;
	sigfillset(&act.sa_mask);
	sigaction(SIGINT, &act, NULL);

	if(argc < 4) {
		std::cout << "client usage: ./prod_loadtest port topic login password" << std::endl;
		exit(1);
	}

	std::string port{argv[1]};

	Resolver resolver;
	std::unique_ptr<ISocket> socket = std::make_unique<TcpSocket>(
			resolver.resolve("127.0.0.1", port, 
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
		argv[2], // topic
		argv[3], // login
		argv[4], // password
		"secret");
	
	conn->send(packet); // Handshake
	Packet incoming;
	sleep(1);
	conn->recv(incoming); // handshake ack

	//conn = std::make_unique<LiveMonitor>(std::move(conn), timer);
	conn = std::make_unique<Qos1>(std::move(conn), timer);

	auto sess = std::make_unique<SessionClient>(std::move(conn));

	incoming.header.clear();
	incoming.payload.clear();

	Packet data;
	data = Serializer::serializeData(argv[2]);

	double valToSend = 0;

	data.payload.resize(valToSend);

	for(size_t i = 0; i < 50 && (quitflag != 1); ++i) {
		sleep(3);

		auto timepoint = std::chrono::system_clock::now();
		auto dur = timepoint.time_since_epoch();
		auto micros = 
			std::chrono::duration_cast<std::chrono::microseconds>(dur).count();

		data = Serializer::serializeData(argv[2]);
		data.payload.resize(sizeof(micros));
		std::memcpy(data.payload.data(), &micros, sizeof(micros));

		sess->send(data);
		sess->recv(incoming, MSG_DONTWAIT);

		if(quitflag) break;

		data.header.clear();
		data.payload.clear();
	}

	std::cout << RED << "PROD CLIENT QUITS" << RESET << std::endl;

	return(0);
}
