// cosmos
#include <cosmos/net/inet/TCPOptions.hxx>
#include <cosmos/private/sockopts.hxx>

namespace cosmos {

TCPInfo TCPOptions::getInfo() const {
	return getsockopt<TCPInfo>(m_sock, M_LEVEL, toOptName(INFO));
}

}; // end ns
