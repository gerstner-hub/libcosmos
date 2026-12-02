#pragma once

// C++
#include <set>

// cosmos
#include <cosmos/net/SockOptBase.hxx>
#include <cosmos/net/netlink/NetlinkAddress.hxx>

namespace cosmos {

class COSMOS_API NetlinkOptions :
		public SockOptBase<OptLevel::NETLINK> {
	friend class NetlinkSocket;
public: // types

	enum class Name {
		/* bool */
		PKTINFO          = NETLINK_PKTINFO,
		BROADCAST_ERROR  = NETLINK_BROADCAST_ERROR,
		NO_ENOBUFS       = NETLINK_NO_ENOBUFS,
		LISTEN_ALL_NSID  = NETLINK_LISTEN_ALL_NSID,
		CAP_ACK          = NETLINK_CAP_ACK,
		EXT_ACK          = NETLINK_EXT_ACK,
		GET_STRICT_CHK   = NETLINK_GET_STRICT_CHK,
		/* custom */
		ADD_MEMBERSHIP   = NETLINK_ADD_MEMBERSHIP,
		DROP_MEMBERSHIP  = NETLINK_DROP_MEMBERSHIP,
		LIST_MEMBERSHIPS = NETLINK_LIST_MEMBERSHIPS
	};

	using enum Name;

public: // functions

	/// Enables reception of NetlinkPacketInfo auxiliary message.
	COSMOS_DEFINE_BOOL_OPTION(PKTINFO, EnablePacketInfo);

	/// Enables ENOBUFS error reports in broadcast messages, which are otherwise ignored.
	COSMOS_DEFINE_BOOL_OPTION(BROADCAST_ERROR, EnableBroadcastError);

	/// Disables the generation of ENOBUFS errors.
	COSMOS_DEFINE_BOOL_OPTION(NO_ENOBUFS, DisableNoBufsError);

	/// Enable reception of Netlink notifications from all network namespaces.
	/**
	 * The `nsid` the message refers to will be provided via ancillary
	 * data, see `NetlinkNamespaceIDMessage`. Setting this option requires
	 * `CAP_NET_BROADCAST` in the user namespace the socket was created
	 * with.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(LISTEN_ALL_NSID, EnableListenAllNSIDs);

	/// Allow the kernel to cut-off the original Netlink message in ACK replies.
	/**
	 * This prevents allocation errors in the kernel due to the necessity
	 * to loop back the original Netlink message in ACK messages. Instead
	 * application can guess the ACK the message relates to based on the
	 * sequence ID in the header.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(CAP_ACK, EnableCapACKs);

	/// Enable reporting of extended ACK information in NLMSG_ERROR and NLMSG_DONE messages.
	COSMOS_DEFINE_BOOL_OPTION(EXT_ACK, ExtendedACKs);

	/// Enables strict error checking in GET requests for NetlinkFamily::ROUTE messages.
	/**
	 * Historically the kernel did not check the validity of message
	 * fields that have been unused. This made future changes to the
	 * protocol difficult without potentially breaking existing
	 * applications.
	 *
	 * This option allows to opt-in to strict checking of the respective
	 * requests, potentially resulting in additional error responses when
	 * bad messages are sent to the kernel. This only affects GET requests
	 * in the NetlinkFamily::ROUTE protocol.
	 **/
	COSMOS_DEFINE_BOOL_OPTION(GET_STRICT_CHK, GetStrictCheck);

	/// Become a member of the given multicast `group`.
	/**
	 * Contrary to NetlinkAddress, this API allows the use of multicast
	 * group values > 32.
	 **/
	void addMembership(const NetlinkGroup group);

	/// Leave the multicast `group`.
	void dropMembership(const NetlinkGroup group);

	/// Returns a set describing the multicast group memberships of the socket.
	std::set<NetlinkGroup> listMemberships() const;

protected: // functions

	using SockOptBase::SockOptBase;

	COSMOS_DEFINE_OPT_NAME_WRAPPERS();
};

} // end ns
