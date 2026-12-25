# SPDX-License-Identifier: GPL-3.0-only
# Build the isolated /DFIXTURE target first. No real Samsung or startup keys are used.
param([string]$Binary = "$PSScriptRoot\..\build\Fixture.exe")
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path -LiteralPath $Binary).Path
$top = 'HKCU:\Software\BudsKeeper_Test_A65BF3'
$base = "$top\SamsungSettingsExtension"
$devices = "$base\BudsDeviceInfo"
$options = "$base\AutoSwitchData"
$settings = "$top\Settings"
$login = "$top\Run"
if (Test-Path -LiteralPath $top) { throw 'Fixture exists. Refusing to overwrite it.' }
if (-not [Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($exe)).Contains('BudsKeeper_Test_A65BF3') -and
    -not [Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($exe),1,(Get-Item $exe).Length-1).Contains('BudsKeeper_Test_A65BF3')) { throw 'Not a test build' }
function Invoke-Fixture([string]$Arguments, [int]$Expected = 0) {
    $process = [Diagnostics.Process]::Start($exe,$Arguments)
    if (!$process.WaitForExit(8000)) { throw "Timeout $Arguments" }
    if ($process.ExitCode -ne $Expected) { throw "$Arguments returned $($process.ExitCode), expected $Expected" }
}
function Set-Sample([string]$Path,[string]$Name,[string]$Record) {
    Set-ItemProperty -LiteralPath $Path -Name $Name -Value $Record
}
function Confirm-Sample([string]$Label,[string]$Name,[string]$Expected) {
    $actual = (Get-Item -LiteralPath $devices).GetValue($Name)
    if ($actual -cne $Expected) { throw "$Label failed. Got $actual" }
    Write-Output "PASS $Label"
}
$a = '{"DeviceName":"Demo A", "DeviceCode":"D001","IsPaired":true,"IsCloudData": false, "Status":"Connected","n":-3.1e+2}'
$b = $a.Replace('Demo A','Demo B').Replace('D001','D002')
$onA = $a.Replace(': false',': true')
$onB = $b.Replace(': false',': true')
$yes = '{"OnOff":true}'
$no = '{"OnOff":false}'
$oldRoot = $env:BK_TEST_ROOT
$tempRoot = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
$folderName = 'BudsKeeper_Test_A65BF3_' + [guid]::NewGuid().ToString('N')
$root = Join-Path $tempRoot $folderName
$installed = Join-Path $root 'Programs\BudsKeeper\BudsKeeper.exe'
$shortcut = Join-Path $root 'BudsKeeper.lnk'
$source = $exe
$exe = Join-Path $root 'BudsKeeper (download).exe'
New-Item -ItemType Directory -Path $root | Out-Null
$env:BK_TEST_ROOT = $root
try {
    Copy-Item -LiteralPath $source -Destination $exe
    Invoke-Fixture '/license-test'
    Write-Output 'PASS offline license dialog'
    New-Item -Path $devices -Force | Out-Null
    Invoke-Fixture '/check' 2
    Invoke-Fixture '/dialog'
    Set-Sample $devices '451' $a
    Set-Sample $devices '-742' $b
    Set-Sample $devices '900' $onA
    Set-Sample $devices '77' $a.Replace('true','false')
    Set-Sample $devices '78' $a.Replace('"n":','"IsCloudData":')
    Invoke-Fixture '/enable 77' 20
    Invoke-Fixture '/enable 78' 20
    Invoke-Fixture '/dialog'
    if ((Test-Path $login) -or (Test-Path $settings) -or (Test-Path $installed) -or (Test-Path $shortcut)) {throw 'Setup without consent'}
    Confirm-Sample 'opening and closing has no side effects' '451' $a
    New-Item -ItemType Directory -Path (Split-Path $installed) -Force | Out-Null
    Set-Content -LiteralPath $installed -Value 'other'
    Invoke-Fixture '/enable 451' 80
    if ((Get-Content -LiteralPath $installed) -ne 'other') {throw 'Overwrote unrelated file'}
    Remove-Item -LiteralPath $installed
    Set-Content -LiteralPath $shortcut -Value 'other'
    $blocked = [Diagnostics.Process]::Start($exe,'/enable 451')
    if (!$blocked.WaitForExit(4000) -or !$blocked.ExitCode -or (Test-Path $installed) -or (Test-Path $login)) {throw 'Shortcut conflict rollback'}
    Remove-Item -LiteralPath $shortcut
    Confirm-Sample 'unrelated files protected' '451' $a
    Invoke-Fixture '/enable 451'
    if ((Get-FileHash $installed).Hash -ne (Get-FileHash $source).Hash) { throw 'Installed copy' }
    $shell = New-Object -ComObject WScript.Shell
    if ($shell.CreateShortcut($shortcut).TargetPath -ne $installed) {throw 'Shortcut target'}
    Remove-Item -LiteralPath $exe
    $exe = $installed
    Write-Output 'PASS installed EXE and shortcut survive deletion of download'
    Confirm-Sample 'first enrollment without preference' '451' $onA
    if ((Get-Item $login).GetValue('BudsKeeper') -cne ('"'+$exe+'" /watch')) {throw 'Login command'}
    Invoke-Fixture '/watch' 13
    Invoke-Fixture '/dialog'
    Write-Output 'PASS empty and populated dialogs'
    Set-Sample $devices '451' $a
    Start-Sleep -Milliseconds 850
    Confirm-Sample 'no repeated write without preference' '451' $a
    New-Item -Path $options | Out-Null
    Set-Sample $options '451' $yes
    Set-Sample $options '-742' $yes
    Set-Sample $options '900' $yes
    Start-Sleep -Milliseconds 950
    Confirm-Sample 'preference created after setup' '451' $onA
    Confirm-Sample 'unselected device' '-742' $b
    Invoke-Fixture '/enable -742'
    Confirm-Sample 'different model and negative identifier' '-742' $onB
    Set-Sample $options '451' $no
    Set-Sample $devices '451' $a
    Set-Sample $devices '-742' $b.Replace('Connected','Disconnected')
    Start-Sleep -Milliseconds 950
    Confirm-Sample 'Samsung off respected' '451' $a
    Confirm-Sample 'second device and metadata preserved' '-742' $onB.Replace('Connected','Disconnected')
    Set-Sample $options '451' $yes
    Set-Sample $devices '451' $b
    Start-Sleep -Milliseconds 850
    Confirm-Sample 'changed model ignored' '451' $b
    Set-Sample $devices '451' $a.Replace('true','false')
    Start-Sleep -Milliseconds 850
    Confirm-Sample 'unpaired ignored' '451' $a.Replace('true','false')
    Invoke-Fixture '/enable 900'
    Invoke-Fixture '/restore 900'
    Confirm-Sample 'pre-existing cloud flag preserved' '900' $onA
    Invoke-Fixture '/forget 451'
    Invoke-Fixture '/stop'
    Start-Sleep -Milliseconds 500
    Set-Sample $devices '-742' $b
    $worker = [Diagnostics.Process]::Start($exe,'/watch')
    Start-Sleep -Milliseconds 950
    Confirm-Sample 'cold start' '-742' $onB
    Remove-Item -LiteralPath $devices
    Start-Sleep -Milliseconds 450
    New-Item -Path $devices | Out-Null
    Set-Sample $devices '-742' $b
    Start-Sleep -Milliseconds 950
    Confirm-Sample 'device key recreated' '-742' $onB
    Invoke-Fixture '/restore -742'
    Confirm-Sample 'reset only owned flag' '-742' $b
    if (!$worker.WaitForExit(3500) -or (Test-Path $settings) -or (Test-Path $shortcut) -or (Get-Item $login).GetValue('BudsKeeper')) { throw 'Cleanup failed' }
    Write-Output 'PASS last removal stops watcher and removes startup'
} finally {
    $exe = $source
    Invoke-Fixture '/stop'
    Start-Sleep -Milliseconds 500
    foreach ($path in @($devices,$options,$settings,$login,$base,$top)) {
        if ((Test-Path -LiteralPath $path) -and !(Get-ChildItem -LiteralPath $path)) {
            Remove-Item -LiteralPath $path
        }
    }
    $env:BK_TEST_ROOT = $oldRoot
    if ((Resolve-Path -LiteralPath $root).Path -ne (Join-Path $tempRoot $folderName) -or
        ((Get-Item -LiteralPath $root).Attributes -band [IO.FileAttributes]::ReparsePoint) -or
        (Get-ChildItem -LiteralPath $root -Recurse -Force -Attributes ReparsePoint)) { throw 'Unexpected fixture path' }
    $download = Join-Path $root 'BudsKeeper (download).exe'
    foreach ($path in @($download,$installed,$shortcut,(Split-Path $installed),(Join-Path $root 'Programs'),$root)) {
        if (Test-Path -LiteralPath $path) {
            if ((Get-Item -LiteralPath $path).PSIsContainer) { [IO.Directory]::Delete($path,$false) }
            else { Remove-Item -LiteralPath $path }
        }
    }
}
