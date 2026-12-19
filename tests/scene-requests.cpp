#include "src/requesthandler/RequestHandler.h"
#include <cstdio>
// The real constructor only stores the session. Keep this fixture independent
// of the server and unrelated request handlers.
RequestHandler::RequestHandler(SessionPtr session) : _session(session) {}

int main()
{
	if (!obs_startup("en-US", nullptr, nullptr))
		return 2;
	int failed = 0;
	{
		RequestHandler handler;
		OBSCanvasAutoRelease main = obs_get_main_canvas();
		OBSCanvasAutoRelease secondary = obs_canvas_create("Secondary test canvas", nullptr, 0);
		if (!main || !secondary)
			return 2;
		OBSSceneAutoRelease scene = obs_canvas_scene_create(secondary, "Secondary test scene");
		if (!scene)
			return 2;
		const auto response = handler.GetSceneList(Request("GetSceneList", {{"canvasUuid", obs_canvas_get_uuid(secondary)}}));
		const auto &data = response.ResponseData;
		bool listing = response.StatusCode == RequestStatus::Success && data.value("scenes", json::array()).size() == 1 &&
			       data.value("scenes", json::array())[0].value("sceneName", "") == "Secondary test scene";
		for (const auto *key : {"currentProgramSceneName", "currentProgramSceneUuid", "currentPreviewSceneName", "currentPreviewSceneUuid"})
			listing = listing && data.contains(key) && data.at(key).is_null();
		std::fprintf(stderr, "Secondary scene list: %s (%s)\n", listing ? "PASS" : "FAIL", data.dump().c_str());
		failed += !listing;

		OBSSceneAutoRelease first = obs_scene_create("First test scene");
		if (!first)
			return 2;
		const auto remove = [&handler](const char *name) {
			return handler.RemoveScene(Request("RemoveScene", {{"sceneName", name}})).StatusCode;
		};
		const auto count = Utils::Obs::NumberHelper::GetCanvasSceneCount(main);
		const auto status = remove("First test scene");
		const bool guard = count == 1 && status == RequestStatus::NotEnoughResources;
		std::fprintf(stderr, "Last main scene guard: %s (count=%zu, status=%d)\n", guard ? "PASS" : "FAIL", count, int(status));
		failed += !guard;
		if (guard) {
			OBSSceneAutoRelease second = obs_scene_create("Second test scene");
			const bool two = second && Utils::Obs::NumberHelper::GetCanvasSceneCount(main) == 2 &&
					 remove("Second test scene") == RequestStatus::Success;
			std::fprintf(stderr, "Remove one of two main scenes: %s\n", two ? "PASS" : "FAIL");
			failed += !two;
		}
	}
	obs_shutdown();
	return failed ? 1 : 0;
}
