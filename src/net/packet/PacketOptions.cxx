// cosmos
#include <cosmos/memory.hxx>
#include <cosmos/net/packet/PacketOptions.hxx>
#include <cosmos/private/sockopts.hxx>

namespace cosmos {

using MembershipReq = PacketOptions::MembershipReq;

MembershipReq::MembershipReq(const InterfaceIndex index) {
	zero_object(static_cast<struct packet_mreq&>(*this));
	setIndex(index);
}

const MembershipReq& MembershipReq::setPromiscuous() {
	this->mr_type = PACKET_MR_PROMISC;
	return *this;
}

const MembershipReq& MembershipReq::addMulticast(const MACAddress &addr) {
	this->mr_type = PACKET_MR_MULTICAST;
	setMAC(addr);
	return *this;
}

const MembershipReq& MembershipReq::setAllMulticast() {
	this->mr_type = PACKET_MR_ALLMULTI;
	return *this;
}

const MembershipReq& MembershipReq::addUnicast(const MACAddress &addr) {
	this->mr_type = PACKET_MR_UNICAST;
	setMAC(addr);
	return *this;
}

void MembershipReq::setMAC(const MACAddress &addr) {
	this->mr_alen = addr.size();
	std::memcpy(this->mr_address, addr.data(), addr.size());
}

void PacketOptions::addMembership(const MembershipReq &req) {
	setsockopt(m_sock, M_LEVEL, toOptName(ADD_MEMBERSHIP), req);
}

void PacketOptions::dropMembership(const MembershipReq &req) {
	setsockopt(m_sock, M_LEVEL, toOptName(DROP_MEMBERSHIP), req);
}

void PacketOptions::getStatistics(Statistics &stats) {
	cosmos::zero_object(stats);
	getsockopt(m_sock, M_LEVEL, toOptName(STATISTICS), stats);
}

} // end ns
