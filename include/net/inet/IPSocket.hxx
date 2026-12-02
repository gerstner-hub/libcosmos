#pragma once

// cosmos
#include <cosmos/net/inet/IP4Options.hxx>
#include <cosmos/net/inet/IP6Options.hxx>
#include <cosmos/net/Socket.hxx>
#include <cosmos/net/traits.hxx>

namespace cosmos {

/// Base class for IPv4 or IPv6 based sockets.
/**
 * This is a base class for IPv4 / IPv6 based sockets like UDP4Socket and
 * TCP4ClientSocket. It provides access to IPv4 / IPv6 specific socket
 * options.
 *
 * IP4Socket and IP6Socket are the specific configurations for the IPv6 and
 * IPv4 protocols.
 **/
template <SocketFamily FAMILY>
class IPSocketT :
		public Socket {
public: // types

	using IPAddress = typename FamilyTraits<FAMILY>::Address;

public: // functions

	auto ipOptions() {
		return typename FamilyTraits<FAMILY>::Options{m_fd};
	}

	auto ipOptions() const {
		return typename FamilyTraits<FAMILY>::Options{m_fd};
	}

	/// Returns the current address that the socket is bound to, if any.
	void getSockName(IPAddress &addr) {
		Socket::getSockName(addr);
	}

	/// Returns the current address that the socket is connected to, if any.
	void getPeerName(IPAddress &addr) {
		Socket::getPeerName(addr);
	}

	SocketFamily family() const override {
		return FAMILY;
	}

protected: // functions

	/// \see Socket::Socket(const SocketFamily)
	IPSocketT(
			const SocketType type,
			const SocketFlags flags = SocketFlags{SocketFlag::CLOEXEC},
			const SocketProtocol protocol = SocketProtocol::DEFAULT) :
			Socket{FAMILY, type, flags, protocol} {}

	/// \see Socket::Socket(FileDescriptor)
	IPSocketT(FileDescriptor fd, const AutoCloseFD auto_close) :
			Socket{fd, auto_close}
	{}
};

class IP4Socket :
		public IPSocketT<SocketFamily::INET> {
protected:

	using IPSocketT::IPSocketT;
};

class IP6Socket :
		public IPSocketT<SocketFamily::INET6> {
public: // functions

	/// Access to options shared between IPv4 and IPv6 sockets.
	/**
	 * The documentation about which options for IPv4 are also valid on
	 * IPv6 sockets is a bit unclear. Generally the kernel supports
	 * operation on level IPPROTO_IP also on IPv6 sockets, although
	 * probably not all of the options make sense for IPv6. This accessor
	 * returns an IP4Options wrapper operating on the IPv6 socket to
	 * support this scenario.
	 **/
	auto ipCommonOptions() {
		return IP4Options{m_fd};
	}

	auto ipCommonOptions() const {
		return IP4Options{m_fd};
	}

protected:

	using IPSocketT::IPSocketT;
};

} // end ns
