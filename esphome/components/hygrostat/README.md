# Hygrostat: seguridad de lectura

El hygrostat solo controla humidificación: activa la salida cuando la humedad
es baja. La configuración `device_class: dehumidifier` se rechaza para evitar
que un deshumidificador funcione en el sentido contrario al esperado. La clase
`dehumidifier` sigue disponible para otras plataformas que implementen su propia
lógica; este hygrostat no implementa deshumidificación.

`sensor_timeout` limita el tiempo desde la última publicación válida del sensor;
por defecto son 5 minutos y debe estar entre 1 ms y 2147483647 ms. Ajústalo
por encima del intervalo real de publicación, con margen. Al vencer se publica
humedad desconocida y se ejecuta `idle_action` sin esperar `min_run_time`. Para
volver a funcionar necesita una nueva publicación válida, y sigue aplicándose
`min_off_time`. Al arrancar se espera una publicación nueva: el estado en caché
no tiene una antigüedad fiable.

El timeout detecta ausencia de publicaciones, no un sensor averiado que sigue
publicando el mismo valor: lecturas idénticas pueden ser legítimas. Los filtros
que suprimen valores repetidos pueden causar desconexiones por timeout; configura
el sensor para que publique periódicamente. Si se requiere protección adicional
contra valores físicamente inverosímiles, utilice supervisión independiente.

Los umbrales de encendido y apagado normalmente incluyen sus límites. Si ambos
coinciden (incluido por redondeo), la igualdad corresponde al apagado: para
encender debe estar estrictamente por debajo del umbral.
