# Compila, sube y abre el monitor de T1, guardando las lecturas en evidence/.
# Uso:  .\probar.ps1            (detecta el puerto del Uno)
#       .\probar.ps1 -Port COM5
#       .\probar.ps1 -SinSubir  (solo monitor)
param([string]$Port, [switch]$SinSubir)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

# Se llama vía python porque la política de Windows bloquea pio.exe.
$py = "$env:USERPROFILE\.platformio\penv\Scripts\python.exe"
if (-not (Test-Path $py)) { throw "No encuentro PlatformIO en $py. Instala la extensión PlatformIO de VS Code." }
function pio { & $py -m platformio @args; if ($LASTEXITCODE) { throw "platformio $args falló ($LASTEXITCODE)" } }

if (-not $Port) {
    $puertos = pio device list --json-output | ConvertFrom-Json
    $uno = $puertos | Where-Object { $_.hwid -match '1A86:7523|2341:' } | Select-Object -First 1  # CH340 o Uno original
    if (-not $uno) { throw "No encuentro el Uno. ¿Está conectado el USB? Puertos vistos: $($puertos.port -join ', ')" }
    $Port = $uno.port
}
Write-Host "Puerto: $Port" -ForegroundColor Cyan

if (-not $SinSubir) {
    Write-Host 'Compilando y subiendo...' -ForegroundColor Cyan
    pio run -t upload --upload-port $Port
}

$log = Join-Path $PSScriptRoot "..\..\..\evidence\T1_$(Get-Date -Format 'yyyyMMdd_HHmmss').txt"
Write-Host "Monitor (Ctrl+C para salir). Guardando en $log" -ForegroundColor Cyan
# pyserial directo: `pio device monitor` no admite redirigir la salida a un archivo.
$lector = @'
import serial, sys
port, log = sys.argv[1], sys.argv[2]
try:
    with serial.Serial(port, 115200, timeout=1) as s, open(log, 'w', encoding='utf-8') as f:
        while True:
            l = s.readline().decode(errors='replace').rstrip()
            if l:
                print(l, flush=True); f.write(l + '\n'); f.flush()
except KeyboardInterrupt:
    pass
except serial.SerialException as e:
    sys.exit(f'Error con el puerto {port}: {e} (¿otro monitor abierto?)')
'@
& $py -I -c $lector $Port $log
