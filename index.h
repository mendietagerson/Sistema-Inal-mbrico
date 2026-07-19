// HTML completo que se guardará en SPIFFS



String htmlPage() {
  String page = R"rawliteral(
<!DOCTYPE html>
<html lang="es">

<head>
    <meta charset="UTF-8">

    <!-- Hace que la página se adapte correctamente a celulares -->
    <meta name="viewport" content="width=device-width, initial-scale=1.0">

    <title>Monitoreo Crítico de Vacunas</title>

    <style>

        /* =====================================================
           RESETEO GENERAL
           ===================================================== */

        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }

        /* =====================================================
           ESTILO GENERAL DEL BODY
           =====================================================
           - Centra el contenido
           - Aplica fondo oscuro
           - Permite transiciones suaves de color
           ===================================================== */

        body {

            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;

            display: flex;
            justify-content: center;
            align-items: center;

            min-height: 100vh;

            background: #0f172a;

            color: #fff;

            transition: background 0.5s ease;
        }

        /* =====================================================
           CONTENEDOR PRINCIPAL
           =====================================================
           Caja central donde está toda la interfaz
           ===================================================== */

        .container {

            background: #1e293b;

            padding: 30px;

            border-radius: 25px;

            box-shadow: 0 20px 50px rgba(0, 0, 0, 0.5);

            text-align: center;

            max-width: 450px;

            width: 90%;

            border: 2px solid #334155;
        }

        /* =====================================================
           TÍTULOS
           ===================================================== */

        h1 {

            font-size: 1.8em;

            margin-bottom: 5px;

            color: #f8fafc;
        }

        .sub {

            color: #94a3b8;

            font-size: 0.9em;

            margin-bottom: 25px;
        }

        /* =====================================================
           VISUALIZADOR DE TEMPERATURA
           ===================================================== */

        .temp-display {

            font-size: 4.5em;

            font-weight: 800;

            margin: 10px 0;

            transition: color 0.3s ease;
        }

        .temp-label {

            font-size: 1.1em;

            color: #cbd5e1;

            margin-bottom: 20px;
        }

        /* =====================================================
           TERMÓMETRO VISUAL
           ===================================================== */

        .thermometer {

            width: 50px;

            height: 250px;

            margin: 20px auto 40px auto;

            position: relative;

            background: #334155;

            border-radius: 25px;

            border: 3px solid #475569;
        }

        /* =====================================================
           BULBO DEL TERMÓMETRO
           ===================================================== */

        .bulb {

            width: 70px;

            height: 70px;

            background: #ef4444;

            border-radius: 50%;

            position: absolute;

            bottom: -25px;

            left: 50%;

            transform: translateX(-50%);

            border: 3px solid #475569;

            transition: background 0.5s ease;
        }

        /* =====================================================
           MERCURIO DEL TERMÓMETRO
           =====================================================
           Su altura cambia dependiendo de la temperatura
           ===================================================== */

        .mercury {

            width: 24px;

            height: 0%;

            background: linear-gradient(to top, #ef4444, #f97316);

            position: absolute;

            bottom: 20px;

            left: 50%;

            transform: translateX(-50%);

            border-radius: 12px 12px 0 0;

            transition: height 0.5s ease,
                        background 0.5s ease;
        }

        /* =====================================================
           CAJA DE ESTADO
           ===================================================== */

        .status {

            font-size: 1.3em;

            font-weight: bold;

            margin-top: 15px;

            padding: 12px;

            border-radius: 12px;

            transition: all 0.3s ease;
        }

        /* Emoji de estado */
        .emoji {

            font-size: 3em;

            margin-top: 10px;
        }

        /* Estado de conexión WebSocket */
        #ws-status {

            font-size: 0.8em;

            color: #64748b;

            margin-top: 20px;
        }

    </style>
</head>

<body>

    <!-- =====================================================
         CONTENEDOR PRINCIPAL DE LA INTERFAZ
         ===================================================== -->

    <div class="container">

        <h1>❄️ Cadena de Frío</h1>

        <div class="sub">
            Monitoreo Biológico de Contenedores
        </div>

        <!-- Temperatura mostrada en tiempo real -->
        <div class="temp-display" id="tempDisplay">
            --°C
        </div>

        <div class="temp-label">
            Temperatura en Tiempo Real
        </div>

        <!-- =================================================
             TERMÓMETRO VISUAL
             ================================================= -->

        <div class="thermometer">

            <!-- Barra dinámica -->
            <div class="mercury" id="mercury"></div>

            <!-- Bulbo inferior -->
            <div class="bulb" id="bulb"></div>

        </div>

        <!-- Emoji dinámico -->
        <div class="emoji" id="emoji">⏳</div>

        <!-- Estado del sistema -->
        <div class="status" id="status"
             style="background: #334155; color: #cbd5e1;">

            Conectando...

        </div>

        <!-- Estado de conexión inalámbrica -->
        <div id="ws-status">
            Esperando enlace inalámbrico...
        </div>

    </div>

    <script>

        // =====================================================
        // REFERENCIAS A ELEMENTOS HTML
        // =====================================================

        const tempDisplay = document.getElementById('tempDisplay');

        const mercury = document.getElementById('mercury');

        const bulb = document.getElementById('bulb');

        const status = document.getElementById('status');

        const emoji = document.getElementById('emoji');

        const wsStatus = document.getElementById('ws-status');

        const body = document.body;

        // =====================================================
        // CONEXIÓN WEBSOCKET
        // =====================================================
        // Se conecta al puerto 81 de la ESP32
        // para recibir datos en tiempo real
        // =====================================================

        const socket = new WebSocket("ws://192.168.4.1:81");

        // =====================================================
        // EVENTO: CONEXIÓN EXITOSA
        // =====================================================

        socket.onopen = () => {

            wsStatus.textContent =
                "📡 Enlace Inalámbrico Activo";

            wsStatus.style.color = "#4ade80";
        };

        // =====================================================
        // EVENTO: DESCONEXIÓN
        // =====================================================

        socket.onclose = () => {

            wsStatus.textContent =
                "❌ Enlace Perdido";

            wsStatus.style.color = "#f87171";

            status.textContent = "Desconectado";

            status.style.background = "#475569";
        };

        // =====================================================
        // EVENTO PRINCIPAL:
        // RECEPCIÓN DE TEMPERATURA
        // =====================================================
        // Cada vez que la ESP32 envía un dato,
        // esta función se ejecuta automáticamente
        // =====================================================

        socket.onmessage = (event) => {

            // Convierte el texto recibido a número decimal
            const temp = parseFloat(event.data);

            // =================================================
            // MOSTRAR TEMPERATURA EN PANTALLA
            // =================================================

            tempDisplay.textContent =
                temp.toFixed(1) + '°C';

            // =================================================
            // ESCALADO DEL TERMÓMETRO
            // =================================================
            //
            // Convierte temperatura real a porcentaje visual
            //
            // Fórmula:
            //
            // porcentaje =
            // ((valor actual - mínimo) /
            // (máximo - mínimo)) * 100
            //
            // En este caso:
            // 0°C = vacío
            // 20°C = lleno
            //
            // =================================================

            const mercuryHeight =
                ((temp - 0) / (20 - 0)) * 100;

            // Limita el rango visual entre 5% y 100%
            mercury.style.height =
                Math.max(5,
                Math.min(100, mercuryHeight)) + '%';

            // =================================================
            // SISTEMA DE ALERTAS DE VACUNAS
            // =================================================
            //
            // Rango correcto:
            // +2°C a +8°C
            //
            // =================================================

            if (temp < 2.0) {

                // =============================================
                // TEMPERATURA DEMASIADO BAJA
                // Riesgo de congelación
                // =============================================

                body.style.background =
                    'linear-gradient(135deg, #1e3a8a 0%, #0f172a 100%)';

                mercury.style.background =
                    'linear-gradient(to top, #3b82f6, #60a5fa)';

                bulb.style.background = '#3b82f6';

                tempDisplay.style.color = '#60a5fa';

                status.textContent =
                    '¡ALERTA: Subcongelación!';

                status.style.background = '#fee2e2';

                status.style.color = '#991b1b';

                emoji.textContent = '🥶';
            }

            else if (temp <= 8.0) {

                // =============================================
                // RANGO CORRECTO
                // Vacunas conservadas correctamente
                // =============================================

                body.style.background =
                    'linear-gradient(135deg, #065f46 0%, #0f172a 100%)';

                mercury.style.background =
                    'linear-gradient(to top, #10b981, #34d399)';

                bulb.style.background = '#10b981';

                tempDisplay.style.color = '#34d399';

                status.textContent =
                    'Rango Seguro Conservado';

                status.style.background = '#d1fae5';

                status.style.color = '#065f46';

                emoji.textContent = '🛡️';
            }

            else {

                // =============================================
                // TEMPERATURA MUY ALTA
                // Riesgo de pérdida biológica
                // =============================================

                body.style.background =
                    'linear-gradient(135deg, #7f1d1d 0%, #0f172a 100%)';

                mercury.style.background =
                    'linear-gradient(to top, #ef4444, #f87171)';

                bulb.style.background = '#ef4444';

                tempDisplay.style.color = '#f87171';

                status.textContent =
                    '¡ALERTA: Ruptura de Cadena de Frío!';

                status.style.background = '#fee2e2';

                status.style.color = '#991b1b';

                emoji.textContent = '🔥';
            }
        };

    </script>

</body>
</html>
)rawliteral";
  return page;
}