from __future__ import annotations

import esphome.codegen as cg
from esphome.components import text_sensor
import esphome.config_validation as cv
from esphome.const import CONF_TYPE, ENTITY_CATEGORY_DIAGNOSTIC

from . import CONF_WAVIN_AHC9000_ID, WavinAHC9000Component


def _gateway_text_schema(**kwargs) -> cv.Schema:
    return text_sensor.text_sensor_schema(**kwargs).extend(
        {
            cv.GenerateID(CONF_WAVIN_AHC9000_ID): cv.use_id(WavinAHC9000Component),
        }
    )


CONFIG_SCHEMA = cv.typed_schema(
    {
        "device_name": _gateway_text_schema(
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            icon="mdi:chip",
        ),
        "hardware_version": _gateway_text_schema(
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            icon="mdi:memory",
        ),
        "software_version": _gateway_text_schema(
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            icon="mdi:tag-outline",
        ),
    },
    lower=True,
)

GATEWAY_SETTERS = {
    "device_name": "set_device_name_text_sensor",
    "hardware_version": "set_hardware_version_text_sensor",
    "software_version": "set_software_version_text_sensor",
}


async def to_code(config: dict) -> None:
    hub = await cg.get_variable(config[CONF_WAVIN_AHC9000_ID])
    var = await text_sensor.new_text_sensor(config)
    setter = getattr(hub, GATEWAY_SETTERS[config[CONF_TYPE]])
    cg.add(setter(var))
