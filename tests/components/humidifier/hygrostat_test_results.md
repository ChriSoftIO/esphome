# Pruebas host de hygrostat — 2026-12-02

Ejecutadas desde la raíz del repositorio con `/root/esphome-humidifier/.venv/bin/python -m esphome`.

- `g++ -std=c++17 -Wall -Wextra -I. tests/unit_tests/hygrostat_logic_test.cpp -o /root/.hermes/cache/scratch/hygrostat_logic_test && /root/.hermes/cache/scratch/hygrostat_logic_test`: OK. Antes de la corrección fallaron las aserciones de igualdad con tolerancias cero y redondeadas.
- `esphome compile tests/components/humidifier/hygrostat_timeout.host.yaml` y ejecución del `program` generado: `TIMEOUT_ASSERTIONS_PASSED`. Verifica actualización repetida, caducidad durante tiempo mínimo de marcha y recuperación.
- Compilación y ejecución de `hygrostat.host.yaml`: `HOST_ASSERTIONS_PASSED`.
- Compilación y dos ejecuciones aisladas de `hygrostat_restore.host.yaml`: `RESTORE_PASSED`.
- `esphome config` con `sensor_timeout` de `0ms` y `2147483648ms`: ambos rechazados.

## Revalidación de integración — 2026-12-02

Con `/root/esphome-humidifier/.venv-protocol/bin/python -m esphome`, compiladas secuencialmente y ejecutadas las configuraciones host `hygrostat.host.yaml`, `hygrostat_timeout.host.yaml` y `hygrostat_restore.host.yaml`: `HOST_ASSERTIONS_PASSED`, `TIMEOUT_ASSERTIONS_PASSED` y `RESTORE_PASSED`, respectivamente. Restore se comprobó en dos procesos con directorio aislado. Compilado `invalid_sensor.host.yaml` y ejecutado `test_invalid_sensor_tcp.py`: válido → NaN → reconexión → recuperación, PASS. Test C++ `hygrostat_logic_test.cpp`: PASS.

La compilación host `tests/humidifier_tcp.yaml` del proyecto padre y `tests/test_tcp_integration.py` pasaron con cliente real: descubrimiento, estados y comandos de template por TCP. Compilaciones ESP-IDF secuenciales: `mqtt.esp32.yaml` (template, RAM 27.1 %, flash 44.0 %) y `hygrostat.esp32.yaml` (RAM 12.4 %, flash 9.8 %); ambas terminaron con `Successfully compiled program`. No se cargaron en hardware.

La implementación ya incluía `control()` como override cuando comenzó esta revalidación; despacha a `publish_confirmed_state()` y conserva la evaluación de timeout. No se ha probado con hardware. El timeout no detecta valores congelados que sigan publicándose.
