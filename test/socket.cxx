// C++
#include <algorithm>
#include <iostream>
#include <fstream>
#include <cassert>

// cosmos
#include <cosmos/fs/File.hxx>
#include <cosmos/fs/FileStatus.hxx>
#include <cosmos/net/aux.hxx>
#include <cosmos/net/inet/aux.hxx>
#include <cosmos/net/inet/TCPClientSocket.hxx>
#include <cosmos/net/inet/TCPListenSocket.hxx>
#include <cosmos/net/inet/UDPSocket.hxx>
#include <cosmos/net/message_header.hxx>
#include <cosmos/net/netlink/aux.hxx>
#include <cosmos/net/netlink/headers.hxx>
#include <cosmos/net/netlink/NetlinkOptions.hxx>
#include <cosmos/net/netlink/NetlinkSocket.hxx>
#include <cosmos/net/network.hxx>
#include <cosmos/net/unix/aux.hxx>
#include <cosmos/net/unix/UnixClientSocket.hxx>
#include <cosmos/net/unix/UnixDatagramSocket.hxx>
#include <cosmos/net/unix/UnixListenSocket.hxx>
#include <cosmos/proc/process.hxx>
#include <cosmos/thread/PosixThread.hxx>

// Test
#include "TestBase.hxx"

/*
 * this test checks some basic socket functionality based on a UDP4 socket
 */

class TestSocket :
		public cosmos::TestBase {
public:

	void runTests() override {
		checkBasics();
		checkOptions();
		checkUDP();
		checkTCP();
		checkUnix();
		checkMsgHeader();
		checkNetlink();
	}

	void subCheckSocketLevelOpts(cosmos::Socket &socket) {
		auto opts = socket.sockOptions();
		RUN_STEP("check-family", opts.getFamily() == cosmos::SocketFamily::INET);
		RUN_STEP("check-type", opts.getType() == cosmos::SocketType::DGRAM);
		RUN_STEP("check-no-accept-state", opts.getAcceptsConnections() == false);
		opts.bindToDevice("lo");
		RUN_STEP("check-bound-device-matches", opts.boundDeviceName() == "lo");
		RUN_STEP("check-no-last-error", opts.getLastError() == cosmos::Errno::NO_ERROR);
		opts.setReuseAddress(true);
		opts.setReusePort(true);
		opts.setKeepalive(true);
		try {
			opts.setMark(0x1010);
		} catch (const cosmos::ApiError &e) {
			RUN_STEP("verify-set-mark-requires-privs", e.errnum() == cosmos::Errno::PERMISSION);
		}

		auto linger = opts.getLinger();
		std::cout << "default linger on_off = " << linger.isEnabled() << " time = " << linger.time().count() << "\n";
		opts.setReceiveLowerBound(512);

		const auto mem_info = opts.getMemInfo();

		RUN_STEP("mem-info-size-matches", mem_info.size() == SK_MEMINFO_VARS);
		std::cout << "SNDBUF size: " << mem_info[cosmos::SocketOptions::MemInfo::SNDBUF] << "\n";
		for (const auto val: mem_info) {
			std::cerr << val << "\n";
		}
	}

	void subCheckIP4LevelOpts(cosmos::IP4Socket &socket) {
		auto opts = socket.ipOptions();

		opts.setBindAddressNoPort(true);
		opts.setFreeBind(true);
		opts.setLocalPortRange(0, 0);

		const auto [lower, upper] = opts.getLocalPortRange();

		std::cout << "lower port range = " << lower << " upper port range = " << upper << "\n";

		try {
			const auto mtu = opts.getMTU();
			std::cout << "mtu = " << mtu << " (but this shouldn't work!)\n";
		} catch (const cosmos::ApiError &e) {
			RUN_STEP("check-no-mtu-without-connect", e.errnum() == cosmos::Errno::NOT_CONNECTED);
		}

		opts.setPassSecurity(true);

		try {
			opts.getPeerSec();
		} catch (const cosmos::ApiError &e) {
			RUN_STEP("check-no-peer-sec", e.errnum() == cosmos::Errno::NO_PROTO_OPT);
		}

		opts.setReceivePacketInfo(true);
		opts.setReceiveErrors(true);
		opts.setReceiveOptions(true);
		opts.setReceiveRawOptions(true);
		opts.setReceiveOrigDestAddr(true);
		opts.setReceiveTOS(true);
		opts.setReceiveTTL(true);
		// only for raw sockets
		//opts.setRouterAlert(true);

		const cosmos::IP4Options::ToS tos_val{0x12};
		opts.setTypeOfService(tos_val);
		RUN_STEP("check-tos-opt-matches", opts.getTypeOfService() == tos_val);

		// requires admin
		//opts.setTransparentProxying(true);
		opts.setTimeToLive(10);
		RUN_STEP("check-ttl-opt-matches", opts.getTimeToLive() == 10);
	}

	void subCheckIP6LevelOpts(cosmos::IP6Socket &socket) {
		auto opts = socket.ipOptions();
		try {
			opts.setAddrForm(cosmos::SocketFamily::INET);
		} catch (const cosmos::ApiError &e) {
			RUN_STEP("verfy-addr-from-not-connected", e.errnum() == cosmos::Errno::NOT_CONNECTED);
		}

		try {
			const auto mtu = opts.getMTU();
			std::cout << "mtu = " << mtu << " (but this shouldn't work!)\n";
		} catch (const cosmos::ApiError &e) {
			RUN_STEP("check-no-mtu-without-connect", e.errnum() == cosmos::Errno::NOT_CONNECTED);
		}

		opts.setReceivePktInfo(true);
		opts.setReceiveErrors(true);
#if 0
		// delivers Errno::INVALID_ARG for some reason
		opts.setReceiveRoutingHeader(true);
		// these deliver Errno::NO_PROTO_OPT for some reason
		opts.setReceiveAuthHeader(true);
		opts.setReceiveHopLimit(true);
		// these deliver Errno::PERMISSION for some reason
		opts.setReceiveDestOpts(true);
		opts.setReceiveHopOpts(true);
#endif
	}

	void subCheckUDPLevelOpts(cosmos::UDP4Socket &socket) {
		auto opts = socket.udpOptions();

		opts.pushCork();
		opts.popCork();
		opts.setSendOffload(500);
		opts.setReceiveOffload(true);
	}

	void checkBasics() {
		START_TEST("basic socket tests");
		cosmos::UDP4Socket socket;
		RUN_STEP("check-initial-open-state", socket.isOpen());
		RUN_STEP("check-socket-protocol",
				socket.sockOptions().getProtocol() == cosmos::SocketProtocol{IPPROTO_UDP});
		RUN_STEP("check-socket-type",
				socket.sockOptions().getType() == cosmos::SocketType::DGRAM);
		const cosmos::IP4Address addr{cosmos::IP4_LOOPBACK_ADDR, 1234};
		cosmos::IP4Address addr2;

		socket.bind(addr);
		socket.getSockName(addr2);
		{
			cosmos::IP6Address addr3;
			EXPECT_EXCEPTION("getsockname-throws-on-bad-addr", static_cast<cosmos::Socket&>(socket).getSockName(addr3));
		}
		RUN_STEP("getsockname-matches-bound-addr", addr == addr2);

		socket.sockOptions().setBufLock(cosmos::SocketOptions::BufLockFlag::RCVBUF);

		RUN_STEP("get-buf-lock-matches", socket.sockOptions().getBufLock() == cosmos::SocketOptions::BufLockFlag::RCVBUF);

		socket.close();
		RUN_STEP("check-after-close-state", !socket.isOpen());
	}

	void checkOptions() {
		START_TEST("checking socket options");

		{
			cosmos::UDP4Socket socket;
			subCheckSocketLevelOpts(socket);
			subCheckIP4LevelOpts(socket);
			subCheckUDPLevelOpts(socket);
		}

		{
			cosmos::UDP6Socket socket6;
			subCheckIP6LevelOpts(socket6);
		}
	}

	void checkUDP() {
		START_TEST("udp socket test");

		{
			cosmos::UDP4Socket socket;
			cosmos::Errno error{cosmos::Errno::NO_ERROR};
			try {
				socket.send("");
			} catch (const cosmos::ApiError &e) {
				error = e.errnum();
			}

			RUN_STEP("send-without-bind-fails", error == cosmos::Errno::DEST_ADDR_REQ);

			RUN_STEP("udp4-socket-family-matches", socket.family() == cosmos::SocketFamily::INET);
			RUN_STEP("udp4-socket-type-matches", socket.type() == cosmos::SocketType::DGRAM);
			const auto rcv_to = cosmos::TimeVal{5, 512};
			socket.sockOptions().setReceiveTimeout(rcv_to);
			const auto rcv_to_back = socket.sockOptions().getReceiveTimeout();
			/* only compare the seconds, the sub-second part is
			 * subject to some granularity changes it seems */
			RUN_STEP("rcv-timeo-matches", rcv_to.tv_sec == rcv_to_back.tv_sec);
		}
		const cosmos::IP4Address here_addr{cosmos::IP4_LOOPBACK_ADDR, 1234};
		const cosmos::IP4Address there_addr{cosmos::IP4_LOOPBACK_ADDR, 1235};

		{
			cosmos::UDP4Socket here, there;
			here.bind(here_addr);
			there.bind(there_addr);
			here.connect(there_addr);
			there.connect(here_addr);

			{
				cosmos::IP4Address peer_addr;
				here.getPeerName(peer_addr);
				RUN_STEP("peer-name-matches",
						peer_addr == there_addr);
			}

			here.send("from-here");
			there.send("from-there");
			std::string msg;
			msg.resize(64);
			auto len = here.receive(msg.data(), msg.size());
			msg.resize(len);

			RUN_STEP("verify-from-there", msg == "from-there");
			msg.resize(64);
			len = there.receive(msg.data(), msg.size());
			msg.resize(len);
			RUN_STEP("verify-from-here", msg == "from-here");
		}

		{
			cosmos::UDP4Socket here, there;
			here.bind(here_addr);
			there.bind(there_addr);
			there.sendTo("hi-from-there", here_addr);
			std::string msg;
			msg.resize(64);
			auto [len, sender_addr] = here.receiveFrom(msg.data(), msg.size());
			msg.resize(len);

			RUN_STEP("verify-hi-from-there", msg == "hi-from-there");
			RUN_STEP("verify-sender-addr", sender_addr && *sender_addr == there_addr);
		}
	}

	void subCheckTCPLevelOpts(cosmos::TCP4ClientSocket &sock) {
		auto opts = sock.tcpOptions();

		std::ifstream congestion_control;
		congestion_control.open("/proc/sys/net/ipv4/tcp_allowed_congestion_control");
		if (congestion_control) {
			std::string setting;
			congestion_control >> setting;
			if (!congestion_control.fail()) {
				DOES_NOT_THROW("setting-congestion-control-works", opts.setCongestionControl(setting));
			}
		}

		opts.pushCork();
		opts.popCork();

		opts.setDeferAccept(std::chrono::seconds{10});

		auto info = opts.getInfo();
		std::cout << "tcpi_probes = " << (size_t)info.tcpi_probes << "\n";

		opts.setKeepaliveCount(5);
		opts.setKeepaliveIdleTime(std::chrono::seconds{10});
		opts.setKeepaliveInterval(std::chrono::seconds{5});
		opts.setMaxSegmentSize(500);
		opts.setNoDelay(true);
		opts.setQuickACK(true);
		opts.setSynCount(10);
		opts.setUserTimeout(std::chrono::milliseconds{15000});
		opts.setWindowClamp(1500);
		opts.setFastOpen(10);
		opts.setFastOpenConnect(true);
	}

	void subCheckTCP4ConnectionClientThread(const std::string client_msg, const std::string server_msg) {
		cosmos::TCP4ClientSocket socket;
		RUN_STEP("tcp4-client-socket-family", socket.family() == cosmos::SocketFamily::INET);
		RUN_STEP("tcp4-client-socket-type", socket.type() == cosmos::SocketType::STREAM);
		auto conn = socket.connect(cosmos::IP4Address{cosmos::IP4_LOOPBACK_ADDR, 1234});

		conn.send(client_msg);

		std::string msg;
		msg.resize(server_msg.size());
		conn.readAll(msg.data(), msg.size());

		conn.shutdown(cosmos::Socket::Direction::WRITE);

		RUN_STEP("server-msg-matches", msg == server_msg);
	}

	void subCheckTCP4Connection() {
		cosmos::TCP4ListenSocket listener;
		listener.sockOptions().setReuseAddress(true);
		listener.bind(cosmos::IP4Address{cosmos::IP4_LOOPBACK_ADDR, 1234});
		listener.listen(10);

		RUN_STEP("tcp4-listen-socket-family", listener.family() == cosmos::SocketFamily::INET);
		RUN_STEP("tcp4-listen-socket-type", listener.type() == cosmos::SocketType::STREAM);

		std::string server_msg{"message-from-server"};
		const std::string client_msg{"message-from-client"};

		cosmos::PosixThread thread{std::bind(&TestSocket::subCheckTCP4ConnectionClientThread, this, client_msg, server_msg)};

		cosmos::IP4Address peer;
		auto conn = listener.accept(&peer);
		RUN_STEP("tcp4-connection-socket-family", conn.family() == cosmos::SocketFamily::INET);
		RUN_STEP("tcp4-connection-socket-type", conn.type() == cosmos::SocketType::STREAM);
		DOES_NOT_THROW("accepting-client", conn.isOpen());
		std::cout << "client connected from " << peer.ipAsString() << ":" << peer.port() << "\n";

		conn.writeAll(server_msg);

		std::string msg;
		msg.resize(client_msg.size());
		conn.readAll(msg.data(), msg.size());

		RUN_STEP("client-msg-matches", msg == client_msg);

		auto bytes = conn.receive(msg.data(), msg.size());
		RUN_STEP("client-EOF-received", bytes == 0);

		thread.join();
	}

	void checkTCP() {
		START_TEST("tcp socket test");

		{
			cosmos::TCP4ClientSocket tcp_client;
			subCheckTCPLevelOpts(tcp_client);
		}

		subCheckTCP4Connection();
	}

	void subCheckUnixOptions(cosmos::UnixDatagramSocket &sock) {
		auto opts = sock.unixOptions();
		opts.setPassCredentials(true);
		opts.setPassSecurity(true);
		opts.setPeekOffset(true, 10);
		RUN_STEP("test-unix-options", true);
	}

	void subCheckUnixDgramXchange() {
		cosmos::UnixDatagramSocket first, second;

		RUN_STEP("unix-dgram-family", first.family() == cosmos::SocketFamily::UNIX);
		RUN_STEP("unix-dgram-type", first.type() == cosmos::SocketType::DGRAM);

		auto tempdir = getTempDir();
		const auto sockpath = tempdir.path() + "/unix-dgram-test";
		const cosmos::UnixAddress unix_addr{sockpath};
		first.bind(unix_addr);

		{
			cosmos::UnixAddress addr;
			first.getSockName(addr);
			RUN_STEP("unix-addr-getsockname-len-matches", addr == unix_addr);
		}

		std::cout << "using socket path" << sockpath << "\n";
		cosmos::FileStatus stat{sockpath};
		RUN_STEP("socket-path-exists", stat.valid() && stat.type().isSocket());

		second.connect(unix_addr);

		second.send("message-from-second");
		std::string msg;
		msg.resize(100);
		auto len = first.receive(msg.data(), msg.size());
		msg.resize(len);
		RUN_STEP("verify-message-matches", msg == "message-from-second");

		const auto sockpath_2nd = tempdir.path() + "/unix-dgram-test-2nd";
		second.bind(cosmos::UnixAddress{sockpath_2nd});
		first.sendTo("message-from-first", cosmos::UnixAddress{sockpath_2nd});
		msg.resize(100);
		auto [len2, sender_addr] = second.receiveFrom(msg.data(), msg.size());
		msg.resize(len2);
		RUN_STEP("verify-2nd-message-matches", msg == "message-from-first");

		RUN_STEP("verify-from-addr-matches", sender_addr && *sender_addr == unix_addr);
	}

	void subCheckAbstractAddress() {
		cosmos::UnixDatagramSocket first, second;
		const auto addr = cosmos::UnixAddress{"somepath", cosmos::UnixAddress::Abstract{true}};
		first.bind(addr);
		second.connect(addr);

		second.send("how about this?");
		std::string msg;
		msg.resize(100);
		auto len = first.receive(msg.data(), msg.size());
		msg.resize(len);

		RUN_STEP("verify-abstract-addr-msg-matches", msg == "how about this?");

		second.send("some more");
		const auto otheraddr = cosmos::UnixAddress{"otherpath", cosmos::UnixAddress::Abstract{true}};
		second.bind(otheraddr);
		auto [len2, fromaddr] = first.receiveFrom(msg.data(), msg.size());

		RUN_STEP("verify abstract-from-addr received", fromaddr != std::nullopt);
		RUN_STEP("verify from-addr-label", fromaddr->label() == "@otherpath");
		RUN_STEP("verify from-addr-is-abstract", fromaddr->isAbstract());
		RUN_STEP("verify from-addr-matches-addr", fromaddr == otheraddr);

		{
			sockaddr_un sun;
			cosmos::zero_object(sun);
			sun.sun_family = AF_UNIX;
			memcpy(sun.sun_path, "\0test", 5);

			cosmos::UnixAddress ua{sun, 2 + 5};

			RUN_STEP("verify UnixAddress-from-raw-abstract label",
					ua.label() == "@test");

			memcpy(sun.sun_path, "/tmp/test", 9);
			ua = cosmos::UnixAddress{sun, 2 + 9};
			RUN_STEP("verify UnixAddress-from-raw label",
					ua.label() == "/tmp/test");
		}
	}

	void subCheckUnixStreamConnections() {
		cosmos::UnixStreamListenSocket listener;
		cosmos::UnixStreamClientSocket client;

		const auto addr = cosmos::UnixAddress{"someaddr", cosmos::UnixAddress::Abstract{true}};
		listener.bind(addr);
		listener.listen(10);
		auto conn = client.connect(addr);
		auto conn2 = listener.accept();

		RUN_STEP("unix-stream-listen-family", listener.family() == cosmos::SocketFamily::UNIX);
		RUN_STEP("unix-stream-listen-type", listener.type() == cosmos::SocketType::STREAM);
		RUN_STEP("unix-stream-client-family", client.family() == cosmos::SocketFamily::UNIX);
		RUN_STEP("unix-stream-client-type", client.type() == cosmos::SocketType::STREAM);
		RUN_STEP("unix-stream-conn-family", conn.family() == cosmos::SocketFamily::UNIX);
		RUN_STEP("unix-stream-conn-type", conn.type() == cosmos::SocketType::STREAM);

		RUN_STEP("client-after-connect-invalid", !client.isOpen());
		RUN_STEP("connection-after-connect-valid", conn.isOpen());
		RUN_STEP("listener-after-accept-valid", listener.isOpen());
		RUN_STEP("connection2-after-accept-valid", conn2.isOpen());

		const std::string send_msg{"stream-mode-test"};
		conn.send(send_msg);
		std::string msg;
		msg.resize(send_msg.size());
		conn2.readAll(msg.data(), msg.size());
		RUN_STEP("msg-xchange-matches", msg == "stream-mode-test");

		auto creds = conn2.unixOptions().credentials();
		RUN_STEP("peer-credentials-pid-matches", cosmos::proc::get_own_pid() == creds.processID());
		RUN_STEP("peer-credentials-uid-matches", cosmos::proc::get_real_user_id() == creds.userID());
		RUN_STEP("peer-credentials-gid-matches", cosmos::proc::get_real_group_id() == creds.groupID());
	}

	void subCheckUnixSeqPacketConnections() {
		cosmos::UnixSeqPacketListenSocket listener;
		cosmos::UnixSeqPacketClientSocket client;
		const auto addr = cosmos::UnixAddress{"someaddr", cosmos::UnixAddress::Abstract{true}};
		listener.bind(addr);
		listener.listen(10);
		auto conn = client.connect(addr);
		auto conn2 = listener.accept();

		RUN_STEP("unix-seq-listen-family", listener.family() == cosmos::SocketFamily::UNIX);
		RUN_STEP("unix-seq-listen-type", listener.type() == cosmos::SocketType::SEQPACKET);
		RUN_STEP("unix-seq-client-family", client.family() == cosmos::SocketFamily::UNIX);
		RUN_STEP("unix-seq-client-type", client.type() == cosmos::SocketType::SEQPACKET);
		RUN_STEP("unix-seq-conn-family", conn.family() == cosmos::SocketFamily::UNIX);
		RUN_STEP("unix-seq-conn-type", conn.type() == cosmos::SocketType::SEQPACKET);

		const std::string send_msg{"seqpacket-mode-test"};
		conn.send(send_msg);
		std::string msg;
		msg.resize(100);
		auto len = conn2.receive(msg.data(), msg.size());
		msg.resize(len);
		RUN_STEP("seqpacket-xchange-matches", msg == "seqpacket-mode-test");
	}

	void subCheckCreateSocketPair() {
		{
			auto [first, second] = cosmos::net::create_dgram_socket_pair();

			RUN_STEP("socket-pair-fds-independent", first.fd() != second.fd());
			RUN_STEP("socket-pair-open", first.isOpen() == (second.isOpen() == true));
			RUN_STEP("socket-family-is-unix", first.sockOptions().getFamily() == cosmos::SocketFamily::UNIX);
			RUN_STEP("socket-type-is-dgram", first.sockOptions().getType() == cosmos::SocketType::DGRAM);

			first.send("testmsg");
			std::string msg;
			msg.resize(100);
			auto len = second.receive(msg.data(), msg.size());
			msg.resize(len);
			RUN_STEP("msg-xchange-on-dgram-pair-works", msg == "testmsg");
		}

		{
			auto [first, second] = cosmos::net::create_stream_socket_pair();
			RUN_STEP("socket-pair-fds-independent", first.fd() != second.fd());
			RUN_STEP("socket-pair-open", first.isOpen() == (second.isOpen() == true));
			RUN_STEP("socket-family-is-unix", first.sockOptions().getFamily() == cosmos::SocketFamily::UNIX);
			RUN_STEP("socket-type-is-stream", first.sockOptions().getType() == cosmos::SocketType::STREAM);

			const std::string msg{"streammsg"};
			first.send(msg);
			std::string msg2;
			msg2.resize(msg.size());
			second.readAll(msg2.data(), msg2.size());
			RUN_STEP("msg-xchange-on-stream-pair-works", msg == msg2);
		}

		{
			auto [first, second] = cosmos::net::create_seqpacket_socket_pair();

			RUN_STEP("socket-pair-fds-independent", first.fd() != second.fd());
			RUN_STEP("socket-pair-open", first.isOpen() == (second.isOpen() == true));
			RUN_STEP("socket-family-is-unix", first.sockOptions().getFamily() == cosmos::SocketFamily::UNIX);
			RUN_STEP("socket-type-is-dgram", first.sockOptions().getType() == cosmos::SocketType::SEQPACKET);

			first.send("testmsg");
			std::string msg;
			msg.resize(100);
			auto len = second.receive(msg.data(), msg.size());
			msg.resize(len);
			RUN_STEP("msg-xchange-on-seqpacket-pair-works", msg == "testmsg");
		}
	}

	void subCheckUnixCreds() {
		auto [first, second] = cosmos::net::create_dgram_socket_pair();
		auto opts = first.unixOptions();
		auto creds = opts.credentials();

		RUN_STEP("unix-credentials-match",
				creds.processID() == cosmos::proc::get_own_pid() &&
				creds.userID() == cosmos::proc::get_effective_user_id() &&
				creds.groupID() == cosmos::proc::get_effective_group_id());

		const auto local_groups = cosmos::proc::get_supplementary_groups();
		const auto socket_groups = opts.supplementaryGroups();

		RUN_STEP("same-number-of-supplementary-groups", local_groups.size() == socket_groups.size());
		bool all_equal = true;

		if (local_groups.size() == socket_groups.size()) {
			for (const auto group: local_groups) {
				if (std::find(
						socket_groups.begin(),
						socket_groups.end(),
						group) == socket_groups.end()) {
					all_equal = false;
				}
			}
		}

		RUN_STEP("supplementary-groups-equal", all_equal == true);

		auto proc_file = opts.pidfd();
		/* difficult to do something useful with the pidfd in this
		 * context. simply that the FD to ensure it is valid */
		cosmos::FileStatus status{proc_file.fd()};
		RUN_STEP("unix-pidfd-is-valid", true);
	}

	void checkUnix() {
		START_TEST("unix domain socket test");
		{
			cosmos::UnixDatagramSocket sock;
			subCheckUnixOptions(sock);

			const std::string path{"/some/path"};
			cosmos::UnixAddress addr{path};
			RUN_STEP("unix-addr-length-matches", addr.getPath().size() == path.size());
		}

		subCheckUnixDgramXchange();
		subCheckAbstractAddress();
		subCheckUnixStreamConnections();
		subCheckUnixSeqPacketConnections();
		subCheckCreateSocketPair();
		subCheckUnixCreds();
	}

	void checkMsgHeader() {
		START_TEST("sendmsg()/recvmsg() API test");

		subCheckTCPMsgHeader();
		subCheckUDPMsgHeader();
		subCheckUnixAncillaryMessage();
		subCheckIPSocketError();
		subCheckSocketAncillaryMessage();
		subCheckControlBlockAlignment();
	}

	void subCheckControlBlockAlignment() {
		/*
		 * the way we assemble outgoing ancillary messages bypasses
		 * some of the CMSG macros, therefore make sure size and
		 * content of multiple messages result in the same control
		 * buffer as when using CMSG macros as documented in man
		 * pages.
		 */

		cosmos::SendMessageHeader hdr;
		cosmos::TxTimeMessage time;
		time.setTime(cosmos::RealTime{100, 544});
		time.serialize(hdr);

		cosmos::TimestampingOptIdMessage optid;
		optid.setID(cosmos::TimestampPktId{500});
		optid.serialize(hdr);

		std::byte raw_block[CMSG_SPACE(sizeof(uint32_t)) + CMSG_SPACE(sizeof(uint64_t))];
		std::memset(raw_block, 0, sizeof(raw_block));
		struct msghdr raw_hdr;
		raw_hdr.msg_control = raw_block;
		raw_hdr.msg_controllen = sizeof(raw_block);

		struct cmsghdr *raw_ctrl = CMSG_FIRSTHDR(&raw_hdr);
		raw_ctrl->cmsg_level = SOL_SOCKET;
		raw_ctrl->cmsg_type = SCM_TXTIME;
		raw_ctrl->cmsg_len = CMSG_LEN(sizeof(uint64_t));
		uint64_t txtime = 100ULL * 1000 * 1000 * 1000 + 544;
		memcpy(CMSG_DATA(raw_ctrl), &txtime, sizeof(uint64_t));

		raw_ctrl = CMSG_NXTHDR(&raw_hdr, raw_ctrl);
		assert(raw_ctrl != nullptr);
		raw_ctrl->cmsg_level = SOL_SOCKET;
		raw_ctrl->cmsg_type = SCM_TS_OPT_ID;
		raw_ctrl->cmsg_len = CMSG_LEN(sizeof(uint32_t));
		uint32_t pkt_id = 500;
		memcpy(CMSG_DATA(raw_ctrl), &pkt_id, sizeof(uint32_t));

		RUN_STEP("block-size-equal", hdr.ctrl.size() == sizeof(raw_block));
		RUN_STEP("blocks-equal", memcmp(hdr.ctrl.raw(), raw_block, hdr.ctrl.size()) == 0);
	}

	void subCheckTCPMsgHeaderThread() {
		try {
			cosmos::TCP4ClientSocket socket;
			auto conn = socket.connect(cosmos::IP4Address{cosmos::IP4_LOOPBACK_ADDR, 1234});

			std::string part1, part2;
			part1.resize(5);
			part2.resize(5);
			cosmos::ReceiveMessageHeader header;
			header.iovec.push_back(cosmos::InputMemoryRegion{part1.data(), part1.size() + 1});
			header.iovec.push_back(cosmos::InputMemoryRegion{part2.data(), part2.size() + 1});

			while (header.iovec.leftBytes()) {
				conn.receiveMessage(header);
			}

			RUN_STEP("part1-recvmsg-equals", part1 == "part1");
			RUN_STEP("part2-recvmsg-equals", part2 == "part2");
		} catch (const std::exception &ex) {
			std::cerr << "TCPMsgHeaderThread failed: " << ex.what() << std::endl;
			RUN_STEP("tcp-msg-header-thread-failed", false);
		}
	}

	void subCheckTCPMsgHeader() {
		cosmos::TCP4ListenSocket listener;
		listener.sockOptions().setReuseAddress(true);
		listener.bind(cosmos::IP4Address{cosmos::IP4_LOOPBACK_ADDR, 1234});
		listener.listen(10);

		cosmos::PosixThread thread{std::bind(&TestSocket::subCheckTCPMsgHeaderThread, this)};

		auto conn = listener.accept();

		cosmos::SendMessageHeader header;
		const std::string part1{"part1"};
		const std::string part2{"part2"};
		header.iovec.push_back(cosmos::OutputMemoryRegion{part1.data(), part1.size() + 1});
		header.iovec.push_back(cosmos::OutputMemoryRegion{part2.data(), part2.size() + 1});

		while (header.iovec.leftBytes()) {
			conn.sendMessage(header);
		}

		thread.join();
	}

	void subCheckUDPMsgHeader() {
		const cosmos::IP4Address here_addr{cosmos::IP4_LOOPBACK_ADDR, 1234};
		const cosmos::IP4Address there_addr{cosmos::IP4_LOOPBACK_ADDR, 1235};

		cosmos::UDP4Socket here;
		here.bind(here_addr);

		const std::string send_part1{"udp-part1"};
		const std::string send_part2{"udp-part2"};

		{
			cosmos::UDP4Socket there;
			there.bind(there_addr);
			cosmos::SendMessageHeader header;
			header.iovec.push_back(cosmos::OutputMemoryRegion{send_part1.data(), send_part1.size() + 1});
			header.iovec.push_back(cosmos::OutputMemoryRegion{send_part2.data(), send_part2.size() + 1});
			while (header.iovec.leftBytes()) {
				there.sendMessageTo(header, here_addr);
			}
		}

		{
			cosmos::ReceiveMessageHeader header;
			std::string recv_part1, recv_part2;
			recv_part1.resize(send_part1.size());
			recv_part2.resize(send_part2.size());
			header.iovec.push_back(cosmos::InputMemoryRegion{recv_part1.data(), recv_part1.size() + 1});
			header.iovec.push_back(cosmos::InputMemoryRegion{recv_part2.data(), recv_part2.size() + 1});

			while (header.iovec.leftBytes()) {
				auto addr = here.receiveMessageFrom(header);
				RUN_STEP("verify-recvmsg-addr", addr && *addr == there_addr);
			}

			RUN_STEP("verify-parts-from-there", recv_part1 == send_part1 && recv_part2 == send_part2);
		}
	}

	void subCheckSocketAncillaryMessage() {
		cosmos::UDP4Socket sock_send, sock_recv;
		sock_recv.bind(cosmos::IP4Address{});
		cosmos::IP4Address addr;
		sock_recv.getSockName(addr);

		sock_send.sendTo("test", addr);
		sock_recv.sockOptions().setReceivePriority(true);

		cosmos::ReceiveMessageHeader header;
		std::string message;
		message.resize(100);
		header.iovec.push_back(cosmos::InputMemoryRegion{message.data(), message.size()});
		header.setControlBufferSize(1024);
		sock_recv.receiveMessage(header);

		message.resize(header.iovec[0].getLength());
		bool seen_priority = false;

		for (const auto &cmsg: header) {
			if (!cosmos::PriorityMessage::matches(cmsg)) {
				continue;
			}

			cosmos::PriorityMessage msg{cmsg};

			std::cout << "receive priority = " << msg.item() << "\n";
			seen_priority = true;
			break;
		}

		RUN_STEP("seen-receive-priority-auxdata", seen_priority);
	}

	void subCheckUnixAncillaryMessage() {
		auto [parent_sock, child_sock] = cosmos::net::create_dgram_socket_pair();
		child_sock.unixOptions().setPassCredentials(true);
		parent_sock.unixOptions().setPassCredentials(true);

		const auto parent_pid = cosmos::proc::get_own_pid();
		const auto parent_euid = cosmos::proc::get_effective_user_id();
		const auto parent_egid = cosmos::proc::get_effective_group_id();

		if (auto child = cosmos::proc::fork()) {
			child_sock.close();
			cosmos::File hosts{"/etc/hosts", cosmos::OpenMode::READ_ONLY};

			{
				cosmos::UnixRightsMessage msg;
				msg.addFD(hosts.fd().raw());

				cosmos::SendMessageHeader header;
				msg.serialize(header);
				parent_sock.sendMessage(header);
			}

			{
				cosmos::UnixCredentialsMessage msg;
				auto creds = cosmos::UnixCredentials{};
				creds.setCurrentCreds();
				msg.setCreds(creds);

				cosmos::SendMessageHeader header;
				msg.serialize(header);
				parent_sock.sendMessage(header);
			}

			auto res = cosmos::proc::wait(*child);

			RUN_STEP("unix-dgram-child-process-success", res && res->exitedSuccessfully());
		} else {
			parent_sock.close();
			cosmos::ReceiveMessageHeader header;
			RUN_STEP("verify-def-ctor-empty-ctrl-messages", header.begin() == header.end());
			header.setControlBufferSize(1024);
			RUN_STEP("verify-empty-control-buffer-emptyctrl-messages", header.begin() == header.end());

			bool saw_rights_msg = false;
			bool saw_creds_msg = false;

			while (!saw_rights_msg || !saw_creds_msg) {
				child_sock.receiveMessage(header);

				for (const auto &ctrl_message: header) {
					const auto type = ctrl_message.typeVariant();
					if (auto unix_msg = std::get_if<cosmos::UnixMessage>(&type); unix_msg) {
						switch(*unix_msg) {
							case cosmos::UnixMessage::RIGHTS: {
								saw_rights_msg = true;
								cosmos::UnixRightsMessage msg;
								msg.deserialize(ctrl_message);

								RUN_STEP("verify-one-fd-unclaimed", msg.numFDs() == 1);

								cosmos::UnixRightsMessage::FileNumVector vec;
								msg.takeFDs(vec);

								RUN_STEP("verify-one-fd-taken", vec.size() == 1);
								RUN_STEP("verify-no-fds-left", msg.numFDs() == 0);

								const auto hosts_num = vec[0];

								cosmos::FileDescriptor hosts_fd{hosts_num};
								cosmos::File hosts_file{hosts_fd, cosmos::AutoCloseFD{true}};

								RUN_STEP("verify-fd-valid", hosts_fd.valid());
								RUN_STEP("verify-file-valid", hosts_file.isOpen());

								cosmos::File hosts_file2{"/etc/hosts", cosmos::OpenMode::READ_ONLY};
								cosmos::FileStatus hosts_stat1{hosts_fd};
								cosmos::FileStatus hosts_stat2{hosts_file2.fd()};

								RUN_STEP("verify-hosts-fd-is-for-hosts", hosts_stat1.isSameFile(hosts_stat2));
								break;
							}
							case cosmos::UnixMessage::CREDENTIALS: {
								saw_creds_msg = true;
								cosmos::UnixCredentialsMessage msg;
								msg.deserialize(ctrl_message);
								auto peer_creds = msg.creds();

								RUN_STEP("verify-peer-pid-matches-parent", peer_creds.processID() == parent_pid);
								RUN_STEP("verify-peer-uid-matches-parent", peer_creds.userID() == parent_euid);
								RUN_STEP("verify-peer-gid-matches-parent", peer_creds.groupID() == parent_egid);

								break;
							}
							default: continue;
						}
					}
				}
			}
			RUN_STEP("verify-unix-rights-seen", saw_rights_msg);
			RUN_STEP("verify-unix-creds-seen", saw_creds_msg);
			cosmos::proc::exit(cosmos::ExitStatus::SUCCESS);
		}
	}

	void subCheckIPSocketError() {
		cosmos::UDP4Socket sock;
		sock.ipOptions().setReceiveErrors(true);
		const cosmos::IP4Address addr{cosmos::IP4_LOOPBACK_ADDR, 1111};
		const std::string testmsg{"testmsg"};
		sock.sendTo(testmsg, addr);
		cosmos::ReceiveMessageHeader header;
		header.setIOFlags({cosmos::MessageFlag::ERRQUEUE});
		header.setControlBufferSize(1024);
		std::string payload;
		payload.resize(1024);
		header.iovec.push_back({payload.data(), payload.size()});
		sock.receiveMessage(header);
		const auto received_bytes = payload.size() - header.iovec.leftBytes();
		payload.resize(received_bytes);
		RUN_STEP("sockerr-payload-matches-msg", payload == testmsg);
		bool found_sockerr = false;
		for (const auto &ctrl: header) {
			const auto type = ctrl.typeVariant();

			RUN_STEP("received-ip4-ctrl-msg",
					std::holds_alternative<cosmos::IP4Message>(type));
			const auto ip4_msg = std::get<cosmos::IP4Message>(type);
			RUN_STEP("received-ip4-socket-error", ip4_msg == cosmos::IP4Message::RECVERR);
			RUN_STEP("socket-error-matches", cosmos::IP4SocketErrorMessage::matches(ctrl) == true);
			cosmos::IP4SocketErrorMessage errmsg;
			errmsg.deserialize(ctrl);
			found_sockerr = true;
			auto errobj = errmsg.error();
			RUN_STEP("raw-sockerr-non-null", errobj != nullptr);
			RUN_STEP("sockerr-origin-is-icmp", errobj->origin() == cosmos::IP4SocketError::Origin::ICMP);
			RUN_STEP("sockerr-errnum-is-ECONNREF", errobj->errnum() == cosmos::Errno::CONN_REFUSED);
			std::cout << "icmp-error-type: " << (size_t)*errobj->icmpType() << std::endl;
			std::cout << "icmp-error-code: " << (size_t)*errobj->icmpCode() << std::endl;
			RUN_STEP("has-offender-addr", errobj->hasOffenderAddress());
			auto offender = errobj->offenderAddress();
			RUN_STEP("offender-addr-non-null", offender.has_value());
			std::cout << "offender is: " << offender->ipAsString() << ":" << offender->port() << std::endl;
		}
		RUN_STEP("seen-socket-error", found_sockerr);
	}

	void checkNetlink() {
		START_TEST("netlink socket test");
		cosmos::NetlinkSocket
			sock1{cosmos::NetlinkFamily::USERSOCK},
			sock2{cosmos::NetlinkFamily::USERSOCK};

		RUN_STEP("netlink-socket-family", sock1.family() == cosmos::SocketFamily::NETLINK);
		RUN_STEP("netlink-socket-type", sock1.type() == cosmos::SocketType::DGRAM);

		RUN_STEP("netlink-domain",
				sock1.sockOptions().getFamily() == cosmos::SocketFamily::NETLINK);

		sock1.options().setExtendedACKs(true);
		sock2.options().setEnablePacketInfo(true);

		sock1.bind(cosmos::NetlinkAddress{});
		sock2.bind(cosmos::NetlinkAddress{});

		cosmos::NetlinkAddress addr1, addr2;

		sock1.getSockName(addr1);
		sock2.getSockName(addr2);

		std::cout << "sock1 bound to port " << cosmos::to_integral(addr1.port()) << "\n";
		std::cout << "sock2 bound to port " << cosmos::to_integral(addr2.port()) << "\n";

		sock1.connect(addr2);
		sock2.connect(addr1);

		RUN_STEP("sock1 <-> sock2 connected", true);

		using NLHeader = cosmos::NetlinkHeader;

		std::string payload{"testpayload"};
		NLHeader header;
		header.setPayloadLength(payload.size());
		header.setType(NLHeader::MsgType{1234});
		header.setFlags(NLHeader::Flag::REQUEST);
		header.setSeqNr(123);
		header.setSenderID(addr1.port());

		std::vector<std::byte> data;
		data.resize(sizeof(header));
		std::memcpy(data.data(), &header, data.size());

		data.resize(data.size() + payload.size());
		std::memcpy(data.data() + sizeof(header), payload.c_str(), payload.size());

		const auto send_bytes = data.size();
		sock1.send(data.data(), send_bytes);

		data.resize(1024);

		NLHeader header2;

		cosmos::ReceiveMessageHeader msg_hdr;
		msg_hdr.iovec.resize(2);
		msg_hdr.iovec[0].setBase(&header2);
		msg_hdr.iovec[0].setLength(sizeof(header2));
		msg_hdr.iovec[1].setBase(data.data());
		msg_hdr.iovec[1].setLength(data.size());
		msg_hdr.setControlBufferSize(1024);
		const auto peer_addr = sock2.receiveMessage(msg_hdr);

		RUN_STEP("header-fully-received", msg_hdr.iovec[0].getLength() == 0);
		RUN_STEP("payload-fully-received", msg_hdr.iovec[1].getLength() == 1024 - payload.size());
		RUN_STEP("send_bytes matches recv_bytes", send_bytes == msg_hdr.lastIOCount());

		data.resize(data.size() - msg_hdr.iovec[1].getLength());

		RUN_STEP("peer-matches", peer_addr.family() == cosmos::SocketFamily::NETLINK && peer_addr.port() == addr1.port());

		RUN_STEP("payload-matches", std::memcmp(payload.data(), data.data(), payload.size()) == 0);

		bool found_info_msg = false;

		for (const auto &ctrl_msg: msg_hdr) {
			if (cosmos::NetlinkPacketInfoMessage::matches(ctrl_msg)) {
				cosmos::NetlinkPacketInfoMessage info_msg{ctrl_msg};
				RUN_STEP("packet-info-matches",
						info_msg.info().group() == cosmos::NetlinkGroup{});
				found_info_msg = true;
			}
		}

		RUN_STEP("found-netlink-pkt-info-aux-msg", found_info_msg);
	}
};

int main(const int argc, const char **argv) {
	TestSocket test;
	return test.run(argc, argv);
}
