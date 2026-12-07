param([Parameter(Mandatory=$true)][string[]]$Csv)
foreach($path in $Csv){
 $r = @(Import-Csv $path | Where-Object {[double]$_.interval_ms -gt 0})
 if($r.Count -lt 2){Write-Warning "Insufficient data: $path";continue}
 $t = @($r | ForEach-Object {[double]::Parse($_.interval_ms,[Globalization.CultureInfo]::InvariantCulture)} | Sort-Object)
 $sum = ($t | Measure-Object -Sum).Sum
 $n = $t.Count
 $p99 = $t[[Math]::Min($n-1,[Math]::Ceiling($n*0.99)-1)]
 $p999 = $t[[Math]::Min($n-1,[Math]::Ceiling($n*0.999)-1)]
 $ticks = ($r | Measure-Object logic_count -Sum).Sum
 [pscustomobject]@{File=$path; Frames=$n; PresentFPS=[Math]::Round(1000*$n/$sum,2); LogicHz=[Math]::Round(1000*$ticks/$sum,2); P99ms=$p99; P999ms=$p999; Low1PercentProxy=[Math]::Round(1000/$p99,2); Low01PercentProxy=[Math]::Round(1000/$p999,2)}
}
