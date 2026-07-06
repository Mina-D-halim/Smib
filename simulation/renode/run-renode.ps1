param(
    [switch]$NoGui,
    [switch]$QuitAfterLoad
)

$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$TempRoot = Join-Path $env:TEMP 'smib_renode_run'
New-Item -ItemType Directory -Force -Path $TempRoot | Out-Null

$SourceRepl = Join-Path $PSScriptRoot 'smib-board.repl'
$TempRepl = Join-Path $TempRoot 'smib-board.repl'
Copy-Item -LiteralPath $SourceRepl -Destination $TempRepl -Force

$BootElf = Join-Path $ProjectRoot 'firmware\build\bootloader\smib_bootloader.elf'
$TempBootElf = Join-Path $TempRoot 'smib_bootloader.elf'
$TempResc = Join-Path $TempRoot 'smib-board.generated.resc'

$lines = @(
    'mach create "smib"',
    "machine LoadPlatformDescription @$TempRepl",
    'showAnalyzer sysbus.usart2',
    'logLevel 3'
)

if (Test-Path -LiteralPath $BootElf) {
    Copy-Item -LiteralPath $BootElf -Destination $TempBootElf -Force
    $lines += "sysbus LoadELF @$TempBootElf"
    $lines += 'start'
    $lines += 'echo "SMIB bootloader loaded. Type browse in UART2 analyzer."'
} else {
    Write-Host "Bootloader ELF not found:"
    Write-Host "  $BootElf"
    Write-Host "Starting platform-only Renode script instead."
    $lines += 'echo "SMIB platform loaded. Build bootloader ELF to start firmware."'
}

Set-Content -LiteralPath $TempResc -Value $lines -Encoding ASCII

$Renode = (Get-Command renode -ErrorAction SilentlyContinue).Source
if (-not $Renode) { $Renode = (Get-Command Renode.exe -ErrorAction SilentlyContinue).Source }
if (-not $Renode -and (Test-Path 'C:\Program Files\Renode\renode.exe')) { $Renode = 'C:\Program Files\Renode\renode.exe' }
if (-not $Renode) { throw 'Renode was not found.' }

$args = @()
if ($NoGui) { $args += '--disable-gui'; $args += '--plain' }
$args += $TempResc
if ($QuitAfterLoad) { $args += '-e'; $args += 'quit' }

& $Renode @args
exit $LASTEXITCODE
