[CmdletBinding()]
param([string]$Qemu, [string]$Firmware, [string]$VarsFirmware)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$esp = Join-Path $root 'build\esp'
if (-not (Test-Path -LiteralPath (Join-Path $esp 'EFI\BOOT\BOOTX64.EFI'))) { & (Join-Path $root 'build.ps1') }
if (-not $Qemu) {
    $cmd = Get-Command qemu-system-x86_64.exe -ErrorAction SilentlyContinue
    if ($cmd) { $Qemu = $cmd.Source }
}
if (-not $Qemu) {
    $knownQemu = @('C:\Program Files\qemu\qemu-system-x86_64.exe','C:\Program Files (x86)\qemu\qemu-system-x86_64.exe') | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    if ($knownQemu) { $Qemu = $knownQemu }
}
if (-not $Qemu) { throw 'qemu-system-x86_64.exe is not on PATH. Pass -Qemu <path>.' }
if (-not $Firmware) {
    $candidates = @(
        'C:\Program Files\qemu\share\edk2-x86_64-code.fd',
        'C:\Program Files\qemu\share\OVMF_CODE.fd',
        'C:\Program Files\qemu\share\edk2-x86_64-secure-code.fd'
    )
    $Firmware = $candidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
}
if (-not $Firmware) { throw 'OVMF firmware not found. Pass -Firmware <path-to-OVMF_CODE.fd>.' }
if (-not $VarsFirmware) {
    $varsCandidates = @(
        'C:\Program Files\qemu\share\edk2-i386-vars.fd',
        'C:\Program Files\qemu\share\OVMF_VARS.fd'
    )
    $VarsFirmware = $varsCandidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
}
if (-not $VarsFirmware) { throw 'OVMF variables template not found. Pass -VarsFirmware <path-to-OVMF_VARS.fd>.' }

$writableVars = Join-Path $root 'build\OVMF_VARS.fd'
if (-not (Test-Path -LiteralPath $writableVars)) { Copy-Item -LiteralPath $VarsFirmware -Destination $writableVars }

& $Qemu -machine q35 -m 256M -cpu max `
    -drive "if=pflash,format=raw,unit=0,readonly=on,file=$Firmware" `
    -drive "if=pflash,format=raw,unit=1,file=$writableVars" `
    -drive "format=raw,file=fat:rw:$esp" `
    -serial stdio -monitor none -no-reboot
