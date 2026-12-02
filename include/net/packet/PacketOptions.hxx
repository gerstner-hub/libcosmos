#pragma once

// Linux
#include <linux/if_packet.h>

// cosmos
#include <cosmos/net/SockOptBase.hxx>

namespace cosmos {

/// Options specific to PacketSockets.
class COSMOS_API PacketOptions :
		public SockOptBase<OptLevel::PACKET> {
	friend class PacketSocket;
public: // types

	enum class Name : int {
		/* bool */
		AUXDATA         = PACKET_AUXDATA,
		QDISC_BYPASS    = PACKET_QDISC_BYPASS,
		/* custom */
		ADD_MEMBERSHIP  = PACKET_ADD_MEMBERSHIP,
		DROP_MEMBERSHIP = PACKET_DROP_MEMBERSHIP,
		STATISTICS      = PACKET_STATISTICS,
	};

	using enum Name;

	/// Type used with addMembership() and dropMembership().
	/**
	 * Only one of the settings setPromiscuous(), setMulticast() or
	 * setAllMulticast() may be active at any given time. The functions
	 * return a reference to the own object to allow to use them in
	 * temporary objects like
	 * `PacketOptions{}.addMembership(MembershipReq{}.setPromiscuous())`.
	 **/
	class MembershipReq :
			protected packet_mreq {
		friend class PacketOptions;
	public: // functions

		/// Create a membership request for the given interface.
		MembershipReq(const InterfaceIndex index = InterfaceIndex::INVALID);

		void setIndex(const InterfaceIndex index) {
			this->mr_ifindex = cosmos::to_integral(index);
		}

		/// Enable promiscuous mode, reception of all packets.
		/**
		 * Normally a packet socket will only receive packets destined
		 * for the host. With this setting all packets observed will
		 * be delivered to the socket.
		 **/
		const MembershipReq& setPromiscuous();

		/// Enable reception of multicast packets sent to the given multicast `addr`.
		const MembershipReq& addMulticast(const MACAddress &addr);

		/// Enable reception of all multicast packets observed.
		const MembershipReq& setAllMulticast();

		/// Enable reception of packets destined for the additional unicast address `addr`.
		/**
		 * Contrary to promiscuous mode this explicitly only adds
		 * reception of packets destined for `addr` additionally to the
		 * hosts own address.
		 **/
		const MembershipReq& addUnicast(const MACAddress &addr);

	protected: // functions

		void setMAC(const MACAddress &addr);
	};

	class Statistics :
			protected tpacket_stats_v3 {
		friend class PacketOptions;
	public: // functions

		unsigned int totalPackets() const {
			return tp_packets;
		}

		unsigned int droppedPackets() const {
			return tp_drops;
		}

		/* only available with TPACKET_V3, otherwise 0 */
		unsigned int freezeQueueCount() const {
			return tp_freeze_q_cnt;
		}
	};

public: // functions

	/// Add receive membership options based on `req`.
	void addMembership(const MembershipReq &req);

	/// Drop a receive membership which was previously applied via addMembership().
	void dropMembership(const MembershipReq &req);

	/// Retrieve statistics for a packet ring.
	void getStatistics(Statistics &stats);

	/// Enables the reception of PacketAuxData via PacketSocket::receiveMessage().
	/**
	 * If set then the receiveMessage() call on a packet socket will
	 * deliver a control message which can be handled by the PacketAuxData
	 * type.
	 **/
	DEFINE_BOOL_OPTION(AUXDATA, EnableAuxData);

	/// Enables the bypass of the kernel's qdisc (traffic control) layer.
	/**
	 * This is useful to avoid throttling on a packet socket in case your
	 * application intends to brute-force load on a network for testing
	 * purposes.
	 **/
	DEFINE_BOOL_OPTION(QDISC_BYPASS, QDiscBypass);

protected: // functions

	using SockOptBase::SockOptBase;

	static OptName toOptName(const Name name) {
		return static_cast<OptName>(name);
	}

	bool getBoolOption(const Name name) const {
		return SockOptBase::getBoolOption(toOptName(name));
	};

	void setBoolOption(const Name name, const bool on_off) {
		return SockOptBase::setBoolOption(toOptName(name), on_off);
	}
};

} // end ns
