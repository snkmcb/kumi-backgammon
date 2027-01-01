# Run only on the locally built ZIP. Keep the extracted files, log and captures for review.
param([Parameter(Mandatory)][string]$Archive, [switch]$ContentsOnly)

$ErrorActionPreference = 'Stop'
$root = Join-Path ([IO.Path]::GetTempPath()) ("Kumi Backgammon " + [guid]::NewGuid())
$work = New-Item -ItemType Directory -Path "$root/run"
Write-Output "Review files in $root"
Expand-Archive -LiteralPath $Archive -DestinationPath "$root/package"
$game = "$root/package/KumiBackgammon-Windows-x64"
$expected = @(
    'classic.exe', 'PLAY.txt', 'LICENSE', 'THIRD_PARTY_NOTICES.md',
    'licenses/Kumihimo/LICENSE', 'licenses/Kumihimo/THIRD_PARTY_NOTICES.md',
    'shaders/primitive.vertex.spv', 'shaders/primitive.fragment.spv',
    'shaders/primitive.image.spv', 'shaders/primitive.batch.spv', 'shaders/primitive.backdrop.spv'
)
$files = Get-ChildItem "$root/package" -File -Recurse -Force
if ($files.Count -ne $expected.Count) { throw "Unexpected package contents" }
foreach ($name in $expected) {
    if ((Get-Item -LiteralPath "$game/$name").Length -le 0) { throw "Empty file $name" }
}

if ($ContentsOnly) { return }

$start = [Diagnostics.ProcessStartInfo]::new("$game/classic.exe", '--package-smoke')
$start.UseShellExecute = $false
$start.WorkingDirectory = $work.FullName
$start.EnvironmentVariables['PATH'] = "$env:SystemRoot\System32;$env:SystemRoot"
foreach ($key in @($start.EnvironmentVariables.Keys)) {
    if ($key -match '^(VK_|VULKAN_)') { $start.EnvironmentVariables.Remove($key) }
}
$start.RedirectStandardOutput = $true
$process = [Diagnostics.Process]::Start($start)
$process.StandardOutput.ReadToEnd() | Tee-Object -FilePath "$root/smoke.log"
$process.WaitForExit()
if ($process.ExitCode -ne 0) { throw "Package smoke failed with exit code $($process.ExitCode)" }
foreach ($capture in 'classic.bmp', 'material.bmp', 'stacks.bmp') {
    if ((Get-Item "$root/run/$capture").Length -le 0) { throw "Empty capture $capture" }
}
