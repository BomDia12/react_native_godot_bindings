#pragma once

#include "../host/rn_main_thread_queue.h"

#include "tests/test_macros.h"

#include <atomic>
#include <chrono>
#include <thread>

namespace TestRNMainThreadQueue {

TEST_CASE("[ReactNativeBindings][MainThreadQueue] posted work runs in order when the main thread drains") {
	RNMainThreadQueue queue;
	Vector<int> order;
	queue.post([&order]() { order.push_back(1); });
	queue.post([&order]() { order.push_back(2); });
	CHECK(order.is_empty());
	queue.drain();
	CHECK(order == Vector<int>({ 1, 2 }));
}

TEST_CASE("[ReactNativeBindings][MainThreadQueue] sync calls block their thread until the main thread runs them") {
	RNMainThreadQueue queue;
	std::atomic<bool> finished = false;
	std::atomic<bool> succeeded = false;
	int value = 0;
	std::thread worker([&]() {
		succeeded = queue.run_sync([&value]() { value = 42; });
		finished = true;
	});
	while (!finished) {
		queue.drain();
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	worker.join();
	CHECK(succeeded);
	CHECK(value == 42);
	CHECK(queue.run_sync([&value]() { value = 7; }));
	CHECK(value == 7);
}

TEST_CASE("[ReactNativeBindings][MainThreadQueue] a sync call drains after earlier posts") {
	RNMainThreadQueue queue;
	Vector<int> order;
	queue.post([&order]() { order.push_back(1); });
	std::thread caller([&]() { queue.run_sync([&order]() { order.push_back(2); }); });
	while (queue.size() < 2) {
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	queue.drain();
	caller.join();
	CHECK(queue.size() == 0);
	CHECK(order == Vector<int>({ 1, 2 }));
}

TEST_CASE("[ReactNativeBindings][MainThreadQueue] run_queued runs what was queued and leaves later posts for the next call") {
	RNMainThreadQueue queue;
	Vector<int> order;
	queue.post([&]() {
		order.push_back(1);
		queue.post([&order]() { order.push_back(3); });
	});
	queue.post([&order]() { order.push_back(2); });
	CHECK_FALSE(queue.run_queued());
	CHECK(order == Vector<int>({ 1, 2 }));
	CHECK(queue.size() == 1);
	queue.run_queued();
	CHECK(order == Vector<int>({ 1, 2, 3 }));
}

TEST_CASE("[ReactNativeBindings][MainThreadQueue] wait returns on a wake, a post or the deadline") {
	using namespace std::chrono;
	RNMainThreadQueue queue;
	const auto far = steady_clock::now() + seconds(10);

	queue.wake();
	auto started = steady_clock::now();
	queue.wait(far);
	CHECK(steady_clock::now() - started < seconds(1));

	std::thread poster([&queue]() {
		std::this_thread::sleep_for(milliseconds(20));
		queue.post([] {});
	});
	started = steady_clock::now();
	queue.wait(far);
	CHECK(steady_clock::now() - started < seconds(1));
	poster.join();
	queue.run_queued();

	started = steady_clock::now();
	queue.wait(started + milliseconds(30));
	const auto waited = steady_clock::now() - started;
	CHECK(waited >= milliseconds(30));
	CHECK(waited < seconds(1));
}

TEST_CASE("[ReactNativeBindings][MainThreadQueue] sync calls add how long they were queued, posts don't") {
	RNMainThreadQueue queue;
	queue.post([] { std::this_thread::sleep_for(std::chrono::milliseconds(5)); });
	queue.run_queued();
	CHECK(queue.sync_queued_usec() == 0);
	std::thread worker([&]() { queue.run_sync([] {}); });
	while (queue.size() == 0) {
		std::this_thread::yield();
	}
	std::this_thread::sleep_for(std::chrono::milliseconds(5));
	queue.run_queued();
	worker.join();
	CHECK(queue.sync_queued_usec() >= 5000);
	CHECK(queue.sync_queued_usec() < 1000000);
}

TEST_CASE("[ReactNativeBindings][MainThreadQueue] one drain answers a loop of sync calls") {
	RNMainThreadQueue queue;
	std::atomic<int> answered = 0;
	std::thread caller([&] {
		for (int i = 0; i < 200; ++i) {
			queue.run_sync([&] { answered.fetch_add(1); });
		}
	});
	int most_in_one_drain = 0;
	while (answered.load() < 200) {
		const int before = answered.load();
		queue.drain();
		most_in_one_drain = MAX(most_in_one_drain, answered.load() - before);
	}
	caller.join();
	CHECK(most_in_one_drain > 1);
}

TEST_CASE("[ReactNativeBindings][MainThreadQueue] close cancels blocked and new sync calls and discards posted work") {
	RNMainThreadQueue queue;
	std::atomic<bool> finished = false;
	std::atomic<bool> succeeded = true;
	bool ran = false;
	queue.post([&ran]() { ran = true; });
	std::thread worker([&]() {
		succeeded = queue.run_sync([&ran]() { ran = true; });
		finished = true;
	});
	while (!finished) {
		queue.close();
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	worker.join();
	CHECK_FALSE(succeeded);
	queue.post([&ran]() { ran = true; });
	queue.drain();
	CHECK_FALSE(ran);
	std::thread late([&]() { succeeded = queue.run_sync([&ran]() { ran = true; }); });
	late.join();
	CHECK_FALSE(succeeded);
	CHECK_FALSE(queue.run_sync([&ran]() { ran = true; }));
	CHECK_FALSE(ran);
}

} // namespace TestRNMainThreadQueue
