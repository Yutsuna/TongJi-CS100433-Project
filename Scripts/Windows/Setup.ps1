#Requires -Version 5.1
[CmdletBinding(SupportsShouldProcess)]
param
(
    [Parameter(Position = 0)]
    [string]$Command,

    [switch]$Status,
    [switch]$Update,
    [switch]$Force,
    [switch]$Isolated,
    [switch]$NoShell,
    [switch]$Help
)

$RepoRoot    = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$EngineSetup = Join-Path $RepoRoot 'ThirdParty/LumenEngine/Scripts/Windows/Setup.ps1'

$previousRoot    = $env:LUMEN_REPO_ROOT
$env:LUMEN_REPO_ROOT = $RepoRoot
$global:LASTEXITCODE = 0
try
{
    & $EngineSetup @PSBoundParameters
}
finally
{
    $env:LUMEN_REPO_ROOT = $previousRoot
}
exit $LASTEXITCODE
