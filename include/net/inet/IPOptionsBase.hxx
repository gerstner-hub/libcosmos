#pragma once

// Linux
#include <netinet/ip.h>

// cosmos
#include <cosmos/net/SockOptBase.hxx>

namespace cosmos {

// forward declaration for friend declarations in concrete IPOptions types
template <SocketFamily family>
class IPSocketT;

/// Base class for IP4Options and IP6Options.
/**
 * Some types are shared for both IP4Options and IP6Options. This base class
 * holds them.
 **/
template <OptLevel LEVEL>
class IPOptionsBase :
		public SockOptBase<LEVEL> {
public: // types

	/// Discovery mode settings used in setMTUDiscoveryMode().
	/**
	 * The rather complex implications of these settings are best looked
	 * up in `man 7 ip`.
	 **/
	enum class MTUDiscoveryMode : int {
		/// use per-route automatic settings
		WANT  = IP_PMTUDISC_WANT,
		/// never do MTU path discovery
		DONT  = IP_PMTUDISC_DONT,
		/// always do MTU discovery
		DO    = IP_PMTUDISC_DO,
		/// set dont-fragment flag but ignore current MTU
		PROBE = IP_PMTUDISC_PROBE,
	};

protected: // functions

	using SockOptBase<LEVEL>::SockOptBase;
};

} // end ns
