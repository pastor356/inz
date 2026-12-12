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
	enableLogger();
	sigset_t mask;
	struct sigaction act;

	sigfillset(&mask);
	sigdelset(&mask, SIGINT);
	act.sa_flags = 0;
	act.sa_handler = sigint;
	sigfillset(&act.sa_mask);
	sigaction(SIGINT, &act, NULL);

	if(argc < 4) {
		std::cout << "client usage: ./client topic login password" << std::endl;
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
		"dupa");
	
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
	data = Serializer::serializeData(argv[1]);

	double valToSend;
	double phase = 0;

	data.payload.resize(valToSend);

	int pres = 10;

	auto calcSin = [pres](double x) -> double {
        double sum = 0;
        double curr = x;
        for (int i = 0; i < pres; i++){
            sum += curr;
            curr = curr*(-x*x)/((2*i + 3) * (2*i + 2));
        }

		return(sum);
	};


	for(size_t i = 0; i < 50; ++i) {
		//usleep(5 * 100 * 1000);
		sleep(1);

		phase += 0.1;
		valToSend = calcSin(phase);
		std::cout << valToSend << std::endl;

		data = Serializer::serializeData(argv[1]);
		data.payload.resize(sizeof(valToSend));
		std::memcpy(data.payload.data(), &valToSend, sizeof(valToSend));

		sess->send(data);
		sess->recv(incoming, MSG_DONTWAIT);
		if(quitflag) break;

		data.header.clear();
		data.payload.clear();
	}

	return(0);
}



