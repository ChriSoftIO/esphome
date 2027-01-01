import esphome.codegen as cg
from esphome.components import binary_sensor, humidifier, number, select, sensor, switch
from esphome.components.const import CONF_TARGET_HUMIDITY
import esphome.config_validation as cv
from esphome.const import CONF_ACTIVE, CONF_MODE, CONF_POWER
import esphome.final_validate as fv

from .. import template_ns

TemplateHumidifier = template_ns.class_(
    "TemplateHumidifier", cg.Component, humidifier.Humidifier
)
CONF_MODES = "modes"
CONF_CURRENT_HUMIDITY = "current_humidity"


def validate_modes(value):
    if any(not mode for mode in value) or len(value) != len(set(value)):
        raise cv.Invalid("modes must be non-empty and unique")
    return value


def validate_links(config):
    if CONF_POWER not in config and any(
        k in config
        for k in (CONF_CURRENT_HUMIDITY, CONF_TARGET_HUMIDITY, CONF_MODE, CONF_ACTIVE)
    ):
        raise cv.Invalid("linked entities require power")
    if CONF_POWER in config and CONF_TARGET_HUMIDITY not in config:
        raise cv.Invalid("linked humidifier requires target_humidity")
    if CONF_POWER in config and config[CONF_MODES] and CONF_MODE not in config:
        raise cv.Invalid("linked modes require a select")
    return config


_RANGE_KEYS = (
    humidifier.CONF_MIN_HUMIDITY,
    humidifier.CONF_MAX_HUMIDITY,
    humidifier.CONF_HUMIDITY_STEP,
)
_EXPLICIT = "_linked_explicit_range"


def remember_explicit(config):
    config = config.copy()
    config[_EXPLICIT] = [key for key in (*_RANGE_KEYS, CONF_MODES) if key in config]
    return config


def final_validate(config) -> None:
    explicit = config.pop(_EXPLICIT, [])
    if CONF_POWER not in config:
        return
    source = fv.get_declaring_config(config[CONF_TARGET_HUMIDITY])
    source_keys = ("min_value", "max_value", "step")
    for key, source_key in zip(_RANGE_KEYS, source_keys, strict=False):
        if source_key not in source:
            if key not in explicit:
                raise cv.Invalid(
                    f"{key} must be explicit when linked number {source_key} is not declared in YAML"
                )
        else:
            if key in explicit and config[key] != source[source_key]:
                raise cv.Invalid(f"{key} conflicts with linked number {source_key}")
            config[key] = source[source_key]
    humidifier.validate_range(config)
    if CONF_MODE in config:
        options = fv.get_declaring_config(config[CONF_MODE]).get("options")
        if options is None:
            if CONF_MODES not in explicit or not config[CONF_MODES]:
                raise cv.Invalid(
                    "modes must be explicit when linked select options are not declared in YAML"
                )
        elif isinstance(options, dict):
            if CONF_MODES not in explicit or not config[CONF_MODES]:
                raise cv.Invalid(
                    "modes must be explicit when linked select options are a mapping"
                )
        else:
            validate_modes(options)
            if CONF_MODES in explicit and config[CONF_MODES] != options:
                raise cv.Invalid("modes conflict with linked select options")
            config[CONF_MODES] = options


FINAL_VALIDATE_SCHEMA = final_validate


CONFIG_SCHEMA = cv.All(
    remember_explicit,
    humidifier.humidifier_schema(TemplateHumidifier)
    .extend(
        {
            cv.Optional(_EXPLICIT): cv.ensure_list(cv.string),
            cv.Optional(CONF_MODES, default=[]): cv.All(
                cv.ensure_list(cv.string_strict), validate_modes
            ),
            cv.Optional(CONF_POWER): cv.use_id(switch.Switch),
            cv.Optional(CONF_CURRENT_HUMIDITY): cv.use_id(sensor.Sensor),
            cv.Optional(CONF_TARGET_HUMIDITY): cv.use_id(number.Number),
            cv.Optional(CONF_MODE): cv.use_id(select.Select),
            cv.Optional(CONF_ACTIVE): cv.use_id(binary_sensor.BinarySensor),
        }
    )
    .extend(cv.COMPONENT_SCHEMA),
    validate_links,
)


_LINK_SETTERS = {
    CONF_POWER: "set_power",
    CONF_CURRENT_HUMIDITY: "set_current_humidity_sensor",
    CONF_TARGET_HUMIDITY: "set_target_humidity_number",
    CONF_MODE: "set_mode_select",
    CONF_ACTIVE: "set_active_binary_sensor",
}


async def to_code(config):
    var = await humidifier.new_humidifier(config)
    await cg.register_component(var, config)
    modes = config[CONF_MODES]
    if modes:
        table = cg.shared_progmem_array(
            "template_humidifier_modes", cg.const_char_ptr, modes
        )
        cg.add(var.traits.set_modes(table, len(modes)))
    if CONF_ACTIVE in config:
        cg.add(var.traits.set_supports_active(True))
    for key, setter in _LINK_SETTERS.items():
        if key in config:
            entity = await cg.get_variable(config[key])
            cg.add(getattr(var, setter)(entity))
