"""A humidifying-only hygrostat must not advertise itself as a dehumidifier."""

import subprocess
import sys

import pytest


@pytest.mark.parametrize(
    ("device_class", "valid"), [("humidifier", True), ("dehumidifier", False)]
)
def test_hygrostat_device_class(tmp_path, device_class, valid):
    config = tmp_path / "test.yaml"
    config.write_text(f"""esphome:
  name: hygrostat-class-test
host:
sensor:
  - platform: template
    id: humidity_sensor
humidifier:
  - platform: hygrostat
    name: Test
    device_class: {device_class}
    sensor: humidity_sensor
    humidify_action:
      - logger.log: "humidify"
    idle_action:
      - logger.log: "idle"
logger:
""")
    result = subprocess.run(
        [sys.executable, "-m", "esphome", "config", str(config)],
        capture_output=True,
        text=True,
    )
    assert (result.returncode == 0) == valid, result.stdout + result.stderr
