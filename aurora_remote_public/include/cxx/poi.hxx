/*
 *  SLAMTEC Aurora
 *  Copyright 2013 - 2026 SLAMTEC Co., Ltd.
 *
 *  http://www.slamtec.com
 *
 *  Aurora Remote SDK - C++ Wrapper
 *  POI (point of interest) Operations
 *
 *  At least C++14 is required
 */

#pragma once

#include <functional>
#include <new>
#include <string>
#include <utility>
#include <vector>

namespace rp { namespace standalone { namespace aurora {

/**
 * @defgroup Cxx_POI_Operations POI Operations
 * @brief Create, query, update and remove the points of interest stored by the device
 * @ingroup SDK_Cxx_Wrapper
 * @{
 */

/**
 * @brief The POI list wrapper class
 * @details Holds the result of POIManager::getList() and releases it automatically.
 *          Most applications should prefer POIManager::getAll(), which returns a std::vector.
 */
class RemotePOIList : public Noncopyable {
public:
    explicit RemotePOIList(slamtec_aurora_sdk_poi_list_t handle = nullptr)
        : _handle(handle)
    {}

    RemotePOIList(RemotePOIList&& other) noexcept
        : _handle(other._handle)
    {
        other._handle = nullptr;
    }

    RemotePOIList& operator=(RemotePOIList&& other) noexcept
    {
        if (this != &other) {
            release();
            _handle = other._handle;
            other._handle = nullptr;
        }
        return *this;
    }

    ~RemotePOIList()
    {
        release();
    }

    /**
     * @brief Check whether the list holds a valid result
     */
    bool isValid() const {
        return _handle != nullptr;
    }

    explicit operator bool() const {
        return isValid();
    }

    slamtec_aurora_sdk_poi_list_t getHandle() const {
        return _handle;
    }

    /**
     * @brief Get the number of POIs in the list
     */
    int getCount() const {
        if (!_handle) return 0;
        auto count = slamtec_aurora_sdk_poi_list_get_count(_handle);
        return count < 0 ? 0 : count;
    }

    /**
     * @brief Get one POI of the list
     * @param[in] index The index of the POI, within [0, getCount())
     * @param[out] poi_out Receives the POI information
     * @return True on success
     */
    bool getPOI(int index, slamtec_aurora_sdk_poi_info_t& poi_out) const {
        if (!_handle) return false;
        return slamtec_aurora_sdk_poi_list_get_item(_handle, index, &poi_out) == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

protected:
    void release() {
        if (_handle) {
            slamtec_aurora_sdk_poi_list_destroy(_handle);
            _handle = nullptr;
        }
    }

    slamtec_aurora_sdk_poi_list_t _handle;
};


/**
 * @brief One registered POI update monitor
 * @details Returned by POIManager::monitorUpdates() and friends. The registration lives as
 *          long as this object: destroying it (or calling unregister()) removes the
 *          monitor, and once that returns the callback is guaranteed to not be running and
 *          to never run again - whatever the callback captured may be destroyed right
 *          after. That guarantee costs one rule: do not hold a lock the callback also
 *          takes while destroying or unregistering the monitor.
 *
 *          The callback runs on an SDK worker thread, between other network replies: never
 *          block in it, and never call a POI operation (or any other blocking SDK call)
 *          from it - the operation would wait for the very thread the callback is holding.
 *          Hand the event over to an application thread instead.
 */
class RemotePOIMonitor : public Noncopyable {
public:
    /** @brief What the monitor delivers: the event, and the POI record it is about */
    using Callback = std::function<void(slamtec_aurora_sdk_poi_monitor_event_t event,
        const slamtec_aurora_sdk_poi_info_t& poi)>;

    RemotePOIMonitor() noexcept
        : _sdk(nullptr), _monitorId(0), _callback(nullptr)
    {}

    RemotePOIMonitor(RemotePOIMonitor&& other) noexcept
        : _sdk(other._sdk), _monitorId(other._monitorId), _callback(other._callback)
    {
        other._sdk = nullptr;
        other._monitorId = 0;
        other._callback = nullptr;
    }

    RemotePOIMonitor& operator=(RemotePOIMonitor&& other) noexcept
    {
        if (this != &other) {
            unregister();
            _sdk = other._sdk;
            _monitorId = other._monitorId;
            _callback = other._callback;
            other._sdk = nullptr;
            other._monitorId = 0;
            other._callback = nullptr;
        }
        return *this;
    }

    ~RemotePOIMonitor()
    {
        unregister();
    }

    /**
     * @brief Check whether this object holds a live registration
     */
    bool isValid() const {
        return _monitorId != 0;
    }

    explicit operator bool() const {
        return isValid();
    }

    /**
     * @brief The monitor id handed out by the C layer, 0 when not registered
     */
    uint64_t getMonitorId() const {
        return _monitorId;
    }

    /**
     * @brief Remove the monitor now, instead of at destruction
     * @details Returns only after a callback invocation in progress has finished, so
     *          whatever the callback captured may be destroyed right after. Safe to call
     *          repeatedly, and from within the callback itself.
     */
    void unregister() {
        if (_monitorId != 0 && _sdk) {
            slamtec_aurora_sdk_poi_unregister_update_monitor(_sdk, _monitorId);
        }
        _monitorId = 0;
        _sdk = nullptr;
        // freed only after the unregister above returned: the C layer guarantees the
        // callback is out of flight, so nothing can still be using the boxed function
        delete _callback;
        _callback = nullptr;
    }

protected:
    friend class POIManager;

    RemotePOIMonitor(slamtec_aurora_sdk_session_handle_t sdk,
        const slamtec_aurora_sdk_poi_selector_t* target, Callback&& callback,
        slamtec_aurora_sdk_errorcode_t* errcode)
        : _sdk(nullptr), _monitorId(0), _callback(nullptr)
    {
        slamtec_aurora_sdk_errorcode_t err = SLAMTEC_AURORA_SDK_ERRORCODE_INVALID_ARGUMENT;
        if (callback) {
            // boxed on the heap so the C layer can carry it as user_data; freed by
            // unregister() once the callback is provably out of flight
            auto* boxed = new (std::nothrow) Callback(std::move(callback));
            if (!boxed) {
                if (errcode) *errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OP_FAILED;
                return;
            }
            uint64_t monitorId = 0;
            err = slamtec_aurora_sdk_poi_register_update_monitor(sdk, target,
                &RemotePOIMonitor::trampoline, boxed, &monitorId);
            if (err == SLAMTEC_AURORA_SDK_ERRORCODE_OK) {
                _sdk = sdk;
                _monitorId = monitorId;
                _callback = boxed;
            }
            else {
                delete boxed;
            }
        }
        if (errcode) *errcode = err;
    }

    static void trampoline(void* user_data, slamtec_aurora_sdk_poi_monitor_event_t event,
        const slamtec_aurora_sdk_poi_info_t* poi)
    {
        auto* callback = reinterpret_cast<Callback*>(user_data);
        if (!callback || !poi) {
            return;
        }
        // an application exception must not unwind into the SDK worker
        try {
            (*callback)(event, *poi);
        }
        catch (...) {
        }
    }

    slamtec_aurora_sdk_session_handle_t _sdk;
    uint64_t _monitorId;
    Callback* _callback;
};


/**
 * @brief The POI manager class
 * @details Provides access to the points of interest stored by the device. A POI marks a
 *          meaningful location of the map; the device anchors it to a keyframe, so its pose
 *          keeps following the map while the map is optimized.
 *
 *          Query results are served from a client side cache whenever possible, so querying
 *          the location of a POI normally costs no network round trip. Cached entries are
 *          dropped as soon as the SDK observes something that may have moved the POI (its
 *          anchor keyframe changed, the POI itself changed on the device, the map was reset
 *          or reloaded, the device changed), and in any case after the cache lifetime
 *          (10 seconds by default, see setCacheLifetime).
 *
 *          The cache is fed by the map syncing stream, so it is only used while map data
 *          syncing is enabled, and a cached pose may lag the device by one polling round.
 *          Pass use_cached_value = false when the very latest pose is required.
 *
 *          RemoteSDKListener::onDeviceStatusChanged reports
 *          SLAMTEC_AURORA_SDK_DEVICE_POI_UPDATED whenever the POI set changes on the device.
 *          To follow the changes themselves instead of re-reading the set, register a POI
 *          update monitor (see monitorUpdates()): it reports each changed or removed POI
 *          through a callback, with no application polling.
 */
class POIManager : public Noncopyable {
    friend class RemoteSDK;

public:
    /**
     * @brief Add a new POI at the given pose
     * @details The device anchors the POI to the keyframe closest to the given pose and assigns
     *          its id. A non empty name must not be in use by another POI.
     * @param[in] name The name of the POI, may be empty
     * @param[in] pose The pose of the POI in the map coordinate system
     * @param[in] property The user defined data attached to the POI
     * @param[out] poi_out Receives the created POI, including its assigned id
     * @param[in] timeout_ms Timeout in milliseconds
     * @param[out] errcode Receives the error code, e.g. SLAMTEC_AURORA_SDK_ERRORCODE_ALREADY_EXIST
     *             when the name is already in use
     * @return True on success
     */
    bool add(const std::string& name, const slamtec_aurora_sdk_pose_se3_t& pose, int32_t property = 0,
        slamtec_aurora_sdk_poi_info_t* poi_out = nullptr,         uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr,
        slamtec_aurora_sdk_poi_status_t* status = nullptr) const
    {
        if (!isNameValid(name)) return failInvalidArgument(errcode);
        auto err = slamtec_aurora_sdk_poi_add(_sdk, name.c_str(), &pose, property, poi_out, status, timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Get one POI by its id
     * @param[in] poi_id The id of the POI
     * @param[out] poi_out Receives the POI information
     * @param[in] use_cached_value Set to false to always query the device
     * @param[in] timeout_ms Timeout in milliseconds
     * @param[out] errcode Receives the error code, SLAMTEC_AURORA_SDK_ERRORCODE_NOT_FOUND when
     *             no such POI exists
     * @return True on success
     */
    bool getById(uint64_t poi_id, slamtec_aurora_sdk_poi_info_t& poi_out, bool use_cached_value = true,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        return get(makeSelector(poi_id), poi_out, use_cached_value, timeout_ms, errcode);
    }

    /**
     * @brief Get one POI by its name
     * @param[in] name The name of the POI
     * @param[out] poi_out Receives the POI information
     * @param[in] use_cached_value Set to false to always query the device
     * @param[in] timeout_ms Timeout in milliseconds
     * @param[out] errcode Receives the error code, SLAMTEC_AURORA_SDK_ERRORCODE_NOT_FOUND when
     *             no such POI exists
     * @return True on success
     */
    bool getByName(const std::string& name, slamtec_aurora_sdk_poi_info_t& poi_out, bool use_cached_value = true,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        if (!isNameValid(name)) return failInvalidArgument(errcode);
        return get(makeSelector(name), poi_out, use_cached_value, timeout_ms, errcode);
    }

    /**
     * @brief Get one POI addressed by a selector
     */
    bool get(const slamtec_aurora_sdk_poi_selector_t& selector, slamtec_aurora_sdk_poi_info_t& poi_out,
        bool use_cached_value = true, uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr,
        slamtec_aurora_sdk_poi_status_t* status = nullptr) const
    {
        auto err = slamtec_aurora_sdk_poi_get(_sdk, &selector, &poi_out, use_cached_value ? 1 : 0, status, timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Get several POIs in one operation
     * @details A batch lookup can partially succeed. Whenever the device answered, pois_out
     *          and item_results hold one entry per requested POI, in the order the selectors
     *          listed them, and a POI that did not resolve leaves a placeholder record
     *          holding only the requested id, with its status in item_results. The return
     *          value is true only when every POI resolved.
     * @param[in] selectors The POIs to look up
     * @param[out] pois_out Receives the POI information
     * @param[in] use_cached_value Set to false to always query the device
     * @param[in] timeout_ms Timeout in milliseconds
     * @param[out] errcode Receives the error code
     * @param[out] item_results Receives the status of each requested POI, nullptr if not interested
     * @return True when every requested POI resolved
     */
    bool getMulti(const std::vector<slamtec_aurora_sdk_poi_selector_t>& selectors,
        std::vector<slamtec_aurora_sdk_poi_info_t>& pois_out, bool use_cached_value = true,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr,
        std::vector<slamtec_aurora_sdk_poi_item_result_t>* item_results = nullptr) const
    {
        pois_out.clear();
        if (item_results) item_results->clear();
        if (selectors.empty()) {
            if (errcode) *errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
            return true;
        }
        pois_out.resize(selectors.size());
        std::vector<slamtec_aurora_sdk_poi_item_result_t> results(selectors.size());
        size_t actualCount = 0;
        auto err = slamtec_aurora_sdk_poi_get_multi(_sdk, selectors.data(), selectors.size(),
            pois_out.data(), pois_out.size(), &actualCount,
            results.data(), results.size(), use_cached_value ? 1 : 0, timeout_ms);
        if (errcode) *errcode = err;
        // a batch can partially succeed: keep whatever the device answered, and let the
        // caller see which POIs resolved through item_results
        if (actualCount > results.size()) actualCount = results.size();
        results.resize(actualCount);
        if (item_results) *item_results = results;
        if (err == SLAMTEC_AURORA_SDK_ERRORCODE_INSUFFICIENT_BUFFER || actualCount == 0) {
            pois_out.clear();
            return false;
        }
        pois_out.resize(actualCount);
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Enumerate all the POIs stored by the device
     * @param[out] pois_out Receives every POI
     * @param[in] use_cached_value Set to false to always query the device
     * @param[in] timeout_ms Timeout in milliseconds
     * @param[out] errcode Receives the error code
     * @return True on success
     */
    bool getAll(std::vector<slamtec_aurora_sdk_poi_info_t>& pois_out, bool use_cached_value = true,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        pois_out.clear();
        slamtec_aurora_sdk_errorcode_t listErr = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
        RemotePOIList list = getList(use_cached_value, timeout_ms, &listErr);
        if (!list) {
            if (errcode) *errcode = listErr;
            return false;
        }
        const int count = list.getCount();
        pois_out.reserve(count);
        for (int i = 0; i < count; i++) {
            slamtec_aurora_sdk_poi_info_t info;
            if (list.getPOI(i, info)) {
                pois_out.push_back(info);
            }
        }
        if (errcode) *errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
        return true;
    }

    /**
     * @brief Enumerate all the POIs as a list object
     */
    RemotePOIList getList(bool use_cached_value = true,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        return RemotePOIList(slamtec_aurora_sdk_poi_get_list(_sdk, use_cached_value ? 1 : 0, timeout_ms, errcode));
    }

    /**
     * @brief Update one POI
     * @details Only the fields selected by update.fields are modified.
     * @param[in] update The update request
     * @param[out] poi_out Receives the updated POI
     * @param[in] timeout_ms Timeout in milliseconds
     * @param[out] errcode Receives the error code
     * @return True on success
     */
    bool update(const slamtec_aurora_sdk_poi_update_t& update, slamtec_aurora_sdk_poi_info_t* poi_out = nullptr, uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr,
        slamtec_aurora_sdk_poi_status_t* status = nullptr) const
    {
        auto err = slamtec_aurora_sdk_poi_update(_sdk, &update, poi_out, status, timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Update several POIs in one operation
     */
    bool updateMulti(const std::vector<slamtec_aurora_sdk_poi_update_t>& updates,
        std::vector<slamtec_aurora_sdk_poi_item_result_t>* item_results = nullptr,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        if (updates.empty()) {
            if (errcode) *errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
            return true;
        }
        // a batch can partially succeed, so keep what happened to each POI
        std::vector<slamtec_aurora_sdk_poi_item_result_t> results(updates.size());
        size_t actualCount = 0;
        auto err = slamtec_aurora_sdk_poi_update_multi(_sdk, updates.data(), updates.size(),
            results.data(), results.size(), &actualCount, timeout_ms);
        if (item_results) {
            results.resize(actualCount < results.size() ? actualCount : results.size());
            *item_results = std::move(results);
        }
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Move a POI to a new pose
     * @details The POI is re-anchored to the keyframe closest to the new pose.
     */
    bool setPose(uint64_t poi_id, const slamtec_aurora_sdk_pose_se3_t& pose,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        auto req = makeUpdate(makeSelector(poi_id));
        req.fields = SLAMTEC_AURORA_SDK_POI_FIELD_POSE;
        req.pose = pose;
        return update(req, nullptr, timeout_ms, errcode);
    }

    /**
     * @brief Change the user defined data of a POI
     */
    bool setProperty(uint64_t poi_id, int32_t property,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        auto req = makeUpdate(makeSelector(poi_id));
        req.fields = SLAMTEC_AURORA_SDK_POI_FIELD_PROPERTY;
        req.property = property;
        return update(req, nullptr, timeout_ms, errcode);
    }

    /**
     * @brief Rename a POI
     * @details An empty name is accepted and clears the name, leaving the POI addressable by
     *          id only; unnamed POIs are exempt from the name uniqueness rule.
     * @param[out] errcode SLAMTEC_AURORA_SDK_ERRORCODE_ALREADY_EXIST when the new name is in use
     */
    bool rename(uint64_t poi_id, const std::string& newName,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        if (!isNameValid(newName)) return failInvalidArgument(errcode);
        auto req = makeUpdate(makeSelector(poi_id));
        req.fields = SLAMTEC_AURORA_SDK_POI_FIELD_NAME;
        copyName(req.name, newName);
        return update(req, nullptr, timeout_ms, errcode);
    }

    /**
     * @brief Remove one POI by its id
     */
    bool removeById(uint64_t poi_id,         uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        return remove(makeSelector(poi_id), timeout_ms, errcode);
    }

    /**
     * @brief Remove one POI by its name
     */
    bool removeByName(const std::string& name,         uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        if (!isNameValid(name)) return failInvalidArgument(errcode);
        return remove(makeSelector(name), timeout_ms, errcode);
    }

    /**
     * @brief Remove one POI addressed by a selector
     */
    bool remove(const slamtec_aurora_sdk_poi_selector_t& selector,         uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr,
        slamtec_aurora_sdk_poi_status_t* status = nullptr) const
    {
        auto err = slamtec_aurora_sdk_poi_remove(_sdk, &selector, status, timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Remove several POIs in one operation
     */
    bool removeMulti(const std::vector<slamtec_aurora_sdk_poi_selector_t>& selectors,
        std::vector<slamtec_aurora_sdk_poi_item_result_t>* item_results = nullptr,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        if (selectors.empty()) {
            if (errcode) *errcode = SLAMTEC_AURORA_SDK_ERRORCODE_OK;
            return true;
        }
        // a batch can partially succeed, so keep what happened to each POI
        std::vector<slamtec_aurora_sdk_poi_item_result_t> results(selectors.size());
        size_t actualCount = 0;
        auto err = slamtec_aurora_sdk_poi_remove_multi(_sdk, selectors.data(), selectors.size(),
            results.data(), results.size(), &actualCount, timeout_ms);
        if (item_results) {
            results.resize(actualCount < results.size() ? actualCount : results.size());
            *item_results = std::move(results);
        }
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Remove all the POIs stored by the device
     */
    bool clear(
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr,
        slamtec_aurora_sdk_poi_status_t* status = nullptr) const
    {
        auto err = slamtec_aurora_sdk_poi_clear(_sdk, status, timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Monitor every POI for changes, without polling
     * @details Reports each changed or removed POI through the callback, whoever changed it:
     *          this client, another client, or the device itself when map optimization moves
     *          a POI's pose. Only actual changes are reported.
     *
     *          The monitor reports state as the SDK learns it, so it starts silent: call
     *          refreshCache() (or getAll() with use_cached_value = false) right after
     *          registering, and the current POI set arrives through the callback as the
     *          initial population.
     *
     *          With map data syncing enabled, monitoring is event driven and costs no
     *          periodic traffic while nothing changes; without it the SDK re-reads the POI
     *          set about once per second. See RemotePOIMonitor for the callback rules and
     *          the lifetime of the registration.
     * @param[in] callback The callback receiving the events
     * @param[out] errcode Receives the error code when the registration fails
     * @return The registration; invalid (isValid() == false) on failure
     */
    RemotePOIMonitor monitorUpdates(RemotePOIMonitor::Callback callback,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        return RemotePOIMonitor(_sdk, nullptr, std::move(callback), errcode);
    }

    /**
     * @brief Monitor one POI, addressed by a selector, for changes
     * @details An all-zero selector monitors every POI, like monitorUpdates() without one.
     */
    RemotePOIMonitor monitorUpdates(const slamtec_aurora_sdk_poi_selector_t& target,
        RemotePOIMonitor::Callback callback,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        return RemotePOIMonitor(_sdk, &target, std::move(callback), errcode);
    }

    /**
     * @brief Monitor the POI carrying the given id for changes
     */
    RemotePOIMonitor monitorUpdatesById(uint64_t poi_id, RemotePOIMonitor::Callback callback,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        return monitorUpdates(makeSelector(poi_id), std::move(callback), errcode);
    }

    /**
     * @brief Monitor the POI carrying the given name for changes
     * @details The monitor follows the POI through a rename: the event that renames it is
     *          still reported, later ones no longer match. The name must be non empty (an
     *          empty name cannot address a POI); use monitorUpdates() to monitor every POI.
     */
    RemotePOIMonitor monitorUpdatesByName(const std::string& name, RemotePOIMonitor::Callback callback,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        if (name.empty() || !isNameValid(name)) {
            failInvalidArgument(errcode);
            return RemotePOIMonitor();
        }
        return monitorUpdates(makeSelector(name), std::move(callback), errcode);
    }

    /**
     * @brief Set how long a cached POI stays valid, in milliseconds (0 disables the cache)
     * @details Defaults to 10000 ms.
     */
    bool setCacheLifetime(uint64_t lifetime_ms) const {
        return slamtec_aurora_sdk_poi_set_cache_lifetime(_sdk, lifetime_ms) == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Get the current POI cache lifetime in milliseconds
     */
    uint64_t getCacheLifetime() const {
        uint64_t lifetime = 0;
        slamtec_aurora_sdk_poi_get_cache_lifetime(_sdk, &lifetime);
        return lifetime;
    }

    /**
     * @brief Reload the POI cache from the device
     */
    bool refreshCache(uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT) const {
        return slamtec_aurora_sdk_poi_refresh_cache(_sdk, timeout_ms) == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Build a selector addressing a POI by its id
     */
    static slamtec_aurora_sdk_poi_selector_t makeSelector(uint64_t poi_id) {
        slamtec_aurora_sdk_poi_selector_t selector;
        memset(&selector, 0, sizeof(selector));
        selector.poi_id = poi_id;
        return selector;
    }

    /**
     * @brief Build a selector addressing a POI by its name
     */
    static slamtec_aurora_sdk_poi_selector_t makeSelector(const std::string& name) {
        slamtec_aurora_sdk_poi_selector_t selector;
        memset(&selector, 0, sizeof(selector));
        // an oversized name leaves the selector empty, which the C layer rejects rather
        // than addressing a different POI
        copyName(selector.name, name);
        return selector;
    }

    /**
     * @brief Build an empty update request addressing the given POI
     */
    static slamtec_aurora_sdk_poi_update_t makeUpdate(const slamtec_aurora_sdk_poi_selector_t& target) {
        slamtec_aurora_sdk_poi_update_t request;
        memset(&request, 0, sizeof(request));
        request.target = target;
        return request;
    }

    /**
     * @brief Check whether a POI name fits the wire format
     * @details A name that does not fit cannot be sent, and truncating it would address a
     *          different POI, so the calls above reject it with
     *          SLAMTEC_AURORA_SDK_ERRORCODE_INVALID_ARGUMENT.
     */
    // A name must fit the wire field with its terminator, and must not carry an embedded NUL:
    // the C boundary below reads a NUL terminated string, so "a\0b" would travel as "a" and
    // come back as something the caller never asked for. Empty is valid: it means the POI
    // carries no name, which both add() and rename() accept.
    static bool isNameValid(const std::string& name) {
        return name.size() < SLAMTEC_AURORA_SDK_POI_NAME_MAX_LEN
            && name.find('\0') == std::string::npos;
    }

protected:
    POIManager(slamtec_aurora_sdk_session_handle_t& sdk)
        : _sdk(sdk)
    {}

    // returns false when the name does not fit; the caller must not send a truncated one
    static bool copyName(char (&dest)[SLAMTEC_AURORA_SDK_POI_NAME_MAX_LEN], const std::string& src) {
        memset(dest, 0, SLAMTEC_AURORA_SDK_POI_NAME_MAX_LEN);
        if (!isNameValid(src)) {
            return false;
        }
        memcpy(dest, src.c_str(), src.size());
        return true;
    }

    static bool failInvalidArgument(slamtec_aurora_sdk_errorcode_t* errcode) {
        if (errcode) *errcode = SLAMTEC_AURORA_SDK_ERRORCODE_INVALID_ARGUMENT;
        return false;
    }

    slamtec_aurora_sdk_session_handle_t _sdk;
};

/** @} */ // end of Cxx_POI_Operations

}}} // namespace rp::standalone::aurora
