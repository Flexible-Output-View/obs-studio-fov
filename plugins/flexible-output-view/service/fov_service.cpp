/**
 * @file fov_service.cpp
 * @author The FOV Team
 * @brief Implementation of the FOVService class managing backend API signaling and connection states.
 * @version 1.2
 * @date 2026-02-07
 */

#include "fov_service.hpp"
#include "curl_wrapper.hpp"
#include "obs-data.h"
#include "obs.h"
#include "util/base.h"
#include <exception>
#include <nlohmann/json_fwd.hpp>
#include <regex>
#include <string>
#include <thread>
#include <vector>

static const char *fov_audio_codecs[] = {"opus", "aac",
					 nullptr};         /**< Array containing supported audio codec string names. */
static const char *fov_video_codecs[] = {"h264", nullptr}; /**< Array containing supported video codec string names. */

/**
 * @brief Check if a URL is valid according to the defined protocols
 * @param[in] url The input URL
 * @param[in] protocols Valid protocols separated by | (e.g., "http|https|srt")
 * @return true The URL is valid
 * @return false The URL is invalid
 */
static bool checkURL(const std::string &url, const std::string &protocols = "http|https")
{
	if (url.empty() || url.size() <= 6 || protocols.empty()) {
		return false;
	}

	const std::string domain = "(?:[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?\\.)+"
				   "(?:xn--[a-zA-Z0-9-]{2,59}|[a-zA-Z]{2,63})";

	const std::string ipv4 = "(?:(?:25[0-5]|2[0-4][0-9]|1[0-9]{2}|[1-9]?[0-9])\\.){3}"
				 "(?:25[0-5]|2[0-4][0-9]|1[0-9]{2}|[1-9]?[0-9])";

	const std::string ipv6 = "\\[(?:[0-9a-fA-F:]+(?::" + ipv4 + ")?)\\]";

	const std::string regexPatternStr = "^(?:" + protocols +
					    ")://"
					    "(?:" +
					    domain + "|localhost|" + ipv4 + "|" + ipv6 +
					    ")"
					    "(?::[0-9]{1,5})?"
					    "(?:[/?#][^\\s]*)?$";

	const std::regex pattern(regexPatternStr, std::regex::ECMAScript);
	return std::regex_match(url, pattern);
}

/**
 * @brief Converts an obs data array to an nlohmann json structure.
 * @param[in] array OBS data array to parse. Execution returns early if null.
 * @param[out] json_out Target JSON container to populate with parsed array contents.
 * @param[in] objectName Optional JSON key name wrapper. Default behavior passes an unmapped array if left empty.
 * @return bool Returns true if array translation and JSON parsing completed without structural exception errors.
 */
bool obs_array_to_json(obs_data_array_t *array, nlohmann::json &json_out, const std::string &objectName)
{
	json_out.clear();

	if (!array) {
		return false;
	}

	nlohmann::json json_array = nlohmann::json::array();
	const size_t count = obs_data_array_count(array);

	for (size_t i = 0; i < count; ++i) {
		obs_data_t *item = obs_data_array_item(array, i);
		if (!item) {
			return false;
		}

		const char *json_str = obs_data_get_json(item);
		if (!json_str) {
			obs_data_release(item);
			return false;
		}

		try {
			json_array.push_back(nlohmann::json::parse(json_str));
		} catch (const nlohmann::json::parse_error &) {
			obs_data_release(item);
			return false;
		}

		obs_data_release(item);
	}

	if (objectName.empty()) {
		json_out = std::move(json_array);
	} else {
		json_out[objectName] = std::move(json_array);
	}

	return true;
}

/**
 * @brief Construct a new FOVService object and parse initial configuration parameters.
 * @param[in] settings Pointer to the OBS settings data object.
 * @param[in] service Unused pointer to the associated OBS service context object.
 */
FOVService::FOVService(obs_data_t *settings, obs_service_t *service) noexcept
	: backendURL(""),
	  ingestURL(""),
	  nbVideoTracks(1),
	  nbAudioTracks(1),
	  started(false),
	  service(service),
	  active(false)
{
	blog(LOG_INFO, "FOV Service created\n");
	update(settings);
}

/**
 * @brief Destroy the FOVService object.
 */
FOVService::~FOVService() noexcept {}

/**
 * @brief Get the display name of the service.
 * @return const char* Pointer to a null-terminated string containing the service name.
 */
const char *FOVService::getName() const noexcept
{
	return "FOV Service";
}

/**
 * @brief Update the internal service configuration parameters with new settings.
 * @param[in] settings Pointer to the OBS settings data object. Execution returns early without modifying state if settings is null. Defaults track counts to 1 if properties evaluate to less than or equal to 0.
 */
void FOVService::update(obs_data_t *settings) noexcept
{
	if (!settings) {
		return;
	}

	size_t newVideoTracks = 0;
	size_t newAudioTracks = 0;

	std::string server = obs_data_get_string(settings, "server");
	std::string key = obs_data_get_string(settings, "key");
	if (!server.empty()) {
		const std::string badSymbols = "/\\#-;=?!-[]@^`~{}<>*+.\"&";

		if (badSymbols.find(server.at(server.length() - 1)) != badSymbols.npos) {
			server.erase(server.end() - 1, server.end());
		}
		backendURL = server;
	}
	if (!key.empty()) {
		streamKey = key;
	}

	newVideoTracks = obs_data_get_int(settings, "video_encoder_count");
	newAudioTracks = obs_data_get_int(settings, "audio_track_count");

	obs_data_array_t *videoNames = obs_data_get_array(settings, "videoTrackNames");
	obs_data_array_t *audioNames = obs_data_get_array(settings, "audioTrackNames");

	videoTrackNames.clear();
	audioTrackNames.clear();
	obs_array_to_json(videoNames, videoTrackNames);
	obs_array_to_json(audioNames, audioTrackNames);

	if (videoNames) {
		obs_data_array_release(videoNames);
	}
	if (audioNames) {
		obs_data_array_release(audioNames);
	}

	this->nbVideoTracks = newVideoTracks;
	this->nbAudioTracks = newAudioTracks;

	blog(LOG_INFO, "FOV Service settings changed: nbVideoTracks:%ld nbAudioTracks:%ld server:%s\n", nbVideoTracks,
	     nbAudioTracks, backendURL.c_str());
}

/**
 * @brief Generate the UI property definitions structure for user configuration.
 * @return obs_properties_t* Pointer to the allocated properties object. Returns null if memory allocation fails.
 */
obs_properties_t *FOVService::getProperties(void) noexcept
{
	obs_properties_t *ppts = obs_properties_create();

	obs_properties_add_text(ppts, "server", "URL", OBS_TEXT_DEFAULT);
	obs_properties_add_text(ppts, "key", "Stream Key", OBS_TEXT_DEFAULT);

	return ppts;
}

/**
 * @brief Parse encoder settings datasets to extract and cache active video and audio track parameters.
 * @param[in] video_settings Pointer to the video encoder settings data object.
 * @param[in] audio_settings Pointer to the audio encoder settings data object.
 */
void FOVService::applyEncoderSettings(obs_data_t *video_settings, obs_data_t *audio_settings) noexcept
{
	obs_data_set_bool(video_settings, "repeat_headers", true);
	obs_data_set_bool(audio_settings, "set_to_ADTS", true);

	blog(LOG_INFO, "FOV Service applied encoder settings\n");
}

/**
 * @brief Get specific connection credentials or routing metadata by data category type.
 * @param[in] type Numeric identifier code indicating the requested connection parameter data type.
 * @return const char* Pointer to a null-terminated string containing the requested configuration value. Returns null if the type identifier code is invalid or unhandled.
 */
const char *FOVService::getConnectInfo(uint32_t type) noexcept
{
	switch ((enum obs_service_connect_info)type) {
	case OBS_SERVICE_CONNECT_INFO_SERVER_URL:
		return getURL();
	case OBS_SERVICE_CONNECT_INFO_STREAM_KEY:
		return streamKey.c_str();
	default:
		break;
	}
	return nullptr;
}

/**
 * @brief Get the current target stream or backend server URL. Performs synchronous registration request to the backend API if not already initialized.
 * @return const char* Pointer to a null-terminated string containing the resolved SRT ingest URL. Returns null if the backend server address is empty or if video track tracking is unconfigured. Returns an empty string literal ("\0") if the server responds with a non-200 HTTP code or if a transport exception occurs.
 */
const char *FOVService::getURL(void) noexcept
{
	std::string APIRoute = backendURL + API_FFMPEG_START_ROUTE;

	if (backendURL.empty() || nbVideoTracks == 0) {
		blog(LOG_WARNING, "FOV Service is misconfigured nbVideoTracks:%ld nbAudioTracks:%ld server:%s\n",
		     nbVideoTracks, nbAudioTracks, backendURL.c_str());
		return nullptr;
	}

	if (started && active) {
		return ingestURL.c_str();
	}

	bool ismoq = false;
	std::string protocol;
	if (service != nullptr) {
		protocol = obs_service_get_protocol(service);
	}
	if (protocol == "MoQ") {
		ismoq = true;
		APIRoute = backendURL + API_MOQ_START_ROUTE;
	}


	if (!checkURL(APIRoute)) {
		blog(LOG_ERROR, "FOV Service got invalid server URL: %s\n", APIRoute.c_str());
		return "\0";
	}

	nlohmann::json jsonPayload;
	jsonPayload["streamId"] = streamKey;
	jsonPayload["tracks"] = nbVideoTracks;
	jsonPayload["videoTrackNames"] = videoTrackNames;
	jsonPayload["audioTracks"] = nbAudioTracks;
	jsonPayload["audioTrackNames"] = audioTrackNames;

	blog(LOG_INFO, "FOV Service making request to backend %s\nPayload: %s\n", APIRoute.c_str(),
	     jsonPayload.dump().c_str());
	try {
		SimpleCurlRequest request(APIRoute, SimpleCurlRequest::HTTP_POST);

		request.setHeaders({"Content-Type: application/json"});
		request.setRequestPayload(jsonPayload.dump());
		request.performRequest(3);

		const int statusCode = request.getResponseCode();
		const std::string responseBody = request.getResponseContent();

		if (statusCode == 200) {
			blog(LOG_INFO,
			     "FOV Service backend acknowledged %zu video tracks and %zu audio tracks [HTTP %d]: %s\n",
			     nbVideoTracks, nbAudioTracks, statusCode, responseBody.c_str());

			nlohmann::json response;
			try {
				response = nlohmann::json::parse(responseBody);
			} catch (const nlohmann::json::parse_error &e) {
				blog(LOG_ERROR, "FOV Service invalid JSON response: %s\n", e.what());
				this->ingestURL.clear();
				started = false;
				sendStopRequest();
				return "\0";
			}

			if (!response.contains("ingestUrl") || !response["ingestUrl"].is_string()) {
				blog(LOG_ERROR, "FOV Service received incomplete response: %s\n", responseBody.c_str());
				this->ingestURL.clear();
				started = false;
				sendStopRequest();
				return "\0";
			}

			const std::string tmpURL = response["ingestUrl"].get<std::string>();
			if (!checkURL(tmpURL, "srt") && !checkURL(tmpURL, "http") && !checkURL(tmpURL, "https")) {
				blog(LOG_ERROR, "FOV Service got invalid ingest URL: %s\n", tmpURL.c_str());
				this->ingestURL.clear();
				started = false;
				sendStopRequest();
				return "\0";
			}

			this->ingestURL = tmpURL;
			started = true;
			blog(LOG_INFO, "FOV Service got ingest url = %s\n", ingestURL.c_str());
			return ingestURL.c_str();

		} else if (statusCode == 409 && !ingestURL.empty()) {
			blog(LOG_WARNING, "FOV: Stream already registered, reusing SRT url = %s\n", ingestURL.c_str());
			started = true;
			return ingestURL.c_str();

		} else if (statusCode == 409) {
			blog(LOG_WARNING,
			     "FOV: Stream already registered with no cached SRT URL; releasing stale session\n");
			this->ingestURL.clear();
			started = false;
			sendStopRequest();
			return "\0";

		} else {
			blog(LOG_ERROR, "FOV: Backend returned error [HTTP %d]: %s\n", statusCode,
			     responseBody.c_str());
			started = false;
			return "\0";
		}

	} catch (const std::exception &e) {
		blog(LOG_ERROR, "FOV Service error: %s\n", e.what());
		started = false;
		return "\0";
	}
}

/**
 * @brief Activate the service and transmit track registration metadata to the backend API.
 * @param[in] settings Unused pointer to the OBS settings data object.
 */
void FOVService::activate(obs_data_t *) noexcept
{
	active = true;
	blog(LOG_INFO, "FOV Service activated\n");
}

/**
 * @brief This function sends the stop message to the backend
 */
void FOVService::sendStopRequest() const noexcept
{
	std::string stopRoute = backendURL + API_FFMPEG_STOP_ROUTE;
	std::string protocol;

	if (service != nullptr) {
		protocol = obs_service_get_protocol(service);
	}
	if (protocol == "MoQ") {
		stopRoute = backendURL + API_MOQ_STOP_ROUTE;
	}

	if (!checkURL(stopRoute)) {
		blog(LOG_ERROR, "FOV Service got invalid server URL: %s\n", stopRoute.c_str());
		return;
	}

	nlohmann::json jsonPayload;
	jsonPayload["streamId"] = streamKey;

	blog(LOG_INFO, "FOV Service sending cleanup stop request to %s\n", stopRoute.c_str());

	try {
		SimpleCurlRequest request(stopRoute, SimpleCurlRequest::HTTP_POST);
		request.setHeaders({"Content-Type: application/json"});
		request.setRequestPayload(jsonPayload.dump());
		request.performRequest(3);

		blog(LOG_INFO, "FOV Service cleanup stop finished [HTTP %d]: %s\n", request.getResponseCode(),
		     request.getResponseContent().c_str());
	} catch (const std::exception &e) {
		blog(LOG_ERROR, "FOV Service cleanup stop error: %s\n", e.what());
	}
}

/**
 * @brief Deactivate the service and notify the backend API to terminate the streaming session.
 */
void FOVService::deactivate(void) noexcept
{
	blog(LOG_INFO, "FOV Service deactivated\n");

	started = false;
	active = false;

	sendStopRequest();
}

extern "C" {
/**
 * @brief Register the custom FOV service module with the OBS framework core.
 */
void registerFOVServiceSRT(void)
{
	struct obs_service_info info = {};

	info.id = "fov_service_srt";
	info.get_output_type = [](void *) -> const char * {
		return "ffmpeg_mpegts_muxer";
	};
	info.get_name = [](void *priv_data) -> const char * {
		return static_cast<FOVService *>(priv_data)->getName();
	};
	info.create = [](obs_data_t *settings, obs_service_t *service) -> void * {
		return new FOVService(settings, service);
	};
	info.destroy = [](void *priv_data) {
		delete static_cast<FOVService *>(priv_data);
	};
	info.update = [](void *priv_data, obs_data_t *settings) {
		static_cast<FOVService *>(priv_data)->update(settings);
	};
	info.get_properties = [](void *priv_data) -> obs_properties_t * {
		return static_cast<FOVService *>(priv_data)->getProperties();
	};
	info.get_protocol = [](void *) -> const char * {
		return "SRT";
	};
	info.get_url = [](void *priv_data) -> const char * {
		return static_cast<FOVService *>(priv_data)->getURL();
	};
	info.apply_encoder_settings = [](void *priv_data, obs_data_t *video_settings, obs_data_t *audio_settings) {
		static_cast<FOVService *>(priv_data)->applyEncoderSettings(video_settings, audio_settings);
	};
	info.can_try_to_connect = [](void *) -> bool {
		return true;
	};
	info.get_connect_info = [](void *priv_data, uint32_t type) -> const char * {
		return static_cast<FOVService *>(priv_data)->getConnectInfo((enum obs_service_connect_info)type);
	};
	info.activate = [](void *priv_data, obs_data_t *settings) -> void {
		return static_cast<FOVService *>(priv_data)->activate(settings);
	};
	info.deactivate = [](void *priv_data) -> void {
		return static_cast<FOVService *>(priv_data)->deactivate();
	};
	info.get_supported_video_codecs = [](void *) -> const char ** {
		return fov_video_codecs;
	};
	info.get_supported_audio_codecs = [](void *) -> const char ** {
		return fov_audio_codecs;
	};

	obs_register_service(&info);
}

void registerFOVServiceMOQ(void)
{
	struct obs_service_info info = {};

	info.id = "fov_service_moq";
	info.get_output_type = [](void *) -> const char * {
		return "fov_moq_output";
	};
	info.get_name = [](void *priv_data) -> const char * {
		return static_cast<FOVService *>(priv_data)->getName();
	};
	info.create = [](obs_data_t *settings, obs_service_t *service) -> void * {
		return new FOVService(settings, service);
	};
	info.destroy = [](void *priv_data) {
		delete static_cast<FOVService *>(priv_data);
	};
	info.update = [](void *priv_data, obs_data_t *settings) {
		static_cast<FOVService *>(priv_data)->update(settings);
	};
	info.get_properties = [](void *priv_data) -> obs_properties_t * {
		return static_cast<FOVService *>(priv_data)->getProperties();
	};
	info.get_protocol = [](void *) -> const char * {
		return "MoQ";
	};
	info.get_url = [](void *priv_data) -> const char * {
		return static_cast<FOVService *>(priv_data)->getURL();
	};
	info.apply_encoder_settings = [](void *priv_data, obs_data_t *video_settings, obs_data_t *audio_settings) {
		static_cast<FOVService *>(priv_data)->applyEncoderSettings(video_settings, audio_settings);
	};
	info.can_try_to_connect = [](void *) -> bool {
		return true;
	};
	info.get_connect_info = [](void *priv_data, uint32_t type) -> const char * {
		return static_cast<FOVService *>(priv_data)->getConnectInfo((enum obs_service_connect_info)type);
	};
	info.activate = [](void *priv_data, obs_data_t *settings) -> void {
		return static_cast<FOVService *>(priv_data)->activate(settings);
	};
	info.deactivate = [](void *priv_data) -> void {
		return static_cast<FOVService *>(priv_data)->deactivate();
	};
	info.get_supported_video_codecs = [](void *) -> const char ** {
		return fov_video_codecs;
	};
	info.get_supported_audio_codecs = [](void *) -> const char ** {
		return fov_audio_codecs;
	};

	obs_register_service(&info);
}
}
