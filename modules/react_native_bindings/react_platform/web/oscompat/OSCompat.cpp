#include <oscompat/OSCompat.h>
#include <unistd.h>

namespace facebook::react::oscompat {

uint64_t getCurrentProcessId() {
	return getpid();
}

uint64_t getCurrentThreadId() {
	return gettid();
}

} // namespace facebook::react::oscompat
