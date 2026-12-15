#pragma once

#include "servers/audio/audio_server.h"

// Godot's test runner starts an audio server only for [Audio] tests, and a
// video player needs one in the tree.
struct RNTestAudioServer {
	RNTestAudioServer() {
		AudioDriverManager::initialize(AudioDriverManager::get_driver_count() - 1);
		memnew(AudioServer)->init();
	}
	~RNTestAudioServer() {
		AudioServer::get_singleton()->finish();
		memdelete(AudioServer::get_singleton());
	}
};
