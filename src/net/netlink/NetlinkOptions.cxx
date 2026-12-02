// cosmos
#include <cosmos/net/netlink/NetlinkOptions.hxx>
#include <cosmos/private/sockopts.hxx>

namespace cosmos {

void NetlinkOptions::addMembership(const NetlinkGroup group) {
	setUIntOption(toOptName(ADD_MEMBERSHIP), to_integral(group));
}

void NetlinkOptions::dropMembership(const NetlinkGroup group) {
	setUIntOption(toOptName(DROP_MEMBERSHIP), to_integral(group));
}

std::set<NetlinkGroup> NetlinkOptions::listMemberships() const {
	std::vector<uint32_t> chunks;
	// let's start out with 64 groups and increase as needed
	chunks.resize(64);
	socklen_t have_bytes, needed_bytes;

	for (size_t i = 0; i< 32; i++) {
		have_bytes = chunks.size() * sizeof(uint32_t);
		needed_bytes = getsockopt(m_sock, OptLevel::NETLINK,
				toOptName(LIST_MEMBERSHIPS),
				chunks.data(), have_bytes);

		chunks.resize(needed_bytes / sizeof(uint32_t));

		if (needed_bytes <= have_bytes) {
			break;
		}  else {
			continue;
		}
	}

	if (needed_bytes > have_bytes) {
		throw RuntimeError{"unable to establish proper size of memberships array"};
	}

	std::set<NetlinkGroup> ret;

	for (const auto group: chunks) {
		ret.insert(NetlinkGroup{group});
	}

	return ret;
}

} // end ns
