param([Parameter(Mandatory=$true)][string[]]$Csv)
$inv = [Globalization.CultureInfo]::InvariantCulture
foreach($path in $Csv){
 $r = @(Import-Csv $path | Where-Object {[double]::Parse($_.interval_ms,$inv) -gt 0})
 if($r.Count -lt 2){Write-Warning "Insufficient data: $path";continue}
 $t = @($r | ForEach-Object {[double]::Parse($_.interval_ms,$inv)} | Sort-Object)
 $sum = ($t | Measure-Object -Sum).Sum
 $n = $t.Count
 $p99 = $t[[Math]::Min($n-1,[Math]::Ceiling($n*0.99)-1)]
 $p999 = $t[[Math]::Min($n-1,[Math]::Ceiling($n*0.999)-1)]
 $slow1 = ($t | Select-Object -Last ([int][Math]::Ceiling($n*0.01)) | Measure-Object -Average).Average
 $slow01 = ($t | Select-Object -Last ([int][Math]::Ceiling($n*0.001)) | Measure-Object -Average).Average
 $ticks = ($r | Measure-Object logic_count -Sum).Sum
 [pscustomobject]@{File=$path; Frames=$n; PresentFPS=[Math]::Round(1000*$n/$sum,2); LogicHz=[Math]::Round(1000*$ticks/$sum,2); P99ms=$p99; P999ms=$p999; Low1Percent=[Math]::Round(1000/$slow1,2); Low01Percent=[Math]::Round(1000/$slow01,2)}
}
