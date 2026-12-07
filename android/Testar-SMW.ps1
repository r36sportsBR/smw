param(
 [string]$Apk = "$PSScriptRoot\app\build\outputs\apk\debug\app-debug.apk",
 [string]$Assets = "",
 [ValidateSet("Legacy","Wide")][string]$Mode = "Legacy",
 [ValidateSet(2,3)][int]$GLES = 2,
 [string]$Device = "192.168.1.108:5555",
 [string]$Adb = ("D:\" + [char]0x00C1 + "rea de Trabalho\platform-tools\adb.exe"),
 [switch]$CollectOnly
)
$ErrorActionPreference = "Stop"
$pkg = "br.r36sports.smw"
$remote = "/sdcard/Android/data/$pkg/files"
function Invoke-Adb { & $Adb -s $Device @args; if($LASTEXITCODE -ne 0){throw "ADB failed: $args"} }
if(!(Test-Path -LiteralPath $Adb)){throw "ADB not found"}
& $Adb connect $Device
Invoke-Adb get-state
if(!$CollectOnly){
 if(!(Test-Path -LiteralPath $Apk)){throw "APK missing: $Apk"}
 Invoke-Adb install -r $Apk
 Invoke-Adb shell am force-stop $pkg
 Invoke-Adb shell mkdir -p $remote
 if($Assets){
  if(!(Test-Path -LiteralPath $Assets)){throw "Assets missing: $Assets"}
  Invoke-Adb push $Assets "$remote/smw_assets.dat"
 }
 Invoke-Adb shell ls "$remote/smw_assets.dat"
 $temp = Join-Path ([IO.Path]::GetTempPath()) ("smw-" + [guid]::NewGuid())
 New-Item -ItemType Directory -Path $temp | Out-Null
 try{
  [IO.File]::WriteAllText("$temp\backend.txt", "$GLES")
  [IO.File]::WriteAllText("$temp\wide.txt", $(if($Mode -eq "Wide"){"1"}else{"0"}))
  Invoke-Adb push "$temp\backend.txt" "$remote/backend.txt"
  Invoke-Adb push "$temp\wide.txt" "$remote/wide.txt"
 }finally{Remove-Item -LiteralPath $temp -Recurse -Force}
 Invoke-Adb shell am start -n "$pkg/.GameActivity"
 Write-Host "Play for 2-3 minutes. Run again with -CollectOnly to collect logs."
}else{
 $out = Join-Path $PSScriptRoot ("SMW-Test-" + (Get-Date -Format "yyyyMMdd-HHmmss"))
 New-Item -ItemType Directory $out | Out-Null
 Invoke-Adb shell getprop | Out-File "$out\getprop.txt" -Encoding utf8
 Invoke-Adb shell dumpsys display | Out-File "$out\display.txt" -Encoding utf8
 Invoke-Adb shell dumpsys meminfo $pkg | Out-File "$out\meminfo.txt" -Encoding utf8
 Invoke-Adb logcat -d -t 4000 | Out-File "$out\logcat.txt" -Encoding utf8
 & $Adb -s $Device logcat -b crash -d | Out-File "$out\crash.txt" -Encoding utf8
 & $Adb -s $Device pull "$remote/benchmark.csv" "$out\benchmark.csv"
 if($LASTEXITCODE -ne 0){Write-Warning "No benchmark CSV; keeping crash and system logs."}
 foreach($file in @("backend.txt","wide.txt")){ & $Adb -s $Device pull "$remote/$file" "$out\$file"; if($LASTEXITCODE -ne 0){Write-Warning "Missing $file"} }
 Compress-Archive -Path "$out\*" -DestinationPath "$out.zip"
 Write-Host "Report: $out.zip"
}
