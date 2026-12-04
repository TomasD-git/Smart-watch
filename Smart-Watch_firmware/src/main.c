#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/display.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

#include "bmi270_aux_mag.h"
#include "bq25_charger.h"

LOG_MODULE_REGISTER(custom_watch, LOG_LEVEL_INF);
static const struct device *const imu_dev = DEVICE_DT_GET(DT_NODELABEL(bmi270));
static const struct device *const fuelgauge_dev = DEVICE_DT_GET(DT_NODELABEL(max17048));
static const struct device *const eink_dev = DEVICE_DT_GET(DT_NODELABEL(eink));
static const struct spi_dt_spec bmi_raw_spi = SPI_DT_SPEC_GET(
	DT_NODELABEL(bmi270), SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_OP_MODE_MASTER, 0);
static const struct gpio_dt_spec bq_ce = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), bq_ce_gpios);
static const struct gpio_dt_spec bq_pg = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), bq_pg_gpios);
static const struct gpio_dt_spec bq_int = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), bq_int_gpios);
static struct bq25_charger charger;
static void draw_boot_screen(void)
{
	struct display_capabilities caps;
	static uint8_t framebuf[200 * 200 / 8];
	struct display_buffer_descriptor desc = {
		.buf_size = sizeof(framebuf),
		.width = 200,
		.height = 200,
		.pitch = 200,
	};
	if (!device_is_ready(eink_dev)) {	
		return;
	}
	display_get_capabilities(eink_dev, &caps);
	memset(framebuf, 0xFF, sizeof(framebuf)); 
	display_write(eink_dev, 0, 0, &desc, framebuf);
	display_blanking_off(eink_dev);
	LOG_INF("e-ink cleared, %ux%u", caps.x_resolution, caps.y_resolution);
}
static void imu_poll(void)
{
	struct sensor_value ax, ay, az, gx, gy, gz;
	struct bmi270_aux_mag_sample mag;

	if (!device_is_ready(imu_dev)) {
		LOG_ERR("BMI270 not ready");
		return;
	}
	if (sensor_sample_fetch(imu_dev) < 0) {
		LOG_WRN("IMU sample fetch failed");
		return;
	}
	sensor_channel_get(imu_dev, SENSOR_CHAN_ACCEL_X, &ax);
	sensor_channel_get(imu_dev, SENSOR_CHAN_ACCEL_Y, &ay);
	sensor_channel_get(imu_dev, SENSOR_CHAN_ACCEL_Z, &az);
	sensor_channel_get(imu_dev, SENSOR_CHAN_GYRO_X, &gx);
	sensor_channel_get(imu_dev, SENSOR_CHAN_GYRO_Y, &gy);
	sensor_channel_get(imu_dev, SENSOR_CHAN_GYRO_Z, &gz);

	LOG_INF("accel (m/s^2): %d.%06d %d.%06d %d.%06d",
		ax.val1, ax.val2, ay.val1, ay.val2, az.val1, az.val2);
	if (bmi270_aux_mag_read(&bmi_raw_spi, &mag) == 0) {
		LOG_INF("mag (raw counts): x=%d y=%d z=%d", mag.x, mag.y, mag.z);
	}
}
static void fuelgauge_poll(void)
{
	struct sensor_value soc;
	if (!device_is_ready(fuelgauge_dev)) {
		LOG_ERR("MAX17048 not ready");
		return;
	}
	if (sensor_sample_fetch(fuelgauge_dev) < 0) {
		LOG_WRN("fuel gauge fetch failed");
		return;
	}
	sensor_channel_get(fuelgauge_dev, SENSOR_CHAN_GAUGE_STATE_OF_CHARGE, &soc);
	LOG_INF("battery: %d%%", soc.val1);
}
int main(void)
{
	LOG_INF("Custom Watch booting");
	draw_boot_screen();
	if (device_is_ready(imu_dev)) {
		bmi270_aux_mag_init(&bmi_raw_spi);
	}
	if (bq25_charger_init(&charger, &bq_ce, &bq_pg, &bq_int) == 0) {
		bq25_charger_enable(&charger, true);
		LOG_INF("charger PG=%d", bq25_charger_power_good(&charger));
	}
	while (1) {
		imu_poll();
		fuelgauge_poll();
		k_sleep(K_SECONDS(2));
	}
	return 0;
}
