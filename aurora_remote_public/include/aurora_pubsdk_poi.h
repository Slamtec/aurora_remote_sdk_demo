/*
 *  SLAMTEC Aurora
 *  Copyright 2013 - 2026 SLAMTEC Co., Ltd.
 *
 *  http://www.slamtec.com
 *
 *  Aurora Remote SDK
 *  POI (point of interest) Operations
 *
 */

#pragma once

/**
 * @defgroup POI_Operations POI Operations
 * @brief Create, query, update and remove the points of interest stored by the device
 *
 * A POI marks a meaningful location of the map. The device anchors each POI to a keyframe,
 * so the POI pose keeps following the map while the map is being optimized.
 *
 * Query results are served from a client side cache whenever possible, so querying the
 * current location of a POI normally costs no network round trip. The cache is dropped
 * automatically when the anchor keyframe moves or is removed, when a POI is changed on the
 * device, when the map is reset / reloaded, when the device changes, and when the cache
 * lifetime expires (see slamtec_aurora_sdk_poi_set_cache_lifetime).
 *
 * The cache is fed by the map syncing stream, therefore:
 * - map data syncing must be enabled (@ref slamtec_aurora_sdk_controller_set_map_data_syncing)
 *   for cached results to be used at all; every query is otherwise sent to the device;
 * - map data is polled, so a cached pose may lag the device by one polling round. Pass
 *   use_cached_value = 0 to force a device query when the very latest pose is required.
 *
 * The device also pushes @ref SLAMTEC_AURORA_SDK_DEVICE_POI_UPDATED through the device
 * status callback whenever the POI set changes. To follow the changes themselves instead of
 * re-reading the set, register a POI update monitor
 * (@ref slamtec_aurora_sdk_poi_register_update_monitor): it reports each changed or removed
 * POI through a callback, with no application polling.
 *
 * Results are reported as codes, never as messages: the return value says whether the call
 * worked, and status_out says exactly why. A batch operation can partially succeed, so
 * _get_multi, _update_multi and _remove_multi report the outcome of each POI separately
 * through item_results.
 *
 * Timeouts: every call takes a timeout in milliseconds and 0 waits indefinitely. When the
 * timeout expires the call returns SLAMTEC_AURORA_SDK_ERRORCODE_TIMEOUT with a status of
 * SLAMTEC_AURORA_SDK_POI_STATUS_TIMEOUT, and the SDK abandons the request: a late answer is
 * never reported to the application. A late answer to a query may still refresh the cache,
 * which can only make a later read more current.
 *
 * The device is not told to stop, because the POI protocol carries no cancel message, so it
 * still completes the operation. After a timed out add, update, remove or clear the outcome
 * is therefore unknown: the SDK drops its cached POI set (which also stops that operation's
 * late answer from being cached) so the next query reads the device again, and the
 * application should re-query to learn what happened.
 *
 * @{
 */

#ifdef __cplusplus
extern "C" {
#endif

// POI Creation
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Add a new POI at the given pose
 * @details The device anchors the new POI to the keyframe closest to the given pose and assigns
 *          the POI id. A non empty name must not be in use by another POI.
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] name The name of the POI, may be NULL or empty. Names longer than
 *            SLAMTEC_AURORA_SDK_POI_NAME_MAX_LEN - 1 characters are rejected.
 * @param[in] pose The pose of the POI in the map coordinate system. Every component must be
 *            finite and within the float range, and the quaternion must not be degenerate;
 *            an unusable pose is rejected with SLAMTEC_AURORA_SDK_ERRORCODE_INVALID_ARGUMENT.
 *            The quaternion does not need to be normalized.
 * @param[in] property The user defined data attached to the POI
 * @param[out] poi_out Receives the created POI, including its assigned id (can be NULL)
 * @param[in] timeout_ms Timeout in milliseconds, 0 waits indefinitely
 * @param[out] status_out Receives the exact reason of the outcome (can be NULL)
 * @return the error code. SLAMTEC_AURORA_SDK_ERRORCODE_ALREADY_EXIST if the name is in use,
 *         SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY if the map has no keyframe to anchor to yet.
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_add(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const char* name,
    const slamtec_aurora_sdk_pose_se3_t* pose,
    int32_t property,
    slamtec_aurora_sdk_poi_info_t* poi_out,
    slamtec_aurora_sdk_poi_status_t* status_out,
    uint64_t timeout_ms);


// POI Query
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Get one POI by id or by name
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] selector The POI to look up, by id when poi_id is not 0, by name otherwise
 * @param[out] poi_out Receives the POI information
 * @param[in] use_cached_value Non zero to allow the client side cache to answer the query,
 *            zero to always query the device
 * @param[in] timeout_ms Timeout in milliseconds, 0 waits indefinitely
 * @param[out] status_out Receives the exact reason of the outcome (can be NULL)
 * @return the error code. SLAMTEC_AURORA_SDK_ERRORCODE_NOT_FOUND when no such POI exists,
 *         SLAMTEC_AURORA_SDK_ERRORCODE_NOT_READY when the POI exists but its pose could not be
 *         refreshed (poi_out is still filled with the last known values, see
 *         SLAMTEC_AURORA_SDK_POI_FLAG_POSE_STALE).
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_get(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const slamtec_aurora_sdk_poi_selector_t* selector,
    slamtec_aurora_sdk_poi_info_t* poi_out,
    int use_cached_value,
    slamtec_aurora_sdk_poi_status_t* status_out,
    uint64_t timeout_ms);

/**
 * @brief Get several POIs in one operation
 * @details Call with poi_buffer set to NULL to retrieve the number of POIs that would be returned.
 *
 *          A batch lookup can partially succeed. Whenever the device answered, poi_buffer,
 *          actual_count_out and item_results are all filled - one entry per requested POI, in
 *          the order the selectors listed them - and the return value reports the aggregate:
 *          SLAMTEC_AURORA_SDK_ERRORCODE_OK only when every POI resolved. Read item_results to
 *          tell which ones did: an entry that did not resolve carries its status there and
 *          leaves a placeholder in poi_buffer that holds only the requested id (empty name,
 *          identity pose). Nothing is written when the request itself failed (not connected,
 *          timed out).
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] selectors The POIs to look up
 * @param[in] selector_count The number of elements in selectors
 * @param[out] poi_buffer Receives the POI information, can be NULL to query the required count
 * @param[in] buffer_count The number of elements poi_buffer can hold
 * @param[out] actual_count_out Receives the number of POIs written (or required)
 * @param[out] item_results Receives the status of each requested POI, can be NULL
 * @param[in] item_results_count The number of elements item_results can hold
 * @param[in] use_cached_value Non zero to allow the client side cache to answer the query
 * @param[in] timeout_ms Timeout in milliseconds, 0 waits indefinitely
 * @return the error code. SLAMTEC_AURORA_SDK_ERRORCODE_INSUFFICIENT_BUFFER if poi_buffer is too
 *         small, SLAMTEC_AURORA_SDK_ERRORCODE_NOT_FOUND if any of the requested POIs is missing.
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_get_multi(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const slamtec_aurora_sdk_poi_selector_t* selectors,
    size_t selector_count,
    slamtec_aurora_sdk_poi_info_t* poi_buffer,
    size_t buffer_count,
    size_t* actual_count_out,
    slamtec_aurora_sdk_poi_item_result_t* item_results,
    size_t item_results_count,
    int use_cached_value,
    uint64_t timeout_ms);

/**
 * @brief Enumerate all the POIs stored by the device
 * @details The caller should release the returned list by calling slamtec_aurora_sdk_poi_list_destroy
 *          when the list is no longer needed.
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] use_cached_value Non zero to allow the client side cache to answer the query
 * @param[in] timeout_ms Timeout in milliseconds, 0 waits indefinitely
 * @param[out] errcode_out Receives the error code explaining a NULL result (can be NULL)
 * @return the POI list handle on success, NULL on failure
 */
slamtec_aurora_sdk_poi_list_t AURORA_SDK_API slamtec_aurora_sdk_poi_get_list(
    slamtec_aurora_sdk_session_handle_t session_handle,
    int use_cached_value,
    uint64_t timeout_ms,
    slamtec_aurora_sdk_errorcode_t* errcode_out);

/**
 * @brief Destroy a POI list
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] poi_list The POI list to destroy, NULL is accepted
 */
void AURORA_SDK_API slamtec_aurora_sdk_poi_list_destroy(slamtec_aurora_sdk_poi_list_t poi_list);

/**
 * @brief Get the number of POIs in a POI list
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] poi_list The POI list
 * @return the number of POIs, -1 if the list is invalid
 */
int AURORA_SDK_API slamtec_aurora_sdk_poi_list_get_count(slamtec_aurora_sdk_poi_list_t poi_list);

/**
 * @brief Get one POI of a POI list
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] poi_list The POI list
 * @param[in] index The index of the POI, within [0, count)
 * @param[out] poi_out Receives the POI information
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_list_get_item(
    slamtec_aurora_sdk_poi_list_t poi_list,
    int index,
    slamtec_aurora_sdk_poi_info_t* poi_out);


// POI Modification
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Update one POI
 * @details Only the fields selected by update->fields are modified. Updating the pose re-anchors
 *          the POI to the keyframe closest to the new pose.
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] update The update request
 * @param[out] poi_out Receives the updated POI (can be NULL)
 * @param[in] timeout_ms Timeout in milliseconds, 0 waits indefinitely
 * @param[out] status_out Receives the exact reason of the outcome (can be NULL)
 * @return the error code. SLAMTEC_AURORA_SDK_ERRORCODE_NOT_FOUND when no such POI exists,
 *         SLAMTEC_AURORA_SDK_ERRORCODE_ALREADY_EXIST when the new name is used by another POI.
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_update(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const slamtec_aurora_sdk_poi_update_t* update,
    slamtec_aurora_sdk_poi_info_t* poi_out,
    slamtec_aurora_sdk_poi_status_t* status_out,
    uint64_t timeout_ms);

/**
 * @brief Update several POIs in one operation
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] updates The update requests
 * @param[in] update_count The number of elements in updates
 * @param[out] item_results Receives the per POI result, in request order (can be NULL).
 *             A batch can partially succeed, so this tells the caller what actually changed.
 * @param[in] item_results_count The number of elements item_results can hold
 * @param[out] actual_item_count_out Receives the number of per POI results available (can be NULL)
 * @param[in] timeout_ms Timeout in milliseconds, 0 waits indefinitely
 * @return the error code, the operation fails if any of the updates fails
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_update_multi(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const slamtec_aurora_sdk_poi_update_t* updates,
    size_t update_count,
    slamtec_aurora_sdk_poi_item_result_t* item_results,
    size_t item_results_count,
    size_t* actual_item_count_out,
    uint64_t timeout_ms);

/**
 * @brief Remove one POI by id or by name
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] selector The POI to remove, by id when poi_id is not 0, by name otherwise
 * @param[in] timeout_ms Timeout in milliseconds, 0 waits indefinitely
 * @param[out] status_out Receives the exact reason of the outcome (can be NULL)
 * @return the error code, SLAMTEC_AURORA_SDK_ERRORCODE_NOT_FOUND when no such POI exists
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_remove(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const slamtec_aurora_sdk_poi_selector_t* selector,
    slamtec_aurora_sdk_poi_status_t* status_out,
    uint64_t timeout_ms);

/**
 * @brief Remove several POIs in one operation
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] selectors The POIs to remove
 * @param[in] selector_count The number of elements in selectors
 * @param[out] item_results Receives the per POI result, in request order (can be NULL).
 *             A batch can partially succeed, so this tells the caller what actually changed.
 * @param[in] item_results_count The number of elements item_results can hold
 * @param[out] actual_item_count_out Receives the number of per POI results available (can be NULL)
 * @param[in] timeout_ms Timeout in milliseconds, 0 waits indefinitely
 * @return the error code, the operation fails if any of the POIs could not be removed
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_remove_multi(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const slamtec_aurora_sdk_poi_selector_t* selectors,
    size_t selector_count,
    slamtec_aurora_sdk_poi_item_result_t* item_results,
    size_t item_results_count,
    size_t* actual_item_count_out,
    uint64_t timeout_ms);

/**
 * @brief Remove all the POIs stored by the device
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] timeout_ms Timeout in milliseconds, 0 waits indefinitely
 * @param[out] status_out Receives the exact reason of the outcome (can be NULL)
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_clear(
    slamtec_aurora_sdk_session_handle_t session_handle,
    slamtec_aurora_sdk_poi_status_t* status_out,
    uint64_t timeout_ms);


// POI Cache Control
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Set how long a cached POI stays valid
 * @details Defaults to 10000 ms. Set to 0 to disable the client side cache, i.e. to make every
 *          query reach the device. A cached POI is dropped before the lifetime expires whenever
 *          the SDK observes a change that may have moved it.
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] lifetime_ms The cache lifetime in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_set_cache_lifetime(
    slamtec_aurora_sdk_session_handle_t session_handle,
    uint64_t lifetime_ms);

/**
 * @brief Get the current POI cache lifetime
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[out] lifetime_ms_out Receives the cache lifetime in milliseconds
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_get_cache_lifetime(
    slamtec_aurora_sdk_session_handle_t session_handle,
    uint64_t* lifetime_ms_out);

/**
 * @brief Reload the POI cache from the device
 * @details Drops the cached POIs and fetches the current POI set, so the following cached queries
 *          are answered without a round trip.
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] timeout_ms Timeout in milliseconds, 0 waits indefinitely
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_refresh_cache(
    slamtec_aurora_sdk_session_handle_t session_handle,
    uint64_t timeout_ms);


// POI Update Monitors
////////////////////////////////////////////////////////////////////////////////////////

/**
 * @brief Ask to be told whenever a POI changes, without polling for it
 * @details Registers a callback that reports each changed or removed POI, whoever changed
 *          it: this client, another client, or the device itself when map optimization
 *          moves a POI's pose. Only actual changes are reported - a record identical to
 *          what the monitor was already told is not repeated.
 *
 *          `target` selects what to monitor: NULL (or an all-zero selector) monitors every
 *          POI, including ones created later; a selector with poi_id set monitors that one
 *          POI; a selector with a name monitors the POI carrying that name. A monitor on a
 *          name follows the POI through a rename: the event that renames it is still
 *          reported, later ones no longer match.
 *
 *          The monitor reports state as the SDK learns it, so it starts silent. To receive
 *          the current POI set as the initial population, call
 *          @ref slamtec_aurora_sdk_poi_refresh_cache (or
 *          @ref slamtec_aurora_sdk_poi_get_list with use_cached_value = 0) right after
 *          registering: the enumeration's answer is delivered through the callback.
 *
 *          With map data syncing enabled (@ref slamtec_aurora_sdk_controller_set_map_data_syncing)
 *          monitoring is event driven and costs no periodic traffic while nothing changes.
 *          With map data syncing disabled the SDK falls back to re-reading the POI set
 *          about once per second, so monitoring works in either mode.
 *
 *          The callback runs on an SDK worker thread; see
 *          @ref slamtec_aurora_sdk_on_poi_update_callback_t for what it must not do.
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] target The POI to monitor, NULL or an all-zero selector to monitor every POI
 * @param[in] callback The callback receiving the events, must not be NULL
 * @param[in] user_data The user data passed to every invocation of the callback. It must
 *            stay valid until the monitor is unregistered.
 * @param[out] monitor_id_out Receives the id used to unregister the monitor, must not be NULL
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_register_update_monitor(
    slamtec_aurora_sdk_session_handle_t session_handle,
    const slamtec_aurora_sdk_poi_selector_t* target,
    slamtec_aurora_sdk_on_poi_update_callback_t callback,
    void* user_data,
    uint64_t* monitor_id_out);

/**
 * @brief Remove one POI update monitor
 * @details Once this returns, the callback is not running and will not be invoked again,
 *          so whatever user_data pointed to may be destroyed right after. That guarantee
 *          costs one rule: do not hold a lock the callback also takes while calling this,
 *          or the wait for a delivery in progress can deadlock. Unregistering from within
 *          the callback itself is allowed. An id that is not registered (anymore) is
 *          ignored.
 * @ingroup POI_Operations POI Operations
 *
 * @param[in] session_handle The session handle
 * @param[in] monitor_id The monitor id handed out by slamtec_aurora_sdk_poi_register_update_monitor
 * @return the error code
 */
slamtec_aurora_sdk_errorcode_t AURORA_SDK_API slamtec_aurora_sdk_poi_unregister_update_monitor(
    slamtec_aurora_sdk_session_handle_t session_handle,
    uint64_t monitor_id);

#ifdef __cplusplus
}
#endif

/** @} */ // end of POI_Operations
