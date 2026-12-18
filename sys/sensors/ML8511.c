/*
 * Copyright (C) 2015 - 2020, IBEROXARXA SERVICIOS INTEGRALES, S.L.
 * Copyright (C) 2015 - 2020, Jaume Olivé Petrus (jolive@whitecatboard.org)
 *
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of the <organization> nor the
 *       names of its contributors may be used to endorse or promote products
 *       derived from this software without specific prior written permission.
 *     * The WHITECAT logotype cannot be changed, you can remove it, but you
 *       cannot change it in any way. The WHITECAT logotype is:
 *
 *          /\       /\
 *         /  \_____/  \
 *        /_____________\
 *        W H I T E C A T
 *
 *     * Redistributions in binary form must retain all copyright notices printed
 *       to any local or remote output device. This include any reference to
 *       Lua RTOS, whitecatboard.org, Lua, and other copyright notices that may
 *       appear in the future.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Lua RTOS, ML8511 sensor (UV Light Intensity)
 */

#include "sdkconfig.h"

#if CONFIG_LUA_RTOS_LUA_USE_SENSOR
#if CONFIG_LUA_RTOS_USE_SENSOR_ML8511

#define ML8511_SAMPLES 10

#include <math.h>
#include <string.h>

#include <sys/driver.h>
#include <sys/delay.h>

#include <drivers/sensor.h>
#include <drivers/adc.h>
#include <drivers/gpio.h>

driver_error_t *ML8511_presetup(sensor_instance_t *unit);
driver_error_t *ML8511_acquire(sensor_instance_t *unit, sensor_value_t *values);
driver_error_t *ML8511_set(sensor_instance_t *unit, const char *id, sensor_value_t *setting);
driver_error_t *ML8511_unsetup(sensor_instance_t *unit);

/*
 * (Lua-RTOS) See the sensor-property note in notes/design-flaws.md: the
 * property indexes are resolved from the declared ids at presetup and held
 * per instance, so no positional index is hand-maintained.
 */
typedef struct {
    int calibration;
    int enable;
} ML8511_property_idx;

/*
 * The per-instance property-index cache: presetup installs it into
 * unit->args after resolving the declared ids; a driver error there means
 * the property table was edited, not that this code is wrong.
 */
static driver_error_t *ML8511_resolve_properties(sensor_instance_t *unit) {
    ML8511_property_idx *idx = (ML8511_property_idx *)calloc(1, sizeof(ML8511_property_idx));
    if (!idx) {
        return driver_error(SENSOR_DRIVER, SENSOR_ERR_NOT_ENOUGH_MEMORY, NULL);
    }

    idx->calibration = sensor_property_index(unit->sensor, "calibration");
    idx->enable = sensor_property_index(unit->sensor, "enable signal");

    if ((idx->calibration < 0) || (idx->enable < 0)) {
        free(idx);
        return driver_error(SENSOR_DRIVER, SENSOR_ERR_NOT_FOUND,
                "ML8511 property id not found");
    }

    unit->args = idx;

    return NULL;
}

// Sensor specification and registration
static const sensor_t __attribute__((used,unused,section(".sensors"))) ML8511_sensor = {
	.id = "ML8511",
	.interface = {
		{.type = ADC_INTERFACE},
	},
	.data = {
		{.id = "intensity",  .type = SENSOR_DATA_FLOAT},
	},
	.properties = {
		{.id = "calibration"  ,.type = SENSOR_DATA_FLOAT},
		{.id = "enable signal",.type = SENSOR_DATA_INT},
	},
	.presetup = ML8511_presetup,
	.setup = NULL,
	.unsetup = ML8511_unsetup,
	.acquire = ML8511_acquire,
	.set = ML8511_set
};

/*
 * Operation functions
 */

driver_error_t *ML8511_presetup(sensor_instance_t *unit) {
	driver_error_t *error;

	unit->setup[0].adc.max = CONFIG_LUA_RTOS_VDD;

	if ((error = ML8511_resolve_properties(unit))) {
		return error;
	}

	ML8511_property_idx *idx = (ML8511_property_idx *)unit->args;

	// Calibration = 0.0: calibration is declared SENSOR_DATA_FLOAT, the
	// presetup used to write the union's integerd member (the audit's
	// union-member mixing example); write the float member.
	unit->properties[idx->calibration].floatd.value = 0.0f;
	unit->properties[idx->calibration].type = SENSOR_DATA_FLOAT;

	unit->properties[idx->enable].type = SENSOR_DATA_INT;
	unit->properties[idx->enable].integerd.value = -1; // No enable signal

	return NULL;
}

driver_error_t *ML8511_acquire(sensor_instance_t *unit, sensor_value_t *values) {
	driver_error_t *error;
	double mvolts;
	double volts;

	// Enable, if enable signal is used
	ML8511_property_idx *idx = (ML8511_property_idx *)unit->args;

	if (unit->properties[idx->enable].integerd.value >= 0) {
		error = gpio_pin_set(unit->properties[idx->enable].integerd.value);
		if (error) {
			return error;
		}

		delay(1);
	}


	// Read average for some samples
	if ((error = adc_read_avg(&unit->setup[0].adc.h, ML8511_SAMPLES, NULL, &mvolts))) {
		return error;
	}

	// Disable, if enable signal is used
	if (unit->properties[idx->enable].integerd.value >= 0) {
		error = gpio_pin_clr(unit->properties[idx->enable].integerd.value);
		if (error) {
			return error;
		}
	}

	// Convert mvolts to volts
	volts = mvolts / 1000.0;

	// Convert, 2 decimal places
	values[0].floatd.value = roundf(100 * (((volts - 2.2) / 0.129) + 10)) / 100;
	values[0].floatd.value += unit->properties[idx->calibration].floatd.value;

	return NULL;
}

// The per-instance property-index cache is owned by this driver: free it
// when the instance goes away
driver_error_t *ML8511_unsetup(sensor_instance_t *unit) {
    if (unit->args) {
        free(unit->args);
        unit->args = NULL;
    }

    return NULL;
}

driver_error_t *ML8511_set(sensor_instance_t *unit, const char *id, sensor_value_t *setting) {
	driver_error_t *error;

	ML8511_property_idx *idx = (ML8511_property_idx *)unit->args;

	if (strcmp(id,"calibration") == 0) {
		memcpy(&unit->properties[idx->calibration], setting, sizeof(sensor_value_t));
	} else if (strcmp(id,"enable signal") == 0) {
		memcpy(&unit->properties[idx->enable], setting, sizeof(sensor_value_t));

		if (unit->properties[idx->enable].integerd.value >= 0) {
			error = gpio_pin_output(unit->properties[idx->enable].integerd.value);
			if (error) {
				return error;
			}

			error = gpio_pin_clr(unit->properties[idx->enable].integerd.value);
			if (error) {
				return error;
			}
		}
	}

	return NULL;
}

#endif
#endif
