#include "bq25_charger.h"
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(bq25_charger, LOG_LEVEL_INF);
int bq25_charger_init(struct bq25_charger *chg,
		       const struct gpio_dt_spec *ce,
		       const struct gpio_dt_spec *pg,
		       const struct gpio_dt_spec *irq)
{
	int ret;
	chg->ce_gpio = *ce;
	chg->pg_gpio = *pg;
	chg->int_gpio = *irq;
	if (!gpio_is_ready_dt(&chg->ce_gpio) ||
	    !gpio_is_ready_dt(&chg->pg_gpio) ||
	    !gpio_is_ready_dt(&chg->int_gpio)) {
		LOG_ERR("charger GPIOs not ready");
		return -ENODEV;
	}
	ret = gpio_pin_configure_dt(&chg->ce_gpio, GPIO_OUTPUT_ACTIVE);
	if (ret) {
		return ret;
	}
	ret = gpio_pin_configure_dt(&chg->pg_gpio, GPIO_INPUT);
	if (ret) {
		return ret;
	}
	ret = gpio_pin_configure_dt(&chg->int_gpio, GPIO_INPUT);
	if (ret) {
		return ret;
	}
	return 0;
}
int bq25_charger_enable(struct bq25_charger *chg, bool enable)
{
	return gpio_pin_set_dt(&chg->ce_gpio, enable ? 0 : 1);
}
bool bq25_charger_power_good(struct bq25_charger *chg)
{
	return gpio_pin_get_dt(&chg->pg_gpio) > 0;
}
