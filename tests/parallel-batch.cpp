#include "src/requesthandler/RequestBatchHandler.h"

#include <QSemaphore>
#include <cstdio>

// Supply deterministic local handlers; exercise the real batch executor
// and its Qt thread pool without a live OBS server.
namespace {
QSemaphore releaseFirst;
constexpr auto parallel = RequestBatchExecutionType::Parallel;
}

RequestHandler::RequestHandler(SessionPtr session) : _session(session) {}

bool IsDebugEnabled()
{
	return false;
}

RequestResult RequestHandler::ProcessRequest(const Request &request)
{
	const auto id = request.RequestData.at("id").get<int>();
	if (id == 0 && !releaseFirst.tryAcquire(1, 2000))
		return RequestResult::Error(RequestStatus::GenericError, "timed out waiting for queued request");
	// With two workers, the third task cannot start until the second has
	// published its result, because the first worker is still blocked.
	if (id == 1)
		return RequestResult::Error(RequestStatus::GenericError, "second request only");
	if (id == 2)
		releaseFirst.release();
	return RequestResult::Success({{"id", id}});
}

int main()
{
	QThreadPool pool;
	pool.setMaxThreadCount(2);
	json variables = nullptr;
	std::vector<RequestBatchRequest> requests;
	if (!RequestBatchHandler::ProcessRequestBatch(pool, nullptr, parallel, requests, variables, false).empty())
		return 1;

	for (int iteration = 0; iteration < 20; ++iteration) {
		requests.clear();
		for (int i = 0; i < 3; ++i)
			requests.emplace_back("LocalTestRequest", json{{"id", i}}, parallel, nullptr, nullptr);

		const auto results = RequestBatchHandler::ProcessRequestBatch(pool, nullptr, parallel, requests, variables, false);
		if (results.size() != requests.size())
			return 1;
		for (int i = 0; i < 3; ++i) {
			const auto &result = results[i];
			const bool matches = i == 1
						     ? result.StatusCode == RequestStatus::GenericError && result.Comment == "second request only"
						     : result.StatusCode == RequestStatus::Success && result.ResponseData.value("id", -1) == i;
			if (!matches) {
				std::fprintf(stderr, "Parallel result did not match request %d: status=%d, response=%s\n", i,
					     int(result.StatusCode), result.ResponseData.dump().c_str());
				return 1;
			}
		}
	}
	std::puts("Parallel results retained their input indices across 20 out-of-order batches.");
}
