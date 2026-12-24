#include "rn_node_process.h"

#ifdef TOOLS_ENABLED

#include "../godot_compat.h"
#include "rn_tooling.h"

#include <godot_cpp/classes/os.hpp>

bool RNNodeProcess::start(const String &p_script, const PackedStringArray &p_arguments) {
	stop();
	PackedStringArray arguments = { p_script };
	arguments.append_array(p_arguments);
	const Dictionary process = OS::get_singleton()->execute_with_pipe(rn_node_path(), arguments, false);
	if (process.is_empty()) {
		return false;
	}
	pid = process["pid"];
	output = process["stdio"];
	errors = process["stderr"];
	return true;
}

void RNNodeProcess::stop() {
	if (is_running()) {
		OS::get_singleton()->kill(pid);
	}
	pid = 0;
	output.unref();
	errors.unref();
	pending_output = String();
	pending_errors = String();
}

bool RNNodeProcess::is_running() const {
	return pid != 0 && OS::get_singleton()->is_process_running(pid);
}

int RNNodeProcess::get_exit_code() const {
	return pid == 0 ? 0 : OS::get_singleton()->get_process_exit_code(pid);
}

void RNNodeProcess::_read(const Ref<FileAccess> &p_pipe, String &r_pending, Vector<String> &r_lines) {
	if (p_pipe.is_null()) {
		return;
	}
	for (PackedByteArray chunk = p_pipe->get_buffer(4096); !chunk.is_empty(); chunk = p_pipe->get_buffer(4096)) {
		r_pending += String::utf8(reinterpret_cast<const char *>(chunk.ptr()), chunk.size());
	}
	for (int end = r_pending.find("\n"); end != -1; end = r_pending.find("\n")) {
		r_lines.push_back(r_pending.substr(0, end).strip_edges(false, true));
		r_pending = r_pending.substr(end + 1);
	}
}

Vector<String> RNNodeProcess::read_lines() {
	Vector<String> lines;
	_read(output, pending_output, lines);
	_read(errors, pending_errors, lines);
	return lines;
}

#endif // TOOLS_ENABLED
