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
		std::cout << "client usage: ./cons_loadtest port topic login password" << std::endl;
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
		ROLE_CONS,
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

	double valToSend;

	data.payload.resize(valToSend);

	std::chrono::time_point<std::chrono::system_clock> recv_timepoint;
	std::chrono::system_clock::duration diff;

	int64_t recv_tp;

	uint64_t i = 0;
	while(quitflag != 1) {

		sess->recv(data);
		std::memcpy(&recv_tp, data.payload.data(), data.payload.size());

		auto received_duration = std::chrono::microseconds(recv_tp);
		std::chrono::system_clock::time_point received_tp(received_duration);

		diff = std::chrono::system_clock::now() - received_tp;

		auto diff_ms = std::chrono::duration_cast<std::chrono::milliseconds>(diff).count();
		std::cout << diff_ms << " ms, i=" << i++ << std::endl;

		data.header.clear();
		data.payload.clear();
	}

	std::cout << RED << "CONS CLIENT QUITS" << RESET <<  std::endl;

	return(0);
}
