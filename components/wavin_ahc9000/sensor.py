from __future__ import annotations

import esphome.codegen as cg
from esphome.components import sensor
import esphome.config_validation as cv
from esphome.const import (
    CONF_TYPE,
    DEVICE_CLASS_BATTERY,
    DEVICE_CLASS_CURRENT,
    DEVICE_CLASS_HUMIDITY,
    DEVICE_CLASS_POWER,
    DEVICE_CLASS_SIGNAL_STRENGTH,
    DEVICE_CLASS_TEMPERATURE,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    UNIT_CELSIUS,
    UNIT_DECIBEL_MILLIWATT,
    UNIT_MILLIAMP,
    UNIT_PERCENT,
    UNIT_WATT,
)

from . import CONF_CHANNEL, CONF_WAVIN_AHC9000_ID, WavinAHC9000Component


def _channel_sensor_schema(**kwargs) -> cv.Schema:
    return sensor.sensor_schema(**kwargs).extend(
        {
            cv.GenerateID(CONF_WAVIN_AHC9000_ID): cv.use_id(WavinAHC9000Component),
            cv.Required(CONF_CHANNEL): cv.int_range(min=1, max=16),
        }
    )


def _gateway_sensor_schema(**kwargs) -> cv.Schema:
    return sensor.sensor_schema(**kwargs).extend(
        {
            cv.GenerateID(CONF_WAVIN_AHC9000_ID): cv.use_id(WavinAHC9000Component),
        }
    )


CONFIG_SCHEMA = cv.typed_schema(
    {
        "temperature": _channel_sensor_schema(
            unit_of_measurement=UNIT_CELSIUS,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_TEMPERATURE,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
        "floor_temperature": _channel_sensor_schema(
            unit_of_measurement=UNIT_CELSIUS,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_TEMPERATURE,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
        "dew_point": _channel_sensor_schema(
            unit_of_measurement=UNIT_CELSIUS,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_TEMPERATURE,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "humidity": _channel_sensor_schema(
            unit_of_measurement=UNIT_PERCENT,
            accuracy_decimals=0,
            device_class=DEVICE_CLASS_HUMIDITY,
            state_class=STATE_CLASS_MEASUREMENT,
        ),
        "battery": _channel_sensor_schema(
            unit_of_measurement=UNIT_PERCENT,
            accuracy_decimals=0,
            device_class=DEVICE_CLASS_BATTERY,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "rssi": _channel_sensor_schema(
            unit_of_measurement=UNIT_DECIBEL_MILLIWATT,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_SIGNAL_STRENGTH,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "rssi_element": _channel_sensor_schema(
            unit_of_measurement=UNIT_DECIBEL_MILLIWATT,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_SIGNAL_STRENGTH,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "current": _channel_sensor_schema(
            unit_of_measurement=UNIT_MILLIAMP,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_CURRENT,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "power": _channel_sensor_schema(
            unit_of_measurement=UNIT_WATT,
            accuracy_decimals=2,
            device_class=DEVICE_CLASS_POWER,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "desired_temperature": _channel_sensor_schema(
            unit_of_measurement=UNIT_CELSIUS,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_TEMPERATURE,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "total_current": _gateway_sensor_schema(
            unit_of_measurement=UNIT_MILLIAMP,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_CURRENT,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "total_power": _gateway_sensor_schema(
            unit_of_measurement=UNIT_WATT,
            accuracy_decimals=2,
            device_class=DEVICE_CLASS_POWER,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "inlet_temperature": _gateway_sensor_schema(
            unit_of_measurement=UNIT_CELSIUS,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_TEMPERATURE,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "dhw_temperature": _gateway_sensor_schema(
            unit_of_measurement=UNIT_CELSIUS,
            accuracy_decimals=1,
            device_class=DEVICE_CLASS_TEMPERATURE,
            state_class=STATE_CLASS_MEASUREMENT,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
    },
    lower=True,
)

CHANNEL_SETTERS = {
    "temperature": "set_channel_temperature_sensor",
    "floor_temperature": "set_channel_floor_temperature_sensor",
    "dew_point": "set_channel_dew_point_sensor",
    "humidity": "set_channel_humidity_sensor",
    "battery": "set_channel_battery_sensor",
    "rssi": "set_channel_rssi_sensor",
    "rssi_element": "set_channel_rssi_element_sensor",
    "current": "set_channel_current_sensor",
    "power": "set_channel_power_sensor",
    "desired_temperature": "set_channel_desired_temperature_sensor",
}

GATEWAY_SETTERS = {
    "total_current": "set_total_current_sensor",
    "total_power": "set_total_power_sensor",
    "inlet_temperature": "set_inlet_temperature_sensor",
    "dhw_temperature": "set_dhw_temperature_sensor",
}


async def to_code(config: dict) -> None:
    hub = await cg.get_variable(config[CONF_WAVIN_AHC9000_ID])
    sensor_type = config[CONF_TYPE]
    var = await sensor.new_sensor(config)

    if sensor_type in CHANNEL_SETTERS:
        setter = getattr(hub, CHANNEL_SETTERS[sensor_type])
        cg.add(setter(config[CONF_CHANNEL], var))
    else:
        setter = getattr(hub, GATEWAY_SETTERS[sensor_type])
        cg.add(setter(var))
