#include <atomic>
#include <cstdint>

// Hermes's copy of LLVM calls these on Windows but leaves out the source that defines them.
namespace llvh::sys {

void MemoryFence() {
	std::atomic_thread_fence(std::memory_order_seq_cst);
}

uint32_t CompareAndSwap(volatile uint32_t *p_value, uint32_t p_new, uint32_t p_old) {
	return __sync_val_compare_and_swap(p_value, p_old, p_new);
}

} // namespace llvh::sys
