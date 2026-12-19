#include "AppendRequest.hpp"
#include "ClientDatabaseAccessor.hpp"
#include "Scheduler.hpp"
#include "Qos1.hpp"
#include "IConnection.hpp"
#include <signal.h>
#include "Resolver.hpp"
#include "TimerQueue.hpp"
#include "TcpSocket.hpp"
#include "TcpConnection.hpp"
#include "Serializer.hpp"
#include "SessionClient.hpp"

#include <cstdio>

volatile sig_atomic_t quitflag = 0;
void sigint(int signo);

char appname[64];

int main(int argc, char* argv[]) {
	(void) argc;

	sigset_t mask;
	sigfillset(&mask);
	sigdelset(&mask, SIGINT);
	sigprocmask(SIG_SETMASK, &mask, NULL);

	struct sigaction act;
	act.sa_handler = sigint;
	act.sa_flags = 0; 
	sigemptyset(&act.sa_mask);
	sigaction(SIGINT, &act, NULL);

	
	auto db = std::make_shared<ClientDatabaseAccessor>(
				 std::string{"http://localhost:8086?db=consAppDB"});

	Resolver resolver;
	std::unique_ptr<ISocket> socket = std::make_unique<TcpSocket>(
			resolver.resolve("127.0.0.1", "4244", 
				SocketParams{AF_INET, SOCK_STREAM, SockRole::CLI, true}));


	auto conn = socket->connect(resolver.resolve("192.168.0.157", "4242", 
				SocketParams{AF_INET, SOCK_STREAM, SockRole::CLI, true}));


	auto timer = std::make_shared<TimerQueue>();

	Packet packet = Serializer::serializeInitial();

	conn->send(packet);

	packet = Serializer::serializeHandshake(
		ROLE_CONS,
		1,
		true,
		false,
		RIGHTS_USR,
		argv[1], // topic
		argv[2], // login
		argv[3], // password
		"secret");
	
	conn->send(packet); // Handshake
	Packet incoming;

	while(1) {
		auto status = conn->recv(incoming, MSG_DONTWAIT); // handshake ack
		if(status == IConnection::Status::SUCCESS) break;
	}

	conn = std::make_unique<Qos1>(std::move(conn), timer);

	auto sess = std::make_unique<SessionClient>(std::move(conn));

	Sample sampleToAppend;
	uint8_t topicLen;
	sampleToAppend.topic.reserve(sizeof(topicLen));

	while(quitflag != 1)  {
		incoming.header.clear();
		incoming.payload.clear();

		sess->recv(incoming);

		if(incoming.header.empty()) continue;

		topicLen = incoming.header[0];

		sampleToAppend.topic.resize(topicLen);

		sampleToAppend.topic.assign(incoming.header.begin() + 1, 
				incoming.header.begin() + 1 + topicLen); 

		std::memcpy(&sampleToAppend.value, 
				incoming.payload.data(), sizeof(sampleToAppend.value));

		sampleToAppend.timePoint = std::chrono::system_clock::now();

		db->append(sampleToAppend);
	}

	std::cout << "CONS_APP QUITS" << std::endl;

	return(0);
}



void sigint(int signo) {
	if(signo == SIGINT) {
		quitflag = 1;
	}
}
