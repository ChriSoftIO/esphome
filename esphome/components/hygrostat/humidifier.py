import math

from esphome import automation
import esphome.codegen as cg
from esphome.components import humidifier, sensor
import esphome.config_validation as cv
from esphome.const import CONF_DEVICE_CLASS, CONF_SENSOR

DEPENDENCIES = ["sensor"]
ns = cg.esphome_ns.namespace("hygrostat")
Hygrostat = ns.class_("Hygrostat", humidifier.Humidifier, cg.Component)
CONF_DEFAULT_TARGET = "default_target_humidity"
CONF_HUMIDIFY_ACTION = "humidify_action"
CONF_IDLE_ACTION = "idle_action"


def validate(config):
    if config.get(CONF_DEVICE_CLASS) == "dehumidifier":
        raise cv.Invalid(
            "hygrostat only supports humidification; dehumidifier control would run in the wrong direction"
        )
    target = config[CONF_DEFAULT_TARGET]
    low = config[humidifier.CONF_MIN_HUMIDITY]
    high = config[humidifier.CONF_MAX_HUMIDITY]
    step = config[humidifier.CONF_HUMIDITY_STEP]
    if (
        not math.isfinite(target)
        or not low <= target <= high
        or abs((target - low) / step - round((target - low) / step)) > 1e-4
    ):
        raise cv.Invalid(
            "default_target_humidity must lie on the configured humidity range and step"
        )
    for key in ("dry_tolerance", "wet_tolerance"):
        if not math.isfinite(config[key]):
            raise cv.Invalid(f"{key} must be finite")
    return config


CONFIG_SCHEMA = cv.All(
    humidifier.humidifier_schema(Hygrostat)
    .extend(
        {
            cv.Required(CONF_SENSOR): cv.use_id(sensor.Sensor),
            cv.Required(CONF_HUMIDIFY_ACTION): automation.validate_automation(
                single=True
            ),
            cv.Required(CONF_IDLE_ACTION): automation.validate_automation(single=True),
            cv.Optional(CONF_DEFAULT_TARGET, default=50): cv.float_,
            cv.Optional("dry_tolerance", default=2): cv.float_range(min=0, max=100),
            cv.Optional("wet_tolerance", default=2): cv.float_range(min=0, max=100),
            cv.Optional("sensor_timeout", default="5min"): cv.All(
                cv.positive_time_period_milliseconds,
                cv.Range(
                    min=cv.TimePeriod(milliseconds=1),
                    max=cv.TimePeriod(milliseconds=2147483647),
                ),
            ),
            cv.Optional(
                "min_run_time", default="0s"
            ): cv.positive_time_period_milliseconds,
            cv.Optional(
                "min_off_time", default="0s"
            ): cv.positive_time_period_milliseconds,
            cv.Optional("restore_state", default=False): cv.boolean,
        }
    )
    .extend(cv.COMPONENT_SCHEMA),
    validate,
)


async def to_code(config):
    var = await humidifier.new_humidifier(config)
    await cg.register_component(var, config)
    cg.add(var.set_sensor(await cg.get_variable(config[CONF_SENSOR])))
    cg.add(var.set_default_target(config[CONF_DEFAULT_TARGET]))
    cg.add(var.set_tolerances(config["dry_tolerance"], config["wet_tolerance"]))
    cg.add(var.set_times(config["min_run_time"], config["min_off_time"]))
    cg.add(var.set_sensor_timeout(config["sensor_timeout"]))
    cg.add(var.set_restore_state(config["restore_state"]))
    await automation.build_automation(
        var.get_humidify_trigger(), [], config[CONF_HUMIDIFY_ACTION]
    )
    await automation.build_automation(
        var.get_idle_trigger(), [], config[CONF_IDLE_ACTION]
    )
