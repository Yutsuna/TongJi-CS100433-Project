$RepoRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$NATIVE_FILE = Join-Path $RepoRoot 'Scripts/Meson/Native.ini'

function InvokeMeson
{
    param (
        [string]$BuildDir,
        [string]$BuildType,
        [string]$Sanitize
    )

    $BuildPath = Join-Path $RepoRoot $BuildDir

    $MesonArgs = @(
        "setup", $BuildPath
    )

    if (Test-Path -LiteralPath (Join-Path $BuildPath 'build.ninja'))
    {
        $MesonArgs += "--reconfigure"
    }

    $MesonArgs += "--native-file=$NATIVE_FILE"

    $StartInfo = [System.Diagnostics.ProcessStartInfo]::new()
    $StartInfo.FileName        = 'meson'
    $StartInfo.Arguments       = ( $MesonArgs | ForEach-Object { '"' + ( $_ -replace '"', '\"' ) + '"' } ) -join ' '
    $StartInfo.UseShellExecute = $false
    $StartInfo.WorkingDirectory = $RepoRoot

    return [System.Diagnostics.Process]::Start( $StartInfo )
}

$Processes = @()

$Processes += InvokeMeson "Build"         "debug"   ""
$Processes += InvokeMeson "Build-Release" "release" ""

$Status = 0
foreach ($Process in $Processes)
{
    $Process.WaitForExit()
    if ($Process.ExitCode -ne 0)
    {
        $Status = 1
    }
}

exit $Status
