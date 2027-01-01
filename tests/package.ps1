# Use a trusted build. Keep the extracted files, log and captures for review.
param(
    [Parameter(Mandatory)][string]$Archive,
    [switch]$ContentsOnly,
    [ValidatePattern('^[0-9a-fA-F]{64}$')][string]$ExpectedSha256
)

$ErrorActionPreference = 'Stop'
$digest = (Get-FileHash -LiteralPath $Archive -Algorithm SHA256).Hash
if ($ExpectedSha256 -and $digest -ne $ExpectedSha256) {
    throw "Archive SHA-256 mismatch. Got $digest"
}
Write-Output "Archive SHA-256 $digest"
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
# The published v0.1.0 predates embedded fonts. Only that exact ZIP uses the old inventory.
if ($digest -ne '046662e56168f9644f6cbd15058fe6c16beb2cc04c3971f05c89733f5185c4fd') {
    $expected += 'licenses/inter/OFL.txt', 'licenses/jetbrains-mono/OFL.txt'
}
$files = Get-ChildItem "$root/package" -File -Recurse -Force
if ($files.Count -ne $expected.Count) { throw "Unexpected package contents" }
foreach ($name in $expected) {
    $file = Get-Item -LiteralPath "$game/$name"
    if ($file.PSIsContainer -or $file.Length -le 0) { throw "Expected a nonempty file at $name" }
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
