/**
 * @file FOVSystem.cpp
 * @author The FOV Team
 * @brief Implementation of the FOVSystem class managing isolated multi-track video and audio encoders.
 * @version 1.1
 * @date 2026-05-03
 */

#include "FOVSystem.hpp"
#include "obs-data.h"
#include "obs-output.h"
#include "obs-source.h"
#include "obs.h"
#include "obs.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

/**
 * @brief Apply new settings to the video encoder.
 * @param[in] videoSettings Pointer to the settings data object.
 */
void FOVSystem::VideoTrack::updateEncoderSettings(obs_data_t *videoSettings)
{
	if (!videoSettings)
		return;
	if (encoder) {
		obs_encoder_update(encoder, videoSettings);
	}
}

/**
 * @brief Recreate the video context and view matching the current source properties.
 * @param[in] encoderID Identifier string of the OBS encoder.
 * @param[in] videoSettings Pointer to the settings data object.
 * @return true True on success.
 * @return false False if this->source is null, or if obs_view_add2 fails to allocate the video context.
 */
bool FOVSystem::VideoTrack::refreshVideoSettings(const std::string &encoderID, obs_data_t *videoSettings)
{
	if (!this->source)
		return false;

	obs_get_video_info(&ovi);
	ovi.output_width = OUT_ALIGN(obs_source_get_width(this->source), 16);
	ovi.output_height = OUT_ALIGN(obs_source_get_height(this->source), 16);
	ovi.base_width = OUT_ALIGN(obs_source_get_base_width(this->source), 16);
	ovi.base_height = OUT_ALIGN(obs_source_get_base_height(this->source), 16);

	if (ovi.fps_num == 0)
		ovi.fps_num = 30;
	if (ovi.fps_den == 0)
		ovi.fps_den = 1;
	if (ovi.colorspace == VIDEO_CS_DEFAULT)
		ovi.colorspace = VIDEO_CS_709;

	if (encoder && obs_encoder_video(encoder) != nullptr) {
		const char *encName = obs_encoder_get_name(encoder);
		blog(LOG_INFO, "FOV: encoder '%s' has video set, recreating", encName ? encName : "unknown");
		std::string encoderName = encName ? encName : "";
		encoder = obs_video_encoder_create(encoderID.c_str(), encoderName.c_str(), videoSettings, nullptr);
		if (videoContext) {
			obs_view_remove(view);
			videoContext = nullptr;
		}
	} else {
		if (encoder) {
			obs_encoder_set_video(encoder, nullptr);
		}
		if (videoContext) {
			obs_view_remove(view);
			videoContext = nullptr;
		}
	}

	obs_view_set_source(view, 0, this->source);
	videoContext = obs_view_add2(view, &ovi);

	if (!videoContext) {
		const char *srcName = obs_source_get_name(this->source);
		blog(LOG_ERROR, "FOV failed to create mix for %s", srcName ? srcName : "unknown");
		return false;
	}

	if (encoder) {
		obs_encoder_set_video(encoder, videoContext);
	}
	return true;
}

/**
 * @brief Change the encoder type used for this video track.
 * @param[in] encoderID Identifier string of the OBS encoder.
 * @param[in] videoSettings Pointer to the settings data object.
 * @return true True on success.
 * @return false False if encoderID matches the current type, or if obs_video_encoder_create fails.
 */
bool FOVSystem::VideoTrack::changeEncoderType(const std::string &encoderID, obs_data_t *videoSettings)
{
	const char *oldId = encoder ? obs_encoder_get_id(encoder) : "";
	if (oldId && std::string(oldId) == encoderID)
		return false;

	std::string encoderName;
	if (encoder) {
		obs_encoder_set_video(encoder, nullptr);
		const char *name = obs_encoder_get_name(encoder);
		if (name) {
			encoderName = name;
		}
	}

	if (encoderName.empty()) {
		const char *srcName = source ? obs_source_get_name(source) : "unknown";
		encoderName = "FOV video track " + std::string(srcName ? srcName : "unknown");
	}

	encoder = obs_video_encoder_create(encoderID.c_str(), encoderName.c_str(), videoSettings, nullptr);

	if (!encoder) {
		blog(LOG_ERROR, "FOV: Failed to create new encoder of type %s", encoderID.c_str());
		return false;
	}

	if (videoContext) {
		obs_encoder_set_video(encoder, videoContext);
	}

	blog(LOG_INFO, "FOV: Changed encoder type to %s for track %s", encoderID.c_str(), encoderName.c_str());
	return true;
}

/**
 * @brief Set the underlying OBS source for this video track.
 * @param[in] rawSource Pointer to the OBS source. Pass nullptr to unbind and clear the track.
 * @param[in] encoderID Identifier string of the OBS encoder.
 * @param[in] videoSettings Pointer to the settings data object.
 * @return true True on success.
 * @return false False if rawSource is null, or if refreshVideoSettings fails during execution.
 */
bool FOVSystem::VideoTrack::setSource(obs_source_t *rawSource, const std::string &encoderID, obs_data_t *videoSettings)
{
	if (!rawSource) {
		if (videoContext) {
			obs_view_remove(view);
			obs_view_set_source(view, 0, nullptr);
			videoContext = nullptr;
		}
		if (encoder) {
			obs_encoder_set_video(encoder, obs_get_video());
		}
		this->source = nullptr;
		return false;
	}

	this->source = rawSource;
	return refreshVideoSettings(encoderID, videoSettings);
}

/**
 * @brief Construct a new VideoTrack object.
 * @param[in] rawSource Pointer to the OBS source.
 * @param[in] videoSettings Pointer to the settings data object.
 * @param[in] encoderid Identifier string of the OBS encoder.
 */
FOVSystem::VideoTrack::VideoTrack(obs_source_t *rawSource, obs_data_t *videoSettings, const std::string &encoderid)
	: view(obs_view_create())
{
	const char *srcName = rawSource ? obs_source_get_name(rawSource) : "unknown";
	std::string encoderName = "FOV video track " + std::string(srcName ? srcName : "unknown");

	encoder = obs_video_encoder_create(encoderid.c_str(), encoderName.c_str(), videoSettings, nullptr);
	setSource(rawSource, encoderid, videoSettings);
	updateEncoderSettings(videoSettings);
}

/**
 * @brief Destroy the VideoTrack object and perform unbinding cleanup.
 */
FOVSystem::VideoTrack::~VideoTrack()
{
	if (encoder) {
		obs_encoder_set_video(encoder, nullptr);
	}
	if (view) {
		if (videoContext) {
			obs_view_remove(view);
			videoContext = nullptr;
		}
		obs_view_set_source(view, 0, nullptr);
	}
}

/**
 * @brief Apply new settings to the audio encoder.
 * @param[in] audioSettings Pointer to the settings data object.
 */
void FOVSystem::AudioTrack::updateEncoderSettings(obs_data_t *audioSettings)
{
	if (!audioSettings)
		return;
	if (encoder) {
		obs_encoder_update(encoder, audioSettings);
	}
}

/**
 * @brief Recreate the audio encoder, matching current source properties.
 * @param[in] encoderID Identifier string of the OBS encoder.
 * @param[in] audioSettings Pointer to the settings data object.
 * @return true True on success.
 * @return false False if this->source is null.
 */
bool FOVSystem::AudioTrack::refreshAudioSettings(const std::string &encoderID, obs_data_t *audioSettings)
{
	if (!this->source)
		return false;

	if (encoder && obs_encoder_audio(encoder) != nullptr) {
		const char *encName = obs_encoder_get_name(encoder);
		blog(LOG_INFO, "FOV: encoder '%s' has audio set, recreating", encName ? encName : "unknown");
		std::string encoderName = encName ? encName : "";

		auto mixerMask = obs_source_get_audio_mixers(source);
		size_t mixerIndex = GetFirstMixerIndex(mixerMask);

		encoder = obs_audio_encoder_create(encoderID.c_str(), encoderName.c_str(), audioSettings, mixerIndex,
						   nullptr);
	}

	if (encoder) {
		obs_encoder_set_audio(encoder, obs_get_audio());
	}
	return true;
}

/**
 * @brief Change the encoder type used for this audio track.
 * @param[in] encoderID Identifier string of the OBS encoder.
 * @param[in] audioSettings Pointer to the settings data object.
 * @return true True on success.
 * @return false False if encoderID matches the current type, or if obs_audio_encoder_create fails.
 */
bool FOVSystem::AudioTrack::changeEncoderType(const std::string &encoderID, obs_data_t *audioSettings)
{
	const char *oldId = encoder ? obs_encoder_get_id(encoder) : "";
	if (oldId && std::string(oldId) == encoderID)
		return false;

	if (encoder) {
		obs_encoder_set_audio(encoder, nullptr);
	}

	const char *srcName = source ? obs_source_get_name(source) : "unknown";
	std::string encoderName = "FOV audio track " + std::string(srcName ? srcName : "unknown");

	auto mixerMask = source ? obs_source_get_audio_mixers(source) : 0;
	size_t mixerIndex = GetFirstMixerIndex(mixerMask);

	encoder = obs_audio_encoder_create(encoderID.c_str(), encoderName.c_str(), audioSettings, mixerIndex, nullptr);

	if (!encoder) {
		blog(LOG_ERROR, "FOV: Failed to create new encoder of type %s", encoderID.c_str());
		return false;
	}

	obs_encoder_set_audio(encoder, obs_get_audio());
	blog(LOG_INFO, "FOV: Changed encoder type to %s for track %s", encoderID.c_str(), encoderName.c_str());
	return true;
}

/**
 * @brief Set the underlying OBS source for this audio track.
 * @param[in] rawSource Pointer to the OBS source. Pass nullptr to unbind and clear the track.
 * @param[in] encoderID Identifier string of the OBS encoder.
 * @param[in] audioSettings Pointer to the settings data object.
 * @return true True on success.
 * @return false False if rawSource is null.
 */
bool FOVSystem::AudioTrack::setSource(obs_source_t *rawSource, const std::string &encoderID, obs_data_t *audioSettings)
{
	if (!rawSource) {
		if (encoder) {
			obs_encoder_set_audio(encoder, obs_get_audio());
		}
		this->source = nullptr;
		return false;
	}

	this->source = rawSource;
	return refreshAudioSettings(encoderID, audioSettings);
}

/**
 * @brief Construct a new AudioTrack object.
 * @param[in] rawSource Pointer to the OBS source.
 * @param[in] audioSettings Pointer to the settings data object.
 * @param[in] encoderid Identifier string of the OBS encoder.
 * @param[in] registeredMixes Count of already registered audio mixes. Used to programmatically assign the mixer ID bitmask.
 */
FOVSystem::AudioTrack::AudioTrack(obs_source_t *rawSource, obs_data_t *audioSettings, const std::string &encoderid,
				  int registeredMixes)
{
	const char *srcName = rawSource ? obs_source_get_name(rawSource) : "unknown";
	std::string encoderName = "FOV audio track " + std::string(srcName ? srcName : "unknown");

	size_t mixerIndex = 0;
	int clampedMix = (registeredMixes >= 0 && registeredMixes < 6) ? registeredMixes : 0;
	if (rawSource) {
		obs_source_set_audio_mixers(rawSource, 1 << clampedMix);
	}
	mixerIndex = static_cast<size_t>(clampedMix);

	encoder = obs_audio_encoder_create(encoderid.c_str(), encoderName.c_str(), audioSettings, mixerIndex, nullptr);
	setSource(rawSource, encoderid, audioSettings);
	updateEncoderSettings(audioSettings);
}

/**
 * @brief Destroy the AudioTrack object.
 */
FOVSystem::AudioTrack::~AudioTrack()
{
	if (encoder) {
		obs_encoder_set_audio(encoder, nullptr);
	}
}

/**
 * @brief Construct a new FOVSystem object.
 */
FOVSystem::FOVSystem()
	: videoSettings(obs_data_create()),
	  audioSettings(obs_data_create()),
	  encoderGroup(obs_encoder_group_create())
{
}

/**
 * @brief Destroy the FOVSystem object safely under lock protection.
 */
FOVSystem::~FOVSystem()
{
	std::lock_guard<std::mutex> lock(systemMutex);
	videoTracks.clear();
	audioTracks.clear();
}

/**
 * @brief Initialize the FOVSystem with a specific muxer output and default settings.
 * @param[in] ffmpegMpegtsMuxerOutput Pointer to the MPEG-TS muxer output.
 * @param[in] vSettings Pointer to default video settings object.
 * @param[in] aSettings Pointer to default audio settings object.
 */
void FOVSystem::initSystem(obs_output_t *ffmpegMpegtsMuxerOutput, obs_data_t *vSettings, obs_data_t *aSettings)
{
	std::lock_guard<std::mutex> lock(systemMutex);
	if (isInit)
		return;

	if (ffmpegMpegtsMuxerOutput == nullptr) {
		blog(LOG_ERROR, "FOV failed to init: missing output");
		return;
	}
	this->ffmpegMpegtsMuxerOutput = ffmpegMpegtsMuxerOutput;
	if (vSettings != nullptr) {
		obs_data_apply(this->videoSettings, vSettings);
	}
	if (aSettings != nullptr) {
		obs_data_apply(this->audioSettings, aSettings);
	}
	isInit = true;
}

obs_data_t *FOVSystem::getVideoSettings(size_t idx)
{
	if (idx < videoTrackSettings.size() && videoTrackSettings[idx])
		return videoTrackSettings[idx];
	return videoSettings;
}

std::string FOVSystem::getVideoEncoderID(size_t idx)
{
	if (idx < videoTrackEncoderIDs.size() && !videoTrackEncoderIDs[idx].empty())
		return videoTrackEncoderIDs[idx];
	return videoEncoderID;
}

obs_data_t *FOVSystem::getAudioSettings(size_t idx)
{
	if (idx < audioTrackSettings.size() && audioTrackSettings[idx])
		return audioTrackSettings[idx];
	return audioSettings;
}

std::string FOVSystem::getAudioEncoderID(size_t idx)
{
	if (idx < audioTrackEncoderIDs.size() && !audioTrackEncoderIDs[idx].empty())
		return audioTrackEncoderIDs[idx];
	return audioEncoderID;
}

/**
 * @brief Add a new source to the FOVSystem and create its corresponding tracks.
 * @param[in] source Pointer to the OBS source.
 */
void FOVSystem::addSource(obs_source_t *source)
{
	std::lock_guard<std::mutex> lock(systemMutex);
	addSourceInternal(source);
}

/**
 * @brief Internal implementation to add a source and its tracks without locking.
 * @param[in] source Pointer to the OBS source.
 */
void FOVSystem::addSourceInternal(obs_source_t *source)
{
	if (!isInit || source == nullptr)
		return;

	if (obs_source_get_output_flags(source) & OBS_SOURCE_VIDEO) {
		size_t index = videoTracks.size();
		obs_data_t *currSettings = getVideoSettings(index);
		std::string currID = getVideoEncoderID(index);
		videoTracks.emplace_back(std::make_unique<VideoTrack>(source, currSettings, currID));
	}
	if (obs_source_get_output_flags(source) & OBS_SOURCE_AUDIO) {
		size_t index = audioTracks.size();
		obs_data_t *currSettings = getAudioSettings(index);
		std::string currID = getAudioEncoderID(index);
		audioTracks.emplace_back(std::make_unique<AudioTrack>(source, currSettings, currID, (int)index));
	}
	updateEncoderGroupInternal();
	updateServiceTracksInternal();
}

/**
 * @brief Remove a source and its tracks from the FOVSystem.
 * @param[in] source Pointer to the OBS source.
 * @return true True on success.
 * @return false False if isInit is false, if source is null, or if the source is not found in tracking deques.
 */
bool FOVSystem::removeSource(const obs_source_t *source)
{
	std::lock_guard<std::mutex> lock(systemMutex);
	return removeSourceInternal(source);
}

/**
 * @brief Internal implementation to remove a source and its tracks without locking.
 * @param[in] source Pointer to the OBS source.
 * @return true True if found and removed, false otherwise.
 */
bool FOVSystem::removeSourceInternal(const obs_source_t *source)
{
	if (!isInit || source == nullptr)
		return false;

	bool found = false;

	if (obs_source_get_output_flags(source) & OBS_SOURCE_VIDEO) {
		for (size_t i = 0; i < videoTracks.size(); i++) {
			if (videoTracks[i]->source == source) {
				videoTracks.erase(videoTracks.begin() + i);
				found = true;
				break;
			}
		}
	}

	if (obs_source_get_output_flags(source) & OBS_SOURCE_AUDIO) {
		for (size_t i = 0; i < audioTracks.size(); i++) {
			if (audioTracks[i]->source == source) {
				audioTracks.erase(audioTracks.begin() + i);
				found = true;
				break;
			}
		}
	}

	updateEncoderGroupInternal();
	updateServiceTracksInternal();
	return found;
}

/**
 * @brief Remove all active sources and tracks from the FOVSystem.
 */
void FOVSystem::clearSources()
{
	std::lock_guard<std::mutex> lock(systemMutex);
	clearSourcesInternal();
}

/**
 * @brief Internal implementation to remove all active sources without locking.
 */
void FOVSystem::clearSourcesInternal()
{
	if (!isInit)
		return;
	videoTracks.clear();
	audioTracks.clear();
	updateEncoderGroupInternal();
	updateServiceTracksInternal();
}

/**
 * @brief Update settings and type for all active video encoders.
 * @param[in] encoderSettings Pointer to the settings data object.
 * @param[in] encoderID Identifier string of the OBS encoder.
 */
void FOVSystem::updateVideoEncoderSettings(obs_data_t *encoderSettings, const std::string &encoderID, int idx)
{
	std::lock_guard<std::mutex> lock(systemMutex);
	if (encoderSettings == nullptr) {
		return;
	}

	if (idx == -1) {
		obs_data_apply(videoSettings, encoderSettings);
		this->videoEncoderID = encoderID;
		for (size_t i = 0; i < videoTrackSettings.size(); i++) {
			if (videoTrackSettings[i]) {
				obs_data_apply(videoTrackSettings[i], encoderSettings);
			}
			if (!videoTrackEncoderIDs[i].empty()) {
				videoTrackEncoderIDs[i] = encoderID;
			}
		}
	} else {
		if (idx < 0)
			return;
		if ((size_t)idx >= videoTrackSettings.size()) {
			videoTrackSettings.resize(idx + 1);
			videoTrackEncoderIDs.resize(idx + 1);
		}
		if (!videoTrackSettings[idx]) {
			videoTrackSettings[idx] = obs_data_create();
			obs_data_apply(videoTrackSettings[idx], videoSettings);
		}
		obs_data_apply(videoTrackSettings[idx], encoderSettings);
		videoTrackEncoderIDs[idx] = encoderID;
	}

	int index = 0;
	for (auto &i : videoTracks) {
		if (idx == -1 || idx == index) {
			obs_data_t *currSettings = getVideoSettings(index);
			std::string currID = getVideoEncoderID(index);

			const char *oldId = i->encoder ? obs_encoder_get_id(i->encoder) : "";
			if (!oldId || std::string(oldId) != currID) {
				i->changeEncoderType(currID, currSettings);
			}
			i->updateEncoderSettings(currSettings);
			i->refreshVideoSettings(currID, currSettings);
		}
		index++;
	}

	updateEncoderGroupInternal();
}

void FOVSystem::updateEncoderSettingsBySource(obs_data_t *encoderSettings, const std::string &encoderID,
					      obs_source_t *source)
{
	std::lock_guard<std::mutex> lock(systemMutex);

	if (!source || !encoderSettings)
		return;

	if (obs_source_get_flags(source) & OBS_SOURCE_VIDEO) {
		int index = 0;
		for (auto &i : videoTracks) {
			if (strcmp(obs_source_get_uuid(i->source), obs_source_get_uuid(source)) == 0) {
				if ((size_t)index >= videoTrackSettings.size()) {
					videoTrackSettings.resize(index + 1);
					videoTrackEncoderIDs.resize(index + 1);
				}
				if (!videoTrackSettings[index]) {
					videoTrackSettings[index] = obs_data_create();
					obs_data_apply(videoTrackSettings[index], videoSettings);
				}
				obs_data_apply(videoTrackSettings[index], encoderSettings);
				videoTrackEncoderIDs[index] = encoderID;

				obs_data_t *currSettings = getVideoSettings(index);
				std::string currID = getVideoEncoderID(index);

				const char *oldId = i->encoder ? obs_encoder_get_id(i->encoder) : "";
				if (!oldId || std::string(oldId) != currID) {
					i->changeEncoderType(currID, currSettings);
				}
				i->updateEncoderSettings(currSettings);
				i->refreshVideoSettings(currID, currSettings);
			}
			index++;
		}
	} else if (obs_source_get_flags(source) & OBS_SOURCE_AUDIO) {
		int index = 0;
		for (auto &i : audioTracks) {
			if (strcmp(obs_source_get_uuid(i->source), obs_source_get_uuid(source)) == 0) {
				if ((size_t)index >= audioTrackSettings.size()) {
					audioTrackSettings.resize(index + 1);
					audioTrackEncoderIDs.resize(index + 1);
				}
				if (!audioTrackSettings[index]) {
					audioTrackSettings[index] = obs_data_create();
					obs_data_apply(audioTrackSettings[index], audioSettings);
				}
				obs_data_apply(audioTrackSettings[index], encoderSettings);
				audioTrackEncoderIDs[index] = encoderID;

				obs_data_t *currSettings = getAudioSettings(index);
				std::string currID = getAudioEncoderID(index);

				const char *oldId = i->encoder ? obs_encoder_get_id(i->encoder) : "";
				if (!oldId || std::string(oldId) != currID) {
					i->changeEncoderType(currID, currSettings);
				}
				i->updateEncoderSettings(currSettings);
				i->refreshAudioSettings(currID, currSettings);
			}
			index++;
		}
	}
}

/**
 * @brief Update settings and type for all active audio encoders.
 * @param[in] encoderSettings Pointer to the settings data object.
 * @param[in] encoderID Identifier string of the OBS encoder.
 */
void FOVSystem::updateAudioEncoderSettings(obs_data_t *encoderSettings, const std::string &encoderID, int idx)
{
	std::lock_guard<std::mutex> lock(systemMutex);
	if (encoderSettings == nullptr || idx >= 6) {
		return;
	}

	if (idx == -1) {
		obs_data_apply(audioSettings, encoderSettings);
		this->audioEncoderID = encoderID;
		for (size_t i = 0; i < audioTrackSettings.size(); i++) {
			if (audioTrackSettings[i]) {
				obs_data_apply(audioTrackSettings[i], encoderSettings);
			}
			if (!audioTrackEncoderIDs[i].empty()) {
				audioTrackEncoderIDs[i] = encoderID;
			}
		}
	} else {
		if (idx < 0)
			return;
		if ((size_t)idx >= audioTrackSettings.size()) {
			audioTrackSettings.resize(idx + 1);
			audioTrackEncoderIDs.resize(idx + 1);
		}
		if (!audioTrackSettings[idx]) {
			audioTrackSettings[idx] = obs_data_create();
			obs_data_apply(audioTrackSettings[idx], audioSettings);
		}
		obs_data_apply(audioTrackSettings[idx], encoderSettings);
		audioTrackEncoderIDs[idx] = encoderID;
	}

	int index = 0;
	for (auto &i : audioTracks) {
		if (idx == -1 || idx == index) {
			obs_data_t *currSettings = getAudioSettings(index);
			std::string currID = getAudioEncoderID(index);

			const char *oldId = i->encoder ? obs_encoder_get_id(i->encoder) : "";
			if (!oldId || std::string(oldId) != currID) {
				i->changeEncoderType(currID, currSettings);
			}
			i->updateEncoderSettings(currSettings);
			i->refreshAudioSettings(currID, currSettings);
		}
		index++;
	}

	updateEncoderGroupInternal();
}

/**
 * @brief Rebuild the encoder group and bind active track encoders to the output muxer.
 */
void FOVSystem::updateEncoderGroupInternal()
{
	if (!isInit)
		return;

	size_t i = 0;
	OBSEncoderGroup newGroup = obs_encoder_group_create();

	if (ffmpegMpegtsMuxerOutput != nullptr) {
		obs_output_set_video_encoder(ffmpegMpegtsMuxerOutput, nullptr);
		for (size_t j = 0; j < MAX_OUTPUT_VIDEO_ENCODERS; j++) {
			obs_output_set_video_encoder2(ffmpegMpegtsMuxerOutput, nullptr, j);
		}
		for (size_t j = 0; j < MAX_OUTPUT_AUDIO_ENCODERS; j++) {
			obs_output_set_audio_encoder(ffmpegMpegtsMuxerOutput, nullptr, j);
		}
	}

	for (const auto &track : videoTracks) {
		if (track->encoder) {
			obs_encoder_set_group(track->encoder, newGroup);
			if (ffmpegMpegtsMuxerOutput != nullptr) {
				obs_output_set_video_encoder2(ffmpegMpegtsMuxerOutput, track->encoder, i);
				i++;
			}
		}
	}

	i = 0;
	for (const auto &track : audioTracks) {
		if (track->encoder) {
			obs_encoder_set_group(track->encoder, newGroup);
			if (ffmpegMpegtsMuxerOutput != nullptr) {
				obs_output_set_audio_encoder(ffmpegMpegtsMuxerOutput, track->encoder, i);
				i++;
			}
		}
	}

	encoderGroup = std::move(newGroup);
}

/**
 * @brief Update the track counts in the active service configuration settings.
 */
void FOVSystem::updateServiceTracksInternal()
{
	if (!isInit) {
		return;
	}

	obs_service_t *service = obs_output_get_service(ffmpegMpegtsMuxerOutput);
	if (!service) {
		return;
	}

	OBSDataAutoRelease data = obs_service_get_settings(service);
	if (!data) {
		return;
	}

	obs_data_set_int(data, "video_encoder_count", static_cast<long long>(videoTracks.size()));
	obs_data_set_int(data, "audio_track_count", static_cast<long long>(audioTracks.size()));

	OBSDataArrayAutoRelease videoArray = obs_data_array_create();
	for (const auto &track : videoTracks) {
		if (track && track->source) {
			const char *sourceName = obs_source_get_name(track->source);
			OBSDataAutoRelease item = obs_data_create();
			obs_data_set_string(item, "name", sourceName ? sourceName : "");
			obs_data_array_push_back(videoArray, item);
		}
	}
	obs_data_set_array(data, "videoTrackNames", videoArray);

	OBSDataArrayAutoRelease audioArray = obs_data_array_create();
	for (const auto &track : audioTracks) {
		if (track && track->source) {
			const char *sourceName = obs_source_get_name(track->source);
			OBSDataAutoRelease item = obs_data_create();
			obs_data_set_string(item, "name", sourceName ? sourceName : "");
			obs_data_array_push_back(audioArray, item);
		}
	}
	obs_data_set_array(data, "audioTrackNames", audioArray);

	obs_service_update(service, data);
}

std::vector<OBSSource> FOVSystem::getOBSSources()
{
	std::vector<OBSSource> enumeratedSources;
	obs_enum_sources(
		[](void *data, obs_source_t *source) {
			auto *vec = static_cast<std::vector<OBSSource> *>(data);
			if (source && obs_source_get_ref(source)) {
				vec->emplace_back(source);
			}
			return true;
		},
		&enumeratedSources);
	return enumeratedSources;
}

std::vector<OBSSource> FOVSystem::filterSources(std::vector<OBSSource> &sources, uint32_t flag, bool onlyEnabled)
{
	std::vector<OBSSource> result;

	for (auto &src : sources) {
		uint32_t srcFlags = obs_source_get_output_flags(src);
		if (srcFlags & flag) {
			if (onlyEnabled) {
				if (((srcFlags & OBS_SOURCE_VIDEO) &&
				     (obs_source_showing(src) && obs_source_active(src) &&
				      !obs_source_is_hidden(src))) ||
				    ((srcFlags & OBS_SOURCE_AUDIO) && (obs_source_active(src)))) {
					result.emplace_back(src);
				}
			} else {
				result.emplace_back(src);
			}
		}
	}
	return result;
}

/**
 * @brief Synchronize active sources by scanning all available OBS audio and video sources.
 */
void FOVSystem::syncSources()
{
	std::lock_guard<std::mutex> lock(systemMutex);
	if (!isInit)
		return;

	clearSourcesInternal();

	std::vector<OBSSource> enumeratedSources = getOBSSources();

	for (const auto &source : enumeratedSources) {
		if (!source)
			continue;
		uint32_t flags = obs_source_get_output_flags(source);
		bool addThis = false;

		if (flags & OBS_SOURCE_VIDEO) {
			if (obs_source_showing(source) && obs_source_active(source) && !obs_source_is_hidden(source)) {
				addThis = true;
			}
		}
		if (flags & OBS_SOURCE_AUDIO) {
			if (obs_source_active(source)) {
				addThis = true;
			}
		}

		if (addThis) {
			this->addSourceInternal(source);
		}
	}
}

/**
 * @brief Returns a vector contaning all audio sources tracked by FOVSystem
 * @return std::vector<OBSSource> vector contaning all audio sources
 */
std::vector<OBSSource> FOVSystem::getTrackedAudioSources()
{
	std::vector<OBSSource> sources;

	sources.reserve(audioTracks.size());
	for (const auto &track : audioTracks) {
		sources.emplace_back(track->source);
	}
	return sources;
}

/**
 * @brief Returns a vector contaning all video sources tracked by FOVSystem
 * @return std::vector<OBSSource> vector contaning all video sources
 */
std::vector<OBSSource> FOVSystem::getTrackedVideoSources()
{
	std::vector<OBSSource> sources;

	sources.reserve(videoTracks.size());
	for (const auto &track : videoTracks) {
		sources.emplace_back(track->source);
	}
	return sources;
}
