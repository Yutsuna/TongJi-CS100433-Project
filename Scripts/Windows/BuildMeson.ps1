#Requires -Version 5.1

$RepoRoot    = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$EngineBuild = Join-Path $RepoRoot 'ThirdParty/LumenEngine/Scripts/Windows/BuildMeson.ps1'

$previousRoot = $env:LUMEN_REPO_ROOT
$env:LUMEN_REPO_ROOT = $RepoRoot
try
{
    & $EngineBuild @args
}
finally
{
    $env:LUMEN_REPO_ROOT = $previousRoot
}
exit $LASTEXITCODE
