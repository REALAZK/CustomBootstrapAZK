[CmdletBinding()]
param([switch]$Clean)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$build = Join-Path $root 'build'
$esp = Join-Path $build 'esp'
$efiBoot = Join-Path $esp 'EFI\BOOT'

if ($Clean -and (Test-Path -LiteralPath $build)) {
    Remove-Item -LiteralPath $build -Recurse -Force
}
New-Item -ItemType Directory -Force -Path $build, $esp, $efiBoot | Out-Null

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) { throw 'Visual Studio Installer (vswhere.exe) was not found.' }
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Install Visual Studio C++ x64 build tools.' }
$toolVersion = Get-ChildItem -LiteralPath (Join-Path $vs 'VC\Tools\MSVC') -Directory | Sort-Object Name -Descending | Select-Object -First 1
$bin = Join-Path $toolVersion.FullName 'bin\Hostx64\x64'
$cl = Join-Path $bin 'cl.exe'
$link = Join-Path $bin 'link.exe'
$ml64 = Join-Path $bin 'ml64.exe'

$common = @('/nologo','/c','/TC','/GS-','/GR-','/EHs-c-','/Zl','/Oi','/O2','/W4',('/I' + (Join-Path $root 'include')))
& $cl @common (Join-Path $root 'boot\boot.c') ('/Fo' + (Join-Path $build 'boot.obj'))
if ($LASTEXITCODE) { throw 'Bootloader compilation failed.' }
& $link /nologo /nodefaultlib /machine:x64 /subsystem:efi_application /entry:efi_main /fixed:no ('/out:' + (Join-Path $efiBoot 'BOOTX64.EFI')) (Join-Path $build 'boot.obj')
if ($LASTEXITCODE) { throw 'Bootloader link failed.' }

& $cl @common /kernel (Join-Path $root 'kernel\kernel.c') ('/Fo' + (Join-Path $build 'kernel.obj'))
if ($LASTEXITCODE) { throw 'Kernel compilation failed.' }
& $ml64 /nologo /c /Fo (Join-Path $build 'entry.obj') (Join-Path $root 'kernel\entry.asm')
if ($LASTEXITCODE) { throw 'Assembly failed.' }
& $link /nologo /nodefaultlib /machine:x64 /subsystem:native /entry:kernel_entry /dynamicbase /fixed:no /base:0x140000000 /filealign:512 ('/out:' + (Join-Path $esp 'kernel.exe')) (Join-Path $build 'entry.obj') (Join-Path $build 'kernel.obj')
if ($LASTEXITCODE) { throw 'Kernel link failed.' }

Write-Host "Built EFI system partition at $esp"
Write-Host 'Run .\run.ps1 after installing QEMU and an OVMF x64 firmware image.'
