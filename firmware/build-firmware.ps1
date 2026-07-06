$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

$cmakeBin = 'C:\Program Files\CMake\bin'
$ninjaBin = Join-Path $env:LOCALAPPDATA 'Microsoft\WinGet\Links'
$ninjaPackageBin = Join-Path $env:LOCALAPPDATA 'Microsoft\WinGet\Packages\Ninja-build.Ninja_Microsoft.Winget.Source_8wekyb3d8bbwe'
$vsNinjaBin = 'C:\Program Files\Microsoft Visual Studio\2022\Enterprise\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja'
$armToolchainRoot = 'C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi'
$armGccBin = $null

if (Test-Path -LiteralPath $armToolchainRoot) {
    $armGcc = Get-ChildItem -LiteralPath $armToolchainRoot -Recurse -Filter arm-none-eabi-gcc.exe |
        Sort-Object FullName -Descending |
        Select-Object -First 1
    if ($armGcc) {
        $armGccBin = $armGcc.DirectoryName
    }
}

foreach($p in @($cmakeBin, $ninjaBin, $ninjaPackageBin, $vsNinjaBin, $armGccBin)) {
    if(Test-Path -LiteralPath $p) {
        $env:Path = "$env:Path;$p"
    }
}

$cmake = (Get-Command cmake -ErrorAction Stop).Source
$ninja = (Get-Command ninja -ErrorAction Stop).Source
$gcc = (Get-Command arm-none-eabi-gcc -ErrorAction Stop).Source
$objcopy = (Get-Command arm-none-eabi-objcopy -ErrorAction Stop).Source
$size = (Get-Command arm-none-eabi-size -ErrorAction Stop).Source
$ar = (Get-Command arm-none-eabi-ar -ErrorAction Stop).Source
$ranlib = (Get-Command arm-none-eabi-ranlib -ErrorAction Stop).Source
$toolchain = Join-Path $PSScriptRoot 'cmake\arm-none-eabi.cmake'

& $cmake `
    -S $PSScriptRoot `
    -B (Join-Path $PSScriptRoot 'build') `
    -G Ninja `
    "-DCMAKE_TOOLCHAIN_FILE=$toolchain" `
    "-DCMAKE_MAKE_PROGRAM=$ninja" `
    "-DCMAKE_C_COMPILER=$gcc" `
    "-DCMAKE_ASM_COMPILER=$gcc" `
    "-DCMAKE_OBJCOPY=$objcopy" `
    "-DCMAKE_SIZE=$size" `
    "-DCMAKE_AR=$ar" `
    "-DCMAKE_RANLIB=$ranlib"
if($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& $cmake --build (Join-Path $PSScriptRoot 'build')
if($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& $size `
    (Join-Path $PSScriptRoot 'build\bootloader\smib_bootloader.elf') `
    (Join-Path $PSScriptRoot 'build\bootloader\smib_bootloader_hwtest.elf') `
    (Join-Path $PSScriptRoot 'build\application\smib_app_dummy.elf')
exit $LASTEXITCODE
