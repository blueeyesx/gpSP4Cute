# Assemble the Symbian build environment from the extracted Qt SDK archives,
# locate every tool and write a report. Fails with a readable message.
$ErrorActionPreference = "Stop"
$ws   = $env:GITHUB_WORKSPACE
$seven = (Get-Command 7z.exe -ErrorAction Stop).Source
$outer = Join-Path $ws "qt-sdk-archive-inspection"
$sdk   = "C:\QtSDK"
$report = Join-Path $ws "build-env-report.txt"
New-Item -ItemType Directory -Force -Path $sdk | Out-Null
"== build environment report ==" | Set-Content $report

# 1) unpack every Symbian archive into one tree, then unpack nested .7z in place
Get-ChildItem $outer -File -Filter *.7z | ForEach-Object {
  & $seven x $_.FullName "-o$sdk" -y 2>&1 | Out-Null
  "extracted $($_.Name) exit=$LASTEXITCODE" | Add-Content $report
}
for ($depth = 1; $depth -le 4; $depth++) {
  $nested = Get-ChildItem $sdk -Recurse -File -Filter *.7z -ErrorAction SilentlyContinue
  if (-not $nested) { break }
  foreach ($n in $nested) {
    & $seven x $n.FullName "-o$($n.DirectoryName)" -y 2>&1 | Out-Null
    if ($LASTEXITCODE -eq 0) { Remove-Item $n.FullName -Force } else { "nested failed: $($n.FullName)" | Add-Content $report; Rename-Item $n.FullName ($n.Name + ".bad") }
  }
}

# 2) locate pieces
function Find-First($filter, $must) {
  Get-ChildItem $sdk -Recurse -File -Filter $filter -ErrorAction SilentlyContinue |
    Where-Object { -not $must -or $_.FullName -match $must } | Select-Object -First 1
}
$epoc  = Get-ChildItem $sdk -Recurse -Directory -Filter epoc32 -ErrorAction SilentlyContinue |
         Where-Object { Test-Path (Join-Path $_.FullName "tools") } | Select-Object -First 1
$qmake = Find-First "qmake.exe" "symbian|Symbian|qt47"
$makesis = Find-First "makesis.exe" $null
$make  = Find-First "make.exe" $null
$perl  = Find-First "perl.exe" $null
foreach ($p in @(@("epoc32",$epoc),@("qmake",$qmake),@("makesis",$makesis),@("make",$make),@("perl",$perl))) {
  "{0,-8} {1}" -f $p[0], $(if ($p[1]) { $p[1].FullName } else { "NOT FOUND" }) | Add-Content $report
}
Get-Content $report | Write-Host
$missing = @(); foreach ($p in @(@("epoc32",$epoc),@("qmake",$qmake),@("makesis",$makesis),@("make",$make))) { if (-not $p[1]) { $missing += $p[0] } }
if ($missing) { throw "Missing in extracted SDK: $($missing -join ', '). Open the 'build-env-report' artifact and the SDK listing to adjust the extraction." }

$epocRoot = $epoc.Parent.FullName.TrimEnd('\') + "\"
$bins = @($qmake.DirectoryName, $makesis.DirectoryName, $make.DirectoryName, (Join-Path $epoc.FullName "tools"))
if ($perl) { $bins += $perl.DirectoryName }
$bins | ForEach-Object { $_ | Out-File -FilePath $env:GITHUB_PATH -Encoding utf8 -Append }
"EPOCROOT=$epocRoot" | Out-File -FilePath $env:GITHUB_ENV -Encoding utf8 -Append
"SYMBIAN_SDK_PATH=$epocRoot" | Out-File -FilePath $env:GITHUB_ENV -Encoding utf8 -Append
"QT_BIN=$($qmake.DirectoryName)" | Out-File -FilePath $env:GITHUB_ENV -Encoding utf8 -Append
