#include "i2c_bus.hpp"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

namespace
{
    constexpr const char *TAG = "app_main";
} // namespace

/// @brief Application main entry point.
extern "C" void app_main()
{
    app::i2c::MasterBus bus;

    if (const esp_err_t err = bus.init(); err != ESP_OK)
    {
        ESP_LOGE(TAG, "Bus init failed: %s", esp_err_to_name(err));
        return;
    }

    static_cast<void>(bus.scan());

    while (true)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}