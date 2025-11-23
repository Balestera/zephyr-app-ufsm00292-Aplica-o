#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(sensor_lux, LOG_LEVEL_INF);

// ---- CONFIGURAÇÕES DE HARDWARE ----

// ADC
#define ADC_NODE DT_PATH(zephyr_user, sensor_luminosidade)
#define ADC_CHANNEL 1
#define ADC_RESOLUTION 12
#define ADC_GAIN ADC_GAIN_1
#define ADC_REFERENCE ADC_REF_INTERNAL
#define ADC_ACQUISITION_TIME ADC_ACQ_TIME_DEFAULT

// LED
#define LED_NODE DT_ALIAS(led0)

static const struct device *adc_dev;
static const struct device *led_dev;

// Buffer de leitura ADC
static int16_t sample_buffer;

// Média móvel
#define AVG_WINDOW 10
static int32_t avg_sum = 0;
static int16_t buffer_vals[AVG_WINDOW];
static uint8_t idx = 0;

void adc_init(void) {
    adc_dev = DEVICE_DT_GET(ADC_NODE);
    if (!device_is_ready(adc_dev)) {
        LOG_ERR("ADC não encontrado");
        return;
    }
}

int32_t adc_read_value(void) {
    struct adc_channel_cfg cfg = {
        .gain = ADC_GAIN,
        .reference = ADC_REFERENCE,
        .acquisition_time = ADC_ACQUISITION_TIME,
        .channel_id = ADC_CHANNEL,
        .differential = 0,
    };
    adc_channel_setup(adc_dev, &cfg);

    const struct adc_sequence seq = {
        .channels = BIT(ADC_CHANNEL),
        .buffer = &sample_buffer,
        .buffer_size = sizeof(sample_buffer),
        .resolution = ADC_RESOLUTION,
    };

    adc_read(adc_dev, &seq);
    return sample_buffer;
}

int32_t media_movel(int16_t novo) {
    avg_sum -= buffer_vals[idx];
    buffer_vals[idx] = novo;
    avg_sum += novo;

    idx = (idx + 1) % AVG_WINDOW;
    return avg_sum / AVG_WINDOW;
}

void led_control(int32_t lux) {
    if (lux < 800) gpio_pin_set(led_dev, 0, 1);
    else gpio_pin_set(led_dev, 0, 0);
}

// -------- MAIN --------

int main(void) {
    LOG_INF("Sensor de luminosidade inicializado!");

    adc_init();

    led_dev = DEVICE_DT_GET(LED_NODE);
    gpio_pin_configure(led_dev, 0, GPIO_OUTPUT_ACTIVE);

    while (1) {
        int32_t adc_raw = adc_read_value();
        int32_t lum = media_movel(adc_raw);

        LOG_INF("luminosidade ADC=%d | média=%d", adc_raw, lum);

        led_control(lum);

        k_sleep(K_MSEC(500));
    }
}
