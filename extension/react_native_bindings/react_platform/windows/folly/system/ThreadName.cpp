#include <windows.h>

#include <folly/system/ThreadName.h>

#include <string>

namespace folly {

bool setThreadName(StringPiece name) {
	return SUCCEEDED(SetThreadDescription(GetCurrentThread(), std::wstring(name.begin(), name.end()).c_str()));
}

} // namespace folly
