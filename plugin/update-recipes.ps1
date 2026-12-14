$ErrorActionPreference='Stop'
$studyRoot=Split-Path -Parent $PSScriptRoot
$manifest=Get-Content -LiteralPath (Join-Path $studyRoot 'outputs/recipes-build-035a2.json') -Raw | ConvertFrom-Json
$source=Join-Path $studyRoot 'outputs/plugin-build/MemoryLab_artefacts/Release/VST3/Memory Lab Study.vst3'
$installed='C:/Program Files/Common Files/VST3/Memory Lab Study.vst3'
$relative='Contents/x86_64-win/Memory Lab Study.vst3'
if(Get-Process -Name FL64,FL,'Memory Lab Study' -ErrorAction SilentlyContinue){throw 'Close FL Studio and the standalone before updating.'}
if((Get-FileHash -LiteralPath (Join-Path $source $relative)).Hash -ne $manifest.binary_sha256){throw 'Source changed after validation.'}
if((Get-FileHash -LiteralPath (Join-Path $installed $relative)).Hash -ne $manifest.previous_installed_sha256){throw 'Installed module differs from verified previous module.'}
$backup=Join-Path $studyRoot ('outputs/installed-backup-before-035a2-'+(Get-Date -Format yyyyMMdd-HHmmss))
if(Test-Path -LiteralPath $backup){throw 'Backup exists.'}
Copy-Item -LiteralPath $installed -Destination $backup -Recurse
foreach($file in Get-ChildItem -LiteralPath $installed -File -Recurse){
 $name=$file.FullName.Substring($installed.Length).TrimStart([char[]]'\/')
 if((Get-FileHash -LiteralPath $file.FullName).Hash -ne (Get-FileHash -LiteralPath (Join-Path $backup $name)).Hash){throw "Backup mismatch: $name"}
}
if(Get-Process -Name FL64,FL,'Memory Lab Study' -ErrorAction SilentlyContinue){throw 'Host opened during backup; installation stopped.'}
foreach($file in Get-ChildItem -LiteralPath $source -File -Recurse){
 $name=$file.FullName.Substring($source.Length).TrimStart([char[]]'\/');$target=Join-Path $installed $name
 New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force | Out-Null
 Copy-Item -LiteralPath $file.FullName -Destination $target -Force
 if((Get-FileHash -LiteralPath $file.FullName).Hash -ne (Get-FileHash -LiteralPath $target).Hash){throw "Installed mismatch: $name"}
}
@{version='0.35.0-alpha.2';backup=$backup;binary_sha256=$manifest.binary_sha256;installed_at=(Get-Date).ToString('o')} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $studyRoot 'outputs/installed-035-alpha2.json')
Write-Output "Installed verified 0.35 alpha.2 with previous bundle backed up and verified at $backup"
