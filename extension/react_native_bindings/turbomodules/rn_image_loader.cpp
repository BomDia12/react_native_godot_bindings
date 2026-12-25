#include "rn_image_loader.h"

#include "../host/rn_main_thread_queue.h"
#include "../native_modules/rn_image_service.h"

#include <react/renderer/imagemanager/primitives.h>

namespace facebook::react {

namespace {

bool normalized_source(const std::string &p_uri, RNImageSource &r_source, RNError &r_error) {
	ImageSource source;
	source.uri = p_uri;
	source.scale = 1;
	return rn_normalize_image_source(source, r_source, r_error);
}

} // namespace

void RNImageLoader::loadImage(const std::string &uri, const IImageLoaderOnLoadCallback &&onLoad) {
	main_thread->post([weak = service, uri, onLoad = onLoad]() {
		const std::shared_ptr<RNImageService> images = weak.lock();
		RNImageSource source;
		RNError error;
		if (!images) {
			onLoad(0, 0, "Image service stopped");
			return;
		}
		if (!normalized_source(uri, source, error)) {
			onLoad(0, 0, error.message.utf8().get_data());
			return;
		}
		const auto completion = [onLoad, scale = source.scale](RNImageResult p_result) {
			if (p_result.error.is_set()) {
				onLoad(0, 0, p_result.error.message.utf8().get_data());
				return;
			}
			const Size2i pixels = p_result.resource->pixels;
			onLoad(pixels.x / scale, pixels.y / scale, nullptr);
		};
		images->request(source, completion, false);
	});
}

IImageLoader::CacheStatus RNImageLoader::getCacheStatus(const std::string &uri) {
	CacheStatus status = CacheStatus::None;
	main_thread->run_sync([&]() {
		RNImageSource source;
		RNError error;
		const std::shared_ptr<RNImageService> alive = service.lock();
		if (alive && normalized_source(uri, source, error) && alive->cached(source)) {
			status = CacheStatus::Memory;
		}
	});
	return status;
}

} // namespace facebook::react
