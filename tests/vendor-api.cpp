#include <memory>
#include <algorithm>
#include <cstdio>
#include <cstring>

#include "src/WebSocketApi.h"
#include "src/requesthandler/RequestHandler.h"

class WebSocketServer;

namespace {
std::shared_ptr<WebSocketApi> g_api;

void dummy_vendor_request_cb(obs_data_t *, obs_data_t *response_data, void *)
{
	if (response_data)
		obs_data_set_string(response_data, "pong", "ok");
}
} // namespace

WebSocketApiPtr GetWebSocketApi()
{
	return g_api;
}

std::shared_ptr<WebSocketServer> GetWebSocketServer()
{
	return nullptr;
}

bool IsDebugEnabled()
{
	return false;
}

RequestHandler::RequestHandler(SessionPtr session) : _session(session) {}

RequestResult RequestHandler::ProcessRequest(const Request &request)
{
	if (request.RequestType == "GetVendorList")
		return GetVendorList(request);
	if (request.RequestType == "GetVendorRequestList")
		return GetVendorRequestList(request);
	return RequestResult::Error(RequestStatus::UnknownRequestType, "Unsupported in test harness.");
}

std::vector<std::string> RequestHandler::GetRequestList()
{
	return {"GetVendorList", "GetVendorRequestList"};
}

int main()
{
	if (!obs_startup("en-US", nullptr, nullptr)) {
		std::fprintf(stderr, "obs_startup failed\n");
		return 2;
	}
	struct ObsShutdownGuard {
		~ObsShutdownGuard()
		{
			g_api.reset();
			obs_shutdown();
		}
	} obs_guard;

	g_api = std::make_shared<WebSocketApi>();
	g_api->SetObsReady(true);

	proc_handler_t *root_ph = obs_get_proc_handler();
	if (!root_ph) {
		std::fprintf(stderr, "obs_get_proc_handler returned null\n");
		return 1;
	}

	proc_handler_t *ph = nullptr;
	{
		calldata_t ph_cd{};
		bool ph_ok = false;
		void *ph_ptr = nullptr;
		if (!proc_handler_call(root_ph, "obs_websocket_api_get_ph", &ph_cd) ||
		    !calldata_get_bool(&ph_cd, "success", &ph_ok) || !ph_ok ||
		    !calldata_get_ptr(&ph_cd, "ph", &ph_ptr) || !ph_ptr) {
			std::fprintf(stderr, "Failed to retrieve obs-websocket proc handler\n");
			calldata_free(&ph_cd);
			return 1;
		}
		ph = static_cast<proc_handler_t *>(ph_ptr);
		calldata_free(&ph_cd);
	}

	// 1. Verify WebSocketApi::call_request handles malformed JSON without throwing.
	{
		calldata_t cd{};
		calldata_set_string(&cd, "request_type", "GetVendorList");
		calldata_set_string(&cd, "request_data", "{not valid json");
		const bool called = proc_handler_call(ph, "call_request", &cd);
		const bool success = calldata_bool(&cd, "success");
		void *resp_ptr = nullptr;
		calldata_get_ptr(&cd, "response", &resp_ptr);
		auto *resp = static_cast<obs_websocket_request_response *>(resp_ptr);
		if (!called || success || !resp || resp->status_code != (unsigned int)RequestStatus::InvalidRequestField) {
			std::fprintf(stderr, "Malformed JSON call_request check failed: called=%d success=%d status=%u\n",
				     called, success, resp ? resp->status_code : 0);
			if (resp)
				obs_websocket_request_response_free(resp);
			calldata_free(&cd);
			return 1;
		}
		obs_websocket_request_response_free(resp);
		calldata_free(&cd);
	}

	// 2. Register a vendor and request via proc handler, then verify GetVendorList & GetVendorRequestList.
	void *vendor_ptr = nullptr;
	{
		calldata_t cd{};
		calldata_set_string(&cd, "name", "test-vendor");
		if (!proc_handler_call(ph, "vendor_register", &cd) || !calldata_bool(&cd, "success") ||
		    !calldata_get_ptr(&cd, "vendor", &vendor_ptr) || !vendor_ptr) {
			std::fprintf(stderr, "vendor_register failed\n");
			calldata_free(&cd);
			return 1;
		}
		calldata_free(&cd);
	}

	{
		obs_websocket_request_callback cb{};
		cb.callback = dummy_vendor_request_cb;
		cb.priv_data = nullptr;
		calldata_t cd{};
		calldata_set_ptr(&cd, "vendor", vendor_ptr);
		calldata_set_string(&cd, "type", "PingVendor");
		calldata_set_ptr(&cd, "callback", &cb);
		if (!proc_handler_call(ph, "vendor_request_register", &cd) || !calldata_bool(&cd, "success")) {
			std::fprintf(stderr, "vendor_request_register failed\n");
			calldata_free(&cd);
			return 1;
		}
		calldata_free(&cd);
	}

	RequestHandler handler;
	const RequestResult list_res = handler.ProcessRequest(Request("GetVendorList", nullptr));
	if (list_res.StatusCode != RequestStatus::Success) {
		std::fprintf(stderr, "GetVendorList failed: %d\n", int(list_res.StatusCode));
		return 1;
	}
	const auto vendors = list_res.ResponseData.at("vendors").get<std::vector<std::string>>();
	if (std::find(vendors.begin(), vendors.end(), "test-vendor") == vendors.end()) {
		std::fprintf(stderr, "test-vendor missing from GetVendorList: %s\n", list_res.ResponseData.dump().c_str());
		return 1;
	}

	const RequestResult req_list_res =
		handler.ProcessRequest(Request("GetVendorRequestList", json{{"vendorName", "test-vendor"}}));
	if (req_list_res.StatusCode != RequestStatus::Success) {
		std::fprintf(stderr, "GetVendorRequestList failed: %d\n", int(req_list_res.StatusCode));
		return 1;
	}
	const auto requests = req_list_res.ResponseData.at("requests").get<std::vector<std::string>>();
	if (std::find(requests.begin(), requests.end(), "PingVendor") == requests.end()) {
		std::fprintf(stderr, "PingVendor missing from GetVendorRequestList: %s\n",
			     req_list_res.ResponseData.dump().c_str());
		return 1;
	}

	const RequestResult missing_res =
		handler.ProcessRequest(Request("GetVendorRequestList", json{{"vendorName", "no-such-vendor"}}));
	if (missing_res.StatusCode != RequestStatus::ResourceNotFound) {
		std::fprintf(stderr, "Expected ResourceNotFound for missing vendor, got %d\n", int(missing_res.StatusCode));
		return 1;
	}

	std::puts("WebSocketApi::call_request parse guard, GetVendorList, and GetVendorRequestList passed.");
	return 0;
}
