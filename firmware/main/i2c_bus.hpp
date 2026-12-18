#pragma once

#include <cstdint>
#include <utility>

#include "esp_err.h"
#include "driver/i2c_master.h"

/// @brief Application I2C bus and device wrappers.
namespace app::i2c
{
    /// @brief RAII wrapper owning an ESP-IDF I2C master bus handle.
    /// @note Must outlive any Device instances attached to this bus.
    class MasterBus
    {
    private:
        /// @brief Owned ESP-IDF I2C master bus handle.
        i2c_master_bus_handle_t handle_ = nullptr;

    public:
        /// @brief Constructs an empty bus wrapper with a null handle.
        MasterBus() = default;

        /// @brief Destroys the bus wrapper and deinitializes the bus if active.
        ~MasterBus() { static_cast<void>(deinit()); }

        /// @brief Copy constructor is deleted to prevent duplicate handle ownership.
        MasterBus(const MasterBus &) = delete;

        /// @brief Copy assignment is deleted to prevent duplicate handle ownership.
        MasterBus &operator=(const MasterBus &) = delete;

        /// @brief Move constructor transfers bus handle ownership from another instance.
        /// @param other Source bus wrapper; left with a null handle.
        MasterBus(MasterBus &&other) noexcept
            : handle_(std::exchange(other.handle_, nullptr)) {}

        /// @brief Move assignment releases any current bus and takes ownership from another instance.
        /// @param other Source bus wrapper; left with a null handle.
        /// @return Reference to this bus wrapper.
        MasterBus &operator=(MasterBus &&other) noexcept
        {
            if (this != &other)
            {
                static_cast<void>(deinit());
                handle_ = std::exchange(other.handle_, nullptr);
            }
            return *this;
        }

        /// @brief Initializes the I2C master bus using project Kconfig pins and settings.
        /// @return
        ///         ESP_OK: Bus initialized successfully.
        ///         ESP_ERR_INVALID_ARG: Invalid bus configuration argument.
        ///         ESP_ERR_NO_MEM: Insufficient memory to allocate bus resources.
        ///         ESP_ERR_NOT_FOUND: No free I2C controller port available.
        esp_err_t init() noexcept;

        /// @brief Deinitializes the I2C master bus and resets the internal handle to null.
        /// @return ESP_OK on success or if already uninitialized, or an ESP-IDF error code.
        esp_err_t deinit() noexcept;

        /// @brief Probes the bus for responding 7-bit I2C addresses and logs results.
        /// @return ESP_OK if the scan completes, or an ESP-IDF error code on failure.
        esp_err_t scan() const noexcept;

        /// @brief Checks whether the underlying I2C master bus handle is initialized.
        /// @return true if handle_ is non-null, false otherwise.
        [[nodiscard]] bool valid() const noexcept { return handle_ != nullptr; }

        /// @brief Returns the underlying ESP-IDF bus handle without transferring ownership.
        /// @return Active i2c_master_bus_handle_t or nullptr if uninitialized.
        [[nodiscard]] i2c_master_bus_handle_t get() const noexcept { return handle_; }
    };

    /// @brief RAII wrapper owning an ESP-IDF I2C master device handle on a MasterBus.
    /// @note Destroy or remove this device before deinitializing its parent MasterBus.
    class Device
    {
    private:
        /// @brief Owned ESP-IDF I2C master device handle.
        i2c_master_dev_handle_t handle_ = nullptr;

    public:
        /// @brief Constructs an empty device wrapper with a null handle.
        Device() = default;

        /// @brief Destroys the device wrapper and removes the device from the bus if active.
        ~Device() { static_cast<void>(remove()); }

        /// @brief Copy constructor is deleted to prevent duplicate handle ownership.
        Device(const Device &) = delete;

        /// @brief Copy assignment is deleted to prevent duplicate handle ownership.
        Device &operator=(const Device &) = delete;

        /// @brief Move constructor transfers device handle ownership from another instance.
        /// @param other Source device wrapper; left with a null handle.
        Device(Device &&other) noexcept
            : handle_(std::exchange(other.handle_, nullptr)) {}

        /// @brief Move assignment releases any current device and takes ownership from another instance.
        /// @param other Source device wrapper; left with a null handle.
        /// @return Reference to this device wrapper.
        Device &operator=(Device &&other) noexcept
        {
            if (this != &other)
            {
                static_cast<void>(remove());
                handle_ = std::exchange(other.handle_, nullptr);
            }
            return *this;
        }

        /// @brief Registers an I2C slave device on an initialized MasterBus.
        /// @param bus Initialized I2C master bus that will host the device.
        /// @param dev_addr 7-bit or 10-bit I2C device address.
        /// @param scl_speed_hz SCL clock frequency in Hz (for example, 100000 or 400000).
        /// @return
        ///         ESP_OK: Device added successfully.
        ///         ESP_ERR_INVALID_ARG: Invalid bus handle, address, or clock configuration.
        ///         ESP_ERR_NO_MEM: Insufficient memory to allocate device resources.
        esp_err_t add(MasterBus &bus, uint16_t dev_addr,
                      uint32_t scl_speed_hz) noexcept;

        /// @brief Removes the I2C device from the bus and resets the internal handle to null.
        /// @return ESP_OK on success or if already uninitialized, or an ESP-IDF error code.
        esp_err_t remove() noexcept;

        /// @brief Checks whether the underlying I2C master device handle is initialized.
        /// @return true if handle_ is non-null, false otherwise.
        [[nodiscard]] bool valid() const noexcept { return handle_ != nullptr; }

        /// @brief Returns the underlying ESP-IDF device handle without transferring ownership.
        /// @return Active i2c_master_dev_handle_t or nullptr if uninitialized.
        [[nodiscard]] i2c_master_dev_handle_t get() const noexcept { return handle_; }
    };

} // namespace app::i2c