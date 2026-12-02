#pragma once

// cosmos
#include <cosmos/SysString.hxx>
#include <cosmos/dso_export.h>
#include <cosmos/fs/FileDescriptor.hxx>
#include <cosmos/net/types.hxx>

namespace cosmos {

/// Base class for Socket option helpers for different OptLevels.
/**
 * This base class offers some common infrastructure for dealing with socket
 * options. Implementations of this class need to specify the OptLevel they
 * cover as template argument to this class.
 **/
template <OptLevel LEVEL>
class COSMOS_API SockOptBase {
protected: // functions

	/// Perform socket options on the given file descriptor.
	explicit SockOptBase(FileDescriptor fd) :
		m_sock{fd} {}

	/// Return a boolean style option.
	bool getBoolOption(const OptName name) const;
	/// Set a boolean style option.
	void setBoolOption(const OptName name, const bool val);

	/// Return an integer option.
	int getIntOption(const OptName name) const;
	/// Set an integer option.
	void setIntOption(const OptName name, const int val);

	/// Return an unsigned integer option.
	unsigned int getUIntOption(const OptName name) const;
	/// Set an unsigned integer option.
	void setUIntOption(const OptName name, const unsigned int val);

	/// Return a null terminated string option.
	std::string getStringOption(const OptName name, size_t max_len) const;
	/// Set a null terminated string option.
	void setStringOption(const OptName name, const SysString str);

	/// Returns the labeled IPSEC or NetLabel of the peer.
	/**
	 * This only works if IPSEC or NetLabel is configured on both the
	 * sending and receiving hosts. This option is supported for TCP and
	 * SCTP sockets on IP level or for UNIX domain sockets.
	 *
	 * The returned string will have the proper length and null
	 * termination. The encoding of the returned string is unspecified
	 * though. In particular it is not guaranteed to be ASCII or UTF-8.
	 **/
	std::string getPeerSec() const;

	/* disallow copy/assignment for option helpers */

	SockOptBase(const SockOptBase &) = delete;
	SockOptBase& operator=(const SockOptBase&) = delete;


protected: // data

	static constexpr OptLevel M_LEVEL = LEVEL; ///< The option level to operate on.
	FileDescriptor m_sock; ///< The socket file descriptor to operate on.
};

extern template class COSMOS_API SockOptBase<OptLevel::IP>;
extern template class COSMOS_API SockOptBase<OptLevel::IPV6>;
extern template class COSMOS_API SockOptBase<OptLevel::NETLINK>;
extern template class COSMOS_API SockOptBase<OptLevel::PACKET>;
extern template class COSMOS_API SockOptBase<OptLevel::SOCKET>;
extern template class COSMOS_API SockOptBase<OptLevel::TCP>;
extern template class COSMOS_API SockOptBase<OptLevel::UDP>;

#define COSMOS_DEFINE_BOOL_SET_OPTION(OPT, FuncName) \
	void set##FuncName(const bool on_off) { \
		setBoolOption(OPT, on_off); \
	}

#define COSMOS_DEFINE_BOOL_GET_OPTION(OPT, FuncName) \
	bool get##FuncName() { \
		return getBoolOption(OPT); \
	}

#define COSMOS_DEFINE_BOOL_OPTION(OPT, FuncName) \
	COSMOS_DEFINE_BOOL_SET_OPTION(OPT, FuncName) \
	COSMOS_DEFINE_BOOL_GET_OPTION(OPT, FuncName)

#define COSMOS_DEFINE_SCALAR_SET_OPTION(IntType, OPT, FuncName) \
	void set##FuncName(const IntType val) { \
		setIntOption(OPT, static_cast<int>(val)); \
	}

#define COSMOS_DEFINE_SCALAR_GET_OPTION(IntType, OPT, FuncName) \
	IntType get##FuncName() { \
		return static_cast<IntType>(getIntOption(OPT)); \
	}

#define COSMOS_DEFINE_SCALAR_OPTION(IntType, OPT, FuncName) \
	COSMOS_DEFINE_SCALAR_SET_OPTION(IntType, OPT, FuncName) \
	COSMOS_DEFINE_SCALAR_GET_OPTION(IntType, OPT, FuncName)


#define COSMOS_DEFINE_INT_SET_OPTION(OPT, FuncName) \
	COSMOS_DEFINE_SCALAR_SET_OPTION(int, OPT, FuncName)

#define COSMOS_DEFINE_INT_GET_OPTION(OPT, FuncName) \
	COSMOS_DEFINE_SCALAR_GET_OPTION(int, OPT, FuncName)

#define COSMOS_DEFINE_INT_OPTION(OPT, FuncName) \
	COSMOS_DEFINE_INT_SET_OPTION(OPT, FuncName) \
	COSMOS_DEFINE_INT_GET_OPTION(OPT, FuncName)

#define COSMOS_DEFINE_ENUM_SET_OPTION(Enum, OPT, FuncName) \
	void set##FuncName(const Enum val) { \
		setIntOption(OPT, static_cast<int>(val)); \
	}

#define COSMOS_DEFINE_ENUM_GET_OPTION(Enum, OPT, FuncName) \
	Enum get##FuncName() const { \
		return static_cast<Enum>(getIntOption(OPT)); \
	}

#define COSMOS_DEFINE_ENUM_OPTION(Enum, OPT, FuncName) \
	COSMOS_DEFINE_ENUM_SET_OPTION(Enum, OPT, FuncName) \
	COSMOS_DEFINE_ENUM_GET_OPTION(Enum, OPT, FuncName)

#define COSMOS_DEFINE_STRING_GET_OPTION(OPT, MAX_LEN, FuncName) \
	std::string get##FuncName() const { \
		return getStringOption(OPT, MAX_LEN); \
	}

#define COSMOS_DEFINE_STRING_SET_OPTION(OPT, FuncName) \
	void set##FuncName(const SysString name) { \
		setStringOption(OPT, name); \
	}

#define COSMOS_DEFINE_STRING_OPTION(OPT, MAX_LEN, FuncName) \
	COSMOS_DEFINE_STRING_GET_OPTION(OPT, MAX_LEN, FuncName) \
	COSMOS_DEFINE_STRING_SET_OPTION(OPT, FuncName)

#define COSMOS_DEFINE_OPT_NAME_WRAPPERS() \
	static OptName toOptName(const Name name) { \
		return static_cast<OptName>(name); \
	} \
\
	bool getBoolOption(const Name name) const { \
		return SockOptBase::getBoolOption(toOptName(name)); \
	}; \
\
	void setBoolOption(const Name name, const bool on_off) { \
		return SockOptBase::setBoolOption(toOptName(name), on_off); \
	} \
\
	int getIntOption(const Name name) const { \
		return SockOptBase::getIntOption(toOptName(name)); \
	} \
\
	void setIntOption(const Name name, const int val) { \
		SockOptBase::setIntOption(toOptName(name), val); \
	} \
\
	std::string getStringOption(const Name name, size_t max_len) const { \
		return SockOptBase::getStringOption(toOptName(name), max_len); \
	} \
\
	void setStringOption(const Name name, const SysString val) { \
		return SockOptBase::setStringOption(toOptName(name), val); \
	}

}; // end ns
