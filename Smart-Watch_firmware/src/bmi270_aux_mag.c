#include "bmi270_aux_mag.h"
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(bmi270_aux_mag, LOG_LEVEL_INF);


#define BMI270_REG_AUX_X_LSB     0x04 
#define BMI270_REG_AUX_IF_CONF   0x44 
#define BMI270_REG_AUX_DEV_ID    0x4B 
#define BMI270_REG_AUX_RD_ADDR   0x4C 
#define BMI270_REG_AUX_WR_ADDR   0x4D
#define BMI270_REG_AUX_WR_DATA   0x4E 
#define BMI270_REG_PWR_CTRL      0x7D

#define BMM150_I2C_ADDR          0x10 
#define BMM150_REG_POWER_CTRL    0x4B
#define BMM150_REG_OPMODE        0x4C
#define BMM150_POWER_ON          0x01
#define BMM150_OPMODE_NORMAL     0x00

#define SPI_READ_BIT             0x80

static int bmi_reg_write(const struct spi_dt_spec *spi, uint8_t reg, uint8_t val)
{
	uint8_t tx[2] = { (uint8_t)(reg & 0x7F), val };
	struct spi_buf txb = { .buf = tx, .len = sizeof(tx) };
	struct spi_buf_set txs = { .buffers = &txb, .count = 1 };
	return spi_write_dt(spi, &txs);
}

static int bmi_reg_read(const struct spi_dt_spec *spi, uint8_t reg,
			 uint8_t *buf, size_t len)
{
	uint8_t tx[2] = { (uint8_t)(reg | SPI_READ_BIT), 0x00 };
	uint8_t rx_hdr[2];
	struct spi_buf txb = { .buf = tx, .len = sizeof(tx) };
	struct spi_buf_set txs = { .buffers = &txb, .count = 1 };
	struct spi_buf rxb[2] = {
		{ .buf = rx_hdr, .len = sizeof(rx_hdr) },
		{ .buf = buf, .len = len },
	};
	struct spi_buf_set rxs = { .buffers = rxb, .count = 2 };
	return spi_transceive_dt(spi, &txs, &rxs);
}

int bmi270_aux_mag_init(const struct spi_dt_spec *spi)
{
	int ret;
	ret = bmi_reg_write(spi, BMI270_REG_AUX_DEV_ID, BMM150_I2C_ADDR << 1);
	if (ret) {
		LOG_ERR("aux dev id write failed: %d", ret);
		return ret;
	}
	ret = bmi_reg_write(spi, BMI270_REG_AUX_IF_CONF, 0x03);
	if (ret) {
		return ret;
	}
	k_msleep(2);
	ret = bmi_reg_write(spi, BMI270_REG_AUX_WR_ADDR, BMM150_REG_POWER_CTRL);
	if (ret) {
		return ret;
	}
	ret = bmi_reg_write(spi, BMI270_REG_AUX_WR_DATA, BMM150_POWER_ON);
	if (ret) {
		return ret;
	}
	k_msleep(5);

	ret = bmi_reg_write(spi, BMI270_REG_AUX_WR_ADDR, BMM150_REG_OPMODE);
	if (ret) {
		return ret;
	}
	ret = bmi_reg_write(spi, BMI270_REG_AUX_WR_DATA, BMM150_OPMODE_NORMAL);
	if (ret) {
		return ret;
	}
	k_msleep(5);

	ret = bmi_reg_write(spi, BMI270_REG_AUX_RD_ADDR, 0x42);
	if (ret) {
		return ret;
	}
	LOG_INF("BMI270 aux-mag bridge configured");
	return 0;
}
int bmi270_aux_mag_read(const struct spi_dt_spec *spi,
			 struct bmi270_aux_mag_sample *out)
{
	uint8_t raw[6];
	int ret = bmi_reg_read(spi, BMI270_REG_AUX_X_LSB, raw, sizeof(raw));
	if (ret) {
		return ret;
	}
	out->x = (int16_t)(((raw[1] << 8) | raw[0])) >> 3;
	out->y = (int16_t)(((raw[3] << 8) | raw[2])) >> 3;
	out->z = (int16_t)(((raw[5] << 8) | raw[4])) >> 1;
	return 0;
}
