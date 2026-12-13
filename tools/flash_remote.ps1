param(
    [string]$Port = "",
    [int]$Baud = 921600,
    [switch]$Compile,
    [switch]$Monitor
)

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$pythonScript = Join-Path $scriptDir "flash_remote.py"

$argsList = @($pythonScript, "--baud", $Baud)
if ($Port) { $argsList += @("--port", $Port) }
if ($Compile) { $argsList += "--compile" }
if ($Monitor) { $argsList += "--monitor" }

python @argsList
