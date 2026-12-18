#include "i2c_bus.hpp"

#include "esp_check.h"
#include "esp_log.h"

namespace app::i2c
{
    namespace
    {
        constexpr const char *TAG = "i2c_bus";
        constexpr uint16_t I2CAddrMin = 0x08;
        constexpr uint16_t I2CAddrMax = 0x77;
    } // namespace

    esp_err_t MasterBus::init() noexcept
    {
        if (handle_ != nullptr)
            return ESP_ERR_INVALID_STATE;

        const i2c_master_bus_config_t config = {
            .i2c_port = -1,
            .sda_io_num = static_cast<gpio_num_t>(CONFIG_APP_I2C_SDA_GPIO),
            .scl_io_num = static_cast<gpio_num_t>(CONFIG_APP_I2C_SCL_GPIO),
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .glitch_ignore_cnt = 7,
            .intr_priority = 0,
            .trans_queue_depth = 0,
            .flags = {
                .enable_internal_pullup = false,
                .allow_pd = false,
            },
        };

        ESP_RETURN_ON_ERROR(i2c_new_master_bus(&config, &handle_),
                            TAG, "failed to create I2C bus");
        return ESP_OK;
    }

    esp_err_t MasterBus::deinit() noexcept
    {
        if (handle_ == nullptr)
            return ESP_OK;

        const esp_err_t err = i2c_del_master_bus(handle_);

        if (err == ESP_OK)
            handle_ = nullptr;

        return err;
    }

    esp_err_t MasterBus::scan() const noexcept
    {
        if (handle_ == nullptr)
            return ESP_ERR_INVALID_STATE;

        ESP_LOGI(TAG, "Scanning I2C bus...");

        int found = 0;
        for (uint16_t addr = I2CAddrMin; addr <= I2CAddrMax; ++addr)
        {
            if (i2c_master_probe(handle_, addr, CONFIG_APP_I2C_TIMEOUT_MS) == ESP_OK)
            {
                ESP_LOGI(TAG, "Found device at 0x%02X", addr);
                ++found;
            }
        }

        if (found == 0)
        {
            ESP_LOGW(TAG, "No I2C devices found");
        }
        else
        {
            ESP_LOGI(TAG, "Scan complete: %d device(s)", found);
        }

        return ESP_OK;
    }

    esp_err_t Device::add(MasterBus &bus,
                          uint16_t dev_addr, uint32_t scl_speed_hz) noexcept
    {
        if (!bus.valid() || handle_ != nullptr)
            return ESP_ERR_INVALID_ARG;

        const i2c_device_config_t config = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = dev_addr,
            .scl_speed_hz = scl_speed_hz,
            .scl_wait_us = 0,
            .flags = {
                .disable_ack_check = false,
            },
        };

        ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(bus.get(), &config, &handle_),
                            TAG, "failed to add I2C device");

        return ESP_OK;
    }

    esp_err_t Device::remove() noexcept
    {
        if (handle_ == nullptr)
            return ESP_OK;

        const esp_err_t err = i2c_master_bus_rm_device(handle_);

        if (err == ESP_OK)
            handle_ = nullptr;

        return err;
    }

} // namespace app::i2c