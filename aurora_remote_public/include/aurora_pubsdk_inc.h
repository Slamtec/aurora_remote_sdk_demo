/*
 *  SLAMTEC Aurora
 *  Copyright 2013 - 2024 SLAMTEC Co., Ltd.
 *
 *  http://www.slamtec.com
 *
 *  Aurora Remote SDK
 *  Main Header of the SDK
 *
 */


#pragma once

// extern C if in C++
#ifdef __cplusplus
extern "C" {
#endif
#include <stddef.h>
#include "aurora_pubsdk_common_def.h"
#include "aurora_pubsdk_objects.h"


/**
 * @defgroup Aurora_SDK_Pure_C Aurora Remote SDK Pure C Interface
 * @brief Main functions and structures for the Aurora Remote SDK using pure C
 *
 * This module contains the core functionality of the Aurora Remote SDK,
 * including session management, controller operations, and map management.
 * 
 * A C++ interface is also available for more advanced features.
 *
 * @{
 */

/**
 * @defgroup Session_Management Session Management
 * @brief Functions for creating and managing SDK sessions
 */

/**
 * @defgroup Controller_Operations Controller Operations
 * @brief Functions for controlling and interacting with Aurora servers
 */

/**
 * @defgroup Map_Management Map Management
 * @brief Functions for managing and manipulating map data
 */

 /**
 * @defgroup DataProvider_Operations Data Provider Operations
 * @brief Functions for accessing data from the remote Device
 */


 /**
* @defgroup LIDAR2DMap_Operations LIDAR 2D Map Operations
* @brief Functions for accessing LIDAR 2D Map data
*/



/**
* @defgroup AutoFloorDetection_Operations Auto Floor Detection Operations
* @brief Functions for accessing Auto Floor Detection data
*/


/**
* @defgroup EnhancedImaging_Operations Enhanced Imaging Operations
* @brief Functions for accessing Enhanced Imaging data
*/

/**
 * @defgroup PresistentConfig_Operations Presistent Config Operations
 * @brief Functions for managing persistent configuration settings
 */

/**
 * @defgroup Utility_Functions Utility Functions
 * @brief Utility functions
 */

/** @} */ // end of Aurora_SDK group


/**
 * @brief Get the version info of the SDK
 * @ingroup Session_Management Session Management
 * 
 * @param info_out - the version info will be stored in this pointer
 * @return slamtec_aurora_sdk_errorcode_t 
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_get_version_info(slamtec_aurora_sdk_version_info_t * info_out);



/**
 * @brief Create a SDK session
 * @ingroup Session_Management Session Management
 * 
 * @param config - the session configuration, pass NULL to use default configuration
 * @param config_size - the size of the session configuration, pass 0 to use default configuration
 * @param listener - the listener for the session events, pass NULL if no listener is needed
 * @param error_code - if provided, the error code will be stored in this pointer
 * @return the session handle, which should be released by calling slamtec_aurora_sdk_release_session
 */
slamtec_aurora_sdk_session_handle_t AURORA_SDK_API slamtec_aurora_sdk_create_session(const slamtec_aurora_sdk_session_config_t* config, size_t config_size, const slamtec_aurora_sdk_listener_t * listener, slamtec_aurora_sdk_errorcode_t * error_code);

/**
 * @brief Release a SDK session
 * @ingroup Session_Management Session Management
 * 
 * @param handle - the session handle to be released
 */
void AURORA_SDK_API slamtec_aurora_sdk_release_session(slamtec_aurora_sdk_session_handle_t handle);



// utility functions
////////////////////////////////////////////////////////////////////////////////////////
/**
 * @brief Convert a quaternion to Euler angles in RPY order
 * @ingroup Utility_Functions Utility Functions
 *
 * @param q - the quaternion to be converted, the quaternion must be normalized
 * @param euler_out - the Euler angles will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_convert_quaternion_to_euler(const slamtec_aurora_sdk_quaternion_t* q, slamtec_aurora_sdk_euler_angle_t* euler_out);

/**
 * @brief Convert pose covariance to readable format
 * @ingroup Utility_Functions Utility Functions
 * @details This function converts the raw 6x6 covariance matrix to human-readable uncertainty metrics.
 * @details The conversion includes computing 95% confidence ellipsoid, 2D radius, and rotation uncertainties.
 *
 * @param covariance - the raw covariance data
 * @param readable_out - the readable values will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_convert_pose_covariance_to_readable(const slamtec_aurora_sdk_pose_covariance_t* covariance, slamtec_aurora_sdk_pose_covariance_readable_t* readable_out);


/**
 * @brief Start a data recorder session
 * @ingroup Utility_Functions Utility Functions
 * 
 * @param handle - the session handle
 * @param type - the type of the data recorder
 * @param target_folder - the target folder to save the data
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_datarecorder_start_recording(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_datarecorder_type_t type, const char* target_folder);


/**
 * @brief Finish a data recorder session
 * @ingroup Utility_Functions Utility Functions
 * @details Refer to the doc @ref data_record_options for more details
 * @param handle - the session handle
 * @param type - the type of the data recorder
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_datarecorder_stop_recording(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_datarecorder_type_t type);



/**
 * @brief Check if a data recorder session is recording
 * @ingroup Utility_Functions Utility Functions
 * @details Refer to the doc @ref data_record_options for more details
 * @param handle - the session handle
 * @param type - the type of the data recorder
 * @return non-zero means recording
 */
int AURORA_SDK_API slamtec_aurora_sdk_datarecorder_is_recording(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_datarecorder_type_t type);


/**
 * @brief Set a string option for a data recorder session
 * @details Set a string option for a data recorder session
 * @details Refer to the doc @ref data_record_options for more details
 * @ingroup Utility_Functions Utility Functions
 * 
 * @param handle - the session handle
 * @param type - the type of the data recorder
 * @param key - the key of the option
 * @param value - the value of the option
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_datarecorder_set_option_string(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_datarecorder_type_t type, const char* key, const char* value);


/**
 * @brief Set a int32 option for a data recorder session
 * @details Set a int32 option for a data recorder session
 * @details Refer to the doc @ref data_record_options for more details
 * @ingroup Utility_Functions Utility Functions
 * 
 * @param handle - the session handle
 * @param type - the type of the data recorder
 * @param key - the key of the option
 * @param value - the value of the option
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_datarecorder_set_option_int32(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_datarecorder_type_t type, const char* key, int32_t value);


/**
 * @brief Set a float64 option for a data recorder session
 * @details Set a float64 option for a data recorder session
 * @details Refer to the doc @ref data_record_options for more details
 * @ingroup Utility_Functions Utility Functions
 * 
 * @param handle - the session handle
 * @param type - the type of the data recorder
 * @param key - the key of the option
 * @param value - the value of the option
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_datarecorder_set_option_float64(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_datarecorder_type_t type, const char* key, double value);


/**
 * @brief Set a bool option for a data recorder session
 * @details Set a bool option for a data recorder session
 * @details Refer to the doc @ref data_record_options for more details
 * @ingroup Utility_Functions Utility Functions
 * 
 * @param handle - the session handle
 * @param type - the type of the data recorder
 * @param key - the key of the option
 * @param value - the value of the option
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_datarecorder_set_option_bool(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_datarecorder_type_t type, const char* key, int value);

/**
 * @brief Reset the options for a data recorder session
 * @details Refer to the doc @ref data_record_options for more details
 * @ingroup Utility_Functions Utility Functions
 * 
 * @param handle - the session handle
 * @param type - the type of the data recorder
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_datarecorder_set_option_reset(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_datarecorder_type_t type);


/**
 * @brief Query the status of a data recorder session
 * @details Query the status of a data recorder session
 * @details Query the status of a data recorder session
 * @details Refer to the doc @ref data_record_options for more details
 * @ingroup Utility_Functions Utility Functions
 * 
 * @param handle - the session handle
 * @param type - the type of the data recorder
 * @param key - the key of the option
 * @param value_out - the value of the option
 * @param use_cached_value - non-zero to use the cached value, zero to query the latest value. If you want to query multiple options, the use_cached_value can be set to non-zero to improve the performance.
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_datarecorder_query_status_int64(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_datarecorder_type_t type, const char* key, int64_t * value_out, int use_cached_value);


/**
 * @brief Query the status of a data recorder session
 * @details Query the status of a data recorder session
 * @details Query the status of a data recorder session
 * @details Refer to the doc @ref data_record_options for more details
 * @ingroup Utility_Functions Utility Functions
 * 
 * @param handle - the session handle
 * @param type - the type of the data recorder
 * @param key - the key of the option
 * @param value_out - the value of the option
 * @param use_cached_value - non-zero to use the cached value, zero to query the latest value. If you want to query multiple options, the use_cached_value can be set to non-zero to improve the performance.
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_datarecorder_query_status_float64(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_datarecorder_type_t type, const char* key, double * value_out, int use_cached_value);


// controller operations
////////////////////////////////////////////////////////////////////////////////////////
/**
 * @brief Get the discovered servers list.
 * @details Once the session is created, the SDK will start to discover the servers in the local network in a periodical way using a background thread.
 * @details This function is used to get the discovered servers list.
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param servers - the array to store the discovered servers, caller should provide a valid pointer to a buffer
 * @param max_server_count - the maximum number of servers to be stored in the buffer
 * @return the number of discovered servers, <0 means error
 */
int AURORA_SDK_API slamtec_aurora_sdk_controller_get_discovered_servers(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_server_connection_info_t* servers, size_t max_server_count);

/**
 * @brief Connect to a server
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param server_conn_info - the server connection information, refer to slamtec_aurora_sdk_server_connection_info_t for more details \n
 *                           A server connection info may contains multiple server addresses/protocols/ports, and the SDK will try to connect to the servers in the list in sequence
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_connect(slamtec_aurora_sdk_session_handle_t handle, const slamtec_aurora_sdk_server_connection_info_t* server_conn_info);

/**
 * @brief Disconnect from a server
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 */
void AURORA_SDK_API slamtec_aurora_sdk_controller_disconnect(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Check if the session is connected to a server
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @return non-zero means connected
 */
int AURORA_SDK_API slamtec_aurora_sdk_controller_is_connected(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Set the low rate mode
 * @details Ask the controller to subscribe less data from the server, this can reduce the network bandwidth and improve the performance.
 * @details Some SDK operations will set low rate mode during its operation automatically. For example, downloading or uploading maps will set low rate mode.
 * @details Once the low rate mode is set, Raw camera image data and IMU data receiving will be disabled.
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param enable - non-zero to enable, zero to disable
 */
void AURORA_SDK_API slamtec_aurora_sdk_controller_set_low_rate_mode(slamtec_aurora_sdk_session_handle_t handle, int enable);

/**
 * @brief Set the map data syncing
 * @details Ask the controller to sync the map data from the server using a background thread.
 * @details If the caller application wishes to access the map data, it should set this to enabled.
 * @details Not all the map data will be synced at once. The SDK applies a QoS policy to the map data syncing operation to reduce network traffic.
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param enable - non-zero to enable, zero to disable
 */
void AURORA_SDK_API slamtec_aurora_sdk_controller_set_map_data_syncing(slamtec_aurora_sdk_session_handle_t handle, int enable);

/**
 * @brief Resync the map data
 * @details Ask the controller to resync the map data from the server.
 * @details If the invalidate_cache is non-zero, the local map data cache will be invalidated.
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param invalidate_cache - non-zero to invalidate the local map data cache, zero to keep the local map data
 */
void AURORA_SDK_API slamtec_aurora_sdk_controller_resync_map_data(slamtec_aurora_sdk_session_handle_t handle, int invalidate_cache);


/**
 * @brief Set the keyframe fetch flags
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param flags - the flags to control the keyframe fetch, check enum slamtec_aurora_sdk_keyframe_fetch_flags_t for more details
 */
void AURORA_SDK_API slamtec_aurora_sdk_controller_set_keyframe_fetch_flags(slamtec_aurora_sdk_session_handle_t handle, uint64_t flags);

/**
 * @brief Get the keyframe fetch flags
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @return the flags of the keyframe fetch, check enum slamtec_aurora_sdk_keyframe_fetch_flags_t for more details
 */
uint64_t AURORA_SDK_API slamtec_aurora_sdk_controller_get_keyframe_fetch_flags(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Set the map point fetch flags
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param flags - the flags to control the map point fetch, check enum slamtec_aurora_sdk_map_point_fetch_flags_t for more details
 */
void AURORA_SDK_API slamtec_aurora_sdk_controller_set_map_point_fetch_flags(slamtec_aurora_sdk_session_handle_t handle, uint64_t flags);


/**
 * @brief Get the map point fetch flags
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @return the flags of the map point fetch, check enum slamtec_aurora_sdk_map_point_fetch_flags_t for more details
 */
uint64_t AURORA_SDK_API slamtec_aurora_sdk_controller_get_map_point_fetch_flags(slamtec_aurora_sdk_session_handle_t handle);



/**
 * @brief Set the raw data subscription
 * @details Ask the controller to subscribe the raw camera image data from the server.
 * @details As the raw image data is not compressed, it may cost a lot of network bandwidth.
 * @details The raw image stream carries the very frames the device encodes the preview stream
 *          from, so while it is enabled it also acts as the preview image source: the redundant
 *          preview stream is suppressed (and restored once the raw subscription is disabled), and
 *          the raw frames feed slamtec_aurora_sdk_dataprovider_peek_camera_preview_image() and the
 *          preview image callback. Preview images therefore stay available even for sessions
 *          created with SLAMTEC_AURORA_SDK_SESSION_FLAG_NO_PREVIEW_IMAGE_SUBSCRIPTION.
 * @ingroup Controller_Operations Controller Operations
 *
 * @param handle - the session handle
 * @param enable - non-zero to enable, zero to disable
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_set_raw_data_subscription(slamtec_aurora_sdk_session_handle_t handle, int enable);

/**
 * @brief Check if the raw data is subscribed
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @return non-zero means subscribed
 */
int AURORA_SDK_API slamtec_aurora_sdk_controller_is_raw_data_subscribed(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Set the full resolution camera image subscription
 * @details Enable or disable the full resolution camera image stream.
 * @details When enabled, the device will stream full sensor resolution images (JPEG compressed).
 * @details Use slamtec_aurora_sdk_dataprovider_peek_camera_fullres_image() to retrieve the images.
 * @ingroup Controller_Operations Controller Operations
 *
 * @param handle - the session handle
 * @param enable - non-zero to enable, zero to disable
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_set_fullres_image_subscription(slamtec_aurora_sdk_session_handle_t handle, int enable);

/**
 * @brief Set the enhanced imaging subscription
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param type - the type of the enhanced imaging, refer to slamtec_aurora_sdk_enhanced_image_type_t for more details
 * @param enable - non-zero to enable, zero to disable
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_set_enhanced_imaging_subscription(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_enhanced_image_type_t type, int enable);


/**
 * @brief Check if the enhanced imaging is subscribed
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param type - the type of the enhanced imaging, refer to slamtec_aurora_sdk_enhanced_image_type_t for more details
 * @return non-zero means subscribed
 */
int AURORA_SDK_API slamtec_aurora_sdk_controller_is_enhanced_imaging_subscribed(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_enhanced_image_type_t type);


/**
 * @brief Set the semantic segmentation alternative model
 * @details Ask the remote device to use the alternative model for semantic segmentation.
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param enable - non-zero to enable, zero to disable
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_require_semantic_segmentation_alternative_model(slamtec_aurora_sdk_session_handle_t handle, int enable, uint64_t timeout_ms);

/**
 * @brief Switch the stereo-depth high-accuracy ("precision") mode on the remote device
 * @details Only takes effect when the device model supports it (see support_precision_mode in
 *          slamtec_aurora_sdk_depthcam_config_info_t).
 * @param handle - the session handle
 * @param enable - non-zero to enable the high-accuracy mode, zero for the standard mode
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_set_stereo_depth_precision_mode(slamtec_aurora_sdk_session_handle_t handle, int enable, uint64_t timeout_ms);

/**
 * @brief Set the stereo-depth confidence threshold on the remote device
 * @details The device's stereo model masks disparity to 0 wherever the per-pixel confidence is
 *          below this value. 1 masks only the pixels the model itself rejects, which is the
 *          historical behaviour; 0 disables masking entirely; higher values keep only confident
 *          matches. Takes effect on the next frame.
 * @details Only available when the device model supports it (see support_confidence_map in
 *          slamtec_aurora_sdk_depthcam_config_info_t); otherwise the call fails.
 * @param handle - the session handle
 * @param threshold - the confidence threshold, 0..255
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_set_stereo_depth_confidence_threshold(slamtec_aurora_sdk_session_handle_t handle, int threshold, uint64_t timeout_ms);


/**
 * @brief Require the remote Device to reset the map, a.k.a. clear all the map data and restart the mapping process
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_require_map_reset(slamtec_aurora_sdk_session_handle_t handle, uint64_t timeout_ms);

/**
 * @brief Require the remote Device to enter the pure localization mode, the map data will not be updated
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_require_pure_localization_mode(slamtec_aurora_sdk_session_handle_t handle, uint64_t timeout_ms);


/**
 * @brief Require the remote Device to enter the mapping mode
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_require_mapping_mode(slamtec_aurora_sdk_session_handle_t handle, uint64_t timeout_ms);

/**
 * @brief Require the remote Device to enter the relocalization mode
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_require_relocalization(slamtec_aurora_sdk_session_handle_t handle, uint64_t timeout_ms);


/**
 * @brief Require the remote Device to cancel the relocalization process
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_cancel_relocalization(slamtec_aurora_sdk_session_handle_t handle, uint64_t timeout_ms);


/**
 * @brief Require the remote Device to perform local relocalization within a specified area
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param center_pose - the center pose for the search area in SE3 format
 * @param search_radius - the search radius in meters
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_require_local_relocalization(slamtec_aurora_sdk_session_handle_t handle, const slamtec_aurora_sdk_pose_se3_t* center_pose, float search_radius, uint64_t timeout_ms);

/**
 * @brief Require the remote Device to perform local map merge within a specified area
 * @ingroup Controller_Operations Controller Operations
 *
 * @param handle - the session handle
 * @param center_pose - the center pose for the search area in SE3 format  
 * @param search_radius - the search radius in meters
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
// NOTE: the device-local default-map load (require_local_map_load) is no longer part of the
// public surface - it is on its way out. Load a map through a storage session started with
// slamtec_aurora_sdk_mapmanager_start_storage_session_ex, which also carries the session
// options (freeze during loading, startup pose).

slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_require_local_map_merge(slamtec_aurora_sdk_session_handle_t handle, const slamtec_aurora_sdk_pose_se3_t* center_pose, float search_radius, uint64_t timeout_ms);

/**
 * @brief Require the remote Device to perform force pose with a pose hint
 * @ingroup Controller_Operations Controller Operations
 * @details A force pose is a resume carrying the force-pose recovery: the pose is asserted, then
 *          verified against the frames that follow. If it does not hold up, the device falls
 *          through to relocalization and, failing that, reports tracking lost.
 *
 * @param handle - the session handle
 * @param request - the force pose request; zero the structure, then set at least the pose
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_require_force_pose(
    slamtec_aurora_sdk_session_handle_t handle,
    const slamtec_aurora_sdk_force_pose_request_t* request,
    uint64_t timeout_ms);

/**
 * @brief Get the full on-demand tracking status
 * @ingroup Controller_Operations Controller Operations
 * @details One query returns the tracking state, the working state (which reports paused
 *          while localization is frozen or a map load is in progress), the pose recovery
 *          (force pose) progress and the current map id. Unlike the per-frame tracking info
 *          stream this stays available while the device is paused, since no frames flow then.
 * @param handle - the session handle
 * @param status_out - the tracking status snapshot will be stored in this pointer
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_get_tracking_status(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_tracking_status_desc_t* status_out, uint64_t timeout_ms);

/**
 * @brief Request the remote Device to toggle freeze localization/mapping processing
 * @ingroup Controller_Operations Controller Operations
 * @details Resuming through this call uses SLAMTEC_AURORA_SDK_RESUME_RECOVERY_LAST_POSE: it
 *          resumes at the last pose and seeds nothing. If the device moved while paused,
 *          expect tracking lost followed by relocalization. Use
 *          slamtec_aurora_sdk_controller_resume_localization() to choose another recovery.
 *
 * @param handle - the session handle
 * @param freeze - non-zero to freeze, zero to resume
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_request_freeze_localization(
    slamtec_aurora_sdk_session_handle_t handle,
    int freeze,
    uint64_t timeout_ms);

/**
 * @brief Resume (unfreeze) localization, choosing how the pose is re-established
 * @ingroup Controller_Operations Controller Operations
 * @details The general form of the resume request. See slamtec_aurora_sdk_resume_recovery_t for
 *          what each option does. A pose is required for
 *          SLAMTEC_AURORA_SDK_RESUME_RECOVERY_FORCE_POSE (where it is asserted) and optional for
 *          SLAMTEC_AURORA_SDK_RESUME_RECOVERY_RELOCALIZE (where it only narrows the first search
 *          stage); it is ignored for SLAMTEC_AURORA_SDK_RESUME_RECOVERY_LAST_POSE.
 * @param handle - the session handle
 * @param options - the resume options; zero the structure, then set the recovery and, when the
 *                  recovery needs one, the pose together with the HAS_POSE flag
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_resume_localization(
    slamtec_aurora_sdk_session_handle_t handle,
    const slamtec_aurora_sdk_resume_options_t* options,
    uint64_t timeout_ms);

/**
 * @brief Resume (unfreeze) localization with an explicit recovery pose
 * @ingroup Controller_Operations Controller Operations
 * @details Leaves the freeze-localization state like requesting freeze=0, but supplies the pose
 *          (base in world, Twb) the tracker should recover at, overriding the auto-saved
 *          pre-freeze pose. Use after loading a different map while frozen, when the saved pose
 *          would be meaningless. On firmware without this extension the pose is ignored and the
 *          resume behaves like a plain unfreeze.
 *
 *          Shorthand for slamtec_aurora_sdk_controller_resume_localization() with
 *          SLAMTEC_AURORA_SDK_RESUME_RECOVERY_FORCE_POSE. Note the pose is asserted, not
 *          verified: if it is wrong the device reports tracking lost at it and then
 *          relocalizes.
 * @param handle - the session handle
 * @param resume_pose_twb - the recovery pose (base to world); must not be NULL
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_resume_localization_with_pose(
    slamtec_aurora_sdk_session_handle_t handle,
    const slamtec_aurora_sdk_pose_se3_t* resume_pose_twb,
    uint64_t timeout_ms);


/**
 * @brief Get the last relocalization status
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param status_out - the relocalization status will be stored in this pointer
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_get_last_relocalization_status(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_device_relocalization_status_t* status_out, uint64_t timeout_ms);

/**
 * @brief Require the remote Device to enable/disable the loop closure
 * @ingroup Controller_Operations Controller Operations
 *
 * @param enable - 1 to enable the loop closure, 0 to disable
 * @param handle - the session handle
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_set_loop_closure(slamtec_aurora_sdk_session_handle_t handle, int enable, uint64_t timeout_ms);


/**
 * @brief Force the remote Device to perform a global optimization of the map
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param timeout_ms - the timeout in milliseconds
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_force_map_global_optimization(slamtec_aurora_sdk_session_handle_t handle, uint64_t timeout_ms);


/**

 * @brief Send a custom command to the remote Device
 * @ingroup Controller_Operations Controller Operations
 * 
 * @param handle - the session handle
 * @param timeout_ms - the timeout in milliseconds
 * @param cmd - the command to be sent
 * @param data - the data buffer contains the command payload to be sent
 * @param data_size - the size of the data buffer
 * @param response - the response buffer to store the response data
 * @param response_buffer_size - the size of the response buffer
 * @param response_retrieved_size - the size of the response data retrieved
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_send_custom_command(slamtec_aurora_sdk_session_handle_t handle, uint64_t timeout_ms, uint64_t cmd, const void* data, size_t data_size, void* response, size_t response_buffer_size, size_t * response_retrieved_size);



/**
 * @brief Check if the device connection is alive
 * @ingroup Controller_Operations Controller Operations
 *
 * @param handle - the session handle
 * @return non-zero means alive
 */
int AURORA_SDK_API slamtec_aurora_sdk_controller_is_device_connection_alive(slamtec_aurora_sdk_session_handle_t handle);


/**
 * @brief Get system configuration from the remote device
 * @ingroup Controller_Operations Controller Operations
 *
 * @param handle - the session handle
 * @param filter_type - the filter type to get configuration for (e.g., "recorder.dashcam")
 * @param config_data - the config data handle to populate (must be created by caller using slamtec_aurora_sdk_config_data_create)
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_get_system_config(slamtec_aurora_sdk_session_handle_t handle, const char* filter_type, slamtec_aurora_sdk_config_data_t config_data, uint64_t timeout_ms);

/**
 * @brief Set system configuration on the remote device
 * @ingroup Controller_Operations Controller Operations
 *
 * @param handle - the session handle
 * @param filter_type - the filter type to set configuration for (e.g., "recorder.dashcam")
 * @param key - the key for merging config, use "@overwrite" to overwrite the entire config
 * @param config_data - the config data handle containing the configuration to set
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_set_system_config(slamtec_aurora_sdk_session_handle_t handle, const char* filter_type, const char* key, slamtec_aurora_sdk_config_data_t config_data, uint64_t timeout_ms);


/**
 * @defgroup SystemManagement_Operations System Management Operations
 * @brief Functions for managing the remote device system
 */

/**
 * @brief Request the remote device to perform a power operation (reboot or shutdown)
 * @ingroup SystemManagement_Operations System Management Operations
 * @details Sends a power management command to the remote device.
 * @details The connection will be lost after the operation is initiated.
 *
 * @param handle - the session handle
 * @param operation - the power operation to perform (reboot or shutdown), see slamtec_aurora_sdk_power_operation_t
 * @param timeout_ms - the timeout in milliseconds
 * @param reserved - reserved parameter for future use, pass NULL
 * @param reserved_size - reserved parameter for future use, pass 0
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_controller_request_power_operation(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_power_operation_t operation, uint64_t timeout_ms, const void* reserved, size_t reserved_size);


// map manager operations
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Start a map storage session
 * @details Ask the remote Device to start a map storage session.
 * @details If there is already an active map storage session, the new request will be rejected.
 * @details NOTICE: the SDK will enter low rate mode during the working session to reduce the data traffic
 * @details the low rate mode will be automatically disabled after the map streaming operation is done
 * @ingroup Map_Management Map Management
 * 
 * @param handle - the session handle
 * @param map_file_name - the name of the map file to be stored or to be loaded
 * @param session_type - the type of the map storage session, e.g. Load or Store.\n Refer to slamtec_aurora_sdk_mapstorage_session_type_t for more details
 * @param callback - the callback function to be called when the map storage session is completed. The operation result will be passed to the callback function
 * @param user_data - the user data to be passed to the callback function
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_mapmanager_start_storage_session(slamtec_aurora_sdk_session_handle_t handle, const char* map_file_name, slamtec_aurora_sdk_mapstorage_session_type_t session_type, slamtec_aurora_sdk_mapstorage_session_result_callback_t  callback, void * user_data);

/**
 * @brief Start a map storage session with per-session options
 * @details Same as slamtec_aurora_sdk_mapmanager_start_storage_session, plus options for
 * @details UPLOAD (device map load) sessions: freeze localization during the load and/or a
 * @details recovery pose applied after a successful load. On firmware without the
 * @details map_load_session_options feature the options are silently ignored.
 * @ingroup Map_Management Map Management
 *
 * @param handle - the session handle
 * @param map_file_name - the name of the map file to be stored or to be loaded
 * @param session_type - the type of the map storage session, e.g. Load or Store
 * @param options - optional session options; NULL behaves like the plain variant
 * @param callback - the callback function to be called when the map storage session is completed
 * @param user_data - the user data to be passed to the callback function
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_mapmanager_start_storage_session_ex(slamtec_aurora_sdk_session_handle_t handle, const char* map_file_name, slamtec_aurora_sdk_mapstorage_session_type_t session_type, const slamtec_aurora_sdk_mapstorage_session_options_t* options, slamtec_aurora_sdk_mapstorage_session_result_callback_t  callback, void * user_data);


/**
 * @brief Abort the current map storage session
 * @details Caller can use this function to abort the current map storage session.
 * @details If a map storage session is not created by the current SDK instance, the request will be rejected.
 * @ingroup Map_Management Map Management
 * 
 * @param handle - the session handle
 */
void AURORA_SDK_API slamtec_aurora_sdk_mapmanager_abort_session(slamtec_aurora_sdk_session_handle_t handle);


/**
 * @brief Check if the map storage session is in progress
 * @details Caller can use this function to check if the map storage session is still in progress. 
 * @ingroup Map_Management Map Management
 * 
 * @param handle - the session handle
 * @return non-zero means active
 */
int AURORA_SDK_API slamtec_aurora_sdk_mapmanager_is_storage_session_active(slamtec_aurora_sdk_session_handle_t handle);



/**
 * @brief Query the progress of the current map storage session
 * @details Caller can use this function to query the progress of the map saving or loading operation from the remote Device.
 * @ingroup Map_Management Map Management
 * 
 * @param handle - the session handle
 * @param progress_out - the progress will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_mapmanager_query_storage_status(slamtec_aurora_sdk_session_handle_t handle,  slamtec_aurora_sdk_mapstorage_session_status_t* progress_out);




// dataprovider operations
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Get the camera calibration
 * @details Caller can use this function to get the camera calibration.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param calibration_out - the camera calibration will be stored in this pointer
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_camera_calibration(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_camera_calibration_t* calibration_out);

/**
 * @brief Get the stereo depth calibration
 * @details Caller can use this function to get the stereo depth calibration (R1/P1/Q, disparity size, max disparity).
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param calibration_out - the stereo depth calibration will be stored in this pointer
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_stereo_depth_calibration(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_stereo_depth_calib_t* calibration_out);

/**
 * @brief Get the transform calibration
 * @details Caller can use this function to get the transform calibration.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_transform_calibration(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_transform_calibration_t* calibration_out);


/**
 * @brief Get the current pose (base to world) in SE3 format
 * @details Caller can use this function to get the current pose in SE3 format.
 * @details The pose data retrieved is the cached data from previous fetched by the background data sync thread.
 * @details The pose data may be outdated. If caller needs the latest pose data, it should using the SDK listener to get the pose update event.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param pose_out - the pose will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_current_pose_se3(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_pose_se3_t* pose_out);

/**
 * @brief Get the current pose (base to world) in Euler angles (Roll-Pitch-Yaw  RPY order) format
 * @details Caller can use this function to get the current pose in Euler angles format.
 * @details The pose data retrieved is the cached data from previous fetched by the background data sync thread.
 * @details The pose data may be outdated. If caller needs the latest pose data, it should using the SDK listener to get the pose update event.
 * @details WARNING: gimbal lock may happen, please use the SE3 pose if possible.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param pose_out - the pose will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_current_pose(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_pose_t* pose_out);



/**
 * @brief Get the current pose (base to world) in SE3 format with timestamp
 * @details Caller can use this function to get the current pose in SE3 format.
 * @details The pose data retrieved is the cached data from previous fetched by the background data sync thread.
 * @details The pose data may be outdated. If caller needs the latest pose data, it should using the SDK listener to get the pose update event.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param pose_out - the pose will be stored in this pointer
 * @param timestamp_ns - the timestamp will be stored in this pointer, if set to NULL, the function will not return the timestamp
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_current_pose_se3_with_timestamp(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_pose_se3_t* pose_out, uint64_t* timestamp_ns);

/**
 * @brief Get the current pose (base to world) in Euler angles (Roll-Pitch-Yaw  RPY order) format with timestamp
 * @details Caller can use this function to get the current pose in Euler angles format.
 * @details The pose data retrieved is the cached data from previous fetched by the background data sync thread.
 * @details The pose data may be outdated. If caller needs the latest pose data, it should using the SDK listener to get the pose update event.
 * @details WARNING: gimbal lock may happen, please use the SE3 pose if possible.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param pose_out - the pose will be stored in this pointer
 * @param timestamp_ns - the timestamp will be stored in this pointer, if set to NULL, the function will not return the timestamp
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_current_pose_with_timestamp(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_pose_t* pose_out, uint64_t* timestamp_ns);


/**
 * @brief Peek the history pose
 * @details Caller can use this function to peek the history pose.
 * @details The caller should check the return code to see if the pose is available.
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param pose_out - the pose will be stored in this pointer
 * @param timestamp_ns - the timestamp in nanoseconds, if set to 0, the function will return the latest pose
 * @param allow_interpolation - if true, the function will return the interpolated pose, otherwise the function will return the exact pose at the timestamp if available
 * @param max_time_diff_ns - the maximum time difference in nanoseconds, if the timestamp is too old, the function will return the error code SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_peek_history_pose(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_pose_se3_t* pose_out, uint64_t timestamp_ns, int allow_interpolation, uint64_t max_time_diff_ns);

/**
 * @brief Get the recent pose covariance
 * @details Caller can use this function to get the recent pose covariance data.
 * @details The pose covariance data retrieved is the cached data from the tracking frame info.
 * @details If the covariance data is not available for more than 10 seconds, the function will return SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY.
 * @details For devices with legacy firmware, the covariance data may always be invalid.
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param covariance_out - the covariance data will be stored in this pointer
 * @param timestamp_ns_out - the timestamp of the covariance data will be stored in this pointer, can be NULL if not needed
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_recent_pose_covariance(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_pose_covariance_t* covariance_out, uint64_t* timestamp_ns_out);


/**
 * @brief Start pose augmentation
 * @details Start the pose augmentation feature to increase pose output frequency using IMU data.
 * @details This function starts a background thread that performs IMU pre-integration to generate higher frequency pose outputs.
 * @details The pose augmentation results will be delivered through the on_pose_augmentation_result callback if registered.
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param mode - the pose augmentation mode (VISUAL_ONLY or IMU_VISION_MIXED)
 * @param config - the pose augmentation configuration
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_start_pose_augmentation(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_pose_augmentation_mode_t mode, const slamtec_aurora_sdk_pose_augmentation_config_t* config);

/**
 * @brief Stop pose augmentation
 * @details Stop the pose augmentation feature and terminate the background thread.
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_stop_pose_augmentation(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Get the current pose augmentation mode
 * @details Query the current pose augmentation mode.
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param mode_out - the current mode will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_pose_augmentation_mode(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_pose_augmentation_mode_t* mode_out);

/**
 * @brief Get the current pose augmentation configuration
 * @details Query the current pose augmentation configuration.
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param config_out - the current configuration will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_pose_augmentation_config(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_pose_augmentation_config_t* config_out);

/**
 * @brief Get the augmented pose
 * @details Get the current augmented pose based on the pose augmentation mode.
 * @details In VISUAL_ONLY mode, this returns the same as get_current_pose_se3.
 * @details In IMU_VISION_MIXED mode, this returns the IMU-augmented pose at higher frequency.
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param pose_out - the augmented pose will be stored in this pointer
 * @param timestamp_ns - the timestamp will be stored in this pointer, can be NULL if not needed
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_augmented_pose(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_pose_se3_t* pose_out, uint64_t* timestamp_ns);

/**
 * @brief Set the pose update policy
 * @details Control when pose data is updated. In ON_TRACK_ONLY mode, poses during tracking recovery
 * @details in localization mode are filtered out.
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param policy - the pose update policy to set
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_set_pose_update_policy(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_pose_update_policy_t policy);

/**
 * @brief Get the current pose update policy
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param policy_out - the current policy will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_pose_update_policy(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_pose_update_policy_t* policy_out);


/**
 * @brief Get the current mapping flags
 * @details Caller can use this function to get the current SLAM working flags, e.g. whether Loop Closure is disabled or not
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param flags_out - the flags will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_mapping_flags(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_mapping_flag_t * flags_out);

/**
 * @brief Get the last device status
 * @details Caller can use this function to get the last device status.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param status_out - the status will be stored in this pointer
 * @param timestamp_ns_out - the timestamp will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_last_device_status(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_device_status_t* status_out, uint64_t * timestamp_ns_out);


/**
 * @brief Get the last device basic info
 * @details Caller can use this function to get the last device basic info.
 * @details The SDK keeps fetching the device basic info from the remote device periodically and caches the data.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param info_out - the info will be stored in this pointer
 * @param timestamp_ns_out - the data timestamp will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_last_device_basic_info(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_device_basic_info_t* info_out, uint64_t * timestamp_ns_out);


/**
* @brief Get the relocalization status
* @details Caller can use this function to get the relocalization status.
* @ingroup DataProvider_Operations Data Provider Operations
* 
* @param handle - the session handle
* @param status_out - the status will be stored in this pointer
* @param timestamp_ns_out - the timestamp will be stored in this pointer
* @return the error code
*/  
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_relocalization_status(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_relocalization_status_type_t * status_out, uint64_t * timestamp_ns_out);


/**
 * @brief Peek the tracking data
 * @details Caller can use this function to peek the latest tracking data.
 * @details The tracking data is the cached data from previous fetched by the background data sync thread.
 * @details The tracking data may be outdated. If caller needs the latest tracking data, it should using the SDK listener to get the tracking update event.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param tracking_data_out - the tracking data will be stored in this pointer
 * @param provided_buffer_info - the buffer information
 * @return the error code, SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY will be returned if there is no tracking data available
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_peek_tracking_data(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_tracking_info_t* tracking_data_out, const slamtec_aurora_sdk_tracking_data_buffer_t* provided_buffer_info);




/**
 * @brief Peek the camera preview image
 * @details Caller can use this function to peek the camera preview image.
 * @details The caller should provide a buffer to hold the image data.
 * @details The caller should also provide a buffer to hold the image data.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param timestamp_ns - the timestamp in nanoseconds, if set to 0, the function will return the latest image
 * @param desc_out - the description of the image
 * @param provided_buffer_info - the buffer information
 * @param allow_nearest_frame - if true, the function will return the nearest frame if the requested frame is not available
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_peek_camera_preview_image(slamtec_aurora_sdk_session_handle_t handle, uint64_t timestamp_ns, slamtec_aurora_sdk_stereo_image_pair_desc_t* desc_out, const slamtec_aurora_sdk_stereo_image_pair_buffer_t* provided_buffer_info, int allow_nearest_frame);

/**
 * @brief Peek the full resolution camera image
 * @details Caller can use this function to peek the full resolution camera image.
 * @details The full resolution image is the raw sensor resolution image, compressed with JPEG.
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param timestamp_ns - the timestamp in nanoseconds, if set to 0, the function will return the latest image
 * @param desc_out - the description of the image
 * @param provided_buffer_info - the buffer information
 * @param allow_nearest_frame - if true, the function will return the nearest frame if the requested frame is not available
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_peek_camera_fullres_image(slamtec_aurora_sdk_session_handle_t handle, uint64_t timestamp_ns, slamtec_aurora_sdk_stereo_image_pair_desc_t* desc_out, const slamtec_aurora_sdk_stereo_image_pair_buffer_t* provided_buffer_info, int allow_nearest_frame);

/**
 * @brief Transform keypoints from the standard/preview image space to the full-resolution image space
 * @details Use this to overlay tracking keypoints (which are reported in the standard/preview image
 *          space) onto the full-resolution camera image. The transform uses the device's internal
 *          high-res mapping; the mapping parameters themselves are not exposed.
 * @details Returns SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY if the connected device has no valid
 *          high-resolution mapping (e.g. it does not support high-resolution image output).
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param preview_keypoints - input keypoints in standard/preview image coordinates
 * @param fullres_keypoints_out - output buffer (at least keypoint_count entries) for the mapped keypoints; the flags field is preserved
 * @param keypoint_count - the number of keypoints
 * @param fullres_image_width - width of the full-resolution image (used by the scale-safeguard path)
 * @param fullres_image_height - height of the full-resolution image (used by the scale-safeguard path)
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_transform_keypoints_to_fullres(slamtec_aurora_sdk_session_handle_t handle, const slamtec_aurora_sdk_keypoint_t* preview_keypoints, slamtec_aurora_sdk_keypoint_t* fullres_keypoints_out, size_t keypoint_count, uint32_t fullres_image_width, uint32_t fullres_image_height);

/**
 * @brief Get the high-resolution <-> standard image transform parameters
 * @details highres = standard*scale + offset ;  standard = (highres - offset)/scale. Describes the
 *          geometric relation between the standard/preview image and the full-resolution image.
 *          Returns SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY if the connected device has no valid mapping.
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param transform_out - receives the transform parameters
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_highres_transform(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_highres_transform_t* transform_out);

/**
 * @brief Scale a full-resolution camera image down to the standard/preview-resolution image
 * @details Produces the standard/preview-sized image from a full-resolution image using the device's
 *          high-resolution mapping (crop + resize). Call once with dst_buffer == NULL to obtain the
 *          output description (dst_desc_out), then again with a buffer of dst_desc_out->data_size bytes.
 *          Returns SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY if the device has no valid mapping.
 * @ingroup DataProvider_Operations Data Provider Operations
 *
 * @param handle - the session handle
 * @param src_desc - description of the source full-resolution image
 * @param src_data - the source full-resolution image data
 * @param dst_desc_out - receives the description of the produced standard-resolution image
 * @param dst_buffer - caller-provided output buffer, or NULL to query the output description only
 * @param dst_buffer_size - size of dst_buffer in bytes
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_scale_fullres_image_to_standard(slamtec_aurora_sdk_session_handle_t handle, const slamtec_aurora_sdk_image_desc_t* src_desc, const void* src_data, slamtec_aurora_sdk_image_desc_t* dst_desc_out, void* dst_buffer, size_t dst_buffer_size);

/**
 * @brief Peek the most recent single layer LiDAR scan data and its pose
 * @details The most recent LIDAR scan data that its pose can be estimated by the tracking pose.
 * @details As the scan pose is calculated based on the tracking pose, the scan data may not always be the latest one. If the latest scan data is needed, caller should set forceLatest to true.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param header_out - the header will be stored in this pointer
 * @param scan_points_out - the scan points will be stored in this pointer. Set to NULL if not interested in the scan points.
 * @param buffer_size - the buffer sizes, set to 0 if not interested in the scan points.
 * @param scanpose - the scan pose will be stored in this pointer, set to NULL if not interested in the scan pose.
 * @param forceLatest - if true, the function will return the latest scan data and its pose
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_peek_recent_lidar_scan_singlelayer(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_lidar_singlelayer_scandata_info_t* header_out, slamtec_aurora_sdk_lidar_scan_point_t* scan_points_out, size_t buffer_count, slamtec_aurora_sdk_pose_se3_t * scanpose, int forceLatest);

/**
 * @brief Peek the IMU data
 * @details Caller can use this function to peek the latest cached IMU data.
 * @details The IMU data is the cached data from previous fetched by the background data sync thread.
 * @details The IMU data may be outdated. If caller needs the latest IMU data, it should using the SDK listener to get the IMU update event.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param imu_data_out - the IMU data will be stored in this pointer
 * @param buffer_count - the buffer count
 * @param actual_count_out - the actual count of the IMU data
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_peek_imu_data(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_imu_data_t* imu_data_out, size_t buffer_count, size_t* actual_count_out);

/**
 * @brief Get the IMU info
 * @details Caller can use this function to get the IMU info.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param info_out - the IMU info will be stored in this pointer
 * @return the error code
 */

slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_imu_info(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_imu_info_t * info_out);


/**
 * @brief Get the global mapping info
 * @details Caller can use this function to get the global mapping info.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param desc_out - the global mapping info will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_global_mapping_info(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_global_map_desc_t* desc_out);

/**
 * @brief Get all map info
 * @details Caller can use this function to get all map description info.
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param desc_buffer - the buffer to store the map info
 * @param buffer_count - the buffer count
 * @param actual_count_out - the actual count of the map info
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_get_all_map_info(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_map_desc_t* desc_buffer, size_t buffer_count, size_t* actual_count_out);



/**
 * @brief Access the map data like keyframe and map points data
 * @details Caller can use this function to access the map data like keyframe and map points data.
 * @details A visitor object contains data callback listeners must be provided
 * @details those callbacks set to NULL will be ignored
 * @details the SDK will enter stall state during the data accessing,
 * @details i.e. the background data sync will  paused
 * @details if all map data should be accessed, simply pass NULL to the map_ids
 * @ingroup DataProvider_Operations Data Provider Operations
 * 
 * @param handle - the session handle
 * @param visitor - the visitor object contains data callback listeners
 * @param map_ids - the map ids to be accessed
 * @param map_count - the map count
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_access_map_data(slamtec_aurora_sdk_session_handle_t handle, const slamtec_aurora_sdk_map_data_visitor_t* visitor, uint32_t* map_ids, size_t map_count);




// LIDAR 2D Map operations
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Get the supported grid resolution range of the LIDAR 2D map
 * @details Caller can use this function to get the supported grid resolution range.  The resolution is the size of the grid cell in meters. 
 * @details The map resultion can be specified in the generation options. If the resolution is not in the supported range, the map will not be generated.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param handle - the session handle
 * @param min_resolution - the minimum resolution will be stored in this pointer
 * @param max_resolution - the maximum resolution will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_get_supported_grid_resultion_range(slamtec_aurora_sdk_session_handle_t handle, float* min_resolution, float* max_resolution);

/**
 * @brief Get the supported maximum grid cell count of the LIDAR 2D map
 * @details Caller can use this function to get the supported maximum grid cell count. Each cell is stored as a byte. 
 * @details For example, for a map with 100 meters width and 100 meters height, if the resolution is 0.1 meter, the maximum cell count will be (100/0.1) * (100/0.1) =  1,000,000 .
 * @details If the cell count is larger than the supported maximum, the map will not be generated.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param handle - the session handle
 * @param max_cell_count - the maximum cell count will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_get_supported_max_grid_cell_count(slamtec_aurora_sdk_session_handle_t handle, size_t* max_cell_count);

/**
 * @brief Require the LIDAR 2D preview map to be redrawn
 * @details Caller can use this function to require the LIDAR 2D preview map to be redrawn.
 * @details The preview map is the map that been generated on the fly during the mapping process by the background thread.
 * @details It is very useful for the caller to visualize the map in real time.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param handle - the session handle
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_previewmap_require_redraw(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Start the background map generation for the LIDAR 2D preview map
 * @details Caller can use this function to start the background map generation for the LIDAR 2D preview map. Otherwise, the preview map will not be updated.
 * @details The preview map is the map that been generated on the fly during the mapping process by the background thread.
 * @details It is very useful for the caller to visualize the map in real time.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param handle - the session handle
 * @param build_options - the generation options
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_previewmap_start_background_update(slamtec_aurora_sdk_session_handle_t handle, const slamtec_aurora_sdk_2d_gridmap_generation_options_t * build_options);

/**
 * @brief Stop the background map generation for the LIDAR 2D preview map
 * @details Caller can use this function to stop the background map generation for the LIDAR 2D preview map.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param handle - the session handle
 */
void AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_previewmap_stop_background_update(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Check if the background map generation for the LIDAR 2D preview map is running
 * @details Caller can use this function to check if the background map generation for the LIDAR 2D preview map is running.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param handle - the session handle
 * @return non-zero means running
 */
int AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_previewmap_is_background_updating(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Get the dirty rect of the LIDAR 2D preview map and reset the dirty rect
 * @details Caller can use this function to get the dirty rect of the LIDAR 2D preview map and reset the dirty rect.
 * @details The dirty rect is the area that has been updated by the background map generation thread.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param handle - the session handle
 * @param dirty_rect_out - the dirty rect will be stored in this pointer
 * @param map_big_change - the map big change flag will be stored in this pointer. If there is a big change, the map will be redrawn and this flag will be set to true. It commonly happens when there is a loop closure or a new map has been loaded.
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_previewmap_get_and_reset_update_dirty_rect(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_rect_t* dirty_rect_out, int * map_big_change);
/*
 * @brief Get the generation options of the LIDAR 2D preview map
 * @details Caller can use this function to get the current generation options of the LIDAR 2D preview map.
 * @details If the auto floor detection is enabled, caller can use this function to get the current height range used to generate the preview map.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param handle - the session handle
 * @param options_out - the generation options will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_previewmap_get_generation_options(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_2d_gridmap_generation_options_t* options_out);

/**
 * @brief Set the auto floor detection for the LIDAR 2D preview map
 * @details Caller can use this function to set the auto floor detection for the LIDAR 2D preview map.
 * @details If the auto floor detection is enabled, the detector will update the height range used to generate the preview map.
 * @details The height range is based on the current floor description.
 * @details Auto floor detection is useful for multiple floor scenarios. 
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param handle - the session handle
 * @param enable - if true, the auto floor detection will be enabled
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_previewmap_set_auto_floor_detection(slamtec_aurora_sdk_session_handle_t handle, int enable);

/**
 * @brief Check if the auto floor detection is enabled for the LIDAR 2D preview map
 * @details Caller can use this function to check if the auto floor detection is enabled for the LIDAR 2D preview map.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param handle - the session handle
 * @return non-zero means enabled
 */
int AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_previewmap_is_auto_floor_detection(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Get the handle of the LIDAR 2D preview map
 * @details Caller can use this function to get the handle of the LIDAR 2D preview map.
 * @details The handle can be used to access the preview map data.
 * @details The handle cannot be released by the caller.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param handle - the session handle
 * @return the handle of the LIDAR 2D preview map
 */
const slamtec_aurora_sdk_occupancy_grid_2d_handle_t AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_previewmap_get_gridmap_handle(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Generate the full map on demand
 * @details Caller can use this function to generate the full map on demand and return the handle of the generated map.
 * @details The caller thread will be blocked until the map is generated or the timeout occurs.
 * @details The caller should release the map handle by calling slamtec_aurora_sdk_lidar2dmap_gridmap_release when the map is no longer needed.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param handle - the session handle
 * @param generated_gridmap_handle_out - the handle of the generated full map will be stored in this pointer
 * @param build_options - the generation options
 * @param wait_for_data_sync - if non-zero, the function will wait for the map data to be synced before generating the map
 * @param timeout_ms - the timeout in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_generate_fullmap(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_occupancy_grid_2d_handle_t* generated_gridmap_handle_out, const slamtec_aurora_sdk_2d_gridmap_generation_options_t* build_options, int wait_for_data_sync, uint64_t timeout_ms);

/**
 * @brief Release the LIDAR 2D map
 * @details Caller can use this function to release a generated LIDAR 2D map object.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param gridmap_handle - the handle of the LIDAR 2D map
 */
void AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_gridmap_release(slamtec_aurora_sdk_occupancy_grid_2d_handle_t gridmap_handle);

/**
 * @brief Get the resolution of the LIDAR 2D map
 * @details Caller can use this function to get the resolution of a LIDAR 2D map object .
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param gridmap_handle - the handle of the LIDAR 2D map
 * @param resolution_out - the resolution will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_gridmap_get_resolution(const slamtec_aurora_sdk_occupancy_grid_2d_handle_t gridmap_handle, float* resolution_out);

/**
 * @brief Get the current dimension of the LIDAR 2D map
 * @details Caller can use this function to get the current dimension of a LIDAR 2D map object.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param gridmap_handle - the handle of the LIDAR 2D map
 * @param dimension_out - the dimension will be stored in this pointer. The dimension is in logical size unit, i.e. in meters.
 * @param get_max_capcity - if non-zero, the function will return the maximum capacity of the map instead of the current dimension.
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_gridmap_get_dimension(const slamtec_aurora_sdk_occupancy_grid_2d_handle_t gridmap_handle, slamtec_aurora_sdk_2dmap_dimension_t* dimension_out, int get_max_capcity);


/**
 * @brief Read the cell data of the LIDAR 2D map
 * @details Caller can use this function to read the cell data of a LIDAR 2D map object.
 * @details The caller is required to provide a buffer to store the cell data.
 * @details The buffer size must be at least as large as the number of cells in the rect otherwise the function will return SLAMTEC_AURORA_SDK_ERRORCODE_INVALID_ARGUMENT.
 * @details There is an exception that if either the cell_buffer is set to NULL or the cell_buffer_size is set to 0, the function will return SLAMTEC_AURORA_SDK_ERRORCODE_OK and the info_out will be filled with the fetch info.
 * @details In order to get the number of cells in the rect, caller can use the info_out->cell_width and info_out->cell_height fields to calculate the number of cells.
 * @details The retrieved map data may have different origin point (x,y) compared to the one specified in the fetch_rect. The caller can use the info_out to check the real point value.
 * @ingroup LIDAR2DMap_Operations LIDAR 2D Map Operations
 * 
 * @param gridmap_handle - the handle of the LIDAR 2D map
 * @param fetch_rect - the rect in logic uints to be fetched
 * @param info_out - the fetch info will be stored in this pointer
 * @param cell_buffer - the buffer to store the cell data
 * @param cell_buffer_size - the buffer size
 * @param l2p_mapping - if non-zero, the function will perform log-odd to linear (0-255) mapping to each cell value. For visualization purpose, this is very useful.
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_lidar2dmap_gridmap_read_cell_data(const slamtec_aurora_sdk_occupancy_grid_2d_handle_t gridmap_handle, const slamtec_aurora_sdk_rect_t* fetch_rect, slamtec_aurora_sdk_2d_gridmap_fetch_info_t* info_out, uint8_t* cell_buffer, size_t cell_buffer_size, int l2p_mapping);


// Auto Floor Detection operations
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Get the floor detection description of the current floor detected
 * @details Caller can use this function to get the current floor detection information, e.g. the typical height of the floor and the height range of the floor.
 * @ingroup AutoFloorDetection_Operations Auto Floor Detection Operations
 * 
 * @param handle - the session handle
 * @param desc_out - the floor detection description will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_autofloordetection_get_current_detection_desc(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_floor_detection_desc_t* desc_out);



/**
 * @brief Get the floor detection descriptions of all floors detected
 * @details Caller can use this function to get the floor detection information of all floors detected.
 * @ingroup AutoFloorDetection_Operations Auto Floor Detection Operations
 * 
 * @param handle - the session handle
 * @param desc_buffer - the buffer to store the floor detection information. If set to NULL, the function will return the number of floors detected.
 * @param buffer_count - the buffer count. If set to 0, the function will return the number of floors detected.
 * @param actual_count_out - the actual count of the floor detection information
 * @param current_floor_id - the current floor id will be stored in this pointer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_autofloordetection_get_all_detection_info(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_floor_detection_desc_t* desc_buffer, size_t buffer_count, size_t* actual_count_out, int * current_floor_id);


/**
 * @brief Get the floor detection histogram
 * @details Caller can use this function to get the floor detection histogram.
 * @ingroup AutoFloorDetection_Operations Auto Floor Detection Operations
 * 
 * @param handle - the session handle
 * @param header_out - the header will be stored in this pointer
 * @param histogram_buffer - the buffer to store the histogram data. If set to NULL, the function will return the number of histogram bins.
 * @param buffer_count - the buffer count. If set to 0, the function will return the number of histogram bins.
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_autofloordetection_get_detection_histogram(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_floor_detection_histogram_info_t* header_out, float* histogram_buffer, size_t buffer_count);


// Enhanced Imaging Operations
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Check if the depth camera is ready to retrieve data
 * @details Caller can use this function to check if the depth camera is ready.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 */
int AURORA_SDK_API slamtec_aurora_sdk_dataprovider_depthcam_is_ready(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Get the depth camera config info
 * @details Caller can use this function to get the depth camera config info.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_depthcam_get_config_info(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_depthcam_config_info_t* config_info);


/**
 * @brief Wait for the next depth camera frame
 * @details Caller can use this function to wait for the next depth camera frame.
 * @details The function will block until a new frame is available or the timeout occurs.
 * @details The function will return SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY if the timeout occurs.
 * @details The function will return SLAMTEC_AURORA_SDK_ERRORCODE_OK if a new frame is available.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 * @param handle - the session handle
 * @param timeout_ms - the timeout in milliseconds, if set to -1, the function will block until a new frame is available
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_depthcam_wait_next_frame(slamtec_aurora_sdk_session_handle_t handle, uint64_t timeout_ms);


/**
 * @brief Peek the current depth camera frame
 * @details Caller can use this function to peek the current depth camera frame.
 * @details The function will return SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY if there is no frame available.
 * @details The caller must provide a buffer to store the frame data.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 * @param handle - the session handle
 * @param frame_type - the frame type
 * @param frame_desc - the frame description
 * @param frame_buffer - the frame buffer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_depthcam_peek_frame(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_depthcam_frame_type_t frame_type, slamtec_aurora_sdk_enhanced_imaging_frame_desc_t* frame_desc_out, const slamtec_aurora_sdk_enhanced_imaging_frame_buffer_t* frame_buffer);

/**
 * @brief Peek a depth camera frame together with its per-pixel confidence map, atomically
 * @details Returns the requested frame AND the confidence map of the SAME capture, read under one
 *          lock on the SDK side -- fetching them with two separate peek calls can straddle a frame
 *          arrival and pair an image with another frame's confidence.
 * @details Uses the same two-call idiom as slamtec_aurora_sdk_dataprovider_depthcam_peek_frame:
 *          call once with NULL frame_data pointers to learn both buffer sizes, then again with
 *          allocated buffers.
 * @details On devices/models without confidence support (see support_confidence_map in
 *          slamtec_aurora_sdk_depthcam_config_info_t), or for a frame that carries no map, the
 *          call still succeeds and conf_desc_out->image_desc.data_size is 0.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * @param handle - the session handle
 * @param frame_type - the frame type to retrieve (typically DEPTH_MAP or POINT3D)
 * @param frame_desc_out - the frame descriptor to be filled
 * @param frame_buffer - the caller-allocated buffer for the frame data
 * @param conf_desc_out - the confidence map descriptor to be filled; may be NULL if not wanted
 * @param conf_buffer - the caller-allocated buffer for the confidence data (one uint8 per pixel,
 *                      image format gray); may be NULL to fetch the descriptor only
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_depthcam_peek_frame_with_confidence(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_depthcam_frame_type_t frame_type, slamtec_aurora_sdk_enhanced_imaging_frame_desc_t* frame_desc_out, const slamtec_aurora_sdk_enhanced_imaging_frame_buffer_t* frame_buffer, slamtec_aurora_sdk_enhanced_imaging_frame_desc_t* conf_desc_out, const slamtec_aurora_sdk_enhanced_imaging_frame_buffer_t* conf_buffer);


/**
 * @brief Peek the related rectified image of the current depth camera frame
 * @details Caller should provide a timestamp to get the related rectified image.
 * @details If the timestamp is too old, the function will return SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY.
 * @details The caller must provide a buffer to store the rectified image.
 * @details The buffer size must be at least as large as the size of the rectified image.
 * @details The function will return SLAMTEC_AURORA_SDK_ERRORCODE_OK if a new rectified image is available.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 * @param handle - the session handle
 * @param timestamp - the timestamp
 * @param frame_desc_out - the frame description
 * @param frame_buffer - the frame buffer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_depthcam_peek_related_rectified_image(slamtec_aurora_sdk_session_handle_t handle, uint64_t timestamp, slamtec_aurora_sdk_enhanced_imaging_frame_desc_t* frame_desc_out, const slamtec_aurora_sdk_enhanced_imaging_frame_buffer_t* frame_buffer);

/**
 * @brief Calculate the aligned segmentation map
 * @details Caller can use this function to calculate the aligned segmentation map.
 * @details The function will calculate the aligned segmentation map from the raw segmentation map that matches the coordinate of the depth map.
 * @details The caller should provide the buffer of the raw segmentation map and the buffer of the aligned segmentation map.
 * @details The function will return SLAMTEC_AURORA_SDK_ERRORCODE_OK if the aligned segmentation map is calculated successfully.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 * @param handle - the session handle
 * @param desc_in - the description of the raw segmentation map
 * @param raw_segment_data - the buffer of the raw segmentation map
 * @param desc_out - the description of the aligned segmentation map
 * @param aligned_segment_data - the buffer of the aligned segmentation map
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_depthcam_calc_aligned_segmentation_map(slamtec_aurora_sdk_session_handle_t handle, const slamtec_aurora_sdk_image_desc_t * desc_in, const void * raw_segment_data, slamtec_aurora_sdk_image_desc_t * desc_out, const slamtec_aurora_sdk_enhanced_imaging_frame_buffer_t * aligned_segment_data);



/**
 * @brief Set the post filtering of the depth camera
 * @details Post filtering is used to refine the depth estimation from the depth camera module. It is enabled by default. 
 * @details Caller can use this function to enable or disable the post filtering.
 *
 * @param handle - the session handle
 * @param enable - the enable flag, if set to non-zero, the post filtering will be enabled, otherwise it will be disabled
 * @param flags - the flags to control the post filtering, currently it is not used, set to 0
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 */
void AURORA_SDK_API slamtec_aurora_sdk_dataprovider_depthcam_set_postfiltering(slamtec_aurora_sdk_session_handle_t handle, int enable, uint64_t flags);


/**
 * @brief Check if the semantic segmentation is ready to retrieve data
 * @details Caller can use this function to check if the semantic segmentation is ready.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 */
int AURORA_SDK_API slamtec_aurora_sdk_dataprovider_semantic_segmentation_is_ready(slamtec_aurora_sdk_session_handle_t handle);



/**
 * @brief Check if the semantic segmentation is using the alternative model
 * @details Caller can use this function to check if the semantic segmentation is using the alternative model.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 */
int AURORA_SDK_API slamtec_aurora_sdk_dataprovider_semantic_segmentation_is_using_alternative_model(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Check whether the currently-selected semantic segmentation model provides per-instance bounding boxes
 * @details bbox output is a per-model capability, so the result tracks the active model selection and
 * @details changes when the segmentation model is switched.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * @param handle - the session handle
 * @return non-zero if the current model outputs per-instance bounding boxes + confidence, zero otherwise
 */
int AURORA_SDK_API slamtec_aurora_sdk_dataprovider_semantic_segmentation_is_current_model_bounding_box_supported(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Check whether the stereo-depth high-accuracy ("precision") mode is currently enabled
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * @param handle - the session handle
 * @return non-zero if the high-accuracy mode is enabled, zero otherwise
 */
int AURORA_SDK_API slamtec_aurora_sdk_dataprovider_depthcam_is_precision_mode_enabled(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Get the stereo-depth confidence threshold the device is currently applying
 * @details Reflects the value the device last confirmed, so it stays correct even when another
 *          client changes it.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * @param handle - the session handle
 * @return the current threshold, 0..255. Devices without confidence support report the default (1).
 */
int AURORA_SDK_API slamtec_aurora_sdk_dataprovider_depthcam_get_confidence_threshold(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Check whether the connected device's stereo model provides the per-pixel confidence map
 * @details When non-zero, slamtec_aurora_sdk_dataprovider_depthcam_peek_frame_with_confidence can
 *          return the per-pixel map (enable its streaming first via
 *          SLAMTEC_AURORA_SDK_ENHANCED_IMAGE_TYPE_DEPTH_CONFIDENCE) and
 *          slamtec_aurora_sdk_controller_set_stereo_depth_confidence_threshold is honoured by the
 *          device. Zero on older devices and on models without confidence output.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * @param handle - the session handle
 * @return non-zero if the confidence map is supported, zero otherwise
 */
int AURORA_SDK_API slamtec_aurora_sdk_dataprovider_depthcam_is_confidence_map_supported(slamtec_aurora_sdk_session_handle_t handle);

/**
 * @brief Get the semantic segmentation config info
 * @details Caller can use this function to get the semantic segmentation config info.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_semantic_segmentation_get_config_info(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_semantic_segmentation_config_info_t* config_info);



/**
 * @brief Wait for the next semantic segmentation frame
 * @details Caller can use this function to wait for the next semantic segmentation frame.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 * @param handle - the session handle
 * @param timeout_ms - the timeout in milliseconds, if set to -1, the function will block until a new frame is available
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_semantic_segmentation_wait_next_frame(slamtec_aurora_sdk_session_handle_t handle, uint64_t timeout_ms);


/**
 * @brief Get the label set name
 * @details Caller can use this function to get the label set name.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 * @param handle - the session handle
 * @param label_set_name_buffer - the label set name buffer
 * @param buffer_size - the buffer size, if set to 0, the function will return the label set name length
 * @return the label set name length copied to the buffer
 */
size_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_semantic_segmentation_get_label_set_name(slamtec_aurora_sdk_session_handle_t handle,  char* label_set_name_buffer, size_t buffer_size);



/**
 * @brief Get the all labels
 * @details Caller can use this function to get the all labels.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 * @param handle - the session handle
 * @param label_info - the label info
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_semantic_segmentation_get_labels(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_semantic_segmentation_label_info_t* label_info);


/**
 * @brief Peek the current semantic segmentation frame
 * @details Caller can use this function to peek the current semantic segmentation frame.
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 * 
 * @param handle - the session handle
 * @param frame_type - the frame type
 * @param frame_desc_out - the frame description
 * @param frame_buffer - the frame buffer
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_semantic_segmentation_peek_frame(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_enhanced_imaging_frame_desc_t* frame_desc_out, const slamtec_aurora_sdk_enhanced_imaging_frame_buffer_t* frame_buffer);


/**
 * @brief Peek the current semantic segmentation frame AND its bounding boxes atomically
 * @details Retrieves the class map (frame) and the per-instance detection boxes of the most recent
 *          segmentation frame in a SINGLE call, so both are guaranteed to come from the SAME frame.
 *          Prefer this over peeking the frame and boxes in two separate calls, which can race and
 *          return a mask and boxes from different frames. `bounding_box_info_out` may be NULL if the
 *          boxes are not wanted. The frame follows the same two-call (size then fill) idiom as
 *          _peek_frame (call once with frame_buffer->frame_data == NULL to size, then again to fill).
 * @ingroup EnhancedImaging_Operations Enhanced Imaging Operations
 *
 * @param handle - the session handle
 * @param frame_desc_out - receives the frame description
 * @param frame_buffer - the frame buffer (class map)
 * @param bounding_box_info_out - receives the bounding boxes of the same frame (may be NULL)
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_dataprovider_semantic_segmentation_peek_frame_with_bounding_boxes(slamtec_aurora_sdk_session_handle_t handle, slamtec_aurora_sdk_enhanced_imaging_frame_desc_t* frame_desc_out, const slamtec_aurora_sdk_enhanced_imaging_frame_buffer_t* frame_buffer, slamtec_aurora_sdk_semantic_segmentation_bounding_box_info_t* bounding_box_info_out);





// Configuration Handlers
////////////////////////////////////////////////////////////////////////////////////////
#include "aurora_pubsdk_config_handlers.h"

// Dashcam Recorder
////////////////////////////////////////////////////////////////////////////////////////
#include "aurora_pubsdk_dashcam_recorder.h"

// Persistence Map Manager
////////////////////////////////////////////////////////////////////////////////////////
#include "aurora_pubsdk_persistence_map.h"

// POI (point of interest) Operations
////////////////////////////////////////////////////////////////////////////////////////
#include "aurora_pubsdk_poi.h"

// Time Synchronization Utility
////////////////////////////////////////////////////////////////////////////////////////
#include "aurora_pubsdk_timesync.h"


#ifdef __cplusplus
}
#endif



#ifdef __cplusplus

// include C++ headers
#include "cxx/slamtec_remote_public.hxx"

#endif
