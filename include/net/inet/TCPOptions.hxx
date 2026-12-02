#pragma once

// C++
#include <chrono>

// cosmos
#include <cosmos/net/SockOptBase.hxx>
#include <cosmos/net/inet/tcp.hxx>

namespace cosmos {

// fwd. decl. for friend declarations below
template <SocketFamily family>
class TCPListenSocketT;

/// TCP level socket option setter/getter helper.
class COSMOS_API TCPOptions :
		public SockOptBase<OptLevel::TCP> {

	template <SocketFamily family>
	friend class TCPListenSocketT;

	template <SocketFamily family>
	friend class TCPClientSocketT;

	template <SocketFamily family>
	friend class TCPConnectionT;

public: // types

	enum class Name {
		/* bool */
		CORK             = TCP_CORK,
		NODELAY          = TCP_NODELAY,
		QUICKACK         = TCP_QUICKACK,
		/* int */
		DEFER_ACCEPT     = TCP_DEFER_ACCEPT,
		KEEPCNT          = TCP_KEEPCNT,
		KEEPIDLE         = TCP_KEEPIDLE,
		KEEPINTVL        = TCP_KEEPINTVL,
		LINGER2          = TCP_LINGER2,
		MAXSEG           = TCP_MAXSEG,
		SYNCNT           = TCP_SYNCNT,
		USER_TIMEOUT     = TCP_USER_TIMEOUT,
		WINDOW_CLAMP     = TCP_WINDOW_CLAMP,
		FASTOPEN         = TCP_FASTOPEN,
		FASTOPEN_CONNECT = TCP_FASTOPEN_CONNECT,
		/* string */
		CONGESTION       = TCP_CONGESTION,
		/* custom */
		INFO             = TCP_INFO
	};

	using enum Name;

public: // functions

	/* TCP_CA_NAME_MAX in the kernel */
	static constexpr size_t CONGESTION_CTRL_NAME_MAX = 16;

	/// Select the TCP congestion control algorithm on a per-socket basis.
	/**
	 * Unprivileged processes can select any of the algorithms listed in
	 * the "tcp_allowed_congestion_control" sysctl. Processes with
	 * CAP_NET_ADMIN can select any of the algorithms listed in the
	 * "tcp_available_congestion_control" sysctl.
	 **/
	COSMOS_DEFINE_STRING_OPTION(CONGESTION, CONGESTION_CTRL_NAME_MAX, CongestionControl);

	/// Don't send out partial frames.
	/**
	 * This accumulates data for bulk sending until the setting is disabled
	 * again. This can be useful to prepend headers before sending the
	 * payload or for improving throughput. There is currently a 200 ms
	 * ceiling for this setting after which data will be sent out anyway.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(CORK, Cork);

	void pushCork() {
		setCork(true);
	}

	void popCork() {
		setCork(false);
	}

	/// Allow a listener to be awakened only when data arrives on the socket.
	/**
	 * This reduces the number of TCP exchanges by not reacting to client
	 * side ACK packets, but waiting for the first actual data packet,
	 * before the connection is considered established. If this shortcut
	 * does not work for the given number of seconds then a fallback to
	 * the original behaviour is made to allow the connection to
	 * be established.
	 *
	 * This option is designed to reduce the latency for connection
	 * establishment e.g. in short lived TCP connections like the HTTP
	 * protocol.
	 **/
	void setDeferAccept(const std::chrono::seconds max_wait) {
		setIntOption(DEFER_ACCEPT, max_wait.count());
	}

	std::chrono::seconds getDeferAccept() const {
		return std::chrono::seconds{getIntOption(DEFER_ACCEPT)};
	}

	/// Returns a structure containing detailed state about the TCP socket.
	TCPInfo getInfo() const;

	/// Controls the maximum number of keepalive probes before dropping the connection.
	COSMOS_DEFINE_SCALAR_OPTION(size_t, KEEPCNT, KeepaliveCount);

	/// Sets the amount of connection idle time before the keepalive algorithm sets in.
	/**
	 * This is relevant if SocketOptions::setKeepalive() is enabled. This
	 * option sets the number of seconds of idle time (no exchange
	 * happened on the connection) before the keepalive algorithm starts
	 * doings its thing.
	 **/
	void setKeepaliveIdleTime(const std::chrono::seconds idle_time) {
		setIntOption(KEEPIDLE, idle_time.count());
	}

	std::chrono::seconds getKeepaliveIdleTime() const {
		return std::chrono::seconds{getIntOption(KEEPIDLE)};
	}

	/// Sets the time span between individual keepalive probes.
	/**
	 * When the keepalive algorithm is running then this setting defines
	 * the time in seconds between individual keepalive probes being sent.
	 **/
	void setKeepaliveInterval(const std::chrono::seconds interval) {
		setIntOption(KEEPINTVL, interval.count());
	}

	std::chrono::seconds getKeepaliveInterval() const {
		return std::chrono::seconds{getIntOption(KEEPINTVL)};
	}

	/// Sets the timeout in seconds for orphaned sockets to stay in FIN_WAIT2 state.
	/**
	 * This is different from the SocketOption::setLinger() setting. It is
	 * concerned with closed TCP connections that haven't yet left the
	 * FIN_WAIT2 state. This timeout determines the maximum wait time
	 * before the state is forcibly changed.
	 **/
	void setFinLinger(const std::chrono::seconds timeout) {
		setIntOption(LINGER2, timeout.count());
	}

	std::chrono::seconds getFinLinger() const {
		return std::chrono::seconds{getIntOption(LINGER2)};
	}

	/// Sets the maximum segment size for outgoing TCP packets.
	/**
	 * If this is set before a TCP connection is established then this
	 * also changes the MSS value announced to the other end of the
	 * connection.
	 *
	 * This setting is bound by the actual interface MTU on the lower
	 * level. If the TCP MSS is greater than the MTU, then the MSS will be
	 * ignored.
	 **/
	COSMOS_DEFINE_SCALAR_OPTION(size_t, MAXSEG, MaxSegmentSize);

	/// Disable the Nagle algorithm (accumulating data before sending).
	/**
	 * By default TCP accumulates multiple smaller packets before sending
	 * them over the wire, to optimize throughput. This can be problematic
	 * for interactive applications (e.g. character wise transmission of
	 * characters in terminal applications).
	 *
	 * By disabling this behaviour interactive applications become
	 * responsive, but the throughput might suffer. This option can be
	 * overridden by using setCork(). Setting the nodelay option causes an
	 * immediate flush, though, even if the cork is currently set.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(NODELAY, NoDelay);

	/// Enable or disable quick ACK mode.
	/**
	 * In quick ACK mode ACKs are sent out immediately, rather than
	 * delayed in accordance with normal TCP operation. This setting is not
	 * permanent but only influences the current state, which might change
	 * again depending on the internal TCP protocol processing.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(QUICKACK, QuickACK);

	/// Set the number of SYN retransmits before aborting a connection attempt.
	/**
	 * This cannot exceed 255.
	 **/
	COSMOS_DEFINE_SCALAR_OPTION(size_t, SYNCNT, SynCount);

	/// Maximum time that the TCP protocol is allowed to be stuck without terminating the connection.
	/**
	 * This affects the sending side of the protocol. If data remains
	 * unacknowledged or buffered data remains untransmitted (due to a
	 * zero window size) for the given amount of time, then the connection
	 * will be forcibly closed and an error of Errno::TIMEDOUT will be
	 * reported to the application.
	 *
	 * If set to zero then the system default will be applied, which will
	 * keep a typical WAN connection alive for 20 minutes even if no
	 * progress is made. The tuning of this parameter can allow
	 * connections to recover even after a long time, or to fail quickly
	 * in case of network errors.
	 *
	 * The option can be set in any state of the TCP connection, but only
	 * applies in certain TCP connection states like ESTABLISHED. This
	 * setting will override the TCP connection keepalive settings, if
	 * both are enabled.
	 *
	 * If set on a TCP Listening socket then this setting will be
	 * inherited by connections that are accept()'ed.
	 **/
	void setUserTimeout(const std::chrono::milliseconds timeout) {
		setIntOption(USER_TIMEOUT, timeout.count());
	}

	std::chrono::milliseconds getUserTimeout() const {
		return std::chrono::milliseconds(getIntOption(USER_TIMEOUT));
	}

	/// Bound the size of the advertised transmission window.
	/**
	 * The TCP window size determines how much data will be sent before
	 * the other end needs to transmit an ACK packet.
	 *
	 * This socket options sets an upper bound to this window size. The
	 * Linux kernel imposes a minimum size of half the size of the
	 * SOCK_MIN_RCVBUF option, though.
	 **/
	COSMOS_DEFINE_SCALAR_OPTION(size_t, WINDOW_CLAMP, WindowClamp);

	/// Enable TCP fast open (RFC 7413) on this socket.
	/**
	 * This setting specifies the maximum length of pending SYNs on the
	 * listener socket. With this option enabled `accept()` can return a
	 * socket available for read and write without the TCP connection
	 * handshake being completed.
	 *
	 * For the client-side equivalent for this see MessageFlag::FASTOPEN
	 * and setFastOpenConnect().
	 **/
	COSMOS_DEFINE_SCALAR_OPTION(size_t, FASTOPEN, FastOpen);

	/// Enable TCP fast open for the `connect()` system call.
	/**
	 * If a cookie is available for the destination during `connect()`
	 * time, then the kernel won't send out a SYN, but returns a connected
	 * socket immediately. The actual connection will only be established
	 * once data is written over the socket.
	 *
	 * This has implications on the behaviour of the socket:
	 *
	 * - if no write() is performed, but only a read() then this socket
	 *   will block indefinitely (because the connection is not
	 *   established).
	 * - read() and write() can return different errors than before,
	 *   because the connection may yet fail to be established.
	 *
	 * The order of calls with this option should always be similar to
	 * this:
	 *
	 * 1. sock.setFastOpenConnect(true);
	 * 2. sock.connect(...);
	 * 3. sock.write(...); // trigger SYN + data going out.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(FASTOPEN_CONNECT, FastOpenConnect);

protected: // functions

	using SockOptBase::SockOptBase;

	COSMOS_DEFINE_OPT_NAME_WRAPPERS();
};

}; // end ns
