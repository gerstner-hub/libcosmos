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
public: // types

	enum class Name {
		/* bool */
		RECVPKTINFO  = IPV6_RECVPKTINFO,
		RECVERR      = IPV6_RECVERR,
		RTHDR        = IPV6_RTHDR,
		AUTHHDR      = IPV6_AUTHHDR,
		DSTOPTS      = IPV6_DSTOPTS,
		HOPOPTS      = IPV6_HOPOPTS,
		HOPLIMIT     = IPV6_HOPLIMIT,
		ROUTER_ALERT = IPV6_ROUTER_ALERT,
		V6ONLY       = IPV6_V6ONLY,
		/* int */
		MTU          = IPV6_MTU,
		UNICAST_HOPS = IPV6_UNICAST_HOPS,
		/* int-like */
		ADDRFORM     = IPV6_ADDRFORM,
		MTU_DISCOVER = IPV6_MTU_DISCOVER
	};

	using enum Name;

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
	COSMOS_DEFINE_ENUM_SET_OPTION(SocketFamily, ADDRFORM, AddrForm);

	/// Get or set the currently known path MTU of the socket.
	/**
	 * This is only valid when the socket has been connected.
	 *
	 * On set the MTU is limited by the device MTU or the path MTU, if
	 * path MTU discovery is enabled.
	 **/
	COSMOS_DEFINE_INT_OPTION(MTU, MTU);

	/// Gets or sets the current MTU discovery mode setting for the socket.
	COSMOS_DEFINE_ENUM_OPTION(MTUDiscoveryMode, MTU_DISCOVER, MTUDiscoveryMode);

	/// Enable delivery of IPV6_PKTINFO control messages on incoming datagrams.
	/**
	 * These control messages contain a `struct in6_pktinfo`. This option
	 * is allowed only for SocketType::DGRAM or SocketType::RAW.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(RECVPKTINFO, ReceivePktInfo);

	/// Enable extended reliable error reporting for datagram sockets.
	/**
	 * \see IP4Options::setReceiveErrors().
	 **/
	COSMOS_DEFINE_BOOL_OPTION(RECVERR, ReceiveErrors);

	/// Enable delivery of routing header control messages.
	COSMOS_DEFINE_BOOL_OPTION(RTHDR, ReceiveRoutingHeader);

	/// Enable delivery of auth header control messages.
	COSMOS_DEFINE_BOOL_OPTION(AUTHHDR, ReceiveAuthHeader);

	/// Enable delivery of of destination options control messages.
	COSMOS_DEFINE_BOOL_OPTION(DSTOPTS, ReceiveDestOpts);

	/// Enable delivery of hop options control messages.
	COSMOS_DEFINE_BOOL_OPTION(HOPOPTS, ReceiveHopOpts);

	/// Enable delivery of hop limit control messages.
	/**
	 * The hop info control message delivers an integer containing the
	 * hop count of the packet.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(HOPLIMIT, ReceiveHopLimit);

	/// Pass to-be forwarded packets with the IP router alert option set to this socket.
	/**
	 * \see IP4Options::setRouterAlert()
	 **/
	COSMOS_DEFINE_BOOL_OPTION(ROUTER_ALERT, RouterAlert);

	/// Set the unicast hop limit for the socket.
	/**
	 * If `hops` is -1 then the router default will be used. Otherwise the
	 * value should be between 0 and 255.
	 **/
	COSMOS_DEFINE_INT_OPTION(UNICAST_HOPS, UnicastHops);

	/// Restrict the socket to sending and receiving IPv6 packets only.
	/**
	 * When this option is set then the same local port can be bound at
	 * the same time by an IPv4 and IPv6 application. If this option is
	 * unset then the same socket can be used to send and receive packets
	 * to and from IPv6 addresses and IPv4-mapped IPv6 addresses.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(V6ONLY, V6Only);

protected: // functions

	using IPOptionsBase::IPOptionsBase;

	COSMOS_DEFINE_OPT_NAME_WRAPPERS();
};

} // end ns
