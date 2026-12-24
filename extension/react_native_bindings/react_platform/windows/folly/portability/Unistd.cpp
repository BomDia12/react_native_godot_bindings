#include <windows.h>

#include <folly/portability/Unistd.h>

// The only function of Folly's own version that is used. The others clash with MinGW's.
namespace folly::portability::unistd {

long sysconf(int name) {
	SYSTEM_INFO system;
	GetSystemInfo(&system);
	return name == _SC_PAGESIZE ? system.dwPageSize : system.dwNumberOfProcessors;
}

} // namespace folly::portability::unistd
