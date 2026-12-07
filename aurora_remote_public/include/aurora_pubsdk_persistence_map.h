/*
 *  SLAMTEC Aurora Remote SDK
 *  Persistence Map Manager Public API (Pure C)
 *
 *  Copyright 2013 - 2026 SLAMTEC Co., Ltd.
 *  http://www.slamtec.com
 */

#pragma once

// NOTE: This header is included from aurora_pubsdk_inc.h
// It expects aurora_pubsdk_common_def.h and aurora_pubsdk_objects.h to be already included

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup PersistenceMap_Operations Persistence Map Operations
 * @brief Functions for managing on-device persistence maps
 * @{
 */

// Status Operations
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Get current persistence map manager status
 * @param[in] session_handle The session handle
 * @param[out] status_out Output status structure
 * @param[in] timeout_ms Timeout in milliseconds
 * @return Error code
 * @ingroup PersistenceMap_Operations
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_persistence_map_get_status(
    slamtec_aurora_sdk_session_handle_t session_handle,
    slamtec_aurora_sdk_persistence_map_status_t* status_out,
    uint64_t timeout_ms);

// Map List Operations
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Get the list of stored maps
 * @param[in] session_handle The session handle
 * @param[in] timeout_ms Timeout in milliseconds
 * @return Map list handle on success, NULL on failure. Must be destroyed with
 *         slamtec_aurora_sdk_persistence_map_list_destroy() when done.
 * @ingroup PersistenceMap_Operations
 */
slamtec_aurora_sdk_persistence_map_list_t AURORA_SDK_API slamtec_aurora_sdk_persistence_map_get_map_list(
    slamtec_aurora_sdk_session_handle_t session_handle,
    uint64_t timeout_ms);

/**
 * @brief Destroy a persistence map list handle
 * @param[in] map_list The map list handle to destroy
 * @ingroup PersistenceMap_Operations
 */
void AURORA_SDK_API slamtec_aurora_sdk_persistence_map_list_destroy(
    slamtec_aurora_sdk_persistence_map_list_t map_list);

/**
 * @brief Get the number of maps in the list
 * @param[in] map_list The map list handle
 * @return Number of maps, or -1 on error
 * @ingroup PersistenceMap_Operations
 */
int AURORA_SDK_API slamtec_aurora_sdk_persistence_map_list_get_count(
    slamtec_aurora_sdk_persistence_map_list_t map_list);

/**
 * @brief Get map info by index from the list
 * @param[in] map_list The map list handle
 * @param[in] index Index of the map (0-based)
 * @param[out] map_info_out Output map info structure
 * @return Error code
 * @ingroup PersistenceMap_Operations
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_persistence_map_list_get_map(
    slamtec_aurora_sdk_persistence_map_list_t map_list,
    int index,
    slamtec_aurora_sdk_persistence_map_file_info_t* map_info_out);

// Map Operations
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Save current VSLAM map to device storage
 * @param[in] session_handle The session handle
 * @param[in] filename Optional filename (NULL or empty for auto-generated name)
 * @param[out] response_out Optional output response structure (can be NULL)
 * @param[in] timeout_ms Timeout in milliseconds
 * @return Error code
 * @ingroup PersistenceMap_Operations
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_persistence_map_save(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const char* filename,
    slamtec_aurora_sdk_persistence_map_op_response_t* response_out,
    uint64_t timeout_ms);

/**
 * @brief Load a VSLAM map from device storage
 * @param[in] session_handle The session handle
 * @param[in] filename The filename to load
 * @param[out] response_out Optional output response structure (can be NULL)
 * @param[in] timeout_ms Timeout in milliseconds
 * @return Error code
 * @ingroup PersistenceMap_Operations
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_persistence_map_load(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const char* filename,
    slamtec_aurora_sdk_persistence_map_op_response_t* response_out,
    uint64_t timeout_ms);

/**
 * @brief Load a VSLAM map from device storage and optionally provide a resume pose
 * @param[in] session_handle The session handle
 * @param[in] filename The filename to load
 * @param[in] resume_pose_twb Optional resume pose in Twb; NULL means legacy load behavior
 * @param[out] response_out Optional output response structure (can be NULL)
 * @param[in] timeout_ms Timeout in milliseconds
 * @return Error code
 * @ingroup PersistenceMap_Operations
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_persistence_map_load_with_pose(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const char* filename,
    const slamtec_aurora_sdk_pose_se3_t* resume_pose_twb,
    slamtec_aurora_sdk_persistence_map_op_response_t* response_out,
    uint64_t timeout_ms);

/**
 * @brief Delete a map file from device storage
 * @param[in] session_handle The session handle
 * @param[in] filename The filename to delete
 * @param[out] response_out Optional output response structure (can be NULL)
 * @param[in] timeout_ms Timeout in milliseconds
 * @return Error code
 * @ingroup PersistenceMap_Operations
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_persistence_map_delete(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const char* filename,
    slamtec_aurora_sdk_persistence_map_op_response_t* response_out,
    uint64_t timeout_ms);

/**
 * @brief Rename a map file on device storage
 * @param[in] session_handle The session handle
 * @param[in] filename The current filename
 * @param[in] new_filename The new filename
 * @param[out] response_out Optional output response structure (can be NULL)
 * @param[in] timeout_ms Timeout in milliseconds
 * @return Error code
 * @ingroup PersistenceMap_Operations
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_persistence_map_rename(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const char* filename,
    const char* new_filename,
    slamtec_aurora_sdk_persistence_map_op_response_t* response_out,
    uint64_t timeout_ms);

// Auto-Load Configuration
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Configure auto-load settings
 * @param[in] session_handle The session handle
 * @param[in] enabled 1 to enable auto-load, 0 to disable
 * @param[in] filename The map filename for auto-load (ignored when disabling)
 * @param[in] timeout_ms Timeout in milliseconds
 * @return Error code
 * @ingroup PersistenceMap_Operations
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_persistence_map_set_auto_load(
    slamtec_aurora_sdk_session_handle_t session_handle,
    int enabled,
    const char* filename,
    uint64_t timeout_ms);

/**
 * @brief Configure the extra auto-load options (where the device starts)
 * @details Companion to slamtec_aurora_sdk_persistence_map_set_auto_load, which owns whether
 * @details auto-load is enabled and which file it loads. This call owns only the startup pose,
 * @details so the two never overwrite each other; read both back from
 * @details slamtec_aurora_sdk_persistence_map_status_t.
 * @details
 * @details Zero the options structure before filling it in. POI mode resolves the name against
 * @details the map that was just loaded - if no POI carries that name the map still comes up,
 * @details the pose is simply not set, and the failure is reported in the status.
 * @param[in] session_handle The session handle
 * @param[in] options The auto-load options; must not be NULL
 * @param[in] timeout_ms Timeout in milliseconds
 * @return Error code
 * @ingroup PersistenceMap_Operations
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_persistence_map_set_auto_load_options(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const slamtec_aurora_sdk_persistence_map_auto_load_options_t* options,
    uint64_t timeout_ms);

/** @} */ // end of PersistenceMap_Operations

#ifdef __cplusplus
}
#endif
