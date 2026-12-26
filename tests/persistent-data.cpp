#include "src/utils/Json.h"

#include <atomic>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

int main(int argc, char **argv)
{
	namespace fs = std::filesystem;
	if (argc != 2)
		return 2;
	const fs::path dir = fs::path(argv[1]) / "persistent-data";
	std::error_code ec;
	fs::remove_all(dir, ec);
	fs::create_directories(dir, ec);

	const std::string file_path = (dir / "persistent_data.json").string();
	const int thread_count = 8;
	const int keys_per_thread = 10;
	std::atomic<int> failures{0};

	std::vector<std::thread> threads;
	threads.reserve(thread_count);
	for (int t = 0; t < thread_count; ++t) {
		threads.emplace_back([&, t]() {
			for (int k = 0; k < keys_per_thread; ++k) {
				const std::string slot = "slot_" + std::to_string(t) + "_" + std::to_string(k);
				const json val = json{{"thread", t}, {"key", k}};
				if (!Utils::Json::SetPersistentSlot(file_path, slot, val)) {
					failures.fetch_add(1);
					return;
				}
				const json read_back = Utils::Json::GetPersistentSlot(file_path, slot);
				if (read_back != val) {
					failures.fetch_add(1);
					return;
				}
			}
		});
	}
	for (auto &th : threads)
		th.join();

	json final_root;
	if (!Utils::Json::GetJsonFileContent(file_path, final_root) || !final_root.is_object()) {
		std::fprintf(stderr, "Final JSON unreadable\n");
		fs::remove_all(dir, ec);
		return 1;
	}

	int present = 0;
	for (int t = 0; t < thread_count; ++t) {
		for (int k = 0; k < keys_per_thread; ++k) {
			const std::string slot = "slot_" + std::to_string(t) + "_" + std::to_string(k);
			if (final_root.contains(slot))
				++present;
		}
	}

	for (const auto &entry : fs::directory_iterator(dir, ec)) {
		if (entry.path().extension() == ".tmp") {
			std::fprintf(stderr, "Leftover temp file: %s\n", entry.path().string().c_str());
			++failures;
		}
	}

	fs::remove_all(dir, ec);

	if (failures.load() != 0 || present != thread_count * keys_per_thread) {
		std::fprintf(stderr, "Persistent data test failed: failures=%d present=%d\n", failures.load(), present);
		return 1;
	}

	std::puts("Concurrent atomic persistent data test passed.");
	return 0;
}
