from __future__ import annotations

import esphome.codegen as cg
from esphome.components import climate
import esphome.config_validation as cv
from esphome.const import CONF_ID

from . import (
    CONF_CHANNEL,
    CONF_CHANNELS,
    CONF_WAVIN_AHC9000_ID,
    WavinAHC9000Component,
    wavin_ns,
)

CONF_ENABLE_PRESETS = "enable_presets"

WavinZoneClimate = wavin_ns.class_("WavinZoneClimate", climate.Climate)

CONFIG_SCHEMA = cv.All(
    climate.climate_schema(WavinZoneClimate).extend(
        {
            cv.GenerateID(CONF_WAVIN_AHC9000_ID): cv.use_id(WavinAHC9000Component),
            cv.Optional(CONF_CHANNEL): cv.int_range(min=1, max=16),
            cv.Optional(CONF_CHANNELS): cv.All(
                cv.ensure_list(cv.int_range(min=1, max=16)),
                cv.Length(min=1, max=16),
            ),
            cv.Optional(CONF_ENABLE_PRESETS, default=True): cv.boolean,
        }
    ),
    cv.has_exactly_one_key(CONF_CHANNEL, CONF_CHANNELS),
)


async def to_code(config: dict) -> None:
    hub = await cg.get_variable(config[CONF_WAVIN_AHC9000_ID])
    channels = (
        [config[CONF_CHANNEL]] if CONF_CHANNEL in config else list(config[CONF_CHANNELS])
    )

    var = cg.new_Pvariable(
        config[CONF_ID], hub, channels, config[CONF_ENABLE_PRESETS]
    )
    await climate.register_climate(var, config)
    cg.add(hub.register_climate(var))
