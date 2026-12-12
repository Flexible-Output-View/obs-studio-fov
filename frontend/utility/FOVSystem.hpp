/**
 * @file FOVSystem.hpp
 * @author The FOV Team
 * @brief Header file for the FOVSystem class managing isolated multi-track video and audio encoders.
 * @version 1.1
 * @date 2026-05-03
 */

#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <deque>
#include <set>
#include <obs.hpp>

#include "media-io/video-io.h"
#include "obs.h"
#include "util/config-file.h"

/**
 * @brief Align rendering dimensions to the nearest bitwise boundary.
 */
#define OUT_ALIGN(x, a) (((x)+(a)-1)&~((a)-1))

/**
 * @class FOVSystem
 * @brief Class managing isolated multi-track video and audio encoders.
 */
class FOVSystem {

public:
	/**
	 * @brief Construct a new FOVSystem object.
	 */
	explicit FOVSystem();

	FOVSystem(FOVSystem &) = delete;
	FOVSystem &operator=(FOVSystem &) = delete;

	/**
	 * @brief Destroy the FOVSystem object, releasing tracked resources safely.
	 */
	~FOVSystem();

	/**
	 * @brief Add a new source to the FOVSystem and create its corresponding tracks.
	 * @param[in] source Pointer to the OBS source.
	 * @note Thread-safe. Acquires systemMutex internally.
	 */
	void addSource(obs_source_t *source);

	/**
	 * @brief Remove a source and its tracks from the FOVSystem.
	 * @param[in] source Pointer to the OBS source.
	 * @return true True on success.
	 * @return false False if system is uninitialized, source is null, or source is not found.
	 * @note Thread-safe. Acquires systemMutex internally.
	 */
	bool removeSource(const obs_source_t *source);

	/**
	 * @brief Remove all active sources and tracks from the FOVSystem.
	 * @note Thread-safe. Acquires systemMutex internally.
	 */
	void clearSources();

	/**
	 * @brief Initialize the FOVSystem with a specific muxer output and default settings.
	 * @param[in] ffmpegMpegtsMuxerOutput Pointer to the MPEG-TS muxer output.
	 * @param[in] videoSettings Pointer to the video settings data object.
	 * @param[in] audioSettings Pointer to the audio settings data object.
	 * @note Thread-safe. Acquires systemMutex internally.
	 */
	void initSystem(obs_output_t *ffmpegMpegtsMuxerOutput, obs_data_t *videoSettings = nullptr,
			obs_data_t *audioSettings = nullptr);

	/**
	 * @brief Update settings and type for all active video encoders.
	 * @param[in] encoderSettings Pointer to the settings data object.
	 * @param[in] encoderID Identifier string of the OBS encoder.
	 * @param[in] idx Which track index should be updated, default is -1 = the settings will be applied to all tracks
	 * @note Thread-safe. Acquires systemMutex internally.
	 */
	void updateVideoEncoderSettings(obs_data_t *encoderSettings, const std::string &encoderID = "obs_x264",
					int idx = -1);

	/**
	 * @brief Update settings and type for all active audio encoders.
	 * @param[in] encoderSettings Pointer to the settings data object.
	 * @param[in] encoderID Identifier string of the OBS encoder.
	 * @param[in] idx Which track index should be updated, default is -1 = the settings will be applied to all tracks
	 * @note Thread-safe. Acquires systemMutex internally.
	 */
	void updateAudioEncoderSettings(obs_data_t *encoderSettings, const std::string &encoderID = "ffmpeg_aac",
					int idx = -1);

	/**
	 * @brief Synchronize active sources by scanning all available OBS audio and video sources.
	 * @note Thread-safe. Retains source references using OBSSourceAutoRelease to prevent dangling pointers.
	 */
	void syncSources();

	/**
	 * @brief Returns a vector contaning all audio sources tracked by FOVSystem
	 * @return std::vector<OBSSource> vector contaning all audio sources
	 */
	std::vector<OBSSource> getTrackedAudioSources();

	/**
	 * @brief Returns a vector contaning all video sources tracked by FOVSystem
	 * @return std::vector<OBSSource> vector contaning all video sources
	 */
	std::vector<OBSSource> getTrackedVideoSources();

	std::vector<OBSSource> getOBSSources();
	std::vector<OBSSource> filterSources(std::vector<OBSSource> &sources, uint32_t flag, bool onlyEnabled = false);

	void updateEncoderSettingsBySource(obs_data_t *encoderSettings, const std::string &encoderID,
					   obs_source_t *source);

protected:
	/**
	 * @struct VideoTrack
	 * @brief Manages a video track and its dedicated rendering context for the FOV System.
	 */
	struct VideoTrack {
		video_t *videoContext = nullptr; /**< Pointer to the internal video render context. */
		OBSSource source;                /**< OBS source wrapper. */
		OBSView view;                    /**< Internal OBS view object wrapper. */
		OBSEncoderAutoRelease encoder;   /**< Instantiated video encoder object wrapper. */
		struct obs_video_info ovi{0};    /**< OBS Video Info structure. */

		/**
		 * @brief Construct a new VideoTrack object.
		 * @param[in] rawSource Pointer to the OBS source.
		 * @param[in] videoSettings Pointer to the settings data object.
		 * @param[in] encoderID Identifier string of the OBS encoder.
		 */
		VideoTrack(obs_source_t *rawSource, obs_data_t *videoSettings, const std::string &encoderID);

		/**
		 * @brief Destroy the VideoTrack object and cleanup resources.
		 */
		~VideoTrack();

		/**
		 * @brief Apply new settings to the video encoder.
		 * @param[in] videoSettings Pointer to the settings data object.
		 */
		void updateEncoderSettings(obs_data_t *videoSettings);

		/**
		 * @brief Set the underlying OBS source for this video track.
		 * @param[in] source Pointer to the OBS source. Pass nullptr to unbind and clear the track.
		 * @param[in] encoderID Identifier string of the OBS encoder.
		 * @param[in] videoSettings Pointer to the settings data object.
		 * @return true True on success.
		 * @return false False if source is null, or if refreshVideoSettings fails during execution.
		 */
		bool setSource(obs_source_t *source, const std::string &encoderID, obs_data_t *videoSettings);

		/**
		 * @brief Recreate the video context and view matching the current source properties.
		 * @param[in] encoderID Identifier string of the OBS encoder.
		 * @param[in] videoSettings Pointer to the settings data object.
		 * @return true True on success.
		 * @return false False if this->source is null, or if obs_view_add2 fails to allocate the video context.
		 */
		bool refreshVideoSettings(const std::string &encoderID, obs_data_t *videoSettings);

		/**
		 * @brief Change the encoder type used for this video track.
		 * @param[in] encoderID Identifier string of the OBS encoder.
		 * @param[in] videoSettings Pointer to the settings data object.
		 * @return true True on success.
		 * @return false False if encoderID matches current type, or if obs_video_encoder_create fails.
		 */
		bool changeEncoderType(const std::string &encoderID, obs_data_t *videoSettings);
	};

	/**
	 * @struct AudioTrack
	 * @brief Manages an independent audio processing pipeline and encoder.
	 */
	struct AudioTrack {
		OBSSource source;              /**< OBS source wrapper. */
		OBSEncoderAutoRelease encoder; /**< Instantiated audio encoder object wrapper. */

		/**
		 * @brief Construct a new AudioTrack object.
		 * @param[in] rawSource Pointer to the OBS source.
		 * @param[in] audioSettings Pointer to the settings data object.
		 * @param[in] encoderID Identifier string of the OBS encoder.
		 * @param[in] registeredMixes Count of already registered audio mixes. Used to assign the mixer ID bitmask.
		 */
		AudioTrack(obs_source_t *rawSource, obs_data_t *audioSettings, const std::string &encoderID,
			   int registeredMixes = -1);

		/**
		 * @brief Destroy the AudioTrack object.
		 */
		~AudioTrack();

		/**
		 * @brief Apply new settings to the audio encoder.
		 * @param[in] audioSettings Pointer to the settings data object.
		 */
		void updateEncoderSettings(obs_data_t *audioSettings);

		/**
		 * @brief Set the underlying OBS source for this audio track.
		 * @param[in] source Pointer to the OBS source. Pass nullptr to unbind and clear the track.
		 * @param[in] encoderID Identifier string of the OBS encoder.
		 * @param[in] audioSettings Pointer to the settings data object.
		 * @return true True on success.
		 * @return false False if source is null.
		 */
		bool setSource(obs_source_t *source, const std::string &encoderID, obs_data_t *audioSettings);

		/**
		 * @brief Recreate the audio encoder matching the current source properties.
		 * @param[in] encoderID Identifier string of the OBS encoder.
		 * @param[in] audioSettings Pointer to the settings data object.
		 * @return true True on success.
		 * @return false False if this->source is null.
		 */
		bool refreshAudioSettings(const std::string &encoderID, obs_data_t *audioSettings);

		/**
		 * @brief Change the encoder type used for this audio track.
		 * @param[in] encoderID Identifier string of the OBS encoder.
		 * @param[in] audioSettings Pointer to the settings data object.
		 * @return true True on success.
		 * @return false False if encoderID matches the current type, or if obs_audio_encoder_create fails.
		 */
		bool changeEncoderType(const std::string &encoderID, obs_data_t *audioSettings);

		/**
		 * @brief Get the index of the first active mixer track from a mixer mask.
		 * @param[in] mixerMask Bitmask representing active audio mixers.
		 * @return size_t Index of the first active mixer track (0-5). Returns 0 if no bits are set.
		 */
		static size_t GetFirstMixerIndex(uint32_t mixerMask)
		{
			for (size_t i = 0; i < 6; i++) {
				if (mixerMask & (1 << i)) {
					return i;
				}
			}
			return 0;
		}
	};

private:
	mutable std::mutex systemMutex; /**< Mutex protecting multi-threaded access to system tracks and settings. */
	bool isInit = false;            /**< Initialization flag. */
	std::string videoEncoderID = "obs_x264";   /**< Default video encoder identifier string. */
	std::string audioEncoderID = "ffmpeg_aac"; /**< Default audio encoder identifier string. */

	obs_output_t *ffmpegMpegtsMuxerOutput = nullptr; /**< Pointer to the MPEG-TS muxer output. */

	OBSDataAutoRelease videoSettings; /**< Default video settings data object wrapper. */
	OBSDataAutoRelease audioSettings; /**< Default audio settings data object wrapper. */

	std::vector<OBSDataAutoRelease> videoTrackSettings;
	std::vector<std::string> videoTrackEncoderIDs;
	std::vector<OBSDataAutoRelease> audioTrackSettings;
	std::vector<std::string> audioTrackEncoderIDs;

	OBSEncoderGroup encoderGroup; /**< Wrapper containing the shared encoder group object. */
	std::deque<std::unique_ptr<VideoTrack>>
		videoTracks; /**< Deque storing unique pointers to active VideoTrack objects. */
	std::deque<std::unique_ptr<AudioTrack>>
		audioTracks; /**< Deque storing unique pointers to active AudioTrack objects. */

	obs_data_t *getVideoSettings(size_t idx);
	std::string getVideoEncoderID(size_t idx);
	obs_data_t *getAudioSettings(size_t idx);
	std::string getAudioEncoderID(size_t idx);

	/**
	 * @brief Internal non-locking implementation to update track counts in active service settings.
	 */
	void updateServiceTracksInternal();

	/**
	 * @brief Internal non-locking implementation to rebuild the encoder group and bind encoders to output.
	 */
	void updateEncoderGroupInternal();

	/**
	 * @brief Internal non-locking implementation to add a source and its tracks.
	 * @param[in] source Pointer to the OBS source.
	 */
	void addSourceInternal(obs_source_t *source);

	/**
	 * @brief Internal non-locking implementation to remove a source and its tracks.
	 * @param[in] source Pointer to the OBS source.
	 * @return true True if source was found and removed, false otherwise.
	 */
	bool removeSourceInternal(const obs_source_t *source);

	/**
	 * @brief Internal non-locking implementation to clear all sources and tracks.
	 */
	void clearSourcesInternal();
};

/**
 * @brief Check if the active service is a valid FOV service instance.
 * @param[in] service Pointer to the OBS service object.
 * @return true True if the service identifier matches the FOV service signature.
 * @return false False if service is null, or if the identifier does not match.
 */
inline bool checkIsFOV(const obs_service_t *service)
{
	if (service == nullptr) {
		return false;
	}
	return (strcmp(obs_service_get_id(service), "fov_service_srt") == 0) || (strcmp(obs_service_get_id(service), "fov_service_moq") == 0);
}

/**
 * @brief Check if FOV multitrack local recording is availabled using the selected output
 * @param conf Config
 */
inline bool isFOVMultitrackRecAvailable(config_t *conf, const char *section = "SimpleOutput",
					const char *name = "RecFormat2")
{
	const char *recFormat = config_get_string(conf, section, name);

	if (strcmp(recFormat, "hybrid_mp4") == 0)
		return true;
	else if (strcmp(recFormat, "hybrid_mov") == 0)
		return true;
	return false;
}
