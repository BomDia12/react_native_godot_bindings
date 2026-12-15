#include "../components/rn_texture_sources.h"
#include "../host/rn_main_thread_queue.h"
#include "../native_modules/rn_image_manager.h"
#include "../turbomodules/rn_image_loader.h"
#include "support/rn_upstream_test_macros.h"

#include "core/crypto/crypto_core.h"
#include "core/io/dir_access.h"
#include "core/os/os.h"

#include <react/renderer/imagemanager/ImageResponseObserverCoordinator.h>

#include <optional>

namespace TestRNImages {

String data_uri() {
	Ref<Image> image = Image::create_empty(2, 2, false, Image::FORMAT_RGBA8);
	image->fill(Color(1, 0, 0));
	const Vector<uint8_t> bytes = image->save_png_to_buffer();
	return "data:image/png;base64," + CryptoCore::b64_encode_str(bytes.ptr(), bytes.size());
}

class ImageObserver : public facebook::react::ImageResponseObserver {
public:
	mutable std::shared_ptr<const RNImageResource> received;
	void didReceiveProgress(float, int64_t, int64_t) const override {}
	void didReceiveImage(const facebook::react::ImageResponse &p_response) const override {
		received = std::static_pointer_cast<const RNImageResource>(p_response.getImage());
	}
	void didReceiveFailure(const facebook::react::ImageLoadError &) const override {}
};

// Decodes finish on worker threads and complete when the service processes.
bool pump(RNImageService &p_service, const std::function<bool()> &p_done, RNMainThreadQueue *p_main_thread = nullptr) {
	for (int i = 0; i < 5000 && !p_done(); ++i) {
		if (p_main_thread) {
			p_main_thread->drain();
		}
		p_service.process();
		OS::get_singleton()->delay_usec(200);
	}
	return p_done();
}

facebook::react::ImageSource upstream_source(const String &p_uri, float p_scale) {
	facebook::react::ImageSource source;
	source.type = facebook::react::ImageSource::Type::Local;
	source.uri = p_uri.utf8().get_data();
	source.scale = p_scale;
	return source;
}

TEST_CASE("[ReactNativeBindings][Images] callers at different scales share one decoded image") {
	auto service = std::make_shared<RNImageService>(RNImageLimits());
	auto main_thread = std::make_shared<RNMainThreadQueue>();
	Ref<Texture2D> applied;
	RNTextureSources textures(service, 1, [&applied](int, const Ref<Texture2D> &p_texture) { applied = p_texture; }, nullptr);
	textures.set_source(0, upstream_source(data_uri(), 1));
	REQUIRE(pump(*service, [&applied] { return applied.is_valid(); }));
	const uint64_t used = service->used_bytes();

	RNImageManager manager(service, main_thread);
	const facebook::react::ImageRequest request = manager.requestImage(upstream_source(data_uri(), 2), 1, {}, 1);
	auto observer = std::make_shared<ImageObserver>();
	request.getObserverCoordinator().addObserver(observer);
	REQUIRE(pump(*service, [&observer] { return bool(observer->received); }, main_thread.get()));
	CHECK(observer->received->texture == applied);

	facebook::react::RNImageLoader loader(service, main_thread);
	Size2 size;
	loader.loadImage(data_uri().utf8().get_data(), [&size](double p_width, double p_height, const char *) { size = Size2(p_width, p_height); });
	main_thread->drain();
	CHECK(size == Size2(2, 2));
	CHECK(service->used_bytes() == used);
	request.getObserverCoordinator().removeObserver(observer);
}

TEST_CASE("[ReactNativeBindings][Images] a consumed image request resumes for a later observer") {
	auto service = std::make_shared<RNImageService>(RNImageLimits());
	auto main_thread = std::make_shared<RNMainThreadQueue>();
	RNImageManager manager(service, main_thread);
	const facebook::react::ImageRequest request = manager.requestImage(upstream_source(data_uri(), 1), 1, {}, 1);
	const facebook::react::ImageResponseObserverCoordinator &coordinator = request.getObserverCoordinator();
	auto first = std::make_shared<ImageObserver>();
	coordinator.addObserver(first);
	REQUIRE(pump(*service, [&first] { return bool(first->received); }, main_thread.get()));
	coordinator.removeObserver(first);

	auto second = std::make_shared<ImageObserver>();
	coordinator.addObserver(second);
	CHECK(second->received == first->received);
	coordinator.removeObserver(second);
}

TEST_CASE("[ReactNativeBindings][Images] a local image Godot hasn't imported decodes from its file") {
	const String path = "user://rn_image_test_unimported.png";
	Ref<Image> image = Image::create_empty(3, 2, false, Image::FORMAT_RGBA8);
	image->fill(Color(0, 0, 1));
	REQUIRE(image->save_png(path) == OK);
	Dictionary source;
	source["uri"] = path;
	RNImageSource normalized;
	RNError error;
	REQUIRE(RNImageService::normalize(source, normalized, error));

	auto service = std::make_shared<RNImageService>(RNImageLimits());
	std::optional<RNImageResult> result;
	service->request(normalized, [&result](RNImageResult p_result) { result = p_result; });
	REQUIRE(pump(*service, [&result] { return result.has_value(); }));
	CHECK_FALSE(result->error.is_set());
	REQUIRE(result->resource);
	CHECK(result->resource->pixels == Size2i(3, 2));
	DirAccess::remove_absolute(path);
}
} // namespace TestRNImages

void rn_force_link_image_tests() {}
