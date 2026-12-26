from __future__ import annotations

import esphome.codegen as cg
from esphome.components import switch
import esphome.config_validation as cv
from esphome.const import CONF_ID, CONF_TYPE, ENTITY_CATEGORY_CONFIG

from . import (
    CONF_CHANNEL,
    CONF_CHANNELS,
    CONF_WAVIN_AHC9000_ID,
    SwitchFeature,
    WavinAHC9000Component,
    wavin_ns,
)

WavinChannelSwitch = wavin_ns.class_("WavinChannelSwitch", switch.Switch)


def _channel_switch_schema(**kwargs) -> cv.Schema:
    return cv.All(
        switch.switch_schema(WavinChannelSwitch, **kwargs).extend(
            {
                cv.GenerateID(CONF_WAVIN_AHC9000_ID): cv.use_id(WavinAHC9000Component),
                cv.Optional(CONF_CHANNEL): cv.int_range(min=1, max=16),
                cv.Optional(CONF_CHANNELS): cv.All(
                    cv.ensure_list(cv.int_range(min=1, max=16)),
                    cv.Length(min=1, max=16),
                ),
            }
        ),
        cv.has_exactly_one_key(CONF_CHANNEL, CONF_CHANNELS),
    )


CONFIG_SCHEMA = cv.typed_schema(
    {
        "child_lock": _channel_switch_schema(
            entity_category=ENTITY_CATEGORY_CONFIG,
            icon="mdi:lock",
        ),
        "service_lock": _channel_switch_schema(
            entity_category=ENTITY_CATEGORY_CONFIG,
            icon="mdi:wrench-clock",
        ),
        "adaptive_mode": _channel_switch_schema(
            entity_category=ENTITY_CATEGORY_CONFIG,
            icon="mdi:auto-fix",
        ),
        "floor_sensor_enable": _channel_switch_schema(
            entity_category=ENTITY_CATEGORY_CONFIG,
            icon="mdi:thermometer-lines",
        ),
    },
    lower=True,
)

FEATURE_MAP = {
    "child_lock": SwitchFeature.CHILD_LOCK,
    "service_lock": SwitchFeature.SERVICE_LOCK,
    "adaptive_mode": SwitchFeature.ADAPTIVE_MODE,
    "floor_sensor_enable": SwitchFeature.FLOOR_SENSOR_ENABLE,
}


async def to_code(config: dict) -> None:
    hub = await cg.get_variable(config[CONF_WAVIN_AHC9000_ID])
    channels = (
        [config[CONF_CHANNEL]] if CONF_CHANNEL in config else list(config[CONF_CHANNELS])
    )
    feature = FEATURE_MAP[config[CONF_TYPE]]

    var = cg.new_Pvariable(config[CONF_ID], hub, channels, feature)
    await switch.register_switch(var, config)
    cg.add(hub.register_switch(var))
