#pragma once

// C++
#include <span>
#include <utility>

// cosmos
#include <cosmos/dso_export.h>
#include <cosmos/net/inet/IPOptionsBase.hxx>
#include <cosmos/utils.hxx>

namespace cosmos {

/// IPv4 level socket option setter/getter helper.
/**
 * This helper type offers IPv4 level options that are shared between all IPv4
 * protocol based sockets.
 *
 * This type cannot be freely created, but can only be obtained via e.g.
 * UDP4Socket::ipOptions(). The type is also used with IP6Sockets, since most
 * options on this level are also implemented for IP6Socket.
 **/
class COSMOS_API IP4Options :
		public IPOptionsBase<OptLevel::IP> {
	friend class IPSocketT<SocketFamily::INET>;
	friend class IP6Socket;
public: // types

	enum class Name {
		/* bool */
		BIND_ADDRESS_NO_PORT = IP_BIND_ADDRESS_NO_PORT,
		FREEBIND             = IP_FREEBIND,
		HDRINCL              = IP_HDRINCL,
		NODEFRAG             = IP_NODEFRAG,
		PASSSEC              = IP_PASSSEC,
		PKTINFO              = IP_PKTINFO,
		RECVERR              = IP_RECVERR,
		RECVOPTS             = IP_RECVOPTS,
		RETOPTS              = IP_RETOPTS,
		RECVORIGDSTADDR      = IP_RECVORIGDSTADDR,
		RECVTOS              = IP_RECVTOS,
		RECVTTL              = IP_RECVTTL,
		ROUTER_ALERT         = IP_ROUTER_ALERT,
		TRANSPARENT          = IP_TRANSPARENT,
		MULTICAST_ALL        = IP_MULTICAST_ALL,
		MULTICAST_LOOP       = IP_MULTICAST_LOOP,
		CHECKSUM             = IP_CHECKSUM,
		RECVFRAGSIZE         = IP_RECVFRAGSIZE,
		/* int */
		MTU                  = IP_MTU,
		TTL                  = IP_TTL,
		/* int-like */
		LOCAL_PORT_RANGE     = IP_LOCAL_PORT_RANGE,
		MTU_DISCOVER         = IP_MTU_DISCOVER,
		TOS                  = IP_TOS,
		MULTICAST_TTL        = IP_MULTICAST_TTL,
		MINTTL               = IP_MINTTL,
		/* custom */
		OPTIONS              = IP_OPTIONS,
	};

	using enum Name;

	/// IP type-of-service field values as used in setTypeOfService().
	enum class ToS : uint8_t {
		/// minimize delay for interactive traffic.
		LOWDELAY    = IPTOS_LOWDELAY,
		/// Optimize for throughput.
		THROUGHPUT  = IPTOS_THROUGHPUT,
		/// Optimize for reliability.
		RELIABILITY = IPTOS_RELIABILITY,
		/// used for "filler data" where slow transmission doesn't matter.
		MINCOST     = IPTOS_MINCOST
	};

public: // functions

	/// Don't reserve an ephemeral source port at bind() time if the port is set to 0.
	/**
	 * Instead the port will be automatically chosen during connect()
	 * time. This allows source port sharing as long as the 4-tuple of
	 * source and sender address is unique.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(BIND_ADDRESS_NO_PORT, BindAddressNoPort);

	/// Allow to bind() to a non-local or not yet existing address.
	COSMOS_DEFINE_BOOL_OPTION(FREEBIND, FreeBind);

	/// Let userspace supply an IP header in front of the user data when sending.
	/**
	 * This is only allowed for SocketType::RAW. Other options like
	 * setReceiveOptions(), setReceiveTTL() and setReceiveTOS() will have
	 * no effect with this option enabled.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(HDRINCL, HeaderIncluded);

	/// Sets the range of ports on which automatic source port selection is based.
	/**
	 * This cannot be outside the range of the global /proc/sys/net
	 * `ip_local_port_range` setting. The lower bound has to be less than
	 * the upper_bound. If both are set to zero then the setting is reset
	 * to the default.
	 **/
	void setLocalPortRange(const uint16_t lower_bound, const uint16_t upper_bound);

	void resetLocalPortRange() {
		setLocalPortRange(0, 0);
	}

	/// Gets the currently set range of ports for automatic source port selection.
	/**
	 * \see setLocalPortRange()
	 *
	 * \return a pair consisting of the upper bound (as first) and the
	 * lower bound (second).
	 **/
	std::pair<uint16_t, uint16_t> getLocalPortRange() const;

	/// Returns the currently known path MTU for the socket.
	/**
	 * This is a get-only option which is only available if the socket
	 * has been connect()'ed.
	 **/
	COSMOS_DEFINE_INT_GET_OPTION(MTU, MTU);

	/// Sets a new MTU discovery mode setting.
	COSMOS_DEFINE_ENUM_OPTION(MTUDiscoveryMode, MTU_DISCOVER, MTUDiscoveryMode);

	/// Disable reassembly of outgoing packets in the netfilter layer.
	/**
	 * This is only supported for SocketType::RAW sockets.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(NODEFRAG, NoDefrag);

	/// Enable receiving of labeled IPSEC or NetLabel security context in `recvmsg()`.
	COSMOS_DEFINE_BOOL_OPTION(PASSSEC, PassSecurity);

	/// Enable receiving of IP_PKTINFO ancillary messages in `recvmsg()`.
	COSMOS_DEFINE_BOOL_OPTION(PKTINFO, ReceivePacketInfo);

	/// Enable extended reliable error reporting for datagram sockets.
	/**
	 * If enabled then SocketError ancillary messages can be
	 * received via `Socket::receiveMessage()` with MessageFlag::ERRQUEUE
	 * set.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(RECVERR, ReceiveErrors);

	/// Enable reception of incoming IP options in IP_OPTIONS control messages.
	/**
	 * This is not supported for SocketType::STREAM sockets.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(RECVOPTS, ReceiveOptions);

	/// Enable reception of raw incoming IP options.
	/**
	 * This is similar to setReceiveOptions() but returns raw unprocessed
	 * options with timestamp and route record options not filled in for
	 * this hop.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(RETOPTS, ReceiveRawOptions);

	/// Enable reception of the IP_ORIGDSTADDR ancillary message in `recvmsg()`.
	/**
	 * The ancillary message contains the original destination address of
	 * the datagram being received as a `struct sockaddr_in`. This is
	 * used together with setTransparentProxying(), to get the original
	 * destination address for use with UDP sockets.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(RECVORIGDSTADDR, ReceiveOrigDestAddr);

	/// Enable reception of the IP_TOS ancillary message in `recvmsg()`.
	/**
	 * The ancillary message contains a byte which specifies the type of
	 * service / precedence field of the packet header.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(RECVTOS, ReceiveTOS);

	/// Enable reception of IP_TTL control messages in `recvmsg()`.
	/**
	 * The control message contains a 32-bit integer field containing the
	 * time-to-live field of the received packet. This is not supported
	 * for SocketType::STREAM sockets.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(RECVTTL, ReceiveTTL);

	/// Pass to-be-forwarded packets with the IP router alert option sent to this socket.
	/**
	 * This is only valid for SocketType::RAW sockets. It's the user's
	 * responsibility to send these messages out again, the kernel won't
	 * forward them with this option enabled.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(ROUTER_ALERT, RouterAlert);

	/// Sets the type-of-service field that is sent with every IP packet.
	COSMOS_DEFINE_ENUM_OPTION(ToS, TOS, TypeOfService);

	/// Enable transparent proxying on this socket.
	/**
	 * Transparent proxying allows a range of IP addresses to be
	 * considered "local" although they aren't. A userspace process can
	 * then intercept these non-local packets and apply proxying to them.
	 * Setting this socket option requires CAP_NET_ADMIN capabilities.
	 *
	 * To get this fully working, iptables has also to be added to the
	 * mix. See this nice write-up:
	 *
	 * https://powerdns.org/tproxydoc/tproxy.md.html
	 **/
	COSMOS_DEFINE_BOOL_OPTION(TRANSPARENT, TransparentProxying);

	/// Sets the time-to-live field that is used in every packet sent from this socket.
	COSMOS_DEFINE_INT_OPTION(TTL, TimeToLive);

	COSMOS_DEFINE_SCALAR_OPTION(uint8_t, MULTICAST_TTL, MulticastTimeToLive);

	/// Enable the reception of all possible multicast messages.
	/**
	 * With this option enabled the socket will not only receive
	 * multicast messages for which it joined the corresponding groups but
	 * also all other multicast messages for groups that have been
	 * globally joined on the whole system.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(MULTICAST_ALL, MulticastReceiveAll);

	/// Control whether outgoing multicast messages should be looped back to local sockets.
	COSMOS_DEFINE_BOOL_OPTION(MULTICAST_LOOP, MulticastLoopBack);

	/// Sets the minimum TTL value for incoming packets.
	/**
	 * Packets with a smaller TTL value will be discarded and not passed
	 * to the socket.
	 **/
	COSMOS_DEFINE_SCALAR_OPTION(uint8_t, MINTTL, MinTimeToLive);

	/// Enable delivery of the IP packet checksum as an ancillary message.
	COSMOS_DEFINE_BOOL_OPTION(CHECKSUM, ReceiveChecksum);

	/// Enable delivery of original message size before fragmentation as an ancillary message.
	COSMOS_DEFINE_BOOL_OPTION(RECVFRAGSIZE, ReceiveFragmentSize);

	constexpr static size_t IP_OPTIONS_MAX_BYTES = 40;

	/// Set the IP options sent with every packet.
	/**
	 * The maximum size of IP options is IP_`OPTIONS_MAX_BYTES`.
	 **/
	void setIPOptions(const std::span<std::byte> &buffer);

	/// Returns the IP options currently in effect on this socket.
	/**
	 * `buffer` needs to point to a caller-provided buffer which will be
	 * filled with any IP options available. The returned size indicates
	 * how many bytes have been filled into `buffer`.
	 *
	 * There is no way to detect truncation if the `buffer` was too small.
	 * Thus you should always pass a buffer of `IP_OPTIONS_MAX_BYTES`.
	 **/
	size_t getIPOptions(std::span<std::byte> &buffer);

	/*
	 * TODO: IP_IPSEC_POLICY / IP_XFRM_POLICY
	 * these take low-level structs, only setsockopt is supported.
	 */

	using SockOptBase::getPeerSec;

protected: // functions

	using IPOptionsBase::IPOptionsBase;

	COSMOS_DEFINE_OPT_NAME_WRAPPERS();
};

}; // end ns
