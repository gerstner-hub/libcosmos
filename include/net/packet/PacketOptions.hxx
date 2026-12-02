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
		ORIGDEV         = PACKET_ORIGDEV,
		VNET_HDR        = PACKET_VNET_HDR,
		COPY_THRESH     = PACKET_COPY_THRESH,
		LOSS            = PACKET_LOSS,
		/* int */
		VNET_HDR_SIZE   = PACKET_VNET_HDR_SZ,
		RESERVE         = PACKET_RESERVE,
		/* int-like enum */
		VERSION         = PACKET_VERSION,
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

	enum class RingVersion {
		V1 = TPACKET_V1,
		V2 = TPACKET_V2,
		V3 = TPACKET_V3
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

	/// Sets whether the original device index should be returned in packets.
	/**
	 * When packets are received by virtual network devices like bonding
	 * devices, then the device index will be for this device. With this
	 * socket option enabled the device index of the original physical
	 * device will be reported instead.
	 **/
	DEFINE_BOOL_OPTION(ORIGDEV, OrigDev);

	/// Enable the use of `virtio_net_hdr` in TX_RING.
	/**
	 * With this option enabled, the TX_RING feature expects packet data
	 * in the ring to be preceded by a `struct virtio_net_hdr`.
	 **/
	DEFINE_BOOL_OPTION(VNET_HDR, VirtioHeader);

	/// Control TX-ring behaviour upon malformed packets.
	/**
	 * By default malformed packets block further TX operations in the
	 * ring until userspace fixes the problem. With this option enabled
	 * malformed packets will be skipped instead and transmission
	 * continues with the next packets.
	 **/
	DEFINE_BOOL_OPTION(LOSS, Loss);

	/// Get or set the expected virtio header size in the TX ring.
	/**
	 * This option is used together with setVirtioHeader() to get or set
	 * the expected size of the `struct virtio_net_hdr`. It is possible to
	 * use `struct virtio_net_hdr_mrg_rxbuf` as well.
	 **/
	DEFINE_INT_OPTION(VNET_HDR_SIZE, VirtioHeaderSize);

	/// Get or set the amount of addional bytes between metadata and packet in the ring.
	DEFINE_INT_OPTION(RESERVE, ReserveSize);

	/// Get or set a threshold for packets to be copied instead of placed into the RX ring.
	/**
	 * If a packet does not fit into the RX ring and the threshold is
	 * enabled (actually there's no threshold involved at all), then the
	 * kernel attempts to copy the package into the regular socket receive
	 * buffer and will only signal TP_STATUS_COPY in the ring.
	 **/
	DEFINE_BOOL_OPTION(COPY_THRESH, CopyThreshold);

	/// Get or set the rx ring version in use.
	/**
	 * By default an RX ring of RingVersion::V1 is created. Change the
	 * version using this option to create more recent versions of the
	 * ring.
	 **/
	DEFINE_ENUM_OPTION(RingVersion, VERSION, RingVersion);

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

	int getIntOption(const Name name) const {
		return SockOptBase::getIntOption(toOptName(name));
	}

	void setIntOption(const Name name, const int val) {
		SockOptBase::setIntOption(toOptName(name), val);
	}
};

} // end ns
