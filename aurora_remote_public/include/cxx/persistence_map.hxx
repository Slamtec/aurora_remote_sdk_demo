/*
 *  SLAMTEC Aurora Remote SDK
 *  Persistence Map Manager C++ Wrapper
 *
 *  Copyright 2013 - 2026 SLAMTEC Co., Ltd.
 *  http://www.slamtec.com
 *
 *  At least C++14 is required
 */

#pragma once

#include "slamtec_remote_objects.hxx"

namespace rp { namespace standalone { namespace aurora {

/**
 * @brief Persistence Map List wrapper class
 * @details C++ wrapper class around slamtec_aurora_sdk_persistence_map_list_t handle.
 *          Provides convenient access to the stored map list.
 *          The handle is automatically destroyed when this object goes out of scope.
 * @ingroup Cxx_PersistenceMap_Operations Persistence Map Operations
 */
class RemotePersistenceMapList : public Noncopyable {
public:
    /**
     * @brief Construct from handle (takes ownership)
     * @param[in] handle The map list handle (ownership is transferred)
     */
    explicit RemotePersistenceMapList(slamtec_aurora_sdk_persistence_map_list_t handle = nullptr)
        : _handle(handle)
    {}

    /**
     * @brief Move constructor
     */
    RemotePersistenceMapList(RemotePersistenceMapList&& other) noexcept
        : _handle(other._handle)
    {
        other._handle = nullptr;
    }

    /**
     * @brief Move assignment operator
     */
    RemotePersistenceMapList& operator=(RemotePersistenceMapList&& other) noexcept {
        if (this != &other) {
            if (_handle) {
                slamtec_aurora_sdk_persistence_map_list_destroy(_handle);
            }
            _handle = other._handle;
            other._handle = nullptr;
        }
        return *this;
    }

    /**
     * @brief Destructor - destroys the handle
     */
    ~RemotePersistenceMapList() {
        if (_handle) {
            slamtec_aurora_sdk_persistence_map_list_destroy(_handle);
        }
    }

    /**
     * @brief Check if the handle is valid
     * @return True if valid, false otherwise
     */
    bool isValid() const { return _handle != nullptr; }

    /**
     * @brief Bool conversion operator
     */
    explicit operator bool() const { return isValid(); }

    /**
     * @brief Get the underlying handle
     * @return The map list handle
     */
    slamtec_aurora_sdk_persistence_map_list_t getHandle() const { return _handle; }

    /**
     * @brief Get the number of maps in the list
     * @return Number of maps, or 0 on error
     */
    int getCount() const {
        if (!_handle) return 0;
        int count = slamtec_aurora_sdk_persistence_map_list_get_count(_handle);
        return count > 0 ? count : 0;
    }

    /**
     * @brief Get map info by index
     * @param[in] index Map index (0-based)
     * @param[out] info_out Output map info structure
     * @return True on success, false on error
     */
    bool getMap(int index, slamtec_aurora_sdk_persistence_map_file_info_t& info_out) const {
        if (!_handle) return false;
        return slamtec_aurora_sdk_persistence_map_list_get_map(_handle, index, &info_out) == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

private:
    slamtec_aurora_sdk_persistence_map_list_t _handle;
};

/**
 * @brief Persistence Map Manager
 * @details C++ wrapper class for managing on-device persistence maps via the Aurora Remote SDK.
 *          This class provides a convenient interface to save, load, delete, rename maps and query status.
 * @ingroup Cxx_PersistenceMap_Operations Persistence Map Operations
 */
class PersistenceMapManager : public Noncopyable {
    friend class RemoteSDK;
public:

    /**
     * @brief Get current persistence map manager status
     * @param[out] status_out Output status structure
     * @param[in] timeout_ms Timeout in milliseconds (default: 5000ms)
     * @param[out] errcode Optional pointer to receive error code
     * @return True on success, false on failure
     */
    bool getStatus(
        slamtec_aurora_sdk_persistence_map_status_t& status_out,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        auto err = slamtec_aurora_sdk_persistence_map_get_status(_sdk, &status_out, timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Get list of stored maps
     * @param[in] timeout_ms Timeout in milliseconds (default: 5000ms)
     * @return RemotePersistenceMapList wrapper object (check isValid() for success)
     */
    RemotePersistenceMapList getMapList(
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT) const
    {
        auto handle = slamtec_aurora_sdk_persistence_map_get_map_list(_sdk, timeout_ms);
        return RemotePersistenceMapList(handle);
    }

    /**
     * @brief Save current VSLAM map to device storage
     * @param[in] filename Optional filename (empty for auto-generated)
     * @param[out] response_out Optional output response structure
     * @param[in] timeout_ms Timeout in milliseconds (default: 5000ms)
     * @param[out] errcode Optional pointer to receive error code
     * @return True on success (operation queued), false on failure
     */
    bool saveMap(
        const std::string& filename = "",
        slamtec_aurora_sdk_persistence_map_op_response_t* response_out = nullptr,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        auto err = slamtec_aurora_sdk_persistence_map_save(
            _sdk, filename.empty() ? nullptr : filename.c_str(), response_out, timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Load a VSLAM map from device storage
     * @param[in] filename The filename to load
     * @param[out] response_out Optional output response structure
     * @param[in] timeout_ms Timeout in milliseconds (default: 5000ms)
     * @param[out] errcode Optional pointer to receive error code
     * @return True on success (operation queued), false on failure
     */
    bool loadMap(
        const std::string& filename,
        slamtec_aurora_sdk_persistence_map_op_response_t* response_out = nullptr,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        auto err = slamtec_aurora_sdk_persistence_map_load(
            _sdk, filename.c_str(), response_out, timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    bool loadMap(
        const std::string& filename,
        const slamtec_aurora_sdk_pose_se3_t& resume_pose_twb,
        slamtec_aurora_sdk_persistence_map_op_response_t* response_out = nullptr,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        auto err = slamtec_aurora_sdk_persistence_map_load_with_pose(
            _sdk, filename.c_str(), &resume_pose_twb, response_out, timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Delete a map file from device storage
     * @param[in] filename The filename to delete
     * @param[out] response_out Optional output response structure
     * @param[in] timeout_ms Timeout in milliseconds (default: 5000ms)
     * @param[out] errcode Optional pointer to receive error code
     * @return True on success (operation queued), false on failure
     */
    bool deleteMap(
        const std::string& filename,
        slamtec_aurora_sdk_persistence_map_op_response_t* response_out = nullptr,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        auto err = slamtec_aurora_sdk_persistence_map_delete(
            _sdk, filename.c_str(), response_out, timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Rename a map file on device storage
     * @param[in] filename The current filename
     * @param[in] newFilename The new filename
     * @param[out] response_out Optional output response structure
     * @param[in] timeout_ms Timeout in milliseconds (default: 5000ms)
     * @param[out] errcode Optional pointer to receive error code
     * @return True on success (operation queued), false on failure
     */
    bool renameMap(
        const std::string& filename,
        const std::string& newFilename,
        slamtec_aurora_sdk_persistence_map_op_response_t* response_out = nullptr,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        auto err = slamtec_aurora_sdk_persistence_map_rename(
            _sdk, filename.c_str(), newFilename.c_str(), response_out, timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Configure auto-load settings
     * @param[in] enabled True to enable, false to disable
     * @param[in] filename The map filename for auto-load (ignored when disabling)
     * @param[in] timeout_ms Timeout in milliseconds (default: 5000ms)
     * @param[out] errcode Optional pointer to receive error code
     * @return True on success, false on failure
     */
    bool setAutoLoad(
        bool enabled,
        const std::string& filename = "",
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        auto err = slamtec_aurora_sdk_persistence_map_set_auto_load(
            _sdk, enabled ? 1 : 0, filename.c_str(), timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

    /**
     * @brief Configure where the device considers itself once the auto-loaded map is back
     * @details Companion to setAutoLoad, which owns whether auto-load runs and which file it
     *          loads. These options only say where the device should place itself afterwards,
     *          and the two calls write disjoint fields - neither clears the other's.
     *          Zero the structure before filling it in, so unset (and future) fields read as
     *          defaults; all-zero means no startup pose, which is the original behaviour.
     * @param[in] options The auto-load options; see slamtec_aurora_sdk_persistence_map_auto_load_options_t
     * @param[in] timeout_ms Timeout in milliseconds (default: 5000ms)
     * @param[out] errcode Optional pointer to receive error code
     * @return True on success, false on failure
     */
    bool setAutoLoadOptions(
        const slamtec_aurora_sdk_persistence_map_auto_load_options_t& options,
        uint64_t timeout_ms = SLAMTEC_AURORA_SDK_REMOTE_SERVER_DEFAULT_TIMEOUT,
        slamtec_aurora_sdk_errorcode_t* errcode = nullptr) const
    {
        auto err = slamtec_aurora_sdk_persistence_map_set_auto_load_options(
            _sdk, &options, timeout_ms);
        if (errcode) *errcode = err;
        return err == SLAMTEC_AURORA_SDK_ERRORCODE_OK;
    }

protected:
    PersistenceMapManager(slamtec_aurora_sdk_session_handle_t& sdk)
        : _sdk(sdk)
    {}

    slamtec_aurora_sdk_session_handle_t _sdk;
};

}}} // namespace rp::standalone::aurora
