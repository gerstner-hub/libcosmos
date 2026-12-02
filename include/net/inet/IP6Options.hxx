#pragma once

// cosmos
#include <cosmos/dso_export.h>
#include <cosmos/net/inet/IPOptionsBase.hxx>
#include <cosmos/utils.hxx>

namespace cosmos {

/// IPv6 level socket option setter/getter helper.
/**
 * This helper type offers IPv6 level options that are shared between all IPv6
 * protocol based sockets.
 *
 * This type cannot be freely created, it can only be obtained via e.g.
 * UDP6Socket::ipOptions().
 **/
class COSMOS_API IP6Options :
		public IPOptionsBase<OptLevel::IPV6> {
	friend class IPSocketT<SocketFamily::INET6>;
public: // functions

	/// Turn the INET6 socket into a socket of a different address family.
	/**
	 * This is currently only possible for family == SocketFamily::INET.
	 * The IPv6 socket needs to be connected and bound to a
	 * v4-mapped-on-v6 address.
	 *
	 * The purpose of this is to allow to pass an IPv6 socket to programs
	 * that otherwise don't know how to deal with the IPv6 API.
	 **/
	void setAddrForm(const SocketFamily family) {
		setIntOption(OptName{IPV6_ADDRFORM}, to_integral(family));
	}

	/// Returns the currently known path MTU of the socket.
	/**
	 * This is only valid when the socket has been connected.
	 **/
	int getMTU() const {
		return getIntOption(OptName{IPV6_MTU});
	}

	/// Sets the MTU used for the socket.
	/**
	 * The MTU is limited by the device MTU or the path MTU, if path MTU
	 * discovery is enabled.
	 **/
	void setMTU(const int mtu) {
		setIntOption(OptName{IPV6_MTU}, mtu);
	}

	/// Gets the current MTU discovery mode setting for the socket.
	MTUDiscoveryMode getMTUDiscoveryMode() const {
		const auto int_mode = getIntOption(OptName{IPV6_MTU_DISCOVER});
		return MTUDiscoveryMode{int_mode};
	}

	/// Sets a new MTU discovery mode setting.
	void setMTUDiscoveryMode(const MTUDiscoveryMode mode) {
		setIntOption(OptName{IPV6_MTU_DISCOVER}, to_integral(mode));
	}

	/// Enable delivery of IPV6_PKTINFO control messages on incoming datagrams.
	/**
	 * These control messages contain a `struct in6_pktinfo`. This option
	 * is allowed only for SocketType::DGRAM or SocketType::RAW.
	 **/
	void setReceivePktInfo(const bool on_off) {
		setBoolOption(OptName{IPV6_RECVPKTINFO}, on_off);
	}

	bool getReceivePktInfo() const {
		return getBoolOption(OptName{IPV6_RECVPKTINFO});
	}

	/// Enable extended reliable error reporting for datagram sockets.
	/**
	 * \see IP4Options::setReceiveErrors().
	 **/
	void setReceiveErrors(const bool on_off) {
		setBoolOption(OptName{IPV6_RECVERR}, on_off);
	}

	bool getReceiveErrors() const {
		return getBoolOption(OptName{IPV6_RECVERR});
	}

	/// Enable delivery of routing header control messages.
	void setReceiveRoutingHeader(const bool on_off) {
		setBoolOption(OptName{IPV6_RTHDR}, on_off);
	}

	bool getReceiveRoutingHeader() const {
		return getBoolOption(OptName{IPV6_RTHDR});
	}

	/// Enable delivery of auth header control messages.
	void setReceiveAuthHeader(const bool on_off) {
		setBoolOption(OptName{IPV6_AUTHHDR}, on_off);
	}

	bool getReceiveAuthHeader() const {
		return getBoolOption(OptName{IPV6_AUTHHDR});
	}

	/// Enable delivery of of destination options control messages.
	void setReceiveDestOpts(const bool on_off) {
		setBoolOption(OptName{IPV6_DSTOPTS}, on_off);
	}

	bool getReceiveDestOpts() const {
		return getBoolOption(OptName{IPV6_DSTOPTS});
	}

	/// Enable delivery of hop options control messages.
	void setReceiveHopOpts(const bool on_off) {
		setBoolOption(OptName{IPV6_HOPOPTS}, on_off);
	}

	bool getReceiveHopOpts() const {
		return getBoolOption(OptName{IPV6_HOPOPTS});
	}

	/// Enable delivery of hop limit control messages.
	/**
	 * The hop info control message delivers an integer containing the
	 * hop count of the packet.
	 **/
	void setReceiveHopLimit(const bool on_off) {
		setBoolOption(OptName{IPV6_HOPLIMIT}, on_off);
	}

	bool getReceiveHopLimit() const {
		return getBoolOption(OptName{IPV6_HOPLIMIT});
	}

	/// Enable delivery of the IP packet checksum as an ancillary message.
	void setReceiveChecksum(const bool on_off) {
		setBoolOption(OptName{IP_CHECKSUM}, on_off);
	}

	bool getReceiveChecksum() const {
		return getBoolOption(OptName{IP_CHECKSUM});
	}

	/// Enable delivery of an ancillary message containing the original message size before fragmentation.
	void setReceiveFragmentSize(const bool on_off) {
		setBoolOption(OptName{IP_RECVFRAGSIZE}, on_off);
	}

	bool getReceiveFragmentSize() const {
		return getBoolOption(OptName{IP_RECVFRAGSIZE});
	}

	/// Pass to-be forwarded packets with the IP router alert option set to this socket.
	/**
	 * \see IP4Options::setRouterAlert()
	 **/
	void setRouterAlert(const bool on_off) {
		setBoolOption(OptName{IPV6_ROUTER_ALERT}, on_off);
	}

	bool getRouterAlert() const {
		return getBoolOption(OptName{IPV6_ROUTER_ALERT});
	}

	/// Set the unicast hop limit for the socket.
	/**
	 * If `hops` is -1 then the router default will be used. Otherwise the
	 * value should be between 0 and 255.
	 **/
	void setUnicastHops(const int hops) {
		setIntOption(OptName{IPV6_UNICAST_HOPS}, hops);
	}

	int getUnicastHops() const {
		return getIntOption(OptName{IPV6_UNICAST_HOPS});
	}

	/// Restrict the socket to sending and receiving IPv6 packets only.
	/**
	 * When this option is set then the same local port can be bound at
	 * the same time by an IPv4 and IPv6 application. If this option is
	 * unset then the same socket can be used to send and receive packets
	 * to and from IPv6 addresses and IPv4-mapped IPv6 addresses.
	 **/
	void setV6Only(const bool on_off) {
		setBoolOption(OptName{IPV6_V6ONLY}, on_off);
	}

	bool getV6Only() const {
		return getBoolOption(OptName{IPV6_V6ONLY});
	}

protected: // functions

	using IPOptionsBase::IPOptionsBase;
};

} // end ns
