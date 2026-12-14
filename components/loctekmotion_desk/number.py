"""Height target and feedback for the LoctekMotion controller."""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.components import number, sensor, text_sensor, uart
from esphome.const import (
    CONF_HEIGHT,
    CONF_MAX_VALUE,
    CONF_MIN_VALUE,
    CONF_UNIT_OF_MEASUREMENT,
    DEVICE_CLASS_DISTANCE,
    STATE_CLASS_MEASUREMENT,
    UNIT_CENTIMETER,
)

AUTO_LOAD = ["sensor", "text_sensor", "loctekmotion_protocol"]
DEPENDENCIES = ["uart"]
CONF_KEYPAD = "keypad_uart_id"
CONF_MOTION = "motion"
Desk = cg.esphome_ns.namespace("loctekmotion_desk").class_(
    "Desk", number.Number, cg.Component, uart.UARTDevice
)


def validate_limits(config):
    """Reject invalid travel ranges and inconsistent display units."""
    if not 0 < config[CONF_MIN_VALUE] < config[CONF_MAX_VALUE] <= 999:
        raise cv.Invalid("Expected 0 < min_value < max_value <= 999")
    if (
        config[CONF_HEIGHT][CONF_UNIT_OF_MEASUREMENT]
        != config[CONF_UNIT_OF_MEASUREMENT]
    ):
        raise cv.Invalid("Height and target must have the same unit")
    if config["screen_idle_release"]:
        if config["screen_wake_retry"]:
            raise cv.Invalid("Choose either idle release or wake retry")
        if "screen_pin" not in config or CONF_KEYPAD in config:
            raise cv.Invalid("Idle release requires a direct connection and screen_pin")
        if config["screen_pin"].get("inverted") or config["screen_pin"]["mode"].get(
            "open_drain"
        ):
            raise cv.Invalid(
                "Idle release requires a non-inverted push-pull screen pin"
            )
    if config["screen_wake_retry"] and (
        "screen_pin" not in config or CONF_KEYPAD in config
    ):
        raise cv.Invalid(
            "Screen wake retry requires a direct connection and screen_pin"
        )
    return config


CONFIG_SCHEMA = cv.All(
    number.number_schema(
        Desk, device_class=DEVICE_CLASS_DISTANCE, unit_of_measurement=UNIT_CENTIMETER
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA)
    .extend(
        {
            cv.Optional("direction_interval_ms", default=108): cv.int_range(
                min=80, max=150
            ),
            cv.Optional("screen_pin"): pins.internal_gpio_output_pin_schema,
            cv.Optional("screen_idle_release", default=False): cv.boolean,
            cv.Optional("screen_wake_retry", default=False): cv.boolean,
            cv.Required(CONF_MIN_VALUE): cv.float_,
            cv.Required(CONF_MAX_VALUE): cv.float_,
            cv.Optional(CONF_KEYPAD): cv.use_id(uart.UARTComponent),
            cv.Required(CONF_HEIGHT): sensor.sensor_schema(
                unit_of_measurement=UNIT_CENTIMETER,
                accuracy_decimals=1,
                device_class=DEVICE_CLASS_DISTANCE,
                state_class=STATE_CLASS_MEASUREMENT,
            ),
            cv.Required(CONF_MOTION): text_sensor.text_sensor_schema(),
        }
    ),
    validate_limits,
)


def final_validate(config):
    """Check both serial links when the optional keypad is connected."""
    uart.final_validate_device_schema(
        "loctekmotion_desk",
        baud_rate=9600,
        require_rx=True,
        require_tx=True,
        data_bits=8,
        stop_bits=1,
    )(config)
    if CONF_KEYPAD in config:
        uart.final_validate_device_schema(
            "loctekmotion_keypad",
            uart_bus=CONF_KEYPAD,
            baud_rate=9600,
            require_rx=True,
            data_bits=8,
            stop_bits=1,
        )(config)
    return config


FINAL_VALIDATE_SCHEMA = final_validate


async def to_code(config):
    """Connect the local controller and its feedback entities."""
    var = await number.new_number(
        config,
        min_value=config[CONF_MIN_VALUE],
        max_value=config[CONF_MAX_VALUE],
        step=0.1,
    )
    await cg.register_component(var, config)
    cg.add(var.set_direction_interval(config["direction_interval_ms"]))
    if "screen_pin" in config:
        pin_config = config["screen_pin"]
        if config["screen_idle_release"]:
            # Start as an input so setup never drives a low pulse.
            pin_config = {**pin_config, "mode": {"input": True, "pulldown": True}}
        pin = await cg.gpio_pin_expression(pin_config)
        cg.add(
            var.set_screen(
                pin, config["screen_wake_retry"], config["screen_idle_release"]
            )
        )
    await uart.register_uart_device(var, config)
    cg.add(var.set_height(await sensor.new_sensor(config[CONF_HEIGHT])))
    cg.add(var.set_motion(await text_sensor.new_text_sensor(config[CONF_MOTION])))
    if CONF_KEYPAD in config:
        cg.add(var.set_keypad(await cg.get_variable(config[CONF_KEYPAD])))
