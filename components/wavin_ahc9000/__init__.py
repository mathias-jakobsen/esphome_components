from __future__ import annotations

from esphome import pins
import esphome.codegen as cg
from esphome.components import uart
import esphome.config_validation as cv
from esphome.const import CONF_ADDRESS, CONF_FLOW_CONTROL_PIN, CONF_ID

CODEOWNERS = ["@mathias-jakobsen"]
DEPENDENCIES = ["uart"]

CONF_WAVIN_AHC9000_ID = "wavin_ahc9000_id"
CONF_CHANNEL = "channel"
CONF_CHANNELS = "channels"
CONF_RECEIVE_TIMEOUT = "receive_timeout"

wavin_ns = cg.esphome_ns.namespace("wavin_ahc9000")
WavinAHC9000Component = wavin_ns.class_(
    "WavinAHC9000Component", cg.PollingComponent, uart.UARTDevice
)
SwitchFeature = wavin_ns.enum("SwitchFeature", is_class=True)

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(WavinAHC9000Component),
            cv.Optional(CONF_ADDRESS, default=0x01): cv.int_range(min=1, max=247),
            cv.Optional(
                CONF_RECEIVE_TIMEOUT, default="250ms"
            ): cv.positive_time_period_milliseconds,
            cv.Optional(CONF_FLOW_CONTROL_PIN): pins.gpio_output_pin_schema,
        }
    )
    .extend(cv.polling_component_schema("10s"))
    .extend(uart.UART_DEVICE_SCHEMA)
)


async def to_code(config: dict) -> None:
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)

    cg.add(var.set_address(config[CONF_ADDRESS]))
    cg.add(var.set_receive_timeout_ms(config[CONF_RECEIVE_TIMEOUT]))

    if CONF_FLOW_CONTROL_PIN in config:
        pin = await cg.gpio_pin_expression(config[CONF_FLOW_CONTROL_PIN])
        cg.add(var.set_flow_control_pin(pin))
