from __future__ import annotations

import esphome.codegen as cg
from esphome.components import binary_sensor
import esphome.config_validation as cv
from esphome.const import (
    CONF_TYPE,
    DEVICE_CLASS_BATTERY,
    DEVICE_CLASS_COLD,
    DEVICE_CLASS_CONNECTIVITY,
    DEVICE_CLASS_HEAT,
    DEVICE_CLASS_PROBLEM,
    ENTITY_CATEGORY_DIAGNOSTIC,
)

from . import CONF_CHANNEL, CONF_CHANNELS, CONF_WAVIN_AHC9000_ID, WavinAHC9000Component


def _channel_binary_schema(**kwargs) -> cv.Schema:
    return binary_sensor.binary_sensor_schema(**kwargs).extend(
        {
            cv.GenerateID(CONF_WAVIN_AHC9000_ID): cv.use_id(WavinAHC9000Component),
            cv.Required(CONF_CHANNEL): cv.int_range(min=1, max=16),
        }
    )


def _gateway_binary_schema(**kwargs) -> cv.Schema:
    return binary_sensor.binary_sensor_schema(**kwargs).extend(
        {
            cv.GenerateID(CONF_WAVIN_AHC9000_ID): cv.use_id(WavinAHC9000Component),
        }
    )


CONFIG_SCHEMA = cv.typed_schema(
    {
        "channel_paired": _channel_binary_schema(
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "online": _channel_binary_schema(
            device_class=DEVICE_CLASS_CONNECTIVITY,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "lost": _channel_binary_schema(
            device_class=DEVICE_CLASS_PROBLEM,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "low_battery": _channel_binary_schema(
            device_class=DEVICE_CLASS_BATTERY,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "overcurrent": _channel_binary_schema(
            device_class=DEVICE_CLASS_PROBLEM,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "frost_alarm": _channel_binary_schema(
            device_class=DEVICE_CLASS_COLD,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "blocked": _channel_binary_schema(
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "floor_sensor_present": _channel_binary_schema(
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
        "heating_demand": cv.All(
            binary_sensor.binary_sensor_schema(
                device_class=DEVICE_CLASS_HEAT,
            ).extend(
                {
                    cv.GenerateID(CONF_WAVIN_AHC9000_ID): cv.use_id(
                        WavinAHC9000Component
                    ),
                    cv.Optional(CONF_CHANNEL): cv.int_range(min=1, max=16),
                    cv.Optional(CONF_CHANNELS): cv.All(
                        cv.ensure_list(cv.int_range(min=1, max=16)),
                        cv.Length(min=1, max=16),
                    ),
                }
            ),
            cv.has_exactly_one_key(CONF_CHANNEL, CONF_CHANNELS),
        ),
        "global_standby": _gateway_binary_schema(
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
        ),
    },
    lower=True,
)

CHANNEL_SETTERS = {
    "channel_paired": "set_channel_paired_sensor",
    "online": "set_channel_online_sensor",
    "lost": "set_channel_lost_sensor",
    "low_battery": "set_channel_low_battery_sensor",
    "overcurrent": "set_channel_overcurrent_sensor",
    "frost_alarm": "set_channel_frost_alarm_sensor",
    "blocked": "set_channel_blocked_sensor",
    "floor_sensor_present": "set_channel_floor_sensor_present_sensor",
}


async def to_code(config: dict) -> None:
    hub = await cg.get_variable(config[CONF_WAVIN_AHC9000_ID])
    sensor_type = config[CONF_TYPE]
    var = await binary_sensor.new_binary_sensor(config)

    if sensor_type == "heating_demand":
        channels = (
            [config[CONF_CHANNEL]]
            if CONF_CHANNEL in config
            else list(config[CONF_CHANNELS])
        )
        cg.add(hub.add_heating_demand_sensor(channels, var))
    elif sensor_type == "global_standby":
        cg.add(hub.set_global_standby_sensor(var))
    else:
        setter = getattr(hub, CHANNEL_SETTERS[sensor_type])
        cg.add(setter(config[CONF_CHANNEL], var))
