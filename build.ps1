# Compiles Pulsar + Unhinged GP and links them into Code.pul. Stops if any file fails.
# Needs CodeWarrior: set $env:CWCC to mwcceppc.exe, or install it in the default folder.
param(
    [string]$Source = $PSScriptRoot,
    [string]$Out = (Join-Path $PSScriptRoot 'out'),
    [switch]$LocalServer, # test build for a WFC server run on this computer
    [switch]$PC, # build to translate with WiiCompiled
    [switch]$OnlineTest # development window and position log in online races too, never to be released
)
$cc = $env:CWCC
if (-not $cc) { $cc = "${env:ProgramFiles(x86)}\Freescale\CW for MPC55xx and MPC56xx 2.10\PowerPC_EABI_Tools\Command_Line_Tools\mwcceppc.exe" }
if (-not (Test-Path -LiteralPath $cc)) { Write-Error "CodeWarrior not found: $cc"; exit 1 }

New-Item -ItemType Directory -Force $Out | Out-Null
Remove-Item (Join-Path $Out '*.o') -ErrorAction SilentlyContinue
Set-Location -LiteralPath $Source
$flags = '-I-', '-i', 'KamekInclude', '-i', 'GameSource', '-i', 'PulsarEngine',
    '-opt', 'all', '-inline', 'auto', '-enum', 'int', '-proc', '604e', '-fp', 'hard',
    '-sdata', '0', '-sdata2', '0', '-maxerrors', '5', '-func_align', '4'

if ($LocalServer) { $flags += '-d', 'UGP_LOCAL_SERVER' }
else { $flags += '-d', 'UGP_OWN_SERVER' } # online is on UGP Connection, see Unhinged/Online/UgpServer.cpp
if ($PC) { $flags += '-d', 'UGP_PC' }
if ($OnlineTest) { $flags += '-d', 'UGP_ONLINE_TEST' }

$files = @(Get-Item 'KamekInclude\kamek.cpp') + @(Get-ChildItem 'PulsarEngine' -Recurse -Filter *.cpp)
$objects = @()
$failed = @()
foreach ($file in $files) {
    $object = Join-Path $Out ($file.BaseName + '.o')
    $log = & $cc @flags -c -o $object $file.FullName 2>&1
    if ($LASTEXITCODE -ne 0) { $failed += $file.Name; $log | ForEach-Object { "$_" } }
    else { $objects += $object; $log | ForEach-Object { "$_" } }
}
if ($failed.Count) { Write-Output "FAILED $($failed.Count) of $($files.Count): $($failed -join ', ')"; exit 1 }

& '.\KamekLinker\Kamek.exe' @objects -dynamic '-externals=GameSource/symbols.txt' '-versions=GameSource/versions.txt' "-output-combined=$Out\Code.pul"
if ($LASTEXITCODE -ne 0) { Write-Output 'LINK FAILED'; exit 1 }
Write-Output "OK: $($files.Count) files, $((Get-Item "$Out\Code.pul").Length) bytes"
