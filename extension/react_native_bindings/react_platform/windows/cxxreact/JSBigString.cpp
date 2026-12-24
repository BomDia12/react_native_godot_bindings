#include <cxxreact/JSBigString.h>
#include <fcntl.h>
#include <io.h>

#include <algorithm>
#include <climits>
#include <filesystem>
#include <stdexcept>

namespace facebook::react {

static const char *read_file(int p_fd, size_t p_size, off_t p_offset) {
	auto data = std::make_unique<char[]>(p_size + 1);
	if (_lseeki64(p_fd, p_offset, SEEK_SET) == -1) {
		throw std::runtime_error("JSBigFileString - Could not seek to the file's offset");
	}
	for (size_t position = 0; position < p_size;) {
		const int count = _read(p_fd, data.get() + position, std::min<size_t>(p_size - position, INT_MAX));
		if (count <= 0) {
			throw std::runtime_error("JSBigFileString - Could not read the file");
		}
		position += count;
	}
	return data.release();
}

JSBigFileString::JSBigFileString(int fd, size_t size, off_t offset) :
		m_fd(_dup(fd)), m_size(size), m_pageOff(0), m_mapOff(offset), m_data(read_file(m_fd, size, offset)) {}

JSBigFileString::~JSBigFileString() {
	delete[] m_data;
	_close(m_fd);
}

const char *JSBigFileString::c_str() const {
	return m_data;
}

size_t JSBigFileString::size() const {
	return m_size;
}

int JSBigFileString::fd() const {
	return m_fd;
}

std::unique_ptr<const JSBigFileString> JSBigFileString::fromPath(const std::string &sourceURL) {
	const int fd = _wopen(std::filesystem::u8path(sourceURL).c_str(), _O_RDONLY | _O_BINARY);
	if (fd == -1) {
		throw std::runtime_error("JSBigFileString::fromPath - Could not open file: " + sourceURL);
	}
	auto file = std::make_unique<const JSBigFileString>(fd, _filelengthi64(fd));
	_close(fd);
	return file;
}

} // namespace facebook::react
